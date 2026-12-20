"""Private, opt-in one-object admission and causality test. Run from the qualified WSL checkout."""
import argparse
import hashlib
import io
import json
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

import stage4
from kl2lib import gold, mixed, rebuild, stage6
from kl2lib.ownership import require
from stage4 import ROOT, RETAIL


class Access:
    name = "ab_access"
    reader_map = "08a5a84651703d948face831793990315af9f63aae3e0d63bf38fa4a9b0deea8"
    source, record_hash, checker = stage6.CASES[name]
    obj = stage4.CACHE / "obj/f1563f3e2748/src/abe/ab_access.o"
    products = ("ac4a65a7ac5893dc6cf87e0f051321bb41814e81f034162022d6212240bb6e99",
                "03a7cbc31b37ffb7c58089153bb473b16174ce99e4c1bd483bd9c416f1746fad",
                "988f21ef0fe1f9fb7481bfb2b2376bff6ed3a1847cbe68ea8ab0f06d1e7255f6")
    omitted = "a58f18a3fa672e7af4b0d66b26e3e4aca03375ec54d057ce116a9dee70533b91"
    edit = b"return GameGbl.klonoa;", b"return GameGbl.kazd;"
    asm = b"GameGbl+908", b"GameGbl+912", 2
    object_delta = 0x40, 0x8c, 0x90
    image_delta = 0x1138, 0xdc, 0xe0
    kind = "code"


class Random:
    name = "ht_bcommon"
    reader_map = "8b25a78d9c21962e3a5f1ebf25edf4feb21797291aef3caa5c798c194ef12d65"
    source, record_hash, checker = stage6.CASES[name]
    obj = stage4.CACHE / "obj/f1563f3e2748/src/hato/ht_bcommon.o"
    products = ("3bf8563f703c291efb54db06f9cd78a15b387b927320ca5176ac54726e6ac981",
                "4c39b1f002c1629673c555c747ae8a17f5b3d9d77a7b06fa8f8070b9a6ab5f10",
                "10a43855cbd620d028e7594b882700ed2243658fa3662e68828650d05145d21c")
    omitted = "154c6e15966a3c42e9bbc79d04e764ffc20f9d4c45ce936ead221b1b4e5a74b7"
    edit = b"0x7FFF", b"0x7FFD"
    asm = b"0x7fff", b"0x7ffd", 1
    object_delta = 0x54, 0xff, 0xfd
    image_delta = 0x237cc, 0xff, 0xfd
    kind = "code"


class Seed:
    name = "ht_gblpara"
    reader_map = "5e57d8a3fb9363ffbe128a5985fbd0947c4ca9c7f800dbc359439f542ab69b8e"
    source, record_hash, checker = stage6.CASES[name]
    obj = stage4.CACHE / "obj/f1563f3e2748/src/hato/ht_gblpara.o"
    products = ("1d1b9eac58274a4eb259d8da27dd0456f70d4eb9c27419b5b178108c9f84e55c",
                "ee874d688c27ba019bdf36d102917dc1e5877448a42b32687b726a62342f1f96",
                "03a3168b22f23dbb4145da0f8f6a6f194c22aba88a6c43f0a2e7a89c0f61800b")
    omitted = "d63085d82bd4d27e9e338121de4dfc356784a3a625e820469a703745fc858a8f"
    edit = b"s32 ht_g_rand = 0;", b"s32 ht_g_rand = 1;"
    asm = b".word\t0", b".word\t1", 1
    object_delta = 0x5900, 0, 1
    image_delta = 0x2fb804, 0, 1
    kind = "data"


def delta(before, after, expected):
    offset, old, new = expected
    require(0 <= offset < len(before) and before[offset] == old != new
            and after == before[:offset] + bytes([new]) + before[offset+1:], f"wrong delta at {offset:#x}")


def compile_pair(base, case, original, evidence):
    source = (ROOT / case.source).read_bytes()
    old, new = case.edit
    require(source.count(old) == 1, "ambiguous intervention")
    clean = stage4.compile_copy(base / "clean", source, evidence, case)
    require(clean == original and hashlib.sha256(mixed.checker_inputs(ROOT, case.obj).encode()).hexdigest()
            == case.checker, "clean compiler replay")
    mutant = stage4.compile_copy(base / "mutant", source.replace(old, new), evidence, case)
    delta(clean, mutant, case.object_delta)
    for ext, (old, new, count) in ((".i", (*case.edit, 1)), (".s", case.asm)):
        name = case.name + ext
        before = (base / "clean" / name).read_bytes()
        require(before.count(old) >= count and before.replace(old, new, count) ==
                (base / "mutant" / name).read_bytes(), f"compiler delta {name}")
    for folder in ("clean", "mutant"):
        mixed.inventory(base / folder, evidence)
    return mutant


