"""Retail entry points and build inputs for the separately compiled libraries."""

import hashlib
import io
import shutil
import sys
import tarfile
from pathlib import Path

import pytest

from kl2lib import binary, compare, toolchain

REPO = Path(__file__).resolve().parents[2]
ELF = REPO / "game/SLUS_201.51"
RUNTIME = "src/runtime/newlib"


@pytest.fixture(scope="module")
def retail():
    if not ELF.is_file() or sys.platform != "linux" or not (toolchain.compiler_dir() / "bin/ee-gcc").is_file():
        pytest.skip("needs Linux, tools/kl2.py setup and game/SLUS_201.51")
    return binary.Retail.load(ELF, binary.load_symbols(REPO / "tools/symbol_addrs_all.txt"))


@pytest.fixture(scope="module")
def runtime_tree(retail):
    return toolchain.build_root(REPO)


# Final transfers other than jr $ra. The SJLJ call cannot return.
FINAL_TRANSFERS = {
    0x30E4D0: 0x080C9FAC,  # j DeleteSema
    0x31A450: 0x080C6468,  # j __terminate
    0x31B740: 0x0C0C6DC8,  # jal terminate
    0x31B778: 0x0060F809,  # jalr v1, the unexpected handler
    0x31BBEC: 0x0C0C6DC8,  # jal terminate
    0x31BC70: 0x1000FFEF,  # b 0x31BC30, ending in __throw
    0x31BCF0: 0x1000FFEF,  # b 0x31BCB0, ending in __throw
    0x3194D0: 0x00400008,  # jr v0, restoring sp in the delay slot
    0x3195E8: 0x0C0C64D8,  # jal __sjthrow
    0x312FEC: 0x080C4BFE,  # picture setup at 0x312FF8
    0x313724: 0x080C4B54,  # _sceMpegError
    0x313734: 0x080C1610,  # stop IPU DMA
    0x313744: 0x080C1670,  # restart IPU DMA
}

# Include both sides of each corrected boundary, with their retail exit sites.
BLOCKS = [
    ("src/sdk/devvu.c", [
        ("sceDevVu0PutDBit", 0x302500, 0x302528), ("sceDevVu0PutTBit", 0x302530, 0x302558),
        ("sceDevVu0GetDBit", 0x302560, 0x302568), ("sceDevVu0GetTBit", 0x302570, 0x302578),
    ], 0x302580),
    ("src/sdk/libpad.c", [
        ("scePadGetDmaStr", 0x303D88, 0x303DE0), ("func_00303DE8", 0x303DE8, 0x303E30),
    ], 0x303E38),
    ("src/sdk/libcdvd.c", [
        ("cdvd_exit", 0x30E470, 0x30E4D0), ("func_0030E4D8", 0x30E4D8, 0x30E598),
    ], 0x30E5A0),
    ("src/sdk/libcdvd.c", [
        ("sceCdNcmdDiskReady", 0x30EBA8, 0x30EC38), ("func_0030EC40", 0x30EC40, 0x30EC68),
    ], 0x30EC70),
    ("src/sdk/libmc.c", [
        ("sceMcInit", 0x310DB0, 0x310F00), ("_lmcGetClientPtr", 0x310F08, 0x310F24),
    ], 0x310F30),
    ("src/sdk/libmc.c", [
        ("sceMcSync", 0x311530, 0x311610), ("func_00311618", 0x311618, 0x311664),
    ], 0x311670),
    ("src/sdk/libmpeg.c", [
        ("func_003123D8", 0x3123D8, 0x3123DC),
        ("func_003123E8", 0x3123E8, 0x3123F0),
    ], 0x3123F8),
    ("src/sdk/libmpeg.c", [
        ("func_00312438", 0x312438, 0x312498),
        ("func_003124A0", 0x3124A0, 0x3124BC),
    ], 0x3124C8),
    ("src/sdk/libmpeg.c", [
        ("func_00312518", 0x312518, 0x312534),
        ("func_00312540", 0x312540, 0x31254C),
        ("func_00312558", 0x312558, 0x312560),
        ("func_00312568", 0x312568, 0x312574),
        ("func_00312580", 0x312580, 0x312584),
        ("func_00312590", 0x312590, 0x312594),
        ("func_003125A0", 0x3125A0, 0x3125A4),
        ("func_003125B0", 0x3125B0, 0x3125B4),
        ("func_003125C0", 0x3125C0, 0x3125C8),
        ("func_003125D0", 0x3125D0, 0x3125DC),
    ], 0x3125E8),
    ("src/sdk/libmpeg.c", [
        ("func_00312620", 0x312620, 0x312680),
        ("func_00312688", 0x312688, 0x312698),
    ], 0x3126A0),
    ("src/sdk/libmpeg.c", [
        ("func_00312EA0", 0x312EA0, 0x312FEC),
        ("func_00312FF8", 0x312FF8, 0x313334),
    ], 0x313340),
    ("src/sdk/libmpeg.c", [
        ("func_00313720", 0x313720, 0x313724),
        ("func_00313730", 0x313730, 0x313734),
        ("func_00313740", 0x313740, 0x313744),
    ], 0x313750),
    ("src/sdk/loadfile.c", [
        ("sceSifLoadElfPart", 0x32CDB8, 0x32CDCC),
        ("func_0032CDD8", 0x32CDD8, 0x32CDF8),
    ], 0x32CE00),
    ("src/sdk/sifcmd.c", [
        ("sceSifExitCmd", 0x32A418, 0x32A444),
        ("func_0032A450", 0x32A450, 0x32A460),
        ("func_0032A468", 0x32A468, 0x32A478),
    ], 0x32A480),
    ("src/sdk/libkernel.c", [
        ("sceTtyHandler", 0x329248, 0x3293D4),
    ], 0x3293E0),
    ("src/runtime/libgcc/muldi3.c", [
        ("__muldi3", 0x31A3F0, 0x31A448),
    ], 0x31A450),
    ("src/runtime/libgcc/pure.c", [
        ("__pure_virtual", 0x31A450, 0x31A450),
    ], 0x31A458),
    ("src/runtime/libgcc/eh/context.c", [
        ("__sjthrow", 0x319360, 0x3194D0),
        ("__sjpopnthrow", 0x3194D8, 0x3195E8),
        ("__eh_rtime_match", 0x3195F0, 0x319630),
        ("__get_eh_table_version", 0x319638, 0x319638),
        ("__get_eh_table_language", 0x319640, 0x319640),
        ("old_find_exception_handler", 0x319648, 0x319718),
        ("find_exception_handler", 0x319720, 0x31985C),
        ("get_reg_addr", 0x319868, 0x3198E8),
        ("copy_reg", 0x3198F0, 0x319964),
        ("next_stack_level", 0x319970, 0x3199F4),
        ("__unwinding_cleanup", 0x319A00, 0x319A00),
        ("throw_helper", 0x319A08, 0x319D30),
        ("__throw", 0x319D38, 0x319F0C),
        ("__rethrow", 0x319F18, 0x31A0F4),
    ], 0x31A100),
    ("src/runtime/cxx/exception.cc", [
        ("func_0031B738", 0x31B738, 0x31B740),
        ("func_0031B748", 0x31B748, 0x31B750),
        ("func_0031B758", 0x31B758, 0x31B760),
        ("func_0031B768", 0x31B768, 0x31B778),
        ("func_0031B780", 0x31B780, 0x31B79C),
    ], 0x31B7A8),
    ("src/runtime/cxx/exception.cc", [
        ("__check_eh_spec", 0x31BA40, 0x31BBEC),
        ("func_0031BBF8", 0x31BBF8, 0x31BC70),
        ("func_0031BC78", 0x31BC78, 0x31BCF0),
        ("func_0031BCF8", 0x31BCF8, 0x31BD24),
    ], 0x31BD30),
    ("src/sdk/sifcmd.c", [
        ("sceSifAddCmdHandler", 0x32A480, 0x32A4A4),
        ("func_0032A4B0", 0x32A4B0, 0x32A4D0),
    ], 0x32A4D8),
    (f"{RUNTIME}/libc/qsort.c", [("qsort", 0x31FFC0, 0x3209DC)], 0x3209E8),
    (f"{RUNTIME}/libc/rand.c", [("srand", 0x3209E8, 0x3209F0)], 0x3209F8),
    (f"{RUNTIME}/libc/signal.c", [
        ("raise", 0x320D30, 0x320D50), ("signal", 0x320D58, 0x320D7C),
        ("_init_signal", 0x320D88, 0x320DA4), ("__sigtramp", 0x320DB0, 0x320DD0),
    ], 0x320DD8),
    (f"{RUNTIME}/libc/locale.c", [
        ("_localeconv_r", 0x326518, 0x32651C), ("setlocale", 0x326528, 0x32654C),
    ], 0x326558),
]


