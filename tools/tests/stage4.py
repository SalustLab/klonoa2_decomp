"""Opt-in, private NTSC-U drawof causality test. Never imported by the build."""
import argparse
import contextlib
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

from kl2lib import binary, gold, mixed, ownership, rebuild, toolchain
from kl2lib.ownership import require

ROOT = Path(__file__).resolve().parents[2]
RETAIL = ROOT / "game" / binary.RETAIL_NAME
CACHE = Path("/root/.cache/kl2")
OBJ = CACHE / "obj/f1563f3e2748/src/nakano/drawof.o"
MIRROR = CACHE / "mirror/4aae0c8e4f86"
LOOP = b"for (i = 0; i < 128; i++)"
RAW = "65c3120b02645eaef7e20188ebdde61de6932e592b138f12383cc91523f58a6c"
MAP = "44ffeaf971c4c33f8910b0b45fdd9a9f7a296c481e1d85303e7cfc1ba121e490"
READER_MAP = "f2ac6bc50dea13ac92217c4270e132246e1a501a671383914092d899b8825345"
EDGES = "2d25097c91272307b2a023935f737427b9721aab9479b6c14e4e83d31dbb5c5f"


def delta(a, b, offset):
    require(a[offset:offset+4] == bytes.fromhex("8000022a") and b[offset:offset+4] == bytes.fromhex("7f00022a")
            and a[:offset] == b[:offset] and a[offset+4:] == b[offset+4:], f"expected sole slti delta at {offset:#x}")


def preserved(raw, packed):
    require(len(raw) >= rebuild.END and raw[52:rebuild.END] == packed[52:rebuild.END],
            "packaging changed linked bytes")


def rejected(status, stdout, stderr, expected):
    require(status == 1 and not stdout and stderr.splitlines() == [expected],
            f"wrong rejection: exit {status}, stdout {stdout!r}, stderr {stderr!r}")


def run(folder, args, evidence, *, outputs=(), **kwargs):
    result = subprocess.run(args, cwd=folder, capture_output=True, text=True, **kwargs)
    evidence.update({p: mixed.witness(p) for p in outputs})
    row = dict(cwd=str(folder), argv=list(map(str, args)), exit=result.returncode,
               stdout=result.stdout, stderr=result.stderr)
    data = (json.dumps(row) + "\n").encode()
    log = folder / "processes.jsonl"
    if log not in evidence:
        evidence[log] = mixed.create(log, data)
    else:
        prior = evidence[log]
        require(mixed.witness(log) == prior, f"changed file: {log}")
        with log.open("r+b") as out:
            prefix = out.read()
            require(hashlib.sha256(prefix).hexdigest() == prior[0], f"changed file: {log}")
            out.write(data)
        current = mixed.witness(log, prefix + data)
        require(current[1:3] == prior[1:3], f"changed file: {log}")
        evidence[log] = current
    return result


def fresh_cache(folder, evidence):
    # Keep the absolute paths in STABS. Each layer dies with this process.
    os.unshare(os.CLONE_NEWNS)
    run(folder, ["/usr/bin/mount", "-n", "--make-rprivate", "/"], evidence).check_returncode()
    for name in ("obj", "mirror"):
        path = CACHE / name
        require(path.resolve() == path and path.is_dir(), f"unsafe cache path {path}")
        device = path.stat().st_dev
        args = ["/usr/bin/mount", "-n", "-t", "tmpfs", "-o", "size=128m", "tmpfs", path]
        run(folder, args, evidence).check_returncode()
        require(path.stat().st_dev != device and not any(path.iterdir()), f"cache not isolated: {path}")
        print(folder.name, path, "fresh device", path.stat().st_dev)


