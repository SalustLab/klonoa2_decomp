"""Structural witnesses for aligned words in retained non-code sections."""
import struct
from dataclasses import replace

import pytest

from kl2lib import batch, binary, rebuild, scalars
from test_batch import A, ALPHA, BASE, DATA
from test_ownership import words


def section(name, addr, data):
    return binary.Section(name, addr, len(data), data)


def test_light_colour_loop_needs_unsigned_bytes_normalised_by_255():
    code = words(0x982d, 0x27a70030, 0x3c020031, 0x24488000, 0x3c01437f, 0x44810800, 0x202d, 0,
                 0x133100, 0x132880, 0x41880, 0x661821, 0xe31821, 0x851021, 0x481021, 0x90420000,
                 0x44820000, 0x46800020, 0, 0, 0x46010003, 0x24840001, 0x28820004, 0x1440fff2,
                 0xe4600000, 0x26730001, 0x2a620004, 0x1440ffec, 0x202d)

    def hits(text, length=16):
        retail = binary.Retail([section(".text", BASE, text), section(".data", 0x308000, bytes(length))],
                               [binary.Symbol("setup", BASE, True)])
        return scalars.light_colours(retail)

    assert hits(code) == {0x308000, 0x308004, 0x308008, 0x30800c}
    assert not hits(code, 15)
    for i in (0, 2, 3, 4, 15, 20, 22, 26, 27, 28):
        assert not hits(code[:i*4]+words(0)+code[i*4+4:])


def test_ambient_record_needs_the_selected_base_and_all_four_channels():
    # The second assignment is bypassed by the branch. Its slot still runs.
    prefix = words(0x308200ff, 0x14400004, 0x3c020036, 0x3c020031, 0x24558000,
                   0x14620002, 0x3c020036, 0x24550000)
    loop = words(0x202d, 0x27a50060, 0x26b20024, 0x3c01437f, 0x44810800, 0,
                 0x41880, 0xa31821, 0x2441021, 0x90420000, 0x44820000, 0x46800020, 0, 0,
                 0x46010003, 0x24840001, 0x28820004, 0x1440fff4, 0xe4600000)
    record = binary.Symbol("preset", 0x308000, False, 40)

    def hits(text, symbols=(record,), length=40):
        retail = binary.Retail([section(".text", BASE, text), section(".data", 0x308000, bytes(length))],
                               [binary.Symbol("_nkLightInit", BASE, True), *symbols])
        return scalars.ambient_colours(retail)

    code = prefix+loop
    assert hits(code) == {0x308024}
    assert not hits(code, ())
    assert not hits(code, (record, record))
    assert not hits(code, (replace(record, size=36),))
    assert not hits(code, length=39)
    assert not hits(code, (record, binary.Symbol("other", BASE+32, True)))
    for i in (0, 3, 4, 5, 8, 10, 11, 17, 22, 24, 25):
        assert not hits(code[:i*4]+words(0)+code[i*4+4:])
    for bad in (0x24150000, 0x0000a82d, 0x03e00008):
        assert not hits(code[:24]+words(bad)+code[28:])
    assert not hits(prefix+words(0x0c040000, 0)+loop)
    assert not hits(prefix+words(0x2a820003, 0x1440ffec)+loop)
    assert not hits(code[:20]+words(0x14620004)+code[24:])


def test_compiled_colour_array_has_local_extent_and_same_tu_consumer():
    table = batch.Symbol("col.10", DATA.addr, 16, ".data", A.obj, "STT_OBJECT", True)
    func = replace(ALPHA, size=128)
    fields = ((A.start+8, 5, ".data", DATA.addr), (A.start+12, 6, ".data", DATA.addr))
    part = batch.Piece(".data", DATA.addr, 16, A.obj, ".data")
    unit = batch.Unit("a.c", A.obj, "sha", ".text", A.start, 128, 0, 0,
                      (table, func), (), fields, (part,))
    def valid(obj):
        return scalars.compiled_light(obj, DATA.addr, A.start+8)
    assert valid(unit)
    assert not valid(replace(unit, data=(replace(part, size=12),)))
    assert not valid(replace(unit, symbols=(replace(table, local=False), func)))
    assert not valid(replace(unit, symbols=(replace(table, size=12), func)))
    assert not valid(replace(unit, symbols=(table, replace(func, size=100))))
    assert not valid(replace(unit, relocations=fields[:1]))
    assert not valid(replace(unit, relocations=fields+((DATA.addr, 2, ".text", A.start+4),)))


