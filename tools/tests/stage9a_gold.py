"""Opt-in GAS and reader integration. Synthetic ELF32, no retail or checker cache."""
import os
import struct
import subprocess
from pathlib import Path

from elftools.elf.elffile import ELFFile

from kl2lib import batch, gold, mixed, rebuild
from stage7 import GAS
from test_ownership import RET, elf, words


def test_direct_link_and_omissions(tmp_path):
    linker = Path(os.environ["KL2_TEST_GOLD"]).absolute()
    mixed.pin(Path(rebuild.AS), rebuild.PINS[rebuild.AS])
    base = 0x100000
    layout = [rebuild.Section(".text", 1, 6, base, 0, 56, 0, 0, 8, 0)]
    cuts, definitions = [], []
    markers = [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_c", 0, 0, 0, 1)]
    for name, offset, target, body in [
        ("first", 16, "second", words(0x0c000000, 0, 0)),
        ("second", 40, "retained_fn", words(0x08000000, 0)),
    ]:
        path = tmp_path / (name + ".o")
        # Reproduce the short sh_info of both historical marker pairs.
        blob = elf(body, [*markers, (name, 0, len(body), 18, 1), (target, 0, 0, 16, 0)],
                   [(".rel.text", 9, 0, words(0, 0x404), 3, 1, 4, 8)])
        pos = struct.unpack_from("<I", blob, 32)[0] + 3*40 + 28
        path.write_bytes(blob[:pos] + words(1) + blob[pos+4:])
        cuts.append(batch.Piece(".text", base+offset, len(body), str(path), ".text"))
        definitions.append(batch.Symbol(name, base+offset, len(body), ".text", str(path), "STT_FUNC", False))
    definitions.append(batch.Symbol("retained_fn", base+48, 8, ".text", "retained.o", "STT_FUNC", False))
    pieces = batch.partition(layout, cuts)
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
    jr $31
    nop
L00100028:
    j L00100030
    nop
L00100030:
    jr $31
    nop
"""
    assembly = batch.assembly(source, layout, pieces, definitions, {base: "first", base+8: "second"})
    (tmp_path / "retained.s").write_text(assembly)
    (tmp_path / "mixed.ld").write_text(batch.script(layout, pieces, definitions))
    gas = subprocess.run(GAS, cwd=tmp_path, capture_output=True)
    assert (gas.returncode, gas.stdout, gas.stderr) == (0, b"", b"")
    with gold.authenticated(linker, reader=True) as fd:
        for omit in (None, *cuts):
            output = tmp_path / (Path(omit.obj).stem if omit else "linked")
            result = subprocess.run(
                [linker, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096", "--fatal-warnings",
                 "-T", "mixed.ld", "-o", output, "retained.o", *(c.obj for c in cuts if c != omit)],
                cwd=tmp_path, executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), capture_output=True)
            if omit:
                assert result.returncode == 1 and b"size .text" in result.stderr and not output.exists()
                continue
            assert (result.returncode, result.stdout, result.stderr) == (0, b"", b"")
            with output.open("rb") as stream:
                linked = ELFFile(stream)
                assert linked.num_segments() == 1 and linked.get_segment(0)["p_flags"] == 7
                assert linked.get_section_by_name(".text").data() == words(
                    0x0c040004, 0, 0x0804000a, 0, 0x0c04000a, 0, 0, 0, RET, 0, 0x0804000c, 0, RET, 0)
                table = linked.get_section_by_name(".symtab")
                assert [s["st_value"] for s in table.get_symbol_by_name("gcc2_compiled.")] == [base+16, base+40]
                assert table.get_symbol_by_name("retained_fn")[0]["st_shndx"] == linked.get_section_index(".text")


def test_retained_pointer_does_not_realign_input(tmp_path):
    # A four-byte aligned VA need not start at a multiple of four within
    # a retained fragment. GAS .word may silently insert padding.
    mixed.pin(Path(rebuild.AS), rebuild.PINS[rebuild.AS])
    sec = rebuild.Section(".data", 1, 3, 0x300002, 0, 6, 0, 0, 1, 0)
    dest = batch.Symbol("state", 0x400000, 4, ".bss", "/owner.o", "STT_OBJECT", False)
    source = batch.assembly("", [sec], batch.partition([sec], []), [dest], {0x300004: ("state", 2, 0)})
    split, work = tmp_path / "split", tmp_path / "work"
    split.mkdir()
    work.mkdir()
    (split / "data.bin").write_bytes(b"AB")
    (work / "retained.s").write_text(source)
    gas = subprocess.run(GAS, cwd=work, capture_output=True)
    assert (gas.returncode, gas.stdout, gas.stderr) == (0, b"", b"")
    with (work / "retained.o").open("rb") as stream:
        obj = ELFFile(stream)
        part = obj.get_section_by_name(".part.data.0")
        assert part["sh_addralign"] == 1 and part.data() == b"AB" + bytes(4)
        rel, = obj.get_section_by_name(".rel.part.data.0").iter_relocations()
        assert (rel["r_offset"], rel["r_info_type"]) == (2, 2)


def test_cpp_raw_symbols_and_markers(tmp_path):
    linker = Path(os.environ["KL2_TEST_GOLD"]).absolute()
    mixed.pin(Path(rebuild.AS), rebuild.PINS[rebuild.AS])
    obj = tmp_path / "box.o"
    raw = "run__3Boxi"
    names = ["_vt$3Box", "_3Box$member"]
    markers = ["gcc2_compiled.", "__gnu_compiled_cplusplus"]
    # Keep the short sh_info of the original g++ objects.
    blob = elf(words(RET, 0), [(m, 0, 0, 0, 1) for m in markers] + [(raw, 0, 8, 18, 1)])
    pos = struct.unpack_from("<I", blob, 32)[0] + 3*40 + 28
    obj.write_bytes(blob[:pos] + words(1) + blob[pos+4:])
    text = rebuild.Section(".text", 1, 6, 0x100000, 0, 24, 0, 0, 8, 0)
    data = rebuild.Section(".data", 1, 3, 0x200000, 0, 8, 0, 0, 4, 0)
    definitions = [batch.Symbol(raw, 0x100010, 8, ".text", str(obj), "STT_FUNC", False)]
    definitions.extend(batch.Symbol(n, 0x200000+4*i, 4, ".data", batch.RETAINED, "STT_OBJECT", False)
                       for i, n in enumerate(names))
    pieces = batch.partition([text, data], [batch.Piece(".text", 0x100010, 8, str(obj), ".text")])
    lines = ['.section .part.text.0,"ax"', '.set noreorder', '.globl L00100008',
             'nop', 'nop', 'L00100008:', 'jal ' + batch.identifier(raw), 'nop',
             '.section .part.data.0,"aw"']
    for i in (0, 1):
        lines.extend(batch.label(definitions[i+1]))
        lines.append(".4byte " + batch.expression(definitions[2-i], 0))
    (tmp_path / "retained.s").write_text("\n".join(lines) + "\n")
    (tmp_path / "mixed.ld").write_text(batch.script([text, data], pieces, definitions))
    gas = subprocess.run(GAS, cwd=tmp_path, capture_output=True)
    assert (gas.returncode, gas.stdout, gas.stderr) == (0, b"", b"")
    with gold.authenticated(linker, reader=True) as fd:
        result = subprocess.run(
            [linker, "-m", "elf32ltsmip", "-EL", "--fatal-warnings", "-T", "mixed.ld",
             "-Map=mixed.map", "-o", "linked", "retained.o", obj],
            cwd=tmp_path, executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), capture_output=True)
    assert (result.returncode, result.stdout, result.stderr) == (0, b"", b"")
    with (tmp_path / "linked").open("rb") as stream:
        linked = ELFFile(stream)
        assert linked.get_section_by_name(".text").data() == words(0, 0, 0x0c040004, 0, RET, 0)
        assert linked.get_section_by_name(".data").data() == words(0x200004, 0x200000)
        symbols = linked.get_section_by_name(".symtab")
        for name in markers + [raw]:
            assert [s["st_value"] for s in symbols.get_symbol_by_name(name)] == [0x100010]
        assert all(n in (tmp_path / "mixed.map").read_text().split() for n in [raw, *names])