def compile_copy(folder, source, evidence, case=None):
    obj, tu = (case.obj, case.source) if case else (OBJ, ownership.SOURCE)
    folder.mkdir()
    fresh_cache(folder, evidence)
    root = toolchain.build_root(ROOT)
    require(root == MIRROR and root.resolve() == root, "unexpected source mirror")
    src = root / tu
    mixed.witness(src, (ROOT / tu).read_bytes())
    src.write_bytes(source)
    archive = folder / src.name
    evidence[archive] = mixed.create(archive, source)
    inputs = {}
    for sub in ("include", "src"):
        for path in sorted((ROOT / sub).rglob("*")):
            if path.is_file():
                copy = root / path.relative_to(ROOT)
                inputs[copy] = mixed.witness(copy, source if copy == src else path.read_bytes())

    def check_mirror():
        require(src in inputs and {p for p in root.rglob("*") if p.is_file() or p.is_symlink()} == inputs.keys(),
                "missing or unexpected mirror inputs")
        mixed.recheck(inputs)

    check_mirror()
    manifest = folder / "sources.sha256"
    evidence[manifest] = mixed.create(manifest, mixed.manifest(inputs).encode())
    result = toolchain.compile_source(ROOT, tu, root)
    paths = (result.obj, result.asm, result.preprocessed)
    require(paths == (obj, obj.with_suffix(".s"), obj.with_suffix(".i")), "unexpected compiler output")
    products = {p: mixed.witness(p) for p in paths}
    check_mirror()
    mixed.inventory(obj.parent, products)
    for path in paths:
        data = mixed.pin(path, products[path][0])
        evidence[folder / path.name] = mixed.create(folder / path.name, data)
        print(folder.name, path, products[path][0])
    mixed.inventory(folder, evidence)
    return mixed.pin(obj, products[obj][0])


def compile_pair(base, record, original, retail):
    source = (ROOT / ownership.SOURCE).read_bytes()
    require(source.count(LOOP) == 4 and source.splitlines()[6].strip() == LOOP + b" {"
            and b"void DrawObjFunc(" in source[:source.index(LOOP)], "unexpected loop")
    text = rebuild.sections(original)[1]
    require((text.name, text.offset, text.size) == (".text", 56, 448)
            and original[56:504] == retail[0x8ee88:0x8f048]
            and original[0x84:0x88] == bytes.fromhex("8000022a")
            and mixed.exports(record)["DrawObjFunc"] == (0x18de88, 112), "original instruction")
    evidence = {}
    clean = compile_copy(base / "clean", source, evidence)
    require(clean == original and hashlib.sha256(mixed.checker_inputs(ROOT, OBJ).encode()).hexdigest()
            == mixed.INPUTS, "clean compiler replay")
    mutant = compile_copy(base / "mutant", source.replace(LOOP, LOOP.replace(b"128", b"127"), 1), evidence)
    delta(clean, mutant, 0x84)  # covers all section headers, symbols, debug and padding too
    mixed.inventory(base / "clean", evidence)
    for name, old, new in (("drawof.i", LOOP, LOOP.replace(b"128", b"127")),
                           ("drawof.s", b"slt\t$2,$16,128", b"slt\t$2,$16,127")):
        before = (base / "clean" / name).read_bytes()
        require(old in before and before.replace(old, new, 1) == (base / "mutant" / name).read_bytes(), name)
    for name in ("clean", "mutant"):
        mixed.inventory(base / name, evidence)
    return mutant, evidence


def select(base, folder, candidate, evidence, case=None, *, stale_i=False):
    obj = case.obj if case else OBJ
    fresh_cache(folder, evidence)
    obj.parent.mkdir(parents=True)
    files = {}
    if candidate is not None:
        files[obj] = mixed.create(obj, candidate)
    for ext in (".s", ".i"):
        path = obj.with_suffix(ext)
        origin = "mutant" if stale_i and ext == ".i" else "clean"
        archive = base / origin / path.name
        files[path] = mixed.create(path, mixed.pin(archive, evidence[archive][0]))
    mixed.inventory(obj.parent, files)
    approved = mixed.pin(base / "positive/checker.sha256", case.checker if case else mixed.INPUTS).decode()
    if stale_i:
        name = obj.with_suffix(".i").name
        approved = approved.replace(evidence[base / "clean" / name][0], evidence[base / "mutant" / name][0])
    require(mixed.checker_inputs(ROOT, obj) == approved, "non-provider admission inputs")
    run(folder, ["/usr/bin/mount", "-n", "-o", "remount,ro", CACHE / "obj"], evidence).check_returncode()
    require(os.statvfs(obj.parent).f_flag & os.ST_RDONLY, "writable provider view")
    print(folder, obj, mixed.digest(obj) if obj.exists() else "absent")
    return files


def stale_report(original, same_size):
    if same_size:
        require(original.endswith(b"\n"), "unexpected checker report terminator")
        return original[:-1] + b" "
    return original + b"\n"


