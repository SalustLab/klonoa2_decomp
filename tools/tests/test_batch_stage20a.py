"""Compiled RTTI names whose last word falls inside private BSS."""
from dataclasses import replace
from types import SimpleNamespace

from kl2lib import batch, binary
from test_batch import BASE, DATA
from test_ownership import words


def test_compiled_type_name_requires_owned_call_and_unrelocated_string():
    base = DATA.addr
    target = 0x746567  # b"get\0" in b"6Widget\0"
    slot = batch.Piece(".sdata", base, 8, "a.o", ".sdata")
    block = batch.Piece(".bss", 0x746560, 16, "b.o", ".bss")
    private = batch.Symbol("buffer", block.start, 16, ".bss", block.obj, "object", True)
    fields = ((BASE, 5, ".sdata", base), (BASE+12, 4, "__rtti_si", BASE+256),
              (BASE+16, 6, ".sdata", base))
    unit = batch.Unit("a.cc", slot.obj, "", ".text", BASE, 20, 0, 0, (), (), fields, (slot,))

    def check(owner=unit, raw=b"6Widget\0", symbol=private):
        names = [binary.Symbol("__rtti_si", BASE+256, True), binary.Symbol("type", base, False, 8),
                 binary.Symbol("buffer", block.start, False, 16)]
        code = words(0x3c050030, 0x0200202d, 0x27860000, 0x0c040040, 0x24a50000)
        retail = binary.Retail([binary.Section(".text", BASE, 276, code+bytes(256)),
                                binary.Section(".sdata", base, 8, raw)], names)
        return batch.literal_proof(SimpleNamespace(retail=retail), base+4, ".sdata", target,
                                   {target: block}, set(), [symbol], provider=owner)

    assert check() == (base+4, target, "compiled RTTI name", base, BASE, BASE+256, ".sdata")
    assert not check(raw=b"5Widget\0")
    assert not check(symbol=replace(private, local=False))
    assert not check(replace(unit, size=16))
    assert not check(replace(unit, data=()))
    assert not check(replace(unit, data=(replace(slot, obj="other.o"),)))
    assert not check(replace(unit, relocations=fields+((base, 2, "other", target),)))
    for i in range(len(fields)):
        assert not check(replace(unit, relocations=fields[:i]+fields[i+1:]))
