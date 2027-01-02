#!/usr/bin/env python3
"""Klonoa 2 matching tools. Workflow in AGENTS.md; `tools/kl2.py COMMAND -h` for each command.

  setup                      install the compiler, extract the retail ELF from game/*.iso
  check SRC... [-f NAME]     compile translation units and compare their functions with retail
  check --all                the same for every source file (baseline report)
  verify                     re-prove every function in tools/matched.tsv (regression gate)
  progress                   matched functions and bytes, from tools/matched.tsv
  asm NAME|0xADDR            disassemble a retail function
  demo-align                 pair Demo Disc 2.3 functions with retail's (local files, see docs/status.md)
  prs-align                  index the Phantasy Reverie Series port's declarations (local files, docs/research.md)

On Windows the command runs itself inside WSL (the compiler is a Linux binary).
Exit status: 0 success, 1 something was not proven or did not verify, 2 usage or environment error.
"""

import argparse
import json
import os
import posixpath
import subprocess
import sys
from collections import Counter
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
ELF = REPO / "game" / "SLUS_201.51"
SYMBOLS = REPO / "tools" / "symbol_addrs_all.txt"  # named functions plus every func_XXXXXXXX boundary
LEDGER = REPO / "tools" / "matched.tsv"
DEMO = REPO / "local" / "demo"  # ignored by Git: the demo's MAIN.ELF and what is extracted from it
PRS = REPO / "local" / "prs"  # ignored by Git: the port's Assembly-CSharp.dll and ILSpy's output of it
REQUIREMENTS = REPO / "tools" / "requirements.txt"
RELOC_NAMES = {2: "R_MIPS_32", 4: "R_MIPS_26", 5: "R_MIPS_HI16", 6: "R_MIPS_LO16", 7: "R_MIPS_GPREL16",
               8: "R_MIPS_LITERAL"}


class Fail(Exception):
    """Usage or environment problem: exit status 2."""


# --- Environment ---------------------------------------------------------------------------------

def _enter_venv(argv: list[str]):
    """Re-run inside the tools' virtualenv, which `setup` creates."""
    from kl2lib.toolchain import cache_dir
    venv = cache_dir() / "venv"
    python = venv / "bin" / "python"
    if Path(sys.prefix).resolve() == venv.resolve():
        return
    if argv[:1] == ["setup"]:
        # --clear: a venv left half-made by a failed attempt has python but no pip
        if not (venv / "bin" / "pip").exists() and \
                subprocess.run([sys.executable, "-m", "venv", "--clear", str(venv)]).returncode:
            raise Fail("cannot create the virtualenv (Debian/Ubuntu: sudo apt-get install python3-venv)")
        if subprocess.run([str(python), "-m", "pip", "install", "-q", "-r", str(REQUIREMENTS)]).returncode:
            raise Fail(f"pip could not install {REQUIREMENTS.relative_to(REPO)} (behind a proxy, set HTTPS_PROXY)")
    elif not python.exists():
        raise Fail("run `python3 tools/kl2.py setup` first")
    os.execv(python, [str(python), str(Path(__file__).resolve()), *argv])


def load_retail():
    from kl2lib import binary
    if not ELF.exists():
        raise Fail(f"{ELF.relative_to(REPO)} is missing; run `tools/kl2.py setup` (see game/README.md)")
    return binary.Retail.load(ELF, binary.load_symbols(SYMBOLS))


def source_arg(text: str) -> str:
    path = Path(text.replace("\\", "/"))
    try:  # normpath folds "src/../x" so it cannot leave src/
        rel = posixpath.normpath((path.resolve().relative_to(REPO) if path.is_absolute() else path).as_posix())
    except ValueError:  # an absolute path outside the repository
        rel = ""
    if not rel.startswith("src/") or path.suffix not in (".c", ".cc") or not (REPO / rel).is_file():
        raise Fail(f"{text}: expected an existing src/**/*.c or *.cc file")
    return rel


def function_arg(text: str) -> str:
    """A -f value: NAME, 0xADDRESS or NAME=0xADDRESS, rejected at once if an address is not hex."""
    name, _, address = text.partition("=")
    try:
        if address:
            int(address, 16)
        if name.lower().startswith("0x"):
            int(name, 16)
    except ValueError:
        raise argparse.ArgumentTypeError(f"{text!r}: the address is not a hex number") from None
    return text


def all_sources() -> list[str]:
    return sorted(p.relative_to(REPO).as_posix() for p in (REPO / "src").rglob("*") if p.suffix in (".c", ".cc"))