def test_overlay_must_agree_with_vif_and_section_table():
    vu = DATA._replace(name=".vudata", size=24)
    table = rebuild.Section(".DVP.ovlytab", 0x7ffff420, 1, 0, 24, 12, 2, 0, 4, 12)
    names = b"\0.DVP.overlay.test\0"
    strings = rebuild.Section(".DVP.ovlystrtab", 3, 0, 0, 36, len(names), 0, 0, 1, 0)
    overlay = rebuild.Section(".DVP.overlay.test", 0x7ffff421, 5, 0, 56, 16, 0, 0, 1, 0)
    image = words(0, 0x4a020000, A.start+4, 0, A.start+8, 0, 1, vu.addr+8, 0) + names + bytes(17)
    sections = [vu, table, strings, overlay]
    assert scalars.overlays(image, sections) == {vu.addr+i for i in (8, 12, 16, 20)}
    for i in (4, 6, 24, 28, 32):
        bad = bytearray(image)
        bad[i] ^= 1
        with pytest.raises(ValueError):
            scalars.overlays(bad, sections)
    with pytest.raises(ValueError):
        scalars.overlays(image, sections[:-1]+[overlay._replace(size=24)])


def test_only_complete_registered_cie_and_frame_chain():
    data = words(0x300010, 0, 0, 0, 16, 0, 0x78010001, 0x1d0c40, 0x1f4009,
                 12, 24, BASE, 8, 0)
    text = section(".text", BASE, bytes(16))
    def hits(blob):
        return scalars.frame_headers(binary.Retail([text, section(".data", 0x300000, blob)], []))
    assert hits(data) == {0x30001c}
    for off in (0, 24, 40, 44, 48, 52):
        bad = bytearray(data)
        bad[off] ^= 1
        assert not hits(bad)


def test_reduction_constants_are_24_bit_limbs():
    blob = scalars.two_over_pi()
    assert len(blob) == 264
    assert blob[:12] == words(0xa2f983, 0x6e4e44, 0x1529fc)
    assert blob[80:84] == words(0x2ebb44)
    assert blob[-8:] == words(0x60e27b, 0xc08c6b)


def test_only_text_backed_dma_ref_with_matching_counts():
    code = words(0x3c050030, 0x24a50000, 0x0c040004, 0x24c60040, 0x3c021800, 0x2103c,
                 0x34428002, 0xfc820060, 0xfc830068, 0x24830070, 0x0005283c, 0x3c023000, 0x34420002,
                 0x00a22825, 0xfc850070, 0xac600008, 0x3c025000, 0x34420002, 0xac62000c)
    data = section(".data", 0x300000, bytes(32))
    fields = [(BASE, 5, "buf", data.address), (BASE+4, 6, "buf", data.address),
              (BASE+8, 4, "upload", BASE+16)]
    def hits(blob, refs):
        target = binary.Symbol("upload", BASE+16, True)
        return scalars.dma_images(binary.Retail([section(".text", BASE, blob), data], [target]), refs)
    assert hits(code, fields) == set(range(0x300000, 0x300020, 4))
    for bad in (0x03e00008, 0x00c0f809, 0xd, 0x24050000):
        assert not hits(code[:16] + words(bad, 0) + code[16:], fields)
    for i in (0, 8, 14, 16, 24, 44, 48, 68):
        bad = bytearray(code)
        bad[i] ^= 1
        assert not hits(bad, fields)
    assert not hits(code, fields[:2])


def test_glyph_dimensions_and_signed_codes_need_exact_table_boundaries():
    data = bytearray(96)
    struct.pack_into("<Q4h", data, 0, 1234, 2, 3, 8, 22)
    struct.pack_into("<II", data, 16, 0x300000, 0x300010)
    struct.pack_into("<4hI", data, 24, 0, 1, -5, 0, 0x300018)
    def hits(blob):
        retail = binary.Retail([section(".text", BASE, bytes(8)), section(".data", 0x300000, blob)], [])
        return scalars.glyphs(retail, (0x300014, 4), [(0x300020, 4)])
    assert hits(data) == {0x30000c, 0x300018, 0x30001c}
    for i in (12, 16, 20, 24, 26, 30, 32):
        bad = bytearray(data)
        bad[i] ^= 0x80
        with pytest.raises(ValueError):
            hits(bad)


