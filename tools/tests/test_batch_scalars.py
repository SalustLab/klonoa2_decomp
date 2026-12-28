"""Structural witnesses for aligned words in retained non-code sections."""
import struct

import pytest

from kl2lib import batch, binary, rebuild, scalars
from test_batch import A, ALPHA, BASE, DATA
from test_ownership import words


def section(name, addr, data):
    return binary.Section(name, addr, len(data), data)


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
