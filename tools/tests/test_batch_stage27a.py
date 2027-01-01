"""Retained selector origins require an indexed record and its actual mark callback."""
from kl2lib import binary, ui_fields
from test_batch_scalars import section
from test_ownership import words


def test_selector_origins_follow_dispatch_and_both_coordinates():
    draw, mark, sprite = 0x100000, 0x100200, 0x100300
    text = bytearray(0x320)
    text[20:36] = words(0x3c020030, 0x24420060, 0x42080, 0x822021)
    text[40:44] = words(0x8c900000)
    text[316:328] = words(0x8e02002c, 0x40f809, 0x200202d)
    text[524:528] = words(0x80802d)
    text[672:724] = words(0x27a40040, 0x96020000, 0x96030004, 0x431021, 0xa7a20040,
                          0x96020002, 0x96030006, 0x431021, 0xa7a20042, 0x3405ffff,
                          0x2786d608, 0x0c0400c0, 0x2407006c)
    data = bytearray(104)
    data[:4] = words(0x2c0118)
    data[44:48] = words(mark)
    data[48:52] = words(0x2c0118)  # Same bytes, different callback.
    data[92:96] = words(mark+4)
    data[96:] = words(0x300000, 0x300030)
    fields = [(draw+20, 5, "Selectors", 0x300060), (draw+24, 6, "Selectors", 0x300060),
              (mark+204, 4, ".text", sprite)]

    def hits(rels, extent=8):
        retail = binary.Retail([section(".text", draw, bytes(text)), section(".data", 0x300000, bytes(data))],
                               [binary.Symbol("Selectors", 0x300060, False, extent)])
        return ui_fields.selector_origins(retail, rels, draw, mark, sprite)

    assert hits(fields) == {0x300000}
    assert not hits(fields, extent=4)
    for i in range(len(fields)):
        assert not hits(fields[:i]+fields[i+1:])
    for blob, offsets in ((data, (44, 96, 100)), (text, (20, 32, 40, 316, 320, 324, 524, 672, 676,
                                                       684, 688, 692, 700, 704, 716))):
        for offset in offsets:
            blob[offset] ^= 1
            assert not hits(fields)
            blob[offset] ^= 1
