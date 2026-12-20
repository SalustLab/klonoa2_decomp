"""Opt-in HT pair admission. Requires the private, pinned WSL mount namespace."""
import argparse
import hashlib
import io
import json
import os
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

import stage4
import stage7
from kl2lib import gold, mixed, rebuild, stage6
from kl2lib.ownership import require
from stage4 import RETAIL, ROOT, publish
from stage6_run import Random, Seed, compile_pair, delta

# Independent assembly and BFD reference, with paths relative to the run.
CONTROL = "94667cb242277235562002316d1c5f2f673fb812317343b764910b0a53be599c"
OMITTED = {Random: "cdc9c09cf537fffb0560e006c3818351d96db7c70f606edec6972b71921c209e",
           Seed: "e5e8fb3829cab30a039d480fc113e2ffa279784eadc1963add7786c2f33f6310"}


def receive(base, linker, report, records):
    """Reconstruct membership independently of the producer and both manifests."""
    work = base / "mixed"
    paths = [ROOT / "tools" / (c.name + ".json") for c in stage7.CASES]
    external = mixed.snapshot([RETAIL, ROOT / "tools/symbol_addrs_all.txt", ROOT / "tools/matched.tsv",
                               *paths, report, linker, Random.obj, Seed.obj, *map(Path, rebuild.PINS)])
    checks = {}
    for case in stage7.CASES:
        path = base / (case.name + ".sha256")
        checks[path] = mixed.witness(path, mixed.checker_inputs(ROOT, case.obj).encode())
        mixed.pin(path, case.checker)
    inputs = sorted((base / "split").iterdir()) + sorted(base / "control" / n for n in rebuild.OUTPUTS)
    inputs += [work / n for n in ("retained.s", "mask.bin", "mixed.ld", "local.ver", "as.log", "retained.o")]
    control = {p: mixed.witness(p) for p in inputs}
    rows = mixed.manifest({p.relative_to(base): v for p, v in control.items()})
    require(len(inputs) == 73 and hashlib.sha256(rows.encode()).hexdigest() == CONTROL, "control inventory")
    stage7.receipt(base / "before.sha256", external | checks | control)
    cmd = mixed.gold_args(linker, Random.obj, records[0]) + [Seed.obj]
    transcript = "".join(json.dumps(dict(argv=list(map(str, argv)), exit=0)) + "\n" for argv in (stage7.GAS, cmd))
    outputs = {work / n: mixed.witness(work / n) for n in
               ("mixed.map", "mixed.elf", "gold.log", "commands.jsonl", "edges.tsv")}
    mixed.witness(work / "commands.jsonl", transcript.encode())
    mixed.witness(work / "gold.log", b"")
    for filename, pin in (("mixed.map", stage7.MAP), ("mixed.elf", stage7.RAW), ("edges.tsv", stage7.EDGES)):
        mixed.pin(work / filename, pin)
    stage7.receipt(base / "after.sha256", outputs)


def data_errors(linker):
    prefix = f"{linker}: error: "
    rows = [prefix + "size .sdata", prefix + "undefined symbol 'ht_g_rand' referenced in expression",
            prefix + "address ht_g_rand"]
    for offset, func in ((12, "htInitRand"), (20, "htInitRand"), (24, "htGetRand"), (56, "htGetRand")):
        site = f"{Random.obj}:function {func}:(.text+{offset:#x}): error: "
        rows.extend([prefix + "small-data section too large; lower small-data size limit (see option -G)",
                     site + "relocation overflow: 7 against 'ht_g_rand'", site + "undefined reference to 'ht_g_rand'"])
    return rows