def compile_and_check(src: str, root: Path, retail, pins: dict[str, int]):
    """(compiled, object, results) for one translation unit; raises CompileError when it does not compile."""
    from kl2lib import compare, toolchain
    compiled = toolchain.compile_source(REPO, src, root)
    obj = compare.read_object(compiled.obj)
    output = compiled.asm.read_text(errors="replace")
    preprocessed = compiled.preprocessed.read_text(errors="replace") if "#APP" in output else ""
    source = (root / src).read_text(errors="replace") if preprocessed else ""
    asm = compare.functions_with_inline_asm(output, obj, root=root, preprocessed=preprocessed,
                                            source=source, source_path=src)
    return compiled, obj, compare.check_object(obj, retail, pins, asm)


# --- Output --------------------------------------------------------------------------------------

def _result_json(r) -> dict:
    from kl2lib.compare import demangle
    return {"symbol": r.symbol, "name": demangle(r.symbol) or r.symbol,
            "address": None if r.address is None else f"0x{r.address:08X}", "size": r.size, "status": r.status,
            "inline_asm": r.inline_asm, "differing_words": len(r.diffs), "notes": r.notes,
            "diffs": {f"0x{k:X}": v for k, v in sorted(r.diffs.items())}}


def _result_line(r) -> str:
    from kl2lib.compare import demangle
    where = "??????????" if r.address is None else f"0x{r.address:08X}"
    text = f"{r.status:<7} {where}  {demangle(r.symbol) or r.symbol}  ({r.size} bytes)"
    if r.diffs:
        text += f"  {len(r.diffs)} word(s) differ"
    if r.inline_asm:
        text += "  [inline asm: not counted as decompiled]"
    notes = r.notes + [f"+0x{k:X}: {v}" for k, v in sorted(r.diffs.items()) if v != "instruction"]
    return "\n".join([text, *(f"          {n}" for n in notes)])


def _disasm(data: bytes, offset: int, vram: int) -> str:
    import rabbitizer
    if offset + 4 > len(data):
        return ""
    word = int.from_bytes(data[offset:offset + 4], "little")
    return rabbitizer.Instruction(word, vram=vram, category=rabbitizer.InstrCategory.R5900).disassemble()


def render_diff(obj, r, retail) -> str:
    """Candidate and retail side by side; * marks the words that differ."""
    func = next(s for s in obj.symbols if s.kind == "func" and s.name == r.symbol)
    sec = obj.sections[func.section]
    code = sec.data[func.value:func.value + func.size]
    target = retail.read(r.address, retail.function_at[r.address].span) or b""
    relocs = {x.offset - func.value: x for x in sec.relocs if func.value <= x.offset < func.value + func.size}
    rows = [f"  {'offset':>6}  {'candidate':<52}  retail"]
    for i in range(0, max(len(code), len(target)), 4):
        mine = _disasm(code, i, r.address + i)
        if i in relocs:
            mine += f"  [{RELOC_NAMES.get(relocs[i].type, relocs[i].type)} {relocs[i].symbol.name}]"
        rows.append(f"{'*' if i in r.diffs else ' '} {i:6X}  {mine:<52}  {_disasm(target, i, r.address + i)}")
    return "\n".join(rows)


def _summary(report: list[dict], link: list[str]) -> str:
    from kl2lib.compare import DIFFER, ERROR, EXACT
    compiled = [e for e in report if "error" not in e]
    funcs = [f for e in compiled for f in e["functions"]]
    count = Counter(f["status"] for f in funcs)
    asm = sum(1 for f in funcs if f["status"] == EXACT and f["inline_asm"])
    lines = [f"{e['source']}: " + ("does not compile" if "error" in e else
             f"{sum(f['status'] == EXACT for f in e['functions'])}/{len(e['functions'])} EXACT") for e in report]
    lines += ["", f"sources: {len(compiled)} of {len(report)} compile",
              f"functions: {count[EXACT]} EXACT ({asm} of them with inline asm), {count[DIFFER]} DIFFER, "
              f"{count[ERROR]} ERROR"]
    claims = Counter(f["address"] for f in funcs if f["status"] == EXACT)
    lines += [f"several sources are EXACT at {a}: count it once" for a, n in sorted(claims.items()) if n > 1]
    if link:
        lines += ["", "a link would reject (not checked per function; see docs/matching.md):"]
        lines += [f"  {p}" for p in link]
    closest = sorted((f for f in funcs if f["status"] == DIFFER), key=lambda f: (f["differing_words"], f["size"]))
    if closest:
        lines += ["", "closest non-matching functions (fewest differing words):"]
        lines += [f"  {f['differing_words']:4}  {f['address']}  {f['name']}" for f in closest[:15]]
    return "\n".join(lines)


