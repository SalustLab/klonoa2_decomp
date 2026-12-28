"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 4
PRIOR = "stage10b/w3final/a/manifest.json"
CORE = "2fff5db503baf5b130455f72ce9aaaaead9fa354be7c50df63f30a7bde002ab6"
CHECK = "e71b7886747c951523745463e85df657782b0a45639248cedc298ee75649e1b7"
INDEX = "f9c7ef2f53394a449351139e72b41a432582a9fd27585b1f65ad378f53237471"
COMMON = "70721a04bc53d34af4a3042d1fc2ee2d9a27554883f4e1d29fb84beeb6bbd93f"
ADDITIONS = {
    "src/hato/ht_mist.c", "src/okanoyo/okafl00.c", "src/okanoyo/okajp00.c", "src/okanoyo/okawk00.c",
    "src/okanoyo/okgbs10.c", "src/okanoyo/okgbs16.c", "src/okanoyo/okzjg00.c", "src/okanoyo/okzwk00.c",
    "src/okanoyo/okzwk01.c",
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
