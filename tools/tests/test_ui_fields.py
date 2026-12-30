"""Reject ambiguous UI table extents, consumers and scalar contents."""

from kl2lib import binary, compare, ui_fields
from test_ownership import words

BASE = 0x100000


def test_table_must_point_back_to_every_row_in_order():
    def rows(pointers, start=0x300020):
        raw = bytes(32) + words(*pointers)
        retail = binary.Retail([binary.Section(".text", BASE, 4, bytes(4)),
                                binary.Section(".data", 0x300000, len(raw), raw)], [])
        return ui_fields.rows(retail, start, 16)

    assert rows([0x300000, 0x300010]) == range(0x300000, 0x300020, 16)
    for pointers in ([0x300000], [0x300000, 0x300000], [0x300008, 0x300010], [0x2ffff0, 0x300000]):
        assert not rows(pointers)
    assert not rows([0x300000, 0x300010], 0x300021)


def test_table_index_needs_both_relocations_and_matching_registers():
    body = words(0x3c020030, 0x24420020, 0x00073880, 0x00e23821, 0x8cf00000)
    rels = [(BASE, 5, "tables", 0x300020), (BASE+4, 6, "tables", 0x300020)]

    def check(data=body, fields=rels):
        retail = binary.Retail([binary.Section(".text", BASE, len(data), data)],
                               [binary.Symbol("tables", 0x300020, False, 8)])
        return ui_fields.indexed(retail, fields, "tables", BASE, 2, (0x73880, 0xe23821, 0x8cf00000))

    assert check() == 0x300020
    for i in range(0, len(body), 4):
        bad = bytearray(body)
        bad[i] ^= 1
        assert not check(bad)
    assert not check(fields=rels[1:])
    assert not check(fields=rels[:1])
    assert not check(fields=rels[:1]+[(BASE+4, 6, "tables", 0x300024)])


def test_small_vector_requires_halfwords_gp_and_real_call():
    small = compare.ObjSymbol("", ".sdata", 0, 0, "section", True)
    item = compare.ObjSymbol("coords", ".sdata", 0, 4, "object", False)
    draw = compare.ObjSymbol("draw", None, 0, 0, "notype", False)
    fields = [compare.Reloc(0, 7, small), compare.Reloc(12, 4, draw)]
    listing = b"\t.size\t coords,4\ncoords:\n\t.half\t9\n\t.half\t32\n"
    raw = words(0x2784c000, 0x3405ffff, 0x27860000, 0x0c000000, 0x24070001)
    body = words(0x2784df90, 0x3405ffff, 0x27860000, 0x0c040010, 0x24070001)
    symbol = binary.Symbol("coords", 0x3fc000, False, 4)

    def check(asm=listing, rels=fields, text=body, pointers=()):
        code = compare.ObjSection(".text", raw, len(raw), rels)
        data = compare.ObjSection(".sdata", words(0x200009), 4, pointers)
        obj = compare.ObjectFile({".text": code, ".sdata": data}, [small, item], 0x4000)
        retail = binary.Retail([binary.Section(".text", BASE, len(text), text),
                                binary.Section(".sdata", symbol.address, 4, data.data)], [symbol])
        return ui_fields.vector(retail, obj, asm, symbol, BASE, 0, "draw", BASE+64, 2)

    assert check()
    assert not check(asm=listing.replace(b"half", b"word"))
    assert not check(asm=listing.replace(b"32", b"31"))
    assert not check(rels=fields[:1])
    assert not check(rels=fields[1:])
    assert not check(text=body[:12]+words(0x0c040011)+body[16:])
    assert not check(text=body[:16]+words(0x24070002))
    assert not check(pointers=[compare.Reloc(0, 2, draw)])


