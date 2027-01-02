"""Compiler setup and invocation (Linux only: the compiler is a 32-bit Linux binary)."""

import hashlib
import io
import os
import re
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request
from dataclasses import dataclass
from functools import cache
from pathlib import Path

COMPILER = "ee-gcc2.9-991111-01"
GCC_LIB = "lib/gcc-lib/ee/2.9-ee-991111-01"

# Every download is pinned; setup refuses a file with another hash.
DOWNLOADS = {
    "compiler": ("https://github.com/decompme/compilers/releases/download/compilers/ee-gcc2.9-991111-01.tar.xz",
                 "ed684fd98f89d36b0121caab311052089103e3b36241fcef4338cc9ea41c75b8"),
    "newlib": ("https://sourceware.org/pub/newlib/newlib-1.8.2.tar.gz",
               "e52667ed78595dd1919f4a303f8b658b1d57b926e085e8021851b279143cf3ef"),
    "gcc": ("https://ftp.gnu.org/gnu/gcc/gcc-2.95.2/gcc-core-2.95.2.tar.gz",
            "65e68d39ba3f2a6b23431ee361b62fe0103b35c3ccaa818d174ace80dfc587b1"),
}
GCC_HEADERS = ["stddef.h", "stdarg.h", "varargs.h", "va-mips.h", "proto.h", "stdbool.h", "iso646.h"]

# The CMake build's options (CMakeLists.txt, with -DKL2_RETAIL=ON as in CI); include/sdk stands in
# for the SDK include directories, which CMake also searches first. -G8 is the compiler default.
FLAGS = {".c": ["-O1", "-gstabs"], ".cc": ["-O2", "-gstabs", "-fno-exceptions"]}
# Retail library objects were built separately. Each entry covers a whole library,
# never an individual routine. See docs/toolchain.md for the measurements.
LIBRARY_FLAGS = {
    "src/runtime/crt/frames.c": ["-O1", "-fno-omit-frame-pointer", "-fexceptions", "-gstabs"],
    "src/runtime/cxx/delete.cc": ["-O2", "-G0", "-gstabs"],
    "src/runtime/cxx/exception.cc": ["-O2", "-G0", "-gstabs"],
    "src/runtime/cxx/rtti.cc": ["-O2", "-G0", "-gstabs"],
    "src/runtime/cxx/typeinfo.cc": ["-O2", "-G0", "-gstabs"],
    "src/runtime/softfloat/unpack.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/devgif.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/devvif.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/devvu.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/iopheap.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/iopreset.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/kprintf.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libcdvd.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libdma.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libfile.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libgraph.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libipu.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libkernel.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libmc.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libmpeg.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libpad.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libsdr.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libsdr_stream.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/libvu0.c": ["-O2", "-G0", "-gstabs", "-Wa,-O2"],
    "src/sdk/loadfile.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/sifcmd.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/sifrpc.c": ["-O2", "-G0", "-gstabs"],
    "src/sdk/syscalls.c": ["-O2", "-G0", "-gstabs"],
}
EE_NEWLIB_DIR = Path("src/runtime/newlib/ee")
NEWLIB_DIRS = {Path("src/runtime/newlib/libc"), Path("src/runtime/newlib/libm"), EE_NEWLIB_DIR}
LIBGCC_DIR = Path("src/runtime/libgcc")
# The original GCC Makefile builds LIB2FUNCS_EH with -fexceptions.
LIBGCC_FLAGS = {
    LIBGCC_DIR: ["-O2", "-G0", "-gstabs"],
    LIBGCC_DIR / "eh": ["-O2", "-G0", "-gstabs", "-fexceptions"],
}
NEWLIB_FLAGS = ["-O2", "-G0", "-fno-builtin", "-gstabs"]
DEFINES = ["-DSCE", "-DRETAIL"]
INCLUDE_DIRS = ["include/sdk", "include", "src"]

# int f(int a, int b) { return a + b; } -> jr $ra / addu $v0, $a0, $a1
SELF_TEST = ("int f(int a, int b) { return a + b; }\n", bytes.fromhex("0800e00321108500"))


class ToolchainError(Exception):
    """The environment cannot compile: missing compiler, library or tool."""


class CompileError(ToolchainError):
    """The compiler rejected one source file, or did not finish it."""


def cache_dir() -> Path:
    return Path(os.environ.get("KL2_CACHE", Path.home() / ".cache" / "kl2"))


def compiler_dir() -> Path:
    return cache_dir() / "toolchain" / COMPILER