def view(base, folder, selected, mode, evidence):
    """Install just the two archived triples at their original paths in a fresh namespace."""
    folder.mkdir()
    stage4.fresh_cache(folder, evidence)
    parent = Random.obj.parent
    parent.mkdir(parents=True)
    files = {}
    for case in stage7.CASES:
        for ext in (".o", ".s", ".i"):
            path = case.obj.with_suffix(ext)
            if case == selected and ext == ".o" and mode in ("missing", "omit", "absolute"):
                continue
            changed = case == selected and (mode == "causal" or (mode, ext) in (("changed", ".o"), ("stale", ".i")))
            src = base / case.name / ("mutant" if changed else "clean") / path.name
            files[path] = mixed.create(path, mixed.pin(src, evidence[src][0]))
    stage4.run(folder, ["/usr/bin/mount", "-n", "-o", "remount,ro", stage4.CACHE / "obj"], evidence).check_returncode()
    require(os.statvfs(parent).f_flag & os.ST_RDONLY, "writable provider view")
    mixed.inventory(parent, files)
    evidence[folder / "view.sha256"] = mixed.create(folder / "view.sha256", mixed.manifest(files).encode())
    return files


def refuse(folder, case, mode, report, evidence):
    paths = [ROOT / "tools" / (c.name + ".json") for c in stage7.CASES]
    reason = {"missing": f"missing or redirected provider: {case.obj}", "changed": f"{case.obj}: SHA-256 mismatch",
              "stale": f"{folder / (case.name + '.sha256')}: SHA-256 mismatch"}[mode]
    try:
        stage7.providers(folder, json.loads(mixed.pin(report, mixed.CHECK)), paths, {})
    except ValueError as exc:
        require(str(exc) == reason, str(exc))
        print("Rejected", reason)
    else:
        raise ValueError(f"accepted {mode} {case.name}")
    for c in stage7.CASES:
        if c == case and mode != "stale":
            break
        path = folder / (c.name + ".sha256")
        evidence[path] = mixed.witness(path, mixed.checker_inputs(ROOT, c.obj).encode())
        if c == case:
            break


def trial(base, linker, folder, case, mode, records, retail, files, evidence):
    ref, work = base / "mixed", folder / "mixed"
    work.mkdir()
    args = mixed.gold_args(linker, Random.obj, records[0]) + [Seed.obj]
    if mode in ("omit", "absolute"):
        args.remove(case.obj)
    if mode == "duplicate":
        args.append(case.obj)
    for name in ("retained.o", "mixed.ld", "local.ver"):
        content = mixed.pin(ref / name, evidence[ref / name][0])
        if name == "mixed.ld" and mode == "absolute":
            text = content.decode().replace(f'"{Seed.obj}"(.text) ', "").replace(f'"{Seed.obj}"(.sdata)', "LONG(0);")
            content = (text + "\nht_g_rand = 0x3fa804;\n").encode()
        if name == "mixed.ld" and mode == "overlap":
            content = content.replace(b".sdata 0x3fa280", b".sdata 0x3fa200")
        evidence[work / name] = mixed.create(work / name, content)
    inputs = {p: stamp for p, stamp in evidence.items() if p.parent == work}
    inputs.update(mixed.snapshot([linker, *(c.obj for c in stage7.CASES if c.obj in args)]))
    path = folder / "inputs.sha256"
    evidence[path] = mixed.create(path, mixed.manifest(inputs).encode())
    out = work / "mixed.elf"
    mapping = work / "mixed.map"
    success = mode in ("causal", "absolute")
    with gold.authenticated(linker, reader=True) as fd:
        result = stage4.run(work, args, evidence, outputs=[mapping, out] if success else [mapping],
                            executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), env={"LC_ALL": "C"})
    stage7.receipt(path, inputs)
    mixed.inventory(Random.obj.parent, files)
    require(result.returncode == int(not success) and not result.stdout and out.exists() == success,
            f"unexpected {mode} outcome: {result.stderr}")
    if mode == "omit":
        mixed.pin(mapping, OMITTED[case])
        if case == Random:
            stage4.omission(result.stderr, linker, records[0])
        else:
            require(result.stderr.splitlines() == data_errors(linker), "wrong data omission diagnostics")
    elif mode == "duplicate":
        name = "htInitRand" if case == Random else "ht_g_rand"
        require(f"multiple definition of '{name}'" in result.stderr and "STB_LOCAL" not in result.stderr,
                "wrong duplicate diagnostics")
    elif mode == "overlap":
        require("address of section '.sdata' moves backward" in result.stderr, "wrong overlap diagnostics")
    elif mode == "absolute":
        raw = out.read_bytes()
        require(not result.stderr and raw[52:rebuild.END] == retail[52:rebuild.END], "ABS control load")
        storage = next(s for s in rebuild.sections(retail) if s.name == ".sdata")
        try:
            stage6.definition(ELFFile(io.BytesIO(raw)), records[1]["owned"], storage,
                              retail[storage.offset:storage.offset+storage.size], linked=True)
        except ValueError as exc:
            require(str(exc) == "wrong data provider", str(exc))
        else:
            raise ValueError("accepted absolute substitute")
    else:
        require(mode == "causal" and not result.stderr, "wrong causal diagnostics")
        raw = out.read_bytes()
        delta(mixed.pin(ref / "mixed.elf", stage7.RAW), raw, case.image_delta)
        layout = rebuild.sections(retail)
        rebuild.check_link(raw, layout)
        off, _, new = case.image_delta
        expected = retail[:off] + bytes([new]) + retail[off+1:]
        evidence[work / "edges.tsv"] = stage7.contributions(work, ref / "retained.s", records, expected, raw)
        packed = stage4.package(work, base / "split", raw, layout, True, evidence, case)
        delta(retail, packed, case.image_delta)
    print("Verified", mode, case.name)


