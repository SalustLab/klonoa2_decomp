"""Synthetic controls for retained GIM pixels that resemble text addresses."""
from dataclasses import replace

from kl2lib import batch, binary, scalars
from test_batch import BASE
from test_ownership import words


def test_gim_pixels_need_the_retained_argument_and_compiled_four_bit_transfer():
    image, table, upload = 0x308000, 0x318000, BASE+0x100
    # 32 by 2 at four bits per pixel. Only the two pixel qwords are covered.
    header = words(0x4d4947, 1, 0, 0, 0x14010000, 0, 0, 0x00020020)
    palette = words(0x10000, 0, 0, 0x20008)+bytes(64)
    data = header+words(BASE+4, 0, 0, 0, 0, 0, 0, BASE+8)+palette
    caller = words(0x8c620010, 0x10400019, 0x3c100031, 0x0260282d, 0x26108000, 0x24063e40,
                   0x0200202d, 0x24073e00, 0x0c040040, 0x264824e0)
    text = bytearray(0x508)
    text[:len(caller)] = caller

    def emit(offset, *ops):
        start = upload-BASE+offset
        text[start:start+4*len(ops)] = words(*ops)

    emit(0x40, 0x0080882d)
    emit(0xf0, 0x1040000d, 0x00a0802d)
    emit(0x120, 0x1000000b, 0x00021078)
    emit(0x160, 0x0c040140, 0x0200202d)
    emit(0x1d8, 0x92230013, 0x2c620015, 0x10400012, 0x26250020, 0x3c020032, 0x31880,
         0x24428000, 0x621821, 0x8c640000, 0x800008, 0)
    emit(0x224, 0x10000002, 0x24020004, 0x102d, 0x962c001c, 0xa0582d, 0x962d001e,
         0x4c1018, 0x8e040010, 0x4d1018, 0x210c2, 0x2442000f, 0x10800005, 0x25102)
    emit(0x258, 0xde020018, 0x8e030020, 0x431025, 0xfc820000, 0x24027fff, 0x4a102b,
         0x10400028, 0xae000020)
    emit(0x314, 0x8e090000, 0x8e020004, 0x3c031000, 0x8e070008, 0xa303c, 0x24420001,
         0x3c044000, 0x431025, 0x6303e, 0x34038000, 0x31b3c, 0x24e50001, 0xc33025,
         0x8e08000c, 0x1442025, 0x2103c, 0xfe060018, 0x2103e, 0x52900, 0x4203c,
         0xfd020000, 0xa92821, 0x71900, 0x4203e, 0xb303c, 0x24a20010, 0x862025,
         0x1231821, 0x24e70003, 0xae030010, 0xfca40000)
    ro = bytes(80)+words(upload+0x224)
    rels = ((upload+0x160, 4, ".text", BASE+0x500),
            (upload+0x1e8, 5, ".rodata", table), (upload+0x1f0, 6, ".rodata", table),
            (table+80, 2, ".text", upload+0x224))
    part = batch.Piece(".rodata", table, len(ro), "a.o", ".rodata")
    fn = batch.Symbol("upload", upload, 0x400, ".text", "a.o", "STT_FUNC", False)
    unit = batch.Unit("a.cc", "a.o", "sha", ".text", upload, fn.size, 0, 0, (fn,), (), rels, (part,))
    names = [binary.Symbol("draw", BASE, True), binary.Symbol("upload", upload, True),
             binary.Symbol("packet", BASE+0x500, True),
             binary.Symbol("next", image+len(data), False, 4)]

    def check(raw=data, code=text, cases=ro, units=(unit,), symbols=names):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), bytes(code)),
                                binary.Section(".data", image, len(raw), raw),
                                binary.Section(".rodata", table, len(cases), cases)], symbols)
        return scalars.gim_pixels(retail, units)

    assert check() == set(range(0x308020, 0x308040, 4))
    # A compiled caller must still identify the exact complete image and the upload function.
    mapped = binary.Symbol("texture", image, False, len(data))
    fields = ((BASE+8, 5, "texture", image), (BASE+16, 6, "texture", image), (BASE+32, 4, "upload", upload))
    draw = batch.Symbol("draw", BASE, 112, ".text", "b.o", "STT_FUNC", False)
    src = batch.Symbol("texture", image, 0, ".data", batch.RETAINED, "STT_OBJECT", False)
    linked = batch.Unit("b.cc", "b.o", "sha", ".text", BASE, 112, 0, 0, (draw,), (src, fn), fields)
    assert check(units=(unit, linked), symbols=names+[mapped]) == set(range(0x308020, 0x308040, 4))
    assert not check(units=(unit, linked))
    for bad in [replace(mapped, size=len(data)-4), replace(mapped, address=image+4), replace(mapped, is_func=True)]:
        assert not check(units=(unit, linked), symbols=names+[bad])
    for other in [replace(linked, imports=(fn,)), replace(linked, size=36),
                  *[replace(linked, relocations=tuple(r for r in fields if r != rel)) for rel in fields]]:
        assert not check(units=(unit, other), symbols=names+[mapped])
    # The caller is in a hole between two separately linked text sections.
    near = batch.Piece(".text", BASE-8, 8, "b.o", ".text.first")
    far = batch.Piece(".text", BASE+128, 16, "b.o", ".text.last")
    other = batch.SectionedUnit("b.c", "b.o", "sha", ".text", BASE-8, 24, 0, 0, (), (), (),
                                text_sections=(near, far))
    assert check(units=(unit, other)) == set(range(0x308020, 0x308040, 4))
    assert not check(units=(unit, replace(other, text_sections=(near, replace(far, start=BASE+32)))))
    # The saved argument has to survive until the pixel-format dispatch.
    for offset, op in ((0x108, 0x24040000), (0x144, 0x24110000), (0x1ac, 0x03e00008),
                       (0x1c0, 0x1000007f), (0x2c0, 0x0c040040), (0x264, 0x24110000),
                       (0x264, 0x0c040140), (0x194, 0x0000000d)):
        assert not check(code=text[:offset]+words(op)+text[offset+4:])
    assert not check(units=())
    assert not check(units=(unit, unit))
    assert not check(units=(replace(unit, symbols=(replace(fn, size=0x38c),)),))
    assert not check(units=(replace(unit, data=()),))
    assert not check(units=(replace(unit, data=(part, replace(part, start=image+32))),))
    assert not check(symbols=names+[binary.Symbol("alias", image+36, False, 4)])
    assert not check(symbols=names+[binary.Symbol("other", upload+0x200, True)])
    assert not check(symbols=names+[binary.Symbol("duplicate", upload, True)])
    assert not check(symbols=names[:-1])
    assert not check(cases=bytes(80)+words(upload+0x21c))
    for rel in rels:
        assert not check(units=(replace(unit, relocations=tuple(r for r in rels if r != rel)),))
    for offset in (*range(0, 32), *range(64, 80)):
        bad = bytearray(data)
        bad[offset] ^= 1
        assert not check(raw=bytes(bad))
    for raw in (data[:-1], data+data, data[:28]+bytes(4)+data[32:]):
        assert not check(raw=raw)
    for offset in (*range(0, len(caller), 4), 0x140, 0x2d8, 0x2e4, 0x2f0, 0x324, 0x328, 0x330,
                   0x338, 0x344, 0x354, 0x370, 0x42c, 0x454, 0x48c):
        bad = text.copy()
        bad[offset] ^= 1
        assert not check(code=bad)
