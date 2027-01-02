"""A retained HI/LO pair needs an independent compiler anchor in its data owner."""
from dataclasses import replace

import pytest

from kl2lib import batch, binary, hilo_proof, progress, section_pairs
from test_ownership import RET, words

BASE, DATA = 0x100000, 0x378120
HI, LO = 0x3c100038, 0x8e028120
ADDR = 0x26028120
PEER = (0x3c030038, 0, 0xac658120, RET, 0)


def fixture(code, *, peer=PEER, sec=".data", local=False, size=4, mapped=True, extras=(),
            kind="STT_OBJECT", ledger=(), n=1):
    start = BASE + 4*len(code)
    blob = words(*code, *(peer*n))
    obj = "provider.o"
    sym = batch.Symbol("field", DATA, size, sec, obj, kind, local)
    part = batch.Piece(sec, DATA, size or 48, obj, sec)
    functions, symbols, rels = [], [binary.Symbol("consumer", BASE, True)], []
    for i in range(n):
        pc = start + 4*i*len(peer)
        name = "source" + str(i)
        functions.append(batch.Symbol(name, pc, 4*len(peer), ".text", obj, "STT_FUNC", False))
        symbols.append(binary.Symbol(name, pc, True))
        rels.extend([(pc, 5, sec, DATA), (pc+8, 6, sec, DATA)])
    if mapped:
        symbols.append(binary.Symbol(sym.name, DATA, False, size or 4))
    retail = binary.Retail([binary.Section(".text", BASE, len(blob), blob),
                            binary.Section(sec, DATA, part.size, None if sec == ".bss" else bytes(part.size))],
                           [*symbols, *extras])
    unit = batch.Unit("src/source.c", obj, "-", ".text", start, 4*n*len(peer), 0, 0,
                      (*functions, sym), (), tuple(rels), (part,))
    return hilo_proof.Callers([], {}, ledger, retail), unit


def checked(case, h=0, l=1, *, target=DATA):
    proof, owner = case
    dest = next((s for s in owner.symbols if s.address == target and not s.local), None)
    return section_pairs.prove(proof, BASE+4*h, BASE+4*l, target, dest, [owner])


def test_join_requires_all_upper_definitions_and_the_compiler_anchor():
    # A conditional branch either keeps the initial upper or executes a second LUI.
    code = (HI, 0x10400002, 0, HI, LO, RET, 0)
    case = fixture(code)
    assert checked(case, 0, 4) == "section pair"
    assert checked(case, 3, 4) == "section pair"
    assert case[0].used == {(BASE, BASE+16, DATA): ("src/source.c", "field", "section pair"),
                            (BASE+12, BASE+16, DATA): ("src/source.c", "field", "section pair")}
    for change in (HI-1, 0x24100001, 0x8c500000):
        assert not checked(fixture((*code[:3], change, *code[4:])), 0, 4)
    # The taken side executes the delay slot. The untaken likely side annuls it.
    assert checked(fixture((0x10400002, HI, 0, LO, RET, 0)), 1, 3)
    assert not checked(fixture((0x50400002, HI, 0, LO, RET, 0)), 1, 3)


def test_call_and_slot_are_distinct_program_points():
    call = 0x0c040005
    code = (HI, call, LO, RET, 0)
    assert checked(fixture(code), 0, 2)
    # The callee destroys v1, but never uses s0.
    assert checked(fixture((HI, call, 0, LO, 0)), 0, 3)
    assert not checked(fixture((0x3c030038, call, 0, 0x8c628120, 0)), 0, 3)
    assert not checked(fixture((HI, 0x0060f809, 0, LO, 0)), 0, 3)
    assert not checked(fixture((HI, call, 0, LO, 0), peer=(0x3c030038, 0x24100000, *PEER[2:])), 0, 3)


@pytest.mark.parametrize("options", [
    dict(peer=(0x3c030038, 0x24030000, *PEER[2:])),
    dict(peer=(0x3c030038, 0, 0xac648124, RET, 0)),
    dict(peer=(0x3c030038, 0, 0xac848120, RET, 0)),
    dict(peer=(0x3c030038, 0, 0x34638120, RET, 0)),
    dict(peer=(0x3c030038, 0, 0xac658120, 0x08040001, 0)),
    dict(extras=(binary.Symbol("alias", DATA, False, 4),)),
    dict(extras=(binary.Symbol("other", DATA-4, False, 8),)),
    dict(extras=(binary.Symbol("field", DATA+8, False, 4),)),
    dict(extras=(binary.Symbol("other", BASE, True),)),
    dict(ledger=(progress.Entry(BASE, "consumer", "src/other.c", 16),)),
    dict(size=2), dict(local=True, size=8), dict(mapped=False), dict(kind="STT_NOTYPE"),
])
def test_bad_owner_ambiguous_entry_or_wrong_peer(options):
    case = fixture((HI, LO, RET, 0), **options)
    assert not checked(case)
    assert not case[0].used


