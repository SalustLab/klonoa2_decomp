"""Opt-in Gold checkpoint. Prepare fresh checker inputs, then link from a pinned receipt."""
import argparse
import hashlib
import io
import json
import re
import struct
import subprocess
import sys
from collections import Counter
from dataclasses import astuple, replace
from pathlib import Path

from elftools.elf.elffile import ELFFile

import kl2
import stage9a
from kl2lib import batch, binary, compare, gold, mixed, progress, rebuild, toolchain
from kl2lib.ownership import require
from stage4 import RETAIL, ROOT
from stage8 import original

# A positive selection for the extra compiler pass. Every other source
# still goes through the complete-object path. Digest all admitted names
# so a new failure cannot silently shrink this checkpoint.
SECTIONED = frozenset("src/"+s for s in """
    abe/ab_2caae8.cc abe/ab_2cbfd0.cc abe/ab_exp01.cc abe/ab_hamon_a.cc abe/ab_init.cc
    abe/ab_kazedama_b.cc abe/ab_lightning_a.cc abe/ab_pteff.cc abe/ab_taki_a.cc abe/ab_taki_b.cc
    abe/ab_util.cc harada/h_vpm2.c harada/hr_prm.c nakano/gimmick/bigrock.c nakano/gimmick/gussys.c
    nakano/gimmick/hpobj.c nakano/gimmick/pendulum.c nakano/gimmick/viking.c
    nakano/light.c nakano/popuka.c nakano/raycrs.c nakano/route.c okanoyo/okcam.c okanoyo/okgmain.c
    okanoyo/okzdraw.c okanoyo/okzklo.c taka/taka_ot.cc taka/taka_spr.cc
    taka/tk_2de630.cc taka/tk_ssmk.cc taka/tk_startplate.cc
    taka/tk_wave.cc taka/tk_wpole.cc take/motsys.c take/sfxcalc.c take/title.c vtusr/taro/taro_movie.c
""".split())
MEMBERS = "37781472f54291a956b9b5aaa5dfcacf158a1dabbb4fc7ede284941277c85b76"
# Stage 28A left this provisional eight-byte suffix in the retained image.
RESERVED = frozenset({"src/abe/ab_particle_model.cc"})
PHASE = "c6054e71b9566d61453250da59f64f2698a2ad3fae8232b28081fde1c52c1c6d"
COMPILER = "fd48eefa0a680dba3f31b96006272b3197ba3c042ac97c30c675e75979dfba68"


def membership(sources, pin):
    names = "".join(s+"\n" for s in sorted(sources))
    actual = hashlib.sha256(names.encode()).hexdigest()
    require(actual == pin, f"changed Gold membership ({actual})")


def candidates(rows):
    return [r for r in rows if r["source"] not in RESERVED]


def bindings(obj, keep):
    """Find direct calls and entry pointers from live sections into retained code."""
    names = set()
    for section, body in obj.sections.items():
        if section not in batch.POINTER_SECTIONS and not (section.startswith(".text.") and section[6:] in keep):
            continue
        for r in body.relocs:
            sym = r.symbol
            if not sym.section or not sym.section.startswith(".text.") or sym.section[6:] in keep:
                continue
            name = batch.identifier(sym.section[6:])
            definitions = [s for s in obj.symbols if s.kind == "func" and s.name == name]
            require(re.fullmatch(r"[A-Za-z_]\w*", name, re.ASCII) and len(definitions) == 1
                    and definitions[0].section == sym.section and not definitions[0].value
                    and sym.kind == "section" and sym.local and not sym.value
                    and 0 <= r.offset <= body.size-4 and not r.offset % 4
                    and batch.reference_word(r.type, struct.unpack_from("<I", body.data, r.offset)[0], section),
                    f"unsupported skipped reference in {section}")
            names.add(name)
    return "".join(f".weak {name}\n" for name in sorted(names)).encode()


def unchanged(plain, bound, directives):
    """Check the second assembly changed only linkage and the corresponding REL symbol indices."""
    require(plain.sections.keys() == bound.sections.keys() and plain.gp0 == bound.gp0, "changed section set")
    changed = set()
    for name, before in plain.sections.items():
        after = bound.sections[name]
        require((before.size, before.data) == (after.size, after.data)
                and len(before.relocs) == len(after.relocs), f"changed section {name}")
        for a, b in zip(before.relocs, after.relocs):
            if a == b:
                continue
            target = batch.identifier(b.symbol.name)
            require(a.offset == b.offset and a.type == b.type and a.symbol.local
                    and a.type in (compare.R_MIPS_26, compare.R_MIPS_HI16, compare.R_MIPS_LO16, compare.R_MIPS_32)
                    and a.symbol.kind == "section" and b.symbol.kind == "func" and not b.symbol.local
                    and a.symbol.value == b.symbol.value == 0
                    and a.symbol.section == b.symbol.section == ".text."+target, "unexpected REL change")
            changed.add(target)
    require(directives == "".join(f".weak {name}\n" for name in sorted(changed)).encode(), "wrong bindings")
    expected = [replace(s, local=False) if s.kind == "func" and s.name in changed else s for s in plain.symbols]
    require(Counter(map(astuple, expected)) == Counter(map(astuple, bound.symbols)), "changed definitions")


