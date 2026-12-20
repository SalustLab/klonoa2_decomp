"""Phase 3B stage 7 raw checks. Run stage7_run.py for admission and packaging."""
import argparse
import io
import json
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

from kl2lib import binary, gold, mixed, ownership, progress, rebuild, stage6
from kl2lib.ownership import require
from stage4 import RETAIL, ROOT
from stage6_run import Random, Seed

# Independently cut and assembled from Phase 3A. Covers every REL, symbol, unclaimed
# word and NOBITS extent in the combined input. See docs/phase3b-plan.md, stage 7.
RETAINED = "e3792c05c6178e521bf70378958d685e0a7f6690cafc072964933c1229ac324b"
CASES = (Random, Seed)
# Independent split and link. Full raw pin includes every non-load byte.
RAW = "998397533123d54de89e7a5911b9b6845da506794f2245849a993953bbffe03c"
MAP = "cae38cb0e2dd589c4ecd92cc55de2936b383e90c32b59052162966e425b249fa"
EDGES = "d6840eebec49b0d2e862b7e9b7a7a886556465e2e9060a66c49d73d843ca69bb"
GAS = [rebuild.AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
       "--fatal-warnings", "-o", "retained.o", "retained.s"]


def dependency(code, data):
    """Join the two independently re-derived records. Indices are object-local."""
    use, owner = code["preserved"], data["owned"]
    require(code["phase3a_sha256"] == data["phase3a_sha256"], "different assembly controls")
    require(use["gp"] == data["gp"] == hex(binary.GP) and use["sha256"] == data["data_sha256"],
            "GP or initializer")
    for key in ("name", "section", "address", "size", "offset", "alignment", "output_alignment"):
        require(use[key] == owner[key], f"import and owner disagree on {key}")
    lo, hi = (int(a, 16) for a in code["va"])
    start, end = (int(a, 16) for a in code["file"])
    addr = int(owner["address"], 16)
    offset, limit = (int(a, 16) for a in data["file"])
    require(code["padding"] == [["preserved", hex(hi), hex(hi+4), 0]], "padding owner")
    require(0 < hi-lo == end-start and 0 < owner["size"] == limit-offset
            and lo-start == addr-offset and hi+4 <= addr and end+4 <= offset
            and data["va"] == [hex(addr), hex(addr+owner["size"])] and data["file"] == use["file"],
            "overlapping or inconsistent cuts")
    for record, item, kind, section in ((code, use, "STT_NOTYPE", "SHN_UNDEF"),
                                        (data, owner, "STT_OBJECT", owner["input_section"])):
        matches = [s for s in record["symbols"] if s[1] == item["name"]]
        require(matches == [[item["index"], item["name"], "STB_GLOBAL", kind, section, "0x0", hex(item["size"])]],
                "expected one import and one section-backed definition")
    sites = []
    for rel in code["outgoing_relocations"]:
        pc = lo + int(rel["offset"], 16)
        require(lo <= pc <= hi-4 and pc % 4 == 0 and rel["symbol"] == use["index"]
                and rel["type"] == "R_MIPS_GPREL16" and rel["addend"] == "0x0"
                and rel["target"] == owner["address"] and binary.GP + stage6.signed(int(rel["after"], 16)) == addr,
                "invalid GP dependency")
        sites.append(pc)
    require(sites == [0x1227bc, 0x1227c4, 0x1227c8, 0x1227e8] and data["incoming"] == [
        [hex(pc), hex(addr), owner["index"], hex(pc-mixed.BASE), "0x0"] for pc in sites], "GP access set")
    return sites


def assembly(split, code):
    # Cut the data as in the single-owner experiment. All four rewritten GP
    # references must disappear with the code cut, including the two return slots.
    source = stage6.data_assembly((split / "text.s").read_text(), (split / "data.s").read_text())
    text, start, blocks = source.partition(".section .part.vutext,")
    require(start and text.count("%gp_rel(ht_g_rand)") == 4, "unexpected split or GP sites")
    retained = mixed.cut(text, code) + start + blocks
    require("ht_g_rand" not in retained, "retained data fallback or reference")
    return retained