def test_private_destination_requires_the_local_word_or_unique_bss_base():
    code = (HI, LO, RET, 0)
    assert checked(fixture(code, local=True))
    table = dict(local=True, sec=".bss", size=0, kind="STT_NOTYPE", n=2,
                 peer=(0x3c030038, 0, 0x24638120, RET, 0))
    assert checked(fixture((HI, ADDR, RET, 0), **table))
    assert checked(fixture((HI, 0xae118120, RET, 0), **table))
    for bad in [dict(mapped=False), dict(local=False), dict(size=4), dict(n=1), dict(sec=".data"),
                dict(extras=(binary.Symbol("second", DATA+8, False, 4),))]:
        assert not checked(fixture((HI, ADDR, RET, 0), **(table | bad)))
    assert not checked(fixture(code, local=True, mapped=False, n=2))
    assert not checked(fixture((HI, 0x8e028124, RET, 0), **table), target=DATA+4)


def test_section_and_symbol_ownership_are_exact():
    code = (HI, LO, RET, 0)
    assert checked(fixture(code, mapped=False, n=2))
    proof, owner = fixture(code)
    s = owner.symbols[-1]
    for bad in [replace(owner, relocations=owner.relocations[:1]), replace(owner, symbols=owner.symbols+(s,)),
                replace(owner, data=()), replace(owner, symbols=(s,)), replace(owner, obj="wrong.o")]:
        assert not checked((proof, bad))
    for dest in (None, replace(s, local=True), replace(s, name="alias")):
        assert not section_pairs.prove(proof, BASE, BASE+4, DATA, dest, [owner])
    assert not section_pairs.prove(proof, BASE, BASE+4, DATA, s, [owner, owner])
    assert not proof.used
    for low in (LO+4, 0x8c628120, 0x36028120, 0x8e008120, 0x86028120):
        assert not checked(fixture((HI, low, RET, 0)))


def callback_loop(*, change=None, pointer=0, extra=0):
    # Only a setter isolated after a return can write the guarded callback.
    # A direct callee saves s0 in its own first JAL slot.
    code = [
        0x27bdffd0, 0xffb00000, 0xffb10010, 0xffbf0020, HI, 0x3c110038,
        0x8e238124, 0x10600003, 0, 0x0060f809, 0, 0x0c040015, 0, LO,
        0x1000fff7, 0,
        0x3c030038, 0, 0xac658120, RET, 0,
        0x27bdfff0, 0x0c040010, 0xffb00000, 0x24100000, 0xdfb00000, RET, 0x27bd0010,
        0x3c030038, 0x8c628124, 0xac648124, RET, 0,
    ]
    if change:
        code[change[0]] = change[1]
    desc = [("producer", 16, 5), ("callee", 21, 7), ("setter", 28, 5)]
    funcs = [batch.Symbol(name, BASE+4*i, 4*n, ".text", "obj", "STT_FUNC", False) for name, i, n in desc]
    data = [batch.Symbol(name, DATA+4*i, 4, ".data", "obj", "STT_OBJECT", False)
            for i, name in enumerate(("field", "hook"))]
    syms = [binary.Symbol("consumer", BASE, True)]
    syms.extend(binary.Symbol(f.name, f.address, True) for f in funcs)
    syms.extend(binary.Symbol(d.name, d.address, False, 4) for d in data)
    retail = binary.Retail([binary.Section(".text", BASE, 4*len(code), words(*code)),
                            binary.Section(".data", DATA, 12, words(0, pointer, extra))], syms)
    rel = tuple((BASE+4*i, k, ".data", DATA+d) for i, k, d in
                [(16, 5, 0), (18, 6, 0), (28, 5, 4), (29, 6, 4), (30, 6, 4)])
    owner = batch.Unit("src/provider.c", "obj", "-", ".text", BASE+64, 68, 0, 0,
                       (*funcs, *data), (), rel, (batch.Piece(".data", DATA, 8, "obj", ".data"),))
    return hilo_proof.Callers([], {}, [], retail), owner


