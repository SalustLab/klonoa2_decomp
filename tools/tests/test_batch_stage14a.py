"""Synthetic negative controls for retained UI fields and range reduction digits."""
import io

import pytest
from elftools.elf.elffile import ELFFile

from kl2lib import batch, batch_validate, binary, hilo_proof, scalars, ui_fields
from test_batch import BASE, DATA
from test_ownership import elf, words


def test_prompt_extent_requires_both_draws_and_the_complete_padded_group():
    start = binary.GP - 0x100
    text = words(0x2782ff08, 0x2784ff00, 0x0050200a, 0x3405ffff, 0x03a0302d, 0x0c040040, 0x24070021,
                 0x2784ff20, 0x3405ffff, 0x2786ff80, 0x0c040040, 0x24070112, 0x2784ff28)
    fields = [(BASE+i, 7, name, start+delta) for i, name, delta in
              [(0, "title", 8), (4, "demo", 0), (28, "best", 32), (48, "time", 40)]]
    fields += [(BASE+i, 4, "kzSTR_Draw", BASE+256) for i in (20, 40)]
    small = words(270 | 402 << 16, 0, 60 | 292 << 16, 0, 148 | 20 << 16, 0,
                  0x20000000, 0, 49 | 54 << 16, 0, 120 | 75 << 16)
    symbols = [binary.Symbol(n, a, False, 4) for _, k, n, a in fields if k == 7]

    def check(raw=small, code=text, rels=fields, names=symbols, sizes=(0x30000c,)):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                                binary.Section(".sdata", start, len(raw), raw),
                                binary.Section(".data", 0x300000, 16, bytes(12)+words(0x140094))], names)
        return ui_fields.prompt_size(retail, rels, sizes)

    assert check() == {start+16}
    for i in range(len(fields)):
        assert not check(rels=fields[:i]+fields[i+1:])
    for i in range(len(small)):
        assert not check(raw=small[:i]+bytes([small[i] ^ 1])+small[i+1:])
    for i in (0, 4, 8, 20, 24, 28, 40, 44, 48):
        assert not check(code=text[:i]+bytes([text[i] ^ 1])+text[i+1:])
    for i in (32, 36):
        assert not check(code=text[:i]+words(0x202d)+text[i+4:])
    assert not check(names=symbols+[binary.Symbol("alias", start+15, False, 2)])
    assert not check(raw=small+bytes(4)+small)
    assert not check(sizes=())
    assert not check(sizes=(0x300008,))


def test_limb_requires_unique_intact_retained_table_and_private_literal():
    blob = scalars.two_over_pi()
    code = words(0xc780862c)
    ro, slot = DATA.addr, 0x3f669c
    assert blob[152:156] == words(0x3f669e)

    value = binary.Symbol("0.07f", slot, False, 4)

    def check(data=blob, *, section=".lit4", symbols=(value,), overlap=False, replay=False, stale=False,
              literal=0x3d8f5c29, load=code, kind=8):
        retail = binary.Retail([binary.Section(".text", BASE, len(load), load),
                                binary.Section(".rodata", ro, len(data), data),
                                binary.Section(section, slot, 4, words(literal))], symbols)
        proof = hilo_proof.Callers([], {}, [], retail)
        cut = batch.Piece(section, slot, 4, "a.o", section)
        cuts = [cut]
        if overlap:
            cuts.append(batch.Piece(".rodata", ro, 4, "a.o", ".rodata"))
        unit = batch.Unit("a.c", "a.o", "sha", ".text", BASE, 4, 0, 0, (), (),
                          ((BASE, kind, ".lit4", slot),), tuple(cuts))
        layout = DATA._replace(name=".rodata", size=len(data))
        evidence, refs = [], {}
        batch.incoming(load, data, [layout], [unit], refs, [], proof=proof, evidence=evidence)
        assert not refs
        if replay:
            retained = batch.Piece(".rodata", ro, len(data), batch.RETAINED, ".rodata")
            obj = ELFFile(io.BytesIO(elf(code, [], [(".rodata", 1, 2, data, 0, 0, 4, 0)])))
            if stale:
                evidence[0] = (*evidence[0][:-1], 0)
            batch_validate._data(obj, [retained], data, {".rodata": layout}, cuts, {}, {}, {}, [],
                                 proof=proof, literals=evidence, units=[unit])
        return evidence

    assert check(replay=True) == [(ro+152, 0x3f669e, "2/pi", ro, 38, slot)]
    for bad in (blob+blob, blob[:-4], words(0)+blob[4:], bytes(152)+blob[152:156]):
        with pytest.raises(batch.UnprovenReference):
            check(bad)
    for fault in (dict(section=".data"), dict(overlap=True),
                  dict(symbols=()), dict(symbols=[value, value]), dict(literal=0x3d8f5c28),
                  dict(load=words(0xc780862d)), dict(load=words(0x8f80862c)), dict(kind=7),
                  dict(symbols=[binary.Symbol("alias", slot, False, 4)]),
                  dict(symbols=[value, binary.Symbol("pointer", ro+152, False, 4)])):
        with pytest.raises(batch.UnprovenReference):
            check(**fault)
    with pytest.raises(ValueError, match="unproven or relocated literal"):
        check(replay=True, stale=True)


