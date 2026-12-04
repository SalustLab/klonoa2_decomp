"""End to end on the real compiler and the retail ELF; skipped unless both are installed.

Run inside Linux/WSL after `tools/kl2.py setup`. Edits happen in a private copy of include/ and src/.
"""

import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from kl2lib import binary, compare, toolchain

REPO = Path(__file__).resolve().parents[2]
ELF = REPO / "game" / "SLUS_201.51"

pytestmark = pytest.mark.skipif(
    sys.platform != "linux" or not (toolchain.compiler_dir() / "bin" / "ee-gcc").exists() or not ELF.exists(),
    reason="needs Linux, `tools/kl2.py setup` and game/SLUS_201.51")

# Retail addresses from tools/symbol_addrs_all.txt; C++ names mangled from the signatures in randmt.h.
AB_ACCESS = {"abGetKlonoa": 0x00100130, "abGetMochifuku": 0x00100140}
RANDMT = {"generateMT__6randMT": 0x002FD518, "srand__6randMTUi": 0x002FD678, "rand__6randMT": 0x002FD6D0,
          "randRange__6randMTUi": 0x002FD720, "GetNormalDistribution__6randMTUiUi": 0x002FD758}


@pytest.fixture(scope="module")
def retail():
    return binary.Retail.load(ELF, binary.load_symbols(REPO / "tools" / "symbol_addrs_all.txt"))


@pytest.fixture
def tree(tmp_path):
    """A private, editable copy of the sources."""
    for d in ("include", "src"):
        shutil.copytree(REPO / d, tmp_path / d)
    return tmp_path


def check(repo, source, retail):
    compiled = toolchain.compile_source(repo, source)
    obj = compare.read_object(compiled.obj)
    asm = compare.functions_with_inline_asm(compiled.asm.read_text(errors="replace"), obj)
    return {r.symbol: r for r in compare.check_object(obj, retail, inline_asm=asm)}


def edit(tree, source, old, new):
    path = tree / source
    text = path.read_text()
    assert text.count(old) == 1
    path.write_text(text.replace(old, new))


def statuses(results):
    return {name: (r.status, r.address) for name, r in results.items()}


def test_compiling_keeps_the_preprocessed_source(tmp_path):
    compiled = toolchain.compile_source(REPO, "src/abe/ab_access.c")
    assert "abGetKlonoa" in compiled.preprocessed.read_text()


def test_existing_c_functions_match(retail):
    assert statuses(check(REPO, "src/abe/ab_access.c", retail)) == {
        name: (compare.EXACT, address) for name, address in AB_ACCESS.items()}


def test_existing_cpp_functions_match(retail):
    results = check(REPO, "src/okanoyo/randmt.cc", retail)
    assert statuses(results) == {name: (compare.EXACT, address) for name, address in RANDMT.items()}
    assert not any(r.inline_asm for r in results.values())


def test_reading_the_neighbouring_field_is_caught(tree, retail):
    # GameGbl.kazd sits right after GameGbl.klonoa: same instructions, only the relocated %lo differs,
    # so a checker that masks relocations would call this a match.
    edit(tree, "src/abe/ab_access.c", "return GameGbl.klonoa;", "return GameGbl.kazd;")
    results = check(tree, "src/abe/ab_access.c", retail)
    assert results["abGetKlonoa"].status == compare.DIFFER
    # lui/lw %hi/%lo(GameGbl+0x390): the pair encodes the wrong address, so both words are reported
    assert sorted(results["abGetKlonoa"].diffs) == [0, 8]
    assert results["abGetMochifuku"].status == compare.EXACT


def test_changed_constant_in_cpp_is_caught_and_stays_local(tree, retail):
    edit(tree, "src/okanoyo/randmt.cc", "u32 v = s & 0xffff0000;", "u32 v = s & 0xfff00000;")
    results = check(tree, "src/okanoyo/randmt.cc", retail)
    assert results["srand__6randMTUi"].status == compare.DIFFER
    assert results["generateMT__6randMT"].status == compare.EXACT


def test_source_that_does_not_compile_is_an_error(tree, retail):
    edit(tree, "src/abe/ab_access.c", "return GameGbl.klonoa;", "return GameGbl.klonoa")
    with pytest.raises(toolchain.CompileError):
        check(tree, "src/abe/ab_access.c", retail)


def kl2(*args):
    return subprocess.run([sys.executable, str(REPO / "tools" / "kl2.py"), *args],
                          capture_output=True, text=True, cwd=REPO).returncode


def test_cli_exit_status_reports_success_only_for_matches():
    assert kl2("check", "src/abe/ab_access.c") == 0
    assert kl2("check", "src/abe/ab_access.c", "-f", "no_such_function") == 1
    assert kl2("check", "src/nakano/k_math.c", "-f", "_sqrt") == 1  # EXACT only through inline asm
    assert kl2("check", "src/abe/does_not_exist.c") == 2
    assert kl2("check", "src/nakano/motip.c") == 1  # compiles to no functions: nothing was verified
    assert kl2("check", "src/abe/ab_access.c", "-f", "abGetKlonoa=0xZZ") == 2
    assert kl2("asm", "0xZZ") == 2


def verify_with(tmp_path, monkeypatch, line, symbols=None):
    import kl2 as cli
    ledger = tmp_path / "matched.tsv"
    ledger.write_text("address\tsymbol\tsource\tsize\n" + line + "\n")
    monkeypatch.setattr(cli, "LEDGER", ledger)
    if symbols is not None:
        monkeypatch.setattr(cli, "SYMBOLS", symbols)
    return cli.cmd_verify(None)


def test_verify_passes_a_ledger_entry_that_holds(tmp_path, monkeypatch):
    assert verify_with(tmp_path, monkeypatch, f"0x{AB_ACCESS['abGetKlonoa']:08X}\tabGetKlonoa\tsrc/abe/ab_access.c\t12") == 0


def test_verify_fails_when_a_ledger_entry_no_longer_holds(tmp_path, monkeypatch):
    line = f"0x{AB_ACCESS['abGetMochifuku']:08X}\tabGetKlonoa\tsrc/abe/ab_access.c\t12"
    assert verify_with(tmp_path, monkeypatch, line) == 1


def test_verify_fails_an_entry_whose_recorded_size_is_wrong(tmp_path, monkeypatch):
    assert verify_with(tmp_path, monkeypatch, f"0x{AB_ACCESS['abGetKlonoa']:08X}\tabGetKlonoa\tsrc/abe/ab_access.c\t16") == 1


def test_verify_fails_an_entry_the_map_no_longer_names_there(tmp_path, monkeypatch):
    # the bytes still match where the ledger pins them, but the map has stopped naming the function there
    symbols = tmp_path / "symbols.txt"
    symbols.write_text((REPO / "tools" / "symbol_addrs_all.txt").read_text().replace(
        "abGetKlonoa = 0x00100130;", "func_00100130 = 0x00100130;"))
    line = f"0x{AB_ACCESS['abGetKlonoa']:08X}\tabGetKlonoa\tsrc/abe/ab_access.c\t12"
    assert verify_with(tmp_path, monkeypatch, line, symbols) == 1