def admission(base, args, name, candidate, evidence, case=None):
    obj = case.obj if case else OBJ
    log = base / (name + "-view")
    log.mkdir()
    files = select(base, log, candidate, evidence, case, stale_i=name == "stale-input")
    dest = base / name
    expected = {dest / "mixed"}
    reason = f"{obj}: SHA-256 mismatch" if candidate is not None else f"missing required provider: {obj}"
    if name == "stale-report":
        stale = log / "check.json"
        evidence[stale] = mixed.create(stale, stale_report(mixed.pin(args[-1], mixed.CHECK), case is not None))
        args = [*args[:-1], stale]
        reason = f"{stale}: SHA-256 mismatch"
    elif name == "stale-input":
        expected.add(dest / "checker.sha256")
        reason = f"{dest / 'checker.sha256'}: SHA-256 mismatch"
    manifest = log / "inputs.sha256"
    evidence[manifest] = mixed.create(manifest, mixed.manifest(files).encode())
    result = run(log, [*args, "--out", dest], evidence)
    mixed.inventory(obj.parent, files)
    rejected(result.returncode, result.stdout, result.stderr, f"kl2build: stage {6 if case else 3}: " + reason)
    if name == "stale-input":
        checker = dest / "checker.sha256"
        evidence[checker] = mixed.witness(checker, mixed.checker_inputs(ROOT, obj).encode())
    require(set(dest.rglob("*")) == expected and obj.exists() == (candidate is not None),
            "unexpected output or provider recovery")
    print("Expected rejection", result.returncode, reason)


def omission(stderr, linker, record):
    # gold/errors.cc increments before comparing with the limit of five.
    # The retained object check still requires every site.
    prefix = f"{linker}: error: "
    if "owned" in record:
        expected = [prefix + "size .sdata", prefix + "undefined symbol 'ht_g_rand' referenced in expression",
                    prefix + "address ht_g_rand"]
        for _, _, _, offset, _ in record["incoming"]:
            site = f"retained.o(.part.text+{offset}): error: "
            expected.extend([prefix + "small-data section too large; lower small-data size limit (see option -G)",
                             site + "relocation overflow: 7 against 'ht_g_rand'",
                             site + "undefined reference to 'ht_g_rand'"])
        require(stderr.splitlines() == expected, f"unexpected omission diagnostics: {stderr}")
        return
    expected = [prefix + "size .text"]
    for name in mixed.exports(record):
        expected += [prefix + f"undefined symbol '{name}' referenced in expression", prefix + f"address {name}"]
    seen = Counter()
    for site, _, index, *_ in record["incoming"]:
        seen[index] += 1
        if seen[index] >= 5:
            continue
        pc = int(site, 16)
        lo, hi = (int(x, 16) for x in record.get("va", ("18de88", "18e048")))
        part, offset = ("pre", pc-0x100000) if pc < lo else ("post", pc-hi)
        name = record["symbols"][index][1]
        expected.append(f"retained.o(.{part}+{offset:#x}): error: undefined reference to '{name}'")
    require(stderr.splitlines() == expected, f"unexpected omission diagnostics: {stderr}")


def omission_map(positive, record):
    """Predict the whole diagnostic map from the pinned positive map."""
    excluded = {str(OBJ), "gcc2_compiled.", "__gnu_compiled_c", *mixed.exports(record)}
    lines = positive.splitlines(keepends=True)
    kept = "".join(line for line in lines if not line.strip() or line.split()[-1] not in excluded)
    # Removing the body moves .post by 448 bytes. Gold also loses two local
    # markers (two ELF32 symbols and 32 bytes of strings in this link).
    return (kept.replace("0x22df14", "0x22dd54").replace("0x0018e048", "0x0018de88")
            .replace("0x95850", "0x95830").replace("0x5d74f", "0x5d72f"))


