"""Local-only input preparation and admission of original EE function sections."""
from dataclasses import replace
from pathlib import Path

import pytest

import gold_sections as driver
from kl2lib import batch, compare, mixed, progress
from test_batch import ALPHA, BASE
from test_ownership import words


def calls(*, name="pending", target="pending", local=False, kind=4, word=0x0c000000):
    symbol = compare.ObjSymbol(".text."+target, ".text."+target, 0, 0, "section", True)
    definition = compare.ObjSymbol(name, ".text."+name, 0, 8, "func", local)
    rel = compare.Reloc(0, kind, symbol)
    body = compare.ObjSection(".text.ready", words(word, 0), 8, [rel])
    other = compare.ObjSection(".text."+name, words(0x03e00008, 0), 8, [])
    return compare.ObjectFile({body.name: body, other.name: other}, [symbol, definition])


def test_linkage_is_derived_from_live_direct_calls_only():
    assert driver.bindings(calls(), {"ready"}) == b".weak pending\n"
    assert driver.bindings(calls(local=True), {"ready"}) == b".weak pending\n"
    assert not driver.bindings(calls(), {"pending", "ready"})
    assert not driver.bindings(calls(), {"elsewhere"})
    for args in (dict(name="x"), dict(word=0x0c000001), dict(word=0), dict(name="_vt$1X", target="_vt$1X"),
                 dict(kind=2), dict(name="x\n.word 2", target="x\n.word 2")):
        with pytest.raises(ValueError):
            driver.bindings(calls(**args), {"ready"})


def test_address_binding_is_limited_to_zero_addend_instructions_and_pointer_words():
    def test_case(hi=0x3c020000, lo=0x24420000, pointer=0):
        obj = calls(local=True)
        sym = obj.symbols[0]
        obj.sections[".text.ready"] = compare.ObjSection(".text.ready", words(hi, lo), 8, [
            compare.Reloc(0, 5, sym), compare.Reloc(4, 6, sym)])
        obj.sections[".rodata"] = compare.ObjSection(".rodata", words(pointer), 4, [compare.Reloc(0, 2, sym)])
        return driver.bindings(obj, {"ready"})

    assert test_case() == b".weak pending\n"
    for bad in [dict(hi=0x3c020001), dict(lo=0x24420008), dict(lo=0xac420000), dict(pointer=4)]:
        with pytest.raises(ValueError):
            test_case(**bad)


def test_binding_cannot_change_code_or_relocation_site():
    original = calls()
    bound = calls()
    body = bound.sections[".text.ready"]
    body.relocs[0] = replace(body.relocs[0], symbol=bound.symbols[-1])
    driver.unchanged(original, bound, b".weak pending\n")
    with pytest.raises(ValueError):
        driver.unchanged(original, bound, b".weak other\n")
    body.data = words(0x0c000001, 0)
    with pytest.raises(ValueError):
        driver.unchanged(original, bound, b".weak pending\n")
    body.data = original.sections[body.name].data
    body.relocs[0] = replace(body.relocs[0], offset=4)
    with pytest.raises(ValueError):
        driver.unchanged(original, bound, b".weak pending\n")


def test_no_rtti_may_only_remove_unreferenced_type_metadata():
    standard = calls()
    variant = calls()
    standard.sections[".rodata"] = compare.ObjSection(".rodata", b"3Obj\0", 5, [])
    standard.symbols.extend([compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True),
                             compare.ObjSymbol("__ti3Obj", None, 8, 8, "object", False),
                             compare.ObjSymbol("__ti6Parent", None, 0, 12, "notype", False)])
    driver.check_no_rtti(standard, variant)
    with pytest.raises(ValueError):
        driver.check_no_rtti(standard, standard)
    with pytest.raises(ValueError):
        driver.check_no_rtti(standard, replace(variant, symbols=variant.symbols[:-1]))
    with pytest.raises(ValueError):
        driver.check_no_rtti(standard, replace(variant, gp0=0x4000))
    variant.sections[".text.ready"].data = words(0, 0)
    with pytest.raises(ValueError):
        driver.check_no_rtti(standard, variant)


def test_checkpoint_rejects_omission_or_substitution():
    sources = ["src/a.c", "src/b.cc"]
    # Sorted names, one per line, including the final newline.
    import hashlib
    pin = hashlib.sha256(b"src/a.c\nsrc/b.cc\n").hexdigest()
    driver.membership(sources[::-1], pin)
    for changed in (sources[:1], [*sources, sources[0]], ["src/a.c", "src/c.c"]):
        with pytest.raises(ValueError, match="membership"):
            driver.membership(changed, pin)


def test_previous_partial_suffix_stays_retained():
    rows = [{"source": "src/abe/ab_particle_model.cc"}, {"source": "src/abe/ab_access.c"}]
    assert driver.candidates(rows) == rows[1:]
    assert driver.SECTIONED.isdisjoint(driver.RESERVED)


