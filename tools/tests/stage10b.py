"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 6
PRIOR = "stage10b/w5ok/a/manifest.json"
CORE = "ae7a6c6ec56480e98e566422c9a584ad7e85b8a7a73ddcd2e9ba6738a196d4dd"
CHECK = "a46cc3e344282643b70de720d1d46e6a3a3501f289c4175207f429d875032252"
INDEX = "202a04b7eae6014bc53cdded2fd17beafd35b6e5ba9e6ecdf310e9753721ccea"
COMMON = "2b9dee7274eb583a76a72aa6e044e34e0375d04ad273badb794c2914dbd7fe1d"
ADDITIONS = {
    "src/abe/ab_fixedmodel.cc", "src/abe/ab_gate.cc", "src/abe/ab_hahen_a.cc",
    "src/abe/ab_itemptcl_b.cc", "src/abe/ab_shougrd_a.cc", "src/abe/ab_sparc_a.cc",
    "src/hato/ht_boss06.c", "src/okanoyo/okgjmp00.c",
}


def select(rows, core, pins, additions, reserved):
    sources = {r["source"] for r in rows}
    wanted = core.keys() | additions
    require(len(sources) == len(rows) and wanted <= sources and not additions.intersection(core)
            and wanted.isdisjoint(reserved), "invalid or reserved wave membership")
    selected = []
    for row in rows:
        source, obj = row["source"], row["object"]
        if source in core:
            require(core[source] == (obj, pins[Path(obj)]), f"changed core provider: {source}")
        if source in wanted:
            selected.append(dict(row, optional=source not in core))
    return selected


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    rows = json.loads(original(report, CHECK))
    index = report.with_name("intermediates.sha256")
    pins = stage9a.intermediate_pins(rows, index, INDEX)
    require(len(pins) == 3 * len(rows), "incomplete checker triples")
    manifest = stage9a.RESEARCH / PRIOR
    units = json.loads(original(manifest, CORE))["units"]
    core = {u["source"]: (u["obj"], u["sha256"]) for u in units}
    census = stage9a.RESEARCH / "stage8-census/summary.json"
    reserved = json.loads(original(census, RESERVATIONS))["reserved"]
    selected = select(rows, core, pins, ADDITIONS, reserved)
    consumers = {(s["name"], s["address"], s["size"]) for u in units for s in u["imports"]
                 if s["section"] in (".sdata", ".bss") and s["size"] > 0
                 and any(t[2:] == [s["name"], s["address"]] for t in u["relocations"])}
    for row in selected:
        row["consumers"] = consumers
    return selected, {report: CHECK, index: INDEX, manifest: CORE, census: RESERVATIONS} | pins


if __name__ == "__main__":
    stage9a.main(__doc__, stage="10B", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