def link(base, linker, record, candidate, evidence, case=None):
    """Replay only the fixed Gold invocation with the measured mutant, or no provider."""
    obj = case.obj if case else OBJ
    dest = base / ("omitted" if candidate is None else "causal")
    work = dest / "mixed"
    dest.mkdir()
    work.mkdir()
    files = select(base, dest, candidate, evidence, case)
    positive = base / "positive"
    paths = [work / name for name in ("retained.o", "mixed.ld", "local.ver")]
    if not case:
        (dest / "control").mkdir()
        paths.append(dest / "control/data.o")
    for path in paths:
        src = positive / path.relative_to(dest)
        evidence[path] = mixed.create(path, mixed.pin(src, evidence[src][0]))
    args = mixed.gold_args(linker, obj, record)
    if candidate is None:
        args.remove(obj)
    else:
        require(obj.read_bytes() == candidate, "selected object")
        paths.append(obj)
    inputs = {p: files[p] if p == obj else evidence[p] for p in paths}
    inputs.update(mixed.snapshot([linker]))
    manifest = dest / "inputs.sha256"
    evidence[manifest] = mixed.create(manifest, mixed.manifest(inputs).encode())
    mixed.inventory(work, evidence)
    outputs = [work / "mixed.map"]
    if candidate is not None:
        outputs.append(work / "mixed.elf")
    with gold.authenticated(linker) as fd:
        result = run(work, args, evidence, outputs=outputs, executable=f"/proc/self/fd/{fd}",
                     pass_fds=(fd,), env={"LC_ALL": "C"})
    mixed.inventory(obj.parent, files)
    mixed.recheck(inputs)
    if candidate is None:
        require(result.returncode == 1 and not result.stdout and not obj.exists() and not (work / "mixed.elf").exists(),
                f"wrong omission failure: {result.stderr}")
        omission(result.stderr, linker, record)
        if case:
            mixed.pin(work / "mixed.map", case.omitted)
            print("Expected Gold omission failure", result.returncode)
            return
        map_pin = READER_MAP if inputs[linker][0] == gold.READER else MAP
        expected = omission_map(mixed.pin(positive / "mixed/mixed.map", map_pin).decode(), record)
        mixed.witness(work / "mixed.map", expected.encode())
        mapping = (work / "mixed.map").read_text()
        require(str(obj) not in mapping and ".text 0x00100000 0x22dd54" in " ".join(mapping.split()),
                "omission did not remove exactly 448 bytes")
        print("Expected Gold omission failure", result.returncode)
        return
    require(result.returncode == 0 and not result.stdout and not result.stderr, f"Gold: {result.stderr}")
    return work


def package(folder, split, raw, layout, mutant, evidence, case=None):
    packed = rebuild.package(split, raw, layout)
    preserved(raw, packed)
    path = folder / "experimental.elf"
    evidence[path] = mixed.create(path, packed)
    log = io.StringIO()
    with contextlib.redirect_stdout(log):
        status = rebuild.compare(RETAIL, packed, raw)
    report = log.getvalue()
    log_path = folder / "validation.log"
    evidence[log_path] = mixed.create(log_path, report.encode())
    print(folder, report, sep="\n")
    change = "code .text: 1 bytes, first file offset 0x8eed4, 80 -> 7f\n"
    if case:
        off, old, new = case.image_delta
        change = f"{case.kind} {case.record['expected_output']}: 1 bytes, first file offset {off:#x}, {old:02x} -> {new:02x}\n"
    verdict = "FAIL" if mutant else "PASS"
    expected = ("linked.elf: " + change + change if mutant else "")
    expected += f"A {verdict} (PT_LOAD and allocated sections)\n"
    expected += f"B {verdict} (3208684 bytes, SHA-1 {hashlib.sha1(packed).hexdigest()})\n"
    require(status == int(mutant) and report == expected, "unexpected A/B verdict or diagnostic")
    return packed


