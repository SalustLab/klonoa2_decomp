"""Registered EE call-frame tables, including the legacy "eh" augmentation."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, compare, frame_data, progress
from test_ownership import RET, words


def fixture(handlers=False):
    # A local 4-byte function pointer, one CIE and two FDEs. The first
    # function saves ra at sp+0. The second is a leaf without a frame.
    code = words(0x27bdfff0, 0xffbf0000, 0xdfbf0000, 0x27bd0010, RET, 0, RET, 0)
    cie = words(16, 0, 0x78010001, 0x001d0c40, 0x001f4009)
    if handlers:
        cie = words(24, 0, 0x00686501, 0, 0x0c407801, 0x4009001d, 0x1f)
    cfi = bytes.fromhex("04 04000000 0e10 04 04000000 054002 00")
    first = 40 if handlers else 32
    data = words(24) + cie + words(28, first-8, 0, 24) + cfi + words(12, first+24, 24, 8, 0)
    linked = bytearray(data)
    linked[0:4] = words(0x120018)
    linked[first:first+4] = words(0x120000)
    linked[first+32:first+36] = words(0x120018)
    text = compare.ObjSymbol(".text", ".text", 0, 0, "section", True)
    rels = [compare.Reloc(off, 2, text) for off in (0, first, first+32)]
    members = [compare.ObjSymbol("run", ".text", 0, 24, "func", False),
               compare.ObjSymbol("leaf", ".text", 24, 8, "func", True),
               compare.ObjSymbol("callback", ".data", 0, 4, "object", True),
               compare.ObjSymbol("__FRAME_BEGIN__", ".data", 4, 0, "notype", True),
               compare.ObjSymbol("_GLOBAL_$F$run", ".data", 4, 0, "object", False)]
    parts = [compare.ObjSection(".text", code, 32, []),
             compare.ObjSection(".data", bytearray(data), len(data), rels)]
    sections = [binary.Section(".text", 0x120000, 32, bytearray(code))]
    if handlers:
        linked[16:20] = words(0x150000)
        table = ".gcc_except_table"
        target = compare.ObjSymbol(table, table, 0, 0, "section", True)
        rels.insert(1, compare.Reloc(16, 2, target))
        members.append(compare.ObjSymbol("__EXCEPTION_TABLE__", table, 0, 0, "notype", True))
        parts.append(compare.ObjSection(table, bytearray(words(0, 8, 12, 0xffffffff, 0xffffffff)), 20,
                                        [compare.Reloc(i, 2, text) for i in (0, 4, 8)]))
        sections.append(binary.Section(table, 0x150000, 20,
                                       bytearray(words(0x120000, 0x120008, 0x12000c, 0xffffffff, 0xffffffff))))
    blob = bytearray(words(0x140014, 0, 0, 0)) + linked
    sections.append(binary.Section(".data", 0x140000, len(blob), blob))
    symbols = [binary.Symbol("run", 0x120000, True), binary.Symbol("leaf", 0x120018, True),
               binary.Symbol("registry", 0x140000, False, 8)]
    return compare.ObjectFile({p.name: p for p in parts}, members), binary.Retail(sections, symbols)


@pytest.mark.parametrize("handlers", [False, True])
def test_full_frame_series(handlers):
    obj, retail = fixture(handlers)
    f = frame_data.prove(obj, retail, 0x120000)
    assert (f.name, f.slot) == ("_GLOBAL_$F$run", 0x140000)
    assert f.bases == ({".data": 0x140010, ".gcc_except_table": 0x150000} if handlers else {".data": 0x140010})
    assert f.marker(".data", "__FRAME_BEGIN__") and f.marker(".data", "_GLOBAL_$F$run")
    assert not f.marker(".text", "__FRAME_BEGIN__") and not f.marker(".data", "callback")
    assert f.marker(".gcc_except_table", "__EXCEPTION_TABLE__") == handlers
    assert frame_data.prove(compare.ObjectFile({}, []), retail, 0x120000) is None
    fields = frame_data.scalars(retail)
    assert 0x140000 not in fields and 0x140010 not in fields
    assert (0x140038 if handlers else 0x140030) not in fields
    assert (0x140040 if handlers else 0x140038) in fields
    if handlers:
        assert 0x140020 not in fields and 0x150000 not in fields
    else:
        assert 0x140020 in fields


@pytest.mark.parametrize("name", ["_GLOBAL_$F$run;", "_GLOBAL_$F$_other", "_GLOBAL_$F$run\n", "_GLOBAL_$I$run"])
def test_validate_key_and_both_aliases(name):
    obj, retail = fixture()
    obj.symbols[-1].name = name
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)


@pytest.mark.parametrize("index,change", [(0, dict(size=20)), (1, dict(value=20)), (2, dict(size=8)),
                                           (3, dict(local=False)), (3, dict(value=0)), (4, dict(size=4)),
                                           (4, dict(local=True)), (4, dict(kind="notype"))])
def test_member_and_function_inventory(index, change):
    obj, retail = fixture()
    obj.symbols[index] = replace(obj.symbols[index], **change)
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)


@pytest.mark.parametrize("section,index", [(".data", 0), (".data", 16), (".data", 40),
                                           (".gcc_except_table", 0), (".gcc_except_table", 4)])
@pytest.mark.parametrize("fault", ["missing", "duplicate", "type", "target", "addend"])
def test_independent_exact_relocations(section, index, fault):
    obj, retail = fixture(True)
    block = obj.sections[section]
    r = next(r for r in block.relocs if r.offset == index)
    if fault == "missing":
        block.relocs.remove(r)
    elif fault == "duplicate":
        block.relocs.append(r)
    elif fault == "type":
        r.type = 5
    elif fault == "target":
        r.symbol = replace(r.symbol, local=False)
    else:
        block.data[index] ^= 4
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)


@pytest.mark.parametrize("section,offset", [(".text", 0), (".text", 4), (".data", 0), (".data", 4),
                                             (".data", 20), (".data", 28), (".data", 40),
                                             (".data", 44), (".data", 48), (".data", 52),
                                             (".data", 56), (".data", 61), (".data", 70), (".data", 88)])
def test_reject_malformed_registry_cie_fde_and_cfi(section, offset):
    obj, retail = fixture()
    retail.section(section).data[offset] ^= 1
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)
    assert not frame_data.scalars(retail)


@pytest.mark.parametrize("off,bad", [(0, 0x12000c), (4, 0x120020), (8, 0x120018),
                                     (8, 0x12000e), (12, 0), (16, 0)])
def test_reject_invalid_handler_ranges_even_when_the_bytes_agree(off, bad):
    obj, retail = fixture(True)
    section = ".gcc_except_table"
    retail.section(section).data[off:off+4] = words(bad)
    obj.sections[section].data[off:off+4] = words(bad - 0x120000 if off < 12 else bad)
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)


def exception_tables():
    # Two vtables, a common virtual method and base table at a signed LO16 boundary.
    code = words(0x27bdffe0, 0x3c030016, 0xffb00000, 0x8c620008, 0x24700008, 0x14400005,
                 0xffbf0010, 0x3c050015, 0x0200202d, 0x0c048048, 0x24a58030,
                 0x0200102d, 0xdfbf0010, 0xdfb00000, RET, 0x27bd0020)
    code += words(0x27bdffe0, 0x3c030017, 0xffb00000, 0x8c620018, 0x24700018, 0x14400009,
                  0xffbf0010, 0x0c048000, 0, 0x3c050015, 0x3c060016, 0x24a58038, 0x24c60008,
                  0x0c04804a, 0x0200202d, 0x0200102d, 0xdfbf0010, 0xdfb00000, RET, 0x27bd0020)
    code += 2 * words(0x3c020015, 0x27bdfff0, 0x24428000, 0xffbf0000, 0x30a50001,
                      0x10a00003, 0xac820000, 0x0c048046, 0, 0xdfbf0000, RET, 0x27bd0010)
    code += words(0x27bdfff0, 0x8c830000, 0xffbf0000, 0x8c620004, 0x0040f809, 0, 0x8c420000,
                  0xdfbf0000, RET, 0x27bd0010, RET, 0, RET, 0, RET, 0)
    data = words(0, 0x120000, 0, 0x120090, 0, 0x1200f0, 0, 0x120040, 0, 0x1200c0, 0, 0x1200f0)
    data += b"4Base\0\0\0" + b"5Child\0\0"
    sections = [binary.Section(".text", 0x120000, len(code), bytearray(code)),
                binary.Section(".rodata", 0x148000, len(data), bytearray(data))]
    ledger = [progress.Entry(pc, name, "src/test.cc", size) for pc, name, size in (
        (0x120000, "base", 64), (0x120040, "child", 80), (0x120090, "destroy", 48),
        (0x1200c0, "_$_5Child", 48), (0x1200f0, "what", 40), (0x120118, "release", 8),
        (0x120120, "__rtti_user", 8), (0x120128, "__rtti_si", 8))]
    tables = [binary.Symbol("_vt$4Base", 0x148000, False, 24), binary.Symbol("_vt$5Child", 0x148018, False, 24)]
    return binary.Retail(sections, tables + [binary.Symbol(e.symbol, e.address, True) for e in ledger]), tables, ledger


def test_implicit_vtable_extent_from_callbacks_and_tags():
    retail, tables, ledger = exception_tables()
    for sym in tables:
        assert frame_data.vtable_extent(retail, sym, ledger) == 24
    for change in [dict(name="_vt$4Child"), dict(name="_vt$5Child\n"), dict(size=16), dict(is_func=True)]:
        with pytest.raises(ValueError):
            frame_data.vtable_extent(retail, replace(tables[1], **change), ledger)
    with pytest.raises(ValueError):
        frame_data.vtable_extent(retail, tables[1], ledger[1:])


@pytest.mark.parametrize("section,offset", [(".rodata", off) for off in (0, 8, 24, 28, 32, 36, 40, 44, 48, 56)] +
                         [(".text", off) for off in (28, 36, 40, 92, 100, 108, 116, 192, 200, 216, 256)])
def test_reject_inconsistent_exception_table_and_code(section, offset):
    retail, tables, ledger = exception_tables()
    retail.section(section).data[offset] ^= 1
    with pytest.raises(ValueError):
        frame_data.vtable_extent(retail, tables[1], ledger)


def split_fixture():
    obj, old = fixture()
    # The second retail CIE starts at the last function of the first input.
    section = obj.sections[".data"]
    section.data = section.data[4:]
    section.size -= 4
    section.relocs = [replace(r, offset=r.offset-4) for r in section.relocs[1:]]
    obj.symbols.pop(2)
    for marker in obj.symbols[-2:]:
        marker.value = 0
    cie = words(16, 0, 0x78010001, 0x001d0c40, 0x001f4009)
    cfi = bytes.fromhex("04 04000000 0e10 04 04000000 054002 00")
    blob = words(0x140010, 0x140048, 0, 0)
    blob += cie + words(28, 24, 0x120000, 24) + cfi + words(0)
    blob += cie + words(12, 24, 0x120018, 8, 12, 40, 0x120020, 8, 0)
    sections = [binary.Section(".text", 0x120000, 40, old.section(".text").data + words(RET, 0)),
                binary.Section(".data", 0x140000, 128, bytearray(blob))]
    symbols = [binary.Symbol("run", 0x120000, True), binary.Symbol("leaf", 0x120018, True),
               binary.Symbol("tail", 0x120020, True), binary.Symbol("registry", 0x140000, False, 12)]
    return obj, binary.Retail(sections, symbols)


def test_retain_registered_metadata_across_different_input_boundaries():
    obj, retail = split_fixture()
    f = frame_data.retained(obj, retail, 0x120000)
    assert f.name == "_GLOBAL_$F$run" and f.size == 72
    with pytest.raises(ValueError, match="registered function series"):
        frame_data.prove(obj, retail, 0x120000)
    assert frame_data.prove(obj, retail, 0x120000, allow_boundary=True) == f
    assert f.entries == ((0x120000, 24, 0x14002c), (0x120018, 8, 0x140064))
    assert f.tables == ((0x140000, 0x140010, 0x140048), (0x140004, 0x140048, 0x140080))
    redirects = [(0x14002c, 0x120000, "run"), (0x140064, 0x120018, "leaf")]
    f.check_retained(set(), redirects)
    for pc in (0x140000, 0x140005, 0x140017, 0x140064, 0x14007f):
        with pytest.raises(ValueError):
            f.check_retained({pc}, redirects)
    with pytest.raises(ValueError):
        f.check_retained(set(), redirects[:-1])
    assert frame_data.retained(compare.ObjectFile({}, []), retail, 0x120000) is None


@pytest.mark.parametrize("fault", ["live", "handler", "extra", "alias", "offset", "length", "class", "body",
                                   "missing", "target", "addend", "duplicate", "registry", "drift"])
def test_reject_incomplete_or_live_retained_metadata(fault):
    obj, retail = split_fixture()
    section = obj.sections[".data"]
    if fault == "live":
        obj.sections[".text"].relocs.append(compare.Reloc(0, 5, obj.symbols[-1]))
    elif fault == "handler":
        obj.sections[".gcc_except_table"] = compare.ObjSection(".gcc_except_table", b"", 0, [])
    elif fault == "extra":
        obj.symbols.append(compare.ObjSymbol("other", ".data", 0, 4, "object", True))
    elif fault == "alias":
        obj.symbols[-1].name = "_GLOBAL_$F$other"
    elif fault == "offset":
        obj.symbols[-1].value = obj.symbols[-2].value = 4
    elif fault == "length":
        section.size -= 4
    elif fault == "class":
        section.data[8] = 2
    elif fault == "body":
        section.data[41] ^= 1
    elif fault == "missing":
        section.relocs.pop()
    elif fault == "target":
        section.relocs[0].symbol = obj.symbols[0]
    elif fault == "addend":
        section.data[28] = 4
    elif fault == "duplicate":
        section.relocs.append(section.relocs[-1])
    elif fault == "registry":
        retail.section(".data").data[4] ^= 4
    else:
        obj.symbols[1].size = 4
    with pytest.raises(ValueError):
        frame_data.retained(obj, retail, 0x120000)
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000, allow_boundary=True)


def descriptor_fixture(*, split_code=True):
    _, earlier = split_fixture()
    registrations = earlier.section(".data").data
    registrations[4:8] = words(0x140058)
    registrations[72:72] = bytes(16)
    registrations[136:140] = words(24)
    code = words(0x3c040014, 0x24850048, 0x3c040014, 0x24850050, RET, 0)
    text = earlier.section(".text").data[:32] + code
    sections = [binary.Section(".text", 0x120000, 56, text), binary.Section(".data", 0x140000, 144, registrations)]
    labels = [s for group in earlier.by_name.values() for s in group]
    retail = binary.Retail(sections, labels + [binary.Symbol("left", 0x140048, False, 8)])
    metadata = words(16, 0, 0x78010001, 0x001d0c40, 0x001f4009, 12, 24, 0, 24, 0)

    def build(split):
        symbols, parts = [], {}

        def define(name, data, rels):
            parts[name] = compare.ObjSection(name, bytearray(data), len(data), rels)
            symbols.append(compare.ObjSymbol(name, name, 0, 0, "section", True))
            return symbols[-1]

        origin = 0 if split else 16
        target = ".text.tail" if split and split_code else ".text"
        text = define(target, words(0x3c040000, 0x24850000, 0x3c040000, 0x24850000 if split else 0x24850008,
                                    RET, 0), [])
        data = define(".data", bytes(origin)+metadata, [compare.Reloc(origin+28, 2, text)])
        symbols.append(compare.ObjSymbol("tail", target, 0, 24, "func", False))
        for i, name in enumerate(("left", "right")):
            member = define(".data."+name, bytes(8), []) if split else data
            symbols.append(compare.ObjSymbol(name, member.section, 0 if split else i*8, 8, "object", True))
            parts[target].relocs.extend([compare.Reloc(i*8, 5, member), compare.Reloc(i*8+4, 6, member)])
        symbols.append(compare.ObjSymbol("__FRAME_BEGIN__", ".data", origin, 0, "notype", True))
        symbols.append(compare.ObjSymbol("_GLOBAL_$F$tail", ".data", origin, 0, "object", False))
        return compare.ObjectFile(parts, symbols)
    return build(False), build(True), retail


def test_data_only_variant_cannot_change_code_or_any_unrelated_metadata():
    obj, variant, retail = descriptor_fixture(split_code=False)

    def verify():
        return frame_data.retained(obj, retail, 0x120020, native=variant)

    assert verify().members == ((".data.left", 0x140048, 8), (".data.right", 0x140050, 8))
    code = variant.sections[".text"]
    for offset in (2, 7, 12, 16, 20):
        code.data[offset] ^= 1
        with pytest.raises(ValueError):
            verify()
        code.data[offset] ^= 1
    variant.symbols.append(compare.ObjSymbol("extra", ".text", 0, 24, "func", False))
    with pytest.raises(ValueError):
        verify()
    variant.symbols.pop()
    code.relocs.reverse()
    with pytest.raises(ValueError):
        verify()
    code.relocs.reverse()
    variant.sections[".data"].data[4] ^= 1
    with pytest.raises(ValueError):
        verify()


def test_separated_descriptors_between_registered_series():
    obj, native, retail = descriptor_fixture()
    f = frame_data.retained(obj, retail, 0x120020, native=native)
    assert f.members == ((".data.left", 0x140048, 8), (".data.right", 0x140050, 8))
    assert f.entries == ((0x120020, 24, 0x140084),)
    assert f.tables == ((0x140004, 0x140058, 0x140090),)
    assert f.size == 40
    assert batch.check_section_data(obj, f.joined(native), cpp=True) == set()
    assert native.sections[".data"].size == 40 and native.sections[".data"].relocs[0].offset == 28
    with pytest.raises(ValueError):
        frame_data.retained(obj, retail, 0x120020)


@pytest.mark.parametrize("fault", ["entry", "region", "name", "extra", "missing", "size", "private", "bytes",
                                   "rel", "live", "calls", "displaced", "alias", "unanchored", "field", "fde"])
def test_reject_drift_of_live_descriptors(fault):
    obj, native, retail = descriptor_fixture()
    part = native.sections[".data.right"]
    code = native.sections[".text.tail"]
    sym = next(s for s in native.symbols if s.name == "right")
    if fault == "entry":
        retail.section(".data").data[72] = 1
    elif fault == "region":
        retail.section(".text").data[36] ^= 8
    elif fault == "name":
        sym.name = "other"
    elif fault == "extra":
        native.sections[".data.third"] = replace(part, name=".data.third")
    elif fault == "missing":
        del native.sections[".data.right"]
    elif fault == "size":
        part.size += 8
    elif fault == "private":
        sym.local = False
    elif fault == "bytes":
        part.data[0] = 1
    elif fault == "rel":
        part.relocs.append(compare.Reloc(0, 2, sym))
    elif fault == "live":
        code.relocs[0].symbol = native.symbols[1]
    elif fault == "calls":
        code.relocs[0].type = 4
    elif fault == "displaced":
        code.data[4] = 4
    elif fault == "alias":
        native.symbols[-1].value = 8
    elif fault == "unanchored":
        del code.relocs[-2:]
        del obj.sections[".text"].relocs[-2:]
    elif fault == "field":
        obj.sections[".text"].relocs[0].offset = 4
    else:
        native.sections[".data"].data[16] ^= 1
    with pytest.raises(ValueError):
        f = frame_data.retained(obj, retail, 0x120020, native=native)
        batch.check_section_data(obj, f.joined(native), cpp=True)


def test_cannot_register_one_function_in_distinct_series():
    _, retail = split_fixture()
    data = retail.section(".data").data
    data[72:128] = data[16:72]
    assert not frame_data.scalars(retail)


@pytest.mark.parametrize("name", [".data", ".text", ".gcc_except_table"])
@pytest.mark.parametrize("truncated", [False, True])
def test_require_complete_stored_frame_inputs(name, truncated):
    obj, retail = fixture(True)
    section = retail.section(name)
    section.data = section.data[:-1] if truncated else None
    with pytest.raises(ValueError):
        frame_data.prove(obj, retail, 0x120000)
    assert not frame_data.scalars(retail)


@pytest.mark.parametrize("overlap", [False, True])
def test_large_stack_frame_with_saved_frame_pointer_and_float(overlap):
    # CFA offset 128 uses a two-byte ULEB operand. Both the data and code
    # change in the negative case, placing f20 over the saved return address.
    code = words(0x27bdff80, 0xffbf0070, 0xffbe0060, 0x03a0f02d,
                 0xe7b40070 if overlap else 0xe7b40078, 0xdfbf0070, 0xdfbe0060, RET, 0x27bd0080)
    cfi = bytes.fromhex("04 04000000 0e8001 04 04000000 054002 04 04000000 9e04 "
                        "04 04000000 0c1e8001 04 04000000 b4") + bytes((2 if overlap else 1, 0))
    cie = words(16, 0, 0x78010001, 0x001d0c40, 0x001f4009)
    data = words(0x140008, 0) + cie + words(52, 24, 0x120000, 36) + cfi + words(0)
    retail = binary.Retail([binary.Section(".text", 0x120000, 36, code),
                            binary.Section(".data", 0x140000, 88, data)],
                           [binary.Symbol("save", 0x120000, True), binary.Symbol("entries", 0x140000, False, 8)])
    if overlap:
        assert not frame_data.scalars(retail)
    else:
        assert frame_data.scalars(retail)[0x14002c] == "frame CFI"


def test_destructor_length_and_registered_alias_scope():
    assert batch.identifier("_$_4Node") == "_$_4Node"
    for bad in ("_$_3Node", "_$_04Node", "_$_4Node$tail", "_$_4Node\n", "_GLOBAL_$F$run"):
        with pytest.raises(ValueError):
            batch.identifier(bad)
    sym = batch._FrameSymbol("_GLOBAL_$F$run", 0x140014, 0, ".data", "/x.o", "STT_OBJECT", False, 0x140000)
    assert batch.expression(sym, 0) == sym.name
    for changed in (replace(sym, local=True), replace(sym, name="_GLOBAL_$F$run;"), replace(sym, size=4),
                    replace(sym, obj=batch.RETAINED), replace(sym, section=".text")):
        with pytest.raises(ValueError):
            batch.expression(changed, 0)
    with pytest.raises(ValueError):
        batch.expression(sym, 4)
    with pytest.raises(ValueError):
        batch.symbol_name(sym, False)


def test_retained_frame_receipt_requires_every_function_in_the_exact_order():
    obj, retail = split_fixture()
    f = frame_data.retained(obj, retail, 0x120000)
    funcs = tuple(batch.Symbol("leaf"+str(i), pc, size, ".text", "/x.o", "STT_FUNC", False)
                  for i, (pc, size, _) in enumerate(f.entries))
    pieces = tuple(batch.Piece(".text", s.address, s.size, "/x.o", ".text."+s.name) for s in funcs)
    unit = batch.SectionedUnit("x.cc", "/x.o", "", ".text", 0x120000, sum(s.size for s in funcs),
                               0, 0, funcs, (), (), text_sections=pieces, discarded=((".data", f.size),),
                               retained_frame=f)
    unit.validate()
    from kl2lib import batch_validate
    assert batch_validate.omitted_symbols([unit], set(), {}) == {f.name: (0, "STT_OBJECT")}
    with pytest.raises(ValueError):
        batch_validate.omitted_symbols([unit], {f.name}, {})
    for bad in (replace(unit, discarded=()), replace(unit, discarded=((".data", f.size+4),)),
                replace(unit, retained_frame=replace(f, entries=f.entries[::-1])),
                replace(unit, retained_frame=replace(f, members=((".data.foo", 0x140010, 8),))),
                replace(unit, retained_frame=None)):
        with pytest.raises(ValueError):
            bad.validate()
