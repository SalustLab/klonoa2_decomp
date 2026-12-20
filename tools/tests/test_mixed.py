"""Synthetic stage 3 checks. No retail, checker cache or external linker."""
import hashlib
import json
import subprocess
import struct
import sys
from pathlib import Path

import pytest

import kl2build
from kl2lib import binary, gold, mixed, ownership, rebuild
from test_ownership import BODY, FUNCS, LEFT, RIGHT, elf, sample, words

BASE = 0x100000
PRE = words(0x0C040004, 0) + LEFT
TEXT = PRE + BODY + RIGHT
REC = {
    "va": ["0x100010", "0x100028"], "file": ["0x48", "0x60"],
    "symbols": [None, [1, "one"], [2, "two"]],
    "expected_functions": [[1, "0x100010", "0x100020"], [2, "0x100020", "0x100028"]],
    "sections": [None, [1, ".text", "SHT_PROGBITS", 6, 8]],
    "incoming": [["0x100000", "0x100010", 1, "0x0", "0x10"]],
    "neighbors": [["before", "0x100008", "0x100010"], ["after", "0x100028", "0x100030"]],
    "control": [["0x100010", "branch", "0x100018", "0x100014"],
                ["0x100018", "return", None, "0x10001c"], ["0x100020", "return", None, "0x100024"]],
}
HEAD = '.section .part.text,"ax"\n.set noreorder\n.set noat\n.set nomacro\n.globl L00100008\n'
DROP = 'L00100010:\n    beq $4,$0,L00100018\n    nop\nL00100018:\n    jr $31\n    nop\nL00100020:\n    jr $31\n    addiu $2,$0,1\n'
PREFIX = '    jal L00100010\n    nop\nL00100008:\n    beq $4,$5,L00100028\n    nop\n'
SUFFIX = 'L00100028:\n    bne $4,$5,L00100008\n    nop\n'
ASM = HEAD + PREFIX + DROP + SUFFIX


def test_whole_cut_preserves_both_directions():
    assert mixed.cut(ASM, REC) == (HEAD.replace(".part.text", ".pre") +
                                  PREFIX.replace("L00100010", "one") + '.section .post,"ax"\n' + SUFFIX)


@pytest.mark.parametrize("bad", [
    ASM.replace("L00100010:", "L00100014:"), ASM.replace("L00100018:", ""),
    ASM.replace("    jal L00100010", "    jal L00100018"),
    ASM.replace("    jal", "    j"), ASM.replace("L00100028:", "    nop\nL00100028:"),
    ASM.replace("    jal L00100010", "    jal L00100020"), ASM.replace("L00100008:", ""),
])
def test_reject_wrong_edge_or_label(bad):
    with pytest.raises(ValueError):
        mixed.cut(bad, REC)


PROVIDER = Path("/checker/drawof.o")
SECTION = rebuild.Section(".text", 1, 6, BASE, 56, 48, 0, 0, 8, 0)
LAYOUT = [SECTION, rebuild.Section(".data", 1, 3, 0x100040, 120, 8, 0, 0, 8, 0)]
MAP = """Discarded input sections

 .text 0x0 0x0 retained.o
 .data 0x0 0x0 retained.o
 .bss 0x0 0x0 retained.o
 .pdr 0x0 0x0 retained.o
 .data 0x0 0x0 /checker/drawof.o
 .bss 0x0 0x0 /checker/drawof.o
 .text 0x0 0x0 ../control/data.o
 .data 0x0 0x0 ../control/data.o
 .bss 0x0 0x0 ../control/data.o
 .pdr 0x0 0x0 ../control/data.o

Memory map

.text 0x00100000 0x30
 .pre 0x00100000 0x10 retained.o
                0x00100008 L00100008
 .text 0x00100010 0x18 /checker/drawof.o
                0x00100010 one
                0x00100020 two
 .post 0x00100028 0x8 retained.o
.data 0x100040 0x8
 .part.data 0x100040 0x8 ../control/data.o
.note.gnu.gold-version
                0x00000000 0x1c
 ** note header 0x00000000 0x10
 ** fill 0x00000010 0x9
 ** zero fill 0x00000019 0x3
.symtab 0x00000000 0x30
 ** symtab 0x00000000 0x30
.strtab 0x00000000 0x10
 ** string table 0x00000000 0x10
.shstrtab 0x00000000 0x40
 ** string table 0x00000000 0x40
"""
ROW = " .text 0x00100010 0x18 /checker/drawof.o\n"
LABELS = {"L00100008", "L00100028"}
OTHER = [("L00100028", 0x100028, 0, 0, 1), ("L00100008", 0x100008, 0, 0x10, 1),
         ("base_text", 0x100000, 0, 0x10, 1), ("_gp", 0x3fe070, 0, 0x10, 0xfff1)]
