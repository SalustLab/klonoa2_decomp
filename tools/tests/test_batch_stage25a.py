"""Synthetic counted constructor table, handler storage and GCC 2 RTTI."""
import struct
from dataclasses import replace

import pytest

from kl2lib import batch, binary, constructors
from test_ownership import words

PC, DATA, SMALL, VT = 0x100000, 0x120100, 0x130000, 0x140000
OBJ = "/owner.o"
NAME = "_GLOBAL_$I$_3Box$state"


def fixture():
    # Six individual stores followed by loops over three and eight elements.
    code = bytearray(words(
        0x3c050014, 0x3c020012, 0x3c060014, 0x3c070014, 0x3c080014, 0x3c030014, 0x3c090014,
        0x24a500a8, 0x24630048, 0x3c040012, 0x24c60090, 0x24e70078, 0x25080060, 0x25290030,
        0xac450104, 0x3c0a0012, 0xac830114, 0x3c020014, 0xaf86ff0c, 0x24420018, 0xaf87ff14,
        0x254a0128, 0xaf88ff1c, 0x24030002, 0xaf89ff24, 0x2404ffff, 0xad420004, 0x2463ffff,
        0x254a000c, 0, 0, 0x1464fffa, 0, 0x3c030014, 0x3c020012, 0x24420150, 0x24630000,
        0x24040007, 0x2405ffff, 0, 0xac430004, 0x2484ffff, 0x2442000c, 0, 0, 0x1485fffa, 0,
        0x03e00008, 0))
    code.extend(bytes(0x600-len(code)))
    data = bytearray(0x200)
    struct.pack_into("<3I", data, 0, 2, PC+0x500, PC)
    ro = bytearray(0x200)
    labels = [binary.Symbol("__sn_cpp_structors_count", DATA-256, False, 4),
              binary.Symbol("__sn_cpp_structors", DATA-252, False, 8),
              binary.Symbol("__rtti_si", PC+0x500, True)]
    symbols = [batch.Symbol(NAME, PC, 196, ".text", OBJ, "STT_FUNC", False),
               batch.Symbol("_3Box$state", SMALL, 4, ".sdata", OBJ, "STT_OBJECT", False)]
    for i, (section, addr, size) in enumerate([
            (".data", DATA, 12), (".data", DATA+16, 24), (".data", DATA+40, 36),
            (".data", DATA+80, 96), *((".sdata", SMALL+j, 8) for j in (8, 16, 24, 32))]):
        symbols.append(batch.Symbol(f"item{i}", addr, size, section, OBJ, "STT_OBJECT", False))
    imports, fields = [], []
    for i, (hi, lo) in enumerate([(33, 36), (17, 19), (6, 13), (5, 8), (4, 12), (3, 11), (2, 10), (0, 7)]):
        tag = "Q23box1" + chr(65+i)
        name = "_vt$" + tag
        addr, fn, string = VT+i*24, PC+256+96*i, 256+16*i
        imports.append(batch.Symbol(name, addr, 24, ".rodata", batch.RETAINED, "STT_OBJECT", False))
        labels.extend([binary.Symbol(name, addr, False, 24), binary.Symbol("type"+str(i), fn, True)])
        struct.pack_into("<6I", ro, i*24, 0, fn, 0, PC+0x500, 0, PC+0x500)
        struct.pack_into("<5I", code, fn-PC+36, 0x3c050014, 0x0200202d, 0x27860000, 0x0c040140, 0x24a50000+string)
        ro[string:string+len(tag)] = tag.encode()
        fields.extend([(PC+4*hi, 5, name, addr), (PC+4*lo, 6, name, addr)])
    for hi, lo, offset in [(1, 14, 4), (9, 16, 20), (15, 21, 40), (34, 35, 80)]:
        fields.extend([(PC+4*hi, 5, ".data", DATA+offset), (PC+4*lo, 6, ".data", DATA+offset)])
    fields.extend((PC+4*i, 7, ".sdata", SMALL+j) for i, j in zip((18, 20, 22, 24), (12, 20, 28, 36)))
    pieces = (batch.Piece(".data", DATA, 176, OBJ, ".data"), batch.Piece(".sdata", SMALL, 40, OBJ, ".sdata"))
    unit = batch.Unit("src/owner.cc", OBJ, "pin", ".text", PC, 196, 0, 0, tuple(symbols),
                      tuple(imports), tuple(fields), pieces)
    retail = binary.Retail([binary.Section(".text", PC, len(code), code),
                            binary.Section(".data", DATA-256, len(data), data),
                            binary.Section(".sdata", SMALL, 40, bytes(40)),
                            binary.Section(".rodata", VT, len(ro), ro)], labels, gp=SMALL+256)
    return retail, unit