# --- Commands ------------------------------------------------------------------------------------

def cmd_setup(args) -> int:
    from kl2lib import binary, toolchain
    print(f"compiler: {toolchain.install()}")
    print(toolchain.self_test())
    print(f"sources compiled from: {toolchain.build_root(REPO)}")
    isos =[Path(args.iso)] if args.iso else sorted((REPO / "game").glob("*.iso"))
    if len(isos) == 1:
        print(binary.extract_retail(isos[0], ELF))
    elif ELF.exists():
        binary.check_retail(ELF.read_bytes(), ELF)
        print(f"{ELF.relative_to(REPO)} present (SHA-1 OK)")
    else:
        raise Fail("put exactly one disc image in game/ or pass --iso PATH (see game/README.md)")
    return 0


def cmd_check(args) -> int:
    from kl2lib import compare, progress, toolchain
    if args.all == bool(args.sources):
        raise Fail("name source files, or pass --all")
    sources = all_sources() if args.all else [source_arg(s) for s in args.sources]
    retail = load_retail()
    pins, wanted = {}, set()
    for sel in args.function:
        name, _, address = sel.partition("=")
        wanted.add(name)
        if address:
            pins[name] = int(address, 16)
    seen = set()
    ledger = progress.read_ledger(LEDGER) if args.record else None
    root = toolchain.build_root(REPO)
    quiet = args.all or args.json
    report, ok, objects = [], True, {}
    for src in sources:
        entry = {"source": src}
        report.append(entry)
        try:
            compiled, obj, results = compile_and_check(src, root, retail, pins)
        except toolchain.CompileError as e:
            ok = False
            entry["error"] = str(e)
            if not quiet:
                print(f"ERROR   {src} does not compile:\n" + "\n".join(f"          {x}" for x in str(e).splitlines()))
            continue
        objects[src] = obj
        if wanted:
            def selected(r, sel):
                return sel in (r.symbol, compare.demangle(r.symbol)) or \
                    (sel.lower().startswith("0x") and r.address == int(sel, 16))
            results = [r for r in results if any(selected(r, s) for s in wanted)]
            seen |= {s for s in wanted for r in results if selected(r, s)}
        entry.update(object=str(compiled.obj), asm=str(compiled.asm), preprocessed=str(compiled.preprocessed),
                     functions=[_result_json(r) for r in results])
        empty = not results and not wanted  # nothing was verified, so this is no success either
        ok &= not empty and all(r.status == compare.EXACT and not r.inline_asm for r in results)
        if not quiet:
            print(f"{src}  (compiler output: {compiled.asm.parent})")
            if empty:
                print("          defines no functions: nothing to compare")
            for r in results:
                print(_result_line(r))
                if args.diff and r.status != compare.EXACT and r.address in retail.function_at:
                    print(render_diff(obj, r, retail))
        if ledger is not None:
            ledger, refused = progress.record(ledger, results, src, retail)
            for r, why in refused:
                ok = False
                print(f"not recorded: {r.symbol}: {why}", file=sys.stderr)
    for sel in sorted(wanted - seen):
        ok = False
        print(f"ERROR   no compiled function matches {sel!r}", file=sys.stderr)
    if ledger is not None:
        progress.write_ledger(LEDGER, ledger)
    link = compare.link_problems(objects) if args.all else []
    if args.json:
        print(json.dumps(report, indent=1))
        for p in link:
            print(f"link: {p}", file=sys.stderr)
    elif args.all:
        print(_summary(report, link))
    return 0 if ok else 1


def cmd_verify(args) -> int:
    from kl2lib import compare, progress, toolchain
    retail = load_retail()
    entries = progress.read_ledger(LEDGER)
    root = toolchain.build_root(REPO)
    groups: dict[str, list] = {}
    for e in entries:
        groups.setdefault(e.source, []).append(e)
    failures = []
    for src, group in sorted(groups.items()):
        if not (REPO / src).is_file():
            failures += [f"{e.symbol}: {src} no longer exists" for e in group]
            continue
        try:
            _, _, results = compile_and_check(src, root, retail, {e.symbol: e.address for e in group})
        except toolchain.CompileError:
            failures += [f"{e.symbol}: {src} does not compile" for e in group]
            continue
        by_symbol = {r.symbol: r for r in results}
        for e in group:
            r = by_symbol.get(e.symbol)
            if r is None:
                failures.append(f"{e.symbol}: no longer defined in {src}")
            elif e.address not in compare.retail_addresses(retail, e.symbol):
                failures.append(f"{e.symbol}: the map does not name it at 0x{e.address:08X}")
            elif r.status != compare.EXACT or r.inline_asm or r.address != e.address:
                failures.append(_result_line(r))
            elif r.size != e.size:
                failures.append(f"{e.symbol}: the ledger records {e.size} bytes, the compiled function has {r.size}")
    for f in failures:
        print(f"FAIL    {f}")
    print(f"verified {len(entries) - len(failures)} of {len(entries)} ledger entries")
    return 1 if failures else 0


