"""Synthetic inputs for the experimental retained-data proofs."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary
from test_ownership import words

BASE = 0x100000


def test_unmapped_export_requires_relocated_pointer_and_mapped_neighbour():
    data = binary.Section(".data", 0x400000, 16, b"abcdefgh" + bytes(8))
    small = binary.Section(".sdata", 0x3fc000, 4, words(0x400000))
    text = binary.Section(".text", BASE, 12, bytes(12))
    neighbour = binary.Symbol("next", 0x400008, False, 8)
    slot = binary.Symbol("slot", 0x3fc000, False, 4)
    first = batch.Symbol("values", 0x400000, 8, ".data", "/a.o", "STT_OBJECT", False)
    second = replace(first, address=0x400008, name="next")
    pointer = replace(first, name="slot", section=".sdata", address=0x3fc000, size=4, local=True)
    rels = [(BASE, 7, ".sdata", 0x3fc000), (BASE+4, 5, ".data", 0x400008),
            (BASE+8, 6, ".data", 0x400008), (0x3fc000, 2, ".data", 0x400000)]

    def check(fields=rels, symbols=(first, second, pointer), extra=(), section=data):
        retail = binary.Retail([text, section, small], [neighbour, slot, *extra])
        return batch.pointed_export(retail, first, symbols, fields)

    assert check()
    for i in range(4):
        assert not check(rels[:i]+rels[i+1:])
    assert not check(extra=[binary.Symbol("conflict", 0x400004, False, 4)])
    assert not check(symbols=(first, second, replace(pointer, local=False)))
    assert not check(section=binary.Section(".data", 0x400000, 16, b"abcdefgh"*2))
    assert not check(fields=rels[:-1]+[(0x3fc000, 2, ".data", 0x400004)])


def test_private_bss_requires_one_complete_mapped_local_and_compiler_pair():
    part = batch.Piece(".bss", 0x410000, 16, "/a.o", ".bss")
    local = batch.Symbol("work", part.start, 0, ".bss", part.obj, "STT_NOTYPE", True)
    text = binary.Section(".text", BASE, 8, words(0x3c020041, 0x24420000))
    symbol = binary.Symbol("work", part.start, False, 16)
    rels = [(BASE, 5, ".bss", part.start), (BASE+4, 6, ".bss", part.start)]

    def check(member=local, fields=rels, mapped=(symbol,)):
        retail = binary.Retail([text, binary.Section(".bss", 0x400000, 0x20000, None)], mapped)
        return batch.private_block(retail, part, [member], fields)

    assert check()
    assert not check(replace(local, local=False))
    assert not check(replace(local, obj="/b.o"))
    assert not check(mapped=(symbol, binary.Symbol("alias", part.start+4, False, 4)))
    assert not check(mapped=(binary.Symbol("work", part.start, False, 12),))
    for field in rels:
        assert not check(fields=[field])


def test_shared_private_lui_needs_same_high_on_both_paths():
    code = words(0x14620004, 0x3c020065, 0x24020002, 0xae820090, 0x3c020065, 0x2451f590)
    def check(data):
        return batch.private_path(data, BASE+4, BASE+20, 0x64f590)
    assert check(code)
    for index in (0, 4, 16, 20):
        broken = bytearray(code)
        broken[index] ^= 1
        assert not check(broken)


def test_shared_private_low_needs_preserved_register_and_same_addend():
    code = words(0x3c100065, 0x0c080000, 0x2604f590, 0x24040001,
                 0x0c080004, 0x24050001, 0x1040000f, 0x2602f590)
    def check(data):
        return batch.private_path(data, BASE, BASE+28, 0x64f590)
    assert check(code)
    assert not check(code[:12]+words(0x24100001)+code[16:])
    assert not check(code[:8]+words(0x2604f594)+code[12:])
    assert not check(code[:12]+words(0x10000001)+code[16:])


def test_join_allows_branch_to_second_lui_but_not_unproved_low_entry():
    code = words(0x14620004, 0x3c020065, 0x24020002, 0xae820090, 0x3c020065, 0x2451f590)
    edge = (hex(BASE), "bne", hex(BASE+20))
    another = (hex(BASE-12), "beqz", hex(BASE+16))
    assert batch.private_join(code, BASE+4, BASE+20, 0x64f590, [edge, another])
    assert not batch.private_join(code, BASE+4, BASE+20, 0x64f590, [edge, (hex(BASE-12), "b", edge[2])])


def test_registered_frame_offset_must_describe_the_stack_store():
    from kl2lib import scalars

    # advance_loc4 4, def_cfa_offset 32, advance_loc4 4, offset s0,-16, padding
    frame = words(0x300010, 0, 0, 0, 16, 0, 0x78010001, 0x1d0c40, 0x1f4009,
                  28, 24, BASE, 8, 0x404, 0x04200e00, 4, 0x290, 0)
    text = words(0x27bdffe0, 0xffb00010)

    def hits(data=frame, body=text):
        retail = binary.Retail([binary.Section(".text", BASE, len(body), body),
                                binary.Section(".data", 0x300000, len(data), data)], [])
        return scalars.frame_offsets(retail)

    assert hits() == {0x300040}
    for index in (0, 24, 36, 40, 44, 48, 52, 53, 57, 58, 59, 60, 64, 65, 66, 68):
        bad = bytearray(frame)
        bad[index] ^= 1
        assert not hits(bad)
    assert not hits(body=words(0x27bdfff0, 0xffb00010))
    assert not hits(body=words(0x27bdffe0, 0xffb10010))


def test_startup_clear_needs_complete_bounds_and_quadword_loop():
    code = words(0, 0, 0x3c020040, 0x3c030042, 0x2442c200, 0x24630044, 0, 0,
                 0x7c400000, 0x0043082b, 0, 0x1420fffa, 0x24420010)

    def check(data=code, size=0x10044):
        retail = binary.Retail([binary.Section(".text", BASE, len(data), data),
                                binary.Section(".sbss", 0x3fc200, 0x6fc, None),
                                binary.Section(".bss", 0x410000, size, None)], [])
        return batch.startup_clear(retail, BASE+8, BASE+16, 0x3fc200)

    assert check()
    for index in range(8, len(code), 4):
        bad = bytearray(code)
        bad[index] ^= 1
        assert not check(bad)
    assert not check(size=0x10040)


def test_private_redirect_cannot_substitute_another_owner_or_low():
    from kl2lib import batch_validate

    part = batch.Piece(".bss", 0x410000, 16, "/a.o", ".bss")
    local = batch.Symbol("work", part.start, 0, ".bss", part.obj, "STT_NOTYPE", True)
    text = binary.Section(".text", BASE, 8, words(0x3c020041, 0x24420000))
    retail = binary.Retail([text, binary.Section(".bss", 0x400000, 0x20000, None)],
                           [binary.Symbol("work", part.start, False, 16)])
    unit = batch.Unit("a.c", part.obj, "sha", ".text", BASE+8, 8, 0, 0, (local,), (),
                      ((BASE+8, 5, ".bss", part.start), (BASE+12, 6, ".bss", part.start)), (part,))
    refs = {BASE: ("base_bss", 5, 65536), BASE+4: ("base_bss", 6, 65536)}

    def check(units=(unit,), fields=refs):
        return batch_validate.section_pair(retail, units, part, fields, BASE, BASE+4, part.start, False)

    assert check() == "base_bss"
    for alternate in (replace(unit, relocations=()), replace(unit, symbols=()), replace(unit, data=()),
                      replace(unit, obj="/b.o")):
        with pytest.raises(ValueError):
            check([alternate])
    with pytest.raises(ValueError):
        check(fields=refs | {BASE+4: ("work", 6, 0)})
