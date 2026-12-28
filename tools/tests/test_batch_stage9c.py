"""Synthetic Stage 9C qualification, independent of game files and checker inputs."""
import hashlib
from dataclasses import replace

import pytest

from kl2lib import batch, binary, progress
from test_batch import BASE, DATA, TEXT, VAR
from test_ownership import RET, elf, words


def unit(name, start, address):
    part = batch.Piece(".data", address, 4, f"/{name}.o", ".data")
    return batch.Unit(name+".c", part.obj, "sha", ".text", start, 8, 0, 0, (), (), (), (part,))


@pytest.mark.parametrize("target", [BASE+8, DATA.addr+4])
def test_unrelocated_word_rejects_storage_owner_and_rechecks_retained(target):
    # The optional table points at a *different*, required TU.
    table = unit("table", BASE, DATA.addr)
    core = unit("core", BASE+8, DATA.addr+4)
    export = batch.Symbol("run", BASE+8, 8, ".text", core.obj, "STT_FUNC", False)
    core = replace(core, symbols=(export, replace(VAR, obj=core.obj)))
    data = words(target, 0)
    layout = [DATA._replace(size=8)]

    def derive(units):
        refs = {}
        entries = batch.stored_entries(data, layout, units)
        batch.incoming(b"", data, layout, units, refs, [])
        return entries, refs

    with pytest.raises(batch.UnprovenReference, match="unrelocated") as failure:
        derive([table, core])
    assert failure.value.source == "table.c"
    expected = ([(DATA.addr, BASE+8, "run")], {}) if target == BASE+8 else ([], {DATA.addr: ("var", 2, 0)})
    assert derive([core]) == expected
    proven = replace(table, relocations=((DATA.addr, 2, "dest", target),))
    assert derive([proven, core]) == ([], {})


@pytest.mark.parametrize("name,section,address", [
    ("own", ".data", DATA.addr), ("metadata", ".reginfo", 0x331878)])
def test_unplaceable_import_identifies_its_consumer(name, section, address):
    imported = replace(VAR, name=name, section=section, address=address)
    consumer = replace(unit("consumer", BASE, DATA.addr), imports=(imported,))
    with pytest.raises(batch.UnprovenReference, match=name) as failure:
        batch.plan([consumer], [TEXT, DATA])
    assert failure.value.source == "consumer.c"


def test_qualification_keeps_the_c_core_and_rechecks_the_graph():
    import stage9c

    rows = [dict(rank=r, source=f"unit{i}.c") for i, r in enumerate([0]*3 + sorted(stage9c.CORE) + [101])]
    calls = []

    def derive(sources):
        calls.append(len(sources))
        if "unit101.c" in sources:
            raise batch.UnprovenReference("unit101.c", "unrelocated table")
        return sources

    accepted, excluded = stage9c.qualify(rows, lambda r: r["source"], derive)
    assert calls == [102, 101] and len(accepted) == 101 and excluded == {"unit101.c": "unrelocated table"}
    rows[0]["source"], rows[-1]["source"] = rows[-1]["source"], rows[0]["source"]
    with pytest.raises(batch.UnprovenReference):
        stage9c.qualify(rows, lambda r: r["source"], derive)


def test_qualification_does_not_drop_c_for_cpp():
    import stage9c

    rows = [dict(rank=r, source=f"unit{i}.c") for i, r in enumerate([0]*3 + sorted(stage9c.CORE) + [101])]
    rows.append(dict(rank=218, source="new.cc"))

    def derive(sources):
        if "new.cc" in sources:
            raise batch.UnprovenReference("unit101.c", "conflict with C++")
        return sources

    with pytest.raises(batch.UnprovenReference):
        stage9c.qualify(rows, lambda r: r["source"], derive)


def cpp(tmp_path, *, marker="__gnu_compiled_cplusplus", extension=".cc", extra=(), sections=()):
    source = "src/box" + extension
    code = words(0x0c000000, 0, RET, 0)
    symbols = [("gcc2_compiled.", 0, 0, 0, 1), (marker, 0, 0, 0, 1),
               ("run__3Boxi", 0, 16, 18, 1), ("call__3Boxi", 0, 0, 16, 0), *extra]
    obj = tmp_path / "box.o"
    blob = elf(code, symbols, [(".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
                               (".rel.text", 9, 0, words(0, 0x404), 3, 1, 4, 8), *sections])
    obj.write_bytes(blob)
    row = dict(source=source, object=str(obj), functions=[
        dict(symbol="run__3Boxi", address=hex(BASE), size=16, status="EXACT", inline_asm=False)])
    ledger = [progress.Entry(BASE, "run__3Boxi", source, 16),
              progress.Entry(BASE+16, "call__3Boxi", "src/other.cc", 8)]
    text = words(0x0c040004, 0, RET, 0, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, 24, text)],
                           [binary.Symbol("Box::run", BASE, True), binary.Symbol("Box::call", BASE+16, True)])
    return row, hashlib.sha256(blob).hexdigest(), ledger, retail