def fresh_outputs(obj, suffix):
    require(gold.unredirected(obj.parent) and suffix in (".i", ".ii"), "unsafe native output")
    for ext in (".o", ".s", suffix, ".bind"):
        path = obj.with_suffix(ext)
        require(not path.exists() and not path.is_symlink(), f"stale native output: {path}")


def check_no_rtti(standard, variant):
    removed = batch.unused_types(standard)
    require(removed and ".rodata" not in variant.sections and standard.gp0 == variant.gp0
            and standard.sections == {**variant.sections, ".rodata": standard.sections[".rodata"]}
            and Counter(map(astuple, standard.symbols))
            == Counter(map(astuple, variant.symbols)) + Counter(map(astuple, removed)),
            "unexpected change with -fno-rtti")


def native_object(folder, root, row, entries):
    source = row["source"]
    src = Path(source)
    keep = {e.symbol for e in entries if e.source == source}
    suffix = Path(row["preprocessed"]).suffix
    require(keep and source in SECTIONED, "unrecorded native input")
    cc = toolchain.compiler_dir() / "bin/ee-gcc"
    flags = [*toolchain.FLAGS[src.suffix], *toolchain.DEFINES, *("-I"+str(root/d) for d in toolchain.INCLUDE_DIRS),
             "-ffunction-sections"]
    paths = set()

    def compile_into(directory, directives=b""):
        obj = (folder / directory / src).with_suffix(".o")
        require(gold.unredirected(obj.parent), "redirected native directory")
        obj.parent.mkdir(parents=True, exist_ok=True)
        fresh_outputs(obj, suffix)
        args = [cc, "-c", *flags, "-save-temps"]
        if directives:
            directive = obj.with_suffix(".bind")
            mixed.create(directive, directives)
            paths.add(directive)
            args.append("-Wa,"+str(directive))
        asm = obj.with_suffix(".s")
        subprocess.run([*args, root/src, "-o", obj], cwd=obj.parent, check=True, timeout=300)
        paths.update((obj, asm))
        return obj, compare.read_object(obj)

    path, obj = compile_into("sections")
    no_rtti = src.suffix == ".cc" and batch.unused_types(obj)
    if no_rtti:
        require(len(keep) == len(row["functions"]), "incomplete RTTI provider")
        flags.append("-fno-rtti")
        path, variant = compile_into("no-rtti")
        check_no_rtti(obj, variant)
        obj = variant
    pre = path.with_suffix(suffix)
    require(gold.unredirected(pre) and not pre.exists(), "unexpected preprocessed output")
    subprocess.run([cc, "-E", *flags, root/src, "-o", pre], cwd=path.parent, check=True, timeout=300)
    paths.add(pre)
    require(pre.read_bytes() == Path(row["preprocessed"]).read_bytes(), f"preprocessor drift: {source}")
    listing = path.with_suffix(".s").read_bytes()
    flagged = compare.functions_with_inline_asm(listing.decode(errors="replace"), obj, root=root,
                                               preprocessed=pre.read_text(errors="replace"),
                                               source=(root/src).read_text(errors="replace"))
    require(keep.isdisjoint(flagged), f"inline assembly in selected section: {source}")
    directives = bindings(obj, keep)
    if directives:
        require(not no_rtti, "unexpected binding with -fno-rtti")
        path, bound = compile_into("bound", directives)
        require(path.with_suffix(".s").read_bytes() == listing, "binding changed compiler assembly")
        unchanged(obj, bound, directives)
    return paths, path