def test_store_uses_returned_pointer_only_after_relocated_call():
    from kl2lib import compare

    local = compare.ObjSymbol(".bss", ".bss", 0, 0, "section", True)
    fn = compare.ObjSymbol("make", None, 0, 0, "notype", False)
    rels = [compare.Reloc(i, k, local) for i, k in ((0, 5), (4, 6), (8, 6))]+[compare.Reloc(16, 4, fn)]
    body = words(0x3c020065, 0x2451f700, 0xac40f700, 0x24120001, 0x0c040040, 0x2404000c,
                 0x0040802d, 0xae300040, 0xae120054)
    raw = words(0x3c020000, 0x24510000, 0xac400000, 0x24120001, 0x0c000000)+body[20:]
    symbols = [binary.Symbol("state", 0x64f700, False, 96), binary.Symbol("make", BASE+256, True)]

    def check(code=body, fields=rels, other=raw, names=symbols):
        retail = binary.Retail([binary.Section(".text", BASE, len(code)+300, code+bytes(300))], names)
        obj = compare.ObjectFile({".text": compare.ObjSection(".text", other, len(other), fields),
                                  ".bss": compare.ObjSection(".bss", None, 96, [])},
                                 [local, compare.ObjSymbol("state", ".bss", 0, 0, "notype", True)], 0)
        return hilo_proof.returned_store(retail, obj, 0, BASE, BASE+32, 0x650054)

    assert check() == BASE+256
    for i in range(len(rels)):
        assert not check(fields=rels[:i]+rels[i+1:])
    for i in (0, 4, 8, 16, 24, 28, 32):
        assert not check(code=body[:i]+bytes([body[i] ^ 1])+body[i+1:])
    assert not check(code=body[:12]+words(0x10000004)+body[16:])
    assert not check(fields=rels+[compare.Reloc(32, 6, local)])
    assert not check(names=symbols[1:])
    assert not check(other=raw[:-4]+words(0xae120000))


def test_menu_label_requires_paired_names_and_consecutive_descriptor_rows():
    from kl2lib import retained_fields

    small = b"_Sample\0Sample\0\0_Test2\0\0Test2\0\0\0_Test1\0\0Test1\0\0\0"
    data = words(0x400028, 0x400020, 1, 0, 0x400018, 0x400010, 2, 0, 0x400008, 0x400000, 3, 0)

    def check(raw=data, labels=small, owned=(), *, incoming=False, extra=()):
        retail = binary.Retail([binary.Section(".text", BASE, 4, bytes(4)),
                                binary.Section(".data", DATA.addr, len(raw), raw),
                                binary.Section(".sdata", 0x400000, len(labels), labels)],
                               [binary.Symbol("testMenuFuncTbl", DATA.addr+48, False, 8)])
        if incoming:
            start = 0x650000
            retail = binary.Retail(retail.sections, retail.at[DATA.addr+48]+[
                binary.Symbol("buffer", start, False, 32768), *extra])
            proof = hilo_proof.Callers([], {}, [], retail)
            cut = batch.Piece(".bss", start, 32768, "a.o", ".bss")
            sym = batch.Symbol("buffer", start, 0, ".bss", "a.o", "STT_NOTYPE", True)
            target = retail.word(0x400004)
            return batch.literal_proof(proof, 0x400004, ".sdata", target, {target: cut}, set(), [sym])
        return retained_fields.menu_label(retail, 0x400004, owned)

    assert check()
    assert check(incoming=True)
    assert not check(incoming=True, extra=[binary.Symbol("alias", 0x400004, False, 4)])
    assert not check(incoming=True, raw=data[:-4]+words(1))
    for i in range(0, 48, 4):
        assert not check(raw=data[:i]+bytes([data[i] ^ 1])+data[i+1:])
    assert not check(labels=small.replace(b"Sample\0\0", b"Gadget\0\0"))
    assert not check(owned={DATA.addr+20})