@pytest.mark.parametrize("source,entries,end", BLOCKS)
def test_separate_entry_points_in_both_maps(source, entries, end):
    for suffix in ("", "_all"):
        symbols = binary.load_symbols(REPO / f"tools/symbol_addrs{suffix}.txt")
        block = [(s.name, s.address) for s in symbols if s.is_func and entries[0][1] <= s.address < end]
        assert block == [(name, address) for name, address, _ in entries]


@pytest.mark.parametrize("source,entries,end", BLOCKS)
def test_separate_routines_match_through_return_and_padding(retail, runtime_tree, source, entries, end):
    import kl2
    _, _, results = kl2.compile_and_check(source, runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    for i, (name, address, site) in enumerate(entries):
        next_address = entries[i + 1][1] if i + 1 < len(entries) else end
        assert retail.word(site) == FINAL_TRANSFERS.get(site, 0x03E00008)
        assert retail.function_at[address].span == next_address - address
        assert retail.read(site + 8, next_address - site - 8) == bytes(next_address - site - 8)
        r = by_name[name]
        assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, address, site + 8 - address)


def test_exception_entry_points_and_frame_lengths(retail):
    # The exception frame records independently give each start and its unpadded size.
    for record, address, length in [
        (0x3DA238, 0x319190, 16), (0x3DA258, 0x3191A0, 36), (0x3DA278, 0x3191C8, 44),
        (0x3DA2A0, 0x3191F8, 8), (0x3DA2B0, 0x319200, 84), (0x3DA2D8, 0x319258, 36),
        (0x3DA2F8, 0x319280, 40), (0x3DA318, 0x3192A8, 40), (0x3DA338, 0x3192D0, 104),
        (0x3DA368, 0x319338, 40), (0x3DA388, 0x319360, 376), (0x3DA444, 0x3194D8, 280),
        (0x3DA4F8, 0x3195F0, 72), (0x3DA520, 0x319638, 8), (0x3DA530, 0x319640, 8),
        (0x3DA540, 0x319648, 216), (0x3DA550, 0x319720, 324), (0x3DA5A4, 0x319868, 136),
        (0x3DA5C4, 0x3198F0, 124), (0x3DA5F8, 0x319970, 140), (0x3DA628, 0x319A00, 8),
        (0x3DA638, 0x319A08, 816), (0x3DA698, 0x319D38, 476), (0x3DA754, 0x319F18, 484),
        (0x3DA834, 0x31B720, 24), (0x3DA854, 0x31B738, 16), (0x3DA874, 0x31B748, 16),
        (0x3DA884, 0x31B758, 16), (0x3DA894, 0x31B768, 24), (0x3DA8B4, 0x31B780, 36),
        (0x3DA8D4, 0x31B7A8, 32), (0x3DA8F4, 0x31B7C8, 56), (0x3DA914, 0x31B800, 40),
        (0x3DA934, 0x31B828, 28), (0x3DA954, 0x31B848, 108), (0x3DA97C, 0x31B8B8, 144),
        (0x3DA9B8, 0x31B948, 196), (0x3DA9E0, 0x31BA10, 48), (0x3DAA00, 0x31BA40, 436),
        (0x3DAA4C, 0x31BBF8, 128), (0x3DAA80, 0x31BC78, 128), (0x3DAAB4, 0x31BCF8, 52),
        (0x3DAAD4, 0x31BD30, 40), (0x3DAAF4, 0x31BD58, 48), (0x3DAB14, 0x31BD88, 20),
        (0x3DAB24, 0x31BDA0, 80), (0x3DAB4C, 0x31BDF0, 48), (0x3DAB6C, 0x31BE20, 20),
        (0x3DAB7C, 0x31BE38, 64),
    ]:
        assert (retail.word(record), retail.word(record + 4)) == (address, length)
        assert 0 <= retail.function_at[address].span - length < 8
    assert retail.word(0x3DA214) == 0x319190
    assert retail.word(0x3DA218) == 0x3192A8
    assert retail.word(0x3DA80C) == 0x31B738
    assert retail.word(0x31B730) == 0x0060F809  # terminate calls the first handler
    assert retail.word(0x31DAC0) == 0x0C0C6E90  # __check_eh_spec
    assert retail.word(0x31DAE8) == 0x0C0C6DC8  # terminate


def test_tty_callback_enters_before_the_old_cut(retail):
    # lui/addiu a2, sceTtyHandler, followed by the callback registration.
    assert retail.word(0x329620) == 0x3C060033
    assert retail.word(0x329628) == 0x24C69248
    assert retail.word(0x32962C) == 0x0C0CA3F0
    assert retail.word(0x3292CC) == 0x0040802D  # daddu s0,v0,zero
    assert retail.word(0x3292D0) == 0x06010004  # bgez s0,0x3292E4
    for site, target in [(0x329264, 0x329354), (0x329278, 0x3293A4), (0x329280, 0x3293CC),
                         (0x329288, 0x3293C8), (0x329290, 0x3292F8)]:
        assert site + 4 + 4 * (retail.word(site) & 0xFFFF) == target
    text = retail.section(".text").data
    for ref in (0x080CA4B4, 0x0C0CA4B4):  # no j or jal to 0x3292D0
        assert ref.to_bytes(4, "little") not in text
    assert all(b"\xd0\x92\x32\x00" not in (s.data or b"") for s in retail.sections)
    assert 0x3292D0 not in retail.function_at