SYMS = [("one", 0x100010, 16, 0x12, 1), ("two", 0x100020, 8, 0x12, 1)]


def test_positive_contribution():
    mixed.check_map(MAP, PROVIDER, LAYOUT, REC)
    mixed.check_provider(elf(TEXT, OTHER + SYMS, executable=True), TEXT, BODY, REC, LABELS)


@pytest.mark.parametrize("bad", [
    MAP.replace(ROW, ""), MAP.replace(ROW, ROW * 2), MAP.replace("0x18 /", "0x14 /"),
    MAP.replace("0x10 retained", "0x14 retained"), MAP.replace("0x10 retained", "0xc retained"),
    MAP.replace("0x00100010 0x18", "0x00100014 0x18"), MAP.replace("0x30", "0x34"),
    MAP.replace(ROW, " ** fill 0x00100010 0x4\n" + ROW), MAP.replace("/checker/", "/other/"),
    MAP.replace("0x00100010 one", "0x00100020 one"), MAP.replace(" one", " wrong"),
    MAP + " .part.text 0x00100000 0x30 text.o\n", MAP + ".orphan 0x100030 0x04\n",
    MAP.replace("Memory map", ROW+"Memory map"),
])
def test_reject_map_faults(bad):
    with pytest.raises(ValueError):
        mixed.check_map(bad, PROVIDER, LAYOUT, REC)


def test_discard_even_when_bytes_and_symbols_match():
    mixed.check_provider(elf(TEXT, OTHER + SYMS, executable=True), TEXT, BODY, REC, LABELS)
    bad = MAP.replace(ROW, ROW.replace(str(PROVIDER), "fallback.o"))
    bad = bad.replace("Memory map", " .text 0x0 0x18 /checker/drawof.o\n\nMemory map")
    with pytest.raises(ValueError, match="discard"):
        mixed.check_map(bad, PROVIDER, LAYOUT, REC)


def test_missing_object_and_load_only(tmp_path):
    with pytest.raises(FileNotFoundError):
        mixed.pin(tmp_path / "absent.o", "0"*64)
    with pytest.raises(ValueError):
        mixed.check_map(MAP.replace(ROW, "LOAD /checker/drawof.o\n"), PROVIDER, LAYOUT, REC)


def test_wrong_alignment():
    with pytest.raises(ValueError, match="align"):
        mixed.check_map(MAP, PROVIDER, LAYOUT, dict(REC, sections=[None, [1, ".text", "", 6, 32]]))


@pytest.mark.parametrize("symbols", [
    SYMS[:1], SYMS + SYMS, SYMS + [("alias", 0x100010, 0, 0x10, 1)],
    [("one", 0x100010, 16, 0x12, 0xfff1), SYMS[1]], [("one", 0x100010, 16, 0x12, 2), SYMS[1]],
    [("one", 0x100010, 8, 0x12, 1), SYMS[1]], [("one", 0x100014, 16, 0x12, 1), SYMS[1]],
    [("one", 0x100010, 16, 0x10, 1), SYMS[1]], [("one", 0x100010, 16, 2, 1), SYMS[1]],
    SYMS + [("unresolved", 0, 0, 0x10, 0)],
])
def test_reject_wrong_symbol(symbols):
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, OTHER + symbols, executable=True), TEXT, BODY, REC, LABELS)


