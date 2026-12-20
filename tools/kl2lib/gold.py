"""Prepare and authenticate the two experimental MIPS Gold revisions. See docs/toolchain.md."""
import hashlib
import http.client
import io
import os
import re
import subprocess
import tarfile
from contextlib import contextmanager
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
HOST = "archive.ubuntu.com"
SOURCE = "/ubuntu/pool/main/b/binutils/binutils_2.42.orig.tar.xz"
ARCHIVE_SIZE = 27_567_160
ARCHIVE = "f6e4d41fd5fc778b06b7891457b3620da5ecea1006c6a4a41ae998109f85a800"
PATCH = "d95f645beb207f95d704a03b559d1b25616937bb59477c738a485abc91a3caf9"
MIPS = "c7e73f71dcd36add3fc2b337af83d510e57a83fb4344c2c2d6d45bd0a821817b"
PATCHED = "5cef45cb4216debe44a429225f7c5f70580feef65da1fd8ec53096e37e7ef3a4"
# Qualified independently of this build. Never derive the pin from the cache.
GOLD = "123bc33a797754dc72894f3f974176f994d1ccefae8fc2d3e45cc9a03b9370cf"
READER_PATCH = "e2ba88f8e4c0506b1375507f7c1565206a7c417570c0054b5527aeadfacdb90a"
FILEREAD = "1fda2e27f6d0eee92318f3542ee05321bd20ba9a4bef7e8119afd7e825f71072"
READER_HEADER = "b7c504126967968a63ba957bab4d4e5b84bf8c23bafbc397b0a326491da8cdbd"
READER_MIPS = "d55ad2a1f60b62bae7f0c2afa5494d5c67f63df7c27571feef4e8ed7c307c94e"
READER = "ef820544a56d157e93a00107a4bc31bda11b578aba125b29c2067b64497a9265"
CONFIGURE = [
    "../binutils-2.42/configure", "--target=mips-linux-gnu", "--enable-gold", "--disable-ld",
    "--disable-gas", "--disable-binutils", "--disable-gprof", "--disable-gprofng", "--disable-sim",
    "--disable-gdb", "--disable-nls", "--disable-werror", "--without-zstd", "--with-system-zlib",
    "--enable-64-bit-bfd",
]


def verify(data, expected, name):
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        raise OSError(f"{name} SHA-256 {actual}, expected {expected}")


def unredirected(path):
    try:
        return path == path.resolve()
    except RuntimeError:  # symlink loop on Python 3.12
        return False


@contextmanager
def authenticated(path, *, reader=None):
    """Keep the verified descriptor open through exec, even if the pathname changes."""
    option = "--reader " if reader else ""
    hint = f"Run python3 tools/kl2build.py prepare-gold {option}--out NEW_DIR and use --gold NEW_DIR/ld.gold"
    if not unredirected(path) or not path.is_file() or not os.access(path, os.X_OK):
        raise FileNotFoundError(f"{path}: need a regular, executable, unredirected file. {hint}")
    with path.open("rb") as stream:
        # Historical experiments accept either exact pin. Builds and stage 7
        # require one specified revision. Bound the read even for a bogus cache.
        allowed = (GOLD, READER) if reader is None else (READER if reader else GOLD,)
        actual = hashlib.sha256(stream.read(16 * 1024 * 1024)).hexdigest()
        if actual not in allowed:
            raise OSError(f"{path} SHA-256 {actual}, expected {' or '.join(allowed)}. {hint}")
        yield stream.fileno()


def download():
    print(f"Downloading https://{HOST}{SOURCE}", flush=True)
    connection = http.client.HTTPSConnection(HOST, timeout=60)
    try:
        connection.request("GET", SOURCE)
        response = connection.getresponse()
        if response.status != 200:
            raise OSError(f"HTTP {response.status}")
        return response.read(ARCHIVE_SIZE + 1)
    except (OSError, http.client.HTTPException) as exc:
        raise OSError(f"Binutils download failed ({exc}), supply --archive PATH") from exc
    finally:
        connection.close()