def test_thread_gp_is_a_linker_address_without_storage(retail):
    assert retail.word(0x100034) == 0x3C040040
    assert retail.word(0x100048) == 0x2484E070
    assert retail.word(0x328D7C) == 0x3C050040
    assert retail.word(0x328D88) == 0x24A5E070
    assert retail.word(0x328DA0) == 0xAFA50010
    assert retail.gp == 0x3FE070
    assert retail.by_name.get("_gp") == [binary.Symbol("_gp", 0x3FE070, False, 0)]


@pytest.mark.parametrize("path,name,address", [
    ("libc/mallocr.c", "_malloc_r", 0x31F638),
    ("libc/mallocr.c", "malloc_extend_top", 0x31F3E0),
    ("libc/dtoa.c", "_dtoa_r", 0x324950),
    ("libc/strtod.c", "_strtod_r", 0x321A88),
    ("libm/e_pow.c", "__ieee754_pow", 0x308150),
])
def test_pinned_runtime_sources_match_retail(retail, runtime_tree, path, name, address):
    c = toolchain.compile_source(REPO, f"{RUNTIME}/{path}", runtime_tree)
    obj = compare.read_object(c.obj)
    results = {r.symbol: r for r in compare.check_object(obj, retail)}
    assert (results[name].status, results[name].address) == ("EXACT", address)
    assert "newlib/" + path.split("/")[0] + "/" in c.preprocessed.read_text()


def make_archives(cache, monkeypatch, findfp=b"/* test */\n  ptr->_bf._size = 0;\n"):
    downloads = cache / "downloads"
    downloads.mkdir()
    files = {
        "newlib": {
            "newlib/libm/math/unprefixed.c": b"not a release member",
            "newlib-1.8.2/COPYING.NEWLIB": b"licences",
            "newlib-1.8.2/newlib/libc/stdio/findfp.c": findfp,
            "newlib-1.8.2/newlib/libc/stdio/vfprintf.c": (
                b"/* test */\n  return _VFPRINTF_R (fp->_data, fp, fmt0, ap);\n\tCHECK_INIT (fp);\n"),
            "newlib-1.8.2/newlib/libm/common/s_rint.c": b"/* test */\n\tvolatile double w;\n",
            "newlib-1.8.2/newlib/libm/math/e_pow.c": b"source",
            "newlib-1.8.2/newlib/libm/math/../../../../escape.c": b"forbidden",
            "newlib-1.8.2/newlib/libm/math/tool.sh": b"forbidden",
        },
        "gcc": {
            "gcc-2.95.2/gcc/config/fp-bit.c": b"fp",
            "gcc-2.95.2/gcc/eh-common.h": b"exceptions",
            "gcc-2.95.2/gcc/libgcc2.c": b"math",
            "gcc-2.95.2/gcc/frame.c": b"frames",
            "gcc-2.95.2/COPYING": b"gcc notice",
            "gcc-2.95.2/gcc/build.sh": b"forbidden",
            "gcc-2.95.2/gcc/tconfig.h": b"forbidden",
            "gcc-2.95.2/gcc/glimits.h": b"limits",
            "gcc-2.95.2/gcc/config/float-i64.h": b"double",
        },
    }
    for key, members in files.items():
        path = downloads / f"{key}.tar.gz"
        with tarfile.open(path, "w:gz") as archive:
            for filename, data in members.items():
                info = tarfile.TarInfo(filename)
                info.size = len(data)
                archive.addfile(info, io.BytesIO(data))
        monkeypatch.setitem(toolchain.DOWNLOADS, key, (path.name, hashlib.sha256(path.read_bytes()).hexdigest()))


@pytest.mark.parametrize("key", ["newlib", "gcc"])
def test_runtime_rejects_tampered_archive_offline(tmp_path, monkeypatch, key):
    make_archives(tmp_path, monkeypatch)
    (tmp_path / "downloads" / f"{key}.tar.gz").write_bytes(b"bad")
    with pytest.raises(toolchain.ToolchainError, match="SHA-256"):
        toolchain.runtime_sources(tmp_path)


def test_extract_only_verified_library_inputs(tmp_path, monkeypatch):
    make_archives(tmp_path, monkeypatch)
    libs = toolchain.runtime_sources(tmp_path)
    root = libs["newlib"]
    assert (libs["gcc"] / "gcc/config/fp-bit.c").read_bytes() == b"fp"
    assert (libs["gcc"] / "gcc/libgcc2.c").read_bytes() == b"math"
    assert (libs["gcc"] / "gcc/eh-common.h").read_bytes() == b"exceptions"
    assert (libs["gcc"] / "gcc/frame.c").read_bytes() == b"frames"
    assert (libs["gcc"] / "COPYING").read_bytes() == b"gcc notice"
    assert not list(tmp_path.rglob("build.sh"))
    assert not list(tmp_path.rglob("tconfig.h"))
    assert not list(tmp_path.rglob("unprefixed.c"))
    assert (root / "COPYING.NEWLIB").read_bytes() == b"licences"
    assert (root / "newlib/libm/math/e_pow.c").read_bytes() == b"source"
    assert (root / "limits.h").read_bytes() == b"limits"
    assert (root / "float.h").read_bytes() == b"double"
    assert not list(tmp_path.rglob("escape.c"))
    assert not list(tmp_path.rglob("tool.sh"))


@pytest.mark.parametrize("file, checks", [
    ("typeinfo.cc", {"__rtti_si": 0x31DB98, "__rtti_user": 0x31DBB8, "func_0031DB00": 0x31DB00}),
    ("rtti.cc", {"func_0031E888": 0x31E888, "func_0031EC08": 0x31EC08, "func_0031EF30": 0x31EF30}),
])
def test_runtime_type_information_uses_retail_storage_and_call_sequence(retail, runtime_tree, file, checks):
    import kl2
    _, _, results = kl2.compile_and_check(f"src/runtime/cxx/{file}", runtime_tree, retail, {})
    verified = {r.symbol: r.address for r in results if r.status == "EXACT" and not r.inline_asm}
    for name, address in checks.items():
        assert verified[name] == address


@pytest.mark.parametrize("key, path", [
    ("newlib", "newlib/libm/math/e_pow.c"), ("gcc", "gcc/config/fp-bit.c"),
])
def test_runtime_sources_reject_altered_cached_inputs(tmp_path, monkeypatch, key, path):
    make_archives(tmp_path, monkeypatch)
    file = toolchain.runtime_sources(tmp_path)[key] / path
    file.write_bytes(b"changed")
    toolchain.runtime_sources.cache_clear()
    with pytest.raises(toolchain.ToolchainError, match="differs"):
        toolchain.runtime_sources(tmp_path)
    assert file.read_bytes() == b"changed"


@pytest.mark.parametrize("key, path", [
    ("newlib", "stdio.h"), ("gcc", "gcc/tconfig.h"),
])
def test_runtime_rejects_extra_files_in_include_search_path(tmp_path, monkeypatch, key, path):
    make_archives(tmp_path, monkeypatch)
    file = toolchain.runtime_sources(tmp_path)[key] / path
    file.write_bytes(b"unexpected")
    toolchain.runtime_sources.cache_clear()
    with pytest.raises(toolchain.ToolchainError, match="unexpected"):
        toolchain.runtime_sources(tmp_path)
    assert file.read_bytes() == b"unexpected"


