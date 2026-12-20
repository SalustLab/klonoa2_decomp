"""Opt-in integration tests with real linkers and synthetic inputs. See docs/toolchain.md."""
import hashlib
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

from kl2lib import gold, rebuild

FIXED = Path(os.environ["KL2_TEST_GOLD"]).absolute()
STOCK = Path(os.environ.get("KL2_TEST_STOCK_GOLD", "/usr/bin/mips-linux-gnu-ld.gold"))
TINY = ".set noreorder\n.text\nnop\nnop\n.globl start\nstart:\njr $31\nnop\n"
SCRIPT = """ENTRY(start)
PHDRS { image PT_LOAD FLAGS(7); }
SECTIONS {
  probe_headers = SIZEOF_HEADERS;
  /DISCARD/ : { *(.data .bss .reginfo .MIPS.abiflags .pdr .gnu.attributes) }
  .text 0x100000 : ALIGN(64) { tiny.o(.text) } :image
}
"""
ABI = [0x70000000, 0x70000003]
DYNAMIC = [6, 3, 1, 1, 0, 2, *ABI, 0x6474e552]


def test_cache_and_stock_refusal(tmp_path):
    cli = [sys.executable, str(Path(__file__).resolve().parents[1] / "kl2build.py")]
    assert hashlib.sha256(STOCK.read_bytes()).hexdigest() == (
        "d78fe0a14376e9f38e31f7e8554045f19a1496d42211938468670d503107bcaf")
    result = subprocess.run([*cli, "stage3", "--gold", STOCK, "--check", "unused", "--out", "unused"],
                            capture_output=True, text=True)
    assert result.returncode == 2 and "SHA-256" in result.stderr and "prepare-gold" in result.stderr
    tool = tmp_path / "ld.gold"
    shutil.copy(FIXED, tool)
    before = tool.stat().st_mtime_ns
    args = [*cli, "prepare-gold", "--out", tmp_path, "--archive", "unused"]
    if hashlib.sha256(tool.read_bytes()).hexdigest() == gold.READER:
        args.append("--reader")
    assert "Reusing" in subprocess.check_output(args, text=True)
    assert tool.stat().st_mtime_ns == before
    with tool.open("ab") as stream:
        stream.write(b"!")
    bad = subprocess.run(args, capture_output=True, text=True)
    assert bad.returncode == 2 and "SHA-256" in bad.stderr


@pytest.fixture(scope="module")
def inputs(tmp_path_factory):
    work = tmp_path_factory.mktemp("gold")
    assert hashlib.sha256(Path(rebuild.AS).read_bytes()).hexdigest() == rebuild.PINS[rebuild.AS]
    (work / "tiny.s").write_text(TINY)
    (work / "lib.s").write_text(TINY.replace("start", "fixture_export"))
    (work / "one.ld").write_text(SCRIPT)
    (work / "spare.ld").write_text(SCRIPT.replace("7);", "7); spare PT_NULL FLAGS(0);"))
    (work / "implicit.ld").write_text(SCRIPT.replace("PHDRS { image PT_LOAD FLAGS(7); }\n", "").replace(" :image", ""))
    (work / "abi.ld").write_text(SCRIPT.replace(".reginfo .MIPS.abiflags ", ""))
    subprocess.run([rebuild.AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
                    "--fatal-warnings", "-o", "tiny.o", "tiny.s"], cwd=work, check=True)
    for name in ("tiny", "lib"):
        subprocess.run([rebuild.AS, "-EL", "-march=mips32", "-mabi=32", "-KPIC", "--fatal-warnings",
                        "-o", name + ".pic.o", name + ".s"], cwd=work, check=True)
    link(work, "shared", "-shared -soname shared.elf lib.pic.o")
    return work


def link(work, name, flags):
    with gold.authenticated(FIXED) as fd:
        result = subprocess.run([FIXED, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096", "--fatal-warnings",
                                 "-Map=" + name + ".map", "-o", name + ".elf", *flags.split()],
                                cwd=work, executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), capture_output=True)
    assert (result.returncode, result.stdout, result.stderr) == (0, b"", b"")


@pytest.mark.parametrize("name,flags,kind,types", [
    ("main", "-T one.ld tiny.o", 2, [1]),
    ("explicit", "-static -T one.ld tiny.o", 2, [1]),
    ("spare", "-T spare.ld tiny.o", 2, [1, 0]),
    ("implicit", "-static -T implicit.ld tiny.o", 2, [1, 1]),
    ("abi", "-T abi.ld tiny.o", 2, [1, *ABI]),
    ("gc", "--gc-sections -T one.ld tiny.o", 2, [1]),
    ("relax", "--relax -T one.ld tiny.o", 2, [1]),
    ("reloc", "-r tiny.o", 1, []),
    ("shared", None, 3, [6, 1, 1, 0, 2, *ABI, 0x6474e552]),
    ("dynamic", "-e start --no-as-needed tiny.pic.o shared.elf", 2, DYNAMIC),
    ("pie", "-pie -e start tiny.pic.o", 3, DYNAMIC),
])
def test_headers(inputs, name, flags, kind, types):
    if flags:
        link(inputs, name, flags)
    raw = (inputs / (name + ".elf")).read_bytes()
    assert raw[:6] == b"\x7fELF\x01\x01" and struct.unpack_from("<HH", raw, 16) == (kind, 8)
    count, = struct.unpack_from("<H", raw, 44)
    headers = [struct.unpack_from("<8I", raw, 52 + 32*i) for i in range(count)]
    assert [h[0] for h in headers] == types
    if name == "main":
        assert headers == [(1, 4096, 0x100000, 0x100000, 16, 16, 7, 4096)]
