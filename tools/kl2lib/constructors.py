"""Evidence for counted SN initialisers for handler vtables and vector bounds."""
import re
import struct

from . import binary, scalars, stage6
from .compare import R_MIPS_26, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .ownership import require
from .ui_fields import sequence


def function_key(name):
    return re.fullmatch(r"_GLOBAL_\$I\$([A-Za-z_]\w*)", name, re.ASCII)


def initialiser(name):
    if function_key(name):
        return True
    match = re.fullmatch(r"_GLOBAL_\$I\$(_([1-9][0-9]*)([A-Za-z_]\w*)\$[A-Za-z_]\w*)", name, re.ASCII)
    return match and match[2] == str(len(match[3]))


def vtable(name):
    match = re.fullmatch(r"_vt\$Q2([1-9][0-9]*)([A-Za-z_]+)([1-9][0-9]*)([A-Za-z_]+)", name)
    return match and match[1] == str(len(match[2])) and match[3] == str(len(match[4]))


def mapped(retail, name, section):
    entries = retail.by_name.get(name, ())
    require(len(entries) == 1, f"missing or ambiguous {name}")
    item, = entries
    require(retail.at[item.address] == entries and retail.section_of(item.address) == retail.section(section)
            and item.is_func == (section == ".text"), f"invalid placement of {name}")
    return item


def registration(retail, pc):
    count = mapped(retail, "__sn_cpp_structors_count", ".data")
    table = mapped(retail, "__sn_cpp_structors", ".data")
    require(count.size == 4 and count.address % 4 == 0 and count.address+4 == table.address
            and table.size == 4*retail.word(count.address) and table.size > 0
            and retail.read(table.address, table.size) is not None, "invalid constructor table")
    slots = [a for a in range(table.address, table.address+table.size, 4) if retail.word(a) == pc]
    require(len(slots) == 1, "missing or duplicate constructor slot")
    return slots[0]


def type_string(retail, pc):
    return ((retail.word(pc+36) & 65535) << 16) + stage6.signed(retail.word(pc+52))


def check_table(retail, sym, rtti):
    addr = sym.address
    require(vtable(sym.name) and not sym.local and sym.kind == "STT_OBJECT" and sym.section == ".rodata"
            and sym.size == 24 and not addr % 4 and mapped(retail, sym.name, ".rodata")
            == binary.Symbol(sym.name, addr, False, 24), "unproven handler vtable")
    raw = retail.read(addr, 24)
    require(raw is not None, "truncated vtable")
    a, fn, b, on, c, off = struct.unpack("<6I", raw)
    require(a == b == c == 0 and all(p in retail.function_at and len(retail.at[p]) == 1 for p in (fn, on, off))
            and retail.function_at[fn].span >= 76, "invalid handler entries")
    # The RTTI routine passes the qualified name in a1, completing it in the JAL slot.
    high, low = retail.word(fn+36), retail.word(fn+52)
    string = type_string(retail, fn)
    tag = sym.name[4:].encode("ascii") + b"\0"
    require(high >> 16 == 0x3c05 and low >> 16 == 0x24a5 and retail.word(fn+40) == 0x0200202d
            and retail.word(fn+44) >> 16 == 0x2786 and retail.word(fn+48) == 0x0c000000 | (rtti >> 2)
            and retail.section_of(string) == retail.section(".rodata") and retail.read(string, len(tag)) == tag,
            "wrong handler RTTI")