@pytest.mark.parametrize("offset", [0, 4, 8, 15, 16, 20, 39, 40, 47])
def test_reject_changed_call_slot_body_or_neighbor(offset):
    faulty = bytearray(TEXT)
    faulty[offset] ^= 1
    with pytest.raises(ValueError):
        mixed.check_provider(elf(faulty, OTHER + SYMS, executable=True), TEXT, BODY, REC, LABELS)


def test_wrong_input_body():
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, OTHER + SYMS, executable=True), TEXT, bytes(24), REC, LABELS)


def test_raw_contract():
    header = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01", 2, 8, 1, 0x100008,
                         52, 0x2fd190, 0x20924001, 52, 32, 1, 40, 3, 2)
    ph = words(1, 4096, BASE, BASE, 0x2fc188, 0x565a44, 7, 4096)
    raw = (header + ph).ljust(0x2fd188, b"\0") + b"\0.text\0\0" + bytes(40)
    raw += words(1, 1, 6, BASE, 4096, 48, 0, 0, 8, 0) + words(0, 3, 0, 0, 0x2fd188, 8, 0, 0, 1, 0)
    mixed.check_raw(raw, raw, raw)
    for pos in (18, 24, 36, 44, 56, 68, 72, 128, 4096, 0x2fd187, 0x2fd1d8):
        faulty = bytearray(raw)
        faulty[pos] ^= 1
        with pytest.raises(rebuild.LayoutError):
            mixed.check_raw(faulty, raw, raw)
        with pytest.raises(rebuild.LayoutError):
            mixed.check_raw(raw, raw, faulty)
    # Extra all-zero PT_NULL. The only byte that changes is e_phnum.
    with pytest.raises(rebuild.LayoutError, match="e_phnum=2"):
        mixed.check_raw(raw[:44] + b"\x02" + raw[45:], raw, raw)


@pytest.mark.parametrize("name", ["gold", "drawof.o", "drawof.json"])
def test_identity_before_use(tmp_path, name):
    path = tmp_path / name
    path.write_bytes(b"stale")
    with pytest.raises(ValueError, match="SHA-256"):
        mixed.pin(path, hashlib.sha256(b"approved").hexdigest())


def test_explicit_and_isolated(tmp_path, capsys):
    with pytest.raises(SystemExit):
        kl2build.main(["--help"])
    assert "stage3" in capsys.readouterr().out
    old = tmp_path / "local/phase3a/build"
    old.mkdir(parents=True)
    with pytest.raises(ValueError):
        mixed.new_run(tmp_path, old / "new")
    assert not list(old.iterdir())
    dest = tmp_path / "local/phase3b-research/stage3.test/run"
    dest.parent.mkdir(parents=True)
    mixed.new_run(tmp_path, dest)
    with pytest.raises(FileExistsError):
        mixed.new_run(tmp_path, dest)


def retained(name="one", dest=0, kind=10, site=8, sec=0, extra=()):
    syms = [("L00100028", dest, 0, 0, 5), ("L00100008", 8, 0, 16, 4),
            (name, 0, 0, 16, sec), ("two", 0, 0, 16, 0)]
    return elf(b"", syms, [
        (".pre", 1, 6, words(0x0c000000, 0, 0x1085ffff, 0), 0, 0, 1, 0),
        (".post", 1, 6, words(0x1485ffff, 0), 0, 0, 1, 0),
        (".rel.pre", 9, 64, words(0, 0x304, site, 0x100+kind), 3, 4, 4, 8),
        (".rel.post", 9, 64, words(0, 0x20a), 3, 5, 4, 8), *extra])


CROSS = PRE[:8] + words(0x10850007, 0) + BODY + words(0x1485fff7, 0)


def test_relocations_cross_both_cuts():
    mixed.check_retained(retained(), CROSS, REC, [])


@pytest.mark.parametrize("kw", [
    dict(name="alias"), dict(dest=4), dict(kind=4), dict(site=4), dict(sec=4),
    dict(extra=[(".old", 1, 6, BODY, 0, 0, 1, 0)]),
    dict(extra=[(".rel.extra", 9, 64, words(0, 0x304), 3, 4, 4, 8)]),
])
def test_reject_unexpected_relocation_or_provider(kw):
    with pytest.raises(ValueError):
        mixed.check_retained(retained(**kw), CROSS, REC, [])