def cmd_progress(args) -> int:
    from kl2lib import progress
    s = progress.summarize(load_retail(), progress.read_ledger(LEDGER))
    if args.json:
        print(json.dumps(s, indent=2))
    else:
        for key in ("functions", "bytes"):
            m, t = s[key]["matched"], s[key]["total"]
            print(f"{key + ':':<11}{m} of {t} ({100 * m / t:.2f}%)")
        print(f"denominator: functions the symbol map places in .text, bytes = their spans; "
              f"{s['unmapped_text_bytes']} .text bytes are not covered by a mapped function")
        print("numerator: tools/matched.tsv; trust it only after `tools/kl2.py verify` passes")
        for bad in s["invalid_entries"]:
            print(f"not counted (no retail function starts there): {bad}")
    return 1 if s["invalid_entries"] else 0


def cmd_asm(args) -> int:
    import rabbitizer
    retail = load_retail()
    f = retail.lookup(args.function)
    print(f"{f.name} at 0x{f.address:08X}, {f.span} bytes up to the next mapped function")
    for i in range(0, f.span, 4):
        word = retail.word(f.address + i)
        ins = rabbitizer.Instruction(word, vram=f.address + i, category=rabbitizer.InstrCategory.R5900)
        text = ins.disassemble()
        if ins.isJumpWithAddress() and (callee := retail.function_at.get(ins.getInstrIndexAsVram())):
            text += f"  # {callee.name}"
        print(f"{f.address + i:08X}  {word:08X}  {text}")
    return 0


def cmd_demo_align(args) -> int:
    from kl2lib import demo
    for path in (args.demo_json, args.demo_elf):
        if not path.exists():
            raise Fail(f"{path} not found: copy /KLONOA2/MAIN.ELF from Demo Disc 2.3 to {DEMO}, then run "
                       f"ccc's `stdump json MAIN.ELF -o demo.json` there (docs/research.md, ccc)")
    rows, stats = demo.correlate(load_retail(), demo.load_demo(args.demo_json, args.demo_elf))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with open(args.output, "w", encoding="utf-8", newline="\n") as out:
        for row in [demo.COLUMNS, *rows]:
            out.write("\t".join(map(str, row)) + "\n")
    paired = len(rows) - stats["none", "", ""]
    print(f"{paired} of {len(rows)} retail functions paired with a demo function -> {args.output}")
    for (how, code, agree), n in sorted(stats.items()):
        print(f"  {n:5}  {how:<8} {code:<8} {agree}")
    return 0


def cmd_prs_align(args) -> int:
    import hashlib
    from kl2lib import binary, prs
    if not args.src.is_dir():
        raise Fail(f"{args.src} not found: decompile Assembly-CSharp.dll there with ilspycmd "
                   f"(docs/research.md, Phantasy Reverie Series)")
    if args.dll.exists() and (sha1 := hashlib.sha1(args.dll.read_bytes()).hexdigest()) != prs.PRS_DLL_SHA1:
        print(f"note: {args.dll} has SHA-1 {sha1}, not the build docs/research.md records ({prs.PRS_DLL_SHA1})")
    demo_of = prs.demo_files(args.demo_json) if args.demo_json.exists() else {}
    map_of = {}
    for s in binary.load_symbols(SYMBOLS):
        map_of.setdefault(s.name, []).append(s.address)
    rows = prs.index(prs.scan(args.src), demo_of, map_of)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with open(args.output, "w", encoding="utf-8", newline="\n") as out:
        for row in [prs.COLUMNS, *rows]:
            out.write("\t".join(map(str, row)) + "\n")
    kinds = Counter(r[4] for r in rows)
    print(f"{len(rows)} declarations -> {args.output}: " + ", ".join(f"{n} {k}" for k, n in kinds.most_common()))
    print(f"  {sum(1 for r in rows if r[8])} named in the demo, {sum(1 for r in rows if r[9])} in the map, "
          f"{sum(1 for r in rows if r[10])} with a file inferred from their neighbours"
          + ("" if demo_of else f" (no {args.demo_json}: demo columns empty)"))
    return 0