def test_cpp_preserves_raw_names_and_marker_pair(tmp_path):
    u = batch.provider(*cpp(tmp_path))
    assert [s.name for s in u.symbols] == ["gcc2_compiled.", "__gnu_compiled_cplusplus", "run__3Boxi"]
    assert u.imports == (batch.Symbol("call__3Boxi", BASE+16, 0, ".text", "retained.o", "STT_FUNC", False),)
    assert u.relocations == ((BASE, 4, "call__3Boxi", BASE+16),)


@pytest.mark.parametrize("marker,ext", [("__gnu_compiled_c", ".cc"), ("__gnu_compiled_cplusplus", ".c"),
                                         ("__gnu_compiled_cpp", ".cc"), ("__gnu_compiled_cplusplus", ".cpp")])
def test_exact_language_marker(tmp_path, marker, ext):
    row, pin, ledger, retail = cpp(tmp_path, marker=marker, extension=ext)
    # Supply raw map entries so a C input reaches the marker check too.
    retail = binary.Retail(retail.sections, [binary.Symbol(e.symbol, e.address, True) for e in ledger])
    with pytest.raises(ValueError, match="compiler markers|checker path"):
        batch.provider(row, pin, ledger, retail)


@pytest.mark.parametrize("fault", ["signature", "duplicate", "alias", "export", "map"])
def test_cpp_never_binds_by_readable_name_alone(tmp_path, fault):
    row, pin, ledger, retail = cpp(tmp_path)
    if fault == "signature":
        ledger[1] = replace(ledger[1], symbol="call__3Boxf")
    elif fault == "duplicate":
        ledger.append(replace(ledger[1], address=BASE, source="src/duplicate.cc"))
    elif fault == "alias":
        retail.at[BASE+16].append(binary.Symbol("alias", BASE+16, True))
    elif fault == "export":
        ledger.append(replace(ledger[0], address=BASE+16, source="src/duplicate.cc"))
    else:
        retail.by_name["Box::call"].append(binary.Symbol("Box::call", BASE, True))
    with pytest.raises(ValueError, match="ambiguous|missing|retail mismatch"):
        batch.provider(row, pin, ledger, retail)


@pytest.mark.parametrize("index,info,reason", [(0xfff2, 17, "SHN_COMMON"), (0xff03, 17, "SCOMMON"),
                                                (1, 32, "STB_WEAK")])
def test_cpp_rejects_unsupported_symbols(tmp_path, index, info, reason):
    with pytest.raises(ValueError, match=reason):
        batch.provider(*cpp(tmp_path, extra=[("other", 0, 4, info, index)]))


def test_cpp_rejects_unproven_constructor_section(tmp_path):
    with pytest.raises(ValueError, match="orphan.*ctors"):
        batch.provider(*cpp(tmp_path, sections=[(".ctors", 1, 3, bytes(4), 0, 0, 4, 0)]))


@pytest.mark.parametrize("name", ["_vt$3Box", "_3Box$member", "run__3Boxi", "__3Box", "f__H1Z3Box_PX01_v"])
def test_raw_identifiers(name):
    assert batch.identifier(name) == name


@pytest.mark.parametrize("bad", ["a$b", "_vt$4Box", "_vt$3Box;X", "_3Box$m\n", "_3Box$m'", '_3Box$m"',
                                  "_3Box$m t", "_3Box$μ", "_3Box$m$t", "$31", "_gp", "base_text", "L00100008",
                                  "gcc2_compiled.", "__gnu_compiled_cplusplus", "__gnu_compiled_c"])
def test_reject_syntax_and_reserved_names(bad):
    with pytest.raises(ValueError, match="unsafe"):
        batch.identifier(bad)


