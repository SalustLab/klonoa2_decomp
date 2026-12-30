"""Replay this Stage 10B checkpoint with the preceding manifest and a pinned checker snapshot."""
import json
from pathlib import Path

import stage9a
import stage10a
from kl2lib.ownership import require
from stage8 import original

RESERVATIONS = "b2bd784d2bf362e447334b4359e6d7d0c82486b7a3fe778ae75b405b8e7ea729"
WAVE = 10
PRIOR = "stage10b/w9/a/manifest.json"
CORE = "e207410174d397ce799cec7a88de7ea6002910020c90f95aebe865d8f5d03aac"
CHECK = "4f0da3659df1f58e79a35cfe449ce232362a88c3a0b19c2bf914a6a2fc75bc42"
INDEX = "c825f6ce028db541edd2522bf187ac57e07a616699c9de591496eaada962f481"
COMMON = "428fa39f4afebed76255306ac928c7692180bc7d7f6df944b31a0497d3598e6d"
ADDITIONS = {
    "src/take/kabe.c",
}


def select(rows, core, pins, additions, reserved, *, changed=frozenset()):
    sources = {r["source"] for r in rows}
    wanted = core.keys() | additions
    require(len(sources) == len(rows) and wanted <= sources and not additions.intersection(core)
            and changed <= core.keys() and wanted.isdisjoint(reserved), "invalid or reserved wave membership")
    selected = []
    for row in rows:
        source, obj = row["source"], row["object"]
        if source in core:
            path, digest = core[source]
            require(obj == path and (pins[Path(obj)] != digest) == (source in changed),
                    f"unexpected core provider: {source}")
        if source in wanted:
            selected.append(dict(row, optional=source not in core or source in changed))
    return selected


def inputs(report, wave):
    require(wave == WAVE, "use the driver from the requested checkpoint")
    return checkpoint_inputs(report, check=CHECK, index_pin=INDEX, prior=PRIOR, core_pin=CORE, additions=ADDITIONS)


def checkpoint_inputs(report, *, check, index_pin, prior, core_pin, additions, changed=frozenset()):
    """Authenticate the snapshot and require requalification of explicitly changed providers."""
    rows = json.loads(original(report, check))
    index = report.with_name("intermediates.sha256")
    pins = stage9a.intermediate_pins(rows, index, index_pin)
    require(len(pins) == 3 * len(rows), "incomplete checker triples")
    manifest = stage9a.RESEARCH / prior
    units = json.loads(original(manifest, core_pin))["units"]
    core = {u["source"]: (u["obj"], u["sha256"]) for u in units}
    census = stage9a.RESEARCH / "stage8-census/summary.json"
    reserved = json.loads(original(census, RESERVATIONS))["reserved"]
    selected = select(rows, core, pins, additions, reserved, changed=changed)
    consumers = {(s["name"], s["address"], s["size"]) for u in units if u["source"] not in changed
                 for s in u["imports"]
                 if s["section"] in (".sdata", ".bss") and s["size"] > 0
                 and any(t[2:] == [s["name"], s["address"]] for t in u["relocations"])}
    for row in selected:
        row["consumers"] = consumers
    return selected, {report: check, index: index_pin, manifest: core_pin, census: RESERVATIONS} | pins


if __name__ == "__main__":
    stage9a.main(__doc__, stage="10B", select=inputs, qualify=stage10a.qualify, waves=(WAVE,),
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON, allow_unused=True, structured=True,
                 assisted=True)
