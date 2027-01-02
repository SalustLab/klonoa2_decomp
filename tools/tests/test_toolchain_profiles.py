"""Only a measured library may depart from the normal language flags."""

import subprocess
from pathlib import Path

import pytest

from kl2lib import toolchain


@pytest.mark.parametrize("source, flags", [
    ("src/runtime/crt/frames.c", ["-O1", "-fno-omit-frame-pointer", "-fexceptions", "-gstabs"]),
    ("src/runtime/crt/exit.c", ["-O1", "-gstabs"]),
    ("src/abe/frames.c", ["-O1", "-gstabs"]),
    ("src/runtime/cxx/delete.cc", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/cxx/exception.cc", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/cxx/rtti.cc", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/cxx/typeinfo.cc", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/softfloat/unpack.c", ["-O2", "-G0", "-gstabs"]),
    ("src/take/unpack.c", ["-O1", "-gstabs"]),
    ("src/taka/rtti.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/sdk/devgif.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/devvif.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/devvu.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/iopheap.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/iopreset.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/kprintf.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libcdvd.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libdma.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libfile.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libgraph.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libipu.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libkernel.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libmc.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libmpeg.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libpad.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libsdr.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libsdr_stream.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/libvu0.c", ["-O2", "-G0", "-gstabs", "-Wa,-O2"]),
    ("src/sdk/loadfile.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/sifcmd.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/sifrpc.c", ["-O2", "-G0", "-gstabs"]),
    ("src/sdk/syscalls.c", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/libgcc/eh/context.c", ["-O2", "-G0", "-gstabs", "-fexceptions"]),
    ("src/runtime/libgcc/eh/context.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/runtime/libgcc/extra/context.c", ["-O1", "-gstabs"]),
    ("src/runtime/libgcc/frames.c", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/libgcc/dp.c", ["-O2", "-G0", "-gstabs"]),
    ("src/runtime/libgcc/dp.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/runtime/libgcc_other/fp.c", ["-O1", "-gstabs"]),
    ("src/abe/libgcc/dp.c", ["-O1", "-gstabs"]),
    ("src/runtime/newlib/ee/findfp.c", ["-O2", "-G0", "-fno-builtin", "-gstabs"]),
    ("src/runtime/newlib/ee/vfprintf.c", ["-O2", "-G0", "-fno-builtin", "-gstabs"]),
    ("src/runtime/newlib/ee/s_rint.c", ["-O2", "-G0", "-fno-builtin", "-gstabs"]),
    ("src/runtime/newlib/ee/extra/file.c", ["-O1", "-gstabs"]),
    ("src/runtime/newlib/libc/qsort.c", ["-O2", "-G0", "-fno-builtin", "-gstabs"]),
    ("src/runtime/newlib/libm/e_log.c", ["-O2", "-G0", "-fno-builtin", "-gstabs"]),
    ("src/abe/newlib/libc/qsort.c", ["-O1", "-gstabs"]),
    ("src/runtime/newlib/libc.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/runtime/newlib/libm/test.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/runtime/newlib/libc_extra/qsort.c", ["-O1", "-gstabs"]),
    ("src/abe/ab_access.c", ["-O1", "-gstabs"]),
    ("src/taka/taka_spr.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
    ("src/nakano/libpad.c", ["-O1", "-gstabs"]),
    ("src/sdk/libpad_extra.c", ["-O1", "-gstabs"]),
    ("src/sdk/libpad.cc", ["-O2", "-gstabs", "-fno-exceptions"]),
])
def test_compiler_and_preprocessor_use_the_same_library_flags(tmp_path, monkeypatch, source, flags):
    compiler = tmp_path / "bin" / "ee-gcc"
    compiler.parent.mkdir()
    compiler.touch()
    monkeypatch.setattr(toolchain, "compiler_dir", lambda: tmp_path)
    monkeypatch.setattr(toolchain, "cache_dir", lambda: tmp_path)
    monkeypatch.setattr(toolchain, "runtime_sources",
                        lambda cache: {"newlib": cache / "external", "gcc": cache / "gcc", "ee_newlib": cache / "ee"}, raising=False)
    calls = []

    def invoke(argv, **kwargs):
        calls.append(argv)
        Path(argv[argv.index("-o") + 1]).touch()
        return subprocess.CompletedProcess(argv, 0, "", "")

    monkeypatch.setattr(subprocess, "run", invoke)
    toolchain.compile_source(tmp_path, source, tmp_path)
    assert [argv[1] for argv in calls] == ["-c", "-E"]
    for argv in calls:
        assert argv[2:argv.index("-DSCE")] == flags
        assert "-DRETAIL" in argv
        assert str(tmp_path / source) in argv
        adapted = source in {"src/runtime/newlib/ee/findfp.c", "src/runtime/newlib/ee/vfprintf.c",
                             "src/runtime/newlib/ee/s_rint.c"}
        assert (f"-I{tmp_path}/ee" in argv) is adapted
        assert (f"-I{tmp_path}/external/newlib/libc/stdio" in argv) is adapted
        external = adapted or source in {"src/runtime/newlib/libc/qsort.c", "src/runtime/newlib/libm/e_log.c"}
        assert ("-D_COMPILING_NEWLIB" in argv) is external
        assert ("-DMISSING_SYSCALL_NAMES" in argv) is external
        assert (f"-I{tmp_path}/external" in argv) is external
        libgcc = source in {"src/runtime/libgcc/frames.c", "src/runtime/libgcc/dp.c",
                            "src/runtime/libgcc/eh/context.c"}
        assert (f"-I{tmp_path}/gcc" in argv) is libgcc
        assert (f"-I{tmp_path}/src/runtime/libgcc" in argv) is libgcc
        assert (f"-I{tmp_path}/include/sdk" in argv) is (not external and not libgcc)
    # The auxiliary Gold pass must reuse the entire invocation profile,
    # including wrapper include order, without mutating the checker flags.
    options = toolchain.compiler_options(tmp_path, source)
    assert calls[0][2:calls[0].index("-save-temps")] == options == calls[1][2:-3]
    options.append("-ffunction-sections")
    assert "-ffunction-sections" not in toolchain.compiler_options(tmp_path, source)