def _download(key: str, dest_dir: Path) -> Path:
    url, sha256 = DOWNLOADS[key]
    dest = dest_dir / url.rsplit("/", 1)[1]
    if not dest.exists() or hashlib.sha256(dest.read_bytes()).hexdigest() != sha256:
        print(f"downloading {url}")
        tmp = dest.with_suffix(".part")
        try:
            urllib.request.urlretrieve(url, tmp)
        except OSError as e:
            raise ToolchainError(f"cannot download {url} ({e}); without direct internet access, set HTTPS_PROXY "
                                 f"or place the file in {dest_dir} yourself (it is checked by SHA-256)") from e
        got = hashlib.sha256(tmp.read_bytes()).hexdigest()
        if got != sha256:
            tmp.unlink()
            raise ToolchainError(f"{url}: SHA-256 {got}, expected {sha256}")
        tmp.replace(dest)
    return dest


def _extract_members(archive: Path, prefix: str, dest: Path):
    """Extract the files under `prefix` (an archive directory) into dest, flattened to that directory."""
    with tarfile.open(archive) as t:
        for m in t.getmembers():
            if m.isfile() and m.name.startswith(prefix):
                rel = m.name[len(prefix):]
                out = dest / rel
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_bytes(t.extractfile(m).read())


# The public releases also supply the runtime implementations. Keep them
# outside the checkout, with the original headers and distribution notices.
RUNTIME_RELEASES = {"newlib": "newlib-1.8.2", "gcc": "gcc-2.95.2"}
GCC_INPUTS = {
    "COPYING", "COPYING.LIB", "gcc/COPYING", "gcc/COPYING.LIB",
    "gcc/config/fp-bit.c", "gcc/libgcc2.c", "gcc/frame.c", "gcc/frame.h",
    "gcc/defaults.h", "gcc/dwarf2.h", "gcc/eh-common.h", "gcc/gbl-ctors.h", "gcc/gthr.h",
    "gcc/gthr-single.h", "gcc/longlong.h", "gcc/machmode.h", "gcc/machmode.def",
}
NEWLIB_INPUT = re.compile(r"COPYING(?:\.LIB|\.NEWLIB)?|newlib/(?:libm/(?:math|common)|"
                          r"libc/(?:errno|locale|reent|signal|stdio|stdlib|string))/[\w.-]+\.[ch]")
NEWLIB_GCC_HEADERS = {"gcc/glimits.h": "limits.h", "gcc/config/float-i64.h": "float.h"}


def _runtime_files(cache_path: Path, key: str):
    """Read only ordinary files at known paths from the exact bytes that passed SHA-256."""
    url, digest = DOWNLOADS[key]
    path = cache_path / "downloads" / url.rsplit("/", 1)[-1]
    if not path.is_file() or hashlib.sha256(raw := path.read_bytes()).hexdigest() != digest:
        raise ToolchainError(f"{path} missing or wrong SHA-256; run tools/kl2.py setup")
    prefix = RUNTIME_RELEASES[key] + "/"
    with tarfile.open(fileobj=io.BytesIO(raw)) as archive:
        for member in archive:
            if not member.isfile() or not member.name.startswith(prefix):
                continue
            name = member.name[len(prefix):]
            if key == "gcc" and name in NEWLIB_GCC_HEADERS:
                yield "newlib", NEWLIB_GCC_HEADERS[name], archive.extractfile(member).read()
            elif (key == "gcc" and name in GCC_INPUTS) or (key == "newlib" and NEWLIB_INPUT.fullmatch(name)):
                yield key, name, archive.extractfile(member).read()


# Apply only to in-memory copies from the verified archive. Keep the release
# files intact for the other wrappers. See docs/toolchain.md for the evidence.
EE_NEWLIB_EDITS = {
    "libc/stdio/vfprintf.c": [
        (b"\tCHECK_INIT (fp);", b""),
        (b"  return _VFPRINTF_R (fp->_data, fp, fmt0, ap);",
         b"  CHECK_INIT (fp);\n  return _VFPRINTF_R (fp->_data, fp, fmt0, ap);"),
    ],
    "libc/stdio/findfp.c": [(b"  ptr->_bf._size = 0;", b"")],
    "libm/common/s_rint.c": [(b"\tvolatile double w;", b"\tdouble w;")],
}


def _ee_newlib_copies(files: dict[Path, bytes], original: Path, dest: Path) -> None:
    files[dest / "COPYING.NEWLIB"] = files[original / "COPYING.NEWLIB"]
    for name, edits in EE_NEWLIB_EDITS.items():
        lines = files[original / "newlib" / name].split(b"\n")
        for old, new in edits:
            if lines.count(old) != 1:
                raise ToolchainError(f"expected exactly one matching source line in {name}")
            lines[lines.index(old)] = new
        files[dest / name] = b"\n".join(lines)


