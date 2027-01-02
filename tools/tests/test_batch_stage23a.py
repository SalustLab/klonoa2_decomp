"""Counted route intervals in a synthetic compiled map object."""
import struct
from types import SimpleNamespace

import pytest

from kl2lib import batch, scalars


def interval():
    memory = bytearray(0x5000)
    symbols = []

    def add(name, addr, size, code=False):
        symbols.append(batch.Symbol(name, addr, size, ".text" if code else ".data",
                                    "map.o", "STT_FUNC" if code else "STT_OBJECT", True))

    def write(addr, *words):
        struct.pack_into(f"<{len(words)}I", memory, addr, *words)

    add("hr_mapexpl_set", 0x100, 44, True)
    add("hr_mapexpl_after", 0x200, 24, True)
    add("hr_route_clip", 0x300, 56, True)
    add("hr_route_clipM", 0x400, 80, True)
    add("objects", 0x2000, 96)
    add("routes", 0x3000, 32)
    write(0x110, 0x0080802d, 0x24020030, 0x00a22818, 0x3c020000, 0x24422000, 0x00a21021, 0xae0200c4)
    write(0x20c, 0x0080802d, 0x0c0000c0, 0x8e0400c4)
    write(0x310, 0x0080802d)
    write(0x324, 0x8e040024, 0x8e050020, 0x0040302d, 0x0c000100, 0x8e27008c)
    write(0x400, 0x18a00011, 0x0000182d, 0x8c820000, 0x54c2000b, 0x24630001,
          0x8c820004, 0x00e2102a, 0x54400007, 0x24630001, 0x8c820008, 0x0047102a,
          0x54400003, 0x24630001, 0x03e00008, 0x24620001, 0x0065102a, 0x1440fff1,
          0x24840010, 0x03e00008, 0x0000102d)
    write(0x2050, 2, 0x3000)
    write(0x3000, 1, 0, 15, 0, 2, 16, 0x100004, 0)
    rels = [(0x11c, 5, ".data", 0x2000), (0x120, 6, ".data", 0x2000),
            (0x210, 4, ".text", 0x300), (0x330, 4, ".text", 0x400), (0x2054, 2, ".data", 0x3000)]
    unit = SimpleNamespace(symbols=symbols, obj="map.o", relocations=rels,
                           data=[batch.Piece(".data", 0x2000, 0x1020, "map.o", ".data")])
    retail = SimpleNamespace(read=lambda a, n: memory[a:a+n], word=lambda a: struct.unpack_from("<I", memory, a)[0])
    return retail, unit, write


def test_counted_interval():
    retail, unit, _ = interval()
    assert scalars.compiled_route_limit(retail, [unit], 0x3018)
    for offset in (0, 4, 12, 16, 20, 28, 40):
        assert not scalars.compiled_route_limit(retail, [unit], 0x3000+offset)


@pytest.mark.parametrize("site", [0x114, 0x120, 0x128, 0x214, 0x324, 0x328, 0x330, 0x424,
                                  0x428, 0x444, 0x2050, 0x2054])
def test_broken_route_chain(site):
    retail, unit, write = interval()
    write(site, 1)
    assert not scalars.compiled_route_limit(retail, [unit], 0x3018)


@pytest.mark.parametrize("index", range(6))
def test_route_relocations(index):
    retail, unit, _ = interval()
    if index == 5:
        unit.relocations.append((0x3018, 2, ".text", 0x100004))
    else:
        unit.relocations.pop(index)
    assert not scalars.compiled_route_limit(retail, [unit], 0x3018)


@pytest.mark.parametrize("damage", [None, "call", "argument", "height", "width", "alias", "missing"])
def test_gradient_size(damage):
    from kl2lib import ui_fields

    code = {0x100: 0x2786fff0, 0x104: 0x27880030, 0x108: 0x27890040,
            0x10c: 0x0c000080, 0x110: 0x24070002}
    for offset in (0, 2):
        pc = 0x23c + offset*16
        code.update({pc: 0x94820000 + offset, pc+4: 0x94c30000 + offset,
                     pc+8: 0x00431021, pc+12: 0x00471023, pc+16: 0xa7820000 + offset})
    rels = [(0x100, 7, ".sdata", 0x4000), (0x10c, 4, "kz_Set_Box_VGrad", 0x200)]
    if damage == "alias":
        rels.append((0x118, 7, ".sdata", 0x4002))
    elif damage == "missing":
        rels.pop()
    elif damage:
        code[{"argument": 0x104, "call": 0x10c, "height": 0x260, "width": 0x240}[damage]] = 0
    unit = SimpleNamespace(obj="ui.o", relocations=rels,
                           data=[batch.Piece(".sdata", 0x4000, 4, "ui.o", ".sdata")],
                           symbols=[batch.Symbol("size", 0x4000, 4, ".sdata", "ui.o", "STT_OBJECT", False),
                                    batch.Symbol("draw", 0x100, 32, ".text", "ui.o", "STT_FUNC", False)])
    retail = SimpleNamespace(gp=0x4010, word=code.get,
                             lookup=lambda name: SimpleNamespace(address=0x200, span=120))
    assert ui_fields.gradient_size(retail, [unit], 0x4000) == (damage is None)


def test_counted_lower_bound_has_the_same_live_comparison_and_descriptor():
    retail, unit, write = interval()
    assert scalars.compiled_route_limit(retail, [unit], 0x3014, lower=True)
    for offset in [0, 8, 12, 16, 24, 28, 40]:
        assert not scalars.compiled_route_limit(retail, [unit], 0x3000+offset, lower=True)
    write(0x414, 0x8c820008)
    assert not scalars.compiled_route_limit(retail, [unit], 0x3014, lower=True)