def test_selector_dispatch_and_halfword_index():
    import struct

    # Two plates share a draw callback, one selector has two columns.
    data = bytearray(0x134)
    struct.pack_into("<I", data, 12, BASE+256)
    struct.pack_into("<I", data, 36, BASE+256)
    struct.pack_into("<II", data, 48, 0x300000, 0x300018)
    struct.pack_into("<HH", data, 56, 0, 16)
    struct.pack_into("<bb", data, 0x10c, 2, 2)
    struct.pack_into("<I", data, 0x11c, 0x300038)
    struct.pack_into("<I", data, 0x128, 0x300030)
    struct.pack_into("<I", data, 0x130, 0x300100)
    text = bytearray(448)
    text[20:36] = words(0x3c020030, 0x24420130, 0x42080, 0x822021)
    text[40:44] = words(0x8c900000)
    text[128:164] = words(0x8e020028, 0x621821, 0x8c630000, 0x90620000, 0x50400005, 0x26310001,
                          0x8c62000c, 0x40f809, 0x200202d)
    text[292:312] = words(0x80902d, 0x8e430028, 0x141080, 0x431021, 0x8c530000)
    text[336:352] = words(0x8246000d, 0x286001a, 0x1012, 0x2810)
    text[404:432] = words(0x8e42001c, 0x52840, 0xa22821, 0x96420002, 0x94a30000, 0x431021, 0xa7a20022)
    fields = [(BASE+20, 5, "Selectors", 0x300130), (BASE+24, 6, "Selectors", 0x300130)]

    def check():
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".data", 0x300000, len(data), bytes(data))],
                               [binary.Symbol("Selectors", 0x300130, False, 4)])
        return ui_fields.selector_fields(retail, fields, BASE, BASE+256)

    assert check() == {0x300038}
    for blob, indices in ((data, [12, 36, 0x10d, 0x11c, 0x128, 0x130]), (text, [20, 152, 156, 336, 408, 420])):
        for index in indices:
            blob[index] ^= 1
            assert not check()
            blob[index] ^= 1


def test_ground_and_window_need_both_arrays_and_both_halfword_reads():
    data = words(0x00200011, 0x00040002, 0, 0, 0, 0x00040003, 0, 0, 0x300000, 0x300010,
                 0, 0x0014002e, 0, 0, 0, 0, 0x300028)
    text = bytearray(448)
    text[44:88] = words(0x3c020030, 0x24420020, 0x52880, 0xa22821, 0x8cb20000, 0x86420004, 0x28420002,
                        0x144000de, 0x0080b02d, 0x86420006, 0x28420002)
    text[280:308] = words(0x3c020030, 0x24420040, 0x42080, 0x822021, 0x8c910000, 0x82250002, 0x8e330008)
    text[336:356] = words(0x3c030030, 0x24630020, 0x51080, 0x431021, 0x8c500000)
    text[372:404] = words(0x96020000, 0x96230004, 0x431021, 0xa7a20000,
                          0x96020002, 0x96230006, 0x431021, 0xa7a20002)
    fields = [(BASE+44, 5, "Grounds", 0x300020), (BASE+48, 6, "Grounds", 0x300020),
              (BASE+280, 5, "Windows", 0x300040), (BASE+284, 6, "Windows", 0x300040),
              (BASE+336, 5, "Grounds", 0x300020), (BASE+340, 6, "Grounds", 0x300020)]

    def check():
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".data", 0x300000, len(data), data)],
                               [binary.Symbol("Grounds", 0x300020, False, 4),
                                binary.Symbol("Windows", 0x300040, False, 4)])
        return ui_fields.window_fields(retail, fields, BASE, BASE+256)

    assert check() == {0x300000, 0x300004, 0x300010, 0x300014, 0x30002c}
    for index in (44, 64, 80, 280, 300, 336, 376, 392):
        text[index] ^= 1
        assert not check()
        text[index] ^= 1


def test_sprite_records_need_real_texture_and_vector_consumers():
    text = bytearray(448)
    text[36:56] = words(0x3c020030, 0x24420020, 0x73880, 0xe23821, 0x8cf00000)
    text[56:60] = words(0x0c04002e)
    text[60:80] = words(0xde040000, 0x0220202d, 0x0240282d, 0x2606000c, 0x26070008)
    text[104:108] = words(0x08040040)
    for i, word in [(12, 0x94820000), (36, 0x94c30000), (64, 0x94820002),
                    (88, 0x94cf0002), (116, 0x94e40000), (148, 0x94e30002)]:
        text[256+i:260+i] = words(word)
    data = bytes(32)+words(0x300000, 0x300010)
    fields = [(BASE+36, 5, "GimForms", 0x300020), (BASE+40, 6, "GimForms", 0x300020),
              (BASE+56, 4, "kz_Set_Tex0_Imd", BASE+184), (BASE+104, 4, "kz_Set_SprtUV", BASE+256)]

    def check(rels=fields):
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".data", 0x300000, len(data), data)],
                               [binary.Symbol("GimForms", 0x300020, False, 8)])
        return ui_fields.sprite_fields(retail, rels, BASE, None)

    assert check() == {0x300008, 0x30000c, 0x300018, 0x30001c}
    for i in range(4):
        assert not check(fields[:i]+fields[i+1:])
    for i in (40, 56, 72, 76, 104, 292, 344, 372, 404):
        text[i] ^= 1
        assert not check()
        text[i] ^= 1