def peers(units, retail):
    """Use only independently qualified peers from this build, never a previous manifest."""
    consumers, declarations, callers = set(), set(), set()
    for u in units:
        used = {(name, target) for _, _, name, target in u.relocations}
        consumers.update((s.name, s.address, s.size) for s in u.imports
                         if s.section in (".sdata", ".data", ".bss") and s.size and (s.name, s.address) in used)
        if not u.source.endswith(".cc"):
            continue
        declarations.update(u.unused)
        for fn in u.symbols:
            if fn.kind != "STT_FUNC":
                continue
            fields = [r for r in u.relocations if fn.address <= r[0] < fn.address+fn.size]
            code = retail.read(fn.address, fn.size)
            for name, addr, tail, target in batch.forwarded_arrays(code, fn.address, fields):
                obj = ELFFile(io.BytesIO(mixed.pin(Path(u.obj), u.sha256)))
                syms = obj.get_section_by_name(".symtab").get_symbol_by_name(name)
                if syms and len(syms) == 1 and syms[0]["st_shndx"] == "SHN_UNDEF" and syms[0]["st_size"]:
                    callers.add((name, addr, syms[0]["st_size"], tail, target))
    return dict(consumers=consumers, declarations=declarations, callers=callers)


def coverage(units, pieces, ledger):
    """Count actual contributions and rank unlinked ledger bodies without their span padding."""
    linked = [progress.Entry(s.address, s.name, u.source, s.size)
              for u in units for s in u.symbols if s.kind == "STT_FUNC"]
    active = set(linked)
    require(len(active) == len(linked) and active <= set(ledger), "duplicate or unrecorded function")
    size = sum(p.size for p in pieces if p.section == ".text" and p.obj != batch.RETAINED)
    bodies = sum(e.size for e in linked)
    require(size == sum(u.size for u in units if u.section == ".text")
            and size-bodies == sum(u.internal_padding for u in units), "inconsistent text accounting")
    remaining = Counter()
    for e in ledger:
        if e not in active:
            remaining[e.source] += e.size
    return size, bodies, remaining


def qualify(rows, provider, derive):
    retail = binary.Retail.load(RETAIL, binary.load_symbols(kl2.SYMBOLS))
    accepted, pending, errors = [], candidates(rows), {}
    while pending:
        evidence = peers(accepted, retail)
        failed, errors = [], {}
        for row in pending:
            try:
                accepted.append(provider(dict(row, **evidence)))
            except ValueError as exc:
                failed.append(row)
                errors[row["source"]] = str(exc)
        print(f"{len(accepted)} qualified, {len(failed)} outstanding", flush=True)
        if len(pending) == len(failed):
            break
        pending = failed
    errors.update({name: "retained partial suffix" for name in RESERVED})
    for name, error in errors.items():
        print(f"{name}: {error.removeprefix(name+': ')[:120]}")
    membership((u.source for u in accepted), MEMBERS)
    require({u.source for u in accepted if isinstance(u, batch.SectionedUnit)} == SECTIONED, "section cohort")
    graph = derive(accepted)
    units, pieces = graph[:2]
    total = retail.section(".text").size
    size, bodies, remaining = coverage(units, pieces, progress.read_ledger(kl2.LEDGER))
    print(f"Unlinked ledger bodies ({sum(remaining.values())} bytes)")
    for name, count in remaining.most_common():
        print(f"  {count:>7}  {name}")
    print(f"Plan: {size}/{total} .text bytes ({size/total:.4%}), "
          f"{bodies} in function bodies ({bodies/total:.4%}), {size-bodies} internal padding", flush=True)
    return graph, errors


def read_index(index, pin, expected):
    pins = {}
    for line in original(index, pin).decode().splitlines():
        digest, name = line.split("  ", 1)
        path = Path(name)
        require(path in expected and path not in pins and str(path) == name, f"unexpected input {name}")
        original(path, digest)
        pins[path] = digest
    require(pins.keys() == expected, "incomplete input snapshot")
    return pins


def checker_paths(rows):
    require([r["source"] for r in rows] == kl2.all_sources() and all("functions" in r for r in rows),
            "incomplete checker report")
    paths = set()
    for row in rows:
        source = Path(row["source"])
        obj = Path(row["object"])
        require(obj.is_absolute() and obj.is_relative_to(toolchain.cache_dir() / "obj")
                and obj.parts[-len(source.parts):] == source.with_suffix(".o").parts
                and row["asm"] == str(obj.with_suffix(".s"))
                and row["preprocessed"] == str(obj.with_suffix(".ii" if source.suffix == ".cc" else ".i")),
                "unexpected checker path")
        paths.update(Path(row[k]) for k in ("object", "asm", "preprocessed"))
    require(len(paths) == 3*len(rows), "duplicate checker path")
    return paths