def test_reject_injected_selector():
    with pytest.raises(ValueError):
        mixed.script([SECTION], Path("/tmp/*.o"), REC)


@pytest.mark.parametrize("invalid", [
    MAP.replace(" .bss 0x0 0x0 ../control/data.o", ""),
    MAP.replace("Memory map", " .bss 0x0 0x0 ../control/data.o\nMemory map"),
    MAP.replace("0x100040 0x8 ../control", "0x100044 0x4 ../control"),
    MAP.replace("** symtab 0x00000000 0x30", "** symtab 0x00000000 0x20"),
    MAP.replace("** fill 0x00000010 0x9", "** fill 0x00000010 0xa"),
    MAP.replace("Discarded input sections", ""), MAP.replace(" .text 0x0 0x0 retained.o", ""),
    MAP.replace(" .text 0x0 0x0 retained.o", " .mdebug 0x0 0x100 retained.o"),
    MAP+"\n.strtab 0x0 0x4\n ** fill 0x100010 0x18\n",
])
def test_reject_incomplete_or_misleading_map(invalid):
    with pytest.raises(ValueError):
        mixed.check_map(invalid, PROVIDER, LAYOUT, REC)


@pytest.mark.parametrize("bad", [
    ("_gp", 0x3fe074, 0, 0x10, 0xfff1), ("alias", 0x123450, 0, 0x10, 0xfff1),
    ("L00100010", 0x100000, 0, 0x10, 1), ("L00100008", 0x10000c, 0, 0x10, 1),
])
def test_reject_absolute_or_stale_label(bad):
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, OTHER + SYMS+[bad], executable=True), TEXT, BODY, REC, LABELS)


def test_missing_tool_is_not_a_fallback(tmp_path):
    parent = tmp_path / "local/phase3b-research/stage3.test"
    parent.mkdir(parents=True)
    with pytest.raises(FileNotFoundError):
        mixed.run(tmp_path, tmp_path / "absent", tmp_path / "check.json", parent / "one")
    assert not (tmp_path / "local/phase3a").exists()
    assert not (parent / "one/mixed/mixed.elf").exists()


def test_linker_diagnostic_even_with_zero_status(tmp_path):
    import sys

    with pytest.raises(rebuild.LayoutError):
        mixed.execute(tmp_path, "probe", [sys.executable, "-c", "import sys; print('warning', file=sys.stderr)"])
    assert (tmp_path / "probe.log").read_text().strip() == "warning"


@pytest.mark.parametrize("fake", [
    ".strtab 0x00100010 0x18 /checker/drawof.o\n",
    ".strtab 0x00000000 0x20\n ** fill 0x000ffffc 0x20\n",
    ".note.gnu.gold-version 0x00000000 0x1c\n ** fill 0x0 0x1c\n",
])
def test_metadata_cannot_hide_a_contribution(fake):
    with pytest.raises(ValueError):
        mixed.check_map(MAP + fake, PROVIDER, LAYOUT, REC)


@pytest.mark.parametrize("bad", [
    ("_gp", 0x100008, 0, 0x10, 1), ("base_sdata", 0x100008, 0, 0x10, 1),
    ("other", 0x123450, 0, 0x10, 255), ("base_text", 0x100008, 0, 0x10, 1),
])
def test_reject_bad_base_or_section(bad):
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, OTHER + SYMS+[bad], executable=True), TEXT, BODY, REC, LABELS)


def test_reject_unplanned_debug_section():
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, OTHER + SYMS, [(".old", 1, 0, BODY, 0, 0, 1, 0)], executable=True),
                             TEXT, BODY, REC, LABELS)


def test_missing_gp_and_assembly_label():
    with pytest.raises(ValueError):
        mixed.check_provider(elf(TEXT, SYMS, executable=True), TEXT, BODY, REC, LABELS)


def test_unexpected_map_symbol():
    with pytest.raises(ValueError):
        mixed.check_map(MAP.replace(ROW, " 0x100000 alias\n" + ROW), PROVIDER, LAYOUT, REC)


