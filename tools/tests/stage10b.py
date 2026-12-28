"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 8
PRIOR = "stage10b/w7/a/manifest.json"
CORE = "092ad8f4a49d4080c8e0580c7f387d85a4196eac931fb7b412db60d24032c8dc"
CHECK = "042d0fc22c1dc713c86b7cad573472e62fd8fb21bceb60ef0d262952401d1492"
INDEX = "70a24f997b17ce707cc2934a9347f167d51c052d31349b053a9355db7cedd419"
COMMON = "287db72696bceb7170ecc3ea26812e298a57d39cf61315da11bf2d36c7ac9663"
ADDITIONS = {
    "src/nakano/rtconn.c", "src/taka/tk_mpeg.cc", "src/taka/tk_tone.cc",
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
