"""Opt-in Stage 10A. Keep every Stage 9C.2 provider and try all reordered objects."""
import csv
import io
import json
from pathlib import Path

import stage9a
import stage9b
from kl2lib.ownership import require
from stage8 import original

CORE = "8180f7ad334d7b637a821940d6a5e40819c873c3a7405c341046493ca6746cfd"
CENSUS = "019a672f9f778515236a6a7d7dffcf9d227df8cf020e1cd3c3d724b01e8f0db7"
CHECK = "887864ae4556b3f10c59adac59017c7b3eeb6eaa02d95ab52768ee31e7af4333"
INDEX = "c8923b2222f6bf7845f0e580b22eda4d6dd3ae0e54dec68d1e3d771aff7c44bc"
COMMON = "e4b903b40689a8290c2fe6d1b1e1a0884abce4f25165325d43972f918353e09f"


def select(rows, census, core, pins):
    """Use the complete index delta, independent of which providers later qualify."""
    sources = {r["source"] for r in rows}
    require(len(rows) == len(census) and sources == census.keys() and core.keys() <= sources,
            "checker or core membership")
    selected = []
    for row in rows:
        source, obj = row["source"], row["object"]
        previous = census[source]
        digest = pins[Path(obj)]
        if source in core:
            require(core[source] == (obj, digest), f"changed Stage 9C.2 core provider: {source}")
        elif digest == previous["object_sha256"]:
            continue
        else:
            require(previous["primary"] in ("inverted", "multiple bases") and not previous["issue"]
                    and previous["common"] == previous["scommon"] == "[]", f"outside layout scope: {source}")
        selected.append(dict(row, optional=source not in core))
    return selected


def inputs(report, wave):
    require(wave == 1, "Stage 10A has one wave")
    rows = json.loads(original(report, CHECK))
    index = report.with_name("intermediates.sha256")
    objects = stage9a.RESEARCH / "stage8-census/objects.tsv"
    manifest = stage9a.RESEARCH / "stage9c/9c2-final/a/manifest.json"
    pins = stage9a.intermediate_pins(rows, index, INDEX)
    require(len(pins) == 3 * len(rows), "incomplete checker triples")
    census = csv.DictReader(io.StringIO(original(objects, CENSUS).decode()), delimiter="\t")
    units = json.loads(original(manifest, CORE))["units"]
    core = {u["source"]: (u["obj"], u["sha256"]) for u in units}
    require(len(core) == 199 and sum(s.endswith(".cc") for s in core) == 10, "Stage 9C.2 membership")
    selected = select(rows, {r["source"]: r for r in census}, core, pins)
    return selected, {report: CHECK, index: INDEX, objects: CENSUS, manifest: CORE} | pins


def qualify(rows, provider, derive):
    optional = {r["source"] for r in rows if r["optional"]}
    return stage9b.qualify(rows, provider, derive, optional=optional)


if __name__ == "__main__":
    stage9a.main(__doc__, stage="10A", select=inputs, qualify=qualify,
                 checker=CHECK, intermediates=INDEX, common_pin=COMMON)
