"""Opt-in Stage 9A driver for the authenticated Stage 8 census. Never part of Phase 3A."""
import argparse
import csv
import hashlib
import io
import json
import re
import sys
from dataclasses import asdict
from pathlib import Path

from kl2lib import batch, batch_validate, binary, gold, mixed, progress, rebuild
from kl2lib.ownership import require
from stage4 import RETAIL, ROOT
from stage7 import GAS
from stage8 import CHECK, PHASE, original

RESEARCH = ROOT / "local/phase3b-research"
INDEX = "64d41e3eb189c62acfb1ecfb55f6e6558d58a03cf274a480ab96f19390a35b10"
RANKING = "5b56664282f7344facb7c3e551ed2146f6189653a29e09132b751a011fc0b19f"
# Common part of mixed.checker_inputs, excluding the final two TU-specific
# rows. The pinned intermediate index covers those two and the original .o.
COMMON = "99f74640ecb19556ade48ab84f75b47087ce1fc770fa9879abf43f9e4e7276d4"


def inputs(report, wave):
    rows = json.loads(original(report, CHECK))
    ranking, index = RESEARCH / "stage8-census/top50.tsv", RESEARCH / "stage8/intermediates.sha256"
    census = csv.DictReader(io.StringIO(original(ranking, RANKING).decode()), delimiter="\t")
    sources = ["src/nakano/drawof.c", "src/abe/ab_access.c", "src/hato/ht_gblpara.c"]
    count = {1: 8, 2: 42}[wave]
    sources.extend(r["source"] for r in census if int(r["rank"]) <= count)
    selected = [row for row in rows if row["source"] in sources]
    require(len(selected) == count + 3 and {r["source"] for r in selected} == set(sources), "wave membership")
    # Authenticate the complete index before using any paths. Never take a
    # checksum from the object whose admission is being decided.
    pins = {}
    for line in original(index, INDEX).decode().splitlines():
        digest, name = line.split("  ", 1)
        pins[Path(name)] = digest
    expected = {report: CHECK, ranking: RANKING, index: INDEX}
    for row in selected:
        for field in ("object", "asm", "preprocessed"):
            path = Path(row[field])
            require(path in pins, f"missing pin for {path}")
            expected[path] = pins[path]
    return selected, expected


def authenticated_snapshot(pins):
    for path in pins:
        require(path.is_file() and gold.unredirected(path), f"missing or redirected input: {path}")
    saved = mixed.snapshot(pins)
    for path, expected in pins.items():
        require(saved[path][0] == expected, f"{path}: SHA-256 mismatch at snapshot")
    return saved


def common(obj):
    rows = mixed.checker_inputs(ROOT, obj).splitlines(keepends=True)
    source = "".join(rows[:-2]).encode()
    require(hashlib.sha256(source).hexdigest() == COMMON, "stale checker inputs")
    return source


def receipt(path, entries):
    mixed.recheck(entries)
    return mixed.witness(path, mixed.manifest(entries).encode())