def check_sources(base):
    """Recheck both source trees and tool inputs after the last private compile."""
    for case in stage7.CASES:
        obj = base / case.name / "clean" / case.obj.name
        receipt = mixed.pin(base / (case.name + ".sha256"), case.checker)
        require(mixed.checker_inputs(ROOT, obj).encode() == receipt, "changed checker inputs")


def experiment(base, linker, report):
    with gold.authenticated(linker, reader=True):
        require(stage4.toolchain.cache_dir() == stage4.CACHE, "wrong checker cache")
    external, evidence, records = stage7.attempt(base, linker, report)
    receive(base, linker, report, records)
    stage4.inventory(base, evidence)
    retail = rebuild.reference(RETAIL)
    work = base / "mixed"
    packed = stage4.package(work, base / "split", mixed.pin(work / "mixed.elf", stage7.RAW),
                            rebuild.sections(retail), False, evidence)
    require(retail == packed, "retail identity")
    predictions = {c.name: dict(object=c.object_delta, raw_and_packed=c.image_delta) for c in stage7.CASES}
    path = base / "predictions.json"
    evidence[path] = mixed.create(path, (json.dumps(predictions) + "\n").encode())
    originals = {case: mixed.pin(case.obj, record["object_sha256"])
                 for case, record in zip(stage7.CASES, records, strict=True)}
    mixed.recheck(external)
    for case, record in zip(stage7.CASES, records, strict=True):
        case.record = record
        (base / case.name).mkdir()
        compile_pair(base / case.name, case, originals[case], evidence)
    for case in stage7.CASES:
        for mode in ("missing", "changed", "stale", "omit", "duplicate", "causal", "absolute", "overlap"):
            if mode in ("absolute", "overlap") and case != Seed:
                continue
            folder = base / f"{case.name}-{mode}"
            files = view(base, folder, case, mode, evidence)
            if mode in ("missing", "changed", "stale"):
                refuse(folder, case, mode, report, evidence)
            else:
                trial(base, linker, folder, case, mode, records, retail, files, evidence)
            mixed.inventory(Random.obj.parent, files)
    mixed.recheck({p: v for p, v in external.items() if p not in (Random.obj, Seed.obj)})
    check_sources(base)
    publish(base, evidence)
    print("Stage 7 pair checks PASS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("--out", "--gold", "--check"):
        parser.add_argument(flag, required=True, type=Path)
    args = parser.parse_args()
    try:
        experiment(args.out.absolute(), args.gold.absolute(), args.check.absolute())
    except (OSError, ValueError, rebuild.LayoutError, stage4.toolchain.ToolchainError) as exc:
        sys.exit(f"stage 7 failed: {exc}")
