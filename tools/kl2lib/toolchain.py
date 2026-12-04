"""Compiler setup and invocation (Linux only: the compiler is a 32-bit Linux binary)."""

import hashlib
import os
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request
from dataclasses import dataclass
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


def install() -> Path:
    """Install the compiler with era headers (public newlib 1.8.2 + GCC 2.95.2) into the cache."""
    target = compiler_dir()
    stamp = target / "kl2-installed"
    expected = "\n".join(f"{k} {v[1]}" for k, v in sorted(DOWNLOADS.items())) + "\n"
    if stamp.exists() and stamp.read_text() == expected:
        return target
    downloads = cache_dir() / "downloads"
    downloads.mkdir(parents=True, exist_ok=True)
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
    includes = [f"-I{root / d}" for d in INCLUDE_DIRS]
    cmd = [str(cc), "-c", *FLAGS[ext], *DEFINES, *includes, "-save-temps", str(root / source), "-o", str(obj)]
    try:
        run = subprocess.run(cmd, cwd=out_dir, capture_output=True, text=True, timeout=300)
    except subprocess.TimeoutExpired:
        raise CompileError(f"{source}: the compiler did not finish within 300 seconds") from None
    log = (run.stdout + run.stderr).replace(f"{root}/", "")
    if run.returncode != 0 or not obj.exists():
        raise CompileError(log.strip() or f"compiler exited with {run.returncode}")
    # cc1 preprocesses internally, so -save-temps keeps no .i: write it for m2c and permuter context
    pre = out_dir / (f"{stem}.ii" if ext == ".cc" else f"{stem}.i")
    run = subprocess.run([str(cc), "-E", *FLAGS[ext], *DEFINES, *includes, str(root / source), "-o", str(pre)],
                         cwd=out_dir, capture_output=True, text=True, timeout=300)
    if run.returncode != 0:
        raise CompileError(f"{source}: preprocessing failed after a successful compile: {run.stderr.strip()}")
    return Compiled(source, obj, out_dir / f"{stem}.s", pre)