def test_halfword_pair_needs_bounded_table_and_indexed_halfword_load():
    text = words(0x3c020030, 0x24420020, 0x42080, 0x822021, 0x3e00008, 0x8c820000,
                 0x0c040000, 0x24040000, 0x0040202d, 0x30630001, 0x00031840,
                 0x24820014, 0x00431021, 0x84420000)
    data = bytearray(36)
    struct.pack_into("<I", data, 20, 0x00160000)
    struct.pack_into("<I", data, 32, 0x300000)
    def hits(blob, size=28):
        retail = binary.Retail([section(".text", BASE, blob), section(".data", 0x300000, data)],
                               [binary.Symbol("item", 0x300000, False, size)])
        return scalars.point_events(retail, (0x300020, 4), [(BASE+24, 4, "get", BASE)])
    assert hits(text) == {0x300014}
    for bad in (0x24040000, 0x03e00008, 0x00c0f809):
        assert not hits(text[:36] + words(bad, 0) + text[36:])
    assert not hits(text, 20)
    for i in (4, 28, 40, 52):
        bad = bytearray(text)
        bad[i] ^= 1
        assert not hits(bad)


def test_unknown_retained_word_still_blocks():
    unit = batch.Unit("a.c", A.obj, "sha", ".text", A.start, A.size, 0, 4, (ALPHA,), (), ())
    with pytest.raises(batch.UnprovenReference, match="interior"):
        batch.stored_entries(words(A.start+4, 0, 0, 0), [DATA], [unit])
    with pytest.raises(binary.BinaryError):
        batch.stored_entries(words(A.start+4, 0, 0, 0), [DATA], [unit], retail=object(), evidence=[])
    partial = batch.Piece(".data", DATA.addr+2, 2, A.obj, ".data")
    split = batch.Unit("a.c", A.obj, "sha", ".text", A.start, A.size, 0, 4, (ALPHA,), (), (), (partial,))
    with pytest.raises(ValueError, match="split"):
        batch.stored_entries(words(A.start, 0, 0, 0), [DATA], [split])


def test_route_distance_requires_a_referenced_command_and_numeric_comparison():
    code = words(0x24040002, 0x3c050030, 0x0c040010, 0x24a50010, 0x24170307, 0x96630000,
                 0x10770001, 0, 0x0260202d, 0x8fa50004, 0x8fa60000, 0x0c04000c,
                 0x8c820008, 0x00c2102b, 0, 0, 0, 0)
    data = words(0x307, 0x10002, 0x2d0000, 0, 1, 0x300000, 0, 0)
    def hits(text, payload):
        symbols = [binary.Symbol(n, BASE+i, True) for n, i in [
            ("hr_init_obcon", 0), ("hr_gipt_check", 16), ("hr_strt_check", 48), ("hr_init_obconM", 64)]]
        retail = binary.Retail([section(".text", BASE, text), section(".data", 0x300000, payload)], symbols)
        return scalars.route_distances(retail)
    assert hits(code, data) == {0x300008}
    for i in (0, 4, 8, 12, 16, 20, 24, 32, 44, 48, 52):
        bad = bytearray(code)
        bad[i] ^= 1
        assert not hits(bad, data)
    for i in (0, 6, 16, 20):
        bad = bytearray(data)
        bad[i] ^= 1
        assert not hits(code, bad)


