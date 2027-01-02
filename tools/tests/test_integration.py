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
    import kl2 as cli
    _, _, results = cli.compile_and_check(source, toolchain.build_root(repo), retail, {})
    return {r.symbol: r for r in results}


def edit(tree, source, old, new):
    path = tree / source
    text = path.read_text()
    assert text.count(old) == 1
    path.write_text(text.replace(old, new))


def statuses(results):
    return {name: (r.status, r.address) for name, r in results.items()}


def test_compiling_keeps_the_preprocessed_source(tmp_path, retail):
    # Check the same instruction through both front ends, including the .i/.ii origin used by check.
    import kl2 as cli
    (tmp_path / "include/sdk").mkdir(parents=True)
    (tmp_path / "src").mkdir()
    (tmp_path / "include/sdk/hw.h").write_text(r'''
static inline void fence(void) { __asm__ volatile("sync.l"); }
#define FENCE() __asm__ volatile("sync.l")
static inline void labelled(void) { __asm__ volatile("1: sync.l"); }
static inline void branch(void) { __asm__ volatile("b 1f\nnop\n1:"); }
static inline void jump(void) { __asm__ volatile("jr $31"); }
static inline void call(void) { __asm__ volatile("jal target"); }
static inline void alu(void) { __asm__ volatile("addiu $4,$4,1"); }
static inline int scoped(int x) {
    int y = x + 1;
    {
        int z = y + 2;
        __asm__ volatile("sync.l");
        return z;
    }
}
static inline void store(void) { __asm__ volatile("sw $4,0($5)"); }
static inline void copy_qword(void) { __asm__ volatile("lq $6,0($5)\nsq $6,16($4)"); }
#define COPY_QWORD() __asm__ volatile("lq $6,0($5)\nsq $6,16($4)")
''')
    for ext in ("c", "cc"):
        source = f"src/test.{ext}"
        (tmp_path / source).write_text(r'''
#include <hw.h>
#ifdef __cplusplus
extern "C" {
#endif
void good(void) { fence(); }
void twice(void) { fence(); fence(); }
void raw(void) { __asm__ volatile("sync.l"); }
void macro(void) { FENCE(); }
void mixed(void) { fence(); __asm__ volatile("sync.l"); }
void bad(void) { fence(); alu(); }
void label(void) { labelled(); }
void b(void) { branch(); }
void j(void) { jump(); }
void jal(void) { call(); }
void sw(void) { store(); }
void copy_ok(void) { copy_qword(); }
void copy_raw(void) { __asm__ volatile("lq $6,0($5)\nsq $6,16($4)"); }
void copy_macro(void) { COPY_QWORD(); }
__asm__(".text\n.globl hand\n.ent hand\nhand:\nsync.l\n.end hand");
#ifdef __cplusplus
}
#endif
''')
        compiled, _, results = cli.compile_and_check(source, tmp_path, retail, {})
        assert 'void macro(void) { __asm__ volatile("sync.l"); }' in compiled.preprocessed.read_text()
        assert {r.symbol: r.inline_asm for r in results} == {
            "good": False, "twice": False, "raw": True, "macro": True, "mixed": True, "bad": True,
            "label": True, "b": True, "j": True, "jal": True, "sw": True, "hand": True,
            "copy_ok": False, "copy_raw": True, "copy_macro": True,
        }

        # This compiler accepts user-written GNU line markers, including the "enter header" flag.
        (tmp_path / source).write_text(
            f'void remapped(void) {{\n# 2 "{tmp_path}/include/sdk/hw.h" 1\n'
            f'    __asm__ volatile("sync.l");\n# 4 "{tmp_path}/{source}" 2\n}}\n')
        _, _, remapped = cli.compile_and_check(source, tmp_path, retail, {})
        assert len(remapped) == 1 and remapped[0].inline_asm

        # The pinned preprocessor emits "# 1 ... 1" for a user-written "# 2 ... 1".
        # Even targeting the real line of fence() must not give a local header SDK provenance.
        local = tmp_path / "src/local.h"
        local.write_text(
            'static inline void fake(void) {\n'
            f'# 2 "{tmp_path}/include/sdk/hw.h" 1\n'
            '    __asm__ volatile("sync.l");\n'
            f'# 5 "{local}" 2\n}}\n')
        (tmp_path / source).write_text('#include "local.h"\nvoid spoof(void) { fake(); }\n')
        compiled, _, forged = cli.compile_and_check(source, tmp_path, retail, {})
        assert f'# 1 "{tmp_path}/include/sdk/hw.h" 1' in compiled.preprocessed.read_text()
        assert len(forged) == 1 and forged[0].inline_asm

        (tmp_path / source).write_text(r'''
#include <hw.h>
// #1
const char *tag = "#0"; /* # 2 */
int valid(int x) { fence(); return scoped(x); }
''')
        _, _, valid = cli.compile_and_check(source, tmp_path, retail, {})
        assert len(valid) == 1 and not valid[0].inline_asm

        (tmp_path / source).write_text(r'''
__asm__(".text\n#NO_APP\n.globl evil\n.ent evil\nevil:\njr $31\nnop\n.end evil\n#APP");
''')
        _, _, injected = cli.compile_and_check(source, tmp_path, retail, {})
        assert [(r.symbol, r.inline_asm) for r in injected] == [("evil", True)]

        # These operands fail in the EE assembler before the checker can inspect the object.
        (tmp_path / source).write_text('#include <transfer.h>\nvoid bad(void) { transfer(); }\n')
        for instruction in ("lq $6,global($5)", "sq $6,32768($4)"):
            (tmp_path / "include/sdk/transfer.h").write_text(
                f'static inline void transfer(void) {{ __asm__ volatile("{instruction}"); }}\n')
            with pytest.raises(toolchain.CompileError, match="illegal operands"):
                toolchain.compile_source(tmp_path, source, tmp_path)


