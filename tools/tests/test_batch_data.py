"""Synthetic Stage 9B inputs, independent of the checker cache and disc."""
import hashlib
from dataclasses import replace

import pytest

from kl2lib import batch, binary, progress
from test_batch import BASE, DATA, TEXT, VAR
from test_ownership import RET, elf, words


def test_import_size_consensus():
    zero = replace(VAR, size=0)
    for pair in ((VAR, zero), (zero, VAR), (VAR, zero, VAR)):
        assert batch.resolve([], [], pair) == (zero,)
    for invalid in (replace(VAR, address=0), replace(VAR, section=".bss"), replace(VAR, kind="STT_FUNC")):
        with pytest.raises(ValueError, match="inconsistent import"):
            batch.resolve([], [], [VAR, invalid])


def test_gp_replacement_only_touches_the_complete_expression():
    sec = DATA._replace(name=".sdata", size=128)
    sym = replace(VAR, name="flag", section=".sdata", obj="/flag.o")
    source = """.section .part.text,"ax"
.set noreorder
.set noat
.set nomacro
.globl L00100008
    lw $2,%gp_rel(base_sdata+0x4)($28) # %gp_rel(base_sdata+0x40)
"""
    layout = [TEXT._replace(size=4), sec]
    asm = batch.assembly(source, layout, batch.partition(layout, []), [sym], {BASE: "flag"})
    assert "lw $2,%gp_rel(flag)($28) # %gp_rel(base_sdata+0x40)" in asm


@pytest.mark.parametrize("name", [".lit4", ".sbss", ".rodata", ".data", ".sdata", ".bss"])
def test_multicut_data_complement_and_overlap(name):
    nobits = name in (".sbss", ".bss")
    sec = DATA._replace(name=name, kind=8 if nobits else 1, size=24)
    cuts = [batch.Piece(name, sec.addr+i, 4, f"/obj{i}.o", name) for i in (4, 16)]
    pieces = batch.partition([sec], cuts)
    assert [p.size for p in pieces] == [4, 4, 8, 4, 4]
    text = batch.assembly("", [sec], pieces, [], {})
    assert text.count(".space" if nobits else ".incbin") == 3
    script = batch.script([sec], pieces, [])
    assert script.index(f'"/obj4.o"({name})') < script.index(f'"/obj16.o"({name})')
    with pytest.raises(ValueError, match="overlapping"):
        batch.partition([sec], [cuts[0], replace(cuts[1], start=sec.addr+6)])


def fixture(tmp_path, name, kind, flags, address, blob, code, final, rel, *, gp0=0, pointers=(),
            symbols=(), payload=None, align=4):
    # Section symbol 1 points to input section 4. Symbol 2 is .text.
    table = [("", 0, 0, 3, 4), ("", 0, 0, 3, 1), ("gcc2_compiled.", 0, 0, 0, 1),
             ("__gnu_compiled_c", 0, 0, 0, 1), *symbols, ("func", 0, len(code), 18, 1)]
    extra = [(name, kind, flags, blob, 0, 0, align, 0),
             (".reginfo", 0x70000006, 0, bytes(20)+words(gp0), 0, 0, 4, 1),
             (".rel.text", 9, 0, words(*rel), 3, 1, 4, 8)]
    if pointers:
        extra.append((".rel"+name, 9, 0, words(*pointers), 3, 4, 4, 8))
    data = elf(code, table, extra)
    obj = tmp_path / "unit.o"
    obj.write_bytes(data)
    entry = progress.Entry(BASE, "func", "src/unit.c", len(code))
    row = dict(source=entry.source, object=str(obj), functions=[
        dict(symbol="func", address=hex(BASE), size=len(code), status="EXACT", inline_asm=False)])
    retail = binary.Retail([binary.Section(".text", BASE, len(code)+8, final+bytes(8)),
                            binary.Section(name, address, len(blob), payload if payload is not None else blob)],
                           [binary.Symbol("func", BASE, True), binary.Symbol("end", BASE+len(code), True)])
    if name in (".bss", ".sbss"):
        retail.section(name).data = None
        retail.by_name["cell"] = [binary.Symbol("cell", address, False)]
    return batch.provider(row, hashlib.sha256(data).hexdigest(), [entry], retail)