def test_coverage_cross_checks_ledger_and_keeps_padding_separate():
    pending = progress.Entry(BASE+40, "pending", "b.c", 8)
    ledger = [progress.Entry(BASE+16, "alpha", "a.c", 12), pending]
    unit = batch.Unit("a.c", ALPHA.obj, "", ".text", BASE+16, 16, 4, 0, (ALPHA,), (), ())
    parts = [batch.Piece(".text", BASE+16, 16, ALPHA.obj, ".text"),
             batch.Piece(".text", BASE+32, 16, batch.RETAINED, ".part.text.1"),
             batch.Piece(".sdata", 0x400000, 4, "/data.o", ".sdata")]
    assert driver.coverage([unit], parts, ledger) == (16, 12, {"b.c": 8})
    for wrong in [replace(unit, internal_padding=0), replace(unit, source="b.c"),
                  replace(unit, symbols=(ALPHA, ALPHA)), replace(unit, size=20)]:
        with pytest.raises(ValueError):
            driver.coverage([wrong], parts, ledger)
    with pytest.raises(ValueError):
        driver.coverage([unit], parts[1:], ledger)
    with pytest.raises(ValueError):
        driver.coverage([unit], parts, [pending])


def test_link_summary_distinguishes_checker_and_sectioned_inputs():
    whole = batch.Unit("a.c", ALPHA.obj, "", ".text", BASE+16, 12, 0, 0, (ALPHA,), (), ())
    native = batch.SectionedUnit("b.c", "/b.o", "", ".text", BASE+40, 8, 0, 0, (), (), ())
    assert driver.stage9a.provider_summary([whole, whole]) == "2 original providers"
    assert driver.stage9a.provider_summary([whole, whole, native]) == "2 checker objects, 1 recompiled with function sections"


def test_only_verified_peers_can_supply_consumer_evidence():
    item = batch.Symbol("buf", 0x400000, 8, ".bss", batch.RETAINED, "STT_OBJECT", False)
    unit = batch.Unit("a.c", ALPHA.obj, "", ".text", BASE, 24, 0, 0, (ALPHA,), (item,),
                      ((BASE, 5, "buf", item.address),))
    assert driver.peers([unit], None)["consumers"] == {("buf", 0x400000, 8)}
    for other in (replace(unit, relocations=()), replace(unit, imports=(replace(item, size=0),)),
                  replace(unit, relocations=((BASE, 5, "other", item.address),))):
        assert not driver.peers([other], None)["consumers"]


@pytest.mark.parametrize(("fault", "reason"), [
    ("missing", "incomplete input snapshot"),
    ("changed", "SHA-256 mismatch"),
    ("symlink", "redirected input"),
    ("duplicate", "unexpected input"),
])
def test_snapshot_requires_each_original_input_once(tmp_path, fault, reason):
    obj = tmp_path / "test.o"
    obj.write_bytes(b"clean")
    index = tmp_path / "intermediates.sha256"
    index.write_text(mixed.manifest_row(mixed.digest(obj), obj))
    pin = mixed.digest(index)
    assert driver.read_index(index, pin, {obj}) == {obj: mixed.digest(obj)}
    expected = {obj}
    if fault == "missing":
        expected.add(tmp_path / "extra.o")
    elif fault == "changed":
        obj.write_bytes(b"dirty")
    elif fault == "symlink":
        obj.rename(tmp_path / "other")
        obj.symlink_to(tmp_path / "other")
    else:
        index.write_text(index.read_text()*2)
        pin = mixed.digest(index)
    with pytest.raises(ValueError, match=reason):
        driver.read_index(index, pin, expected)


def test_native_output_rejects_stale_files_and_broken_links(tmp_path):
    obj = tmp_path / "test.o"
    driver.fresh_outputs(obj, ".ii")
    for ext in [".o", ".s", ".ii", ".bind"]:
        path = obj.with_suffix(ext)
        path.symlink_to(tmp_path / "missing")
        with pytest.raises(ValueError):
            driver.fresh_outputs(obj, ".ii")
        path.unlink()
    obj.touch()
    with pytest.raises(ValueError):
        driver.fresh_outputs(obj, ".ii")


def test_common_receipt_covers_source_even_before_the_first_object(tmp_path, monkeypatch):
    monkeypatch.setenv("KL2_CACHE", str(tmp_path))
    for name in ["src/test.c", "include/test.h", "tools/kl2.py", "tools/kl2lib/toolchain.py",
                 "tools/kl2lib/binary.py", "tools/kl2lib/compare.py", "tools/kl2lib/progress.py",
                 "tools/matched.tsv", "tools/symbol_addrs_all.txt"]:
        path = tmp_path / name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.touch()
    receipt = mixed.checker_inputs(tmp_path)
    for name in ["test.i", "test.s"]:
        (tmp_path/name).touch()
    full = mixed.checker_inputs(tmp_path, tmp_path/"test.o")
    assert receipt == "".join(full.splitlines(keepends=True)[:-2])
    (tmp_path/"src/test.c").write_text("void test(void) {}")
    assert mixed.checker_inputs(tmp_path) != receipt