def verify_link(base, record, retail, original, candidate, work, evidence, reader):
    positive = base / "positive"
    ref = positive / "mixed"
    split = positive / "split"
    layout = [rebuild.Section(**row) for row in json.loads((split / "layout.json").read_bytes())]
    require(layout == rebuild.sections(retail), "split layout")
    good = mixed.pin(ref / "mixed.elf", RAW)
    bfd = (positive / "control/linked.elf").read_bytes()
    mixed.check_raw(good, retail, bfd)
    require(good[0x8ee88:0x8f048] == original[56:504], "positive body")
    raw = (work / "mixed.elf").read_bytes()
    rebuild.check_link(raw, layout)
    delta(good, raw, 0x8eed4)
    require(raw[0x8ee88:0x8f048] == candidate[56:504], "mutant body")
    try:
        mixed.check_raw(raw, retail, bfd)
    except rebuild.LayoutError as exc:
        require(str(exc) == "mixed program header, padding or stored load bytes", str(exc))
        print("Expected raw rejection", exc)
    else:
        raise ValueError("mutant passed raw identity")
    loaded = [s for s in layout if s.loaded]
    text = loaded[0]
    mapping = mixed.pin(work / "mixed.map", READER_MAP if reader else MAP)
    mixed.check_map(mapping.decode(), OBJ, loaded, record, reader=reader)
    code = retail[text.offset:text.offset + text.size]
    mixed.check_retained((work / "retained.o").read_bytes(), code, record, loaded)
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", (ref / "retained.s").read_text(), re.M))
    # Check structure against the independently measured compiler body. No ELF is edited.
    expected = code[:0x8de88] + candidate[56:504] + code[0x8e048:]
    edges = mixed.check_provider(raw, expected, candidate[56:504], record, labels)
    evidence[work / "edges.tsv"] = mixed.write_edges(work, edges)
    mixed.pin(work / "edges.tsv", EDGES)
    packed = package(ref, split, good, layout, False, evidence)
    require(packed == retail, "positive identity")
    delta(packed, package(work, split, raw, layout, True, evidence), 0x8eed4)


def inventory(base, evidence, empty=(), *, metadata_only=False):
    """Derive every directory from required paths, including empty rejection outputs."""
    folders = {base}
    for folder in {p.parent for p in evidence} | set(empty):
        while folder not in folders:
            require(base in folder.parents, f"outside evidence directory: {folder}")
            folders.add(folder)
            folder = folder.parent
    for folder in sorted(folders):
        children = [p for p in folders if p.parent == folder]
        mixed.inventory(folder, evidence, children, metadata_only=metadata_only)


def control_reference(record, retail, gas, case=None):
    """Measure the deterministic inputs first. Never rebuild or repair a delivery."""
    print("Building independent split, BFD and retained assembly reference")
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp).resolve()
        split = root / "split"
        files = mixed.control_build(RETAIL, ROOT / "tools/symbol_addrs_all.txt", split, root / "control")
        layout = [s for s in rebuild.sections(retail) if s.loaded]
        work = root / "mixed"
        work.mkdir()
        generated = {
            "local.ver": b"{ local: gcc2_compiled.; __gnu_compiled_c; };\n",
            "mask.bin": (split / "mask.bin").read_bytes(),
            "mixed.ld": mixed.script(layout, case.obj if case else OBJ, record).encode(),
            "retained.s": mixed.assembly(split, record).encode(),
        }
        assembled = {work / name: mixed.create(work / name, data) for name, data in generated.items()}
        _, assembled[work / "as.log"] = mixed.execute(work, "as", gas)
        assembled[work / "retained.o"] = mixed.witness(work / "retained.o")
        files.update(sorted(assembled.items()))
        mixed.recheck(files)
        return {p.relative_to(root): stamp[0] for p, stamp in files.items()}


def receive(positive, linker, external, reference, gas, case=None):
    """Reconstruct ordered manifests without interpreting paths from disk."""
    obj = case.obj if case else OBJ
    work = positive / "mixed"
    checker = positive / "checker.sha256"
    for path in external:
        require(path.is_file(), f"missing stage 3 input: {path}")
        require(str(path).splitlines() == [str(path)],
                f"invalid manifest path: {path!r}")
    mixed.recheck(external)
    saved = {checker: mixed.witness(checker, mixed.checker_inputs(ROOT, obj).encode())}
    mixed.pin(checker, case.checker if case else mixed.INPUTS)
    before = external | saved
    for name, digest in rebuild.PINS.items():
        path = Path(name)
        mixed.pin(path, digest)
        before.update(mixed.snapshot([path]))
    for name, digest in reference.items():
        path = positive / name
        saved[path] = mixed.witness(path)
        require(saved[path][0] == digest, f"independent control mismatch: {path}")
    before.update(saved)
    path = positive / "before.sha256"
    saved[path] = mixed.witness(path, mixed.manifest(before).encode())
    outputs = {work / n: mixed.witness(work / n) for n in
               ("mixed.map", "mixed.elf", "gold.log", "commands.jsonl", "edges.tsv")}
    saved.update(outputs)
    path = positive / "after.sha256"
    saved[path] = mixed.witness(path, mixed.manifest(outputs).encode())
    commands = "".join(json.dumps(dict(argv=list(map(str, argv)), exit=0)) + "\n"
                       for argv in (gas, mixed.gold_args(linker, obj, case.record if case else None)))
    mixed.witness(work / "commands.jsonl", commands.encode())
    mixed.witness(work / "gold.log", b"")
    pins = case.products if case else (RAW, MAP, EDGES)
    if external[linker][0] == gold.READER:
        pins = pins[0], case.reader_map if case else READER_MAP, pins[2]
    for name, digest in zip(("mixed.elf", "mixed.map", "edges.tsv"), pins, strict=True):
        mixed.pin(work / name, digest)
    inventory(positive, saved)
    return saved


