"""Compiler evidence for retained words resembling private BSS addresses."""
import hashlib
import io

import pytest
from elftools.elf.elffile import ELFFile

from kl2lib import batch, batch_validate, binary, hilo_proof, progress, scalars
from test_batch import BASE, DATA
from test_ownership import RET, elf, words


COPY = words(0x88e80003, 0x98e80000, 0xa8a80003, 0xb8a80000)
COLOURS = words(0xa02d, 0x27a80030, 0x26a70018, 0x3c01437f, 0x44810800, 0x202d, 0,
                0x143100, 0x142880, 0x41880, 0x661821, 0x1031821, 0x851021, 0xe21021, 0x90420000,
                0x44820000, 0x46800020, 0, 0, 0x46010003, 0x24840001, 0x28820004, 0x1440fff2,
                0xe4600000, 0x26940001, 0x2a820003, 0x1440ffec, 0x202d)


def trial(tmp_path, *, light=False, asm=None, rel=(0, 0x105, 4, 0x106), consumer=None,
          delta=0, repeat=False, alias=False, marked=False, owned=False, bad_pin=False,
          pointer=False, stale=False, size=40, exported=False, capture=True, validate=None,
          duplicate=False, interior=False, public=False, provider=False, wide=False):
    name = ".data" if light else ".sdata"
    data = words(1, 2, 3, 4, 5, 6)+b"abc\0"+bytes(12) if light else b"abc\0"+bytes(4)
    if duplicate:
        data += data
    label, reg = ("lamp", "$21") if light else ("$LC2", "$7")
    lines = ("\t.size\t lamp,40\nlamp:\n"+"".join(f"\t.word\t{i}\n" for i in range(1, 7)) +
             "".join(f"\t.byte\t{i}\n" for i in (97, 98, 99, *([0]*13)))) if light else (
                 '\t.align\t3\n$LC2:\n\t.ascii\t"abc\\000"\n')
    lines = "\t"+name+"\n"+lines+"\t.text\n"
    if duplicate:
        lines = lines.replace("\t.align", "$LC1:\n\t.word\t0x00636261\n\t.word\t0\n\t.align")
    lines += (f"\t.ent\tuse\nuse:\n\tlui\t$2,%hi({label}) # high\n"
              f"\taddiu\t{reg},$2,%lo({label})\n\t.end\tuse\n")
    listing = tmp_path / "use.s"
    listing.write_bytes((asm(lines) if asm else lines).encode())
    low = 0x24550000 if light else 0x24470000
    body = (consumer if consumer is not None else COLOURS if light else COPY) + words(RET, 0)
    raw = words(0x3c020000, low | delta)+body
    code = words(0x3c020031, low | 0x8000)+body
    if wide:
        data = b"one abc\0"
        listing.write_bytes(listing.read_bytes().replace(b'"abc', b'"one abc').replace(b"$2", b"$3"))
        raw = words(0x3c030000, 0x24670000)+body
        code = words(0x3c030031, 0x24678000)+body
    if duplicate:
        raw = words(0x3c020000, low)+COPY+words(0x91020000, 0x3c020000, low | 8)+body
        code = words(0x3c020031, low | 0x8000)+COPY+words(0x91020000, 0x3c020031, low | 0x8008)+body
        rel = (*rel, 28, 0x105, 32, 0x106)
    obj = tmp_path / "use.o"
    syms = [("", 0, 0, 3, 4)]
    if light:
        syms.append((label, 0, size, 1, 4))
    syms.append(("use", 0, len(code), 18, 1))
    parts = [(name, 1, 3, data, 0, 0, 8, 0), (".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
             (".rel.text", 9, 0, words(*rel), 3, 1, 4, 8)]
    if pointer:
        parts.append((".rel"+name, 9, 0, words(0, 0x102), 3, 4, 4, 8))
    obj.write_bytes(elf(raw, syms, parts))
    pins = {p: hashlib.sha256(p.read_bytes()).hexdigest() for p in (listing, obj)}
    if bad_pin:
        pins[listing] = "0"*64
    flags = [dict(symbol="use", address=hex(BASE), size=len(code), status="EXACT", inline_asm=marked)]
    row = dict(source="src/use.c", object=str(obj), asm=str(listing), functions=flags)
    ledger = [progress.Entry(BASE, "use", row["source"], len(code))]
    target = 0x636000
    slot = 0x308018 if light else 0x308000
    symbols = [binary.Symbol("use", BASE, True), binary.Symbol("points", target, False, 1024)]
    if alias:
        symbols.append(binary.Symbol("alias", slot, False, 4))
    if interior:
        symbols.append(binary.Symbol("other", target+4, False, 4))
    payload = data*2 if repeat else data
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(name, 0x308000, len(payload), payload),
                            binary.Section(".bss", target, 1024, None)], symbols)
    proof = hilo_proof.Callers([row], pins, ledger, retail)
    dest = batch.Symbol("points", target, 0, ".bss", "out.o", "STT_NOTYPE", not exported)
    if public:
        dest = batch.Symbol("points", target, 1024, ".bss", "out.o", "STT_OBJECT", False)
    cuts = [batch.Piece(".bss", target, 1024, "out.o", ".bss")]
    if owned:
        cuts.append(batch.Piece(name, slot, 4, "out.o", name))
    unit = batch.Unit("out.c", "out.o", "sha", ".text", BASE+512, 8, 0, 0, (dest,), (), (), tuple(cuts))
    evidence, refs = [], {}
    layout = [DATA._replace(name=name, addr=0x308000, size=len(data))]
    units = [unit]
    if provider:
        section = batch.Piece(name, slot, len(data), str(obj), name)
        units.append(batch.Unit(row["source"], str(obj), pins[obj], ".text", BASE, len(code), 0, 0,
                                (), (), ((BASE, 5, name, slot), (BASE+4, 6, name, slot)), (section,)))
    batch.incoming(code, data.replace(b"abc", b"bbc") if stale else data, layout, units, refs, [],
                   proof=proof, evidence=evidence if capture else None)
    if public:
        assert refs == {slot: ("points", 2, 0x261)}
        return evidence
    assert not refs
    if validate:
        part = batch.Piece(name, 0x308000, len(data), batch.RETAINED, name)
        retained = data if validate != "bytes" else data.replace(b"abc", b"bbc")
        linked = ELFFile(io.BytesIO(elf(code, [], [(name, 1, 3, retained, 0, 0, 8, 0)])))
        fields = {slot: (2, 1)} if validate == "redirect" else {}
        if validate == "metadata":
            evidence[0] = (*evidence[0][:-1], "wrong")
        if validate == "missing":
            evidence.clear()
        if validate == "extra":
            evidence.append((slot+4, *evidence[0][1:]))
        if validate == "duplicate":
            evidence *= 2
        if validate == "pin":
            listing.write_bytes(b"")
        batch_validate._data(linked, [part], data, {name: layout[0]}, cuts, {}, fields, {}, [],
                             definitions=[dest], proof=proof, literals=evidence)
    return evidence