@pytest.mark.skipif(sys.platform != "linux", reason="source cache is for Linux")
def test_runtime_does_not_follow_cache_links(tmp_path, monkeypatch):
    make_archives(tmp_path, monkeypatch)
    target = tmp_path / "outside"
    target.mkdir()
    (tmp_path / "sources").symlink_to(target, target_is_directory=True)
    with pytest.raises(toolchain.ToolchainError, match="link"):
        toolchain.runtime_sources(tmp_path)
    assert not list(target.iterdir())


@pytest.mark.parametrize("file, name, address", [
    ("eh/context.c", "__get_eh_context", 0x319258),
    ("dp.c", "dpmul", 0x31AEF8),
    ("fp.c", "fpadd", 0x31C250),
    ("frames.c", "execute_cfa_insn", 0x31D258),
    ("fixdfdi.c", "__fixdfdi", 0x32D270),
    ("main.c", "__main", 0x318A80),
])
def test_libgcc_sources_are_verified_and_match_retail(retail, runtime_tree, file, name, address):
    import kl2
    c, _, results = kl2.compile_and_check(f"src/runtime/libgcc/{file}", runtime_tree, retail, {})
    assert "gcc-2.95.2/gcc/" in c.preprocessed.read_text()
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)
    assert {r.symbol: r.address for r in results}[name] == address


def test_vu0_store_in_return_slot_and_screen_masks(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libvu0.c", runtime_tree, retail, {})
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)
    functions = {r.symbol: (r.address, r.size) for r in results}
    assert functions["sceVu0ApplyMatrix"] == (0x304B00, 44)
    assert functions["sceVu0ITOF4Vector"] == (0x304E00, 16)
    assert functions["sceVu0ClipScreen"] == (0x3056A8, 72)
    assert functions["sceVu0ClipScreen3"] == (0x3056F0, 96)
    assert retail.word(0x304E08) == 0x03E00008
    assert retail.word(0x304E0C) == 0xF8850000


def test_ee_unpacker_exponent_zero(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/runtime/softfloat/unpack.c", runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    r = by_name["__unpack_f"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x31BF88, 144)
    # A zero exponent falls through to storing class 2 even for a nonzero fraction.
    assert retail.word(0x31BFAC) == 0x24020002
    assert retail.word(0x31BFB0) == 0x03E00008
    assert retail.word(0x31BFB4) == 0xACA20000
    r = by_name["__unpack_d"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x31AB58, 156)
    assert retail.word(0x31AB80) == 0x24020002
    assert retail.word(0x31AB84) == 0x03E00008
    assert retail.word(0x31AB88) == 0xACA20000
    assert retail.word(0x31AB8C) == 0
    assert retail.word(0x31AB90) == 0x5482000F


def test_motion_compensation_and_indirect_targets(retail, runtime_tree):
    import kl2
    # D9 tag list, scratch storage, then two parallel dispatch tables.
    assert retail.word(0x3D9804) == 0x6610C0
    assert retail.word(0x3D9808) == 0x70003600
    assert [retail.word(0x3DA108 + 4 * i) for i in range(8)] == [
        0x3146E8, 0x3147F8, 0x314980, 0x314AE8, 0x314CE0, 0x314E38, 0x315008, 0x3151B8]
    assert [retail.word(0x3DA128 + 4 * i) for i in range(8)] == [
        0x314760, 0x3148B0, 0x314A30, 0x314BE0, 0x314D88, 0x314F20, 0x3150E8, 0x3152E0]
    _, _, results = kl2.compile_and_check("src/sdk/libmpeg.c", runtime_tree, retail, {})
    matched = {r.symbol: r.address for r in results if r.status == "EXACT" and not r.inline_asm}
    assert matched["_motionComp0"] == 0x313750
    assert matched["_getAllRefs"] == 0x313A88
    assert matched["_getRef0"] == 0x314138


@pytest.mark.parametrize("bad", [
    b"/* test */\n", b"/* test */\n    ptr->_bf._size = 0;\n",
    b"/* test */\n  ptr->_bf._size = 0;\n  ptr->_bf._size = 0;\n",
])
def test_ee_newlib_edits_require_a_single_matching_line(tmp_path, monkeypatch, bad):
    make_archives(tmp_path, monkeypatch, findfp=bad)
    with pytest.raises(toolchain.ToolchainError, match="findfp.c"):
        toolchain.runtime_sources(tmp_path)
    assert not (tmp_path / "sources").exists()


def test_ee_newlib_keeps_sources_and_notices_and_detects_tampering(tmp_path, monkeypatch):
    make_archives(tmp_path, monkeypatch)
    libs = toolchain.runtime_sources(tmp_path)
    src, ee = libs["newlib"], libs["ee_newlib"]
    assert ee != src
    assert (ee / "COPYING.NEWLIB").read_bytes() == (src / "COPYING.NEWLIB").read_bytes() == b"licences"
    pristine = src / "newlib/libc/stdio/findfp.c"
    prepared = ee / "libc/stdio/findfp.c"
    assert prepared.read_bytes() == b"/* test */\n\n"
    assert (ee / "libm/common/s_rint.c").read_bytes() == b"/* test */\n\tdouble w;\n"
    assert (ee / "libc/stdio/vfprintf.c").read_bytes() == (
        b"/* test */\n  CHECK_INIT (fp);\n  return _VFPRINTF_R (fp->_data, fp, fmt0, ap);\n\n")
    prepared.write_bytes(b"modified")
    toolchain.runtime_sources.cache_clear()
    with pytest.raises(toolchain.ToolchainError, match="differs"):
        toolchain.runtime_sources(tmp_path)
    assert pristine.read_bytes() == b"/* test */\n  ptr->_bf._size = 0;\n"


@pytest.mark.parametrize("path,original,modified,expected", [
    ("libc/stdio/vfprintf.c",
     "0c754ff08147f8128348dd164b8594e57f6866460c873f3087a2a239964bfa7d",
     "83ee68018ebff7a375d605b61540a75236892bfcdecb7eeb42212e38a731a9f2",
     {"__sprint": 0x322C50, "__sbprintf": 0x322C98, "vfprintf": 0x322D50,
      "_vfprintf_r": 0x322DC8, "cvt": 0x3242E0, "exponent": 0x324490}),
    ("libc/stdio/findfp.c",
     "b87f8f3eb6f4f351ee9b219ac53badc02c93345a28c16caf450f333dbed46f75",
     "2e7379a21fd0e8ddd2f9ef42bcee3c9b25fee4dc95bd56dd2636b277e214cc94",
     {"std": 0x31F0B8, "__sfmoreglue": 0x31F110, "__sfp": 0x31F180, "_cleanup_r": 0x31F260,
      "_cleanup": 0x31F270, "__sinit": 0x31F280}),
    ("libm/common/s_rint.c",
     "0f5c752eecbd0ed165336fb8bc5f9c0d2286499e9ae175d86b1429c758b72d3c",
     "2acad56b4fed50baa24f835ce9b94ace9d18595954f69ce83de4c3a55ecce7ea", {"rint": 0x30D408}),
])
def test_ee_newlib_verified_inputs_and_compiled_routines(retail, runtime_tree, path, original, modified, expected):
    import kl2
    libs = toolchain.runtime_sources(toolchain.cache_dir())
    assert hashlib.sha256((libs["newlib"] / "newlib" / path).read_bytes()).hexdigest() == original
    assert hashlib.sha256((libs["ee_newlib"] / path).read_bytes()).hexdigest() == modified
    _, _, results = kl2.compile_and_check(f"{RUNTIME}/ee/{Path(path).name}", runtime_tree, retail, {})
    assert {r.symbol: r.address for r in results} == expected
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)