def script(layout, code, data):
    # Keep the seed's empty .text (and its two local markers) at the same VA
    # as in stage 6. Take the complete .sdata selector from the data owner.
    text = mixed.script(layout, Random.obj, code)
    storage = mixed.script(layout, Seed.obj, data)
    row, = (line for line in storage.splitlines() if line.startswith("  .sdata "))
    old, = (line for line in text.splitlines() if line.startswith("  .sdata "))
    require(text.count("retained.o(.pre)") == 1, "text selector")
    return text.replace(old, row).replace("retained.o(.pre)", f'"{Seed.obj}"(.text) retained.o(.pre)')


def receipt(path, entries):
    """Reconstruct ordered names and digests. Never follow paths from a receipt."""
    mixed.recheck(entries)
    return mixed.witness(path, mixed.manifest(entries).encode())


def providers(out, rows, paths, external):
    saved = {}
    records = []
    for case, path in zip(CASES, paths, strict=True):
        record = json.loads(mixed.pin(path, case.record_hash))
        row, = (r for r in rows if r["source"] == case.source)
        obj = case.obj
        require(str(obj) == row["object"] and obj.is_file() and gold.unredirected(obj),
                f"missing or redirected provider: {obj}")
        require([(f["symbol"], int(f["address"], 16), f["size"], f["status"], f["inline_asm"])
                 for f in row["functions"]] == [(n, a, s, "EXACT", False)
                 for n, (a, s) in mixed.exports(record).items()], "checker results")
        external.update(mixed.snapshot([obj]))
        mixed.pin(obj, record["object_sha256"])
        checker = out / (case.name + ".sha256")
        saved[checker] = mixed.create(checker, mixed.checker_inputs(ROOT, obj).encode())
        mixed.pin(checker, case.checker)
        records.append(record)

    return saved, records


def contributions(work, source, records, image, raw):
    """Check both physical objects against the map, ELF, REL sites and expected image."""
    code, data = records
    layout = [s for s in rebuild.sections(image) if s.loaded]
    mapping = mixed.pin(work / "mixed.map", MAP).decode()
    sizes = mixed.check_map(mapping, Random.obj, layout, code, reader=True, second=Seed.obj)
    meta = [(s.name, s.size) for s in rebuild.sections(raw)[1:] if not s.flags & 2]
    require(meta == list(sizes.items()), "map / ELF metadata")
    body, rels = stage6.relocate(ELFFile(io.BytesIO(Random.obj.read_bytes())), code["preserved"])
    seed = stage6.word(ELFFile(io.BytesIO(Seed.obj.read_bytes())), data["owned"])
    start, end = (int(x, 16) for x in data["file"])
    require(rels == code["outgoing_relocations"] and raw[start:end] == seed == image[start:end],
            "input REL or data provider")
    text = layout[0]
    expected = image[text.offset:text.offset+text.size]
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", source.read_text(), re.M))
    edges = mixed.check_provider(raw, expected, body, code, labels, image, second=data)
    hits = stage6.word_sites(raw[text.offset:text.offset+text.size], int(data["owned"]["address"], 16))
    require([int(row[0], 16) for row in hits] == dependency(code, data), "linked GP sites")
    return mixed.write_edges(work, edges + hits)