def tiny_link():
    """The sample TU in an executable with the normal raw header and a sparse load."""
    names = b"\0.text\0.note.gnu.gold-version\0.symtab\0.strtab\0.shstrtab\0"
    strings = bytearray(b"\0")
    table = bytearray(16)
    for name, value, size, info, sec in OTHER + SYMS:
        table.extend(struct.pack("<IIIBBH", len(strings), value, size, info, 0, sec))
        strings.extend(name.encode() + b"\0")
    raw = bytearray(0x2fd188)
    raw[52:84] = rebuild.LOAD
    raw[4096:4144] = TEXT
    headers = bytes(40) + words(1, 1, 6, BASE, 4096, 48, 0, 0, 8, 0)
    mapping = MAP[:MAP.index("\n.data")] + MAP[MAP.index("\n.note"):]
    for name, kind, data, link, info, stride in [
        (".note.gnu.gold-version", 7, bytes(28), 0, 0, 0), (".symtab", 2, table, 4, 2, 16),
        (".strtab", 3, strings, 0, 0, 0), (".shstrtab", 3, names, 0, 0, 0),
    ]:
        headers += words(names.index(name.encode()), kind, 0, 0, len(raw), len(data), link, info, 1, stride)
        raw.extend(data)
    raw[:52] = rebuild.EH.pack(b"\x7fELF\x01\x01\x01", 2, 8, 1, BASE+8, 52, len(raw),
                               0x20924001, 52, 32, 1, 40, 6, 5)
    mapping = mapping[:mapping.index(".symtab")]
    for name, payload in ((".symtab", table), (".strtab", strings), (".shstrtab", names)):
        label = "symtab" if name == ".symtab" else "string table"
        mapping += f"{name} 0x00000000 {len(payload):#x} ** {label} 0x00000000 {len(payload):#x}\n"
    return raw + headers, mapping


@pytest.fixture
def stage3(tmp_path, monkeypatch):
    """Supply synthetic retail, checker and tool outputs. Run the real CLI and validators."""
    raw, mapping = tiny_link()
    data = sample()
    layout = [rebuild.Section("", *([0]*9)), SECTION._replace(offset=4096),
              rebuild.Section(".shstrtab", 3, 0, 0, rebuild.END, 33, 0, 0, 1, 0)]
    retail = rebuild.package(tmp_path, raw, layout)
    parent = tmp_path / "local/phase3b-research/stage3.test"
    parent.mkdir(parents=True)
    root = parent / "run"
    for name in ("tools/kl2lib", "game"):
        (tmp_path / name).mkdir(parents=True)
    tools = tmp_path / "tools"
    (tmp_path / "game/SLUS_201.51").write_bytes(retail)
    monkeypatch.setattr(binary, "RETAIL_SHA1", hashlib.sha1(retail).hexdigest())
    monkeypatch.setattr(kl2build, "REPO", tmp_path)
    monkeypatch.setattr(sys, "prefix", str(tmp_path / "venv"))
    monkeypatch.setenv("KL2_CACHE", str(tmp_path))
    for name in ("kl2.py", "kl2lib/toolchain.py", "kl2lib/binary.py", "kl2lib/compare.py", "kl2lib/progress.py"):
        (tools / name).touch()
    (tools / "matched.tsv").write_text("address\tsymbol\tsource\tsize\n" + "".join(
        f"{e.address:#x}\t{e.symbol}\t{e.source}\t{e.size}\n" for e in data["ledger"]))
    (tools / "symbol_addrs_all.txt").write_text("".join(
        f"{e.symbol} = {e.address:#x}; // type:func\n" for e in data["ledger"]))
    obj = tmp_path / "test.o"
    obj.write_bytes(data["obj"])
    for ext in (".s", ".i"):
        obj.with_suffix(ext).touch()
    monkeypatch.setattr(ownership, "SOURCE", data["source"])
    record = tools / "drawof.json"
    record.write_text(json.dumps(ownership.derive(**dict(data, image=retail))))
    check = tmp_path / "check.json"
    functions = [dict(symbol=e.symbol, address=hex(e.address), size=e.size, status="EXACT", inline_asm=False)
                 for e in data["ledger"][1:3]]
    check.write_text(json.dumps([dict(source=data["source"], object=str(obj), functions=functions)]))
    monkeypatch.setattr(mixed, "RECORD", mixed.digest(record))
    monkeypatch.setattr(mixed, "CHECK", mixed.digest(check))
    monkeypatch.setattr(mixed, "INPUTS", hashlib.sha256(mixed.checker_inputs(tmp_path, obj).encode()).hexdigest())
    linker = tmp_path / "ld.gold"
    linker.write_bytes(b"fixture")
    linker.chmod(0o700)
    monkeypatch.setattr(gold, "GOLD", mixed.digest(linker))
    monkeypatch.setattr(rebuild, "PINS", {})
    assembly = elf(b"", [("one", 0, 0, 16, 0), ("two", 0, 0, 16, 0)], [
        (".pre", 1, 6, words(0x0c000000, 0) + LEFT, 0, 0, 1, 0),
        (".post", 1, 6, RIGHT, 0, 0, 1, 0),
        (".rel.pre", 9, 64, words(0, 0x104), 3, 4, 4, 8),
        (".rel.post", 9, 64, b"", 3, 5, 4, 8)])
    calls = []

    def tool(args, cwd, **kwargs):
        calls.append(list(map(str, args)))
        if args[0] == rebuild.AS:
            output = cwd / args[-2]
            output.write_bytes({"text.o": data["phase"], "data.o": b"data", "retained.o": assembly}[output.name])
        elif args[0] == rebuild.LD:
            (cwd / "link.map").write_bytes(b"BFD")
            (cwd / "linked.elf").write_bytes(raw)
        else:
            assert args[0] == linker
            (cwd / "mixed.map").write_text(mapping.replace(str(PROVIDER), str(obj)))
            (cwd / "mixed.elf").write_bytes(raw)
        return subprocess.CompletedProcess(args, 0, b"", b"")

    monkeypatch.setattr(subprocess, "run", tool)
    return root, calls, ["stage3", "--gold", str(linker), "--check", str(check), "--out", str(root)]


