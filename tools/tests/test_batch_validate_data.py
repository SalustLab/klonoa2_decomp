"""Retained data references in synthetic ELF32 inputs. No retail files or toolchain."""
import struct
from dataclasses import replace

import pytest

from kl2lib import batch_validate, rebuild
from kl2lib.batch import Piece, Symbol
from test_ownership import elf, words


PIECES = (
    Piece(".text", 0x100000, 20, "retained.o", ".code"),
    Piece(".data", 0x300000, 12, "retained.o", ".ptr"),
    Piece(".data", 0x30000c, 4, "/one.o", ".data"),
    Piece(".sdata", 0x3fa800, 8, "/one.o", ".sdata"),
    Piece(".bss", 0x408000, 12, "/two.o", ".bss"),
)
SYMBOLS = (
    Symbol("small", 0x3fa800, 8, ".sdata", "/one.o", "STT_OBJECT", False),
    Symbol("state", 0x408000, 12, ".bss", "/two.o", "STT_OBJECT", False),
)
LABELS = {"L00100008"}
# The signed low half 0x8004 requires carry in LUI. Both loads share that high.
REFS = {
    0x100000: ("state", 5, 4), 0x100008: ("state", 6, 4), 0x10000c: ("state", 6, 4),
    0x100010: ("small", 7, 4), 0x300000: ("state", 2, 4), 0x300008: ("small", 2, 0),
}
CODE = words(0x3c020041, 0, 0x8c438004, 0x8c448004, 0x8f85c794)


def image(code=CODE):
    raw = bytearray(elf(code, [], [
        (".data", 1, 3, words(0x408004, 123, 0x3fa800, 456), 0, 0, 4, 0),
        (".sdata", 1, 0x10000003, words(12, 34), 0, 0, 4, 0),
        (".bss", 8, 3, bytes(12), 0, 0, 256, 0),
    ], executable=True))
    headers = rebuild.EH.unpack_from(raw)[6]
    for i, address in enumerate((0x300000, 0x3fa800, 0x408000), 4):
        struct.pack_into("<I", raw, headers + 40*i + 12, address)
    return bytes(raw)


def kept(*, high=0x3c020000, low=0x8c430004, low2=0x8c440004, gp=0x8f850004, ptr=4, plain=123,
         high_rel=0x605, low_rel=0x606, ptr_rel=0x602, offset=0, reversed_pair=False,
         hardcoded=False, literal_pair=False, flags=64, alignment=4):
    symbols = [("", 0, 0, 3, i) for i in (1, 4, 5)] + [
        ("L00100008", 8, 0, 16, 4), ("small", 0, 0, 16, 0), ("state", 0, 0, 16, 0)]
    pair = words(8, low_rel, 0, high_rel) if reversed_pair else words(0, high_rel, 8, low_rel)
    rel = b"" if literal_pair else pair + words(12, 0x606)
    text = CODE[:16] if literal_pair else words(high, 0, low, low2)
    return elf(b"", symbols, [
        (".code", 1, 6, text + words(gp), 0, 0, 1, 0),
        (".ptr", 1, 3, words(0x408004 if hardcoded else ptr, plain, 0), 0, 0, 1, 0),
        (".rel.code", 9, 64, rel + words(16, 0x507), 3, 4, 4, 8),
        (".rel.ptr", 9, flags, (b"" if hardcoded else words(offset, ptr_rel)) + words(8, 0x502), 3, 5, alignment, 8),
    ])


def test_retained_data_relocations():
    batch_validate.retained(kept(), image(), PIECES, SYMBOLS, REFS, LABELS)


@pytest.mark.parametrize("failure", [
    dict(high=0x3c020001), dict(low=0x8c430008), dict(gp=0x8f850000), dict(ptr=8), dict(plain=124),
    dict(high_rel=0x505), dict(low_rel=0x506), dict(ptr_rel=0x502), dict(ptr_rel=0x607),
    dict(offset=1), dict(offset=8), dict(offset=12), dict(reversed_pair=True), dict(flags=0), dict(alignment=1),
])
def test_wrong_retained_data_or_field(failure):
    with pytest.raises(ValueError):
        batch_validate.retained(kept(**failure), image(), PIECES, SYMBOLS, REFS, LABELS)


def test_unsigned_low_requires_a_different_high_from_the_linker():
    # LUI 0x40 + ORI 0x8004 decodes to the right address, but HI16 would emit 0x41.
    code = words(0x3c020040, 0, 0x34438004, 0x34448004, 0x8f85c794)
    with pytest.raises(ValueError):
        batch_validate.retained(kept(low=0x34430004, low2=0x34440004), image(code), PIECES, SYMBOLS, REFS, LABELS)


@pytest.mark.parametrize("literal_pair", [False, True])
def test_no_hardcoded_fallback_even_if_omitted_from_manifest(literal_pair):
    missing = {0x100000, 0x100008, 0x10000c} if literal_pair else {0x300000}
    refs = {pc: ref for pc, ref in REFS.items() if pc not in missing}
    with pytest.raises(ValueError):
        batch_validate.retained(kept(hardcoded=not literal_pair, literal_pair=literal_pair),
                                image(), PIECES, SYMBOLS, refs, LABELS)


@pytest.mark.parametrize("change", [
    dict(local=True), dict(size=4), dict(size=16), dict(obj="/one.o"), dict(section=".data"),
])
def test_wrong_destination_owner_or_extent(change):
    symbols = SYMBOLS[0], replace(SYMBOLS[1], **change)
    with pytest.raises(ValueError):
        batch_validate.retained(kept(), image(), PIECES, symbols, REFS, LABELS)


def test_map_only_discards_unowned_empty_sections():
    layout = [s for s in rebuild.sections(image()) if s.loaded]
    mapping = """Discarded input sections
.text 0x0 0x0 retained.o
.data 0x0 0x0 retained.o
.bss 0x0 0x0 retained.o
.pdr 0x0 0x0 retained.o
.bss 0x0 0x0 /one.o
.data 0x0 0x0 /two.o
Memory map
.text 0x100000 0x14
 .code 0x100000 0x14 retained.o
     0x100008 L00100008
.data 0x300000 0x10
 .ptr 0x300000 0xc retained.o
 .data 0x30000c 0x4 /one.o
.sdata 0x3fa800 0x8
 .sdata 0x3fa800 0x8 /one.o
     0x3fa800 small
.bss 0x408000 0xc
 .bss 0x408000 0xc /two.o
     0x408000 state
.note.gnu.gold-version 0x00000000 0x1c
 ** note header 0x00000000 0x10
 ** fill 0x00000010 0x9
 ** zero fill 0x00000019 0x3
"""
    batch_validate._map(mapping, layout, PIECES, SYMBOLS, [])
    for bad in (mapping.replace("Memory map", ".bss 0x0 0x0 /two.o\nMemory map"),
                mapping.replace("0x4 /one.o", "0x4 retained.o"),
                mapping.replace("0xc /two.o", "0x8 /two.o")):
        with pytest.raises(ValueError):
            batch_validate._map(bad, layout, PIECES, SYMBOLS, [])