def test_existing_c_functions_match(retail):
    assert statuses(check(REPO, "src/abe/ab_access.c", retail)) == {
        name: (compare.EXACT, address) for name, address in AB_ACCESS.items()}


def test_pad_profile_matches_only_at_its_library_path(tree, retail):
    source = "src/sdk/libpad.c"
    expected = {"scePadInit": 0x303888, "scePadInfoAct": 0x304058}
    results = check(tree, source, retail)
    for name, address in expected.items():
        item = results[name]
        assert (item.status, item.address, item.inline_asm) == (compare.EXACT, address, False)

    other = "src/abe/libpad.c"
    shutil.copyfile(tree / source, tree / other)
    control = check(tree, other, retail)
    assert all(control[name].diffs for name in expected)


def test_existing_cpp_functions_match(tree, retail):
    results = check(REPO, "src/okanoyo/randmt.cc", retail)
    assert statuses(results) == {name: (compare.EXACT, address) for name, address in RANDMT.items()}
    assert not any(r.inline_asm for r in results.values())

    # Particle operations also match only with their original SDK provenance.
    for source, header, symbol, address in (
        ("src/abe/ab_shibuki_a.cc", "ee_abs.h", "func_002B6F70", 0x002B6F70),
        ("src/abe/ab_smoke.cc", "ee_ftoi0.h", "func_002C33D8", 0x002C33D8),
    ):
        original = check(tree, source, retail)[symbol]
        assert (original.status, original.address, original.inline_asm) == (compare.EXACT, address, False)
        # The identical helper in a game TU no longer has SDK provenance.
        edit(tree, source, f"#include <{header}>", (tree / "include/sdk" / header).read_text())
        assert check(tree, source, retail)[symbol].inline_asm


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
    assert kl2("check", "src/nakano/k_math.c", "-f", "_atan2") == 1  # EXACT only through inline asm
    assert kl2("check", "src/nakano/k_math.c", "-f", "_sqrt") == 0  # audited VU0 helper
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


@pytest.mark.parametrize("ext", ["c", "cc"])
def test_only_header_vu0_can_start_with_noreorder(tmp_path, retail, ext):
    (tmp_path / "include/sdk").mkdir(parents=True)
    (tmp_path / "src").mkdir()
    (tmp_path / "include/sdk/vu.h").write_text(r'''
static inline void load(void) { __asm__ volatile(".set noreorder\nlqc2 $vf8,0($4)"); }
static inline void cpu(void) { __asm__ volatile(".set noreorder\nlqc2 $vf8,0($4)\naddiu $4,$4,1"); }
#define LOAD() __asm__ volatile(".set noreorder\nlqc2 $vf8,0($4)")
''')
    source = f"src/test.{ext}"
    (tmp_path / source).write_text(r'''
#include <vu.h>
#ifdef __cplusplus
extern "C" {
#endif
void audited(void) { load(); }
void mixed(void) { load(); cpu(); }
void raw(void) { __asm__ volatile(".set noreorder\nlqc2 $vf8,0($4)"); }
void macro(void) { LOAD(); }
#ifdef __cplusplus
}
#endif
''')
    results = check(tmp_path, source, retail)
    assert {name: r.inline_asm for name, r in results.items()} == {
        "audited": False, "mixed": True, "raw": True, "macro": True,
    }