def test_counted_constructor():
    retail, unit = fixture()
    assert constructors.verify(retail, unit) == DATA-248
    for s in (unit.symbols[0], *unit.imports):
        with pytest.raises(ValueError):
            batch.symbol_name(s, True)
    verified = batch.checked_handlers(retail, unit)
    for s in (verified.symbols[0], *verified.imports):
        assert batch.symbol_name(s, True) == s.name
        with pytest.raises(ValueError):
            batch.identifier(s.name)


@pytest.mark.parametrize("section,offset", [
    (".data", 0), (".data", 8), (".text", 26*4), (".text", 37*4), (".text", 48*4),
    (".text", 256+48), (".text", 256+52), (".rodata", 256), (".rodata", 8),
    *((".rodata", i*24+4) for i in range(8))])
def test_reject_altered_retail(section, offset):
    retail, unit = fixture()
    retail.section(section).data[offset] ^= 1
    with pytest.raises(ValueError):
        constructors.verify(retail, unit)


@pytest.mark.parametrize("index,change", [
    (0, dict(local=True)), (0, dict(name=NAME+";")), (0, dict(size=192)),
    (1, dict(name="_3Box$wrong")), (2, dict(obj="/other.o")), (4, dict(size=24)),
    (5, dict(address=DATA+76)), (9, dict(section=".data"))])
def test_reject_unowned_storage(index, change):
    retail, unit = fixture()
    syms = list(unit.symbols)
    syms[index] = replace(syms[index], **change)
    with pytest.raises(ValueError):
        constructors.verify(retail, replace(unit, symbols=tuple(syms)))


def test_reject_duplicate_slot_and_unproven_fields():
    retail, unit = fixture()
    for bad in (replace(unit, relocations=unit.relocations[1:]), replace(unit, imports=unit.imports[1:]),
                replace(unit, data=unit.data[:1]), replace(unit, size=200)):
        with pytest.raises(ValueError):
            constructors.verify(retail, bad)
    struct.pack_into("<I", retail.section(".data").data, 4, PC)
    with pytest.raises(ValueError):
        constructors.verify(retail, unit)


def test_require_peer_ownership_and_relocated_type_names():
    retail, unit = fixture()
    peer = "/peer.o"
    syms = tuple(batch.Symbol("type"+str(i), PC+256+96*i, 76, ".text", peer, "STT_FUNC", False)
                 for i in range(8))
    methods = (batch.Symbol("method", PC+0x500, 8, ".text", peer, "STT_FUNC", False),)
    fields = tuple(r for i, s in enumerate(syms) for r in (
        (s.address+36, 5, ".rodata", VT+256+i*16), (s.address+52, 6, ".rodata", VT+256+i*16),
        (s.address+48, 4, "__rtti_si", PC+0x500)))
    owner = batch.Unit("src/peer.cc", peer, "pin", ".text", PC+256, 1032, 0, 0,
                       syms+methods, (), fields, (batch.Piece(".rodata", VT+256, 256, peer, ".rodata"),))
    constructors.verify_graph(retail, unit, [unit, owner])
    for bad in (replace(owner, symbols=syms), replace(owner, relocations=fields[:-1]),
                replace(owner, data=()), replace(owner, data=owner.data+(
                    batch.Piece(".data", DATA-248, 4, peer, ".data"),))):
        with pytest.raises(ValueError):
            constructors.verify_graph(retail, unit, [unit, bad])


@pytest.mark.parametrize("name", ["_GLOBAL_$D$_3Box$state", "_GLOBAL_$I$_3Box$state\n",
                                  "_GLOBAL_$I$_4Box$state", "_vt$Q24box1A", "_vt$Q23box1A;"])
def test_no_untrusted_spelling_reaches_gold(name):
    _, unit = fixture()
    with pytest.raises(ValueError):
        batch.symbol_name(replace(unit.imports[0] if name.startswith("_vt") else unit.symbols[0], name=name), True)