def test_pure_virtual_entry_has_independent_references(retail):
    assert retail.word(0x31A450) == 0x080C6468
    assert retail.word(0x31A454) == 0
    assert [retail.word(slot) for slot in (0x3F1CA4, 0x3F1CAC, 0x3F1CB4)] == [0x31A450] * 3


@pytest.mark.parametrize("selector,address,length", [
    ("muldi3", 0x31A3F0, 96), ("divdi3", 0x318AA0, 1772), ("udivdi3", 0x31A458, 1488),
    ("moddi3", 0x32D2D0, 1640), ("umoddi3", 0x32D938, 1344),
])
def test_only_the_pinned_gnu_product_is_accepted(retail, runtime_tree, selector, address, length):
    import kl2
    src = f"src/runtime/libgcc/{selector}.c"
    c, obj, results = kl2.compile_and_check(src, runtime_tree, retail, {})
    assert len(results) == 1
    r, = results
    assert (r.symbol, r.address, r.size, r.status, r.inline_asm) == ("__" + selector, address, length, "EXACT", False)
    text = (runtime_tree / src).read_text()
    asm = c.asm.read_text()
    cpp = c.preprocessed.read_text()

    def scan(output=asm, pre=cpp, path=src, source=text):
        return compare.functions_with_inline_asm(output, obj, root=runtime_tree, preprocessed=pre,
                                                 source=source, source_path=path)

    flagged = {r.symbol}
    assert scan() == set()
    line = "300" if selector == "muldi3" else "631"
    assert scan(asm.replace(f"68,0,{line},", "68,0,299,")) == flagged
    assert scan(asm.replace("gcc/libgcc2.c", "gcc/other.c")) == flagged
    assert scan(asm.replace("multu $", "mult $")) == flagged
    assert scan(asm.replace("multu $", "multu $1,$")) == flagged
    assert scan(asm.replace("multu $", "multu $0")) == flagged
    assert scan(asm.replace("#NO_APP", "mflo $2\n#NO_APP")) == flagged
    assert scan(asm.replace("#APP", "#APP\nsync.p\n#NO_APP\n#APP")) == flagged
    assert scan(asm.replace("#APP", "#APP\n.set noreorder")) == flagged
    assert scan(pre=cpp.replace("multu %2,%3", "multu %3,%2")) == flagged
    assert scan(pre=cpp.replace('"=h"', '"=r"')) == flagged
    assert scan(pre=cpp.replace("gcc/longlong.h", "gcc/hidden.h")) == flagged
    assert scan(pre=cpp.replace("gcc/libgcc2.c", "gcc/fake.c")) == flagged
    assert scan(pre="") == flagged
    assert scan(path=f"src/sdk/{selector}.c") == flagged
    assert scan(path=f"src/take/{selector}.c") == flagged
    assert scan(path="src/runtime/libgcc/other.c") == flagged
    assert scan(source=text.replace("L_" + selector, "L_other")) == flagged
    assert scan(source="#line 1\n" + text) == flagged
    assert scan(source=text + "int extra;\n") == flagged


def test_unaudited_product_in_a_genuine_sdk_header_is_still_flagged(tmp_path, retail):
    import kl2
    header = tmp_path / "include/sdk/longlong.h"
    header.parent.mkdir(parents=True)
    header.write_text('static inline void product(void) { __asm__ volatile("multu $4,$5"); }\n')
    src = "src/sdk/muldi3.c"
    (tmp_path / src).parent.mkdir(parents=True)
    (tmp_path / src).write_text('#include <longlong.h>\nvoid __muldi3(void) { product(); }\n')
    _, _, results = kl2.compile_and_check(src, tmp_path, retail, {})
    assert results[0].inline_asm


def test_kernel_wrappers_have_an_evidenced_interface_and_one_trap(retail, runtime_tree):
    import kl2
    source = "src/sdk/syscalls.c"
    compiled, obj, results = kl2.compile_and_check(source, runtime_tree, retail, {})
    pending = {
        "FullReset", "RFU003", "ResumeIntrDispatch", "ResumeT3IntrDispatch", "DisableDispatchThread",
        "EnableDispatchThread", "JoinThread", "RFU063", "RFU073", "CreateEventFlag", "DeleteEventFlag",
        "SetEventFlag", "iSetEventFlag", "ClearEventFlag", "RFU090_iReferEventFlagStatus", "RFU091", "print",
    }
    table = {s.name: s.address for s in retail.functions if 0x327A80 <= s.address < 0x328310}
    assert len(table) == 137
    assert {r.symbol: r.address for r in results} == {k: v for k, v in table.items() if k not in pending}
    assert len(results) == 120
    assert all(r.status == "EXACT" and not r.inline_asm and r.size == 16 for r in results)
    assert compiled.asm.read_text().count("#APP") == len(results)
    assert not obj.sections[".text"].relocs
    assert retail.word(0x327A90) == 0x24030001  # ResetEE
    assert retail.word(0x327D90) == 0x2403002F  # GetThreadId
    assert retail.word(0x327ED0) == 0x2403FFBD  # iSignalSema
    assert retail.word(0x328120) == 0x24030064  # FlushCache
    for address in table.values():
        assert retail.word(address + 4) == 0x0000000C
        assert retail.word(address + 8) == 0x03E00008
        assert retail.word(address + 12) == 0


@pytest.mark.parametrize("tu,caller,address", [
    ("sifcmd", "_sceSifCmdIntrHdlr", 0x32A690), ("libgraph", "sceGsResetGraph", 0x2FF760),
])
def test_kernel_caller_register_usage(retail, runtime_tree, tu, caller, address):
    import kl2
    _, _, results = kl2.compile_and_check(f"src/sdk/{tu}.c", runtime_tree, retail, {})
    result = next(r for r in results if r.symbol == caller)
    assert (result.status, result.address, result.inline_asm) == ("EXACT", address, False)


def test_frame_registration_uses_the_constructor_and_destructor_tables(retail, runtime_tree):
    import kl2
    assert retail.word(0x331968) == 0x1000C8
    assert retail.word(0x33197C) == 0x100100
    assert [retail.word(0x331900 + i * 4) for i in range(6)] == [
        0x3DA810, 0x3DABA4, 0x3DABEC, 0x3DAFF8, 0x3DA21C, 0]
    assert retail.word(0x1000E8) == 0x24A5CA48
    _, _, results = kl2.compile_and_check("src/runtime/crt/frames.c", runtime_tree, retail, {})
    assert [(r.symbol, r.address, r.size) for r in results] == [
        ("reg_frame", 0x1000C8, 56), ("dereg_frame", 0x100100, 48)]
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)


