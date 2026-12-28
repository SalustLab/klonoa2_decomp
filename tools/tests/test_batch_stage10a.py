"""Stage 10A input selection and rejection without the game or compiler cache."""
from pathlib import Path

import pytest

import stage9a
import stage10a
from kl2lib import batch, mixed


def cohort():
    rows = [dict(source=f"src/{s}", object=f"/{s}.o")
            for s in ("core.c", "core.cc", "new.c", "new.cc", "untouched.c")]
    census = {r["source"]: dict(object_sha256="old", primary="inverted", issue="", common="[]", scommon="[]")
              for r in rows}
    census["src/new.c"]["primary"] = "multiple bases"
    core = {r["source"]: (r["object"], "old") for r in rows[:2]}
    pins = {Path(r["object"]): "changed" if r["source"].startswith("src/new.") else "old" for r in rows}
    return rows, census, core, pins


def test_selects_every_changed_object_and_only_the_original_core():
    rows, census, core, pins = cohort()
    selected = stage10a.select(rows, census, core, pins)
    assert [(r["source"], r["optional"]) for r in selected] == [
        ("src/core.c", False), ("src/core.cc", False), ("src/new.c", True), ("src/new.cc", True)]
    pins[Path("/new.c.o")] = pins[Path("/new.cc.o")] = "old"
    assert [r["source"] for r in stage10a.select(rows, census, core, pins)] == ["src/core.c", "src/core.cc"]


@pytest.mark.parametrize("field,value", [
    ("issue", "12"), ("common", '["buf"]'), ("scommon", '["g"]'), ("primary", "not fully recorded")])
def test_changed_object_outside_layout_scope_stops_selection(field, value):
    rows, census, core, pins = cohort()
    census["src/new.cc"][field] = value
    with pytest.raises(ValueError, match="src/new.cc"):
        stage10a.select(rows, census, core, pins)


@pytest.mark.parametrize("fault", ["digest", "path", "missing", "duplicate"])
def test_refuses_missing_or_substituted_core(fault):
    rows, census, core, pins = cohort()
    if fault == "digest":
        pins[Path("/core.cc.o")] = "changed"
    elif fault == "path":
        core["src/core.cc"] = ("/other.o", "old")
    elif fault == "missing":
        rows.pop(1)
    else:
        rows[1] = rows[0]
    with pytest.raises(ValueError, match="core|membership"):
        stage10a.select(rows, census, core, pins)


def test_only_the_expansion_can_be_rejected():
    rows = [dict(source=f"src/{i}.c", optional=False) for i in range(189)]
    rows += [dict(source=f"src/{i}.cc", optional=False) for i in range(10)]
    rows += [dict(source=f"src/new.{ext}", optional=True) for ext in ("c", "cc")]
    calls = []

    def provider(row):
        if row["source"] == "src/new.cc":
            raise ValueError("unproven vtable")
        return row["source"]

    def derive(sources):
        calls.append(len(sources))
        if "src/new.c" in sources:
            raise batch.UnprovenReference("src/new.c", "ambiguous target")
        return sources

    accepted, excluded = stage10a.qualify(rows, provider, derive)
    assert calls == [200, 199] and accepted == [r["source"] for r in rows[:199]]
    assert excluded == {"src/new.c": "ambiguous target", "src/new.cc": "unproven vtable"}

    def reject_core(sources):
        raise batch.UnprovenReference("src/0.cc", "core failure")

    with pytest.raises(ValueError, match="core failure"):
        stage10a.qualify(rows, provider, reject_core)


def test_pins_report_and_complete_compiler_triples_before_use(tmp_path):
    report = tmp_path / "check.json"
    report.write_text("invalid")
    with pytest.raises(ValueError, match="SHA-256"):
        stage10a.inputs(report, 1)
    index = tmp_path / "index"
    row = dict(object="/one.o", asm="/one.s", preprocessed="/one.i")
    index.write_text("A  /one.o\nB  /one.s\nC  /one.i\n")
    pin = mixed.digest(index)
    assert stage9a.intermediate_pins([row], index, pin) == {
        Path("/one.o"): "A", Path("/one.s"): "B", Path("/one.i"): "C"}
    index.write_text("A  /one.o\nB  /one.s\n")
    with pytest.raises(ValueError, match="SHA-256"):
        stage9a.intermediate_pins([row], index, pin)
    with pytest.raises(ValueError, match="missing pin"):
        stage9a.intermediate_pins([row], index, mixed.digest(index))
    index.write_text("A  /one.o\nB  /one.s\nC  /one.i\nD  /one.o\n")
    with pytest.raises(ValueError, match="duplicate pin"):
        stage9a.intermediate_pins([row], index, mixed.digest(index))


def test_common_inputs_use_the_selected_stage_digest(tmp_path, monkeypatch):
    import hashlib

    monkeypatch.setattr(stage9a, "ROOT", tmp_path)
    monkeypatch.setenv("KL2_CACHE", str(tmp_path / "empty"))
    paths = ["src/one.c", "tools/kl2.py", "tools/kl2lib/toolchain.py", "tools/kl2lib/binary.py",
             "tools/kl2lib/compare.py", "tools/kl2lib/progress.py", "tools/matched.tsv", "tools/symbol_addrs_all.txt"]
    for name in paths + ["one.i", "one.s"]:
        path = tmp_path / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"")
    empty = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    expected = "".join(f"{empty}  {Path(name)}\n" for name in paths).encode()
    pin = hashlib.sha256(expected).hexdigest()
    obj = tmp_path / "one.o"
    assert stage9a.common(obj, pin) == expected
    with pytest.raises(ValueError, match="stale"):
        stage9a.common(obj)
    (tmp_path / "src/one.c").write_text("changed")
    with pytest.raises(ValueError, match="stale"):
        stage9a.common(obj, pin)
