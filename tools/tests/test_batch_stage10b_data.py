"""Stage 10B storage proofs, with no private inputs."""
from dataclasses import replace

import pytest

from kl2lib import batch, batch_validate, binary, compare
from test_batch import BSS, DATA, TEXT, VAR, example
from test_ownership import words


def common(tmp_path, *, address=BSS.addr, size=8, align=8, body=None, more=(), consumer=True):
    args = example(tmp_path, extra=[("array", align, 8, 17, 0xfff2), *more])
    if consumer:
        args[0]["consumers"] = {("array", BSS.addr, 8)}
    retail = args[-1]
    store = binary.Section(".bss", BSS.addr, 16, body)
    actual = binary.Retail(retail.sections + [store], [s for v in retail.by_name.values() for s in v]
                           + [binary.Symbol("array", address, False, size)])
    return batch.provider(*args[:-1], actual, assisted=True)


def test_common_keeps_real_compiler_owner(tmp_path):
    unit = common(tmp_path)
    layout = [TEXT, BSS._replace(name=".bss", flags=3, align=256)]
    _, parts, definitions = batch.plan([unit], layout)
    assert unit.data == (batch.Piece(".bss", BSS.addr, 8, unit.obj, "COMMON"),)
    assert f'"{unit.obj}"(COMMON)' in batch.script(layout, parts, definitions)
    assert not any(s.obj == batch.RETAINED for s in definitions)
    assert (f"ASSERT(array == {BSS.addr:#x}") in batch.script(layout, parts, definitions)
    with pytest.raises(ValueError, match="overlap"):
        batch.partition(layout, [*unit.data, *unit.data])


@pytest.mark.parametrize("options", [
    dict(address=BSS.addr+8), dict(size=4), dict(align=0), dict(align=3), dict(align=512),
    dict(body=bytes(16)), dict(consumer=False), dict(more=[("array", 8, 8, 17, 0xfff2)]),
    dict(more=[("other", 4, 4, 17, 0xff03)]),
])
def test_unsupported_common_layout(tmp_path, options):
    with pytest.raises(ValueError):
        common(tmp_path, **options)


def test_gold_common_owner_is_in_preamble():
    p = batch.Piece(".bss", BSS.addr, 8, "/b.o", "COMMON")
    s = batch.Symbol("arr", BSS.addr, 8, ".bss", "/b.o", "STT_OBJECT", False)
    rows = ["Allocating common symbols", "Common symbol size file", "arr 0x8 /b.o"]
    assert batch_validate.common_owner(rows, [p], [s]) == s and not rows
    for row in ("arr 0x8 /a.o", "arr 0x4 /b.o", "arr2 0x8 /b.o"):
        with pytest.raises(ValueError):
            batch_validate.common_owner(["Allocating common symbols", "Common symbol size file", row],
                                        [p], [s])


def test_unique_table_and_strings():
    strings = b"ONE\0TWO\0"
    target = compare.ObjSymbol(".sdata", ".sdata", 0, 0, "section", True)
    rel = [compare.Reloc(i, 2, target) for i in (0, 4)]
    obj = compare.ObjectFile({".data": compare.ObjSection(".data", words(4, 0), 8, rel),
                              ".sdata": compare.ObjSection(".sdata", strings, 8, [])}, [])
    def locate(data, small):
        retail = binary.Retail([binary.Section(".text", 0x100000, 8, bytes(8)),
                                binary.Section(".sdata", 0x400000, len(small), small),
                                binary.Section(".data", 0x300000, len(data), data)], [])
        return batch.pointer_table(obj, retail)

    table = words(0x400004, 0x400000)
    assert locate(table, strings) == {".sdata": 0x400000, ".data": 0x300000}
    assert locate(table*2, strings) == {}
    assert locate(table, strings*2) == {}
    assert locate(words(0x400005, 0x400000), strings) == {}
    rel[0].type = 5
    assert locate(table, strings) == {}


def test_dense_private_slots_need_named_extent_and_both_ends():
    slots = [compare.ObjSymbol(name, ".sbss", i*4, 0, "notype", True)
             for i, name in enumerate(("a", "b", "c"))]
    p = batch.Piece(".sbss", 0x400000, 12, "/a.o", ".sbss")
    def check(size=12, anchors=(0x400000, 0x400008), others=()):
        retail = binary.Retail([binary.Section(".text", 0x100000, 4, bytes(4))],
                               [binary.Symbol("block", 0x400000, False, size), *others])
        return batch.private_slots(retail, p, slots, set(anchors))
    assert check()
    assert not check(size=8)
    assert not check(anchors=(0x400000,))
    assert not check(others=[binary.Symbol("alias", 0x3ffffc, False, 8)])
    slots[1].local = False
    assert not check()


def test_imported_data_keyword_is_quoted_only_in_script():
    origin = replace(VAR, name="ORIGIN")
    s = batch.script([DATA], batch.partition([DATA], []), [origin], quote_imports=True)
    assert '  ASSERT("ORIGIN" == 0x300004, "address ORIGIN")' in s.splitlines()
    assert "ORIGIN:" in batch.label(origin)
    for bad in (replace(origin, name='ORIGIN"'), replace(origin, size=0), replace(origin, obj="/new.o")):
        with pytest.raises(ValueError):
            batch.script([DATA], batch.partition([DATA], []), [bad], quote_imports=True)


def test_whole_object_export_needs_a_consumer():
    p = batch.Piece(".sdata", 0x400000, 4, "/a.o", ".sdata")
    item = compare.ObjSymbol("flag", ".sdata", 0, 4, "object", False)
    assert batch.imported_object(p, [item], {("flag", 0x400000, 4)})
    assert not batch.imported_object(p, [item], {("flag", 0x400000, 1)})
    assert not batch.imported_object(p, [item], set())
    item.local = True
    assert not batch.imported_object(p, [item], {("flag", 0x400000, 4)})
