"""Fast CLI checks. The full Gold builds and link matrix are separate."""
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

TOOLS = Path(__file__).resolve().parents[1]
pytestmark = pytest.mark.skipif(sys.platform != "linux", reason="Linux CLI and file descriptors")


@pytest.fixture(autouse=True)
def current_python(tmp_path, monkeypatch):
    # Run the dispatcher in this test environment even without a checker cache.
    (tmp_path / "venv").symlink_to(sys.prefix)
    monkeypatch.setenv("KL2_CACHE", str(tmp_path))


def cli(*args, tools=TOOLS):
    return subprocess.run([sys.executable, tools / "kl2build.py", *args], capture_output=True, text=True)


def test_approved_patch():
    assert hashlib.sha256((TOOLS / "gold-mips.patch").read_bytes()).hexdigest() == (
        "d95f645beb207f95d704a03b559d1b25616937bb59477c738a485abc91a3caf9")


def test_bad_archive_before_extraction(tmp_path):
    src, dest = tmp_path / "bogus", tmp_path / "build"
    src.write_bytes(b"not an archive")
    result = cli("prepare-gold", "--archive", src, "--out", dest)
    assert result.returncode == 2 and "archive SHA-256" in result.stderr
    assert not (dest / "binutils-2.42").exists()


def test_bad_patch_before_download(tmp_path):
    tools = tmp_path / "copy/tools"
    shutil.copytree(TOOLS / "kl2lib", tools / "kl2lib")
    for filename in ("kl2.py", "kl2build.py"):
        shutil.copy(TOOLS / filename, tools)
    (tools / "gold-mips.patch").write_bytes(b"unexpected")
    result = cli("prepare-gold", "--archive", tmp_path / "absent", "--out", tmp_path / "build", tools=tools)
    assert result.returncode == 2 and "patch SHA-256" in result.stderr


@pytest.mark.parametrize("kind", ["partial", "wrong", "symlink", "nonexec", "directory"])
def test_cache_and_link_fail_closed(tmp_path, kind, monkeypatch):
    tool = tmp_path / "ld.gold"
    sentinel = tmp_path / "ran"
    fallback = tmp_path / "mips-linux-gnu-ld.gold"
    fallback.write_text(f"#!/bin/sh\ntouch '{sentinel}'\n")
    fallback.chmod(0o755)
    monkeypatch.setenv("PATH", f"{tmp_path}:{os.environ['PATH']}")
    if kind == "wrong":
        shutil.copy(fallback, tool)
    if kind == "nonexec":
        tool.write_bytes(b"broken")
    if kind == "symlink":
        tool.symlink_to(fallback)
    if kind == "directory":
        tool.mkdir()
    for result in (cli("prepare-gold", "--out", tmp_path),
                   cli("stage3", "--gold", tool, "--check", "unused", "--out", tmp_path / "run")):
        assert result.returncode == 2 and "prepare-gold" in result.stderr
        assert "ld.gold" in result.stderr and "Traceback" not in result.stderr
        if kind == "wrong":
            assert "SHA-256" in result.stderr
    assert not sentinel.exists() and not (tmp_path / "run").exists()


def test_no_redirected_build(tmp_path):
    target = tmp_path / "absent"
    path = tmp_path / "link"
    path.symlink_to(target)
    result = cli("prepare-gold", "--out", path)
    assert result.returncode == 2 and "redirected" in result.stderr and not target.exists()


def test_stage3_has_no_default_linker():
    result = cli("stage3", "--check", "unused", "--out", "unused")
    assert result.returncode == 2 and "--gold" in result.stderr and "required" in result.stderr


def test_phase3a_never_loads_gold(tmp_path):
    # Exercise the actual dispatcher with a fresh, empty Phase 3A directory.
    code = """
import sys, kl2build
from pathlib import Path
kl2build.BUILD = Path(sys.argv[1])
assert kl2build.main(['clean']) == 0
assert 'kl2lib.mixed' not in sys.modules and 'kl2lib.gold' not in sys.modules
"""
    subprocess.run([sys.executable, "-c", code, tmp_path], cwd=TOOLS, check=True)


def test_build_stays_outside_checkout(tmp_path):
    result = cli("prepare-gold", "--out", TOOLS / "unexpected-build", "--archive", tmp_path / "absent")
    assert result.returncode == 2 and "outside the checkout" in result.stderr


def test_special_file_is_not_an_archive(tmp_path):
    result = cli("prepare-gold", "--out", tmp_path / "new", "--archive", "/dev/null")
    assert result.returncode == 2 and "regular file" in result.stderr


def test_symlink_loop_fails_cleanly(tmp_path):
    loop = tmp_path / "ld.gold"
    loop.symlink_to(loop)
    result = cli("stage3", "--gold", loop, "--check", "unused", "--out", "unused")
    assert result.returncode == 2 and "prepare-gold" in result.stderr and "Traceback" not in result.stderr


def test_reader_pin_cannot_reuse_historical_cache(tmp_path, monkeypatch):
    from kl2lib import gold
    path = tmp_path / "ld.gold"
    path.write_bytes(b"old")
    path.chmod(0o700)
    monkeypatch.setattr(gold, "GOLD", hashlib.sha256(b"old").hexdigest())
    with pytest.raises(OSError, match="SHA-256"):
        with gold.authenticated(path, reader=True):
            pytest.fail("historical reader accepted")
    monkeypatch.setattr(gold, "READER", hashlib.sha256(b"new").hexdigest())
    path.write_bytes(b"new")
    with gold.authenticated(path, reader=True):
        pass
    with pytest.raises(OSError, match="SHA-256"):
        with gold.authenticated(path, reader=False):
            pytest.fail("new reader accepted as old")


def test_reader_patch_checked_before_archive(tmp_path):
    tools = tmp_path / "copy/tools"
    shutil.copytree(TOOLS / "kl2lib", tools / "kl2lib")
    for filename in ("kl2.py", "kl2build.py", "gold-mips.patch"):
        shutil.copy(TOOLS / filename, tools)
    (tools / "gold-reader.patch").write_bytes(b"wrong")
    result = cli("prepare-gold", "--reader", "--archive", tmp_path / "absent", "--out", tmp_path / "build", tools=tools)
    assert result.returncode == 2 and "reader patch SHA-256" in result.stderr
