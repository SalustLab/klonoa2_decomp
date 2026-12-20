"""Opt-in regression for the qualified Gold reader. Synthetic ELF32 inputs only."""
import hashlib
import os
import struct
import subprocess
from pathlib import Path

import pytest
from elftools.elf.elffile import ELFFile

from kl2lib import gold
from test_ownership import elf, words


def fixture(data, late):
    markers = [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_c", 0, 0, 0, 1)]
    if data:
        blob = elf(b"", [*markers, ("seed", 0, 4, 17, 4)],
                   [(".sdata", 1, 0x10000003, words(17), 0, 0, 4, 0)], align=4)
    else:
        blob = elf(words(0x03e00008, 0x8f820000), [*markers, ("entry", 0, 8, 18, 1), ("seed", 0, 4, 16, 0)],
                   [(".rel.text", 9, 0, words(4, 0x407), 3, 1, 4, 8)])
    # Section 3 is the fixture's .symtab. Vary only sh_info, never the symbols.
    shoff, = struct.unpack_from("<I", blob, 32)
    pos = shoff + 3*40 + 28
    assert blob[pos:pos+4] == words(3)
    return blob[:pos] + words(1 if late else 3) + blob[pos+4:]


@pytest.mark.parametrize("late_code,late_data", [(False, False), (True, False), (False, True), (True, True)])
def test_late_local_collision(tmp_path, late_code, late_data):
    linker = Path(os.environ["KL2_TEST_GOLD"]).absolute()
    (tmp_path / "code.o").write_bytes(fixture(False, late_code))
    (tmp_path / "data.o").write_bytes(fixture(True, late_data))
    (tmp_path / "local.ver").write_text("{ local: gcc2_compiled.; __gnu_compiled_c; };\n")
    (tmp_path / "pair.ld").write_text("""ENTRY(entry)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
  _gp = 0x3fe070;
  .text 0x1227b0 : { *(.text) } :image
  .sdata 0x3fa804 : { *(.sdata) } :image
}
""")
    with gold.authenticated(linker) as fd:
        result = subprocess.run([linker, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096",
                                 "--fatal-warnings", "--version-script", "local.ver", "-T", "pair.ld",
                                 "-o", "pair.elf", "code.o", "data.o"], cwd=tmp_path, capture_output=True,
                                text=True, executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), env={"LC_ALL": "C"})
    path = tmp_path / "pair.elf"
    if late_code and late_data and hashlib.sha256(linker.read_bytes()).hexdigest() == gold.GOLD:
        assert result.returncode == 1 and not path.exists() and not result.stdout
        assert result.stderr.count("invalid STB_LOCAL symbol in external symbols") == 4
        assert result.stderr.count("multiple definition of 'gcc2_compiled.'") == 1
        assert result.stderr.count("multiple definition of '__gnu_compiled_c'") == 1
        return
    assert (result.returncode, result.stdout, result.stderr) == (0, "", "")
    with path.open("rb") as stream:
        image = ELFFile(stream)
        assert image.get_section_by_name(".text").data() == words(0x03e00008, 0x8f82c794)
        assert image.get_section_by_name(".sdata").data() == words(17)
        table = image.get_section_by_name(".symtab")
        for name in ("gcc2_compiled.", "__gnu_compiled_c"):
            assert sorted(s["st_value"] for s in table.get_symbol_by_name(name)
                          if s["st_info"]["bind"] == "STB_LOCAL") == [0x1227b0, 0x1227b8]
