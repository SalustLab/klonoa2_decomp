"""Counted vector initialisers and retained MIPS control flow."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, constructors
from test_ownership import RET, words


BASE = 0x100000


def vectors():
    code = words(RET, 0, 0x3c013f80, 0x44810000, 0x3c050013, 0x3c01bf80,
                 0x44810800, 0x24a39000, 0x3c040013, 0x3c01c000, 0x44811000,
                 0xe460000c, 0x24829010, 0xe4819010, 0xe4410004, 0xe4420008,
                 0xe440000c, 0xe4a09000, 0xe4600004, RET, 0xac600008, 0, RET, 0)
    name = "_GLOBAL_$I$draw"
    data = words(2, BASE, BASE+8)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), bytearray(code)),
                            binary.Section(".data", 0x120000, 12, bytearray(data)),
                            binary.Section(".bss", 0x129000, 32, None)],
                           [binary.Symbol("draw", BASE, True), binary.Symbol(name, BASE+8, True),
                            binary.Symbol("__sn_cpp_structors_count", 0x120000, False, 4),
                            binary.Symbol("__sn_cpp_structors", 0x120004, False, 8)])
    symbols = (batch.Symbol("draw", BASE, 8, ".text", "/v.o", "STT_FUNC", False),
               batch.Symbol(name, BASE+8, 76, ".text", "/v.o", "STT_FUNC", False),
               batch.Symbol("lo", 0x129000, 0, ".bss", "/v.o", "STT_NOTYPE", True),
               batch.Symbol("hi", 0x129010, 0, ".bss", "/v.o", "STT_NOTYPE", True))
    fields = tuple((BASE+i, k, ".bss", addr) for i, k, addr in (
        (16, 5, 0x129000), (28, 6, 0x129000), (32, 5, 0x129010),
        (48, 6, 0x129010), (52, 6, 0x129010), (68, 6, 0x129000)))
    piece = batch.Piece(".bss", 0x129000, 32, "/v.o", ".bss")
    return retail, batch.Unit("v.cc", "/v.o", "pin", ".text", BASE, len(code), 4, 0,
                              symbols, (), fields, (piece,))


def test_registered_vector_initialiser():
    retail, unit = vectors()
    assert constructors.verify(retail, unit) == 0x120008
    checked = batch.checked_handlers(retail, unit)
    constructors.verify_graph(retail, checked, [checked])
    assert batch.symbol_name(checked.symbols[1], True) == "_GLOBAL_$I$draw"
    with pytest.raises(ValueError):
        batch.symbol_name(unit.symbols[1], True)
    with pytest.raises(ValueError):
        batch.symbol_name(checked.symbols[1], False)
    for name in ("_GLOBAL_$I$other", "_GLOBAL_$I$draw\n", "_GLOBAL_$I$draw;", "_GLOBAL_$D$draw"):
        changed = replace(unit.symbols[1], name=name)
        with pytest.raises(ValueError):
            batch.checked_handlers(retail, replace(unit, symbols=(unit.symbols[0], changed, *unit.symbols[2:])))
    for bad in (replace(unit, relocations=unit.relocations[1:]), replace(unit, imports=(replace(unit.symbols[2], name="_vt$Q23box1A"),)),
                replace(unit, symbols=unit.symbols[:-1]), replace(unit, data=())):
        with pytest.raises(ValueError):
            constructors.verify(retail, bad)
    peer = replace(unit, data=(batch.Piece(".data", 0x120008, 4, "/peer.o", ".data"),))
    with pytest.raises(ValueError):
        constructors.verify_graph(retail, unit, [unit, peer])


@pytest.mark.parametrize("section,offset", [(".data", 8), (".text", 16), (".text", 52), (".text", 80)])
def test_reject_changed_slot_address_or_store(section, offset):
    retail, unit = vectors()
    retail.section(section).data[offset] ^= 1
    with pytest.raises(ValueError):
        constructors.verify(retail, unit)


def scan(caller, callee, *, alias=None):
    code = caller + callee
    labels = [binary.Symbol("caller", BASE, True), binary.Symbol("callee", BASE+len(caller), True)]
    if alias is not None:
        labels.append(binary.Symbol("extra", BASE+alias, True))
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code)], labels)
    return list(batch.hilo(code, {0x350001}, retail=retail))


@pytest.mark.parametrize("first", [0x30820007, 0x2cc20010])
def test_argument_mask_or_bound_kills_stale_result(first):
    caller = words(0x3c020035, 0x0c040008, 0x24440008, 0x0040282d, 0x24a50001, RET, 0, 0)
    body = words(first, 0x14400001, 0, RET, 0)
    stale = (BASE, BASE+16, 0x350001, True)
    assert scan(caller, body) == [(BASE, BASE+8, 0x350008, False)]
    assert stale in scan(caller, body, alias=8)
    assert stale in scan(caller, body, alias=32)
    assert stale in scan(caller, words(0x30420007)+body[4:])
    assert stale in scan(caller, words(0x30830007)+body[4:])


def test_repeated_raw_names_need_local_ownership_and_placement():
    from kl2lib import progress

    symbols = [binary.Symbol("Init", BASE+i, True) for i in (0, 16)]
    retail = binary.Retail([binary.Section(".text", BASE, 32, bytes(32))], symbols)
    ledger = [progress.Entry(BASE, "Init", "a.cc", 16), progress.Entry(BASE+16, "Init", "b.cc", 16)]
    assert batch._cpp_mapping(retail, "Init", ledger, BASE, local_source="a.cc") == symbols[0]
    for source in (None, "b.cc", "unknown.cc"):
        with pytest.raises(ValueError):
            batch._cpp_mapping(retail, "Init", ledger, BASE, local_source=source)
    with pytest.raises(ValueError):
        batch.binding(retail, "Init", 0, cpp_ledger=ledger)
    retail.at[BASE].append(binary.Symbol("alias", BASE, True))
    with pytest.raises(ValueError):
        batch._cpp_mapping(retail, "Init", ledger, BASE, local_source="a.cc")


def test_unwind_replaces_normal_return_even_in_a_loop():
    # The backward edge is reachable through an ordinary call, but the
    # unwinder replaces the saved return address with a local trampoline.
    caller = words(0x8e460008, 0x3c120035, 0x0c040008, 0, 0x1000fffb, 0, RET, 0)
    body = words(0x27bdffb0, 0xffbf0040, 0x03a0f02d, 0,
                 0x3c030010, 0x8fc80018, 0x2465005c, 0x8cc30000, 0x27c40040, 0x8d070000,
                 0xac850000, 0x0040202d, 0x00671823, 0x10000003, 0x8fc20014,
                 0x00800008, 0x03a3e821, 0x03c0e82d, 0xdfbf0040, 0xdfbe0030, RET, 0x27bd0050)
    stale = (BASE+4, BASE, 0x350008, True)
    assert stale not in scan(caller, body)
    for index, value in ((3, 0x1000000d), (6, 0x24650060), (8, 0x27c40038), (10, 0),
                         (15, RET), (18, 0xdfbf0038), (19, 0xdfbf0030)):
        assert stale in scan(caller, body[:4*index]+words(value)+body[4*index+4:])
    assert stale in scan(caller, body, alias=12)
    assert stale in scan(caller, body, alias=32)
    assert stale in scan(caller[:8]+words(0x0320f809)+caller[12:], body)


def test_retained_glyph_word_requires_proven_codes_and_private_rodata():
    from kl2lib import hilo_proof

    site, target = 0x120000, 0x140003
    retail = binary.Retail([binary.Section(".text", BASE, 8, words(RET, 0)),
                            binary.Section(".data", site, 4, words(target)),
                            binary.Section(".rodata", 0x140000, 8, b"example\0")], [])
    proof = hilo_proof.Callers([], {}, [], retail)
    part = batch.Piece(".rodata", 0x140000, 8, "/a.o", ".rodata")
    fields = ((BASE, 5, ".rodata", part.start), (BASE+4, 6, ".rodata", part.start))
    unit = batch.Unit("a.c", "/a.o", "pin", ".text", BASE, 8, 0, 0, (), (), fields, (part,))

    def witness(kind="font dimensions and codes", owner=unit, addr=target):
        return batch.literal_proof(proof, site, ".data", addr, {addr: part}, set(), (),
                                   units=[owner], numeric={site: kind})

    assert witness() == (site, target, "font dimensions and codes", ".rodata", 0x140000, 8)
    assert not witness("route distance")
    assert not witness(addr=target+1)
    assert not witness(owner=replace(unit, relocations=fields[:1]))
    assert not witness(owner=replace(unit, data=()))
    retail.at[site] = [binary.Symbol("pointer", site, False, 4)]
    assert not witness()


def test_sign_extended_arguments_before_result_kill():
    caller = words(0x3c020035, 0x0c040008, 0, 0x0040282d, 0x24a50001, RET, 0, 0)
    body = words(0x00042400, 0x00042403, 0x00052c00, 0x00052c03, 0x3c030037, 0x240200f0, RET, 0)
    assert not scan(caller, body)
    for i in range(0, 24, 4):
        assert scan(caller, body[:i]+words(0x0040802d)+body[i+4:])


def joined(body, high, low, *, rel=True, extra=(), dest=0x350004, pointer=0):
    from kl2lib import hilo_proof

    start = BASE+len(body)
    code = body+words(0x3c020035, 0x24420004, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code),
                            binary.Section(".data", 0x350000, 32, words(pointer)+bytes(28))],
                           [binary.Symbol("caller", BASE, True), binary.Symbol("peer", start, True),
                            binary.Symbol("state", 0x350000, False, 32), *extra])
    proof = hilo_proof.Callers([], {}, [], retail)
    symbol = batch.Symbol("state", 0x350000, 32, ".data", "/owner.o", "STT_OBJECT", False)
    fields = ((start, 5, "state", dest), (start+4, 6, "state", dest))
    peer = batch.Unit("peer.c", "/peer.o", "pin", ".text", start, 16, 0, 0, (), (symbol,),
                      fields if rel else fields[:1])
    return proof.joined(BASE+high, BASE+low, dest, symbol, [peer])


def test_join_requires_matching_definitions_and_independent_relocations():
    body = words(0x14800003, 0x3c020035, 0, 0x3c020035, 0x24420004, RET, 0)
    assert joined(body, 4, 16)
    assert joined(body, 12, 16)
    assert not joined(body, 4, 16, rel=False)
    assert not joined(body, 4, 16, dest=0x350008)
    assert not joined(body, 4, 16, extra=[binary.Symbol("entry", BASE+16, True)])
    assert not joined(body, 4, 16, extra=[binary.Symbol("alias", 0x350000, False, 32)])
    for bad in (0x3c020036, 0x0080102d, 0x8c820000, 0x0085100a):
        assert not joined(body[:12]+words(bad)+body[16:], 4, 16)
    # A likely branch annuls the LUI on the other arm.
    assert not joined(words(0x54800003, 0x3c020035, 0, 0)+body[16:], 4, 16)


def test_loop_proof_rejects_clobber_or_unknown_call():
    body = words(0x3c100035, 0, 0x0c040009, 0, 0x26040004, 0x1480fffc, 0, RET, 0)
    assert joined(body, 0, 16)
    assert not joined(body[:24]+words(0x0080802d)+body[28:], 0, 16)
    assert not joined(body[:8]+words(0x0320f809)+body[12:], 0, 16)
    assert not joined(body[:8]+words(0x0c04000a)+body[12:], 0, 16)
    assert not joined(words(0x3c020035)+body[4:16]+words(0x24440004)+body[20:], 0, 16)


def test_stack_save_must_survive_until_restore():
    from kl2lib.hilo_proof import saved_across_call

    def accepts(body):
        retail = binary.Retail([binary.Section(".text", BASE, len(body), body)],
                               [binary.Symbol("save", BASE, True)])
        return saved_across_call(retail, 0x0c040000, 16)

    body = words(0x27bdffe0, 0xffb00010, 0x0080802d, 0, 0xdfb00010, RET, 0x27bd0020)
    assert accepts(body)
    for i, word in ((0, 0x27bdfff0), (1, 0xffb00008), (3, 0xafa00014), (3, 0x27bd0010),
                    (3, 0x10000001), (4, 0xdfb00018), (6, 0x0080802d)):
        assert not accepts(body[:4*i]+words(word)+body[4*i+4:])


def test_stored_code_pointer_is_another_entry_to_the_low():
    body = words(0x14800003, 0x3c020035, 0, 0x3c020035, 0x24420004, RET, 0)
    assert not joined(body, 4, 16, pointer=BASE+16)