def vector_bounds(retail, unit, ctor, key):
    """The SN table names an entry keyed by the first global function."""
    pc = ctor.address
    require(ctor.size == 76 and pc+76 <= unit.start+unit.size
            and any(s.name == key and s.address == unit.start < pc and s.kind == "STT_FUNC"
                    and not s.local and s.section == ".text" and s.obj == unit.obj for s in unit.symbols)
            and not any(vtable(s.name) for s in unit.imports), "invalid vector initialiser")
    pieces = [p for p in unit.data if p.section == ".bss"]
    require(len(pieces) == 1 and pieces[0].size == 32 and pieces[0].selector == ".bss"
            and pieces[0].obj == unit.obj, "missing vector storage")
    lo = pieces[0].start
    hi = lo+16
    members = [s for s in unit.symbols if s.section == ".bss"]
    require(not lo % 16 and len(members) == 2 and {s.address for s in members} == {lo, hi}
            and all(s.local and s.obj == unit.obj and not s.size and s.kind == "STT_NOTYPE"
                    for s in members), "invalid vector pair")
    fields = [(pc+i, k, ".bss", target) for i, k, target in (
        (8, R_MIPS_HI16, lo), (20, R_MIPS_LO16, lo), (24, R_MIPS_HI16, hi),
        (40, R_MIPS_LO16, hi), (44, R_MIPS_LO16, hi), (60, R_MIPS_LO16, lo))]
    require(sorted(r for r in unit.relocations if pc <= r[0] < pc+76) == fields,
            "unexpected vector relocations")
    # Both bases are formed with signed lows. The final zero store occupies the return slot.
    a, b = lo & 65535, hi & 65535
    require(sequence(retail, pc, 0x3c013f80, 0x44810000, scalars.address_pair(lo, 5)[0],
                     0x3c01bf80, 0x44810800, 0x24a30000 | a, scalars.address_pair(hi, 4)[0],
                     0x3c01c000, 0x44811000, 0xe460000c, 0x24820000 | b, 0xe4810000 | b,
                     0xe4410004, 0xe4420008, 0xe440000c, 0xe4a00000 | a, 0xe4600004,
                     0x03e00008, 0xac600008), "invalid vector stores")


def counted_loops(code):
    """Execute only constant, side-effect-free countdowns over volatile GPRs.

    A branch-likely annuls its slot on fallthrough. No other instruction
    may be skipped, read an unknown register or change observable state.
    """
    require(code and not len(code) % 4, "invalid loop extent")
    words = [word for word, in struct.iter_unpack("<I", code)]
    require(words[-2:] == [0x03e00008, 0], "invalid loop return")
    regs, seen = {0: 0}, set()
    i, resume, branches = 0, None, 0
    for _ in range(65536):
        if i == len(words)-2:
            require(resume is None and branches and len(seen) == i, "incomplete countdown")
            return
        require(0 <= i < len(words)-2, "countdown outside constructor")
        seen.add(i)
        word = words[i]
        op, src, dst = word >> 26, word >> 21 & 31, word >> 16 & 31
        if op in (5, 21):  # BNE or BNEL
            delta = stage6.signed(word)
            require(resume is None and src in regs and dst in regs and i+1+delta >= 0
                    and delta < -1 and i+1 < len(words)-2, "invalid countdown branch")
            branches += 1
            if regs[src] != regs[dst]:
                resume = i+1+delta
            elif op == 21:
                i += 2
                continue
            else:
                resume = i+2
            i += 1
            continue
        if word:
            require(src in regs, "uninitialised counter")
            if op == 9:  # ADDIU with a constant or a decrement
                imm = stage6.signed(word)
                require(src == 0 or imm == -1, "unexpected counter increment")
                value = regs[src]+imm
            else:
                require(word & 0xfc1f07ff == 0x2d, "unexpected countdown instruction")
                dst, value = word >> 11 & 31, regs[src]  # DADDU rd,rs,zero
            require(2 <= dst <= 15 and -(1 << 31) <= value < 1 << 31, "unsafe counter")
            regs[dst] = value
        i, resume = (resume if resume is not None else i+1), None
    require(False, "unbounded countdown")


