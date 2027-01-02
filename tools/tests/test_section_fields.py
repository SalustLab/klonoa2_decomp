"""Synthetic checks for a retained point record and the existing compiled UI witness."""
import struct
from dataclasses import replace

from kl2lib import binary, ui_fields, batch, scalars
from kl2lib.scalars import point_event_sites


def pack(*words):
    return struct.pack(f"<{len(words)}I", *words)


def section(name, address, data):
    return binary.Section(name, address, len(data), data)


def test_compiled_channels_require_matching_owner_and_caller(tmp_path):
    from test_batch_stage26a import light_proof

    proof = light_proof(tmp_path)
    base, data, obj = 0x100000, 0x308000, "/split/lamp.o"
    size = proof.retail.section(".text").size
    body = batch.Piece(".text", base, size, obj, ".text.use")
    piece = batch.Piece(".data", data, 40, obj, ".data")
    use = batch.Symbol("use", base, size, ".text", obj, "STT_FUNC", False)
    lamp = batch.Symbol("lamp", data, 40, ".data", obj, "STT_OBJECT", True)
    rels = ((base, 5, ".data", data), (base+4, 6, ".data", data))
    unit = batch.SectionedUnit("src/lamp.c", obj, "", ".text", base, size, 0, 0,
                               (use, lamp), (), rels, (piece,), text_sections=(body,))

    def check(u=unit):
        return scalars.retained_literal(proof, data+24, ".data", {data+24: piece}, set(u.text_words()),
                                        provider=u)

    assert check() == ("light channels", base, "src/lamp.c", "use")
    assert not check(replace(unit, source="src/other.c"))
    assert not check(replace(unit, text_sections=()))
    assert not check(replace(unit, symbols=(use, replace(lamp, local=False))))
    assert not check(replace(unit, symbols=(use, lamp, replace(lamp, name="other"))))
    assert not check(replace(unit, symbols=(replace(use, size=8), lamp)))
    assert not check(replace(unit, relocations=rels[1:]))
    assert not check(replace(unit, relocations=rels+((data+28, 2, ".text", base),)))
    assert batch.compiled_light_row(proof, unit, data+24, None)
    assert batch.compiled_light_row(proof, unit, data+28, None)
    assert batch.compiled_light_row(proof, unit, data+32, None)
    assert not batch.compiled_light_row(proof, unit, data+36, None)
    assert not batch.compiled_light_row(proof, unit, data+28, "ambient colour")
    assert not batch.compiled_light_row(proof, unit, data+20, None)
    assert not batch.compiled_light_row(proof, unit, data+25, None)


def test_compiled_ambient_requires_the_fourth_rgba_loop_and_an_aligned_hit_needs_a_map(tmp_path):
    from test_batch_stage26a import COLOURS, light_proof

    tail = pack(0x27a50060, 0x26b20024, 0x3c01437f, 0x44810800, 0, 0x41880, 0xa31821,
                0x2441021, 0x90420000, 0x44820000, 0x46800020, 0, 0, 0x46010003,
                0x24840001, 0x28820004, 0x1440fff4, 0xe4600000)
    base, data, obj = 0x100000, 0x308000, "/lamp.o"
    piece = batch.Piece(".data", data, 40, obj, ".data")
    lamp = batch.Symbol("lamp", data, 40, ".data", obj, "STT_OBJECT", True)
    dest = batch.Symbol("array", 0x120000, 16, ".data", "/a.o", "STT_OBJECT", False)
    part = batch.Piece(".data", dest.address, dest.size, dest.obj, ".data")
    label = binary.Symbol("array", dest.address, False, 16)
    owned = {data+28: piece, 0x120004: part}

    def check(code=tail, labels=(label,)):
        proof = light_proof(tmp_path, loop=COLOURS+code, extra=labels)
        size = proof.retail.section(".text").size
        use = batch.Symbol("use", base, size, ".text", obj, "STT_FUNC", False)
        rels = ((base, 5, ".data", data), (base+4, 6, ".data", data))
        unit = batch.Unit("src/lamp.c", obj, "", ".text", base, size, 0, 0, (use, lamp), (), rels, (piece,))
        return (batch.compiled_light_row(proof, unit, data+36, None),
                batch.compiled_scalar(proof, [unit], owned, dest, data+28, 0x120004, ".data"))

    assert check() == (True, (data+28, 0x120004, "compiled light channels"))
    assert check(labels=())[1] is None
    assert check(labels=(replace(label, size=8),))[1] is None
    for i in (4, 32, 60, 64, 68):
        assert not check(tail[:i] + pack(0) + tail[i+4:])[0]
    assert not check(pack(0x24150000)+tail)[0]


def test_scalar_collision_needs_an_exclusive_definition_or_no_map_label():
    code = section(".text", 0x100000, bytes(8))
    data = section(".data", 0x300000, bytes(64))
    part = batch.Piece(".data", 0x300000, 64, "/a.o", ".data")
    dest = batch.Symbol("array", 0x300010, 32, ".data", "/a.o", "STT_OBJECT", False)
    label = binary.Symbol("array", dest.address, False, 32)

    def proven(*symbols, item=dest, target=0x300020):
        return batch.scalar_destination(binary.Retail([code, data], list(symbols)), part, item, target)

    assert proven() and proven(label)
    assert not proven(replace(label, size=12))
    assert not proven(label, replace(label, name="alias", address=0x300014, size=4))
    assert not proven(replace(label, name="other"))
    assert not proven(label, target=dest.address)
    assert not proven(label, target=dest.address+dest.size)
    assert not proven(label, item=replace(dest, local=True))
    assert not proven(item=replace(dest, size=56))
    assert not proven(item=replace(dest, obj="/other.o"))


