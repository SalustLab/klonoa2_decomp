"""Read-only Stage 8 preflight for the a52260e checker snapshot. Never runs a linker."""
import argparse
import hashlib
import json
import sys
from pathlib import Path

from kl2lib import binary, gold, mixed, ownership, progress, rebuild, stage6
from kl2lib.ownership import require
from stage4 import RETAIL, ROOT

CHECK = "c54162f07b667020375ca4ab608d4d4d8dd43c29097bc9071e10ae93ddea82e1"
PHASE = "368f805d30c80848d06f5b148313be4e26d9c1748c0f33f3a8c2fbe145626e2a"
# Current object and checker receipt, separate from the historical admission pins.
PINS = {
    "ht_bcommon": ("b96a17ada2e7a3f40118b125925cff3c04e2fb3c10622f99b421e0f874be52ee",
                   "f3455e2fa19393abb618b6c567816f055c1d9c42d65a19a3031183da2453b9d1"),
    "ht_gblpara": ("61254bad9578e1b4dab198aa1be43d23f606337be047eee1ae629a65112033b0",
                   "22c86ef5a2b25f7c2ad33d19774f1ff56dc35260fac4c4cec0919b3cde29d989"),
    "drawof": ("d86a1e8b5f32b1b460d520e349fdc3f1089e095b53f7b7ac954a3a3901bd5682",
               "0dcf7d873ba2349dcbb1fae983c2f67b7bdad22bc1c6ab299188839ff172d792"),
    "ab_access": ("af3f0806a993553e71e6c77faab94dd56476074ee0fb8e7e27397f4569119f45",
                  "7edb23931aa1dfa23d87b9619acf88c8e25cba4bfee461ab0d28cb3d996c8b6d"),
}


def original(path, pin):
    require(path.is_file() and gold.unredirected(path), f"missing or redirected input: {path}")
    return mixed.pin(path, pin)


def debug_only(old, current):
    """Use the authenticated original's extent. Even a layout change needs review."""
    debug, = (s for s in rebuild.sections(old) if s.name == ".mdebug")
    start, end = debug.offset, debug.offset + debug.size
    return (old != current and len(old) == len(current) and debug.kind == 0x70000005
            and not debug.flags and 0 < start < end <= len(old)
            and old[:start] == current[:start] and old[end:] == current[end:])


def rederive(derive, record, old, obj, image, phase, ledger, symbols, source):
    """Prove the entire current object before comparing it with a past claim."""
    observed = derive(obj, image, phase, ledger, symbols, source)
    require(old == obj or debug_only(old, obj), "changes outside .mdebug")
    expected = dict(record, object_sha256=hashlib.sha256(obj).hexdigest(),
                    phase3a_sha256=hashlib.sha256(phase).hexdigest())
    ownership.compare_record(json.dumps(expected), observed)
    return observed


def inspect(report, samples, phase):
    rows = json.loads(original(report, CHECK))
    text = original(phase, PHASE)
    image = rebuild.reference(RETAIL)
    tools = ROOT / "tools"
    ledger = progress.read_ledger(tools / "matched.tsv")
    symbols = binary.load_symbols(tools / "symbol_addrs_all.txt")
    results = {}
    for name, (pin, receipt) in PINS.items():
        record_pin = mixed.RECORD if name == "drawof" else stage6.CASES[name][1]
        record = json.loads(original(tools / (name + ".json"), record_pin))
        source = record["source"]
        row, = (r for r in rows if r["source"] == source)
        obj = Path(row["object"])
        current = original(obj, pin)
        old = original(samples / record["object"], record["object_sha256"])
        inputs = mixed.checker_inputs(ROOT, obj).encode()
        require(hashlib.sha256(inputs).hexdigest() == receipt, f"{name}: stale checker inputs")
        functions = [(f["symbol"], int(f["address"], 16), f["size"], f["status"], f["inline_asm"])
                     for f in row["functions"]]
        require(sorted(functions) == sorted((e.symbol, e.address, e.size, "EXACT", False)
                                            for e in ledger if e.source == source), f"{name}: checker or ledger")
        debug = debug_only(old, current)
        result = results[name] = dict(object_sha256=pin, debug_only=debug, functions=len(functions))
        derive = ownership.derive if name == "drawof" else stage6.derive
        try:
            result["record"] = rederive(derive, record, old, current, image, text, ledger, symbols, source)
        except ValueError as exc:
            result["blocked"] = str(exc)
    return results


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    for flag in ("--check", "--samples", "--phase"):
        parser.add_argument(flag, type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        results = inspect(args.check.absolute(), args.samples.absolute(), args.phase.absolute())
    except (OSError, ValueError, progress.LedgerError, rebuild.LayoutError) as exc:
        sys.exit(f"Stage 8 input rejected: {exc}")
    print(json.dumps(results, indent=2))
    if any("blocked" in row for row in results.values()):
        sys.exit("Stage 8 blocked before mixed link")


if __name__ == "__main__":
    main()