@pytest.mark.parametrize("option,name", [
    ("--check", "check\ncopy.json"), ("--check", "check.json\n#extra"),
    ("--check", "a\vb"), ("--check", "a\fb"), ("--check", "a\x1cb"),
    ("--gold", "a\x1db"), ("--out", "a\x1eb"), ("--out", "a\u2029b"),
    ("--check", "report\r"), ("--gold", "ld\u2028gold"), ("--out", "run\r\ncopy"),
])
def test_stage3_manifest_rejects_multiline_paths(stage3, option, name, capsys):
    _, calls, args = stage3
    index = args.index(option) + 1
    original = Path(args[index])
    path = original.with_name(name)
    if option != "--out":
        path.write_bytes(original.read_bytes())
        path.chmod(0o700)
    args[index] = str(path)
    root = Path(args[-1])
    assert kl2build.main(args) == 1
    error = capsys.readouterr().err
    assert "invalid manifest path" in error and repr(name)[1:-1] in error
    assert not (root / "after.sha256").exists()
    assert not any(cmd[0] == args[2] for cmd in calls)


def test_stage3_manifest_rejects_multiline_checker_key(stage3, tmp_path, capsys):
    root, _, args = stage3
    (tmp_path / "include").mkdir()
    (tmp_path / "include/bad\x85name.h").touch()
    assert kl2build.main(args) == 1
    assert "invalid manifest path" in capsys.readouterr().err
    assert not (root / "checker.sha256").exists()
    assert not (root / "after.sha256").exists()


def test_stage3_manifest_preserves_paths(stage3):
    root, _, args = stage3
    report = Path(args[4]).with_name("check  #é\tcopy.json")
    report.write_bytes(Path(args[4]).read_bytes())
    args[4] = str(report)
    assert kl2build.main(args) == 0
    inputs = (root / "before.sha256").read_bytes().splitlines()
    assert inputs[4] == hashlib.sha256(report.read_bytes()).hexdigest().encode() + b"  " + bytes(report)
    assert inputs[6][66:] == args[2].encode()
    outputs = (root / "after.sha256").read_bytes().splitlines()
    assert [row[66:] for row in outputs] == [
        bytes(root / "mixed" / name) for name in ("mixed.map", "mixed.elf", "gold.log", "commands.jsonl", "edges.tsv")]