def test_guarded_callback_loop_requires_a_closed_null_slot_and_preserved_base():
    case = callback_loop()
    assert checked(case, 4, 13) == "guarded callback"
    assert checked(case, 5, 6, target=DATA+4) == "guarded callback"
    for bad in [dict(pointer=1), dict(extra=BASE+112), dict(extra=DATA+4), dict(extra=BASE+52)]:
        assert not checked(callback_loop(**bad), 4, 13)
    for change in [(1, 0xffb00030), (7, 0x14600003), (8, 0x24030001), (9, 0x0040f809),
                   (10, 0x24100000), (11, 0x0c04001c), (14, 0x1000fffa), (15, 0x24100000),
                   (21, 0x27bdfff8), (23, 0xffb00001), (25, 0xdfb00008), (26, 0x00600008),
                   (27, 0x27bd0020), (29, 0x24628124), (30, 0xac648120)]:
        assert not checked(callback_loop(change=change), 4, 13), change


def table_loop(*, change=None, leaf=0, pointer=None, writer=None, remove_rel=False, tail=(),
               prefix=(0x318c0001, 0x31ad0001, 0x32f70001), slot=0, caller=None, incoming_rel=True):
    # Two slot arrays with stride 128 and two independent two-entry tables.
    code = [
        0x27bdffc0, 0x24020080, 0xffb40010, 0x0080a02d, 0xffb50020, 0x02822818,
        0x3c150038, 0xffbf0030, 0x26a48120, 0x24830028, 0, 0, 0x00a38021,
        0x8e02fff8, 0, 0x0220202d, 0x0040f809, 0x26520001, 0x8e030000,
        0x26240070, 0x26100004, 0x0060f809, 0x2631001c, 0x8e620000, 0x0242102a,
        0x5440fff5, 0x8e02fff8, 0, 0x26a58120, RET, 0,
    ]
    if change:
        code[change[0]] = change[1]
    targets = []
    for _ in range(4):
        targets.append(BASE+4*len(code))
        code.extend((leaf, RET, slot))
    if pointer is not None:
        targets[0] = pointer
    start = BASE+4*len(code)
    fill = [
        0x3c110038, 0x26278120, 0x24020080, 0x8cea0100, 0x01425018, 0x00171880,
        0x006a1821, 0x00e33021, 0x3c030038, 0x24638240, 0x000c4080, 0x01034021,
        0x8d0b0000, 0xaccb0020, 0x3c050038, 0x24a58248, 0x000d1080, 0x00451021,
        0x8c440000, 0xacc40028, RET, 0,
    ]
    if writer:
        fill[writer[0]] = writer[1]
    # Each index is masked to 0 or 1. Keep writer offsets relative to the first LUI.
    fill = [*prefix, *fill[:-2], *tail, *fill[-2:]]
    code.extend(fill)
    f = batch.Symbol("writer", start, 4*len(fill), ".text", "obj", "STT_FUNC", False)
    functions = [f]
    if caller is not None:
        pc = BASE+4*len(code)
        functions.append(batch.Symbol("caller", pc, 32, ".text", "obj", "STT_FUNC", False))
        code.extend((0x27bdffe0, 0xffbf0018, caller, 0x0c000000 | start >> 2,
                     0xafa90010, 0xdfbf0018, RET, 0x27bd0020))
    data = batch.Symbol("slots", DATA, 264, ".data", "obj", "STT_OBJECT", False)
    tables = [batch.Symbol(n, DATA+o, 0, ".data", "retained.o", "STT_OBJECT", False)
              for n, o in [("first", 288), ("other", 296)]]
    syms = [binary.Symbol("consumer", BASE, True), binary.Symbol(data.name, DATA, False, 264)]
    syms.extend(binary.Symbol(s.name, s.address, True) for s in functions)
    syms.extend(binary.Symbol(s.name, s.address, False, 8) for s in tables)
    retail = binary.Retail([binary.Section(".text", BASE, 4*len(code), words(*code)),
                            binary.Section(".data", DATA, 304, bytes(288)+words(*targets))], syms)
    rel = [(start+4*(i+len(prefix)), k, n, a) for j, n, a in [(0, ".data", DATA), (8, "first", DATA+288),
                                                (14, "other", DATA+296)] for i, k in [(j, 5), (j+1, 6)]]
    if remove_rel:
        rel.pop()
    if caller is not None and incoming_rel:
        rel.append((pc+12, 4, ".text.writer", start))
    owner = batch.Unit("src/owner.c", "obj", "-", ".text", start, sum(s.size for s in functions), 0, 0,
                       (*functions, data), tuple(tables), tuple(rel), (batch.Piece(".data", DATA, 264, "obj", ".data"),))
    return hilo_proof.Callers([], {}, [], retail), owner


