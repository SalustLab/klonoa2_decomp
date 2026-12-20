"""Opt-in reader contract. All ELF inputs are synthetic. Run with KL2_TEST_GOLD."""
import os
import struct
import subprocess
from pathlib import Path

import pytest
from elftools.elf.elffile import ELFFile

from kl2lib import gold
from test_ownership import elf, words

SCRIPT = """ENTRY(left)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
  .text 0x200000 : { *(.text) } :image
  .data 0x201000 : { *(.data) } :image
  .debug_info 0 : { *(.debug_info) }
}
"""


def field(blob, section, offset, value):
    headers, = struct.unpack_from("<I", blob, 32)
    i = headers + section * 40 + offset
    return blob[:i] + words(value) + blob[i+4:]


def unit(right, order, *, duplicate=False, leak=False, rela=False):
    own, other = ("right", "left") if right else ("left", "right")
    local = ("inside", 4 if right else 8, 0, 0, 4 if right else 1)
    section = ("", 0, 0, 3, 4)
    entry = (own, 0, 24, 18, 1)
    peer = (other, 0, 24, 18, 1) if duplicate else (other, 0, 0, 16, 0)
    weak = ("choice", 0, 4, 17 if right else 33, 4)
    absent = ("inside" if leak else "absent", 0, 0, 16 if leak else 32, 0)
    syms = [local, section, entry, peer, weak, absent]
    if order == "interleaved":
        syms = [entry, local, peer, section, weak, absent]

    def rel(i, sym):
        info = (syms.index(sym)+1) << 8 | 2  # R_MIPS_32
        return words(i, info, 0) if rela else words(i, info)

    kind, prefix, size = (4, ".rela", 12) if rela else (9, ".rel", 8)
    refs = b"".join(rel(4*i, s) for i, s in enumerate((local, peer, section, weak, absent, entry)))
    blob = elf(bytes(24), syms, [
        (".data", 1, 3, words(1, 2), 0, 0, 4, 0),
        (prefix+".text", kind, 0, refs, 3, 1, 4, size),
        (".debug_info", 1, 0, words(0), 0, 0, 4, 0),
        (prefix+".debug_info", kind, 0, rel(0, local), 3, 6, 4, size),
    ])
    return blob if order == "valid" else field(blob, 3, 28, 1)


def link(tmp_path, first, second, *flags):
    ld = Path(os.environ["KL2_TEST_GOLD"]).absolute()
    a, b = tmp_path / "a.o", tmp_path / "b.o"
    a.write_bytes(first)
    b.write_bytes(second)
    (tmp_path / "link.ld").write_text(SCRIPT)
    with gold.authenticated(ld) as fd:
        r = subprocess.run([ld, "-m", "elf32ltsmip", "-EL", "--fatal-warnings", "-z", "max-page-size=4096",
                            *flags, "-T", "link.ld", "-o", "out", "a.o", "b.o"], cwd=tmp_path,
                           executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), env={"LC_ALL": "C"},
                           text=True, capture_output=True)
    assert a.read_bytes() == first and b.read_bytes() == second
    return r


@pytest.mark.parametrize("a,b", [
    ("valid", "valid"), ("late", "valid"), ("valid", "late"), ("late", "late"),
    ("interleaved", "valid"), ("late", "interleaved"), ("interleaved", "interleaved"),
])
@pytest.mark.parametrize("rela", [False, True])
def test_indices(tmp_path, a, b, rela):
    r = link(tmp_path, unit(False, a, rela=rela), unit(True, b, rela=rela), "--no-keep-files-mapped")
    assert (r.returncode, r.stdout, r.stderr) == (0, "", "")
    with (tmp_path / "out").open("rb") as stream:
        e = ELFFile(stream)
        assert e.num_segments() == 1 and e.get_segment(0)["p_type"] == "PT_LOAD"
        assert e.get_section_by_name(".text").data() == words(
            0x200008, 0x200018, 0x201000, 0x201008, 0, 0x200000,
            0x20100c, 0x200000, 0x201008, 0x201008, 0, 0x200018)
        assert e.get_section_by_name(".debug_info").data() == words(0x200008, 0x20100c)
        tab = e.get_section_by_name(".symtab")
        assert all((s["st_info"]["bind"] == "STB_LOCAL") == (i < tab["sh_info"])
                   for i, s in enumerate(tab.iter_symbols()))
        assert sorted((s["st_value"], e.get_section(s["st_shndx"]).name, s["st_info"]["bind"])
                      for s in tab.get_symbol_by_name("inside")) == [
            (0x200008, ".text", "STB_LOCAL"), (0x20100c, ".data", "STB_LOCAL")]


@pytest.mark.parametrize("duplicate", [True, False])
def test_resolution(tmp_path, duplicate):
    r = link(tmp_path, unit(False, "interleaved", duplicate=duplicate, leak=not duplicate),
             unit(True, "interleaved"))
    assert r.returncode == 1 and not (tmp_path / "out").exists()
    assert ("multiple definition of 'right'" if duplicate else "undefined reference to 'inside'") in r.stderr
    assert "invalid STB_LOCAL" not in r.stderr


@pytest.mark.parametrize("section,offset,value", [
    (3, 28, 0), (3, 28, 4), (3, 28, 8), (3, 36, 8), (3, 20, 111), (3, 24, 1),
    (5, 24, 2), (5, 28, 99), (5, 36, 4), (5, 20, 47), (5, 16, 56),
    (6, 4, 2), (6, 24, 3),
])
def test_bad_table(tmp_path, section, offset, value):
    blob = field(unit(False, "late"), section, offset, value)
    r = link(tmp_path, blob, unit(True, "valid"))
    assert r.returncode == 1 and "invalid MIPS" in r.stderr and not (tmp_path / "out").exists()


@pytest.mark.parametrize("section,offset,value", [
    (3, 0, 1), (3, 16, 0xffff), (3, 28, 0), (3, 28, 0x990000), (5, 4, 0x702), (7, 4, 0x702),
])
def test_bad_indices(tmp_path, section, offset, value):
    blob = unit(False, "late")
    headers, = struct.unpack_from("<I", blob, 32)
    pos, = struct.unpack_from("<I", blob, headers+40*section+16)
    blob = blob[:pos+offset] + words(value) + blob[pos+offset+4:]
    r = link(tmp_path, blob, unit(True, "valid"))
    assert r.returncode == 1 and "invalid MIPS" in r.stderr and not (tmp_path / "out").exists()


@pytest.mark.parametrize("rela", [False, True])
@pytest.mark.parametrize("offset", [23, 24])
def test_truncated_word(tmp_path, offset, rela):
    blob = unit(False, "interleaved", rela=rela)
    headers, = struct.unpack_from("<I", blob, 32)
    pos, = struct.unpack_from("<I", blob, headers+40*5+16)
    r = link(tmp_path, blob[:pos] + words(offset) + blob[pos+4:], unit(True, "valid", rela=rela))
    assert r.returncode == 1 and "invalid MIPS relocation" in r.stderr and not (tmp_path / "out").exists()


def test_empty_names_with_unnamed_section(tmp_path):
    obj = elf(words(0), [("", 0, 0, 3, 1)], [(".names", 3, 0, b"", 0, 0, 1, 0)])
    r = link(tmp_path, elf(words(0), [("left", 0, 4, 18, 1)]), field(obj, 3, 24, 4))
    assert (r.returncode, r.stdout, r.stderr) == (0, "", "")
