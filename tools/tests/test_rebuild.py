"""Offline ELF rebuild. Faults stay in private copies of the generated inputs."""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from kl2lib import binary, rebuild

ROOT = Path(__file__).resolve().parents[2]
ELF = ROOT / "game" / "SLUS_201.51"
SYMBOLS = ROOT / "tools" / "symbol_addrs_all.txt"
integration = pytest.mark.skipif(sys.platform != "linux" or not ELF.exists(),
                                 reason="needs Linux, retail and the pinned MIPS binutils")


def test_wrong_revision_rejected_before_parsing(tmp_path):
    bad = tmp_path / "bad"
    bad.write_bytes(b"not an ELF")
    with pytest.raises(binary.BinaryError, match="SHA-1"):
        rebuild.extract(bad, SYMBOLS, tmp_path / "split")
    assert not (tmp_path / "split").exists()


def test_clean_preserves_inputs_and_unknown_files(tmp_path):
    (tmp_path / "linked.elf").touch()
    (tmp_path / "notes").touch()
    rebuild.clean(tmp_path)
    assert [p.name for p in tmp_path.iterdir()] == ["notes"]


@pytest.fixture(scope="module")
def split(tmp_path_factory):
    if not all(Path(tool).exists() for tool in rebuild.PINS):
        pytest.skip("needs binutils-mips-linux-gnu, see docs/toolchain.md")
    directory = tmp_path_factory.mktemp("split")
    rebuild.extract(ELF, SYMBOLS, directory)
    return directory


@integration
def test_diff_windows_argument():
    run = subprocess.run([sys.executable, "tools/kl2build.py", "diff", r"game\SLUS_201.51"],
                         cwd=ROOT, capture_output=True, text=True)
    assert run.returncode == 0, run.stderr
    assert "B PASS" in run.stdout


@integration
def test_link_and_rebuild(split, tmp_path, capsys):
    rebuild.build(split, tmp_path)
    image = (tmp_path / "SLUS_201.51").read_bytes()
    assert len(image) == 3208684
    assert hashlib.sha1(image).hexdigest() == "8c44fae1ded2a5b9a8a702ae9fdc5cc156210745"
    assert rebuild.validate(ELF, tmp_path) == 0
    assert (tmp_path / "linked.elf").read_bytes()[0x1000:0x2fd188] == ELF.read_bytes()[0x1000:0x2fd188]
    assert ".word" not in (split / "text.s").read_text()
    linked = tmp_path / "linked.elf"
    damaged = bytearray(linked.read_bytes())
    damaged[0] ^= 1
    linked.write_bytes(damaged)
    assert rebuild.validate(ELF, tmp_path) == 1
    damaged[0] ^= 1
    damaged[0x1008] ^= 1
    linked.write_bytes(damaged)
    assert rebuild.validate(ELF, tmp_path) == 1
    assert "linked.elf: code .text" in capsys.readouterr().out


@integration
def test_assembly_and_data_edits_reach_output(split, tmp_path, capsys):
    src = tmp_path / "src"
    shutil.copytree(split, src)
    asm = src / "text.s"
    original = asm.read_text()
    asm.write_text(original.replace("$2, 0x40", "$2, 0x41", 1))
    data = src / "data.bin"
    damaged = bytearray(data.read_bytes())
    damaged[3] ^= 1
    data.write_bytes(damaged)
    rebuild.build(src, tmp_path)
    assert rebuild.validate(ELF, tmp_path) == 1
    report = capsys.readouterr().out
    assert "code .text" in report and "0x1008" in report
    assert "data .data" in report and "0x232903" in report
    assert "A FAIL" in report and "B FAIL" in report


@integration
@pytest.mark.parametrize("offset,kind,level", [
    (0x30ec14 + 40 + 12, "layout .text", "A FAIL"),
    (0x30ec14 + 40 + 32, "alignment .text", "A FAIL"),
    (0x30ec14 + 11 * 40 + 20, "layout .bss", "A FAIL"),
    (0x30ec14 + 12 * 40 + 20, "layout .vubss", "A FAIL"),
    (8, "metadata ELF", "A PASS"),
    (0x1084, "relocation R_MIPS_26", "A FAIL"),
    (0x22ef14, "padding", "A FAIL"),
    (0x2fdad9, "opaque .DVP.overlay", "A PASS"),
    (0x30e501, "metadata .shstrtab", "A PASS"),
])
def test_diff(offset, kind, level, capsys):
    candidate = bytearray(ELF.read_bytes())
    candidate[offset] ^= 1
    assert rebuild.compare(ELF, candidate) == 1
    report = capsys.readouterr().out
    assert kind in report and level in report and "B FAIL" in report


@integration
def test_nonloaded_section_made_loadable(capsys):
    candidate = bytearray(ELF.read_bytes())
    candidate[0x30ec14 + 3 * 40 + 8] |= 2
    assert rebuild.compare(ELF, candidate) == 1
    assert "A FAIL" in capsys.readouterr().out


@integration
def test_bad_link_layout_cannot_be_repackaged(split, tmp_path):
    src = tmp_path / "src"
    shutil.copytree(split, src)
    script = src / "retail.ld"
    script.write_text(script.read_text().replace("0x331900", "0x331940"))
    with pytest.raises(rebuild.LayoutError, match=".data"):
        rebuild.build(src, tmp_path)
    assert not (tmp_path / "SLUS_201.51").exists()
