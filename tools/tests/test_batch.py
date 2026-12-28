"""Synthetic batch ownership and receipt checks. No game, compiler cache or linker."""
import hashlib
from dataclasses import replace

import pytest

from kl2lib import batch, binary, progress, rebuild
from test_ownership import RET, elf, words

BASE = 0x100000
TEXT = rebuild.Section(".text", 1, 6, BASE, 0, 56, 0, 0, 8, 0)
DATA = rebuild.Section(".data", 1, 3, 0x300000, 0, 16, 0, 0, 4, 0)
BSS = rebuild.Section(".sbss", 8, 0x10000003, 0x400000, 0, 16, 0, 0, 4, 0)
A = batch.Piece(".text", BASE+16, 12, "/a.o", ".text")
B = batch.Piece(".text", BASE+40, 8, "/b.o", ".text")
ALPHA = batch.Symbol("alpha", BASE+16, 12, ".text", "/a.o", "STT_FUNC", False)
BETA = batch.Symbol("beta", BASE+40, 8, ".text", "/b.o", "STT_FUNC", False)
VAR = batch.Symbol("var", DATA.addr+4, 4, ".data", "retained.o", "STT_OBJECT", False)


def test_multicut_and_inter_tu_call():
    pieces = batch.partition([TEXT], [A, B])
    assert [p.size for p in pieces] == [16, 12, 12, 8, 8]
    source = """.section .part.text,"ax"
.set noreorder
.set noat
.set nomacro
.globl L00100008
    jal L00100010
    nop
L00100008:
    j L00100028
    nop
L00100010:
    jal L00100028
    nop
    nop
    nop
L00100020:
    jr $31
    nop
L00100028:
    jr $31
    nop
    jr $31
    nop
"""
    text = batch.assembly(source, [TEXT], pieces, (ALPHA, BETA), {BASE: "alpha", BASE+8: "beta"})
    assert "    jal alpha\n" in text and text.count("beta") == 1
    assert "    j beta\n" in text and text.count("    nop\n") == 5
    assert ".globl L00100020" not in text and "L00100020:" in text
    assert "L00100010" not in text and "L00100028" not in text
    assert '.section .part.text.1,"ax"\n    nop\nL00100020:' in text
    script = batch.script([TEXT], pieces, (ALPHA, BETA))
    assert script.index('"/a.o"(.text)') < script.index('"/b.o"(.text)')
    assert "ASSERT(beta == 0x100028" in script and "ASSERT(SIZEOF(.text) == 0x38" in script
    with pytest.raises(ValueError, match="dangling"):
        batch.assembly(source, [TEXT], pieces, (ALPHA, BETA), {})


def test_section_backed_retained_data_and_nobits():
    name = replace(VAR, name="state", section=".sbss", address=BSS.addr+8)
    pieces = batch.partition([DATA, BSS], [])
    text = batch.assembly("", [DATA, BSS], pieces, (VAR, name), {})
    assert '.incbin "../split/data.bin",0,4\n.globl var\n.type var,@object\nvar:' in text
    assert '.incbin "../split/data.bin",4,12' in text
    assert '@nobits\n.space 8\n.globl state\n.type state,@object\nstate:' in text
    assert text.count(".space 8") == 2
    script = batch.script([DATA, BSS], pieces, (VAR, name))
    assert "ASSERT(state == 0x400008" in script and "state = 0x" not in script


@pytest.mark.parametrize("cuts", [[B, A], [A, A], [A, replace(B, start=BASE+24)],
                                  [A, replace(B, size=20)], [replace(A, size=0)]])
def test_bad_partition(cuts):
    with pytest.raises(ValueError):
        batch.partition([TEXT], cuts)


def test_no_retained_fallback_or_symbol_conflict():
    assert batch.resolve([A, B], [ALPHA, BETA], [replace(BETA, obj="retained.o", size=0)]) == ()
    for defs, imports in [([ALPHA, ALPHA], []), ([ALPHA], [replace(BETA, obj="retained.o")]),
                          ([ALPHA, BETA], [replace(BETA, address=BASE+44)])]:
        with pytest.raises(ValueError):
            batch.resolve([A, B], defs, imports)


@pytest.mark.parametrize("bad", ["x\n", "x; .space 4", "a.b", "base_text", "_gp", "L00100008"])
def test_symbol_injection_and_reserved_names(bad):
    with pytest.raises(ValueError):
        batch.script([TEXT], batch.partition([TEXT], [A]), [replace(ALPHA, name=bad)])


