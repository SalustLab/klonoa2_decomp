"""Only an exact input and two relocated bounds can identify an unmapped BSS array."""
from dataclasses import replace
from types import SimpleNamespace

from kl2lib import batch, binary, compare
from test_ownership import words


def test_private_array_rejects_ambiguous_extents_and_missing_references():
    begin, base = 0x100000, 0x410000
    code = words(0x3c020041, 0x24520010, 0x3c020041, 0x24540050)
    first = batch.Symbol("buffer.1", base+16, 0, ".bss", "a.o", "STT_NOTYPE", True)
    after = replace(first, name="tag.2", address=base+80)
    fn = batch.Symbol("draw", begin, 16, ".text", "a.o", "STT_FUNC", False)
    part = batch.Piece(".bss", base, 128, "a.o", ".bss")
    rels = ((begin, 5, ".bss", base+16), (begin+4, 6, ".bss", base+16),
            (begin+8, 5, ".bss", base+80), (begin+12, 6, ".bss", base+80))
    owner = batch.Unit("a.c", "a.o", "sha", ".text", begin, 16, 0, 0, (fn, first, after), (), rels, (part,))
    entry = SimpleNamespace(source="a.c", symbol="draw", address=begin, size=16)
    symbols = [compare.ObjSymbol(s.name, ".bss", s.address-base, 0, "notype", True) for s in (first, after)]
    listing = b"\t.section\t.bss\nbuffer.1:\n\t.align\t4\n\t.space\t64\n\t.previous\n\t.section\t.bss\ntag.2:\n"

    def bounds(unit=owner, addr=base+18, items=(), text=code, asm=listing, syms=symbols):
        retail = binary.Retail([binary.Section(".text", begin, 16, text),
                                binary.Section(".bss", base, 128, None)], items)
        obj = SimpleNamespace(symbols=syms, sections={".bss": compare.ObjSection(".bss", None, 128, [])})
        proof = SimpleNamespace(retail=retail, exact=lambda a, b: (entry, obj, 0, None), listing=lambda e: asm)
        return batch.private_array(proof, part, addr, [unit])

    assert bounds() == (base+16, base+80, begin)
    for address in (base+15, base+16, base+80, base+81):
        assert not bounds(addr=address)
    assert not bounds(items=[binary.Symbol("other", base+32, False, 4)])
    assert not bounds(unit=replace(owner, data=()))
    assert not bounds(unit=replace(owner, symbols=(fn, first, after, first)))
    assert not bounds(unit=replace(owner, symbols=(fn, replace(first, local=False), after)))
    assert not bounds(unit=replace(owner, symbols=(replace(fn, size=12), first, after)))
    assert not bounds(unit=replace(owner, symbols=(fn, first, replace(after, address=base+96))))
    assert not bounds(syms=symbols[:1])
    assert not bounds(asm=listing.replace(b"64", b"63"))
    assert not bounds(asm=listing*2)
    for i in range(4):
        assert not bounds(unit=replace(owner, relocations=rels[:i]+rels[i+1:]))
        assert not bounds(text=code[:i*4]+words(0)+code[i*4+4:])
