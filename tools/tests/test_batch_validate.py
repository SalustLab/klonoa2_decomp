"""Synthetic multi-provider ELF32 and map. No original object, retail or linker needed."""
import struct

import pytest

from kl2lib import batch_validate, rebuild
from kl2lib.batch import Piece, Symbol
from test_ownership import LEFT, RIGHT, elf, words


KEEP = "retained.o"
PIECES = (
    Piece(".text", 0x100000, 0, "/seed.o", ".text"),
    Piece(".text", 0x100000, 16, KEEP, ".a"),
    Piece(".text", 0x100010, 16, "/one.o", ".text"),
    Piece(".text", 0x100020, 8, KEEP, ".b"),
    Piece(".text", 0x100028, 8, "/two.o", ".text"),
    Piece(".text", 0x100030, 8, KEEP, ".c"),
    Piece(".sdata", 0x3fa800, 4, KEEP, ".pre"),
    Piece(".sdata", 0x3fa804, 4, "/seed.o", ".sdata"),
    Piece(".sdata", 0x3fa808, 4, KEEP, ".post"),
    Piece(".sbss", 0x3fc200, 4, KEEP, ".zero"),
)
SYMBOLS = (
    Symbol("gcc2_compiled.", 0x100010, 0, ".text", "/one.o", "STT_NOTYPE", True),
    Symbol("gcc2_compiled.", 0x100028, 0, ".text", "/two.o", "STT_NOTYPE", True),
    Symbol("inner", 0x100018, 8, ".text", "/one.o", "STT_FUNC", True),
    Symbol("one", 0x100010, 8, ".text", "/one.o", "STT_FUNC", False),
    Symbol("two", 0x100028, 8, ".text", "/two.o", "STT_FUNC", False),
    Symbol("seed", 0x3fa804, 4, ".sdata", "/seed.o", "STT_OBJECT", False),
    Symbol("callee", 0x100030, 8, ".text", KEEP, "STT_FUNC", False),
    Symbol("count", 0x3fc200, 4, ".sbss", KEEP, "STT_OBJECT", False),
)
LABELS = {"L00100008", "L00100030"}
REFS = {0x100000: "one", 0x100020: "two", 0x100024: "seed"}
CODE = words(0x0c040004, 0, 0x10850009, 0) + LEFT + RIGHT + words(0x0804000a, 0x8f82c794) + LEFT + RIGHT


def kept(*, target=14, callee=6, branch=0x10a, gp=0xd07, slot=0, nobits=8, extra=(), section=6):
    symbols = [("L00100030", 0, 0, 0, 6), ("L00100008", 8, 0, 16, 4),
               ("callee", 0, 8, 18, callee), ("count", 0, 4, 17, 9),
               ("two", 0, 0, 16, 0), ("seed", 0, 0, 16, 0), ("one", 0, 0, 16, 0)]
    symbols[1:1] = [("", 0, 0, 3, idx) for idx in (1, 4, 5, section, 7, 8, 9)]
    return elf(b"", symbols, [
        (".a", 1, 6, words(0x0c000000, slot, 0x1085ffff, 0), 0, 0, 1, 0),
        (".b", 1, 6, words(0x08000000, 0x8f820000), 0, 0, 1, 0),
        (".c", 1, 6, RIGHT, 0, 0, 1, 0),
        (".pre", 1, 0x10000003, words(1), 0, 0, 1, 0),
        (".post", 1, 0x10000003, words(2), 0, 0, 1, 0),
        (".zero", nobits, 0x10000003, words(0), 0, 0, 1, 0),
        (".rel.a", 9, 64, words(0, target << 8 | 4, 8, branch), 3, 4, 4, 8),
        (".rel.b", 9, 64, words(0, 0xc04, 4, gp), 3, 5, 4, 8),
        *extra])


MAP = """Discarded input sections
.text 0x0 0x0 retained.o
.data 0x0 0x0 retained.o
.bss 0x0 0x0 retained.o
.pdr 0x0 0x0 retained.o
.data 0x0 0x0 /one.o
.bss 0x0 0x0 /one.o
.data 0x0 0x0 /two.o
.bss 0x0 0x0 /two.o
.data 0x0 0x0 /seed.o
.bss 0x0 0x0 /seed.o
Memory map
.text 0x100000 0x38
 .text 0x100000 0x0 /seed.o
 .a 0x100000 0x10 retained.o
     0x100008 L00100008
 .text 0x100010 0x10 /one.o
     0x100010 one
 .b 0x100020 0x8 retained.o
 .text 0x100028 0x8 /two.o
     0x100028 two
 .c 0x100030 0x8 retained.o
     0x100030 callee
.sdata 0x3fa800 0xc
 .pre 0x3fa800 0x4 retained.o
 .sdata 0x3fa804 0x4 /seed.o
     0x3fa804 seed
 .post 0x3fa808 0x4 retained.o
.sbss 0x3fc200 0x4
 .zero
     0x3fc200 0x4 retained.o
     0x3fc200 count
.note.gnu.gold-version 0x00000000 0x1c
 ** note header 0x00000000 0x10
 ** fill 0x00000010 0x9
 ** zero fill 0x00000019 0x3
"""