def example(tmp_path, *, extra=(), delta=0, code=None, source="src/test.c"):
    # The first function ends at +12. Its alignment NOP is inside the input.
    # The last ends at +28. The next NOP is outside the checker object.
    body = words(0x24020001, RET, 0, 0, 0x24020002, RET, 0)
    funcs = [("one", 0, 12, 0x12, 1), ("two", 16, 12, 2, 1)]
    markers = [(n, 0, 0, 0, 1) for n in ("gcc2_compiled.", "__gnu_compiled_c")]
    blob = elf(code or body, [*markers, funcs[1], funcs[0], *extra],
               [(".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1)])
    obj = tmp_path / "test.o"
    obj.write_bytes(blob)
    entries = [progress.Entry(BASE+16, "one", source, 12), progress.Entry(BASE+32+delta, "two", source, 12)]
    symbols = [binary.Symbol(e.symbol, e.address, True) for e in entries] + [binary.Symbol("end", BASE+48, True)]
    retail = binary.Retail([binary.Section(".text", BASE, 56, bytes(16)+body+bytes(12))], symbols)
    row = dict(source=source, object=str(obj), functions=[
        dict(symbol=e.symbol, address=hex(e.address), size=12, status="EXACT", inline_asm=False) for e in entries])
    return row, hashlib.sha256(blob).hexdigest(), entries, retail


def test_ledger_layout_and_local_function(tmp_path):
    unit = batch.provider(*example(tmp_path))
    assert (unit.start, unit.size, unit.internal_padding, unit.tail_span_padding) == (BASE+16, 28, 4, 4)
    assert [(s.name, s.local) for s in unit.symbols if s.kind == "STT_FUNC"] == [("two", True), ("one", False)]


@pytest.mark.parametrize("bad", ["EXACT?", True, 0, None])
def test_checker_must_be_exact_and_inline_asm_false(tmp_path, bad):
    row, *rest = example(tmp_path)
    row["functions"][0]["status" if isinstance(bad, str) else "inline_asm"] = bad
    with pytest.raises(ValueError, match="checker"):
        batch.provider(row, *rest)


@pytest.mark.parametrize("index", [0xff03, 0xfff1, 0xfff2])
def test_forbidden_providers(tmp_path, index):
    with pytest.raises(ValueError, match="forbidden"):
        batch.provider(*example(tmp_path, extra=[("standin", 0, 4, 0x11, index)]))


def test_wrong_base_and_internal_padding(tmp_path):
    with pytest.raises(ValueError, match="incompatible bases"):
        batch.provider(*example(tmp_path, delta=8))
    with pytest.raises(ValueError, match="padding"):
        batch.provider(*example(tmp_path, code=words(0x24020001, RET, 0, 1, 0x24020002, RET, 0)))


@pytest.mark.parametrize("fault", ["missing", "substitute", "symlink"])
def test_provider_authentication(tmp_path, fault):
    args = example(tmp_path)
    path = tmp_path / "test.o"
    path.rename(tmp_path / "copy.o")
    if fault == "substitute":
        path.write_bytes(b"substitute")
    elif fault == "symlink":
        path.symlink_to(tmp_path / "copy.o")
    with pytest.raises(ValueError, match="missing|redirected|SHA-256"):
        batch.provider(*args)


def test_input_without_noreorder_flag(tmp_path):
    row, _, *args = example(tmp_path)
    path = tmp_path / "test.o"
    data = path.read_bytes()
    data = data[:36] + words(0x20924000) + data[40:]
    path.write_bytes(data)
    assert batch.provider(row, hashlib.sha256(data).hexdigest(), *args).size == 28


def test_ordered_receipt_is_reconstructed_without_trusting_paths(tmp_path):
    import stage9a
    from kl2lib import mixed

    first, second, receipt = (tmp_path / name for name in ("one.o", "two.o", "before.sha256"))
    first.write_bytes(b"A")
    second.write_bytes(b"B")
    saved = mixed.snapshot([first, second])
    text = mixed.manifest(saved)
    receipt.write_text(text)
    stage9a.receipt(receipt, saved)
    for invalid in ("", text + text, text[:-1], text.replace("one.o", "old.o"),
                    mixed.manifest(mixed.snapshot([second, first]))):
        receipt.write_text(invalid)
        with pytest.raises(ValueError):
            stage9a.receipt(receipt, saved)
    receipt.write_text(text)
    second.write_bytes(b"X")
    with pytest.raises(ValueError):
        stage9a.receipt(receipt, saved)


def test_authenticate_report_before_following_paths(tmp_path):
    import stage9a
    report = tmp_path / "check.json"
    report.write_text('[{"object":"/wrong.o"}]')
    with pytest.raises(ValueError, match="SHA-256"):
        stage9a.inputs(report, 1)


def test_inter_tu_relocation_replaces_only_retained_callers():
    # The J at +0 is retained. The JAL at +16 already imports beta.
    phase = elf(words(0x0800000a, 0, RET, 0, 0x0c00000a, 0, 0, 0, RET, 0, RET, 0, RET, 0),
                [("", 0, 0, 3, 1)], [(".rel.part.text", 9, 64, words(0, 0x104, 16, 0x104),
                                       3, 1, 4, 8)], phase=True)
    code = words(0x0804000a, 0, RET, 0, 0x0c04000a, 0, 0, 0, RET, 0, RET, 0, RET, 0)
    a = batch.Unit("a.c", A.obj, "sha", ".text", A.start, A.size, 0, 4, (ALPHA,), (),
                   ((A.start, 4, "beta", B.start),))
    b = batch.Unit("b.c", B.obj, "sha", ".text", B.start, B.size, 0, 0, (BETA,), (), ())
    refs, edges = batch.transfers(code, phase, [a, b])
    assert refs == {BASE: "beta"}
    assert edges[2][:4] == ("0x100010", "jal", "0x100028", "beta")
    with pytest.raises(ValueError, match="ambiguous"):
        batch.transfers(code, phase, [a, replace(b, symbols=(replace(BETA, local=True),))])
    with pytest.raises(ValueError, match="inter-object"):
        batch.transfers(code, phase, [replace(a, relocations=((A.start, 4, "wrong", B.start),)), b])


def test_unproven_import_extent_is_not_claimed():
    retail = binary.Retail([binary.Section(".text", BASE, 16, bytes(16)),
                            binary.Section(".data", DATA.addr, 16, bytes(16))],
                           [binary.Symbol("var", DATA.addr+4, False, 4)])
    assert batch.binding(retail, "var", 4) == VAR
    assert batch.binding(retail, "var", 8) == replace(VAR, size=0)
    with pytest.raises(ValueError, match="missing"):
        batch.binding(retail, "other", 4)


def test_snapshot_refuses_changed_pin_and_path_substitution(tmp_path):
    import stage9a
    path = tmp_path / "file.i"
    path.write_bytes(b"approved")
    pins = {path: hashlib.sha256(b"approved").hexdigest()}
    path.write_bytes(b"replaced")
    with pytest.raises(ValueError, match="SHA-256"):
        stage9a.authenticated_snapshot(pins)
    path.write_bytes(b"approved")
    saved = stage9a.authenticated_snapshot(pins)
    path.rename(tmp_path / "real")
    path.symlink_to(tmp_path / "real")
    with pytest.raises(ValueError, match="redirected"):
        stage9a.authenticated_snapshot(pins)
    assert saved[path][0] == pins[path]


@pytest.mark.parametrize("address,low,high,linked_low,target", [
    (0x366450, 0x038c, 0x36, 0x67dc, 0x3667dc),
    (0x307ffc, 4, 0x31, 0x8000, 0x308000),  # carry into LUI
])
def test_hi_and_lo_report_same_effective_address(address, low, high, linked_low, target):
    from kl2lib import compare
    symbol = compare.ObjSymbol("GameGbl", None, 0, 0x650, "notype", False)
    body = compare.ObjSection(".text", words(0x3c020000, 0x8c420000 | low), 8,
                              [compare.Reloc(0, 5, symbol), compare.Reloc(4, 6, symbol)])
    obj = compare.ObjectFile({".text": body}, [symbol], 0)
    retail = binary.Retail([binary.Section(".text", BASE, 8, words(0x3c020000 | high, 0x8c420000 | linked_low)),
                            binary.Section(".data", address, 0x650, bytes(0x650))], [])
    game = replace(VAR, name="GameGbl", address=address, size=0x650)
    assert batch.sites(obj, [game], BASE, retail, [replace(ALPHA, address=BASE)]) == (
        (BASE, 5, "GameGbl", target), (BASE+4, 6, "GameGbl", target))


def test_manifest_identifies_actual_import_owner():
    a = batch.Unit("a.c", A.obj, "sha", ".text", A.start, A.size, 0, 4, (ALPHA,),
                   (replace(BETA, obj="retained.o", size=0),), ((A.start, 4, "beta", B.start),))
    b = batch.Unit("b.c", B.obj, "sha", ".text", B.start, B.size, 0, 0, (BETA,), (), ())
    units, _, definitions = batch.plan([b, a], [TEXT])
    assert units[0].imports == (BETA,)
    assert definitions == (ALPHA, BETA)


def test_pointer_table_must_name_an_entry():
    unit = batch.Unit("a.c", A.obj, "sha", ".text", A.start, A.size, 4, 4, (replace(ALPHA, size=8),), (), ())
    assert batch.stored_entries(words(A.start, 0, 0, 0), [DATA], [unit]) == [(DATA.addr, A.start, "alpha")]
    for bad in (A.start+4, A.start+8):
        with pytest.raises(ValueError, match="interior"):
            batch.stored_entries(words(bad, 0, 0, 0), [DATA], [unit])