@pytest.mark.parametrize("data_base, header", [(0x300000, 0x307), (0x300008, 0x10307)])
def test_compiled_route_requires_command_ownership_and_the_complete_dispatch_chain(data_base, header):
    # Synthetic case 2 selects an object whose first command is a PT96A.
    text = bytearray(0x300)
    def emit(offset, *ops):
        text[offset:offset+4*len(ops)] = words(*ops)

    emit(0, 0x24040002, 0x3c050030, 0x0c040010, 0x24a50010 + data_base - DATA.addr)
    emit(0x40, 0x00a0982d, 0x3c020032, 0x24420000, 0x00101880, 0x621821, 0x8c620000, 0x00400008, 0)
    emit(0x80, 0x8782c66e, 0x1040001d, 0x0220202d, 0x0c040040, 0x0260282d)
    emit(0x100, 0x8ca20000, 0xac820090, 0x24a50004, 0xac800094, 0x03e00008, 0xac850018)
    emit(0x120, 0x3c030030, 0x24630020 + data_base - DATA.addr, 0x84820024, 0x21080, 0x431021, 0x8c420000, 0x40f809, 0)
    emit(0x180, 0x0080882d, 0x8e300018, 0x24120001, 0x8e220090, 0x24170307,
         0x8622001e, 0x54560006, 0x8e130000)
    emit(0x1b0, 0x96630000, 0x10770002, 0, 0, 0x0260202d, 0x8fa50004, 0x8fa60000, 0x0c040080, 0x2610000c)
    emit(0x200, 0x8c820008, 0x00c2102b)
    data = words(header, 0x10002, 0x100014, 0, 1, data_base, 0, 0, 0x100180, 0, 0, 0, 0)
    symbols = [binary.Symbol(name, BASE+offset, True) for name, offset in (
        ("hr_init_obcon", 0), ("hr_init_obconM", 0x40), ("hr_gpt_getset", 0x100),
        ("hr_game_puppet", 0x120), ("hr_gipt_check", 0x180), ("hr_strt_check", 0x200))]
    factory = batch.Unit("factory.c", "/b.o", "sha", ".text", BASE, 256, 0, 0, (), (), (
        (BASE+4, 5, "scene", data_base+16), (BASE+8, 4, ".text", 0x100040), (BASE+12, 6, "scene", data_base+16),
        (BASE+0x44, 5, ".rodata", 0x320000), (BASE+0x48, 6, ".rodata", 0x320000),
        (0x320008, 2, ".text", 0x100080), (BASE+0x8c, 4, "hr_gpt_getset", 0x100100)))
    objects = tuple(batch.Symbol(name, addr, size, ".data", A.obj, "STT_OBJECT", local)
                    for name, addr, size, local in (("cmd", data_base, 12, True), ("scene", data_base+16, 16, False),
                                                    ("handlers", data_base+32, 20, True)))
    owner = batch.Unit("owner.c", A.obj, "sha", ".text", BASE+256, 256, 0, 0, objects, (), (
        (data_base+20, 2, ".data", data_base), (data_base+32, 2, ".text", 0x100180),
        (BASE+0x120, 5, ".data", data_base+32), (BASE+0x124, 6, ".data", data_base+32),
        (BASE+0x1cc, 4, "hr_strt_check", 0x100200)), (batch.Piece(".data", data_base, 52, A.obj, ".data"),))

    def proven(units, code=text, payload=data):
        retail = binary.Retail([section(".text", BASE, bytes(code)), section(".data", data_base, payload),
                                section(".rodata", 0x320000, words(0, 0, 0x100080))], symbols)
        return scalars.compiled_route_distance(retail, units, data_base+8)

    assert proven([factory, owner])
    for invalid in (0x10308, 0x20307):
        assert not proven([factory, owner], payload=words(invalid)+data[4:])
    assert not proven([factory, owner], payload=data[:16]+words(2)+data[20:])
    for subject, other in ((owner, factory), (factory, owner)):
        for rel in subject.relocations:
            assert not proven([other, replace(subject, relocations=tuple(r for r in subject.relocations if r != rel))])
    assert not proven([factory, replace(owner, data=())])
    assert not proven([factory, replace(owner, symbols=objects[1:])])
    assert not proven([factory, replace(owner, relocations=owner.relocations+((data_base+8, 2, ".text", BASE),))])
    for offset in (4, 0x4c, 0x90, 0x114, 0x128, 0x184, 0x19c, 0x1d0, 0x204):
        bad = bytearray(text)
        bad[offset] ^= 1
        assert not proven([factory, owner], bad)