def test_place_pair_requires_halfword_access_through_indexed_points():
    from kl2lib import retained_fields

    text = bytearray(512)
    text[:24] = words(0x3c020030, 0x24420020, 0x42080, 0x822021, 0x3e00008, 0x8c820000)
    text[64:80] = words(0x0c040000, 0x24040000, 0x84430014, 0xaf830004)
    text[128:172] = words(0x0c040000, 0x0200202d, 0x0040302d, 0x24020002, 0x12020013, 0x282d,
                          0x2a020003, 0x10400005, 0x24020001, 0x12020008, 0x51040)
    text[172:184] = words(0x1000001d, 0xc21021, 0x24020006)
    text[184:200] = words(0x12020012, 0x51040, 0x10000018, 0xc21021)
    text[292:296] = words(0x84420018)
    names = [binary.Symbol("Points", DATA.addr+32, False, 28), binary.Symbol("point", DATA.addr, False, 28),
             binary.Symbol("kzWM_Get_PointInfo", BASE, True), binary.Symbol("kz_Get_PlaceStrNo", BASE+108, True)]
    fields = [(BASE, 5, "Points", DATA.addr+32), (BASE+4, 6, "Points", DATA.addr+32),
              (BASE+64, 4, "kzWM_Get_PointInfo", BASE)]

    def check(rels=fields):
        retail = binary.Retail([binary.Section(".text", BASE, len(text), bytes(text)),
                                binary.Section(".data", DATA.addr, 60, bytes(32)+words(*([DATA.addr]*7)))], names)
        return retained_fields.place_pair(retail, DATA.addr+24, rels)

    assert check()
    for index in (1, 2, 6):
        text[68] = index
        assert not check()
    text[68] = 0
    for i in (0, 4, 20, 64, 68, 72, 128, 136, 148, 192, 196, 292):
        text[i] ^= 1
        assert not check()
        text[i] ^= 1
    for i in range(3):
        assert not check(fields[:i]+fields[i+1:])


def test_error_text_needs_a_unique_address_pair_and_call():
    from kl2lib import retained_fields

    text = words(0x3c040030, 0x0c040040, 0x24840000)
    raw = b"Invalid input value\0"
    names = [binary.Symbol("_sceMpegError", BASE+256, True)]

    def check(body=text, data=raw):
        retail = binary.Retail([binary.Section(".text", BASE, len(body)+256, body+bytes(256)),
                                binary.Section(".rodata", DATA.addr, len(data), data)], names)
        return retained_fields.error_text(retail, DATA.addr+16)

    assert check()
    assert not check(body=text+text)
    assert not check(body=text[:4]+words(0x0c040048)+text[8:])
    assert not check(body=text[:8]+words(0x24840008))
    assert not check(data=raw[:-1]+b"!")
    assert not check(data=raw.replace(b" ", b"\0"))


def test_type_name_requires_length_and_rtti_call_with_matching_registers():
    from kl2lib import retained_fields

    raw = b"7Example\0"
    code = words(0x3c050030, 0x0200202d, 0x27860000, 0x0c040040, 0x24a50000)

    def check(body=code, data=raw):
        names = [binary.Symbol("__rtti_si", BASE+256, True), binary.Symbol("type", DATA.addr, False, len(data))]
        retail = binary.Retail([binary.Section(".text", BASE, len(body)+256, body+bytes(256)),
                                binary.Section(".rodata", DATA.addr, len(data), data)], names)
        return retained_fields.type_name(retail, DATA.addr+4)

    assert not check()  # The word must contain the terminator.
    raw = b"6Widget\0"
    assert check(data=raw)
    assert not check(data=b"5Widget\0")
    for i in (0, 4, 12, 16):
        assert not check(body=code[:i]+bytes([code[i] ^ 1])+code[i+1:], data=raw)


