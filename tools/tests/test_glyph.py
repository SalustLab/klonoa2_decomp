"""Reject non-scalar font origins and point event records."""
from kl2lib import binary, scalars, ui_fields
from test_ownership import words

BASE = 0x100000


def test_glyph_origins_need_complete_tables_and_dual_halfword_reads():
    text = bytearray(448)
    text[48:80] = words(0x3c030030, 0x246300f0, 0x71080, 0x431021, 0x8c430000,
                        0x81080, 0x431021, 0x8c50fffc)
    text[80:104] = words(0x0c04002e, 0xde040000, 0x0220202d, 0x0240282d, 0x2606000c, 0x26070008)
    text[128:132] = words(0x08040040)
    for i, word in [(12, 0x94820000), (36, 0x94c30000), (64, 0x94820002),
                    (88, 0x94cf0002), (116, 0x94e40000), (148, 0x94e30002)]:
        text[256+i:260+i] = words(word)
    data = bytearray()
    for start in range(0x300000, 0x3000f0, 40):
        data.extend(bytes(32)+words(start, start+16))
    data.extend(words(0x300020, 0x300048, 0x300070, 0x300098, 0x3000c0, 0x3000e8))
    fields = [(BASE+48, 5, "FontTables", 0x3000f0), (BASE+52, 6, "FontTables", 0x3000f0),
              (BASE+80, 4, "kz_Set_Tex0_Imd", BASE+184), (BASE+128, 4, "kz_Set_SprtUV", BASE+256)]

    def check(rels=fields, size=24):
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".data", 0x300000, len(data), bytes(data))],
                               [binary.Symbol("FontTables", 0x3000f0, False, size)])
        return ui_fields.glyph_origins(retail, rels, BASE)

    assert check() == {0x300008, 0x300018, 0x300030, 0x300040, 0x300058, 0x300068,
                       0x300080, 0x300090, 0x3000a8, 0x3000b8, 0x3000d0, 0x3000e0}
    assert not check(size=20)
    for i in range(4):
        assert not check(fields[:i]+fields[i+1:])
    for blob, indices in ((text, (48, 76, 80, 100, 128, 372, 404)), (data, (32, 36, 232, 240, 260))):
        for i in indices:
            blob[i] ^= 1
            assert not check()
            blob[i] ^= 1


def test_compiled_origin_needs_every_exact_caller_and_listing():
    from dataclasses import replace
    from types import SimpleNamespace

    from kl2lib import batch, compare

    address = 0x3fe000
    obj = "draw.o"
    vector = batch.Symbol("pos", address, 4, ".sdata", obj, "STT_OBJECT", False)
    fn = batch.Symbol("draw", BASE, 40, ".text", obj, "STT_FUNC", False)
    data = batch.Piece(".sdata", address, 4, obj, ".sdata")
    rels = ((BASE, 7, ".sdata", address), (BASE+12, 4, "kzGIM_Draw", BASE+40),
            (BASE+20, 7, ".sdata", address), (BASE+32, 4, "kzGIM_Draw", BASE+40))
    owner = batch.Unit("draw.c", obj, "sha", ".text", BASE, 40, 0, 0, (vector, fn), (), rels, (data,))
    text = bytearray(words(0x2784ff90, 0x3405ffff, 0x27860000, 0x0c04000a, 0x24070001)*2+bytes(8))
    small = compare.ObjSymbol("", ".sdata", 0, 0, "section", True)
    item = compare.ObjSymbol("pos", ".sdata", 0, 4, "object", False)
    draw = compare.ObjSymbol("kzGIM_Draw", None, 0, 0, "notype", False)
    refs = [compare.Reloc(off, 7 if off % 20 == 0 else 4, small if off % 20 == 0 else draw)
            for off in (0, 12, 20, 32)]
    raw = words(0x2784c000, 0x3405ffff, 0x27860000, 0x0c000000, 0x24070001)*2
    code = compare.ObjSection(".text", raw, len(raw), refs)
    pos = compare.ObjSection(".sdata", words(0x100014), 4, [])
    source = compare.ObjectFile({".text": code, ".sdata": pos}, [small, item], 0x4000)
    entry = SimpleNamespace(address=BASE, source="draw.c")
    listing = b"\t.size\t pos,4\npos:\n\t.half\t20\n\t.half\t16\n"

    def check(unit=owner, asm=listing, path=obj, *, caller=None, linked="use.o"):
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".sdata", address, 4, words(0x100014))],
                               [binary.Symbol("pos", address, False, 4),
                                binary.Symbol("kzGIM_Draw", BASE+40, True),
                                binary.Symbol("GimForms", 0x300010, False, 8)]
                               + ([binary.Symbol("use", BASE+48, True)] if caller else []))
        other = SimpleNamespace(address=BASE+48, source="use.c")
        proof = SimpleNamespace(exact=lambda a, b: (entry if a < BASE+48 else other, source, 0, None),
                                listing=lambda e: asm,
                                rows={"draw.c": {"object": path}, "use.c": {"object": linked}})
        return ui_fields.compiled_vector(retail, [unit, caller] if caller else [unit], address, proof=proof)

    assert check()
    assert not check(asm=listing.replace(b"half", b"word"))
    assert not check(path="different.o")
    assert not check(replace(owner, data=()))
    assert not check(replace(owner, symbols=(vector, replace(fn, size=36))))
    for i in (1, 3):
        assert not check(replace(owner, relocations=rels[:i]+rels[i+1:]))
    for rel in ((address, 2, ".text", BASE), (BASE+8, 7, ".sdata", address+2)):
        assert not check(replace(owner, relocations=rels+(rel,)))
    for i in (0, 4, 11, 12, 17, 20, 24, 31, 32, 37):
        text[i] ^= 1
        assert not check()
        text[i] ^= 1

    # An external switch arm puts the depth in the branch delay slot.
    text.extend(words(0x2784ff90, 0x10000002, 0x3405ffff, 0, 0x27860000, 0x0c04000a, 0x24070001, 0))
    use = replace(fn, name="use", obj="use.o", address=BASE+48, size=28)
    calls = ((BASE+48, 7, "pos", address), (BASE+68, 4, "kzGIM_Draw", BASE+40))
    caller = batch.Unit("use.c", "use.o", "sha", ".text", BASE+48, 28, 0, 0, (use,), (vector,), calls)
    assert check(caller=caller)
    assert not check(caller=caller, linked="different.o")
    assert not check(caller=replace(caller, relocations=calls[:1]))
    for imports in ((), (replace(vector, local=True),), (replace(vector, address=address+4),),
                    (replace(vector, name="other"),), (replace(vector, size=8),)):
        assert not check(caller=replace(caller, imports=imports))
    for i in (48, 52, 56, 67, 68, 75):
        text[i] ^= 1
        assert not check(caller=caller)
        text[i] ^= 1


