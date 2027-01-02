"""Typed non-pointer fields in compiled data require the original consumer and exact extent."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, scalars
from test_ownership import words

BASE = 0x100000
RO = 0x308000
LABEL = b'\t.rdata\n\t.align\t3\n$LC2:\n\t.ascii\t"word"\n\t.ascii\t"123\\000"\n\t.text\n'


def literal(raw=b"word123\0", *, listing=LABEL, other=(), refs=None, items=(), size=None,
            code=words(0x3c040031, 0x24848000), offset=4):
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".rodata", RO, len(raw), raw)], list(other))
    fn = batch.Symbol("use", BASE, 8, ".text", "/a.o", "STT_FUNC", False)
    part = batch.Piece(".rodata", RO, len(raw) if size is None else size, "/a.o", ".rodata")
    if refs is None:
        refs = ((BASE, 5, ".rodata", RO), (BASE+4, 6, ".rodata", RO))
    unit = batch.Unit("a.c", "/a.o", "", ".text", BASE, 8, 0, 0, (fn, *items), (), refs, (part,))
    return scalars.compiled_literal(retail, unit, RO+offset, listing)


def test_compiled_ascii_requires_aligned_listing_and_exact_reference():
    assert literal() == "ASCII terminator"
    item = batch.Symbol("table", 0x300000, 8, ".data", "/a.o", "STT_OBJECT", False)
    field = ((0x300004, 2, ".rodata", RO),)
    assert literal(items=(item,), refs=field) == "ASCII terminator"
    assert not literal(refs=field)
    assert not literal(items=(replace(item, size=4),), refs=field)
    for bad in [dict(refs=()), dict(size=7), dict(offset=0), dict(raw=b"word1234"),
                dict(listing=LABEL+LABEL), dict(listing=LABEL.replace(b"word", b"miss")),
                dict(listing=LABEL.replace(b".rdata", b".data")), dict(listing=LABEL.replace(b".ascii", b".word")),
                dict(code=words(0x3c040031, 0x8c848000)), dict(code=words(0x3c030031, 0x24848000)),
                dict(other=[binary.Symbol("inside", RO+4, False, 4)]),
                dict(refs=((BASE, 5, ".rodata", RO),)), dict(refs=field+((RO+4, 2, ".text", BASE),), items=(item,))]:
        assert not literal(**bad)


def test_reduction_digits_must_be_one_complete_referenced_local_object():
    from kl2lib.scalars import two_over_pi

    data = two_over_pi()
    item = batch.Symbol("digits", RO, 264, ".rodata", "/a.o", "STT_OBJECT", True)
    assert data[:12] == bytes.fromhex("83f9a200444e6e00fc291500")
    assert literal(raw=data, items=(item,), offset=8) == "2/pi"
    assert not literal(raw=data[:-1]+b"1", items=(item,), offset=8)
    assert not literal(raw=data, items=(item,), refs=(), offset=8)
    assert not literal(raw=data, items=(replace(item, size=260),), offset=8)
    assert not literal(raw=data, items=(replace(item, local=False),), offset=8)
    assert not literal(raw=data, items=(item, item), offset=8)