@pytest.mark.parametrize("ext", ["c", "cc"])
def test_status_and_qword_copy_from_the_real_assembler(tmp_path, retail, ext):
    (tmp_path / "include/sdk").mkdir(parents=True)
    (tmp_path / "src").mkdir()
    (tmp_path / "include/sdk/hardware.h").write_text(r'''
static inline int read_status(void) {
    int status;
    __asm__ volatile("mfc0 %0, $12" : "=r" (status));
    return status;
}
static inline void copy(void *dst, void *src) {
    __asm__ volatile(".set noreorder\nlq $14, 0(%1)\nsq $14, 0(%0)" : : "r"(dst), "r"(src) : "$14", "memory");
}
static inline void wrong(void) { __asm__ volatile(".set noreorder\nlq $13, 0($5)\nsq $13, 0($4)"); }
static inline void extra(void) { __asm__ volatile("mfc0 $2,$12\nsync.p"); }
''')
    source = f"src/test.{ext}"
    (tmp_path / source).write_text(r'''
#include <hardware.h>
#ifdef __cplusplus
extern "C" {
#endif
int status(void) { return read_status(); }
int masked(void) {
    int value = read_status();
    return value & 0x10000;
}
void transfer(void *dst, void *src) { copy(dst, src); }
void mixed(void) { extra(); }
void different(void) { wrong(); }
void rawread(void) { __asm__ volatile("mfc0 $2, $12"); }
void rawcopy(void) { __asm__ volatile(".set noreorder\nlq $14, 0($5)\nsq $14, 0($4)"); }
#ifdef __cplusplus
}
#endif
''')
    results = check(tmp_path, source, retail)
    # For the direct return ee-gcc moves #APP under the caller's STABS line.
    # Only the masked read keeps the required header location.
    assert {name: r.inline_asm for name, r in results.items()} == {
        "status": True, "masked": False, "transfer": False, "mixed": True, "different": True, "rawread": True, "rawcopy": True,
    }


@pytest.mark.parametrize("source,name,address", [
    ("src/nakano/gimmick/hpobj.c", "RayCrsObj", 0x223010),
    ("src/nakano/gimmick/viking.c", "nkBalloonHit", 0x228C70),
])
def test_sqrt_transfer_in_retail_callers(retail, source, name, address):
    result = check(REPO, source, retail)[name]
    assert (result.address, result.status, result.inline_asm) == (address, "EXACT", False)


@pytest.mark.parametrize("ext", ["c", "cc"])
def test_kernel_call_is_a_single_header_instruction(tmp_path, retail, ext):
    (tmp_path / "include/sdk").mkdir(parents=True)
    (tmp_path / "src").mkdir()
    (tmp_path / "include/sdk/ee_syscall.h").write_text(r'''
static inline int trap(int code) {
    register int id __asm__("$3") = code;
    register int result __asm__("$2");
    __asm__ volatile("syscall" : "=r"(result) : "r"(id) : "memory");
    return result;
}
static inline void extra(void) { __asm__ volatile("syscall\nsync.p"); }
#define RAW() __asm__ volatile("syscall")
''')
    (tmp_path / "include/sdk/other.h").write_text(
        'static inline void other(void) { __asm__ volatile("syscall"); }\n')
    source = f"src/test.{ext}"
    (tmp_path / source).write_text(r'''
#include <ee_syscall.h>
#include <other.h>
#ifdef __cplusplus
extern "C" {
#endif
int audited(void) { return trap(47); }
void wrong(void) { other(); }
void direct(void) { __asm__ volatile("syscall"); }
void macro(void) { RAW(); }
void mixed(void) { extra(); }
int twice(void) { trap(47); return trap(47); }
#ifdef __cplusplus
}
#endif
''')
    assert {name: r.inline_asm for name, r in check(tmp_path, source, retail).items()} == {
        "audited": False, "wrong": True, "direct": True, "macro": True, "mixed": True, "twice": True,
    }


@pytest.mark.parametrize("source,name,address,size", [
    ("src/harada/h_vpm2.c", "hm_vpclip", 0x1017D0, 148),
    ("src/take/motsys.c", "CopyRotMatrix", 0x20C3C0, 56),
    ("src/take/sfxcalc.c", "GetRegister", 0x214778, 20),
])
def test_geometry_blocks_in_retail_callers(retail, source, name, address, size):
    result = check(REPO, source, retail)[name]
    assert (result.address, result.size, result.status, result.inline_asm) == (address, size, "EXACT", False)


def test_mmio_header_drift_and_caller_asm_are_flagged(tmp_path, retail):
    header = tmp_path / "include/sdk/ee_mmio.h"
    header.parent.mkdir(parents=True)
    (tmp_path / "src/sdk").mkdir(parents=True)
    (tmp_path / "include/types.h").write_text(
        "typedef unsigned int u32;\ntypedef unsigned char u8;\ntypedef unsigned long long u64;\n")
    src = "src/sdk/devgif.c"
    (tmp_path / src).write_text(r'''
#include <ee_mmio.h>
void valid(void) { *ee_gif_ctrl() = 1; }
void raw(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3000" : "+r" (p));
    *p = 1;
}
''')
    shutil.copyfile(REPO / "include/sdk/ee_mmio.h", header)
    results = check(tmp_path, src, retail)
    assert {name: r.inline_asm for name, r in results.items()} == {"valid": False, "raw": True}
    header.write_text(header.read_text() + "/* altered */\n")
    assert check(tmp_path, src, retail)["valid"].inline_asm