def section_initialiser(retail, unit, ctor, key):
    """Only the registered, complete constructor section may use a GCC initialiser key."""
    pc = ctor.address
    keys = [s for s in unit.symbols if s.kind == "STT_FUNC" and s.name == key and not s.local
            and s.obj == unit.obj and s.section == ".text"]
    absent = key in unit.unmapped_functions and ".text."+key in dict(unit.discarded)
    require(len(keys)+int(absent) == 1 and not any(vtable(s.name) for s in unit.imports)
            and mapped(retail, ctor.name, ".text").address == pc
            and any(p.obj == unit.obj and p.section == ".text" and p.selector == ".text."+ctor.name
                    and p.start == pc and p.size == ctor.size for p in unit.text_sections),
            "unproven section constructor")
    fields = sorted(r for r in unit.relocations if pc <= r[0] < pc+ctor.size)
    if not fields:
        counted_loops(retail.read(pc, ctor.size))
        return

    # A pair of integer colour vectors. The first SW and the ADDIU
    # share the upper half. Both vectors must be entirely initialised.
    parts = [p for p in unit.data if p.section == ".bss"]
    members = [s for s in unit.symbols if s.section == ".bss"]
    require(ctor.size == 60 and len(parts) == len(members) == 1, "missing colour storage")
    part, sym = parts[0], members[0]
    base = part.start
    require(part.selector == ".bss" and not base % 16 and part.size == 32 and part.obj == unit.obj == sym.obj
            and sym.local and not sym.size and sym.kind == "STT_NOTYPE" and sym.address == base
            and fields == [(pc+4, R_MIPS_HI16, ".bss", base), (pc+8, R_MIPS_LO16, ".bss", base),
                           (pc+16, R_MIPS_LO16, ".bss", base)], "wrong colour vector bounds")
    hi, lo = scalars.address_pair(base, 2)
    a, b, c = (retail.word(pc+i) & 255 for i in (0, 12, 20))
    require(sequence(retail, pc, 0x24030000 | a, hi, 0xac430000 | base & 65535,
                     0x24050000 | b, lo, 0x24040000 | c, 0xac430008, 0xac430004, 0xac45000c,
                     0x24420010, 0xac45000c, 0xac440008, 0xac440000, 0x03e00008, 0xac440004),
            "invalid colour vector stores")


