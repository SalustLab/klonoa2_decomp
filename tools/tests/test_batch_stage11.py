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
    # The first row aligns next-yes and next-no together. The second aligns
    # page, plate and next-yes. Move the table independently of retail.
    table = batch.Symbol("table", addr, 20, ".data", ALPHA.obj, "STT_OBJECT", False)
    piece = batch.Piece(".data", addr, 20, ALPHA.obj, ".data")
    high = BASE + 8
    rels = ((high, 5, ".data", addr), (high+4, 6, ".data", addr))
    code = (0x2402000a, 0x00621818, 0x3c020030, 0x24420000, 0x00628021,
            0x82050002, 0x0c040020, 0x82060003, 0x54600002, 0x86020006, 0x86020004, 0xaf820000)
    caller = replace(ALPHA, address=BASE, size=4*len(code))
    unit = batch.Unit("src/a.c", ALPHA.obj, "", ".text", BASE, caller.size, 0, 0,
                      (caller, table), (), rels, (piece,))

    def hits(input_unit=unit, instructions=code):
        text = words(*instructions).ljust(128, b"\0") + words(0x03e00008, 0)
        retail = binary.Retail([section(".text", BASE, text),
                                section(".data", addr, bytes(20))],
                               [binary.Symbol("f", BASE, True), binary.Symbol("show", BASE+128, True)])
        return message_fields.sites(retail, [input_unit])

    assert hits() == {addr+12}
    for i in range(len(code)):
        assert not hits(instructions=code[:i] + (0,) + code[i+1:])

    def inserted(index, *extra, tail=()):
        extended = code[:index] + extra + code[index:] + tail
        function = replace(caller, size=4*len(extended))
        moved = replace(unit, size=function.size, symbols=(function, table))
        return hits(moved, extended)

    # Keep both field patterns intact. Neither dead instructions nor a
    # different row register can witness reads of the original table.
    call = (0x0c040020, 0)
    assert inserted(5, *call, 0x14400004, 0) == {addr+12}  # test a call result
    assert inserted(5, 0x8f830000, 0x24020019, 0x14620004, 0) == {addr+12}
    assert inserted(8, *call, 0x0040182d, 0x24020010, 0x10620002, 0) == {addr+12}
    # A call supplies status, 16 exits, and the delay slot preserves status.
    # Zero selects +4 while another nonzero status selects +6.
    status = (*call, 0x0040182d, 0x24020010, 0x10620005, 0xdfbf0020)
    ret = (0x03e00008, 0)
    assert inserted(8, *status, tail=ret) == {addr+4, addr+12}
    assert inserted(8, *status[:-1], 0x24030000, tail=ret) == {addr+12}
    assert inserted(8, *status[:-1], 0x24030001, tail=ret) == {addr+12}
    assert inserted(8, *status[:-2], 0x10620004, status[-1], tail=ret) == {addr+12}
    assert inserted(8, *call, 0x24030000) == {addr+12}
    assert inserted(8, *call, 0x24030001) == {addr+12}
    assert not inserted(5, 0x14400003, 0)  # v0 is the nonzero table address
    assert not inserted(5, *call, 0x24020001, 0x14400004, 0)  # clobbered return
    assert not inserted(5, 0x24030001, 0x24020002, 0x14620004, 0)  # unequal literals
    assert not inserted(5, 0x0040182d, 0x24020010, 0x14620004, 0)  # copy of table
    assert not inserted(5, call[0], 0x8f830000, 0x24020019, 0x14620004, 0)  # call clobbers v1
    for gap in (5, 8):
        assert not inserted(gap, 0x03e00008, 0)  # jr ra
        assert not inserted(gap, 0x08040000, 0)  # j
        assert not inserted(gap, 0x10000004, 0)  # b
        assert not inserted(gap, 0x10630004, 0)  # beq v1, v1
        assert not inserted(gap, 0x0000000d)  # break
        assert not inserted(gap, 0x24100000)  # clear s0
    assert not inserted(5, *call, 0x1440ffff, 0)  # backward branch
    assert not inserted(5, *call, 0x14400020, 0)  # leaves the caller
    assert not inserted(5, 0x0c040000, 0)  # self-call
    assert not inserted(5, 0x0c040021, 0)  # interior call
    assert not inserted(5, *call, 0x14400003)  # page in a delay slot
    assert not inserted(8, 0x14400003)  # branch in a delay slot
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


