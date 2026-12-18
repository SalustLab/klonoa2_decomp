"""Synthetic ELF32 objects. No game, compiler or linker required."""

import json
import struct

import pytest

from kl2lib import elf_symbols


def object_bytes(bindings, sh_info, *, flags=0x20924001, machine=8, kind=2, entsize=16, offset=196):
    # NULL, a shared string table and .symtab at 52 + 3 * 40 + 24. Index 0 is STN_UNDEF.
    names = b"\0.shstrtab\0.symtab\0sym\0"
    strings = 52 + 3 * 40
    symbols = bytes(16) + b"".join(struct.pack("<IIIBBH", 19, 0, 0, bind << 4, 0, 0) for bind in bindings)
    header = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01", 1, machine, 1, 0, 0, 52, flags,
                         52, 0, 0, 40, 3, 1)
    strtab = struct.pack("<10I", 1, 3, 0, 0, strings, len(names), 0, 0, 1, 0)
    symtab = struct.pack("<10I", 11, kind, 0, 0, offset, len(symbols), 1, sh_info, 4, entsize)
    return header + bytes(40) + strtab + symtab + names.ljust(24, b"\0") + symbols


@pytest.mark.parametrize("bindings,info,first,late,early,interleaved", [
    ([0, 2, 1], 2, 2, [], [], []),                    # WEAK is nonlocal
    ([0, 0], 3, None, [], [], []),                    # all local
    ([0, 0, 1], 1, 3, [1, 2], [], []),                # contiguous, boundary too early
    ([1, 2, 1], 3, 1, [], [1, 2], []),                # boundary too late
    ([1, 0, 2, 0], 1, 1, [2, 4], [], [2, 4]),         # correct first nonlocal, bad order
    ([0, 1, 0, 1, 0], 1, 2, [1, 3, 5], [], [3, 5]),   # both historical faults
    ([1, 0, 1], 3, 1, [], [1], [2]),                  # interleaving before sh_info
])
def test_symbol_indices(bindings, info, first, late, early, interleaved):
    report = elf_symbols.diagnose(object_bytes(bindings, info))
    assert report["sh_info"] == info
    assert report["first_nonlocal"] == first
    assert report["locals_at_or_after_sh_info"] == late
    assert report["nonlocals_before_sh_info"] == early
    assert report["locals_after_nonlocal"] == interleaved


@pytest.mark.parametrize("data", [
    b"not ELF", object_bytes([1], 1)[:-1], object_bytes([1], 1, machine=3),
    object_bytes([1], 1, kind=1), object_bytes([1], 1, entsize=8),
    object_bytes([0], 2, offset=0), object_bytes([0], 2, offset=52),  # headers look like local symbols
    object_bytes([1], 0), object_bytes([1], 3),
], ids=["not-elf", "truncated", "machine", "no-symtab", "entsize", "elf-header", "section-headers",
        "zero-info", "info-past-end"])
def test_invalid_input_is_a_cli_error(data, tmp_path, capsys):
    path = tmp_path / "bad.o"
    path.write_bytes(data)
    with pytest.raises(SystemExit) as error:
        elf_symbols.main([str(path)])
    assert error.value.code == 2
    output = capsys.readouterr()
    assert str(path) in output.err
    assert not output.out


def test_cli_reports_original_bytes_and_fails_a_batch_with_bad_order(tmp_path, capsys):
    bad = tmp_path / "markers.o"
    good = tmp_path / "ordered.o"
    original = object_bytes([0] * 7 + [1], 6)
    bad.write_bytes(original)
    good.write_bytes(object_bytes([1], 1, flags=0x20924000))
    assert elf_symbols.main([str(bad), str(good)]) == 1
    markers, ordered = map(json.loads, capsys.readouterr().out.splitlines())
    assert markers["object"] == str(bad)
    assert markers["sha256"] == "02a50a914b20788dc359c37eb77a1937b72213086a54c18713fcca47fa933261"
    assert markers["e_flags"] == "0x20924001"
    assert markers["osabi"] == "ELFOSABI_SYSV"
    assert markers["abi_version"] == 0
    assert markers["symbol_count"] == 9
    assert markers["sh_info"] == 6
    assert markers["first_nonlocal"] == 8
    assert markers["locals_at_or_after_sh_info"] == [6, 7]
    assert ordered["e_flags"] == "0x20924000"
    assert bad.read_bytes() == original
    assert set(tmp_path.iterdir()) == {bad, good}
    assert elf_symbols.main([str(good)]) == 0