@cache
def runtime_sources(cache_path: Path) -> dict[str, Path]:
    """Validate the offline source trees once per invocation, including on old installs."""
    cache_path = cache_path.resolve()
    roots = {k: cache_path / "sources" / release for k, release in RUNTIME_RELEASES.items()}
    files = {roots[lib] / name: data for key in roots
             for lib, name, data in _runtime_files(cache_path, key)}
    roots["ee_newlib"] = cache_path / "sources" / ("ee-" + RUNTIME_RELEASES["newlib"])
    _ee_newlib_copies(files, roots["newlib"], roots["ee_newlib"])
    # An unlisted header in an -I directory could shadow a toolchain header.
    for root in roots.values():
        if root.resolve() != root:
            raise ToolchainError(f"unexpected link in runtime cache: {root}")
        for dest in root.rglob("*"):
            if dest.is_symlink() or (not dest.is_dir() and dest not in files):
                raise ToolchainError(f"unexpected file or link in runtime cache: {dest}")
    for dest, data in files.items():
        if dest.exists():
            if not dest.is_file() or dest.read_bytes() != data:
                raise ToolchainError(f"cached file differs from the pinned archive: {dest}")
            continue
        dest.parent.mkdir(parents=True, exist_ok=True)
        # A parallel invocation must see either the full file or no file.
        with tempfile.NamedTemporaryFile(dir=cache_path, delete=False) as tmp:
            tmp.write(data)
        Path(tmp.name).replace(dest)
    return roots


def install() -> Path:
    """Install the compiler with era headers (public newlib 1.8.2 + GCC 2.95.2) into the cache."""
    target = compiler_dir()
    stamp = target / "kl2-installed"
    expected = "\n".join(f"{k} {v[1]}" for k, v in sorted(DOWNLOADS.items())) + "\n"
    downloads = cache_dir() / "downloads"
    downloads.mkdir(parents=True, exist_ok=True)
    if stamp.exists() and stamp.read_text() == expected:
        for key in ("newlib", "gcc"):
            _download(key, downloads)
        runtime_sources(cache_dir())
        return target
    archives = {k: _download(k, downloads) for k in DOWNLOADS}
    if target.exists():
        shutil.rmtree(target)
    target.mkdir(parents=True)
    with tarfile.open(archives["compiler"]) as t:
        t.extractall(target, filter="tar")
    _extract_members(archives["newlib"], "newlib-1.8.2/newlib/libc/include/", target / "ee" / "include")
    with tarfile.open(archives["gcc"]) as t:
        for name in GCC_HEADERS:
            out = target / GCC_LIB / "include" / name
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(t.extractfile(f"gcc-2.95.2/gcc/ginclude/{name}").read())
    for exe in ["bin/ee-gcc", "ee/bin/as", f"{GCC_LIB}/cc1", f"{GCC_LIB}/cc1plus", f"{GCC_LIB}/cpp"]:
        (target / exe).chmod(0o755)
    runtime_sources(cache_dir())
    stamp.write_text(expected)
    return target


def self_test() -> str:
    """Compile a known function and check the bytes; proves the host can run the compiler."""
    src, expected = SELF_TEST
    if not Path("/lib/ld-linux.so.2").exists():  # the compiler's ELF interpreter
        raise ToolchainError("the compiler is a 32-bit Linux program: install the 32-bit C library "
                             "(Debian/Ubuntu: sudo dpkg --add-architecture i386 && sudo apt-get install libc6:i386)")
    with tempfile.TemporaryDirectory(dir=cache_dir()) as tmp:
        c = Path(tmp) / "t.c"
        c.write_text(src)
        run = subprocess.run([str(compiler_dir() / "bin" / "ee-gcc"), "-c", "-O1", "t.c", "-o", "t.o"],
                             cwd=tmp, capture_output=True, text=True, timeout=60)
        if run.returncode != 0:
            raise ToolchainError(f"self-test compile failed: {run.stderr.strip()}")
        obj = (Path(tmp) / "t.o").read_bytes()
    if expected not in obj:
        raise ToolchainError("self-test: compiled bytes differ from the expected jr $ra / addu")
    return "compiler self-test OK"


# --- Compiling repository sources ---------------------------------------------------------------

@dataclass
class Compiled:
    source: str        # repository-relative path
    obj: Path
    asm: Path          # compiler output (.s), kept by -save-temps
    preprocessed: Path  # .i (or .ii), useful as m2c/permuter context