def test_ee_context_register_access_and_aggregate_abi(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/devvu.c", runtime_tree, retail, {})
    exact = {r.symbol: r.address for r in results if r.status == "EXACT" and not r.inline_asm}
    assert exact["sceDevVu0GetCnd"] == 0x3025E0
    assert exact["sceDevVu0PutCnd"] == 0x3026C0
    assert exact["sceVu0MemWriteQ"] == 0x302860
    assert exact["sceVu0MemReadQ"] == 0x3028A0
    assert exact["sceDevVu1GetCnd"] == 0x302AB0
    assert exact["sceDevVu1PutCnd"] == 0x302C40


def test_kernel_float_sign_extension_in_return_slot(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/kprintf.c", runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    assert by_name["printfloat"].status == "EXACT"
    r = by_name["ftoi"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x3297E0, 144)
    assert retail.word(0x32983C) == 0x00652816  # dsrlv a1, a1, v1
    assert retail.word(0x329864) == 0x0005103C  # dsll32 v0, a1, 0
    assert retail.word(0x329868) == 0x03E00008
    assert retail.word(0x32986C) == 0x0002103F  # dsra32 v0, v0, 0
    assert retail.word(0x329A54) == 0x0040282D  # daddu a1, v0, zero


def test_gs_path_reset_packet_and_final_control_write(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libgraph.c", runtime_tree, retail, {})
    r = {r.symbol: r for r in results}["sceGsResetPath"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x2FF880, 104)
    assert [retail.word(a) for a in range(0x3D9520, 0x3D9540, 4)] == [
        0x01000404, 0x20000000, 0, 0x05000000, 0x06000000, 0x03000000, 0x02000000, 0x04000000,
    ]
    assert retail.word(0x2FF8DC) == 0x7CC20000
    assert retail.word(0x2FF8E0) == 0x03E00008
    assert retail.word(0x2FF8E4) == 0xAC670000


def test_iop_reboot_checks_prefix_and_both_terminators(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/iopreset.c", runtime_tree, retail, {})
    r = {r.symbol: r for r in results}["sceSifRebootIop"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x32D170, 256)
    assert retail.read(0x3F5D00, 11) == b"rom0:UDNL \0"
    assert retail.word(0x32D194) == retail.word(0x32D1BC) == 0x2483FFF5  # arg - 11
    assert retail.word(0x32D224) == 0x82020000  # lb v0, 0(s0)
    assert retail.word(0x32D22C) == 0x92030000  # lbu v1, 0(s0)
    assert retail.word(0x32D254) == 0x0C0CB3F4  # sceSifResetIop


def test_cd_init_rpc_client_and_mode(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libcdvd.c", runtime_tree, retail, {})
    r = {r.symbol: r for r in results}["sceCdInit"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x30FA50, 744)
    assert retail.word(0x30FAE4) == 0x3C020066
    assert retail.word(0x30FAEC) == 0x2451F8C8  # client at 0x65F8C8
    assert retail.word(0x30FB3C) == 0x8E220024  # client.serve
    assert retail.word(0x30FAA4) == 0x3C100066
    assert retail.word(0x30FAF4) == 0x2612F990  # mode at 0x65F990
    assert retail.word(0x30FB8C) == 0xAE13F990
    assert retail.word(0x30FBC0) == 0x0C0CAC30


def test_sif_command_initialisation_and_both_interrupt_exits(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/sifcmd.c", runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    r = by_name["sceSifInitCmd"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x32A178, 668)
    assert by_name["_sceSifCmdIntrHdlr"].status == "EXACT"
    assert retail.word(0x32A1F4) == 0xAE462898  # incoming DMA address
    assert retail.word(0x32A2A0) == retail.word(0x32A3F0) == 0x42000038  # ei
    assert retail.word(0x32A2A4) == 0x0C0CA048  # FlushCache


def test_interrupted_thread_query_in_kernel_queue_operations(retail, runtime_tree):
    import kl2
    src = "src/sdk/libkernel.c"
    c, obj, results = kl2.compile_and_check(src, runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    expected = {"iWakeupThread": (0x328E10, 148), "iSuspendThread": (0x328F28, 152)}
    for name, (address, size) in expected.items():
        r = by_name[name]
        assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, address, size)
        assert retail.word(address + 12) == 0x2403FFD1
        assert retail.word(address + 16) == 0x0000000C

    asm, pre = c.asm.read_text(), c.preprocessed.read_text()
    source = (runtime_tree / src).read_text()
    block = "addiu $3, $0, -47\nsyscall"
    assert asm.count(block) == 2

    def scan(output=asm, cpp=pre, path=src):
        return compare.functions_with_inline_asm(output, obj, root=runtime_tree, source_path=path,
                                                 source=source, preprocessed=cpp)

    flagged = set(expected)
    assert scan() == set()
    assert scan(path="src/sdk/syscalls.c") == flagged
    assert scan(cpp=pre.replace("addiu $3, $0, -47", "addiu $3, $0, 47")) == flagged
    assert scan(asm.replace("ee_syscall.h", "ee_interrupt.h")) == flagged
    for other in ("addiu $3, $0, 47\nsyscall", "addiu $3, $0, -48\nsyscall", "addiu $2, $0, -47\nsyscall",
                  "addiu $3, $4, -47\nsyscall", "syscall\naddiu $3, $0, -47", block + " 1",
                  block + "\nsync", block + "\n" + block, block + "\n#NO_APP\n#APP\n" + block):
        assert scan(asm.replace(block, other)) == flagged


MMIO_PORTS = [
    # LUI, ORI, complete address, compiler-selected GPR
    (0x30007C, 0x300084, 0x10009000, 3),  # ee_d1_chcr
    (0x300094, 0x30009C, 0x10009030, 3),  # ee_d1_tadr
    (0x3000AC, 0x3000B4, 0x10009010, 3),  # ee_d1_madr
    (0x3000C4, 0x3000CC, 0x10009020, 3),  # ee_d1_qwc
    (0x3000DC, 0x3000E4, 0x1000A000, 3),  # ee_d2_chcr
    (0x3000F4, 0x3000FC, 0x1000A030, 3),  # ee_d2_tadr
    (0x30010C, 0x300114, 0x1000A010, 3),  # ee_d2_madr
    (0x300124, 0x30012C, 0x1000A020, 3),  # ee_d2_qwc
    (0x30013C, 0x300144, 0x10003C00, 3),  # ee_vif1_stat
    (0x300154, 0x30015C, 0x10003020, 3),  # ee_gif_stat
    (0x300DCC, 0x300DD4, 0x12001040, 3),  # ee_gs_busdir
    (0x301C60, 0x301C68, 0x1000E060, 2),  # ee_d_stadr
    (0x302D88, 0x302D90, 0x10003000, 2),  # ee_gif_ctrl
    (0x302DA0, 0x302DA8, 0x10003000, 3),  # ee_gif_ctrl
    (0x30304C, 0x303054, 0x10003820, 3),  # ee_vif0_err
    (0x30311C, 0x303124, 0x10003820, 3),  # ee_vif0_err
    (0x303130, 0x303134, 0x10003820, 3),  # ee_vif0_err
    (0x303194, 0x30319C, 0x10003840, 2),  # ee_vif0_cycle
    (0x30337C, 0x303384, 0x10003C20, 3),  # ee_vif1_err
    (0x30344C, 0x303454, 0x10003C20, 3),  # ee_vif1_err
    (0x303460, 0x303464, 0x10003C20, 3),  # ee_vif1_err
    (0x3034C4, 0x3034CC, 0x10003C40, 2),  # ee_vif1_cycle
    (0x312028, 0x312030, 0x1000B420, 3),  # ee_d4_qwc
    (0x312E64, 0x312E6C, 0x1000B400, 3),  # ee_d4_chcr
    (0x313464, 0x313468, 0x10002000, 2),  # ee_ipu_cmd
    (0x313498, 0x3134A0, 0x1000B400, 2),  # ee_d4_chcr
    (0x316234, 0x316238, 0x1000B000, 3),  # ee_d3_chcr
    (0x318718, 0x318720, 0x1000E010, 2),  # ee_d_stat
    (0x3296E4, 0x3296EC, 0x1000F180, 3),  # ee_sio_txfifo
]


def test_mmio_operands_and_gif_reset_callers(retail):
    for hi, lo, address, reg in MMIO_PORTS:
        assert retail.word(hi) == 0x3C000000 | reg << 16 | address >> 16
        assert retail.word(lo) == 0x34000000 | reg << 21 | reg << 16 | (address & 0xFFFF)
    # The next call is VIF1 reset in all nine cases. Neither delay slot consumes v0.
    for pc in (0x100E18, 0x101270, 0x17B50C, 0x18FC50, 0x1A410C, 0x2060D8, 0x216D2C, 0x2176FC, 0x21C5E4):
        assert retail.word(pc) == 0x0C0C0B62
        assert retail.word(pc + 4) in (0, 0x26108BC8)
        assert retail.word(pc + 8) == 0x0C0C0CDC
        assert retail.word(pc + 12) == 0


@pytest.mark.parametrize("module,ports", [
    ("libdma", 1), ("libgraph", 11), ("libkernel", 1), ("devgif", 2), ("devvif", 8), ("libmpeg", 6),
])
def test_mmio_fixed_ports_are_the_only_audited_ori_blocks(retail, runtime_tree, module, ports):
    import kl2
    src = f"src/sdk/{module}.c"
    c, obj, results = kl2.compile_and_check(src, runtime_tree, retail, {})
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)
    asm = c.asm.read_text()
    assert sum(block.split("#NO_APP")[0].strip().startswith("ori $")
               for block in asm.split("#APP")[1:]) == ports
    if module != "devgif":
        return

    source = (runtime_tree / src).read_text()
    pre = c.preprocessed.read_text()

    def scan(output=asm, cpp=pre, path=src):
        return compare.functions_with_inline_asm(output, obj, root=runtime_tree, source_path=path,
                                                 source=source, preprocessed=cpp)

    flagged = {"sceDevGifReset", "sceDevGifPause"}
    assert scan() == set()
    assert scan(path="src/take/other.c") == flagged
    assert scan(asm.replace("/ee_mmio.h", "/ee_sync.h")) == flagged
    for old, new in (("0x10000000", "0x12000000"), ("0x3000", "0x3004"),
                     ("ee_gif_ctrl(void)", "ee_gif_ctrl(u32 offset)"),
                     ("return p;", "return p + 1;"), ("+r", "=r")):
        assert scan(cpp=pre.replace(old, new)) == flagged
    instruction = "ori $2, $2, 0x3000"
    for other in ("ori $2, $3, 0x3000", "ori $4, $4, 0x3000", "ori $2, $2, 0x3820",
                  "addiu $2, $2, 0x3000", instruction + "\nsync", instruction + "\n" + instruction,
                  ".set noreorder\n" + instruction, instruction + "; sw $2, 0($4)"):
        assert scan(asm.replace(instruction, other)) == {"sceDevGifReset"}


def test_vsync2_flag_poll_and_saved_result(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libkernel.c", runtime_tree, retail, {})
    r = {r.symbol: r for r in results}["VSync2"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x328360, 96)
    assert retail.word(0x32836C) == 0x0C0CA084
    assert retail.word(0x32838C) == 0x8C42F000
    assert retail.word(0x3283B4) == 0xDFA20008


CD_PUBLICATIONS = [
    # Routine, final state store, SignalSema call, semaphore load in the delay slot
    ("cdvd_exit", 0x30E490, 0x30E498, 0x8E049790),
    ("sceCdReadChain", 0x30EEFC, 0x30EF00, 0x8C449788),
    ("sceCdRead", 0x30F0CC, 0x30F0D0, 0x8C449788),
    ("sceCdReadIOPm", 0x30F210, 0x30F214, 0x8C449788),
    ("sceCdGetToc", 0x30F30C, 0x30F314, 0x8C449788),
    ("sceCdSeek", 0x30F598, 0x30F59C, 0x8C449788),
    ("sceCdStandby", 0x30F648, 0x30F64C, 0x8C449788),
    ("sceCdStop", 0x30F6F8, 0x30F6FC, 0x8C449788),
    ("sceCdPause", 0x30F7A8, 0x30F7AC, 0x8C449788),
    ("sceCdBreak", 0x30FFB4, 0x30FFBC, 0x8C44978C),
]


def test_cd_publication_before_signalling(retail, runtime_tree):
    import kl2
    src = "src/sdk/libcdvd.c"
    c, obj, results = kl2.compile_and_check(src, runtime_tree, retail, {})
    assert len(results) == 48
    assert all(r.status == "EXACT" and not r.inline_asm for r in results)
    for name, store, signal, load in CD_PUBLICATIONS:
        r = next(r for r in results if r.symbol == name)
        assert r.address <= store < signal < r.address + r.size - 4
        assert retail.word(store) >> 26 == 43  # sw
        assert retail.word(signal) == 0x0C0C9FB0
        assert retail.word(signal + 4) == load
    assert retail.word(0x30FCC8) == 0x0C0C391C  # jal cdvd_exit
    assert retail.word(0x30E4D4) == 0x27BD0020  # release the old frame
    assert retail.word(0x30E4EC) == 0x27BDFFC0  # allocate a separate frame for MSF conversion

    asm = c.asm.read_text()
    pre = c.preprocessed.read_text()
    text = (runtime_tree / src).read_text()
    block = "#APP\n #NO_APP"
    assert asm.count(block) == asm.count("#APP") == len(CD_PUBLICATIONS)

    def scan(output=asm, cpp=pre, path=src):
        return compare.functions_with_inline_asm(output, obj, root=runtime_tree, source_path=path,
                                                 source=text, preprocessed=cpp)

    flagged = {item[0] for item in CD_PUBLICATIONS}
    assert scan() == set()
    assert scan(path="src/sdk/other.c") == flagged
    assert scan(asm.replace("ee_cd_publish.h", "ee_sync.h")) == flagged
    assert scan(asm.replace("68,0,9,", "68,0,8,")) == flagged
    assert scan(cpp=pre.replace('"m"(*id)', '')) == flagged
    assert scan(cpp=pre.replace('"m"(*id)', '"r"(id)')) == flagged
    assert scan(cpp=pre.replace('"memory"', '"cc"')) == flagged
    assert scan(cpp=pre.replace("cdPublishBeforeSignal(&ncmd_semid);",
                                "cdPublishBeforeSignal(&cb_semid);")) == flagged - {"cdvd_exit", "sceCdBreak"}
    assert scan(cpp=pre.replace("SignalSema(_sceCd_scmd_semid);", "SignalSema(cb_semid);")) == {"sceCdBreak"}
    for extra in ("sync", "nop", ".set noreorder", "sw $2, 0($4)", "#NO_APP\n #APP"):
        assert scan(asm.replace(block, "#APP\n " + extra + "\n #NO_APP")) == flagged


def test_cd_publication_rejects_other_semaphore_with_identical_code(retail, runtime_tree, tmp_path):
    import kl2
    src = "src/sdk/libcdvd.c"
    shutil.copytree(runtime_tree / "include", tmp_path / "include")
    target = tmp_path / src
    target.parent.mkdir(parents=True)
    text = (runtime_tree / src).read_text()
    assert text.count("cdPublishBeforeSignal(&cb_semid);") == 1
    target.write_text(text.replace("cdPublishBeforeSignal(&cb_semid);", "cdPublishBeforeSignal(&sceCdCbfunc_num);"))
    _, _, results = kl2.compile_and_check(src, tmp_path, retail, {})
    assert len(results) == 48 and all(r.status == "EXACT" for r in results)
    assert {r.symbol for r in results if r.inline_asm} == {"cdvd_exit"}


def test_vu_transpose_retail_sites(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libvu0.c", runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    words = [0x71286488, 0x71286CA8, 0x716A7488, 0x716A7CA8,
             0x71CC4389, 0x718E4BA9, 0x71ED5389, 0x71AF5BA9]
    for name, entry, size, start, count in (
        ("sceVu0TransposeMatrix", 0x304BF8, 68, 0x304C08, 8),
        ("sceVu0InversMatrix", 0x304C40, 108, 0x304C60, 7),
    ):
        r = by_name[name]
        assert (r.address, r.size, r.status) == (entry, size, "EXACT")
        assert [retail.word(start + 4 * i) for i in range(count)] == words[:count]
    assert len(results) == 35 and not any(r.inline_asm for r in results)


def test_vu_transpose_rejects_other_operands_sites_and_contexts(retail, runtime_tree, tmp_path):
    import kl2
    src = "src/sdk/libvu0.c"
    c, obj, _ = kl2.compile_and_check(src, runtime_tree, retail, {})
    asm = c.asm.read_text()
    pre = c.preprocessed.read_text()
    text = (runtime_tree / src).read_text()
    transpose, inverse = "sceVu0TransposeMatrix", "sceVu0InversMatrix"

    def scan(output=asm, cpp=pre, path=src, source=text, root=runtime_tree):
        return compare.functions_with_inline_asm(output, obj, root=root, source_path=path,
                                                 source=source, preprocessed=cpp)

    first = "pextlw $12, $9, $8"
    last = "pcpyud $11, $13, $15"
    assert asm.count(first) == 2 and asm.count(last) == 1
    for other in ("pextlw $12, $8, $9", "pextlw $13, $9, $8", "pextuw $12, $9, $8",
                  first + "\nsync", first + "\n" + first, first + "; nop", "sync"):
        assert transpose in scan(asm.replace(first, other, 1))
    assert transpose in scan(asm.replace("68,0,330,", "68,0,332,", 1))
    assert transpose in scan(asm.replace("ee_vu0_vectors.h", "ee_vu0_geometry.h"))
    # Even a genuine line and operand triple for the eighth operation is invalid in the inverse.
    extra = ".stabn 68,0,352,$LM56\n #APP\n\t" + last + "\n #NO_APP\n"
    marker = ".stabn 68,0,338,"
    assert marker in asm and inverse in scan(asm.replace(marker, extra + marker))
    start = ".stabn 68,0,330,"
    assert start in asm and transpose in scan(asm.replace(start, extra + start, 1))
    assert transpose in scan(asm.replace(" #APP\n\t" + last + "\n #NO_APP", ""))
    assert "other" in scan(asm.replace(transpose, "other"))
    for path in ("src/sdk/other.c", "src/take/libvu0.c"):
        assert {transpose, inverse} <= scan(path=path)
    for old, new in (("ee_transpose_columns(out, src, 0)", "ee_transpose_columns(out, src, 1)"),
                     ('"r" (y), "r" (x)', '"r" (x), "r" (y)'), ('x __asm__("$8")', 'x __asm__("$9")'),
                     ("void ee_transpose_columns(", "void other_helper(")):
        assert old in pre and transpose in scan(cpp=pre.replace(old, new))
    assert inverse in scan(source=text.replace("ee_transpose_columns(out, src, 1)", "other(out, src, 1)"))

    # Leave STABS and the expansion intact, change only the physical helper.
    header = "include/sdk/ee_vu0_vectors.h"
    target = tmp_path / header
    shutil.copytree(runtime_tree / "include", tmp_path / "include")
    target.write_text((runtime_tree / header).read_text().replace("void ee_transpose_columns(", "void other("))
    assert {transpose, inverse} <= scan(asm.replace(str(runtime_tree), str(tmp_path)),
                                       pre.replace(str(runtime_tree), str(tmp_path)), root=tmp_path)


def test_vu_projection_and_reset_delay_slots(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libvu0.c", runtime_tree, retail, {})
    by_name = {r.symbol: r for r in results}
    for name, address, size in (("sceVu0RotTransPers", 0x3055F8, 68), ("sceVpu0Reset", 0x3057E0, 92)):
        r = by_name[name]
        assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, address, size)
    assert retail.word(0x305628) == 0x10E00002
    assert retail.word(0x30562C) == 0x4BEA497D  # vftoi4 in branch slot
    assert retail.word(0x305808) == 0x4848E000  # FBRST in t0
    assert retail.word(0x305838) == 0x7CA30000  # second FIFO write in return slot
    assert [retail.word(a) for a in range(0x3D9660, 0x3D9680, 4)] == [
        0x01000404, 0x20000000, 0, 0x05000000, 0x04000000, 0, 0, 0,
    ]


def test_vsync_final_acknowledgement(retail, runtime_tree):
    import kl2
    _, _, results = kl2.compile_and_check("src/sdk/libkernel.c", runtime_tree, retail, {})
    r = {r.symbol: r for r in results}["VSync"]
    assert (r.status, r.inline_asm, r.address, r.size) == ("EXACT", False, 0x328320, 64)
    assert retail.word(0x328350) == 0x24020004
    assert retail.word(0x328354) == 0x3C011001  # at is live only through this return
    assert retail.word(0x328358) == 0x03E00008
    assert retail.word(0x32835C) == 0xAC22F000