def run(report, linker, wave, out):
    for p in (report, linker, out):
        require(gold.unredirected(p) and str(p).splitlines() == [str(p)], "invalid path")
    require(out.parent.parent == RESEARCH / "stage9a", "expected a fresh stage9a/<run>/<attempt>")
    symbols = ROOT / "tools/symbol_addrs_all.txt"
    ledger = ROOT / "tools/matched.tsv"
    with gold.authenticated(linker, reader=True):
        rows, pins = inputs(report, wave)
        pins[linker] = gold.READER
        external = authenticated_snapshot(pins)
        external.update(mixed.snapshot([RETAIL, ledger, symbols, *map(Path, rebuild.PINS)]))
    first = Path(rows[0]["object"])
    out.mkdir()
    split, control, work = out / "split", out / "control", out / "mixed"
    saved = {out / "common.sha256": mixed.create(out / "common.sha256", common(first))}
    saved.update(mixed.control_build(RETAIL, symbols, split, control))
    phase = original(control / "text.o", PHASE)
    image = rebuild.reference(RETAIL)
    layout = [s for s in rebuild.sections(image) if s.loaded]
    retail = binary.Retail.load(RETAIL, binary.load_symbols(symbols))
    entries = progress.read_ledger(ledger)
    units = [batch.provider(row, pins[Path(row["object"])], entries, retail, image, phase) for row in rows]
    units, pieces, definitions = batch.plan(units, layout)
    refs, edges = batch.transfers(retail.section(".text").data, phase, units)
    pointers = batch.stored_entries(image, layout, units)
    record = dict(wave=wave, checker=CHECK, intermediates=INDEX, common=COMMON, phase=PHASE,
                  retail=hashlib.sha1(image).hexdigest(), gold=gold.READER,
                  units=[asdict(u) for u in units], pieces=[asdict(p) for p in pieces],
                  retained=[asdict(s) for s in definitions if s.obj == batch.RETAINED],
                  references=sorted(refs.items()), pointers=pointers)
    manifest = out / "manifest.json"
    saved[manifest] = mixed.create(manifest, (json.dumps(record, indent=2) + "\n").encode())
    print(f"{len(units)} original providers, {len(pieces)} input ranges, {len(refs)} redirects")
    work.mkdir()
    source = batch.assembly((split / "text.s").read_text(), layout, pieces, definitions, refs)
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", source, re.M))
    for name, data in [("retained.s", source.encode()), ("mask.bin", (split / "mask.bin").read_bytes()),
                       ("mixed.ld", batch.script(layout, pieces, definitions).encode())]:
        saved[work / name] = mixed.create(work / name, data)
    mixed.inventory(work, saved)
    commands, saved[work / "as.log"] = mixed.execute(work, "as", GAS)
    retained = work / batch.RETAINED
    data = retained.read_bytes()
    saved[retained] = mixed.witness(retained, data)
    batch_validate.retained(data, image, pieces, definitions, refs, labels)
    before = out / "before.sha256"
    inputs_saved = external | saved
    saved[before] = mixed.create(before, mixed.manifest(inputs_saved).encode())
    log = work / "commands.jsonl"

    def validate_inputs():
        require(all(gold.unredirected(p) for p in pins), "redirected input")
        require(receipt(before, inputs_saved) == saved[before], "changed input receipt")
        require(common(first) == (out / "common.sha256").read_bytes(), "checker receipt")
        mixed.inventory(out, saved, (split, control, work))
        for folder in (split, control):
            mixed.inventory(folder, saved)

    args = [linker, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096", "--fatal-warnings",
            "-T", "mixed.ld", "-Map=mixed.map", "-o", "mixed.elf", batch.RETAINED, *(u.obj for u in units)]
    with gold.authenticated(linker, reader=True) as fd:
        validate_inputs()
        mixed.inventory(work, saved | {log: commands[1]})
        commands, diagnostic = mixed.execute(work, "gold", args, commands, executable=f"/proc/self/fd/{fd}",
                                              pass_fds=(fd,), env={"LC_ALL": "C"})
    with mixed.products(work, external | saved) as outputs:
        require(outputs[log] == commands[1] and outputs[work / "gold.log"] == diagnostic, "changed transcript")
        validate_inputs()
        raw = (work / "mixed.elf").read_bytes()
        mixed.check_raw(raw, image, (control / "linked.elf").read_bytes())
        batch_validate.linked(raw, (work / "mixed.map").read_text(), image, pieces, definitions, labels)
        outputs[work / "edges.tsv"] = mixed.write_edges(work, edges)
        packed = rebuild.package(split, raw, rebuild.sections(image))
        require(packed == image, "package differs from retail")
        package = work / binary.RETAIL_NAME
        outputs[package] = mixed.create(package, packed)
    receipt(out / "after.sha256", outputs)
    print(f"Stage 9A.{wave} PASS, {len(packed)} bytes, SHA-1 {hashlib.sha1(packed).hexdigest()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("--check", "--gold", "--out"):
        parser.add_argument(flag, type=Path, required=True)
    parser.add_argument("--wave", choices=(1, 2), type=int, required=True)
    args = parser.parse_args()
    try:
        run(args.check.absolute(), args.gold.absolute(), args.wave, args.out.absolute())
    except (ValueError, OSError, rebuild.LayoutError, progress.LedgerError, binary.BinaryError) as exc:
        sys.exit(f"Stage 9A blocked: {exc}")