def test_compiled_codes_require_the_exact_copy_and_matching_ownership():
    from dataclasses import replace
    from types import SimpleNamespace

    from kl2lib import batch, compare, retained_fields

    addr = 0x300000
    raw = words(0x360035, 0x380037, 0x3a0039, 0x3c003b, 0x3e003d)
    copy = words(0x3c020030, 0x24460000, 0x68c30007, 0x6cc30000, 0x68c4000f, 0x6cc40008,
                 0x88c50013, 0x98c50010, 0xb3a30007, 0xb7a30000, 0xb3a4000f, 0xb7a40008,
                 0xaba50013, 0xbba50010)
    draw = words(0x2402003c, 0x62001a, 0x1812, 0x50400001, 0x1cd, 0x31840, 0x3a31021,
                 0x27840010, 0x3405ffff, 0x27860014, 0x24070005, 0x0c040050, 0x84480000)
    text = copy+bytes(208-len(copy))+draw+bytes(64)
    retail = binary.Retail([binary.Section(".text", BASE, len(text), text),
                            binary.Section(".rodata", addr, len(raw), raw)],
                           [binary.Symbol("kzCHR_Draw_Direct", BASE+320, True)])
    rels = ((BASE, 5, ".rodata", addr), (BASE+4, 6, ".rodata", addr),
            (BASE+252, 4, "kzCHR_Draw_Direct", BASE+320))
    data = batch.Piece(".rodata", addr, 20, "td.o", ".rodata")
    owner = batch.Unit("td.c", "td.o", "sha", ".text", BASE, 260, 0, 0, (), (), rels, (data,))
    codes = compare.ObjSection(".rodata", raw, 20, [])
    entry = SimpleNamespace(address=BASE, source="td.c")
    obj = SimpleNamespace(sections={".rodata": codes})
    listing = b"".join(b"\t.half\t%d\n" % i for i in range(53, 63))
    owned = {a: data for a in range(addr, addr+20)}

    def check(unit=owner, asm=listing, path="td.o", pieces=owned):
        proof = SimpleNamespace(retail=retail, exact=lambda a, b: (entry, obj, 0, None),
                                listing=lambda e: asm, rows={"td.c": {"object": path}})
        return retained_fields.digit_pair(proof, addr+8, pieces, provider=unit)

    assert check() == ("character codes", addr, BASE, BASE+252)
    assert not check(unit=None)
    assert not check(pieces={})
    assert not check(path="different.o")
    assert not check(asm=listing.replace(b"half", b"word"))
    assert not check(replace(owner, data=()))
    for i in range(3):
        assert not check(replace(owner, relocations=rels[:i]+rels[i+1:]))