def test_vtable_requires_an_exact_read_only_extent():
    sections = [binary.Section(".text", BASE, 8, words(RET, 0)),
                binary.Section(".rodata", DATA.addr, 16, bytes(16))]
    retail = binary.Retail(sections, [binary.Symbol("_vt$3Box", DATA.addr, False, 16)])
    assert batch.binding(retail, "_vt$3Box", 16, cpp_ledger=[]).size == 16
    for declaration in (0, 12, 20):
        with pytest.raises(ValueError, match="vtable extent"):
            batch.binding(retail, "_vt$3Box", declaration, cpp_ledger=[])
    sections[1].name = ".data"
    with pytest.raises(ValueError, match="vtable extent"):
        batch.binding(retail, "_vt$3Box", 16, cpp_ledger=[])


def test_cpp_vtable_reference_must_stay_in_the_table(tmp_path):
    obj = tmp_path / "item.o"
    code = words(0x3c020000, 0x24420010, RET, 0)
    symbols = [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_cplusplus", 0, 0, 0, 1),
               ("item", 0, 16, 18, 1), ("_vt$3Box", 0, 16, 16, 0)]
    blob = elf(code, symbols, [(".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
                               (".rel.text", 9, 0, words(0, 0x405, 4, 0x406), 3, 1, 4, 8)])
    obj.write_bytes(blob)
    row = dict(source="src/item.cc", object=str(obj), functions=[
        dict(symbol="item", address=hex(BASE), size=16, status="EXACT", inline_asm=False)])
    ledger = [progress.Entry(BASE, "item", "src/item.cc", 16)]
    retail = binary.Retail([binary.Section(".text", BASE, 24, words(0x3c020030, 0x24420010, RET, 0, RET, 0)),
                            binary.Section(".rodata", DATA.addr, 32, bytes(32))],
                           [binary.Symbol("item", BASE, True), binary.Symbol("end", BASE+16, True),
                            binary.Symbol("_vt$3Box", DATA.addr, False, 16)])
    with pytest.raises(ValueError, match="vtable addend"):
        batch.provider(row, hashlib.sha256(blob).hexdigest(), ledger, retail)


@pytest.mark.parametrize("map_label,ledger_key", [
    ("call__3Boxf", "call__3Boxi"), ("Other::call", "call__3Boxi"), ("call__3Boxi", "call__3Boxf")])
def test_cpp_data_pointer_import_agrees_with_map_and_ledger(tmp_path, map_label, ledger_key):
    # No instruction uses the table. The checker alone cannot prove its REL.
    source = "src/box.cc"
    table = [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_cplusplus", 0, 0, 0, 1),
             ("run__3Boxi", 0, 8, 18, 1), ("call__3Boxi", 0, 0, 16, 0), ("ptr", 0, 4, 17, 4)]
    blob = elf(words(RET, 0), table, [(".data", 1, 3, words(0), 0, 0, 4, 0),
                                     (".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
                                     (".rel.data", 9, 0, words(0, 0x402), 3, 4, 4, 8)])
    obj = tmp_path / "box.o"
    obj.write_bytes(blob)
    row = dict(source=source, object=str(obj), functions=[
        dict(symbol="run__3Boxi", address=hex(BASE), size=8, status="EXACT", inline_asm=False)])

    def provider(label, key):
        ledger = [progress.Entry(BASE, "run__3Boxi", source, 8), progress.Entry(BASE+8, key, "src/other.cc", 8)]
        retail = binary.Retail([binary.Section(".text", BASE, 16, words(RET, 0, RET, 0)),
                                binary.Section(".data", DATA.addr, 4, words(BASE+8))],
                               [binary.Symbol("Box::run", BASE, True), binary.Symbol(label, BASE+8, True),
                                binary.Symbol("ptr", DATA.addr, False, 4)])
        return batch.provider(row, hashlib.sha256(blob).hexdigest(), ledger, retail)

    assert provider("Box::call", "call__3Boxi").relocations == ((DATA.addr, 2, "call__3Boxi", BASE+8),)
    with pytest.raises(ValueError, match="mapping for call__3Boxi"):
        provider(map_label, ledger_key)


@pytest.mark.parametrize("name", ["ENTRY", "ASSERT", "SIZEOF_HEADERS", "sizeof_headers", "MAX", "ADDR", "org"])
def test_gold_script_keyword_cannot_be_a_symbol(name):
    with pytest.raises(ValueError, match="reserved symbol"):
        batch.script([DATA], batch.partition([DATA], []), [replace(VAR, name=name)])
