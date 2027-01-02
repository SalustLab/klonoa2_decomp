"""Tentative global definitions must bind to a unique proven NOBITS interval."""
import pytest
from kl2lib import batch, binary


def test_retained_common_needs_exact_extent_or_an_anchored_private_successor():
    section = binary.Section(".bss", 0x410000, 4096, None)
    code = binary.Section(".text", 0x100000, 4, bytes(4))
    symbol = binary.Symbol("array", 0x410100, False, 512)
    bound = binary.Symbol("after", 0x410300, False, 16)
    part = batch.Piece(".bss", 0x410300, 16, "a.o", ".bss")

    def check(item=symbol, more=(), align=16, length=512, data=()):
        retail = binary.Retail([code, section], [item, *more])
        return batch.retained_common(retail, "array", align, length, data)

    assert check() == batch.Symbol("array", 0x410100, 512, ".bss", batch.RETAINED, "STT_OBJECT", False)
    shortened = binary.Symbol("array", 0x410100, False, 16)
    assert check(item=shortened, more=(bound,), data=(part,)) == check()
    for bad in (dict(more=(symbol,)), dict(more=(binary.Symbol("other", 0x410180, False, 4),)),
                dict(align=24), dict(align=512), dict(length=16), dict(length=4096),
                dict(item=shortened, data=(part,)), dict(item=shortened, more=(bound,)),
                dict(item=shortened, data=(part,), more=(bound,), length=508),
                dict(item=binary.Symbol("array", 0x410100, True, 512))):
        with pytest.raises(ValueError):
            check(**bad)