def verify(retail, unit):
    """Prove the entire initialiser, including every store, loop and input REL."""
    ctors = [s for s in unit.symbols if initialiser(s.name)]
    require(len(ctors) == 1, "expected a single initialiser")
    ctor, = ctors
    pc = ctor.address
    require(ctor.kind == "STT_FUNC" and not ctor.local and ctor.section == unit.section == ".text"
            and ctor.obj == unit.obj and unit.start <= pc, "invalid constructor extent")
    slot = registration(retail, pc)
    key = function_key(ctor.name)
    if key:
        if hasattr(unit, "unmapped_functions"):
            section_initialiser(retail, unit, ctor, key[1])
        else:
            vector_bounds(retail, unit, ctor, key[1])
        return slot
    require(ctor.size == 196 and pc+196 == unit.start+unit.size, "invalid constructor extent")
    parts = {p.section: p for p in unit.data if p.section in (".data", ".sdata")}
    require(len(parts) == 2 and all(p.obj == unit.obj and p.selector == p.section for p in parts.values())
            and parts[".data"].size == 176 and parts[".sdata"].size == 40, "wrong handler sections")
    data, small = parts[".data"].start, parts[".sdata"].start
    members = [s for s in unit.symbols if s.section in parts]
    expected = {(".data", data+i, n) for i, n in ((0, 12), (16, 24), (40, 36), (80, 96))}
    expected.update((".sdata", small+i, 8) for i in (8, 16, 24, 32))
    expected.add((".sdata", small, 4))
    require(len(members) == len(expected) and all(s.obj == unit.obj and not s.local and s.kind == "STT_OBJECT"
                                                 for s in members)
            and {(s.section, s.address, s.size) for s in members} == expected
            and any(s.address == small and "_GLOBAL_$I$"+s.name == ctor.name for s in members),
            "unproven handler ownership")

    tables = sorted((s for s in unit.imports if vtable(s.name)), key=lambda s: s.address)
    require(len(tables) == 8 and all(s.address == tables[0].address+24*i for i, s in enumerate(tables)),
            "incomplete handler tables")
    rtti = mapped(retail, "__rtti_si", ".text").address
    fields = []
    pairs = []
    for s, (hi, lo, reg) in zip(tables, ((33, 36, 3), (17, 19, 2), (6, 13, 9), (5, 8, 3),
                                         (4, 12, 8), (3, 11, 7), (2, 10, 6), (0, 7, 5))):
        check_table(retail, s, rtti)
        pairs.append(scalars.address_pair(s.address, reg))
        fields.extend([(pc+4*hi, R_MIPS_HI16, s.name, s.address), (pc+4*lo, R_MIPS_LO16, s.name, s.address)])
    for hi, lo, offset in ((1, 14, 4), (9, 16, 20), (15, 21, 40), (34, 35, 80)):
        fields.extend([(pc+4*hi, R_MIPS_HI16, ".data", data+offset),
                       (pc+4*lo, R_MIPS_LO16, ".data", data+offset)])
    fields.extend((pc+4*i, R_MIPS_GPREL16, ".sdata", small+j) for i, j in ((18, 12), (20, 20), (22, 28), (24, 36)))
    require(sorted(r for r in unit.relocations if pc <= r[0] < pc+196) == sorted(fields),
            "unexpected constructor relocations")

    a, b, c, d, e, f, g, h = pairs
    x, y = scalars.address_pair(data+40, 10), scalars.address_pair(data+80, 2)
    gp = small-retail.gp
    require(-32768 <= gp+12 <= gp+36 < 32768 and sequence(retail, pc,
        h[0], scalars.address_pair(data+4, 2)[0], g[0], f[0], e[0], d[0], c[0], h[1], d[1],
        scalars.address_pair(data+20, 4)[0], g[1], f[1], e[1], c[1], 0xac450000 | (data+4) & 65535,
        x[0], 0xac830000 | (data+20) & 65535, b[0], 0xaf860000 | (gp+12) & 65535, b[1],
        0xaf870000 | (gp+20) & 65535, x[1], 0xaf880000 | (gp+28) & 65535, 0x24030002,
        0xaf890000 | (gp+36) & 65535, 0x2404ffff, 0xad420004, 0x2463ffff, 0x254a000c, 0, 0,
        0x1464fffa, 0, a[0], y[0], y[1], a[1], 0x24040007, 0x2405ffff, 0, 0xac430004, 0x2484ffff,
        0x2442000c, 0, 0, 0x1485fffa, 0, 0x03e00008, 0), "invalid constructor stores")
    return slot


def verify_graph(retail, unit, units):
    """The SN slot and vtables stay retained. One compiled peer owns the methods and RTTI strings."""
    slot = verify(retail, unit)
    tables = [s for s in unit.imports if vtable(s.name)]
    ranges = [(slot, slot+4)] + [(s.address, s.address+s.size) for s in tables]
    require(not any(p.start < end and start < p.start+p.size for u in units for p in u.data
                    for start, end in ranges), "compiled constructor table or vtable")
    if not tables:  # The vector initialiser touches only its own BSS.
        return
    targets = {retail.word(t.address+i) for t in tables for i in (4, 12, 20)}
    peers = [u for u in units if u.obj != unit.obj and targets <= {
        s.address for s in u.symbols if s.obj == u.obj and s.kind == "STT_FUNC" and not s.local}]
    require(len(peers) == 1, "unproven handler methods")
    peer, = peers
    rtti = mapped(retail, "__rtti_si", ".text").address
    for t in tables:
        pc = retail.word(t.address+4)
        string = type_string(retail, pc)
        require(any(p.obj == peer.obj and p.section == ".rodata" and p.start <= string
                    and string+len(t.name[4:])+1 <= p.start+p.size for p in peer.data)
                and (pc+36, R_MIPS_HI16, ".rodata", string) in peer.relocations
                and (pc+52, R_MIPS_LO16, ".rodata", string) in peer.relocations
                and (pc+48, R_MIPS_26, "__rtti_si", rtti) in peer.relocations,
                "missing RTTI owner relocations")