def test_format_suffix_needs_a_retained_caller_and_sprintf_wrapper():
    from dataclasses import replace

    from kl2lib import batch, binary, format_fields
    from test_batch import ALPHA, BASE, DATA
    from test_batch_scalars import section
    from test_ownership import words

    # Place the format in the negative half of an ADDIU page.
    start = DATA.addr + 0x8000
    msg = b"buffer (0x%08x)\0"
    labels = [binary.Symbol("read", BASE, True), binary.Symbol("warn", BASE+48, True),
              binary.Symbol("sprintf", BASE+80, True)]
    code = (0x8e050020, 0x30a2000f, 0x10400006, 0xae000000,
            0x3c040031, 0x0c04000c, 0x24848000, 0, 0, 0, 0, 0,
            0x00a0302d, 0x27bdfef0, 0x0080282d, 0xffbf0100, 0x0c040014, 0x03a0202d)

    def hits(text=code, literal=msg, names=labels, units=(), prefix=bytes(8)):
        retail = binary.Retail([section(".text", BASE, words(*text).ljust(96, b"\0")),
                                section(".rodata", start-8, prefix+literal)], names)
        return format_fields.sites(retail, units)

    assert hits() == {start+12}
    for i, word in enumerate(code):
        if word:
            assert not hits(text=code[:i]+(0,)+code[i+1:])
    assert not hits(names=labels+[replace(labels[-1], address=BASE+88)])
    assert not hits(names=labels+[binary.Symbol("other", start+12, False)])
    assert not hits(names=labels+[binary.Symbol("inner", BASE+20, True)])
    assert not hits(names=labels+[binary.Symbol("alias", BASE+80, True)])
    assert not hits(names=labels+[binary.Symbol("earlier", start-4, False, 16)])
    assert not hits(prefix=b"nonempty")
    assert not hits(literal=msg[1:])
    assert not hits(literal=b"a"*248+msg)
    for wrong in (msg[:-1], msg[:-1]+b"!", b"%"+msg[1:], b"\x01"+msg[1:], msg.replace(b"8x", b"8s")):
        assert not hits(literal=wrong)
    piece = batch.Piece(".rodata", start+12, 4, ALPHA.obj, ".rodata")
    unit = batch.Unit("src/a.c", ALPHA.obj, "", ".text", BASE+80, 4, 0, 0, (), (), (), (piece,))
    assert not hits(units=[unit])
    for slot in (BASE+16, BASE+68):
        assert not hits(units=[replace(unit, start=slot, data=())])


def test_small_data_string_pointer_requires_an_exact_full_word():
    from dataclasses import replace

    from kl2lib import batch, binary, compare
    from test_batch import A, BASE, DATA
    from test_batch_scalars import section
    from test_ownership import words

    addr, pool = DATA.addr, DATA.addr+64
    small = batch.Piece(".sdata", addr, 4, A.obj, ".sdata")
    strings = batch.Piece(".rodata", pool, 8, A.obj, ".rodata")
    label = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    ref = compare.Reloc(0, 2, label)

    def sites(uses, addend=4, stored=pool+4):
        parts = {".text": compare.ObjSection(".text", bytes(8), 8, []),
                 ".sdata": compare.ObjSection(".sdata", words(addend), 4, uses),
                 ".rodata": compare.ObjSection(".rodata", b"one\0two\0", 8, [])}
        obj = compare.ObjectFile(parts, [label])
        retail = binary.Retail([section(".text", BASE, bytes(8)), section(".sdata", addr, words(stored)),
                                section(".rodata", pool, b"one\0two\0")], [])
        return batch.sites(obj, [], BASE, retail, [], (small, strings))

    assert sites([ref]) == ((addr, 2, ".rodata", pool+4),)
    assert batch.ALLOCATED[".rel.sdata"] == ("SHT_REL", 0, "apply REL")
    for bad in ([], [ref, ref], [replace(ref, type=4)], [replace(ref, offset=1)]):
        with pytest.raises(ValueError):
            sites(bad)
    with pytest.raises(ValueError, match="wrong relocation"):
        sites([ref], stored=pool)
    with pytest.raises(ValueError, match="leaves owned"):
        sites([ref], addend=8, stored=pool+8)