def test_indexed_calls_must_match_compiled_stores_and_every_leaf():
    assert checked(table_loop(), 6, 28) == "table callbacks"
    for bad in (dict(leaf=0x24150000), dict(leaf=0x0040f809), dict(pointer=BASE),
                dict(pointer=BASE+124+12), dict(remove_rel=True)):
        assert not checked(table_loop(**bad), 6, 28)
    for change in [(1, 0x2402007c), (3, 0x00a0a02d), (8, 0x26a48124), (10, 0x24030000), (13, 0x8e02fff4),
                   (16, 0x0060f809), (20, 0x26100008), (25, 0x1440fff5), (26, 0x8e02fff4)]:
        assert not checked(table_loop(change=change), 6, 28), change
    for change in [(3, 0x8cea00fc), (4, 0), (5, 0x00171840), (10, 0x000c4040), (12, 0x8d0b0004),
                   (13, 0xaccb0024), (15, 0x24a58240), (19, 0xaccb0028)]:
        assert not checked(table_loop(writer=change), 6, 28), change


@pytest.mark.parametrize("change", [(21, 0xacc00028), (20, 0x1000fffe), (20, 0), (10, 0x00024080)])
def test_reject_wrong_table_index_and_unsafe_writer_exit(change):
    assert not checked(table_loop(writer=change), 6, 28)


def test_annulled_saved_register_restore_is_not_a_mandatory_restore():
    code = words(0x27bdffe0, 0xffbf0010, 0x0c04000a, 0xffb00000, 0x24100000, 0x5440fffe,
                 0xdfb00000, 0xdfbf0010, RET, 0x27bd0020, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code)],
                           [binary.Symbol("f", BASE, True), binary.Symbol("leaf", BASE+40, True)])
    proof = hilo_proof.Callers([], {}, [], retail)
    assert not section_pairs._saved_in_slot(proof, 0x0c040000, 16)


def test_table_access_uses_only_bounded_indices_and_closed_exits():
    assert checked(table_loop(prefix=(0x240c0001, 0x240d0000)), 6, 28)
    for prefix in ((), (0x318c0003, 0x31ad0001), (0x318c0001, 0x240d0002),
                   (0x318c0001, 0x31ad0001, 0x0040602d)):
        assert not checked(table_loop(prefix=prefix), 6, 28)
    for tail in [(0x10000001, 0), (0xacc00028,), (0x0c040001, 0), (0x00600008, 0), (0x241f0000,)]:
        assert not checked(table_loop(tail=tail), 6, 28)
    for bad in (dict(writer=(16, 0x00021080)), dict(leaf=0x241f0000), dict(slot=0x24150000)):
        assert not checked(table_loop(**bad), 6, 28)


def test_table_index_uses_the_argument_after_the_jal_slot_and_a_local_spill():
    # Caller writes the eleventh argument at sp+16 in the call slot.
    # Writer loads it above its frame, spills it locally and reloads the second index.
    prefix = (0x27bdffe0, 0x8fac0030, 0xafac000c, 0x8fad000c)
    good = dict(prefix=prefix, caller=0x24090001, writer=(21, 0x27bd0020))
    assert checked(table_loop(**good), 6, 28) == "table callbacks"
    for bad in [dict(caller=0x24090002), dict(caller=None), dict(incoming_rel=False),
                dict(writer=(21, 0x27bd0010)), dict(prefix=(*prefix[:3], 0xafa4000c, prefix[3])),
                dict(prefix=(*prefix[:3], 0xffa40008, prefix[3]))]:
        assert not checked(table_loop(**(good | bad)), 6, 28)


def test_table_index_joins_both_paths_and_annuls_only_untaken_likely_slot():
    # Only an ordinary BEQ executes the narrowing assignment on both paths.
    prefix = (0x240c0002, 0x10800002, 0x240c0001, 0, 0x31ad0001)
    assert checked(table_loop(prefix=prefix), 6, 28)
    assert not checked(table_loop(prefix=(prefix[0], 0x50800002, *prefix[2:])), 6, 28)
    assert not checked(table_loop(prefix=(*prefix[:3], 0x240c0002, prefix[4])), 6, 28)
    # Two different masked bits are merged with OR before scaling.
    assert checked(table_loop(prefix=(0x318c0001, 0x31ad0001, 0x018d6025)), 6, 28)
    assert not checked(table_loop(prefix=(0x318c0001, 0x31ad0001, 0x000d6840, 0x018d6025)), 6, 28)
