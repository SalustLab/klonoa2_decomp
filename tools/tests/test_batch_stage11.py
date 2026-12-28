"""The current wave must reject stale or unauthenticated checker results before qualification."""

import pytest


def test_stage11_snapshot_is_specific_to_this_wave(tmp_path):
    import stage11

    report = tmp_path / "check.json"
    report.write_bytes(b"[]")
    with pytest.raises(ValueError, match="checkpoint"):
        stage11.inputs(report, stage11.WAVE + 1)
    with pytest.raises(ValueError, match="SHA-256 mismatch"):
        stage11.inputs(report, stage11.WAVE)


def test_message_fields_require_the_same_compiled_table_and_indexed_loads():
    from dataclasses import replace

    from kl2lib import batch, binary, message_fields
    from test_batch import ALPHA, BASE, DATA
    from test_batch_scalars import section
    from test_ownership import words

    addr = DATA.addr
    # Two ten-byte records. Only the second page, plate and next-yes fields
    # together form an aligned word. Move the table independently of retail.
    table = batch.Symbol("table", addr, 20, ".data", ALPHA.obj, "STT_OBJECT", False)
    piece = batch.Piece(".data", addr, 20, ALPHA.obj, ".data")
    high = BASE + 8
    rels = ((high, 5, ".data", addr), (high+4, 6, ".data", addr))
    code = (0x2402000a, 0x00621818, 0x3c020030, 0x24420000, 0x00628021,
            0x82050002, 0x0c040000, 0x82060003, 0x54600002, 0x86020006, 0x86020004, 0xaf820000)
    caller = replace(ALPHA, address=BASE, size=4*len(code))
    unit = batch.Unit("src/a.c", ALPHA.obj, "", ".text", BASE, caller.size, 0, 0,
                      (caller, table), (), rels, (piece,))

    def hits(input_unit=unit, instructions=code):
        retail = binary.Retail([section(".text", BASE, words(*instructions)),
                                section(".data", addr, bytes(20))], [binary.Symbol("f", BASE, True)])
        return message_fields.sites(retail, [input_unit])

    assert hits() == {addr+12}
    for i in range(len(code)):
        assert not hits(instructions=code[:i] + (0,) + code[i+1:])
    assert not hits(instructions=code[:8] + (0x24100000,) + code[9:])
    for bad in (rels[:1], rels[1:], rels + ((addr+12, 2, "f", BASE),)):
        assert not hits(replace(unit, relocations=bad))
    for symbol in (replace(table, size=19), replace(table, obj="/other.o"), replace(table, address=addr+2)):
        assert not hits(replace(unit, symbols=(caller, symbol)))
    assert not hits(replace(unit, data=()))
    assert not hits(replace(unit, symbols=(replace(caller, size=40), table)))


def test_placed_cpp_definition_can_share_a_readable_label():
    from kl2lib import batch, binary, progress
    from test_batch import BASE

    label = binary.Symbol("Box::run", BASE, True)
    other = binary.Symbol("Box::run", BASE+16, True)
    retail = binary.Retail([binary.Section(".text", BASE, 32, bytes(32))], [label, other])
    ledger = [progress.Entry(BASE, "run__3Boxi", "src/box.cc", 16),
              progress.Entry(BASE+16, "run__3Boxf", "src/box.cc", 16)]
    assert batch.cpp_symbol(retail, "run__3Boxi", ledger, definition=BASE) == label
    assert batch.cpp_symbol(retail, "run__3Boxf", ledger, definition=BASE+16) == other
    with pytest.raises(ValueError, match="ambiguous"):
        batch.cpp_symbol(retail, "run__3Boxi", ledger, definition=BASE+16)
    # Consumers do not have a placement proof for their import.
    with pytest.raises(ValueError, match="ambiguous"):
        batch.binding(retail, "run__3Boxi", 0, cpp_ledger=ledger)
    retail.at[BASE].append(binary.Symbol("alias", BASE, True))
    with pytest.raises(ValueError, match="ambiguous"):
        batch.cpp_symbol(retail, "run__3Boxi", ledger, definition=BASE)
