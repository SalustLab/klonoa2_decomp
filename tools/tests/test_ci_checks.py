"""Exercise the public checks on actual Git index entries and pytest JUnit reports."""

import subprocess
import sys
from pathlib import Path

import pytest

import ci_checks

ROOT = Path(__file__).resolve().parents[2]
HEADER = "address\tsymbol\tsource\tsize\n"
ROW = "0x00100130\tabGetKlonoa\tsrc/abe/ab_access.c\t12\n"
MAP = "abGetKlonoa = 0x00100130; // type:func\n"


def git(repo, *args):
    subprocess.run(["git", *args], check=True, cwd=repo, capture_output=True)


def stage(repo, name, data):
    path = repo / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    git(repo, "add", "-f", "--", name)


@pytest.fixture
def repo(tmp_path, monkeypatch):
    monkeypatch.delenv("GIT_INDEX_FILE", raising=False)
    git(tmp_path, "init", "-q")
    git(tmp_path, "config", "core.autocrlf", "false")
    stage(tmp_path, ".gitignore", b"*.private\n")
    stage(tmp_path, "include/sdk/types.h", b"")
    stage(tmp_path, "game/README.md", b"")
    return tmp_path


def check(repo, *args):
    return ci_checks.main(["--root", str(repo), *args])


def test_current_tree():
    result = subprocess.run([sys.executable, "tools/ci_checks.py"], cwd=ROOT)
    assert result.returncode == 0


def test_clean_files_without_dependencies(repo):
    result = subprocess.run([sys.executable, "-S", str(ROOT / "tools/ci_checks.py"),
                             "--root", str(repo), "--files"], cwd=repo)
    assert result.returncode == 0


@pytest.mark.parametrize("name", [
    "local/notes", "ScE/header.h", "game/readme.md", "GAME/README.md", "new.private",
    "SCUS_123", "slus_201.51", "A.IsO", "data.BiN", "a.obj", "sdk.irx", "game.dump", "scratch.zip", "key.pem",
    "game.vhd", "disc.UDF",
])
def test_forced_or_protected_file(repo, name):
    stage(repo, name, b"")
    assert check(repo, "--files") == 1


def test_staged_ignore_rules_survive_unstaged_changes(repo):
    stage(repo, "new.private", b"")
    (repo / ".gitignore").write_bytes(b"")
    assert check(repo, "--files") == 1


@pytest.mark.parametrize("magic", [
    b"\x7fELF", b"MZ", b"\0" * 32769 + b"CD001", b"PK\x03\x04", b"!<arch>\n",
    b"\x1f\x8b", b"\0" * 257 + b"ustar", b"7z\xbc\xaf\x27\x1c",
    b"\0" * 32769 + b"BEA01",
], ids=["elf", "pe", "iso", "zip", "ar", "gzip", "tar", "7z", "udf"])
def test_renamed_binary_checks_blob_and_escapes_log(repo, magic, capsys):
    name = "folder/odd\n::warning::file.c"
    stage(repo, name, magic + b"do not log")
    (repo / name).write_bytes(b"benign working copy")
    assert check(repo, "--files") == 1
    out, err = capsys.readouterr()
    assert r"odd\n::warning::file.c" in out + err and "signature" in out + err
    assert "do not log" not in out + err


@pytest.mark.parametrize("mode", ["120000", "160000"])
def test_link_and_submodule(repo, mode):
    oid = subprocess.check_output(["git", "rev-parse", ":.gitignore"], cwd=repo).decode().strip()
    git(repo, "update-index", "--add", "--cacheinfo", f"{mode},{oid},link")
    assert check(repo, "--files") == 1


def ledger(repo, rows=ROW, symbols=MAP):
    stage(repo, "src/abe/ab_access.c", b"")
    stage(repo, "tools/matched.tsv", (HEADER + rows).encode())
    stage(repo, "tools/symbol_addrs_all.txt", symbols.encode())


@pytest.mark.parametrize("rows", [
    "", ROW + ROW, ROW + ROW.replace("130", "140"),
    "too\tfew\tcolumns\n", ROW.replace("12", "twelve"), ROW.replace("130", "131"),
    ROW.replace("12", "0"), ROW.replace("12", "13"), ROW.replace("12", "-4"),
    ROW.replace("ab_access.c", "missing.c"), ROW.replace("abGetKlonoa", "wrong"),
    ROW.replace("abGetKlonoa", ""), ROW.replace("\n", "\r\n"), ROW.replace("0x00", "0x"),
    ROW.replace("130", "140").replace("Klonoa", "Other") + ROW,
])
def test_invalid_ledger(repo, rows):
    ledger(repo, rows, MAP + "abGetOther = 0x00100140; // type:func\n")
    assert check(repo, "--ledger") == 1


def test_nonfunction_symbol(repo):
    ledger(repo, symbols=MAP.replace("type:func", "type:data"))
    assert check(repo, "--ledger") == 1


def test_tu_symlink(repo):
    ledger(repo)
    oid = subprocess.check_output(["git", "rev-parse", ":.gitignore"], cwd=repo).decode().strip()
    git(repo, "update-index", "--cacheinfo", f"120000,{oid},src/abe/ab_access.c")
    assert check(repo, "--ledger") == 1


def test_malformed_row_not_logged(repo, capsys):
    ledger(repo, "do not log\n")
    assert check(repo, "--ledger") == 1
    out, err = capsys.readouterr()
    assert "do not log" not in out + err


def test_demangling_and_review_of_removed_and_replaced_rows(repo, capsys):
    ledger(repo, ROW.replace("abGetKlonoa", "rand__6randMT"), MAP.replace("abGetKlonoa", "randMT::rand"))
    base = repo / "base.tsv"
    base.write_text(HEADER + ROW + ROW.replace("130", "140").replace("Klonoa", "Other"))
    assert check(repo, "--ledger", "--base-ledger", str(base)) == 0
    output = capsys.readouterr().out
    assert "0x00100130" in output and "0x00100140" in output


@pytest.mark.parametrize("name,reason,status", [
    ("test_link_and_rebuild", "needs Linux, retail and the pinned MIPS binutils", 0),
    ("test_link_and_rebuild", "unrelated skip", 1),
    ("test_wrong_revision_rejected_before_parsing", "needs Linux, retail and the pinned MIPS binutils", 1),
])
def test_skip_identity_and_reason(tmp_path, name, reason, status):
    report = tmp_path / "report.xml"
    report.write_text(f'<testsuites><testsuite><testcase classname="tools.tests.test_rebuild" name="{name}">'
                      f'<skipped type="pytest.skip" message="{reason}"/></testcase></testsuite></testsuites>')
    assert ci_checks.main(["--check-skips", str(report)]) == status
