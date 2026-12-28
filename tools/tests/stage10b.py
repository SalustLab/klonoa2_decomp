"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 3
PRIOR = "stage10b/w2final/a/manifest.json"
CORE = "f4e92e04816a420271563c6d00cbccf6a2b9afc8d95f9fd4098ce005bae9a728"
CHECK, INDEX, COMMON = stage10a.CHECK, stage10a.INDEX, stage10a.COMMON
ADDITIONS = {
    "src/abe/ab_lensflaer.cc", "src/abe/ab_util.cc", "src/harada/hr_anmvp.c", "src/harada/hr_pall.c",
    "src/harada/hr_pread.c", "src/harada/hr_prm.c", "src/hoshino/h_event.c", "src/hoshino/h_gamesnd.c",
    "src/hoshino/h_menu.c", "src/kazuya/td_mhjob.c", "src/nakano/cpad.cc", "src/nakano/dma.c",
    "src/nakano/gimmick/gim_test2.c", "src/nakano/gimmick/tatto.c", "src/nakano/main.c",
    "src/okanoyo/okprint.c", "src/take/kabe.c", "src/take/object.c", "src/take/t_func.c",
    "src/take/t_menu.c", "src/take/view.c", "src/vtusr/ao/vu1dump.c",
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