def output(*, marker=0x100028, inner=0x100018, owner=3, boundary=5, note=b"gold 1.16", extra=()):
    rows = [("L00100030", 0x100030, 0, 0, 1), ("gcc2_compiled.", 0x100010, 0, 0, 1),
            ("inner", inner, 8, 2, 1), ("gcc2_compiled.", marker, 0, 0, 1),
            ("L00100008", 0x100008, 0, 16, 1), ("one", 0x100010, 8, 18, 1),
            ("two", 0x100028, 8, 18, 1), ("callee", 0x100030, 8, 18, 1),
            ("seed", 0x3fa804, 4, 17, 2), ("count", 0x3fc200, 4, 17, owner),
            ("base_text", 0x100000, 0, 16, 1), ("base_sdata", 0x3fa800, 0, 16, 2),
            ("base_sbss", 0x3fc200, 0, 16, 3), ("_gp", 0x3fe070, 0, 16, 0xfff1), *extra]
    strings = b"\0" + b"".join(n.encode() + b"\0" for n in dict.fromkeys(r[0] for r in rows))
    table = bytes(16) + b"".join(struct.pack("<IIIBBH", strings.index(n.encode()), a, z, info, 0, sh)
                                 for n, a, z, info, sh in rows)
    names = b"\0.text\0.sbss\0.note.gnu.gold-version\0.shstrtab\0.strtab\0.symtab\0.sdata\0"
    raw = bytearray(rebuild.END)
    raw[52:84] = rebuild.LOAD
    raw[4096:4152] = CODE
    raw[0x2fb800:0x2fb80c] = words(1, 0, 2)
    headers = bytes(40) + words(1, 1, 6, 0x100000, 4096, 56, 0, 0, 8, 0)
    headers += words(names.index(b".sdata"), 1, 0x10000003, 0x3fa800, 0x2fb800, 12, 0, 0, 4, 0)
    headers += words(7, 8, 0x10000003, 0x3fc200, rebuild.END, 4, 0, 0, 4, 0)
    mapping = MAP
    for name, kind, content, link, info, align, stride in [
        (".note.gnu.gold-version", 7, words(4, 9, 4) + b"GNU\0" + note + bytes(3), 0, 0, 4, 0),
        (".symtab", 2, table, 6, boundary, 4, 16), (".strtab", 3, strings, 0, 0, 1, 0),
        (".shstrtab", 3, names, 0, 0, 1, 0),
    ]:
        headers += words(names.index(name.encode()), kind, 0, 0, len(raw), len(content), link, info, align, stride)
        raw.extend(content)
        if kind != 7:
            what = "symtab" if kind == 2 else "string table"
            mapping += f"{name} 0x00000000 {len(content):#x} ** {what} 0x00000000 {len(content):#x}\n"
    raw.extend(bytes(-len(raw) % 4))
    raw[:52] = rebuild.EH.pack(b"\x7fELF\x01\x01\x01", 2, 8, 1, 0x100008, 52, len(raw),
                               0x20924001, 52, 32, 1, 40, 8, 7)
    return bytes(raw + headers), mapping


IMAGE, MAPPING = output()


def test_multicut_contributions():
    batch_validate.retained(kept(), IMAGE, PIECES, SYMBOLS, REFS, LABELS)
    batch_validate.linked(IMAGE, MAPPING, IMAGE, PIECES, SYMBOLS, LABELS)


@pytest.mark.parametrize("failure", [
    dict(target=12), dict(callee=0xfff1), dict(branch=0x90a), dict(gp=0xc07), dict(slot=1), dict(nobits=1),
    dict(extra=[(".fallback", 1, 6, LEFT, 0, 0, 1, 0)]), dict(section=3),
    dict(extra=[(".fallback", 1, 0, LEFT, 0, 0, 1, 0)]),
])
def test_bad_retained(failure):
    with pytest.raises(ValueError):
        batch_validate.retained(kept(**failure), IMAGE, PIECES, SYMBOLS, REFS, LABELS)


@pytest.mark.parametrize("failure", [
    dict(marker=0x100010), dict(inner=0x10001c), dict(owner=0xfff1), dict(boundary=4), dict(note=b"gold 0.00"),
])
def test_bad_output(failure):
    with pytest.raises(ValueError):
        batch_validate.linked(*output(**failure), IMAGE, PIECES, SYMBOLS, LABELS)


@pytest.mark.parametrize("mapping", [
    MAPPING.replace("0x8 /two.o", "0x8 retained.o"), MAPPING.replace("0x4 /seed.o", "0x0 /seed.o"),
    MAPPING.replace("0x100028 two", "0x100030 callee"), MAPPING.replace("0x100008 L00100008", "0x100010 one"),
    MAPPING.replace(" .b ", " ** fill "), MAPPING.replace("0x0 /one.o", "0x1 /one.o"),
    MAPPING.replace(" .c 0x100030 0x8 retained.o", " 0x100030 callee\n .c 0x100030 0x8 retained.o"),
    MAPPING + ".rel.text 0x00000000 0x8\n",
])
def test_bad_map(mapping):
    with pytest.raises(ValueError):
        batch_validate.linked(IMAGE, mapping, IMAGE, PIECES, SYMBOLS, LABELS)


def test_reserved_symbol_attributes_and_trailing_bytes():
    for offset in (rebuild.END + 28 + 16 + 13, len(IMAGE)):
        bad = bytearray(IMAGE)
        bad[offset:offset+1] = bytes([128])
        with pytest.raises(ValueError):
            batch_validate.linked(bad, MAPPING, IMAGE, PIECES, SYMBOLS, LABELS)