def test_stage3_manifest_rejects_multiline_product_directory(tmp_path):
    work = tmp_path / "bad\noutput"
    work.mkdir()
    for name in ("mixed.elf", "mixed.map", "commands.jsonl", "gold.log"):
        (work / name).touch()
    with pytest.raises(ValueError, match="invalid manifest path"):
        with mixed.products(work) as saved:
            saved[work / "edges.tsv"] = mixed.write_edges(work, [])
    assert not (tmp_path / "after.sha256").exists()


@pytest.mark.parametrize("fault", [
    "ok", "missing", "changed", "map", "log", "other-map", "identical-map", "extra", "symlink",
    "truncate", "argument", "exit", "duplicate", "replace-log", "late-package", "reverse", "interrupt",
])
def test_stage3_evidence(stage3, fault, monkeypatch, capsys):
    root, calls, args = stage3
    package = root / "control/SLUS_201.51"
    mapping = root / "control/link.map"
    log = root / "mixed/commands.jsonl"
    after = root / "after.sha256"
    injected = []
    check = mixed.check_retained
    raw = mixed.check_raw
    target = log

    def at_raw(*args):
        raw(*args)
        assert (root / "before.sha256").exists() and not after.exists()
        if fault == "late-package":
            package.unlink()
        elif fault == "reverse":
            rows = log.read_bytes().splitlines(keepends=True)
            assert len(rows) == 2
            log.write_bytes(rows[1] + rows[0])
        elif fault == "interrupt":
            raise KeyboardInterrupt

    monkeypatch.setattr(mixed, "check_raw", at_raw)

    def at_assembly(*args):
        nonlocal target
        assert not (root / "before.sha256").exists() and not after.exists()
        assert json.loads(log.read_bytes()) == {"argv": calls[-1], "exit": 0}
        assert calls[-1][0] == rebuild.AS and mapping.read_bytes() == b"BFD"
        assert package.read_bytes() == (root.parents[3] / "game/SLUS_201.51").read_bytes()
        if fault in ("missing", "changed", "late-package"):
            target = package
        elif fault in ("map", "other-map", "identical-map", "symlink"):
            target = mapping
        if fault == "missing":
            package.unlink()
        elif fault == "changed":
            content = package.read_bytes()
            package.write_bytes(content[:4096] + b"\xff" + content[4097:])
        elif fault == "map":
            mapping.unlink()
        elif fault == "log":
            log.unlink()
        elif fault in ("other-map", "identical-map", "replace-log"):
            old = root.parent / "old"
            old.write_bytes(b"old" if fault == "other-map" else target.read_bytes())
            old.replace(target)
        elif fault == "extra":
            target = mapping.with_name("extra")
            target.touch()
        elif fault == "symlink":
            old = mapping.rename(root.parent / "saved")
            mapping.symlink_to(old)
        elif fault == "truncate":
            log.write_bytes(b"")
        elif fault == "duplicate":
            log.write_bytes(log.read_bytes() * 2)
        elif fault in ("argument", "exit"):
            row = json.loads(log.read_bytes())
            if fault == "argument":
                row["argv"][-1] = "replaced.s"
            else:
                row["exit"] = 1
            log.write_text(json.dumps(row) + "\n")
        injected.append(fault)
        return check(*args)

    monkeypatch.setattr(mixed, "check_retained", at_assembly)
    if fault == "interrupt":
        with pytest.raises(KeyboardInterrupt):
            kl2build.main(args)
        assert injected == [fault] and not after.exists()
        with pytest.raises(FileExistsError):
            kl2build.main(args)
        assert not after.exists()
        return
    status = kl2build.main(args)
    out, err = capsys.readouterr()
    assert injected == [fault] and "A PASS" in out and "B PASS" in out
    if fault == "ok":
        assert status == 0 and not err and after.is_file()
        assert [json.loads(row) for row in log.read_bytes().splitlines()] == [
            {"argv": cmd, "exit": 0} for cmd in calls[-2:]]
        prior = after.read_bytes()
        with pytest.raises(FileExistsError):
            kl2build.main(args)
        assert after.read_bytes() == prior
    else:
        assert (status, after.exists()) == (1, False), (out, err)
        assert "kl2build: stage 3:" in err and str(target) in err


