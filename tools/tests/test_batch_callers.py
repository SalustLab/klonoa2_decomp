"""Indirect HI/LO paths must agree with the matched, retained caller."""
import pytest

from kl2lib import batch, batch_validate, binary, compare, hilo_proof
from test_batch import BASE, VAR
from test_ownership import words


def numeric():
    return words(0x3c020030, 0x10000001, 0x34420004, 0x240301c0, 0x0043001a,
                 0x00001012, 0x50600001, 0x000001cd, 0x03e00008, 0x00021200)


def check(data, raw, rels, low, target=VAR.address):
    sec = compare.ObjSection(".text", raw, len(raw), rels)
    return hilo_proof.classify(data, BASE, sec, 0, BASE, BASE+low, target, VAR)


def test_quotient_requires_entire_tail_and_no_relocation():
    data = numeric()
    assert check(data, data, [], 8) == "literal"
    assert not check(data, data, [compare.Reloc(8, 6, None)], 8)
    assert not check(data, data, [], 8, VAR.address+1)
    loop = data[:4]+words(0x1000ffff)+data[8:12]+bytes(4*65534)+data[12:]
    assert not check(loop, loop, [], 8)
    assert not check(data, data[:8]+words(0)+data[12:], [], 8)
    for i in range(4, len(data), 4):
        bad = data[:i]+words(0)+data[i+4:]
        assert not check(bad, bad, [], 8)


def test_explicit_rel_in_same_function_proves_both_fields():
    var = compare.ObjSymbol("var", None, 0, 4, "notype", False)
    rel = [compare.Reloc(0, 5, var), compare.Reloc(12, 6, var)]
    final = words(0x3c100030, 0x0c000000, 0, 0x26040004)
    obj = words(0x3c100000, 0x0c000000, 0, 0x26040000)
    assert check(final, obj, rel, 12) == "relocation"
    # Gold and the EE assembler may group the HI with another LO on a different arm.
    assert not check(final, obj, rel[::-1], 12)
    split = [rel[0], compare.Reloc(4, 6, var), compare.Reloc(8, 5, var), rel[1]]
    assert not check(final, obj, split, 12)
    same = words(0x3c100030, 0x26040004, 0x3c100030, 0x26040004)
    raw = words(0x3c100000, 0x26040000, 0x3c100000, 0x26040000)
    assert check(same, raw, split, 12) == "relocation"
    assert not check(same, raw[:4]+words(0x26040002)+raw[8:], split, 12)
    assert not check(final, obj, rel[:1], 12)
    assert not check(final, obj, [*rel, rel[-1]], 12)
    assert not check(final, obj[:-4]+words(0x26040001), rel, 12)
    var.name = "other"
    assert not check(final, obj, rel, 12)
    var.name, var.local = "var", True
    assert not check(final, obj, rel, 12)


def test_unknown_callers_still_fail():
    image = binary.Retail([binary.Section(".text", BASE, 40, numeric())], [])
    proof = hilo_proof.Callers([], {}, [], image)
    assert not proof(BASE, BASE+8, VAR.address, VAR)
    with pytest.raises(ValueError, match="ambiguous"):
        part = batch.Piece(".data", VAR.address, 4, "/a.o", ".data")
        unit = batch.Unit("a.c", part.obj, "sha", ".text", BASE+40, 4, 0, 0, (), (), (), (part,))
        batch.incoming(numeric(), b"", [], [unit], {}, [], proof=proof)


def test_pairing_outside_caller_needs_separately_proven_word():
    var = compare.ObjSymbol("var", None, 0, 4, "notype", False)
    rel = [compare.Reloc(i, k, var) for i, k in [(0, 5), (12, 6), (4, 5), (8, 6)]]
    raw = words(0x3c100000, 0x3c100000, 0x26040000, 0x26040000)
    sec = compare.ObjSection(".text", raw, 16, rel)
    args = (words(0x3c100030, 0x3c100030, 0x26040004), BASE, sec, 0, BASE, BASE+8, VAR.address, VAR)
    assert not hilo_proof.classify(*args)
    assert not hilo_proof.classify(*args, external={12: 0x26040008})
    assert hilo_proof.classify(*args, external={12: 0x26040004}) == "relocation"


def test_early_low_requires_proven_high_and_a_second_proven_low():
    refs = {BASE: ("var", 5, 0), BASE+8: ("var", 6, 0), BASE+12: ("var", 6, 0)}
    verified = {(BASE, BASE+8), (BASE, BASE+12)}
    def valid(pairs, matched=verified):
        return batch_validate.early_low(BASE+8, 2, refs, pairs, matched)
    assert valid([(2, BASE, BASE+12)])
    # The relocation table can group the HI with another function's
    # proven LO of the same symbol and addend in this input section.
    assert valid([(2, BASE, BASE+12)], {(BASE, BASE+8), (BASE+4, BASE+12)})
    assert not valid([(2, BASE, BASE+12)], {(BASE, BASE+8)})
    assert not valid([])
    assert not valid([(3, BASE, BASE+12)])
    assert not valid([(2, BASE, BASE+12)], {(BASE, BASE+12)})
    refs[BASE+8] = ("var", 6, 4)
    assert not valid([(2, BASE, BASE+12)])
