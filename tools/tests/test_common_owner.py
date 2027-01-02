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


def test_retained_small_definition_requires_exact_unaliased_storage():
    section = binary.Section(".sbss", 0x3fc200, 128, None)
    code = binary.Section(".text", 0x100000, 4, bytes(4))
    symbol = binary.Symbol("value", 0x3fc220, False, 4)

    def check(block=section, more=(), align=4, length=4):
        retail = binary.Retail([code, block], [symbol, *more])
        return batch.retained_common(retail, "value", align, length, ())

    assert check() == batch.Symbol("value", 0x3fc220, 4, ".sbss", batch.RETAINED, "STT_OBJECT", False)
    for bad in [dict(more=[binary.Symbol("alias", 0x3fc222, False, 2)]),
                dict(block=binary.Section(".sdata", 0x3fc200, 128, bytes(128))),
                dict(block=binary.Section(".sbss", 0x3fc200, 34, None)),
                dict(length=8), dict(align=64)]:
        with pytest.raises(ValueError):
            check(**bad)

def test_dead_common_needs_a_unique_bss_base_without_claiming_its_extent():
    text = binary.Section(".text", 0x100000, 4, bytes(4))
    bss = binary.Section(".bss", 0x410000, 1024, None)
    mark = binary.Symbol("pool", 0x410100, False, 1)
    other = binary.Symbol("other", 0x410200, False, 16)

    def check(s=mark, align=16, size=512, more=(), section=bss):
        retail = binary.Retail([text, section], [s, other, *more])
        return batch.overridden_common(retail, "pool", align, size)

    # This tentative request would overlap 'other' if allocated.
    assert check() == ("pool", 0x410100, 16, 512)
    for bad in (dict(more=[mark]), dict(align=3), dict(align=512), dict(size=0), dict(size=2048),
                dict(size=1), dict(size=18), dict(s=binary.Symbol("pool", 0x410101, False, 1)),
                dict(s=binary.Symbol("pool", 0x410100, True, 1)), dict(s=binary.Symbol("pool", 0x410100, False, 4)),
                dict(s=binary.Symbol("pool", 0x410000, False, 1)),
                dict(more=[binary.Symbol("alias", 0x4100fc, False, 8)]),
                dict(section=binary.Section(".bss", 0x410000, 1024, bytes(1024)))):
        with pytest.raises(ValueError):
            check(**bad)


def test_only_two_independent_exact_consumers_can_override_an_unused_common():
    from dataclasses import replace

    base = 0x410100
    entry = ("pool", base, 16, 512)
    label = batch.Symbol("pool", base, 0, ".bss", batch.RETAINED, "STT_OBJECT", False)
    decl = batch.CommonUnit("x.c", "x.o", "", ".text", 0x100080, 8, 0, 0, (), (), (), overridden=(entry,))

    def user(name, pc):
        return batch.Unit(name+".c", name+".o", "", ".text", pc, 8, 0, 0, (), (label,),
                          ((pc, 5, "pool", base), (pc+4, 6, "pool", base)))

    a, b = user("a", 0x100000), user("b", 0x100008)

    def check(u=decl, peers=(a, b), retained=(label,)):
        batch.check_overrides([u, *peers], retained)

    check()
    for bad in [dict(peers=(a,)), dict(peers=(a, a)), dict(peers=(a, replace(b, imports=()))),
                dict(peers=(a, replace(b, relocations=b.relocations[:1]))),
                dict(peers=(a, replace(b, relocations=a.relocations))),
                dict(peers=(a, replace(b, relocations=((b.start, 5, "pool", base), (b.start+4, 6, "pool", base+4))))),
                dict(retained=()), dict(retained=(replace(label, size=512),)),
                dict(retained=(replace(label, obj="x.o"),)), dict(u=replace(decl, overridden=(entry, entry))),
                dict(u=replace(decl, relocations=((decl.start, 5, "pool", base),)))]:
        with pytest.raises(ValueError):
            check(**bad)