def test_wide_copy_requires_the_whole_terminated_directive():
    listing = b'\t.align\t3\n$LC1:\n\t.ascii\t"ab cdef\\000"\n'
    assert scalars.literal_label(listing, None, ".sdata", 0, b"ab cdef\0") == b"$LC1"
    assert not scalars.literal_label(listing, None, ".sdata", 0, b"ab cdef!")
    assert not scalars.literal_label(listing, None, ".sdata", 0, b"ab cdff\0")
    assert not scalars.literal_label(listing*2, None, ".sdata", 0, b"ab cdef\0")


def test_route_threshold_must_be_consumed_by_unsigned_compare_and_common_exit():
    code = bytearray(256)
    code[16:112] = words(0x0c040080, 0x8e040084, 0x24030002, 0x14430008, 0x3c03ffb0, 0x8e02008c,
                         0x431021, 0x3c03003a, 0x34632000, 0x62182b, 0x14600029, 0xdfbf0110,
                         0x0c040080, 0x8e040084, 0x24030006, 0x54430008, 0x8e920018, 0x8e03008c,
                         0x3c020066, 0x3442ffff, 0x0043102a, 0x1040001e, 0xdfbf0110, 0x8e920018)
    code[224:256] = words(0xdfb50100, 0xdfb400f0, 0xdfb300e0, 0xdfb200d0, 0xdfb100c0, 0xdfb000b0,
                          0x03e00008, 0x27bd0120)
    names = [binary.Symbol("caller", BASE, True), binary.Symbol("after", BASE+256, True),
             binary.Symbol("GetMichiNo", BASE+512, True)]

    def check(target=0x3a2000, low=BASE+48):
        retail = binary.Retail([binary.Section(".text", BASE, 600, bytes(code)+bytes(344))], names)
        return hilo_proof.route_limit(retail, BASE+44, low, target)

    assert check() == BASE+512
    assert not check(target=0x3a2004)
    assert not check(low=BASE+52)
    for i in list(range(16, 112, 4))+list(range(224, 256, 4)):
        code[i] ^= 1
        assert not check()
        code[i] ^= 1


def test_dma_diagnostic_binds_register_number_and_printf():
    from kl2lib import retained_fields

    code = words(0x3c031000, 0x3c040030, 0x34639000, 0x24840000, 0x0c040040, 0x8c650000)
    raw = b"\t<D1_CHCR=%08x:\0"
    names = [binary.Symbol("printf", BASE+256, True)]

    def check(body=code, data=raw):
        retail = binary.Retail([binary.Section(".text", BASE, len(body)+256, body+bytes(256)),
                                binary.Section(".rodata", DATA.addr, len(data), data)], names)
        return retained_fields.dma_format(retail, DATA.addr+12)

    assert check()
    for i in range(0, len(code), 4):
        assert not check(body=code[:i]+bytes([code[i] ^ 1])+code[i+1:])
    assert not check(data=raw.replace(b"D1", b"D2"))
    assert not check(data=raw.replace(b"%08x", b"%08s"))
    assert not check(body=code+code)


def test_default_and_two_way_light_presets_need_a_surviving_vision():
    game = binary.Symbol("GameGbl", 0x340000, False, 8)
    prefix = words(0x27bdff00, 0xffbf00e0, 0xffb600d0, 0xffb500c0, 0xffb400b0, 0xffb300a0,
                   0xffb20090, 0xffb10080, 0xffb00070, 0xe7b500f8, 0xe7b400f0, 0x3c020030, 0x24550000)
    division = words(0x3c020034, 0x8c440004, 0x248300ff, 0x2402ffff, 0x44102a, 0x82180b, 0x31a03)
    case = division+words(0x24020007, 0x1462000e, 0x3c020034, 0x308300ff, 0x10600005, 0x24020003,
                          0x10620006, 0x3c020034, 0x10000008, 0x8c430004, 0x3c020030, 0x10000003,
                          0x24550028, 0x3c020030, 0x24550050)
    end = division+words(0x2402000b, 0x14620002, 0xa02d, 0x24150000)

    def check(start, rest=end):
        body = start+rest
        retail = binary.Retail([binary.Section(".text", BASE, len(body), body)], [game])
        return scalars.preset_path(retail, BASE+len(start), BASE+len(body), function=BASE)

    assert check(prefix)
    assert check(case)
    single = division+words(0x24020001, 0x14620004, 0x3c020034, 0x3c020030, 0x24550000)
    assert not check(single, end[4:])  # no LUI for the fall-through test
    assert check(single)
    assert not check(single.replace(words(0x14620004), words(0x14620003)))
    assert not check(single.replace(words(0x3c020034, 0x3c020030), words(0, 0x3c020030)))
    assert not check(single, end.replace(words(0x2402000b), words(0x24020001)))
    masked = division+words(0x24020001, 0x14620007, 0x3c020034, 0x308200ff,
                            0x14400004, 0x3c020034, 0x3c020030, 0x24550000)
    assert check(masked)
    for old in (0x14620007, 0x308200ff, 0x14400004):
        assert not check(masked.replace(words(old), words(old ^ 1)))
    assert not check(prefix[4:])
    assert not check(case.replace(words(0x10620006), words(0x10620005)))
    assert not check(case, end.replace(words(0x2402000b), words(0x24020007)))