@pytest.mark.parametrize("name,kind,rel,opcode", [
    (".lit4", 1, 0x108, 0xc7800000), (".sbss", 8, 0x107, 0x8f820000),
    (".sdata", 1, 0x107, 0x8f820000)])
def test_local_gp0(tmp_path, name, kind, rel, opcode):
    blob = bytes(4) if kind == 8 else words(0x40000000)
    u = fixture(tmp_path, name, kind, 0x10000003, 0x3fc070, blob,
                words(opcode | 0xc000, RET, 0), words(opcode | 0xe000, RET, 0), (0, rel),
                gp0=0x4000, symbols=[("cell", 0, 0, 0, 4)] if kind == 8 else [])
    assert u.gp0 == 0x4000 and u.data == (batch.Piece(name, 0x3fc070, 4, u.obj, name),)
    assert u.relocations == ((BASE, rel & 255, name, 0x3fc070),)


@pytest.mark.parametrize("name,flags", [(".data", 3), (".rodata", 2)])
def test_owned_jump_table(tmp_path, name, flags):
    unit = fixture(tmp_path, name, 1, flags, 0x308000, words(8, 0),
                   words(0x3c020000, 0x24420000, RET, 0), words(0x3c020031, 0x24428000, RET, 0),
                   (0, 0x105, 4, 0x106), pointers=(0, 0x202, 4, 0x202), payload=words(BASE+8, BASE))
    assert unit.relocations[-2:] == ((0x308000, 2, ".text", BASE+8), (0x308004, 2, ".text", BASE))
    layout = [TEXT, DATA._replace(addr=0x308000, name=name, flags=flags)]
    _, pieces, _ = batch.plan([unit], layout)
    assert [(p.section, p.size) for p in pieces if p.obj == unit.obj] == [(".text", 16), (name, 8)]


@pytest.mark.parametrize("name,flags", [(".bss", 3), (".sbss", 0x10000003)])
def test_forbid_stored_reservations(tmp_path, name, flags):
    with pytest.raises(ValueError, match="section type"):
        fixture(tmp_path, name, 1, flags, 0x300000, bytes(4), words(RET, 0), words(RET, 0), ())


def test_inconsistent_data_bases_and_alignment(tmp_path):
    with pytest.raises(ValueError, match="incompatible|retail mismatch"):
        fixture(tmp_path, ".sdata", 1, 0x10000003, 0x3fc070, words(1, 1),
                words(0x8f82c000, 0x8f83c000, RET, 0), words(0x8f82e000, 0x8f83e004, RET, 0),
                (0, 0x107, 4, 0x107), gp0=0x4000)
    with pytest.raises(ValueError, match="align"):
        fixture(tmp_path, ".lit4", 1, 0x10000003, 0x3fc074, words(1),
                words(0xc780c000, RET, 0), words(0xc780e004, RET, 0), (0, 0x108), gp0=0x4000, align=8)


def test_retained_references_require_an_unambiguous_export():
    # LUI/addiu and stored pointer to offset 4, GP access at offset zero.
    code = words(0x3c020040, 0x2442c074, 0x8f82e000, 0)
    small = DATA._replace(name=".sdata", addr=0x3fc070, offset=4, size=8, flags=0x10000003)
    table = DATA._replace(size=4)
    layout = [TEXT._replace(size=len(code)), table, small]
    dest = replace(VAR, section=".sdata", address=small.addr, obj="/unit.o", size=8)
    part = batch.Piece(".sdata", small.addr, 8, dest.obj, ".sdata")
    unit = batch.Unit("unit.c", dest.obj, "sha", ".text", BASE+32, 8, 0, 0, (dest,), (), (), (part,))
    refs, edges = {}, []
    batch.incoming(code, words(0x3fc074), layout, [unit], refs, edges)
    assert refs == {BASE: ("var", 5, 4), BASE+4: ("var", 6, 4), BASE+8: "var",
                    table.addr: ("var", 2, 4)}
    source = """.section .part.text,"ax"
.set noreorder
.set noat
.set nomacro
.globl L00100008
    lui $2, 0x40
    addiu $2, $2, -0x3f8c
    lw $2,%gp_rel(base_sdata+0x0)($28)
    nop
"""
    asm = batch.assembly(source, layout, batch.partition(layout, [part]), [dest], refs)
    assert "%hi(var+4)" in asm and "%lo(var+4)" in asm and "%gp_rel(var)" in asm
    assert ".4byte var+4" in asm and ".incbin" not in asm
    local = replace(unit, symbols=(replace(dest, local=True),))
    with pytest.raises(ValueError, match="ambiguous"):
        batch.incoming(code, words(0), layout, [local], {}, [])
    with pytest.raises(ValueError, match="ambiguous"):
        batch.incoming(words(0x3c020040, 0x10400001, 0, 0x2442c074), words(0), layout, [unit], {}, [])