def prepare(folder):
    require(gold.unredirected(folder) and re.fullmatch(r"/[a-zA-Z0-9_./+-]+", str(folder)), "unsafe snapshot path")
    cc = toolchain.compiler_dir()
    files = sorted(p for p in cc.rglob("*") if p.is_file())
    hashes = "".join(mixed.manifest_row(mixed.digest(f), f.relative_to(cc)) for f in files)
    require(hashlib.sha256(hashes.encode()).hexdigest() == COMPILER, "unexpected compiler installation")
    folder.mkdir()
    common = mixed.checker_inputs(ROOT).encode()
    report = folder / "check.json"
    run = subprocess.run([sys.executable, ROOT/"tools/kl2.py", "check", "--all", "--json"],
                         cwd=ROOT, capture_output=True, timeout=1800)
    require(run.returncode in (0, 1) and not run.stderr, f"checker diagnostics: {run.stderr.decode(errors='replace')}")
    report_pin = mixed.create(report, run.stdout)[0]
    rows = json.loads(run.stdout)
    paths = checker_paths(rows)
    saved = mixed.snapshot(paths)
    root = toolchain.build_root(ROOT)
    entries = progress.read_ledger(kl2.LEDGER)
    bound, no_rtti = [], []
    for row in rows:
        if row["source"] in SECTIONED:
            outputs, obj = native_object(folder, root, row, entries)
            saved.update({path: mixed.witness(path) for path in outputs})
            if obj.is_relative_to(folder/"bound"):
                bound.append(row["source"])
            if obj.is_relative_to(folder/"no-rtti"):
                no_rtti.append(row["source"])
    require(mixed.checker_inputs(ROOT).encode() == common, "changed inputs during compilation")
    mixed.recheck(saved)
    index = mixed.manifest(dict(sorted(saved.items()))).encode()
    index_pin = mixed.create(folder/"intermediates.sha256", index)[0]
    receipt = dict(checker=report_pin, index=index_pin, common=hashlib.sha256(common).hexdigest(),
                   bound=bound, no_rtti=no_rtti)
    pin = mixed.create(folder/"snapshot.json", (json.dumps(receipt, indent=2)+"\n").encode())[0]
    print(f"{len(paths)} checker files, {len(saved)-len(paths)} section inputs, "
          f"{len(bound)} bindings, {len(no_rtti)} without unused RTTI")
    print(f"Snapshot SHA-256 {pin}")


def inputs(folder, pin):
    receipt = folder/"snapshot.json"
    report = folder/"check.json"
    index = folder/"intermediates.sha256"
    data = json.loads(original(receipt, pin))
    rows = json.loads(original(report, data["checker"]))
    expected = checker_paths(rows)
    no_rtti = set(data.get("no_rtti", ()))
    require(set(data["bound"]) | no_rtti <= SECTIONED and no_rtti.isdisjoint(data["bound"]),
            "unexpected compiler variants")
    for row in rows:
        source = row["source"]
        require("native" not in row, "untrusted native path")
        if source in SECTIONED:
            obj = (folder / "sections" / source).with_suffix(".o")
            expected.update((obj, obj.with_suffix(".s")))
            if source in no_rtti:
                obj = (folder / "no-rtti" / source).with_suffix(".o")
                expected.update((obj, obj.with_suffix(".s")))
            expected.add(obj.with_suffix(Path(row["preprocessed"]).suffix))
            if source in data["bound"]:
                obj = (folder / "bound" / source).with_suffix(".o")
                expected.update((obj, obj.with_suffix(".s"), obj.with_suffix(".bind")))
            row["native"] = obj
    pins = read_index(index, data["index"], expected)
    pins.update({receipt: pin, report: data["checker"], index: data["index"]})
    return data, rows, pins


def link(folder, pin, linker, out):
    data, rows, pins = inputs(folder, pin)

    def select(report, wave):
        require(report == folder/"check.json" and wave == 1, "wrong snapshot")
        return rows, pins

    stage9a.run(folder/"check.json", linker, 1, out, stage="Sections", select=select, qualify=qualify,
                checker=data["checker"], intermediates=data["index"], common_pin=data["common"], phase_pin=PHASE,
                allow_unused=True, structured=True, assisted=True, sections=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    prepare_args = actions.add_parser("prepare", help="compile and seal inputs in a new directory")
    link_args = actions.add_parser("link", help="replay the sealed snapshot")
    for command in (prepare_args, link_args):
        command.add_argument("--snapshot", type=Path, required=True)
    link_args.add_argument("--pin", required=True)
    link_args.add_argument("--gold", type=Path, required=True)
    link_args.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    try:
        folder = args.snapshot.absolute()
        if args.action == "prepare":
            prepare(folder)
        else:
            link(folder, args.pin, args.gold.absolute(), args.out.absolute())
    except (ValueError, OSError, subprocess.SubprocessError, rebuild.LayoutError,
            toolchain.ToolchainError, progress.LedgerError, binary.BinaryError) as exc:
        sys.exit(f"Gold sections blocked: {exc}")


if __name__ == "__main__":
    main()