def test_digit_array_needs_all_ten_halfwords_and_stack_copy():
    from kl2lib import retained_fields

    raw = words(0x360035, 0x380037, 0x3a0039, 0x3c003b, 0x3e003d)
    copy = words(0x3c020030, 0x24460000, 0x68c30007, 0x6cc30000, 0x68c4000f, 0x6cc40008,
                 0x88c50013, 0x98c50010, 0xb3a30007, 0xb7a30000, 0xb3a4000f, 0xb7a40008,
                 0xaba50013, 0xbba50010)

    def check(code=copy, data=raw):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                                binary.Section(".rodata", DATA.addr, len(data), data)], [])
        return retained_fields.digit_copy(retail, DATA.addr+8)

    assert check() == BASE
    for i in range(0, 56, 4):
        assert not check(code=copy[:i]+bytes([copy[i] ^ 1])+copy[i+1:])
    assert not check(data=raw[:-2]+bytes(2))
    assert not check(code=copy+copy)


def test_early_return_or_saved_pointer_overwrite_breaks_call_proof():
    tail = words(0x0220102d, 0xdfbf0030, 0xdfb20020, 0xdfb10010, 0xdfb00000,
                 0xc7b60050, 0xc7b50048, 0xc7b40040, 0x03e00008, 0x27bd0060)
    make = words(0x0c040080, 0x0040202d, 0x0040882d)
    names = [binary.Symbol("SetSfxObject", BASE+512, True)]

    def check(prefix):
        code = prefix+tail
        retail = binary.Retail([binary.Section(".text", BASE, 600, code+bytes(600-len(code)))], names)
        return hilo_proof.returns_object(retail, BASE, len(code))

    assert check(make)
    assert not check(words(0x03e00008, 0)+make)
    assert not check(make+words(0x10000002, 0))
    assert not check(make+words(0x0080882d))
    assert not check(words(0x0c040081)+make[4:])


def test_character_index_reaches_draw_delay_slot():
    from kl2lib import retained_fields

    body = words(0x2402003c, 0x62001a, 0x1812, 0x50400001, 0x1cd, 0x31840, 0x3a31021,
                 0x27840010, 0x3405ffff, 0x27860014, 0x24070005, 0x0c040040, 0x84480000)

    def check(code):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code)], [])
        return retained_fields.digit_draw(retail, BASE, BASE+256)

    assert check(body)
    for i in range(0, len(body), 4):
        assert not check(body[:i]+words(0x102d)+body[i+4:])


def test_retained_field_rejects_map_aliases_and_retyped_records():
    def check(kind, items):
        retail = binary.Retail([binary.Section(".text", BASE, 4, bytes(4))], items)
        return batch.field_map(retail, DATA.addr+24, kind)

    point = binary.Symbol("point", DATA.addr, False, 28)
    light = binary.Symbol("light", DATA.addr, False, 40)
    alias = binary.Symbol("alias", DATA.addr+26, False, 4)
    assert check("point places", [point])
    assert not check("point places", [point, alias])
    assert not check("point places", [light])
    assert check("light channels", [light])
    assert not check("light channels", [light, alias])
    assert not check("diagnostic", [alias])
    assert not check("RTTI name", [point, alias])
    assert not check("RTTI name", [light])
    assert not check("VIF MPG", [alias])
