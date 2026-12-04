"""Progress counts only what the ledger proves, against a denominator taken from the retail image."""

import pytest

from kl2lib.binary import Retail, Section, Symbol
from kl2lib.compare import DIFFER, EXACT, Result
from kl2lib.progress import Entry, LedgerError, read_ledger, record, summarize, write_ledger

TEXT = 0x00100000


def retail():
    # .text is 0x40 bytes: 8 bytes before the first mapped function, then f (0x10), g (0x08), h (0x20)
    return Retail([Section(".text", TEXT, 0x40, bytes(0x40))],
                  [Symbol("f", TEXT + 0x08, True), Symbol("g", TEXT + 0x18, True), Symbol("h", TEXT + 0x20, True),
                   Symbol("data", 0x00400000, False)])


def test_summary_counts_ledger_functions_against_all_mapped_functions():
    s = summarize(retail(), [Entry(TEXT + 0x18, "g", "src/a.c", 8)])
    assert s["functions"] == {"matched": 1, "total": 3}
    assert s["bytes"] == {"matched": 0x08, "total": 0x38}
    assert s["unmapped_text_bytes"] == 0x08


def test_entries_that_are_not_retail_function_starts_are_not_counted():
    s = summarize(retail(), [Entry(TEXT + 0x1C, "g", "src/a.c", 4)])
    assert s["functions"]["matched"] == 0
    assert s["invalid_entries"] == ["0x0010001C g"]


def test_ledger_round_trips_sorted_by_address(tmp_path):
    path = tmp_path / "matched.tsv"
    entries = [Entry(TEXT + 0x20, "h", "src/b.c", 32), Entry(TEXT + 0x08, "f", "src/a.c", 16)]
    write_ledger(path, entries)
    assert read_ledger(path) == sorted(entries, key=lambda e: e.address)


def test_a_missing_ledger_is_an_error_not_an_empty_success(tmp_path):
    with pytest.raises(LedgerError):
        read_ledger(tmp_path / "matched.tsv")


def test_malformed_or_duplicate_ledger_lines_are_rejected(tmp_path):
    path = tmp_path / "matched.tsv"
    write_ledger(path, [Entry(TEXT + 0x08, "f", "src/a.c", 16)])
    path.write_text(path.read_text() + "0x00100008\tf\tsrc/a.c\t16\n")
    with pytest.raises(LedgerError):
        read_ledger(path)
    path.write_text("address\tsymbol\tsource\tsize\nnot-an-address\tf\tsrc/a.c\t16\n")
    with pytest.raises(LedgerError):
        read_ledger(path)


def test_a_ledger_that_lists_one_function_of_a_file_twice_is_rejected(tmp_path):
    path = tmp_path / "matched.tsv"
    write_ledger(path, [Entry(TEXT + 0x08, "f", "src/a.c", 16), Entry(TEXT + 0x18, "f", "src/a.c", 8)])
    with pytest.raises(LedgerError):
        read_ledger(path)


def test_record_keeps_only_exact_functions_without_inline_asm():
    exact = Result("f", TEXT + 0x08, 16)
    asm = Result("g", TEXT + 0x18, 8, inline_asm=True)
    differ = Result("h", TEXT + 0x20, 32, status=DIFFER)
    assert exact.status == EXACT
    entries, refused = record([], [exact, asm, differ], "src/a.c", retail())
    assert entries == [Entry(TEXT + 0x08, "f", "src/a.c", 16)]
    assert [r.symbol for r, _ in refused] == ["g"]


def test_record_refuses_an_address_the_map_does_not_give_that_name():
    # a pin can make f EXACT at g's address when their bytes are equal; the ledger must not credit f there
    entries, refused = record([], [Result("f", TEXT + 0x18, 8)], "src/a.c", retail())
    assert entries == []
    assert [r.symbol for r, _ in refused] == ["f"]


def test_record_refuses_an_address_another_file_holds():
    held = [Entry(TEXT + 0x08, "f", "src/old.c", 16)]
    entries, refused = record(held, [Result("f", TEXT + 0x08, 16)], "src/a.c", retail())
    assert entries == held
    assert len(refused) == 1


def test_record_follows_a_rename_or_a_move_within_one_file():
    old = [Entry(TEXT + 0x08, "func_00100008", "src/a.c", 16), Entry(TEXT + 0x18, "g", "src/a.c", 8)]
    entries, refused = record(old, [Result("f", TEXT + 0x08, 16), Result("g", TEXT + 0x20, 32)], "src/a.c",
                              Retail(retail().sections, [Symbol("f", TEXT + 0x08, True), Symbol("x", TEXT + 0x18, True),
                                                         Symbol("g", TEXT + 0x20, True)]))
    assert refused == []
    assert entries == [Entry(TEXT + 0x08, "f", "src/a.c", 16), Entry(TEXT + 0x20, "g", "src/a.c", 32)]
