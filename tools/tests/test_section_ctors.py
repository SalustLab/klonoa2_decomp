"""Only complete, registered and bounded section constructors can contribute code."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, compare, constructors, progress
from test_ownership import RET, words


BASE, DATA, BSS = 0x100000, 0x120000, 0x129000
LOOP = words(0x24020001, 0x2404ffff, 0x2442ffff, 0, 0x5444fffd, 0x0040182d, RET, 0)
COLOURS = words(0x24030070, 0x3c020013, 0xac439000, 0x24050050, 0x24429000, 0x24040020,
                0xac430008, 0xac430004, 0xac45000c, 0x24420010, 0xac45000c, 0xac440008,
                0xac440000, RET, 0xac440004)


def sectioned(code=LOOP, *, stores=False, missing=False):
    key = "init__Fv"
    name = "_GLOBAL_$I$" + key
    data = words(2, BASE, BASE+8)
    retail = binary.Retail([binary.Section(".text", BASE, len(code)+8, words(RET, 0)+code),
                            binary.Section(".data", DATA, 12, bytearray(data)),
                            binary.Section(".bss", BSS, 32, None)],
                           [binary.Symbol("other" if missing else key, BASE, True),
                            binary.Symbol(name, BASE+8, True),
                            binary.Symbol("__sn_cpp_structors_count", DATA, False, 4),
                            binary.Symbol("__sn_cpp_structors", DATA+4, False, 8)])
    obj = "/x.o"
    functions = (batch.Symbol("other" if missing else key, BASE, 8, ".text", obj, "STT_FUNC", False),
                 batch.Symbol(name, BASE+8, len(code), ".text", obj, "STT_FUNC", False))
    texts = tuple(batch.Piece(".text", s.address, s.size, obj, ".text."+s.name) for s in functions)
    labels = (batch.Symbol("colours", BSS, 0, ".bss", obj, "STT_NOTYPE", True),) if stores else ()
    fields = ((BASE+12, 5, ".bss", BSS), (BASE+16, 6, ".bss", BSS), (BASE+24, 6, ".bss", BSS)) if stores else ()
    storage = (batch.Piece(".bss", BSS, 32, obj, ".bss"),) if stores else ()
    unit = batch.SectionedUnit("x.cc", obj, "", ".text", BASE, 8+len(code), 0, 0,
                               functions+labels, (), fields, storage, text_sections=texts)
    if missing:
        unit = replace(unit, discarded=((".text."+key, 40),), unmapped_functions=(key,))
    return retail, unit


def test_counted_side_effect_free_loops_need_a_checked_slot_and_complete_delay_paths():
    retail, unit = sectioned()
    assert constructors.verify(retail, unit) == DATA+8
    checked = batch.checked_handlers(retail, unit)
    checked.validate()
    constructors.verify_graph(retail, checked, [checked])
    with pytest.raises(ValueError):
        unit.validate()
    for i, word in ((0, 0x24c20001), (0, 0x24100001), (2, 0x24420000), (3, 0xac400000),
                    (4, 0x54440001), (4, 0x5444fff3), (5, RET), (6, 0), (7, 0x24040000)):
        with pytest.raises(ValueError):
            constructors.verify(*sectioned(LOOP[:4*i]+words(word)+LOOP[4*i+4:]))
    for bad in (replace(unit, relocations=((BASE+8, 5, ".data", DATA),)),
                replace(unit, text_sections=unit.text_sections[:1]),
                replace(unit, symbols=(replace(unit.symbols[0], name="wrong"), unit.symbols[1]))):
        with pytest.raises(ValueError):
            constructors.verify(retail, bad)
    retail.section(".data").data[8] ^= 1
    with pytest.raises(ValueError):
        constructors.verify(retail, unit)


def test_local_colour_vectors_require_every_store_and_unique_storage():
    retail, unit = sectioned(COLOURS, stores=True, missing=True)
    assert constructors.verify(retail, unit) == DATA+8
    checked = batch.checked_handlers(retail, unit)
    checked.validate()
    for i in (1, 2, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14):
        code = bytearray(COLOURS)
        code[4*i] ^= 1
        with pytest.raises(ValueError):
            constructors.verify(*sectioned(bytes(code), stores=True, missing=True))
    for bad in (replace(unit, relocations=unit.relocations[1:]), replace(unit, data=()),
                replace(unit, discarded=()), replace(unit, unmapped_functions=()),
                replace(unit, symbols=unit.symbols+(unit.symbols[-1],))):
        with pytest.raises(ValueError):
            constructors.verify(retail, bad)


def test_unplaced_cpp_function_requires_a_discarded_unreferenced_map_error():
    name = "missing__Fv"
    record = dict(symbol=name, address=None, size=8, status="ERROR", inline_asm=False)
    obj = compare.ObjSymbol(name, ".text."+name, 0, 8, "func", False)
    error = compare.Result(name, None, 8, "ERROR")
    error.notes.append("not in the symbol map; pin it with NAME=0xADDRESS")
    section = binary.Section(".text", BASE, 8, words(RET, 0))
    part = compare.ObjSection(obj.section, section.data, 8, [])

    def check(row=record, result=error, sym=obj, rels=(), labels=(), ledger=(), extra=()):
        native = compare.ObjectFile({part.name: replace(part, relocs=list(rels))}, [sym, *extra])
        return batch.unplaced_function(binary.Retail([section], list(labels)), ledger, native, row, result)

    assert check()
    for bad in (dict(row=dict(record, inline_asm=True)), dict(row=dict(record, size=4)),
                dict(row=dict(record, status="EXACT")), dict(row=dict(record, address=hex(BASE))),
                dict(result=replace(error, address=BASE)), dict(result=replace(error, notes=["unresolved"])),
                dict(sym=replace(obj, local=True)), dict(rels=[compare.Reloc(0, 4, obj)]),
                dict(labels=[binary.Symbol(name, BASE, True)]), dict(labels=[binary.Symbol("missing", BASE, True)]),
                dict(extra=[replace(obj, name="alias")]),
                dict(ledger=[progress.Entry(BASE, name, "y.cc", 8)]),
                dict(ledger=[progress.Entry(BASE, "missing__Fi", "y.cc", 8)])):
        assert not check(**bad)


def test_unplaced_function_requires_a_recognised_cpp_spelling():
    name = "unused"
    part = compare.ObjSection(".text."+name, words(RET, 0), 8, [])
    sym = compare.ObjSymbol(name, part.name, 0, 8, "func", False)
    native = compare.ObjectFile({part.name: part}, [sym])
    row = dict(symbol=name, address=None, size=8, status="ERROR", inline_asm=False)
    result = compare.Result(name, None, 8, "ERROR")
    result.notes.append("not in the symbol map; pin it with NAME=0xADDRESS")
    retail = binary.Retail([binary.Section(".text", BASE, 8, part.data)], [])
    assert not batch.unplaced_function(retail, [], native, row, result)


def test_gold_undeclared_functions_must_be_dead_and_have_the_exact_input_size():
    from kl2lib import batch_validate

    retail, unit = sectioned(COLOURS, stores=True, missing=True)
    checked = batch.checked_handlers(retail, unit)
    name = "init__Fv"
    assert batch_validate.omitted_symbols([checked], set(), {}) == {name: (40, "STT_FUNC")}
    for units, defined, declarations in (([checked], {name}, {}), ([checked], set(), {name: 0}),
                                         ([checked, checked], set(), {}),
                                         ([replace(checked, discarded=())], set(), {}),
                                         ([replace(checked, relocations=((BASE, 4, name, BASE+8),))], set(), ())):
        with pytest.raises(ValueError):
            batch_validate.omitted_symbols(units, defined, declarations)