def test_compiled_pointer_import_must_not_bypass_a_cut():
    # An addend on a retained address must not cross into a different owner's data.
    anchor = replace(VAR, name="before", address=DATA.addr, size=0)
    dest = replace(VAR, name="owned", obj="/b.o")
    a = batch.Unit("a.c", "/a.o", "sha", ".text", BASE, 8, 0, 0, (), (anchor,),
                   ((DATA.addr+8, 2, "before", DATA.addr+4),),
                   (batch.Piece(".data", DATA.addr+8, 4, "/a.o", ".data"),))
    b = batch.Unit("b.c", "/b.o", "sha", ".text", BASE+8, 8, 0, 0, (dest,), (), (),
                   (batch.Piece(".data", DATA.addr+4, 4, "/b.o", ".data"),))
    with pytest.raises(ValueError, match="target owner"):
        batch.plan([a, b], [TEXT, DATA])
    correct = replace(a, imports=(replace(dest, obj="retained.o"),),
                      relocations=((DATA.addr+8, 2, "owned", DATA.addr+4),))
    units, _, _ = batch.plan([correct, b], [TEXT, DATA])
    assert units[0].imports == (dest,)


def test_multiple_sections_in_one_provider_and_unreferenced_suffix(tmp_path):
    # One literal and an address table. The unreferenced word is outside
    # the checker-referenced prefix but still has to match as part of this TU.
    code = words(0xc780c000, RET, 0)
    table = [("", 0, 0, 3, 4), ("", 0, 0, 3, 1), ("gcc2_compiled.", 0, 0, 0, 1),
             ("__gnu_compiled_c", 0, 0, 0, 1), ("func", 0, 12, 18, 1),
             ("table", 0, 8, 17, 5), ("external", 0, 4, 16, 0)]
    row = dict(source="src/unit.c", object=str(tmp_path / "unit.o"), functions=[
        dict(symbol="func", address=hex(BASE), size=12, status="EXACT", inline_asm=False)])
    entry = progress.Entry(BASE, "func", row["source"], 12)
    retail = binary.Retail([binary.Section(".text", BASE, 20, words(0xc780e000, RET, 0, 0, 0)),
                            binary.Section(".lit4", 0x3fc070, 4, words(0x3f800000)),
                            binary.Section(".data", DATA.addr, 16, words(BASE, DATA.addr+12, 0, 0))],
                           [binary.Symbol("func", BASE, True), binary.Symbol("end", BASE+12, True),
                            binary.Symbol("table", DATA.addr, False, 8),
                            binary.Symbol("external", DATA.addr+12, False, 4)])

    def provider(addend):
        data = elf(code, table, [
            (".lit4", 1, 0x10000003, words(0x3f800000), 0, 0, 4, 0),
            (".data", 1, 3, words(0, addend), 0, 0, 4, 0),
            (".reginfo", 0x70000006, 0, bytes(20)+words(0x4000), 0, 0, 4, 1),
            (".rel.text", 9, 0, words(0, 0x108), 3, 1, 4, 8),
            (".rel.data", 9, 0, words(0, 0x202, 4, 0x702), 3, 5, 4, 8)])
        (tmp_path / "unit.o").write_bytes(data)
        return batch.provider(row, hashlib.sha256(data).hexdigest(), [entry], retail)

    unit = provider(0)
    assert [p.section for p in unit.data] == [".lit4", ".data"]
    layout = [TEXT, DATA, DATA._replace(name=".lit4", addr=0x3fc070, flags=0x10000003)]
    _, pieces, definitions = batch.plan([unit], layout)
    assert [p.section for p in pieces if p.obj == unit.obj] == [".text", ".data", ".lit4"]
    assert definitions[-1] == replace(VAR, name="external", address=DATA.addr+12)
    with pytest.raises(ValueError, match="relocation"):
        provider(1)
    retail.section(".data").data = words(BASE, DATA.addr+12, BASE, DATA.addr+12)
    with pytest.raises(ValueError, match="ambiguous unreferenced"):
        provider(0)