@pytest.mark.parametrize("light,pc,kind", [(False, 0x308000, "ASCII copy"), (True, 0x308018, "light channels")])
def test_compiler_literals_need_pinned_directives_and_full_consumer(tmp_path, light, pc, kind):
    assert trial(tmp_path, light=light, validate="ok") == [(pc, 0x636261, kind, BASE, "src/use.c", "use")]


@pytest.mark.parametrize("fault", ["bytes", "redirect", "metadata", "missing", "pin", "duplicate", "extra"])
def test_retained_checker_replays_the_proof_and_requires_unchanged_bytes(tmp_path, fault):
    with pytest.raises(ValueError):
        trial(tmp_path, validate=fault)


def test_another_copy_does_not_change_the_immediate_consumer(tmp_path):
    assert trial(tmp_path, consumer=COPY+words(RET, 0)+COPY) == [
        (0x308000, 0x636261, "ASCII copy", BASE, "src/use.c", "use")]


def test_export_gets_a_real_relocation_even_with_a_literal_consumer(tmp_path):
    assert trial(tmp_path, public=True) == []


@pytest.mark.parametrize("fault", [
    dict(duplicate=True), dict(interior=True),
    dict(light=True, consumer=words(0x24030001, 0x24020001, 0x14620002, 0, 0x24150000)+COLOURS),
    dict(asm=lambda s: s.replace("ascii", "word")), dict(asm=lambda s: s.replace("abc", "xyz")),
    dict(asm=lambda s: s.replace("%hi($LC2)", "%hi($LC3)")), dict(bad_pin=True),
    dict(asm=lambda s: s.replace("\t.align\t3", "\t.section\t.rodata\n\t.align\t3")),
    dict(asm=lambda s: s.replace("\tlui", "#\tlui")), dict(asm=lambda s: s.replace("\taddiu", "#\taddiu")),
    dict(light=True, asm=lambda s: s.replace(".data", ".text")),
    dict(consumer=COPY[:-4]), dict(consumer=words(0)+COPY), dict(rel=(0, 0x105)), dict(delta=4), dict(repeat=True),
    dict(alias=True), dict(marked=True), dict(owned=True), dict(stale=True),
    dict(pointer=True), dict(exported=True), dict(capture=False),
    dict(light=True, size=36), dict(light=True, consumer=words(0x24150000)+COLOURS),
    dict(light=True, consumer=COLOURS.replace(words(0x90420000), words(0x8c420000))),
    dict(light=True, asm=lambda s: s.replace(".byte\t97", ".word\t97")),
])
def test_an_address_still_needs_a_reference_without_all_witnesses(tmp_path, fault):
    with pytest.raises(ValueError):
        trial(tmp_path, **fault)