def _needs_mirror(repo: Path) -> bool:
    # The 1999 binaries use 32-bit stat(); 64-bit inode numbers (WSL /mnt/*) make them fail with EOVERFLOW.
    return os.stat(repo / "src").st_ino > 0xFFFFFFFF


def build_root(repo: Path) -> Path:
    """Directory the compiler reads sources from: the repo itself, or an rsync mirror on a Linux filesystem."""
    if not _needs_mirror(repo):
        return repo
    if shutil.which("rsync") is None:
        raise ToolchainError("this checkout is on a Windows drive, which the compiler cannot read directly: "
                             "install rsync (Debian/Ubuntu: sudo apt-get install rsync)")
    key = hashlib.sha1(str(repo.resolve()).encode()).hexdigest()[:12]
    root = cache_dir() / "mirror" / key
    root.mkdir(parents=True, exist_ok=True)
    for sub in ("include", "src"):
        # --checksum: judged by size and whole-second time, a same-size edit within a second is skipped (measured)
        r = subprocess.run(["rsync", "-a", "--checksum", "--delete", f"{repo / sub}/", f"{root / sub}/"],
                           capture_output=True, text=True)
        if r.returncode != 0:
            raise ToolchainError(f"rsync failed: {r.stderr.strip()}")
    return root


def compiler_options(root: Path, source: str) -> list[str]:
    """The same profile for preprocessing, checker objects and experimental section builds."""
    ext = Path(source).suffix
    flags = LIBRARY_FLAGS.get(Path(source).as_posix(), FLAGS[ext])
    includes = [f"-I{root / d}" for d in INCLUDE_DIRS]
    if ext == ".c" and Path(source).parent in NEWLIB_DIRS:
        sources = runtime_sources(cache_dir())
        lib = sources["newlib"]
        flags = NEWLIB_FLAGS
        includes = ["-D_COMPILING_NEWLIB", "-DMISSING_SYSCALL_NAMES", f"-I{lib}",
                    f"-I{lib}/newlib/libm/common", f"-I{lib}/newlib/libm/math"]
        if Path(source).parent == EE_NEWLIB_DIR:
            includes += [f"-I{sources['ee_newlib']}", f"-I{lib}/newlib/libc/stdio"]
    elif ext == ".c" and Path(source).parent in LIBGCC_FLAGS:
        lib = runtime_sources(cache_dir())["gcc"]
        flags = LIBGCC_FLAGS[Path(source).parent]
        includes = [f"-I{lib}", f"-I{root / LIBGCC_DIR}"]
    return [*flags, *DEFINES, *includes]


def compile_source(repo: Path, source: str, root: Path | None = None) -> Compiled:
    """Compile one translation unit with the project flags. Raises ToolchainError with the compiler output."""
    ext = Path(source).suffix
    if ext not in FLAGS:
        raise ToolchainError(f"{source}: unsupported extension (expected .c or .cc)")
    cc = compiler_dir() / "bin" / "ee-gcc"
    if not cc.exists():
        raise ToolchainError("compiler not installed; run `tools/kl2.py setup`")
    root = root or build_root(repo)
    out_dir = cache_dir() / "obj" / hashlib.sha1(str(root).encode()).hexdigest()[:12] / Path(source).parent
    out_dir.mkdir(parents=True, exist_ok=True)
    stem = Path(source).stem
    obj = out_dir / f"{stem}.o"
    obj.unlink(missing_ok=True)
    options = compiler_options(root, source)
    cmd = [str(cc), "-c", *options, "-save-temps", str(root / source), "-o", str(obj)]
    try:
        run = subprocess.run(cmd, cwd=out_dir, capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        raise CompileError(f"{source}: the compiler did not finish within 300 seconds") from None
    log = (run.stdout + run.stderr).replace(f"{root}/", "")
    if run.returncode != 0 or not obj.exists():
        raise CompileError(log.strip() or f"compiler exited with {run.returncode}")
    # cc1 preprocesses internally, so -save-temps keeps no .i: write it for m2c and permuter context
    pre = out_dir / (f"{stem}.ii" if ext == ".cc" else f"{stem}.i")
    run = subprocess.run([str(cc), "-E", *options, str(root / source), "-o", str(pre)],
                         cwd=out_dir, capture_output=True, text=True, timeout=300)
    if run.returncode != 0:
        raise CompileError(f"{source}: preprocessing failed after a successful compile: {run.stderr.strip()}")
    return Compiled(source, obj, out_dir / f"{stem}.s", pre)