def test_puppet_flags_need_a_local_short_array_and_a_counted_signed_load():
    payload = words(0x2785ff90, 0x10000002, 0x0040202d, 0, 0x0c040008, 0x24060002, 0, 0,
                    0x00a0882d, 0x1240000f, 0x00c0982d, 0x24140001, 0x1a60000c, 0x802d,
                    0x0c040020, 0x86240000, 0x10400004, 0x26100001, 0x8e420094, 0x2821025,
                    0xae420094, 0x14a040, 0x213102a, 0x1440fff6, 0x26310002, *([0]*8))
    array = batch.Symbol("ids", 0x3fe000, 4, ".sdata", A.obj, "STT_OBJECT", True)
    caller = batch.Unit("init.c", A.obj, "sha", ".text", BASE, 32, 0, 0, (array,), (),
                        ((BASE, 7, ".sdata", array.address), (BASE+16, 4, "hr_gpt_resReg1", BASE+32)),
                        (batch.Piece(".sdata", array.address, 4, A.obj, ".sdata"),))
    callee = batch.Unit("flags.c", "/b.o", "sha", ".text", BASE+32, 96, 0, 0, (), (),
                        ((BASE+56, 4, "hr_pflag_check", BASE+128),))

    def hits(code=payload, owner=caller):
        symbols = [binary.Symbol("hr_gpt_resReg1", BASE+32, True), binary.Symbol("hr_pflag_check", BASE+128, True)]
        retail = binary.Retail([section(".text", BASE, code)], symbols)
        return scalars.puppet_flags(retail, [owner, callee])

    assert hits() == {0x3fe000}
    for offset in (0, 4, 8, 16, 20, 32, 56, 60, 92, 96):
        bad = bytearray(payload)
        bad[offset] ^= 1
        assert not hits(bad)
    direct = words(0x0040202d, 0x2785ff90, 0x0c040008, 0x24060002) + payload[16:]
    fields = ((BASE+4, 7, ".sdata", array.address), (BASE+8, 4, "hr_gpt_resReg1", BASE+32))
    direct_caller = replace(caller, relocations=fields)
    assert hits(direct, direct_caller) == {array.address}
    for i in (0, 4, 8, 12, 60, 96):
        bad = bytearray(direct)
        bad[i] ^= 1
        assert not hits(bad, direct_caller)
    assert not hits(direct, replace(direct_caller, relocations=fields[:1]))
    assert not hits(direct, replace(direct_caller, size=12))
    assert not hits(owner=replace(caller, symbols=(replace(array, size=2),)))
    assert not hits(owner=replace(caller, relocations=caller.relocations[:1]))
    assert not hits(owner=replace(caller, relocations=caller.relocations+((array.address, 2, ".text", BASE),)))


def test_compiled_vector_requires_both_gp_loads_and_halfword_stores():
    from kl2lib import ui_fields

    address = 0x3fe000
    vector = batch.Symbol("pos", address, 4, ".sdata", A.obj, "STT_OBJECT", False)
    fn = replace(ALPHA, address=BASE, size=20)
    owner = batch.Unit("draw.c", A.obj, "sha", ".text", BASE, 20, 0, 0, (vector, fn), (),
                       ((BASE, 7, ".sdata", address), (BASE+12, 7, ".sdata", address+2)),
                       (batch.Piece(".sdata", address, 4, A.obj, ".sdata"),))
    body = words(0x9782ff90, 0x00431021, 0xa7a20000, 0x9782ff92, 0xa7a20002)

    def proven(unit, code=body):
        retail = binary.Retail([section(".text", BASE, code), section(".sdata", address, words(0x100014))],
                               [binary.Symbol("pos", address, False, 4)])
        return ui_fields.compiled_vector(retail, [unit], address)

    assert proven(owner)
    for offset in range(0, 20, 4):
        assert not proven(owner, body[:offset]+words(0)+body[offset+4:])
    for rel in owner.relocations:
        assert not proven(replace(owner, relocations=(rel,)))
    for rel in ((address, 2, ".text", BASE), (BASE+8, 7, ".sdata", address)):
        assert not proven(replace(owner, relocations=owner.relocations+(rel,)))
    assert not proven(replace(owner, data=()))
    assert not proven(replace(owner, symbols=(vector, replace(fn, size=16))))
    assert not proven(replace(owner, symbols=(replace(vector, size=8), fn)))