def test_selected_preset_survives_only_distinct_vision_branches():
    # Switch on the low byte of a vision in group 2. Both subsequent
    # comparisons load the same field. The first branch supplies a LUI.
    division = words(0x3c020034, 0x8c440004, 0x248300ff, 0x2402ffff, 0x44102a, 0x82180b, 0x31a03)
    switch = division+words(0x24020002, 0x14620011, 0x3c020034, 0x308300ff, 0x2c620002, 0x1040000c,
                            0x3c020032, 0x24420000, 0x31880, 0x621821, 0x8c620000, 0x400008, 0,
                            0x3c020031, 0x10000003, 0x24558028, 0x3c020031, 0x24558000)
    test = division+words(0x24020004, 0x14620003, 0x3c020034, 0x24150000)
    last = division+words(0x24020007, 0x14620002, 0xa02d, 0x24150000)

    def survives(code, entry=BASE+92):
        retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                                binary.Section(".rodata", 0x320000, 8, words(entry, BASE+80))],
                               [binary.Symbol("GameGbl", 0x340000, False, 16)])
        return scalars.preset_path(retail, BASE+100, BASE+len(code), function=BASE)

    code = switch+test+last
    assert survives(code)
    assert not survives(code, BASE+84)
    assert not survives(code.replace(words(0x24020007), words(0x24020002)))
    assert not survives(switch+test.replace(words(0x14620003, 0x3c020034), words(0x14620003, 0))+last)
    assert not survives(switch+test+last.replace(words(0x8c440004), words(0x8c440008)))


def test_compiled_copy_requires_its_own_complete_object(tmp_path):
    assert trial(tmp_path, provider=True) == [
        (0x308000, 0x636261, "compiled ASCII copy", BASE, "src/use.c", "use", ".sdata")]
    for fault in (dict(alias=True), dict(interior=True), dict(consumer=COPY[:-4]), dict(stale=True),
                  dict(asm=lambda s: s.replace("ascii", "word")), dict(pointer=True), dict(marked=True)):
        with pytest.raises(ValueError):
            trial(tmp_path, provider=True, **fault)


def test_compiled_string_tail_needs_the_doubleword_copy(tmp_path):
    sequence = words(0x68e40007, 0x6ce40000, 0xb0440007, 0xb4440000)
    assert trial(tmp_path, provider=True, wide=True, consumer=sequence) == [
        (0x308004, 0x636261, "compiled ASCII doubleword", BASE, "src/use.c", "use", ".sdata")]
    for bad in (COPY, sequence[:-4], words(0)+sequence):
        with pytest.raises(ValueError):
            trial(tmp_path, provider=True, wide=True, consumer=bad)