def verify(base, case, retail, mutant, work, evidence, reader):
    good = base / "positive"
    ref = good / "mixed"
    image = mixed.pin(ref / "mixed.elf", case.products[0])
    control = (good / "control/linked.elf").read_bytes()
    mixed.check_raw(image, retail, control)
    raw = (work / "mixed.elf").read_bytes()
    delta(image, raw, case.image_delta)
    layout = rebuild.sections(retail)
    rebuild.check_link(raw, layout)
    try:
        mixed.check_raw(raw, retail, control)
    except rebuild.LayoutError as exc:
        require(str(exc) == "mixed program header, padding or stored load bytes", str(exc))
        print("Expected raw rejection", exc)
    else:
        raise ValueError("mutant passed raw identity")
    record = case.record
    loaded = [s for s in layout if s.loaded]
    mapping = mixed.pin(work / "mixed.map", case.reader_map if reader else case.products[1])
    mixed.check_map(mapping.decode(), case.obj, loaded, record, reader=reader)
    code = retail[loaded[0].offset:loaded[0].offset+loaded[0].size]
    elf = ELFFile(io.BytesIO(mutant))
    target = retail
    if "owned" in record:
        body = stage6.word(elf, record["owned"])
        lo, hi = (int(x, 16) for x in record["file"])
        target = retail[:lo] + body + retail[hi:]
        expected = code
    else:
        body, _ = stage6.relocate(elf, record["preserved"])
        lo, hi = (int(x, 16) - mixed.BASE for x in record["va"])
        expected = code[:lo] + body + code[hi:]
    mixed.check_retained((work / "retained.o").read_bytes(), expected, record, loaded, target)
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", (ref / "retained.s").read_text(), re.M))
    edges = mixed.check_provider(raw, expected, body, record, labels, target)
    evidence[work / "edges.tsv"] = mixed.write_edges(work, edges)
    packed = stage4.package(ref, good / "split", image, layout, False, evidence, case)
    require(packed == retail, "positive package")
    delta(packed, stage4.package(work, good / "split", raw, layout, True, evidence, case), case.image_delta)


def link_inputs(inputs, linker):
    # The CLI path must pass bounded authentication before the full inventory read.
    with gold.authenticated(linker):
        return mixed.snapshot([*inputs, linker])


def experiment(base, case, linker, report):
    require(base == base.resolve() and base.parent.parent == ROOT / "local/phase3b-research"
            and base.parent.name.startswith("stage3.stage6."), "unsafe experiment root")
    require(stage4.toolchain.cache_dir() == stage4.CACHE, "wrong cache")
    base.mkdir()
    record = ROOT / "tools" / (case.name + ".json")
    case.record = json.loads(mixed.pin(record, case.record_hash))
    original = mixed.pin(case.obj, case.record["object_sha256"])
    retail = rebuild.reference(RETAIL)
    stage6.report_path(report)
    mixed.pin(report, mixed.CHECK)
    external = link_inputs([RETAIL, ROOT / "tools/symbol_addrs_all.txt", ROOT / "tools/matched.tsv",
                            record, report.resolve(), case.obj], linker)
    stable = {p: stamp for p, stamp in external.items() if p != case.obj}
    stable.update(mixed.snapshot([ROOT / case.source, report]))
    gas = [rebuild.AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
           "--fatal-warnings", "-o", "retained.o", "retained.s"]
    reference = stage4.control_reference(case.record, retail, gas, case)
    command = [sys.executable, ROOT / "tools/kl2build.py", "stage6", case.name, "--gold", linker, "--check", report]
    evidence = {}
    positive = base / "positive"
    result = stage4.run(base, [*command, "--out", positive], evidence)
    print(result.stdout, end="")
    require(result.returncode == 0 and not result.stderr and result.stdout.endswith("Stage 6 raw ELF PASS\n"),
            f"positive failed: {result.stderr}")
    evidence.update(stage4.receive(positive, linker, external, reference, gas, case))
    mutant = compile_pair(base, case, original, evidence)
    empty = []
    for name, candidate in (("changed", mutant), ("missing", None),
                            ("stale-report", original), ("stale-input", original)):
        stage4.admission(base, command, name, candidate, evidence, case)
        empty.append(base / name / "mixed")
    stage4.inventory(base, evidence, empty)
    stage4.link(base, linker, case.record, None, evidence, case)
    work = stage4.link(base, linker, case.record, mutant, evidence, case)
    verify(base, case, retail, mutant, work, evidence, external[linker][0] == gold.READER)
    mixed.recheck(stable)
    require(case.obj.read_bytes() == mutant, "changed mutant")
    stage4.publish(base, evidence, empty)
    print("Stage 6 private checks PASS", case.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    cases = {c.name: c for c in (Access, Random, Seed)}
    parser.add_argument("candidate", choices=cases)
    for flag in ("--out", "--gold", "--check"):
        parser.add_argument(flag, required=True, type=Path)
    args = parser.parse_args()
    try:
        experiment(args.out.absolute(), cases[args.candidate](), args.gold.absolute(), args.check.absolute())
    except (ValueError, rebuild.LayoutError, OSError) as error:
        sys.exit(f"stage 6 failed: {error}")