def attempt(out, linker, report):
    """Allow the old pin for failure reproduction only. Require the reader pin for success."""
    for path in (out, linker, report):
        require(gold.unredirected(path) and str(path).splitlines() == [str(path)], "invalid experiment path")
    stage6.report_path(report)
    report_stamp = mixed.snapshot([report])
    rows = json.loads(mixed.pin(report, mixed.CHECK))
    tools = ROOT / "tools"
    symbols, ledger = tools / "symbol_addrs_all.txt", tools / "matched.tsv"
    paths = [tools / (case.name + ".json") for case in CASES]
    with gold.authenticated(linker):
        mixed.recheck(report_stamp)
        mixed.new_run(ROOT, out)
        external = mixed.snapshot([RETAIL, symbols, ledger, *paths]) | report_stamp | mixed.snapshot([linker])
    saved, records = providers(out, rows, paths, external)
    split, control, work = out / "split", out / "control", out / "mixed"
    external.update(mixed.snapshot(map(Path, rebuild.PINS)))
    saved.update(mixed.control_build(RETAIL, symbols, split, control))
    retail = rebuild.reference(RETAIL)
    phase = (control / "text.o").read_bytes()
    entries, names = progress.read_ledger(ledger), binary.load_symbols(symbols)
    for case, path, record in zip(CASES, paths, records, strict=True):
        original = mixed.pin(case.obj, record["object_sha256"])
        observed = stage6.derive(original, retail, phase, entries, names, case.source)
        ownership.compare_record(mixed.pin(path, case.record_hash), observed)
    code, data = records
    print("GP sites", *map(hex, dependency(code, data)), "->", data["owned"]["address"])
    layout = [s for s in rebuild.sections(retail) if s.loaded]
    work.mkdir()
    generated = {"retained.s": assembly(split, code).encode(), "mask.bin": (split / "mask.bin").read_bytes(),
                 "mixed.ld": script(layout, code, data).encode(),
                 "local.ver": b"{ local: gcc2_compiled.; __gnu_compiled_c; };\n"}
    for name, content in generated.items():
        saved[work / name] = mixed.create(work / name, content)
    mixed.inventory(work, saved)
    commands, saved[work / "as.log"] = mixed.execute(work, "as", GAS)
    retained = work / "retained.o"
    saved[retained] = mixed.witness(retained, mixed.pin(retained, RETAINED))
    text = layout[0]
    mixed.check_retained(retained.read_bytes(), retail[text.offset:text.offset+text.size], code, layout,
                         retail, paired=True)
    manifest = out / "before.sha256"
    saved[manifest] = mixed.create(manifest, mixed.manifest(external | saved).encode())

    def check_inputs():
        mixed.recheck(external | saved)
        for case in CASES:
            approved = mixed.pin(out / (case.name + ".sha256"), case.checker)
            require(mixed.checker_inputs(ROOT, case.obj).encode() == approved, "changed checker inputs")

    args = mixed.gold_args(linker, Random.obj, code) + [Seed.obj]
    with gold.authenticated(linker) as fd:
        check_inputs()
        mixed.inventory(out, saved, (split, control, work))
        mixed.inventory(split, saved)
        mixed.inventory(control, saved)
        mixed.inventory(work, saved | {work / "commands.jsonl": commands[1]})
        try:
            commands, diagnostic = mixed.execute(work, "gold", args, commands, executable=f"/proc/self/fd/{fd}",
                                                  pass_fds=(fd,), env={"LC_ALL": "C"})
        finally:
            check_inputs()
    require(external[linker][0] == gold.READER, "unqualified reader")
    with mixed.products(work, external | saved) as outputs:
        require(commands[1] == outputs[work / "commands.jsonl"] and diagnostic == outputs[work / "gold.log"],
                "changed link transcript")
        raw = mixed.pin(work / "mixed.elf", RAW)
        mixed.check_raw(raw, retail, (control / "linked.elf").read_bytes())
        outputs[work / "edges.tsv"] = contributions(work, work / "retained.s", records, retail, raw)
        mixed.pin(work / "edges.tsv", EDGES)
        check_inputs()
    saved[out / "after.sha256"] = receipt(out / "after.sha256", outputs)
    print("Stage 7 raw ELF PASS")
    return external, saved | outputs, records


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("--gold", "--check", "--out"):
        parser.add_argument(flag, required=True, type=Path)
    args = parser.parse_args()
    try:
        attempt(args.out.absolute(), args.gold.absolute(), args.check.absolute())
    except (OSError, ValueError, rebuild.LayoutError) as exc:
        sys.exit(f"stage 7 blocked: {exc}")
