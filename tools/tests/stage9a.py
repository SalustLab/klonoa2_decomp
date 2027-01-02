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

from kl2lib import batch, batch_validate, binary, gold, hilo_proof, mixed, progress, rebuild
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
    return cohort(report, "top50.tsv", RANKING, range(1, {1: 8, 2: 42}[wave] + 1))


def cohort(report, filename, ranking_hash, ranks):
    rows = json.loads(original(report, CHECK))
    ranking, index = RESEARCH / "stage8-census" / filename, RESEARCH / "stage8/intermediates.sha256"
    census = csv.DictReader(io.StringIO(original(ranking, ranking_hash).decode()), delimiter="\t")
    sources = {"src/nakano/drawof.c": 0, "src/abe/ab_access.c": 0, "src/hato/ht_gblpara.c": 0}
    sources.update((r["source"], int(r["rank"])) for r in census if int(r["rank"]) in ranks)
    selected = [dict(row, rank=sources[row["source"]]) for row in rows if row["source"] in sources]
    require(len(selected) == len(ranks) + 3 and {r["source"] for r in selected} == set(sources), "wave membership")
    expected = {report: CHECK, ranking: ranking_hash, index: INDEX}
    return selected, expected | intermediate_pins(selected, index, INDEX)


def intermediate_pins(rows, index, pin):
    # Authenticate the complete index before using any paths. Never take a
    # checksum from the object whose admission is being decided.
    pins = {}
    for line in original(index, pin).decode().splitlines():
        digest, name = line.split("  ", 1)
        require(Path(name) not in pins, f"duplicate pin for {name}")
        pins[Path(name)] = digest
    expected = {}
    for row in rows:
        for field in ("object", "asm", "preprocessed"):
            path = Path(row[field])
            require(path in pins, f"missing pin for {path}")
            expected[path] = pins[path]
    return expected


def authenticated_snapshot(pins):
    for path in pins:
        require(path.is_file() and gold.unredirected(path), f"missing or redirected input: {path}")
    saved = mixed.snapshot(pins)
    for path, expected in pins.items():
        require(saved[path][0] == expected, f"{path}: SHA-256 mismatch at snapshot")
    return saved


def common(obj, pin=COMMON):
    rows = mixed.checker_inputs(ROOT, obj).splitlines(keepends=True)
    source = "".join(rows[:-2]).encode()
    require(hashlib.sha256(source).hexdigest() == pin, "stale checker inputs")
    return source


def receipt(path, entries):
    mixed.recheck(entries)
    return mixed.witness(path, mixed.manifest(entries).encode())


def provider_summary(units):
    sectioned = sum(isinstance(u, batch.SectionedUnit) for u in units)
    whole = sum(isinstance(u, batch.AuxiliaryUnit) for u in units)
    if sectioned or whole:
        extra = f", {whole} with whole-text profiles" if whole else ""
        return f"{len(units)-sectioned-whole} checker objects, {sectioned} recompiled with function sections{extra}"
    return f"{len(units)} original providers"