def result_changes(old: list, new: list) -> list[tuple]:
    """Functions of two `check --all --json` reports whose status, address, distance or inline asm differ."""
    def results(report):
        return {(tu["source"], f["symbol"]): (f["status"], f["address"], f["differing_words"], f["inline_asm"])
                for tu in report if "error" not in tu for f in tu["functions"]}
    a, b = results(old), results(new)
    return [(*key, a.get(key), b.get(key)) for key in sorted(a.keys() | b.keys()) if a.get(key) != b.get(key)]


def cmd_compare(args) -> int:
    old, new = (json.loads(path.read_text(encoding="utf-8")) for path in (args.old, args.new))
    changes = result_changes(old, new)
    for source, symbol, before, after in changes:
        print(f"{source}  {symbol}: {before or 'absent'} -> {after or 'absent'}")
    print(f"{len(changes)} function results changed (status, address, differing words, inline asm)")
    return 0


def main(argv: list[str]) -> int:
    if os.name == "nt":
        try:
            return subprocess.call(["wsl.exe", "--cd", str(REPO), "-e", "python3", "tools/kl2.py", *argv])
        except OSError as e:
            print(f"kl2: cannot start WSL ({e}); the compiler runs on Linux (see docs/toolchain.md)", file=sys.stderr)
            return 2
    parser = argparse.ArgumentParser(prog="tools/kl2.py", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("setup", help="install the compiler and extract the retail ELF")
    p.add_argument("--iso", help="disc image (default: the only *.iso in game/)")
    p.set_defaults(run=cmd_setup)
    p = sub.add_parser("check", help="compile and compare translation units")
    p.add_argument("sources", nargs="*", help="src/**/*.c or *.cc files")
    p.add_argument("--all", action="store_true", help="every source file; prints a summary")
    p.add_argument("-f", "--function", action="append", default=[], metavar="NAME[=0xADDR]", type=function_arg,
                   help="only this function (object or map name, or 0xADDR); =0xADDR pins its retail address")
    p.add_argument("--diff", action="store_true", help="show candidate and retail side by side")
    p.add_argument("--record", action="store_true", help="add EXACT functions to tools/matched.tsv")
    p.add_argument("--json", action="store_true", help="machine-readable report")
    p.set_defaults(run=cmd_check)
    p = sub.add_parser("verify", help="re-prove every ledger entry")
    p.set_defaults(run=cmd_verify)
    p = sub.add_parser("progress", help="matched functions and bytes")
    p.add_argument("--json", action="store_true")
    p.set_defaults(run=cmd_progress)
    p = sub.add_parser("asm", help="disassemble a retail function")
    p.add_argument("function", help="name from tools/symbol_addrs_all.txt, or 0xADDR")
    p.set_defaults(run=cmd_asm)
    p = sub.add_parser("demo-align", help="pair Demo Disc 2.3 functions with retail's, into a TSV")
    p.add_argument("--demo-json", type=Path, default=DEMO / "demo.json", help="ccc's `stdump json` output")
    p.add_argument("--demo-elf", type=Path, default=DEMO / "MAIN.ELF", help="the demo's MAIN.ELF")
    p.add_argument("-o", "--output", type=Path, default=DEMO / "corr.tsv", help="keep it out of Git")
    p.set_defaults(run=cmd_demo_align)
    p = sub.add_parser("prs-align", help="index the Phantasy Reverie Series port's declarations, into a TSV")
    p.add_argument("--src", type=Path, default=PRS / "src", help="ilspycmd's project output")
    p.add_argument("--dll", type=Path, default=PRS / "bin" / "Assembly-CSharp.dll", help="checked against the recorded build")
    p.add_argument("--demo-json", type=Path, default=DEMO / "demo.json", help="ccc's `stdump json` output (optional)")
    p.add_argument("-o", "--output", type=Path, default=PRS / "index.tsv", help="keep it out of Git")
    p.set_defaults(run=cmd_prs_align)
    p = sub.add_parser("compare", help="per function, what changed between two `check --all --json` reports")
    p.add_argument("old", type=Path)
    p.add_argument("new", type=Path)
    p.set_defaults(run=cmd_compare)
    args = parser.parse_args(argv)
    try:
        _enter_venv(argv)
        from kl2lib.binary import BinaryError
        from kl2lib.progress import LedgerError
        from kl2lib.toolchain import ToolchainError
        try:
            return args.run(args)
        except (BinaryError, LedgerError, ToolchainError, OSError) as e:
            raise Fail(str(e)) from e
    except Fail as e:
        print(f"kl2: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