@pytest.mark.parametrize("code", [
    words(0x3c020040, 0x10800002, 0, 0x00a01021, 0x2442c074),  # branch skips clobber
    words(0x3c020040, 0x00401821, 0x2463c074),  # register copy
    words(0x3c020040, 0x00a6100a, 0x2442c074),  # conditional move need not kill $2
    words(0x6782e004),  # daddiu is not emitted as %gp_rel by Phase 3A
])
def test_ambiguous_incoming_data_is_not_left_as_a_constant(code):
    symbol = replace(VAR, obj="/u.o", section=".sdata", address=0x3fc070, size=8)
    part = batch.Piece(".sdata", symbol.address, 8, symbol.obj, ".sdata")
    unit = batch.Unit("u.c", symbol.obj, "sha", ".text", BASE+64, 8, 0, 0, (symbol,), (), (), (part,))
    with pytest.raises(ValueError, match="ambiguous|unsupported GP"):
        batch.incoming(code, b"", [], [unit], {}, [])


def test_hi_in_delay_slot_can_feed_the_immediate_fallthrough():
    # BEQ executes its LUI on both paths. Only the fallthrough reaches LWC1.
    code = words(0x10400003, 0x3c020039, 0xc4405b74, 0, RET, 0)
    assert list(batch.hilo(code, {0x395b74})) == [(BASE+4, BASE+8, 0x395b74, False)]


def test_qualification_rechecks_ownership_and_protects_required_ranks():
    import stage9b

    # Discarding a provider changes which pointers in its table are retained.
    code = words(0x3c020040, 0x00401821, 0x2463c074)
    data = words(BASE+0x104)
    symbol = replace(VAR, obj="/u.o", section=".sdata", address=0x3fc070, size=8)
    part = batch.Piece(".sdata", symbol.address, 8, symbol.obj, ".sdata")
    table = batch.Piece(".data", DATA.addr, 4, symbol.obj, ".data")
    a = batch.Unit("u.c", symbol.obj, "sha", ".text", BASE+64, 8, 0, 0, (symbol,), (),
                   ((DATA.addr, 2, ".text", BASE+0x104),), (part, table))
    b = batch.Unit("v.c", "/v.o", "sha", ".text", BASE+0x100, 8, 0, 0, (), (), ())
    layout = [DATA._replace(size=4)]

    def derive(units):
        batch.stored_entries(data, layout, units)
        batch.incoming(code, data, layout, units, {}, [])
        return [u.source for u in units]

    baseline = [replace(b, source=f"base{n}.c", start=BASE+0x200+8*n) for n in range(51)]
    rows = [dict(rank=n, source=u.source, unit=u) for n, u in zip([0]*3 + sorted(stage9b.FIRST), baseline)]
    rows.extend([dict(rank=46, source=a.source, unit=a), dict(rank=47, source=b.source, unit=b)])
    accepted, excluded = stage9b.qualify(rows, lambda row: row["unit"], derive)
    assert accepted == [u.source for u in baseline]
    assert "ambiguous HI/LO" in excluded["u.c"] and "stored interior" in excluded["v.c"]
    for rank in (0, 42, 43, 52):
        rows[-2]["rank"] = rank
        with pytest.raises(batch.UnprovenReference):
            stage9b.qualify(rows, lambda row: row["unit"], derive)


def test_unanchored_literal_or_reservation_in_an_otherwise_proven_section(tmp_path):
    with pytest.raises(ValueError, match="literal"):
        fixture(tmp_path, ".lit4", 1, 0x10000003, 0x3fc070, words(1, 1),
                words(0xc780c000, RET, 0), words(0xc780e000, RET, 0), (0, 0x108), gp0=0x4000)
    with pytest.raises(ValueError, match="reservation"):
        fixture(tmp_path, ".sbss", 8, 0x10000003, 0x3fc070, bytes(8),
                words(0x8f82c000, RET, 0), words(0x8f82e000, RET, 0), (0, 0x107), gp0=0x4000,
                symbols=[("cell", 0, 0, 0, 4), ("orphan", 4, 0, 0, 4)])