def run(report, linker, wave, out, *, stage="9A", select=inputs, qualify=None,
        checker=CHECK, intermediates=INDEX, common_pin=COMMON, phase_pin=PHASE,
        allow_unused=False, structured=False, assisted=False, sections=False):
    require(not sections or assisted and structured and qualify, "function sections require the full graph")
    for p in (report, linker, out):
        require(gold.unredirected(p) and str(p).splitlines() == [str(p)], "invalid path")
    folder = "stage" + stage.lower()
    require(out.parent.parent == RESEARCH / folder, f"expected a fresh {folder}/<run>/<attempt>")
    symbols = ROOT / "tools/symbol_addrs_all.txt"
    ledger = ROOT / "tools/matched.tsv"
    with gold.authenticated(linker, reader=True):
        rows, pins = select(report, wave)
        pins[linker] = gold.READER
        external = authenticated_snapshot(pins)
        external.update(mixed.snapshot([RETAIL, ledger, symbols, *map(Path, rebuild.PINS)]))
    first = next(Path(r["object"]) for r in rows if r["source"].endswith(".c")) if sections else Path(rows[0]["object"])
    out.mkdir()
    split, control, work = out / "split", out / "control", out / "mixed"
    saved = {out / "common.sha256": mixed.create(out / "common.sha256", common(first, common_pin))}
    saved.update(mixed.control_build(RETAIL, symbols, split, control))
    phase = original(control / "text.o", phase_pin)
    image = rebuild.reference(RETAIL)
    layout = [s for s in rebuild.sections(image) if s.loaded]
    retail = binary.Retail.load(RETAIL, binary.load_symbols(symbols))
    entries = progress.read_ledger(ledger)

    def provider(row):
        obj = row.get("native") if sections else None
        return batch.provider(row, pins[Path(row["object"])], entries, retail, image, phase,
                              allow_unused=allow_unused, assisted=assisted, bind_common=sections,
                              native=(obj, pins[obj]) if obj else None)

    evidence = []
    proof = hilo_proof.Callers(json.loads(original(report, checker)), pins, entries, retail) if assisted else None

    def derive(candidates):
        evidence.clear()
        if proof:
            proof.used.clear()
        units, pieces, definitions = batch.plan(candidates, layout)
        pointers = batch.stored_entries(image, layout, units, retail=retail if structured else None,
                                        evidence=evidence, proof=proof)
        code = retail.section(".text").data
        refs, edges = batch.transfers(code, phase, units)
        if qualify:
            batch.incoming(code, image, layout, units, refs, edges, proof=proof,
                           evidence=evidence if structured and assisted else None)
        return units, pieces, definitions, pointers, refs, edges

    if qualify:
        graph, excluded = qualify(rows, provider, derive)
    else:
        graph = derive([provider(row) for row in rows])
    units, pieces, definitions, pointers, refs, edges = graph
    record = dict(wave=wave, checker=checker, intermediates=intermediates, common=common_pin, phase=phase_pin,
                  retail=hashlib.sha1(image).hexdigest(), gold=gold.READER,
                  units=[asdict(u) for u in units], pieces=[asdict(p) for p in pieces],
                  retained=[asdict(s) for s in definitions if s.obj == batch.RETAINED],
                  references=sorted(refs.items()), pointers=pointers)
    if evidence:
        record["scalars"] = evidence
    if proof and proof.used:
        record["caller_pairs"] = sorted(proof.used.items())
    for unit in record["units"]:
        if not unit["unused"]:
            del unit["unused"]
    if qualify:
        record["excluded"] = excluded
    else:
        # Keep the authenticated 9A manifest format reproducible.
        for u in record["units"]:
            require(not u.pop("data") and not u.pop("gp0"), "unexpected Stage 9A data")
    manifest = out / "manifest.json"
    saved[manifest] = mixed.create(manifest, (json.dumps(record, indent=2) + "\n").encode())
    print(f"{provider_summary(units)}, {len(pieces)} input ranges, {len(refs)} redirects")
    work.mkdir()
    source = batch.assembly((split / "text.s").read_text(), layout, pieces, definitions, refs)
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", source, re.M))
    for name, data in [("retained.s", source.encode()), ("mask.bin", (split / "mask.bin").read_bytes()),
                       ("mixed.ld", batch.script(layout, pieces, definitions, quote_imports=assisted,
                                                 units=units).encode())]:
        saved[work / name] = mixed.create(work / name, data)
    mixed.inventory(work, saved)
    commands, saved[work / "as.log"] = mixed.execute(work, "as", GAS)
    retained = work / batch.RETAINED
    data = retained.read_bytes()
    saved[retained] = mixed.witness(retained, data)
    batch_validate.retained(data, image, pieces, definitions, refs, labels, proof=proof, units=units,
                            literals=[r for r in evidence if len(r) == 6])
    before = out / "before.sha256"
    inputs_saved = external | saved
    saved[before] = mixed.create(before, mixed.manifest(inputs_saved).encode())
    log = work / "commands.jsonl"

    def validate_inputs():
        require(all(gold.unredirected(p) for p in pins), "redirected input")
        require(receipt(before, inputs_saved) == saved[before], "changed input receipt")
        require(common(first, common_pin) == (out / "common.sha256").read_bytes(), "checker receipt")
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
        batch_validate.linked(raw, (work / "mixed.map").read_text(), image, pieces, definitions, labels,
                              declarations=(d for u in units for d in u.unused), units=units)
        outputs[work / "edges.tsv"] = mixed.write_edges(work, edges)
        packed = rebuild.package(split, raw, rebuild.sections(image))
        require(packed == image, "package differs from retail")
        package = work / binary.RETAIL_NAME
        outputs[package] = mixed.create(package, packed)
    receipt(out / "after.sha256", outputs)
    print(f"Stage {stage}.{wave} PASS, {len(packed)} bytes, SHA-1 {hashlib.sha1(packed).hexdigest()}")


def main(description, *, waves=(1, 2), **options):
    parser = argparse.ArgumentParser(description=description)
    for flag in ("--check", "--gold", "--out"):
        parser.add_argument(flag, type=Path, required=True)
    parser.add_argument("--wave", choices=waves, type=int, required=True)
    args = parser.parse_args()
    try:
        run(args.check.absolute(), args.gold.absolute(), args.wave, args.out.absolute(), **options)
    except (ValueError, OSError, rebuild.LayoutError, progress.LedgerError, binary.BinaryError) as exc:
        sys.exit(f"Stage {options.get('stage', '9A')} blocked: {exc}")


if __name__ == "__main__":
    main(__doc__)
