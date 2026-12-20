#!/usr/bin/env python3
"""Public PR checks against a Git index. Run this copy from the trusted base with --root PATH."""

import argparse
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from collections import defaultdict
from pathlib import Path

BASE = Path(__file__).resolve().parents[1]
LEDGER = "tools/matched.tsv"
MAP = "tools/symbol_addrs_all.txt"
REGULAR = {"100644", "100755"}

# In addition to the project's .gitignore, reject raw dumps and compressed or renamed files.
BINARY_SUFFIXES = (".bin", ".dump", ".dmp", ".raw", ".rom", ".img", ".iso", ".gz", ".xz",
                   ".vhd", ".vhdx", ".vmdk", ".vdi", ".qcow2", ".udf", ".dmg", ".ccd", ".isz",
                   ".bz2", ".tar", ".rar", ".zst", ".prx", ".so", ".srec")
MAGIC = (b"\x7fELF", b"MZ", b"!<arch>\n", b"!<thin>\n", b"PK\x03\x04", b"PK\x05\x06", b"PK\x07\x08",
         b"7z\xbc\xaf\x27\x1c", b"Rar!\x1a\x07", b"\x1f\x8b", b"\xfd7zXZ\0", b"BZh", b"\x28\xb5\x2f\xfd")


def git(root, *args):
    return subprocess.run(["git", *args], cwd=root, capture_output=True, check=True).stdout


def read_index(root):
    index = {}
    for record in git(root, "ls-files", "--stage", "-z").split(b"\0")[:-1]:
        meta, path = record.split(b"\t", 1)
        mode, oid, stage = meta.decode("ascii").split()
        if stage != "0":
            raise ValueError("unmerged index")
        index[path.decode("utf-8", "surrogateescape")] = mode, oid
    return index


