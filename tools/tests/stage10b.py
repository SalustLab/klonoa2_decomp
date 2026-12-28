"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 5
PRIOR = "stage10b/w4ok/a/manifest.json"
CORE = "b1218e8e743b2ce929ed3c661d6edaac14b07d4b4ab8dc47f64cc89b33798c4f"
CHECK = "819dae0af56201936976888db65213575bb6111275f9b04973c6d5aa3425a6fb"
INDEX = "6565fd1acdf6b85cfaf0927a5601b75bb80c5adbe301bd87cd4fe4d5804f33a9"
COMMON = "ceb54a3df6a65e0c88bb061037e492c333c3bf2166f1979ba3852a1bf5014f1d"
ADDITIONS = {
    "src/abe/ab_energyforge_a.cc", "src/abe/ab_laser1208.cc", "src/hato/ht_item.c",
    "src/kazuya/wm_sys.c", "src/okanoyo/okzfx00.c", "src/okanoyo/okzwk06.c",
    "src/taka/tk_moviesound.cc", "src/taka/tk_tkeffect.cc",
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