def test_preset_assigned_in_branch_slot_needs_the_zero_arm_and_join(tmp_path):
    from test_batch_stage26a import light_proof

    prefix = pack(0x3c020034, 0x8c440004, 0x248300ff, 0x2402ffff, 0x44102a, 0x82180b, 0x31a03,
                  0x24020007, 0x1462000e, 0x3c020034, 0x308300ff, 0x10600005, 0x24020003,
                  0x10620006, 0x3c020034, 0x10000008, 0x8c430004)
    game = binary.Symbol("GameGbl", 0x340000, False, 8)

    def proven(code=prefix, gap=0x10000003):
        proof = light_proof(tmp_path, prefix=code, gap=pack(gap), tail=pack(0x3c020031, 0x24558028),
                            extra=(game,))
        base, data, obj = 0x100000, 0x308000, "/split/lamp.o"
        size = proof.retail.section(".text").size
        body = batch.Piece(".text", base, size, obj, ".text.use")
        piece = batch.Piece(".data", data, 40, obj, ".data")
        use = batch.Symbol("use", base, size, ".text", obj, "STT_FUNC", False)
        lamp = batch.Symbol("lamp", data, 40, ".data", obj, "STT_OBJECT", True)
        rels = ((base+68, 5, ".data", data), (base+76, 6, ".data", data))
        unit = batch.SectionedUnit("src/lamp.c", obj, "", ".text", base, size, 0, 0, (use, lamp), (),
                                   rels, (piece,), text_sections=(body,))
        return batch.compiled_light_row(proof, unit, data+24, None)

    assert proven()
    assert not proven(gap=0x10000002)
    assert not proven(gap=0x14400003)
    assert not proven(prefix.replace(pack(0x10600005), pack(0x10600004)))
    assert not proven(prefix.replace(pack(0x308300ff), pack(0x308300fe)))


def test_direct_event_requires_independent_indexed_field_and_gp_consumers():
    base, records, small = 0x100000, 0x300000, binary.GP-0x60
    table = records+64
    text = pack(0x3c020030, 0x24420040, 0x42080, 0x822021, 0x3e00008, 0x8c820000,
                0x0c040000, 0x24040000, 0x0040202d, 0x30630001, 0x00031840,
                0x24820014, 0x00431021, 0x84420000,
                0x0c040000, 0x24040001, 0x84430014, 0xaf83ffa0, 0x84420010, 0xaf82ffa4)
    data = (bytes(16)+pack(0x10000100, 0x00160000, 0x001d0021, 0)+bytes(16)
            +pack(0x30003000, 0x001a001a, 0x00200020, 0, records, records+32))
    symbols = [binary.Symbol("record", records, False, 28), binary.Symbol("second", records+32, False, 28),
               binary.Symbol("kzWM_Get_PointInfo", base, True), binary.Symbol("Points", table, False, 8),
               binary.Symbol("clear_event_no", small, False, 4), binary.Symbol("point_vision", small+4, False, 4)]
    fields = [(base, 5, "Points", table), (base+4, 6, "Points", table),
              (base+24, 4, "kzWM_Get_PointInfo", base), (base+56, 4, "kzWM_Get_PointInfo", base),
              (base+68, 7, "clear_event_no", small), (base+76, 7, "point_vision", small+4)]

    def sites(code=text, raw=data, labels=symbols, rels=fields):
        retail = binary.Retail([section(".text", base, code), section(".data", records, raw),
                                section(".sdata", small, bytes(8))], labels)
        return point_event_sites(retail, (table, 8), rels)

    assert sites() == {0x300014, 0x300034}
    for i in range(0, len(text), 4):
        changed = bytearray(text)
        changed[i] ^= 2
        assert 0x300034 not in sites(code=changed), i
    for i in (48, 52, 56, 60, 64, 68):
        changed = bytearray(data)
        changed[i] ^= 1
        assert 0x300034 not in sites(raw=changed), i
    for i in range(len(fields)):
        assert 0x300034 not in sites(rels=fields[:i]+fields[i+1:]), i
    assert 0x300034 not in sites(labels=symbols+[symbols[1]])
    assert 0x300034 not in sites(labels=symbols+[symbols[2]])
    assert 0x300034 not in sites(labels=symbols+[symbols[4]])
    assert 0x300034 not in sites(rels=fields+[(records+52, 2, ".text", base)])


def test_compiled_vector_rejects_an_extra_alias_or_relocated_value():
    obj, base, addr = "/a.o", 0x100000, binary.GP-0x80
    symbols = (batch.Symbol("draw", base, 40, ".text", obj, "STT_FUNC", False),
               batch.Symbol("panel", addr, 4, ".sdata", obj, "STT_OBJECT", False))
    refs = tuple((base+p, 7, ".sdata", addr+d) for p,d in ((0,0),(12,2),(20,0),(32,2)))
    code = pack(0x9782ff80, 0x00431021, 0xa7a20000, 0x9782ff82, 0xa7a20002,
                0x9782ff80, 0x00501021, 0xa7a20000, 0x9782ff82, 0xa7a20002)

    def proven(relocs=refs, text=code):
        unit = batch.Unit("draw.c", obj, "sha", ".text", base, 40, 0, 0, symbols, (), relocs,
                          (batch.Piece(".sdata", addr, 4, obj, ".sdata"),))
        retail = binary.Retail([section(".text", base, text), section(".sdata", addr, pack(0x100014))],
                               [binary.Symbol("panel", addr, False, 4)])
        return ui_fields.compiled_vector(retail, [unit], addr)

    assert proven()
    assert not proven(refs[:-1])
    assert not proven(refs+((addr, 2, ".text", base+20),))
    assert not proven(refs+((base+8, 7, ".sdata", addr),))
    assert not proven(text=code[:20]+pack(0x8f82ff80)+code[24:])