@pytest.mark.parametrize("when", ["promote", "validate", "gold", "publish"])
def test_stage3_evidence_between_checks(stage3, when, monkeypatch, capsys):
    root, calls, args = stage3
    target = root / ("mixed/commands.jsonl" if when == "gold" else "control/link.map")
    injected = []

    def inject():
        assert not injected and target.is_file()
        if when == "gold":
            assert json.loads(target.read_bytes()) == {"argv": calls[-2], "exit": 0}
            target.unlink()
        else:
            assert target.read_bytes() == b"BFD"
            target.write_bytes(b"old")
        injected.append(when)

    if when == "promote":
        replace = Path.replace

        def promote(path, dest):
            if dest == target:
                assert path.read_bytes() == b"BFD"
                path.write_bytes(b"old")
                injected.append(when)
            return replace(path, dest)

        monkeypatch.setattr(Path, "replace", promote)
    elif when == "validate":
        compare = rebuild.compare

        def validate(*args):
            inject()
            return compare(*args)

        monkeypatch.setattr(rebuild, "compare", validate)
    elif when == "gold":
        run = subprocess.run

        def link(*args, **kwargs):
            result = run(*args, **kwargs)
            if (root / "mixed/mixed.elf").exists():
                inject()
            return result

        monkeypatch.setattr(subprocess, "run", link)
    else:
        open_file = Path.open

        def publish(path, *args, **kwargs):
            stream = open_file(path, *args, **kwargs)
            if path == root / "after.tmp" and "x" in stream.mode:
                inject()
            return stream

        monkeypatch.setattr(Path, "open", publish)
    assert kl2build.main(args) == 1
    assert injected == [when] and str(target) in capsys.readouterr().err
    assert not (root / "after.sha256").exists()


@pytest.mark.parametrize("fault", ["sibling", "occupied", "package-link", "late-map", "late-extra"])
def test_stage3_evidence_during_inventory(stage3, fault, monkeypatch, capsys):
    root, _, args = stage3
    control = root / "control"
    unrelated = root.parent / "unrelated"
    unrelated.write_bytes(b"safe")
    injected = []
    read = Path.read_bytes

    def observe_read(path):
        if not injected:
            if fault in ("late-map", "late-extra"):
                if path.parent == root / "mixed" and (root / "after.tmp").exists():
                    (control / ("link.map" if fault == "late-map" else "extra")).write_bytes(b"old")
                    injected.append(fault)
            elif path.name == "linked.elf" and path.parent.parent == control:
                if fault == "sibling":
                    (path.parent / "link.map").write_bytes(b"old")
                elif fault == "occupied":
                    (control / "link.map").symlink_to(unrelated)
                else:
                    (path.parent / "SLUS_201.51").symlink_to(unrelated)
                injected.append(fault)
        return read(path)

    monkeypatch.setattr(Path, "read_bytes", observe_read)
    status = kl2build.main(args)
    assert injected == [fault] and unrelated.read_bytes() == b"safe"
    assert status == 1 and not (root / "after.sha256").exists()
    assert {"package-link": "SLUS_201.51", "late-extra": "extra"}.get(fault, "link.map") in capsys.readouterr().err


def test_map_matches_authenticated_reader_scope():
    record = dict(REC, symbols=[*REC["symbols"], [3, "gcc2_compiled."]])
    legacy = MAP.replace(ROW, ROW + "                0x00100010 gcc2_compiled.\n")
    mixed.check_map(legacy, PROVIDER, LAYOUT, record)
    mixed.check_map(MAP, PROVIDER, LAYOUT, record, reader=True)
    for text, reader in ((legacy, True), (MAP, False)):
        with pytest.raises(ValueError, match="exports"):
            mixed.check_map(text, PROVIDER, LAYOUT, record, reader=reader)
