"""Structural checks for private reservations and shared literal references."""
from dataclasses import replace

import pytest

from kl2lib import batch, batch_validate, binary, compare
from test_batch import BASE
from test_ownership import words


def test_private_prefix_needs_both_neighbours_and_a_named_anchored_tail():
    part = batch.Piece(".sbss", 0x400000, 12, "/a.o", ".sbss")
    slots = [compare.ObjSymbol(name, ".sbss", i*4, 0, "notype", True)
             for i, name in enumerate(("unused", "other", "last"))]
    symbols = [binary.Symbol(name, addr, False, 4) for name, addr in
               (("left", 0x3ffffc), ("last", 0x400008), ("right", 0x40000c))]

    def check(mapped=symbols, members=slots, anchors=(0x400008,)):
        retail = binary.Retail([binary.Section(".text", BASE, 4, bytes(4)),
                                binary.Section(".sbss", 0x3ffff0, 32, None)], mapped)
        return batch.private_slots(retail, part, members, set(anchors))

    assert check()
    for sym in symbols:
        assert not check([s for s in symbols if s != sym])
    assert not check(symbols+[binary.Symbol("alias", 0x400004, False, 4)])
    assert not check(members=slots[1:])
    assert not check(anchors=(0x400004,))
    slots[-1].name = "wrong"
    assert not check()


@pytest.mark.parametrize("tail", [False, True])
def test_private_string_pair_needs_an_exact_argument_and_compiled_uses(tail):
    part = batch.Piece(".sdata", 0x3fe000, 2, "/a.o", ".sdata")
    high, low = 0x3c040040, 0x2484e000
    call = 0x0c040040
    code = words(high, low, 0xdfbf0000, 0x08040040, 0x27bd0010) if tail else words(high, call, low)
    code = code.ljust(32, b"\0")+words(high, call, low, 0)
    rels = ((BASE+32, 5, ".sdata", part.start), (BASE+40, 6, ".sdata", part.start),
            (BASE+36, 4, "printf", BASE+256))
    unit = batch.Unit("display.c", part.obj, "sha", ".text", BASE+32, 16, 0, 0, (), (), rels, (part,))
    refs = {BASE: ("base_sdata", 5, 0), BASE+(4 if tail else 8): ("base_sdata", 6, 0)}

    def check(body=code, raw=b"\n\0", owner=unit, fields=refs, indirect=False):
        retail = binary.Retail([binary.Section(".text", BASE, 264, body.ljust(264, b"\0")),
                                binary.Section(".sdata", part.start, len(raw), raw)],
                               [binary.Symbol("printf", BASE+256, True)])
        return batch_validate.section_pair(retail, [owner], part, fields, BASE, BASE+(4 if tail else 8),
                                           part.start, indirect)

    assert check() == "base_sdata"
    for offset in (0, 4, 8, 32, 36, 40):
        with pytest.raises(ValueError):
            check(body=code[:offset]+words(0)+code[offset+4:])
    for rel in rels:
        with pytest.raises(ValueError):
            check(owner=replace(unit, relocations=tuple(r for r in rels if r != rel)))
    for args in (dict(fields={}), dict(raw=b"ab"), dict(indirect=True), dict(raw=b"%\0")):
        with pytest.raises(ValueError):
            check(**args)


def test_static_member_needs_independent_raw_declaration_and_unique_gp_load():
    name = "_3Box$limit"
    item = batch.Symbol(name, 0x3fe000, 4, ".sdata", "/a.o", "STT_OBJECT", False)
    rel = (BASE, 7, ".sdata", item.address)
    mapped = binary.Symbol("limit", item.address, False, 4)

    def check(decls=((name, 4),), fields=(rel,), names=(mapped,), op=0x8f82ff90):
        retail = binary.Retail([binary.Section(".text", BASE, 4, words(op))], names)
        return batch.static_member(retail, item, fields, decls)

    assert check()
    assert not check(decls=())
    assert not check(decls=(("limit", 4),))
    assert not check(decls=((name, 8),))
    assert not check(names=(mapped, mapped))
    assert not check(fields=())
    assert not check(op=0x8f82ff94)
    assert not check(op=0x9782ff90)


def test_array_requires_paired_strides_bounded_by_next_symbols():
    array = batch.Symbol("array", 0x300000, 64, ".data", "/a.o", "STT_OBJECT", False)
    data = batch.Piece(".data", array.address, 64, array.obj, ".data")
    buf = batch.Piece(".bss", 0x410000, 32, array.obj, ".bss")
    fn = batch.Symbol("open", BASE, 76, ".text", array.obj, "STT_FUNC", False)
    local = batch.Symbol("buffer", buf.start, 0, ".bss", array.obj, "STT_NOTYPE", True)
    names = [binary.Symbol("array", array.address, False, 56), binary.Symbol("after", 0x300040, False, 4),
             binary.Symbol("buffer", buf.start, False, 16), binary.Symbol("next", 0x410020, False, 4)]
    body = words(0x27bdffb0, 0x3c020041, 0xffb30030, 0xffb20020, 0x80982d, 0xffb10010, 0x24520000,
                 0xffb00000, 0x24110001, 0xffbf0040, 0x260802d, 0, 0x200202d, 0x0c040040, 0x240282d,
                 0x26520010, 0x2631ffff, 0x621fffa, 0x26100020)
    fields = [(BASE+4, 5, ".bss", buf.start), (BASE+24, 6, ".bss", buf.start), (BASE+52, 4, ".text", BASE+256)]
    caller = ("array", array.address, 64, "open", BASE)

    def check(code=body, mapped=names, rels=fields, callers=(caller,)):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code)], mapped)
        return batch.paired_array(retail, array, [data, buf], [array, fn, local], rels, callers)

    assert check()
    assert not check(callers=())
    assert not check(callers=(("array", array.address, 56, "open", BASE),))
    for i in range(len(names)):
        assert not check(mapped=names[:i]+names[i+1:])
    for field in fields:
        assert not check(rels=[r for r in fields if r != field])
    for i in range(0, len(body), 4):
        assert not check(code=body[:i]+words(int.from_bytes(body[i:i+4], "little") ^ 1)+body[i+4:])


def test_receiver_forwarding_needs_live_relocations_and_preserved_first_argument():
    code = words(0x3c100030, 0xffbf0010, 0x26100010, 0x0c040040, 0x0200202d, 0x0200202d,
                 0xdfbf0010, 0xdfb00000, 0x08040080, 0x27bd0020)
    rels = [(BASE, 5, "array", 0x300010), (BASE+8, 6, "array", 0x300010),
            (BASE+12, 4, "init", BASE+256), (BASE+32, 4, "open", BASE+512)]

    def check(body=code, fields=rels):
        return list(batch.forwarded_arrays(body, BASE, fields))

    assert check() == [("array", 0x300010, "open", BASE+512)]
    for rel in rels:
        assert not check(fields=[r for r in rels if r != rel])
    for i in range(0, len(code), 4):
        assert not check(code[:i]+words(0)+code[i+4:])
    assert not check(code[:-4])
    assert not check(fields=[rels[0], (BASE+8, 6, "alias", 0x300010), *rels[2:]])