def binary_blobs(root, regular):
    """Read Git objects directly. Keep only the prefix through the ISO 9660 volume identifier."""
    with tempfile.TemporaryFile() as requests:
        for oid in regular:
            requests.write(oid.encode("ascii") + b"\n")
        requests.seek(0)
        with subprocess.Popen(["git", "cat-file", "--batch"], cwd=root, stdin=requests,
                              stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as proc:
            for oid in regular:
                actual, kind, size = proc.stdout.readline().split()
                if actual.decode("ascii") != oid or kind != b"blob":
                    raise ValueError("missing blob")
                size = int(size)
                head = proc.stdout.read(min(size, 32774))
                if (head.startswith(MAGIC) or head[257:262] == b"ustar"
                        or head[32769:32774] in (b"CD001", b"BEA01", b"NSR02", b"NSR03")):
                    yield oid
                for offset in range(len(head), size, 65536):
                    proc.stdout.read(min(size - offset, 65536))
                if proc.stdout.read(1) != b"\n":
                    raise ValueError("truncated blob")
            if proc.wait():
                raise ValueError("cannot read blobs")


def ignored_paths(root, index):
    # Evaluate base rules independently so a PR cannot negate them in its own .gitignore.
    with tempfile.TemporaryDirectory() as tmp:
        for path, (_, oid) in index.items():
            if path == ".gitignore" or path.endswith("/.gitignore"):
                target = Path(tmp) / path
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(git(root, "cat-file", "blob", oid))
        args = ("--work-tree=" + tmp, "-c", "core.ignoreCase=true", "ls-files", "-ci", "-z")
        paths = git(root, *args, "--exclude-from=" + str(BASE / ".gitignore"))
        paths += git(root, *args, "--exclude-per-directory=.gitignore")
        return {path.decode("utf-8", "surrogateescape") for path in paths.split(b"\0")[:-1]}


def check_files(root, index):
    for path, (mode, _) in index.items():
        if mode not in REGULAR:
            print(f"{ascii(path)}: symlink, submodule or non-regular entry", file=sys.stderr)
            return False
        if "\\" in path or ":" in path.split("/", 1)[0] or ".." in path.split("/") or path.startswith("/"):
            print(f"{ascii(path)}: unsafe path", file=sys.stderr)
            return False

    ignored = ignored_paths(root, index)
    errors = {}
    regular = defaultdict(list)
    for path, (_, oid) in index.items():
        lower = path.lower()
        if lower.split("/", 1)[0] in ("local", "sce", "game") and path != "game/README.md":
            errors[path] = "protected path"
        elif path in ignored:
            errors[path] = "ignored by repository rules"
        elif lower.endswith(BINARY_SUFFIXES):
            errors[path] = "binary, dump or archive extension"
        else:
            regular[oid].append(path)
    for oid in binary_blobs(root, regular):
        for path in regular[oid]:
            errors[path] = "binary, disc or archive signature"
    for path, reason in errors.items():
        print(f"{ascii(path)}: {reason}", file=sys.stderr)
    if not errors:
        print(f"Checked {len(index)} tracked files")
    return not errors


def check_ledger(root, index, base):
    # Only this mode needs the dependencies in tools/requirements.txt.
    from kl2lib import binary, compare, progress

    if any(index.get(path, (None,))[0] not in REGULAR for path in (LEDGER, MAP)):
        print("Ledger and map must be regular tracked files", file=sys.stderr)
        return False
    try:
        with tempfile.TemporaryDirectory() as tmp:
            ledger, symbols, canonical = (Path(tmp) / name for name in ("ledger", "map", "canonical"))
            ledger.write_bytes(git(root, "cat-file", "blob", index[LEDGER][1]))
            symbols.write_bytes(git(root, "cat-file", "blob", index[MAP][1]))
            entries = progress.read_ledger(ledger)
            progress.write_ledger(canonical, entries)
            if not entries or ledger.read_bytes() != canonical.read_bytes():
                print("Expected a nonempty ledger in canonical address order with LF", file=sys.stderr)
                return False
            functions = defaultdict(set)
            for symbol in binary.load_symbols(symbols):
                if symbol.is_func:
                    functions[symbol.name].add(symbol.address)
            previous = progress.read_ledger(base) if base else []
    except (progress.LedgerError, binary.BinaryError):
        # Parser exceptions can quote the offending line.
        print("Malformed ledger (header, fields or duplicate key) or symbol map", file=sys.stderr)
        return False

    for line, entry in enumerate(entries, 2):
        path = entry.source
        if entry.address <= 0 or entry.address % 4 or entry.size <= 0 or entry.size % 4:
            reason = "invalid address or size"
        elif not (path.startswith("src/") and path.endswith((".c", ".cc"))
                  and path in index and index[path][0] in REGULAR):
            reason = "expected a tracked regular TU"
        elif not entry.symbol.strip() or entry.address not in (
                functions.get(entry.symbol) or functions.get(compare.demangle(entry.symbol), ())):
            reason = "no matching type:func at this address"
        else:
            continue
        print(f"{LEDGER}:{line}: {reason}", file=sys.stderr)
        return False

    current = {entry.address: entry for entry in entries}
    for old in previous:
        if current.get(old.address) != old:
            change = "replaced" if old.address in current else "removed"
            print(f"Review {change} ledger entry at 0x{old.address:08X}")
    print(f"Checked {len(entries)} ledger entries (structure only)")
    return True


# Pytest's JUnit names include parameter IDs. Do not allow an entire module to skip.
EXPECTED_SKIPS = {
    "tools.tests.test_integration": ("needs Linux, `tools/kl2.py setup` and game/SLUS_201.51", {
        "test_compiling_keeps_the_preprocessed_source",
        "test_existing_c_functions_match",
        "test_existing_cpp_functions_match",
        "test_reading_the_neighbouring_field_is_caught",
        "test_changed_constant_in_cpp_is_caught_and_stays_local",
        "test_source_that_does_not_compile_is_an_error",
        "test_cli_exit_status_reports_success_only_for_matches",
        "test_verify_passes_a_ledger_entry_that_holds",
        "test_verify_fails_when_a_ledger_entry_no_longer_holds",
        "test_verify_fails_an_entry_whose_recorded_size_is_wrong",
        "test_verify_fails_an_entry_the_map_no_longer_names_there",
    }),
    "tools.tests.test_rebuild": ("needs Linux, retail and the pinned MIPS binutils", {
        "test_diff_windows_argument",
        "test_link_and_rebuild",
        "test_assembly_and_data_edits_reach_output",
        "test_diff[3206216-layout .text-A FAIL]",
        "test_diff[3206236-alignment .text-A FAIL]",
        "test_diff[3206624-layout .bss-A FAIL]",
        "test_diff[3206664-layout .vubss-A FAIL]",
        "test_diff[8-metadata ELF-A PASS]",
        "test_diff[4228-relocation R_MIPS_26-A FAIL]",
        "test_diff[2289428-padding-A FAIL]",
        "test_diff[3136217-opaque .DVP.overlay-A PASS]",
        "test_diff[3204353-metadata .shstrtab-A PASS]",
        "test_nonloaded_section_made_loadable",
        "test_bad_link_layout_cannot_be_repackaged",
    }),
}


def check_skips(report):
    cases = ET.parse(report).findall(".//testcase")
    if not cases:
        print("No test cases in pytest report", file=sys.stderr)
        return False
    seen = set()
    for case in cases:
        module, name = case.get("classname"), case.get("name")
        for skip in case.findall("skipped"):
            reason, names = EXPECTED_SKIPS.get(module, (None, ()))
            if (skip.get("type") != "pytest.skip" or name not in names
                    or skip.get("message") != reason or (module, name) in seen):
                print(f"Unexpected skip or reason for {ascii(module)}::{ascii(name)}", file=sys.stderr)
                return False
            seen.add((module, name))
    print(f"Checked {len(seen)} pytest skips")
    return True


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="candidate checkout root")
    parser.add_argument("--base-ledger", type=Path, help="flag removals and replacements for review")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--files", action="store_true", help="check tracked files only (standard library)")
    mode.add_argument("--ledger", action="store_true", help="check ledger structure only")
    mode.add_argument("--all", action="store_true", help="check files and ledger (default)")
    mode.add_argument("--check-skips", type=Path, metavar="XML", help="validate skips in pytest --junitxml output")
    args = parser.parse_args(argv)
    try:
        if args.check_skips:
            return int(not check_skips(args.check_skips))
        index = read_index(args.root)
        if not args.ledger and not check_files(args.root, index):
            return 1
        if not args.files and not check_ledger(args.root, index, args.base_ledger):
            return 1
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError, ET.ParseError):
        print("Cannot read Git index, blobs, ledger, map or pytest report", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
