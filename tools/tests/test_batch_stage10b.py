"""Synthetic Stage 10B inputs. No retail image or compiler cache."""
from pathlib import Path

import pytest

from kl2lib import batch, batch_validate
from test_batch import TEXT, example
from test_batch_stage9c import cpp
from test_batch_validate import IMAGE, LABELS, PIECES, SYMBOLS, output


def test_expansion_keeps_all_prior_objects_and_excludes_reservations():
    import stage10b

    rows = [dict(source=f"src/{n}.c", object=f"/{n}.o") for n in ("a", "b", "c")]
    core = {"src/a.c": ("/a.o", "old")}
    pins = {Path(r["object"]): "old" for r in rows}
    selected = stage10b.select(rows, core, pins, {"src/b.c"}, {"src/c.c"})
    assert [(r["source"], r["optional"]) for r in selected] == [("src/a.c", False), ("src/b.c", True)]
    for addition in ("src/a.c", "src/c.c", "src/d.c"):
        with pytest.raises(ValueError):
            stage10b.select(rows, core, pins, {addition}, {"src/c.c"})
    pins[Path("/a.o")] = "new"
    with pytest.raises(ValueError):
        stage10b.select(rows, core, pins, {"src/b.c"}, {"src/c.c"})


@pytest.mark.parametrize("fixture,name", [(example, "unused"), (cpp, "_vt$3Box")])
def test_unreferenced_undefined_is_only_a_declaration(tmp_path, fixture, name):
    unit = batch.provider(*fixture(tmp_path, extra=[(name, 0, 48, 16, 0)]))
    assert unit.unused == ((name, 48),)
    assert all(s.name != name for s in unit.imports)
    _, _, definitions = batch.plan([unit], [TEXT])
    assert all(s.name != name for s in definitions)


@pytest.mark.parametrize("name,value,info", [
    ("_vt$3Box", 1, 16), ("_vt$3Box", 0, 17), ("bad;name", 0, 16), ("call__3Boxi", 0, 16),
])
def test_declaration_must_be_unique_safe_global_notype(tmp_path, name, value, info):
    with pytest.raises(ValueError, match="invalid import|unsafe|duplicate"):
        batch.provider(*cpp(tmp_path, extra=[(name, value, 48, info, 0)]))


def test_referenced_undefined_still_requires_binding(tmp_path):
    row, pin, ledger, retail = cpp(tmp_path, extra=[("unused", 0, 4, 16, 0)])
    with pytest.raises(ValueError, match="missing or ambiguous"):
        batch.provider(row, pin, ledger[:1], retail)


def test_gold_keeps_only_unresolved_declarations_once():
    extra = [("unused", 0, 48, 16, 0)]
    declarations = [("unused", 48), ("unused", 48), ("callee", 8)]
    batch_validate.linked(*output(extra=extra), IMAGE, PIECES, SYMBOLS, LABELS, declarations=declarations)
    for wrong in ([], extra * 2, [("unused", 0, 4, 16, 0)], [("other", 0, 48, 16, 0)]):
        with pytest.raises(ValueError, match="symbol"):
            batch_validate.linked(*output(extra=wrong), IMAGE, PIECES, SYMBOLS, LABELS, declarations=declarations)
    with pytest.raises(ValueError, match="inconsistent"):
        batch_validate.linked(*output(extra=extra), IMAGE, PIECES, SYMBOLS, LABELS,
                              declarations=declarations + [("unused", 20)])