def experiment(base, linker, report):
    mixed.inventory(base, {})
    require(toolchain.cache_dir() == CACHE and CACHE.resolve() == CACHE, "requires the qualified checker cache")
    tools = ROOT / "tools"
    external = mixed.snapshot([RETAIL, tools / "symbol_addrs_all.txt", tools / "matched.tsv",
                               tools / "drawof.json", report.resolve(), OBJ, linker])
    inputs = {p: stamp for p, stamp in external.items() if p != OBJ}
    inputs.update(mixed.snapshot([ROOT / ownership.SOURCE, report]))
    record = json.loads(mixed.pin(ROOT / "tools/drawof.json", mixed.RECORD))
    retail = rebuild.reference(RETAIL)
    original = mixed.pin(OBJ, record["object_sha256"])
    mixed.pin(report, mixed.CHECK)
    gas = [rebuild.AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
           "--fatal-warnings", "-o", "retained.o", "retained.s"]
    reference = control_reference(record, retail, gas)
    args = [sys.executable, ROOT / "tools/kl2build.py", "stage3", "--gold", linker, "--check", report]
    positive = base / "positive"
    evidence = {}
    result = run(base, [*args, "--out", positive], evidence)
    print(result.stdout, end="")
    if result.returncode == 2:
        raise OSError(result.stderr)
    require(result.returncode == 0 and not result.stderr and result.stdout.endswith("Stage 3 raw ELF PASS\n"),
            f"positive stage 3 failed: {result.stderr}")
    evidence.update(receive(positive, linker, external, reference, gas))
    candidate, compiled = compile_pair(base, record, original, retail)
    evidence.update(compiled)
    admission(base, args, "changed", candidate, evidence)
    admission(base, args, "missing", None, evidence)
    admission(base, args, "stale-report", original, evidence)
    admission(base, args, "stale-input", original, evidence)
    mixed.recheck(inputs)
    empty = [base / n / "mixed" for n in ("changed", "missing", "stale-report", "stale-input")]
    inventory(base, evidence, empty)
    link(base, linker, record, None, evidence)
    work = link(base, linker, record, candidate, evidence)
    verify_link(base, record, retail, original, candidate, work, evidence, external[linker][0] == gold.READER)
    mixed.recheck(inputs)
    require(OBJ.read_bytes() == candidate, "provider changed after link")
    publish(base, evidence, empty)


def publish(base, evidence, empty=()):
    """Only promote the verified bytes, with a final membership and identity pass."""
    pending = base / "complete.tmp"
    try:
        inventory(base, evidence, empty, metadata_only=True)
        content = mixed.manifest(dict(sorted(evidence.items()))).encode()
        saved = evidence | {pending: mixed.create(pending, content)}
        inventory(base, saved, empty)
        inventory(base, saved, empty, metadata_only=True)
    except ValueError as exc:
        raise ValueError(f"invalid evidence: {exc}") from exc
    pending.rename(base / "complete.sha256")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gold", required=True, type=Path)
    parser.add_argument("--check", required=True, type=Path)
    args = parser.parse_args()
    try:
        folder = ROOT / "local/phase3b-research"
        require(folder.resolve() == folder, "redirected research folder")
        base = Path(tempfile.mkdtemp(prefix="stage3.stage4.", dir=folder))
        print("Private evidence", base, flush=True)
        experiment(base, args.gold.absolute(), args.check.absolute())
    except (OSError, subprocess.CalledProcessError, toolchain.ToolchainError, binary.BinaryError) as exc:
        print(f"stage4 environment: {exc}", file=sys.stderr)
        return 2
    except (ValueError, rebuild.LayoutError) as exc:
        print(f"stage4 failed: {exc}", file=sys.stderr)
        return 1
    print("Stage 4 negative tests PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