def sources(member, dest):
    """Same subset as the qualification, including two configure templates."""
    parts = Path(member.name).parts
    if not member.isfile() or len(parts) < 2 or parts[0] != "binutils-2.42" or ".." in parts:
        return None
    if parts[1] in ("binutils", "gas", "gdb", "ld") or parts[1].startswith("gprof"):
        return None
    templates = ("gold/testsuite/Makefile.in", "libiberty/testsuite/Makefile.in")
    if "testsuite" in parts and "/".join(parts[1:]) not in templates:
        return None
    return tarfile.data_filter(member, dest)


def prepare(out, archive, *, reader=False):
    out = out.absolute()
    if not unredirected(out) or not re.fullmatch(r"/[A-Za-z0-9_./+-]+", str(out)):
        raise OSError(f"unsafe or redirected Gold build path: {out}")
    if out.is_relative_to(TOOLS.parent):
        raise OSError("choose a private Gold build directory outside the checkout")
    patch = (TOOLS / "gold-mips.patch").read_bytes()
    verify(patch, PATCH, "Gold patch")
    expected = READER if reader else GOLD
    if reader:
        second = (TOOLS / "gold-reader.patch").read_bytes()
        verify(second, READER_PATCH, "Gold reader patch")
    exe = out / "ld.gold"
    if out.exists():
        with authenticated(exe, reader=reader):
            print(f"Reusing {exe} SHA-256 {expected}")
        return

    if archive is None:
        data = download()
    else:
        if not archive.is_file():
            raise OSError(f"{archive}: expected an archive in a regular file")
        with archive.open("rb") as stream:
            data = stream.read(ARCHIVE_SIZE + 1)
    verify(data, ARCHIVE, "Binutils archive")
    out.mkdir(mode=0o700)
    with tarfile.open(fileobj=io.BytesIO(data), mode="r|xz") as tar:
        tar.extractall(out, filter=sources)
    src, obj, tmp = out / "binutils-2.42", out / "obj", out / "tmp"
    obj.mkdir()
    tmp.mkdir()
    env = dict(PATH="/usr/bin:/bin", HOME=str(tmp), TMPDIR=str(tmp), LC_ALL="C",
               CFLAGS="-O1 -g0", CXXFLAGS="-O0 -g0")
    print(f"Archive {ARCHIVE}, patch {PATCH}, build environment {env}", flush=True)

    def run(args, cwd=obj, data=None):
        print("+", *args, flush=True)
        subprocess.run(args, cwd=cwd, input=data, env=env, check=True)

    mips = src / "gold/mips.cc"
    verify(mips.read_bytes(), MIPS, "gold/mips.cc")
    run(["patch", "--batch", "--forward", "--fuzz=0", "-p1"], src, patch)
    verify(mips.read_bytes(), PATCHED, "patched gold/mips.cc")
    if reader:
        header = src / "gold/fileread.h"
        verify(header.read_bytes(), FILEREAD, "gold/fileread.h")
        print(f"Reader patch {READER_PATCH}", flush=True)
        run(["patch", "--batch", "--forward", "--fuzz=0", "-p1"], src, second)
        verify(header.read_bytes(), READER_HEADER, "patched gold/fileread.h")
        verify(mips.read_bytes(), READER_MIPS, "reader gold/mips.cc")
    for tool in ("gcc", "g++", "ld", "ar", "make", "patch", "python3"):
        run([tool, "--version"])
    run(["dpkg-query", "-W", "libc6", "libstdc++6", "zlib1g-dev"])
    run(CONFIGURE)
    run(["make", "-j16", "MAKEINFO=true", "all-gold"])
    built = obj / "gold/ld-new"
    with authenticated(built, reader=reader):
        run(["readelf", "-Wdn", str(built)])
        run([str(built), "-V"])
        # Publish only the complete, verified output. Never replace an existing tool.
        os.link(built, exe)
    print(f"{exe} SHA-256 {expected}")
