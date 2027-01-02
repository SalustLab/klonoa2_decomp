"""Experimental Gold inputs from the compiler's native -ffunction-sections."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, compare
from test_batch import BASE, TEXT, ALPHA, BETA
from test_ownership import RET, words


def scattered():
    # The two functions have no common .text base. A retained routine and
    # a four-byte alignment gap separate them in the executable.
    obj = "/a.o"
    alpha = batch.Piece(".text", BASE+16, 12, obj, ".text.alpha")
    beta = batch.Piece(".text", BASE+40, 8, obj, ".text.beta")
    return (alpha, beta), (ALPHA, replace(BETA, obj=obj))


def test_native_sections_own_no_intervening_bytes():
    parts, symbols = scattered()
    unit = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, symbols, (), (),
                               text_sections=parts)
    _, pieces, _ = batch.plan([unit], [TEXT])
    assert [(p.start-BASE, p.size) for p in pieces if p.obj == batch.RETAINED] == [(0, 16), (28, 12), (48, 8)]
    assert [(p.selector, p.size) for p in pieces if p.obj == unit.obj] == [
        (".text", 0), (".text.alpha", 12), (".text.beta", 8)]
    assert unit.covers(BASE+40, 8) and not unit.covers(BASE+24, 8) and not unit.covers(BASE+32)
    assert set(unit.text_words()) == {BASE+16, BASE+20, BASE+24, BASE+40, BASE+44}
    script = batch.script([TEXT], pieces, symbols)
    assert '"/a.o"(.text.alpha)' in script and '"/a.o"(.text.beta)' in script
    for changed in (replace(unit, size=32), replace(unit, start=BASE+8), replace(unit, symbols=symbols[:1]),
                    replace(unit, tail_span_padding=4),
                    replace(unit, text_sections=parts[:1]), replace(unit, text_sections=parts[::-1])):
        with pytest.raises(ValueError):
            batch.plan([changed], [TEXT])


@pytest.mark.parametrize("selector", [".text.a*", ".text.beta", ".text.alpha) *(.text", ".text.x\n", ".data"])
def test_named_cut_must_belong_to_its_function(selector):
    parts, symbols = scattered()
    unit = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, symbols, (), (),
                               text_sections=(replace(parts[0], selector=selector), parts[1]))
    with pytest.raises(ValueError):
        batch.plan([unit], [TEXT])


@pytest.mark.parametrize("selector", [".text.a*", ".text.x) *(.text", ".text.x\n", "COMMON) *(.data"])
def test_script_rejects_a_malformed_input_selector(selector):
    parts, symbols = scattered()
    with pytest.raises(ValueError):
        batch.script([TEXT], [replace(parts[0], selector=selector)], symbols)


def test_relocated_call_uses_target_section_and_checks_every_word():
    parts, functions = scattered()
    target = compare.ObjSymbol(".text.beta", ".text.beta", 0, 0, "section", True)
    rel = compare.Reloc(0, compare.R_MIPS_26, target)
    alpha = compare.ObjSection(".text.alpha", words(0x0c000000, 0, 0), 12, [rel])
    beta = compare.ObjSection(".text.beta", words(RET, 0), 8, [])
    code = bytes(16) + words(0x0c04000a, 0, 0) + bytes(12) + words(RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code)],
                           [binary.Symbol("alpha", BASE+16, True), binary.Symbol("beta", BASE+40, True)])

    def prove(a=alpha, b=beta):
        obj = compare.ObjectFile({s.name: s for s in (a, b)}, [target])
        return batch.sites(obj, (), BASE+16, retail, functions, text=parts)

    assert prove() == ((BASE+16, 4, ".text.beta", BASE+40),)
    with pytest.raises(ValueError):
        prove(replace(alpha, data=words(0x0c000001, 0, 0)))
    with pytest.raises(ValueError):
        prove(b=replace(beta, data=words(RET, 1)))
    with pytest.raises(ValueError):
        prove(replace(alpha, relocs=[replace(rel, symbol=replace(target, section=".text.dropped"))]))


def inputs(tmp_path, fault=""):
    from test_ownership import elf
    from kl2lib import progress, mixed

    # Ordinary EE object has no gap between the bodies. A section-symbol
    # jump carries offset 16. In a named section its addend becomes zero.
    src = "src/test.c"
    entries = [progress.Entry(BASE+16, "alpha", src, 12), progress.Entry(BASE+40, "beta", src, 8)]
    used = fault in ("referenced", "anchored")
    storage = used or fault in ("private", "mapped")
    load = 0x8f820000 if used else RET
    code = (bytes(12) + words(RET if fault == "delay" else 0, 0x0c04000a, 0x8f82ff90 if used else RET,
                               0, 0, RET, 0, RET, 0) + bytes(8))
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".sbss", 0x3fe000, 4, None)], [
        binary.Symbol("alpha", BASE+16, True), binary.Symbol("gap", BASE+32, True),
        binary.Symbol("beta", BASE+40, True), binary.Symbol("end", BASE+48, True)]
        + ([binary.Symbol("scratch", 0x3fe000, False, 4)] if fault in ("mapped", "anchored") else []))
    markers = [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_c", 0, 0, 0, 1)]
    reg = (".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1)
    sbss = [(".sbss", 8, 0x10000003, bytes(4), 0, 0, 4, 0)] if storage else []
    refs = words(0, 0x104, 4, 0x407) if used else words(0, 0x104)
    local = [("scratch", 0, 0, 0, 6)] if storage else []
    plain = tmp_path / "test.o"
    plain.write_bytes(elf(words(0x0c000004, load, 0, 0, RET, int(fault == "checker")),
                          [("", 0, 0, 3, 1), *markers, *local, ("alpha", 0, 12, 18, 1), ("beta", 16, 8, 18, 1)],
                          [reg, (".rel.text", 9, 0, refs, 3, 1, 4, 8), *sbss]))
    row = dict(source=src, object=str(plain), functions=[
        dict(symbol=e.symbol, address=hex(e.address), size=e.size, status="EXACT", inline_asm=False)
        for e in entries])
    if fault == "inline":
        row["functions"][0]["inline_asm"] = True
    named = tmp_path / "sections" / "test.o"
    named.parent.mkdir()
    local = [("scratch", 0, 0, 0, 8)] if storage else []
    named.write_bytes(elf(b"", [("", 0, 0, 3, 5), *markers, *local, ("alpha", 0, 12, 18, 4),
                                ("beta", 0, 8, 18, 5)],
                          [(".text.alpha", 1, 6, words(0x0c000000, load, 0), 0, 0, 8, 0),
                           (".text.beta", 1, 6, words(RET, int(fault == "code")), 0, 0, 8, 0),
                           (".rel.text.alpha", 9, 0, refs, 3, 4, 4, 8), reg, *sbss]
                          + ([(".data", 1, 3, words(0), 0, 0, 4, 0)] if fault == "extra" else [])))
    return (row, mixed.digest(plain), entries, retail), (named, mixed.digest(named))


def test_independent_checker_and_native_provider(tmp_path):
    args, native = inputs(tmp_path)
    with pytest.raises(ValueError, match="incompatible bases"):
        batch.provider(*args)
    unit = batch.provider(*args, native=native)
    assert isinstance(unit, batch.SectionedUnit)
    assert not unit.discarded
    assert unit.size == 20 and unit.sha256 == native[1]
    assert unit.relocations == ((BASE+16, 4, ".text.beta", BASE+40),)
    assert unit.text_sections == tuple(replace(p, obj=str(native[0])) for p in scattered()[0])
    with pytest.raises(ValueError):
        batch.provider(*args, native=(native[0], "0"*64))


def test_entry_in_the_previous_delay_slot_owns_no_section(tmp_path):
    args, native = inputs(tmp_path, "delay")
    unit = batch.provider(*args, native=native)
    assert unit.discarded == ((".text.alpha", 12),)
    assert unit.start == BASE+40 and unit.size == 8
    assert not unit.covers(BASE+16) and unit.covers(BASE+40)
    assert not unit.relocations


@pytest.mark.parametrize("kind", ["private", "mapped", "referenced", "anchored"])
def test_only_unused_unmapped_private_sbss_can_be_discarded(tmp_path, kind):
    args, native = inputs(tmp_path, kind)
    if kind in ("mapped", "referenced"):
        failure = r"missing \.sbss bases" if kind == "mapped" else "retail mismatch"
        with pytest.raises(ValueError, match=failure):
            batch.provider(*args, native=native)
        return
    unit = batch.provider(*args, native=native)
    if kind == "private":
        assert not unit.data and unit.discarded == ((".sbss", 4),)
    else:
        assert not unit.discarded
        assert unit.data == (batch.Piece(".sbss", 0x3fe000, 4, str(native[0]), ".sbss"),)
        assert (BASE+20, 7, "scratch", 0x3fe000) in unit.relocations


@pytest.mark.parametrize("fault", ["inline", "checker", "code", "extra"])
def test_native_cannot_rescue_a_failed_proof(tmp_path, fault):
    args, native = inputs(tmp_path, fault)
    with pytest.raises(ValueError):
        batch.provider(*args, native=native)


def test_native_data_may_only_rebase_original_code_pointers():
    def table(section, value, *, other=42, off=0, kind=2, gp0=0):
        sym = compare.ObjSymbol(section, section, 0, 0, "section", True)
        rel = compare.Reloc(off, kind, sym)
        data = compare.ObjSection(".rodata", words(value, other), 8, [rel])
        beta = compare.ObjSymbol("beta", ".text", 16, 8, "func", False)
        return compare.ObjectFile({data.name: data}, [sym, beta], gp0)

    original = table(".text", 20)
    named = table(".text.beta", 4)
    batch.check_section_data(original, named)
    assert named.sections[".rodata"].data == words(4, 42)
    for bad in [table(".text.beta", 0), table(".text.beta", 4, other=43), table(".text.beta", 4, off=4),
                table(".text.other", 4), table(".text.beta", 4, kind=4), table(".text.beta", 4, gp0=0x4000),
                compare.ObjectFile({}, [])]:
        with pytest.raises(ValueError):
            batch.check_section_data(original, bad)
    with pytest.raises(ValueError):
        batch.check_section_data(table(".text", 24), table(".text.beta", 8))


def test_a_discarded_call_cannot_rebind_to_another_compiled_definition():
    parts, symbols = scattered()
    label = replace(BETA, size=0, obj=batch.RETAINED)
    unit = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 12, 0, 0, symbols[:1], (label,),
                               ((BASE+16, 4, "beta", BASE+40),), text_sections=parts[:1],
                               discarded=((".text.beta", 8),))
    assert batch.plan([unit], [TEXT])[0][0].imports == (label,)
    peer = batch.Unit("b.c", BETA.obj, "sha", ".text", BETA.address, BETA.size, 0, 0, (BETA,), (), ())
    with pytest.raises(ValueError, match="discarded"):
        batch.plan([unit, peer], [TEXT])


def test_explicit_discard_is_scoped_and_does_not_own_bytes():
    parts, functions = scattered()
    unit = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, functions, (), (),
                               text_sections=parts, discarded=((".text.pending", 24),))
    _, pieces, definitions = batch.plan([unit], [TEXT])
    script = batch.script([TEXT], pieces, definitions, units=[unit])
    assert '"/a.o"(.text.pending)' in script.partition("}")[2].partition("}")[0]
    assert ".text.pending" not in {p.selector for p in pieces}
    for bad in [".text.alpha", ".text.*", ".data", ".text.x) *(.text", ".text.", ".text"]:
        with pytest.raises(ValueError):
            batch.plan([replace(unit, discarded=((bad, 24),))], [TEXT])


def test_unreferenced_type_string_requires_no_symbol_or_relocation():
    label = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    info = compare.ObjSymbol("__ti4Form", None, 8, 12, "object", False)

    def possible(raw=b"4Form\0", symbols=(), read=False, write=False, record=info):
        data = compare.ObjSection(".rodata", raw, len(raw), [compare.Reloc(0, 2, label)] if write else [])
        text = compare.ObjSection(".text.f", words(0, 0), 8, [compare.Reloc(0, 5, read)] if read else [])
        obj = compare.ObjectFile({data.name: data, text.name: text}, [label, record, *symbols])
        return batch.unused_types(obj)

    assert possible() == [label, info]
    for raw in (b"\0", b"5Form\0", b"4Form", b"4Form\0more", b"3A.B\0"):
        assert not possible(raw=raw)
    assert not possible(symbols=(replace(label, kind="object"),))
    assert not possible(read=label)
    assert not possible(read=info)
    assert not possible(write=True)
    assert not possible(record=replace(info, name="__ti4Item"))
    assert not possible(record=replace(info, size=32))


def test_adjacent_exports_require_exact_individual_consumers_and_full_coverage():
    data = batch.Piece(".data", 0x340000, 32, "/a.o", ".data")
    a = compare.ObjSymbol("one", ".data", 0, 16, "object", False)
    b = compare.ObjSymbol("two", ".data", 16, 16, "object", False)
    uses = {("one", 0x340000, 16), ("two", 0x340010, 16)}
    assert batch.imported_object(data, [b, a], uses)
    for bad in [set(), {("one", 0x340000, 16)}, {("one", 0x340000, 16), ("two", 0x340010, 12)}]:
        assert not batch.imported_object(data, [a, b], bad)
    for bad in [replace(b, local=True), replace(b, kind="notype"), replace(b, section=".sbss")]:
        assert not batch.imported_object(data, [a, bad], uses)
    for offset in (12, 20):
        assert not batch.imported_object(data, [a, replace(b, value=offset)], uses | {("two", 0x340000+offset, 16)})
    assert not batch.imported_object(replace(data, size=36), [b, a], uses)


def test_discarded_callee_needs_named_call_and_retained_definition():
    parts, functions = scattered()
    target = compare.ObjSymbol("later", ".text.later", 0, 8, "func", False)
    rel = compare.Reloc(0, 4, target)
    alpha = compare.ObjSection(".text.alpha", words(0x0c000000, 0, 0), 12, [rel])
    beta = compare.ObjSection(".text.beta", words(RET, 0), 8, [])
    code = bytes(16) + words(0x0c040008, 0, 0, 0, RET, 0, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code)],
                           [binary.Symbol("alpha", BASE+16, True), binary.Symbol("later", BASE+32, True),
                            binary.Symbol("beta", BASE+40, True)])
    dest = batch.Symbol("later", BASE+32, 0, ".text", batch.RETAINED, "STT_FUNC", False)

    def prove(sym=target, calls=(dest,), word=0x0c000000):
        a = replace(alpha, data=words(word, 0, 0), relocs=[replace(rel, symbol=sym)])
        obj = compare.ObjectFile({s.name: s for s in (a, beta)}, [sym])
        return batch.sites(obj, (), BASE+16, retail, functions, text=parts, retained_calls=calls)

    assert prove() == ((BASE+16, 4, "later", BASE+32),)
    for bad in [replace(target, name="alias"), replace(target, kind="section"), replace(target, local=True),
                replace(target, section=".text.alpha"), replace(target, value=4)]:
        with pytest.raises(ValueError):
            prove(bad)
    with pytest.raises(ValueError):
        prove(calls=())
    with pytest.raises(ValueError):
        prove(word=0x0c000001)


def test_address_taken_local_needs_a_unique_verified_body_and_zero_addend():
    parts, functions = scattered()
    addr = BASE+32
    data = batch.Piece(".rodata", 0x320000, 4, "/a.o", ".rodata")
    code = bytes(16)+words(0x3c020010, 0x24420020, 0, 0, RET, 0, RET, 0)
    labels = [binary.Symbol("later", BASE, True), binary.Symbol("alpha", BASE+16, True),
              binary.Symbol("later", addr, True), binary.Symbol("beta", BASE+40, True)]
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".rodata", data.start, 4, words(addr))], labels)
    record = dict(symbol="later", address=hex(addr), size=8, status="EXACT", inline_asm=True)
    result = compare.Result("later", addr, 8)
    dest = batch.checked_retained(retail, record, result)
    assert dest == batch.Symbol("later", addr, 8, ".text", batch.RETAINED, "STT_FUNC", False)
    for bad in (dict(inline_asm=False), dict(status="DIFFER"), dict(address=hex(BASE)), dict(size=4)):
        assert not batch.checked_retained(retail, {**record, **bad}, result)
    assert not batch.checked_retained(retail, record, replace(result, status="DIFFER"))
    assert not batch.checked_retained(binary.Retail(retail.sections, labels+[labels[2]]), record, result)
    sym = compare.ObjSymbol("later", ".text.later", 0, 8, "func", False)

    def prove(target=dest, word=0x24420000, pointer=0, high=0x3c020000):
        refs = [compare.Reloc(0, 5, sym), compare.Reloc(4, 6, sym)]
        alpha = compare.ObjSection(".text.alpha", words(high, word, 0), 12, refs)
        beta = compare.ObjSection(".text.beta", words(RET, 0), 8, [])
        table = compare.ObjSection(".rodata", words(pointer), 4, [compare.Reloc(0, 2, sym)])
        obj = compare.ObjectFile({s.name:s for s in (alpha, beta, table)}, [sym])
        return batch.sites(obj, (), BASE+16, retail, functions, data=(data,), text=parts, retained_calls=(target,))

    assert prove() == ((BASE+16, 5, "later", addr), (BASE+20, 6, "later", addr), (data.start, 2, "later", addr))
    for bad in (dict(target=replace(dest, size=0)), dict(target=replace(dest, size=12)), dict(word=0x24420004),
                dict(pointer=4), dict(high=0x3c020001)):
        with pytest.raises(ValueError):
            prove(**bad)


def test_retained_gp_load_only_anchors_the_exact_discarded_literal():
    site, start = BASE+16, 0x3fc070
    code = bytes(16)+words(0xc782e004, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".lit4", start, 8, words(0x3f800000, 0x40000000))],
                           [binary.Symbol("later", site, True)])
    sym = compare.ObjSymbol(".lit4", ".lit4", 0, 0, "section", True)
    part = batch.Piece(".lit4", start, 8, "/a.o", ".lit4")
    fn = compare.ObjSection(".text.later", words(0xc782c004, RET, 0), 12, [compare.Reloc(0, 8, sym)])
    obj = compare.ObjectFile({fn.name: fn}, [sym], 0x4000)
    assert batch.retained_literals(retail, part, obj, {fn.name}) == {(site, start+4)}
    assert not batch.retained_literals(retail, part, obj, set())
    fn.data = words(0xc781c004, RET, 0)
    assert not batch.retained_literals(retail, part, obj, {fn.name})
    fn.data = words(0xc782c004, 0xc782c004, 0)
    fn.relocs.append(compare.Reloc(4, 8, sym))
    assert not batch.retained_literals(retail, part, obj, {fn.name})
    fn.relocs.pop()
    fn.data = words(0xc782c000, RET, 0)
    assert not batch.retained_literals(retail, part, obj, {fn.name})
    fn.data = words(0x8f82c004, RET, 0)
    assert not batch.retained_literals(retail, part, obj, {fn.name})


def test_retained_gp_relocation_requires_verified_pool_owner_and_exact_instruction():
    part = batch.Piece(".lit4", 0x3fc070, 8, "/a.o", ".lit4")
    parts, symbols = scattered()
    u = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, symbols, (), (), (part,),
                            text_sections=parts, literal_loads=((BASE, 0x3fc074),))
    assert batch.literal_load(u, part, BASE, 0x3fc074, 0xc785e004)
    for bad in [replace(u, literal_loads=()), replace(u, data=()), replace(u, obj="/other.o")]:
        assert not batch.literal_load(bad, part, BASE, 0x3fc074, 0xc785e004)
    assert not batch.literal_load(u, part, BASE+4, 0x3fc074, 0xc785e004)
    for wrong in (0xc785e000, 0x8f85e004, 0xc7a5e004):
        assert not batch.literal_load(u, part, BASE, 0x3fc074, wrong)


def test_discarded_section_sizes_in_map():
    from kl2lib import batch_validate
    parts, symbols = scattered()
    u = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, symbols, (), (),
                            text_sections=parts, discarded=((".text.pending", 24),))
    _, pieces, _ = batch.plan([u], [TEXT])
    rows = [[".text.pending", "0x0", "0x18", "/a.o"]]
    for path in ["/a.o", batch.RETAINED]:
        rows += [[section, "0x0", "0x0", path] for section in (".data", ".bss")]
    rows += [[section, "0x0", "0x0", batch.RETAINED] for section in (".text", ".pdr")]
    batch_validate.discards(rows, pieces, (u,))
    for bad in (rows[1:], [*rows, rows[0]], [[".text.pending", "0x0", "0x10", "/a.o"], *rows[1:]],
                [[".text.pending", "0x0", "0x18", "/b.o"], *rows[1:]]):
        with pytest.raises(ValueError):
            batch_validate.discards(bad, pieces, (u,))


@pytest.mark.parametrize("name", [".data", ".rodata"])
def test_discard_only_unreferenced_and_fully_described_private_words(name):
    item = compare.ObjSymbol("scale", name, 0, 4, "object", True)
    tail = replace(item, name="limit", value=4, size=8)
    pool = compare.ObjSection(name, words(1, 2, 3), 12, [])
    code = compare.ObjSection(".text.f", words(0), 4, [])
    ref = compare.Reloc(0, 2, replace(item, kind="section", name=name, size=0))

    def check(first=item, second=tail, data=pool, user=code):
        obj = compare.ObjectFile({name: data, user.name: user}, [first, second])
        return batch.private_constants(obj, name)

    assert check()
    assert not check(first=replace(item, local=False))
    assert not check(first=replace(item, size=0))
    assert not check(second=replace(tail, value=5))
    assert not check(second=replace(tail, size=4))
    assert not check(data=replace(pool, relocs=[ref]))
    assert not check(user=replace(code, relocs=[ref]))


def test_discard_receipt_requires_exact_private_inventory():
    parts, functions = scattered()
    unit = batch.SectionedUnit("a.c", "/a.o", "sha", ".text", BASE+16, 20, 0, 0, functions, (), (),
                               text_sections=parts, discarded=((".data", 12),),
                               private_data=((".data", "scale", 0, 4), (".data", "limit", 4, 8)))
    unit.validate()
    for bad in [(), unit.private_data[:1], ((".data", "scale", 0, 12),),
                ((".data", "scale", 0, 4), (".data", "limit", 3, 8)),
                ((".rodata", "scale", 0, 4), (".rodata", "limit", 4, 8))]:
        with pytest.raises(ValueError):
            replace(unit, private_data=bad).validate()


def test_unplaced_literal_requires_unique_bytes_and_the_retained_load():
    data = words(0x40000000)
    pool = compare.ObjSection(".lit4", data, 4, [])
    sym = compare.ObjSymbol(".lit4", ".lit4", 0, 0, "section", True)
    fn = compare.ObjSection(".text.later", words(0xc782c000, RET, 0), 12, [compare.Reloc(0, 8, sym)])
    obj = compare.ObjectFile({fn.name: fn, pool.name: pool}, [sym], 0x4000)

    def check(blob=data, ins=0xc782e000, discarded=(fn.name,), item=pool, labels=()):
        retail = binary.Retail([binary.Section(".text", BASE, 12, words(ins, RET, 0)),
                                binary.Section(".lit4", 0x3fc070, len(blob), blob)],
                               [binary.Symbol("later", BASE, True), *labels])
        return batch.single_literal(retail, item, obj, discarded)

    assert check() == 0x3fc070
    assert not check(blob=data*2)
    assert not check(blob=bytes(4))
    assert not check(ins=0xc783e000)
    assert not check(discarded=())
    assert not check(item=replace(pool, size=8))
    assert not check(labels=[binary.Symbol("alias", 0x3fc070, False, 4)])

@pytest.mark.parametrize("section,kind,flags,tag", [
    (".data", 1, 3, 1), (".rodata", 1, 2, 1), (".sbss", 8, 0x10000003, 0)])
def test_whole_text_with_an_unused_private_section(tmp_path, section, kind, flags, tag):
    from kl2lib import batch_validate, mixed
    from test_batch import example
    from test_ownership import elf

    row, _, entries, retail = example(tmp_path)
    block = binary.Section(section, 0x400000, 8, None if section == ".sbss" else bytes(8))
    retail = binary.Retail([retail.section(".text"), block], [s for group in retail.at.values() for s in group])
    path = tmp_path / "test.o"
    body = words(0x24020001, RET, 0, 0, 0x24020002, RET, 0)
    markers = [(n, 0, 0, 0, 1) for n in ("gcc2_compiled.", "__gnu_compiled_c")]
    storage = (section, kind, flags, bytes(4), 0, 0, 4, 0)

    def check(global_symbol=False, assisted=True, bind=True):
        symbol = ("private", 0, 4 if tag else 0, tag + (16 if global_symbol else 0), 5)
        items = [("two", 16, 12, 2, 1), ("one", 0, 12, 18, 1)]
        items.insert(2 if global_symbol else 0, symbol)
        path.write_bytes(elf(body, [*markers, *items], [
            (".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1), storage]))
        return batch.provider(row, mixed.digest(path), entries, retail, assisted=assisted, bind_common=bind)

    unit = check()
    assert isinstance(unit, batch.FilteredUnit) and not isinstance(unit, batch.SectionedUnit)
    assert unit.discarded == ((section, 4),)
    assert unit.text_sections == (batch.Piece(".text", BASE+16, 28, str(path), ".text"),)
    assert unit.internal_padding == unit.tail_span_padding == 4
    _, pieces, definitions = batch.plan([unit], [TEXT])
    assert f'"{path}"({section})' in batch.script([TEXT], pieces, definitions, units=[unit])
    assert batch_validate.omitted_symbols([unit], set(), {}) == {}
    with pytest.raises(ValueError):
        replace(unit, discarded=((".text.one", 12),)).validate()
    with pytest.raises(ValueError):
        replace(unit, discarded=((section, 8),)).validate()
    for fault in [dict(global_symbol=True), dict(assisted=False), dict(bind=False)]:
        with pytest.raises(ValueError):
            check(**fault)
