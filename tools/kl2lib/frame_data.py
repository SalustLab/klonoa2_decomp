"""The EE compiler's registered frame series and legacy exception tables.

A nonempty, null-terminated vector at the start of .data names each CIE.
Decode the retail records first. Only a complete set of matching functions,
section-relative RELs and bytes can claim one of the registered series.
"""
import re
import struct
from collections import Counter
from dataclasses import astuple, dataclass, replace

from . import binary, compare, constructors, stage6
from .ownership import require
from .scalars import address_pair
from .ui_fields import sequence


TABLE = ".gcc_except_table"
# CIE version 1: code/data alignment 1/-8, return register 64, CFA sp+0,
# return register in ra. The second encoding also carries a handler table.
_CIE = bytes.fromhex("10000000 00000000 0100 017840 0c1d00 09401f 00")
_EH = bytes.fromhex("18000000 00000000 01656800 00000000 017840 0c1d00 09401f 000000")


def key(name):
    return re.fullmatch(r"_GLOBAL_\$F\$([A-Za-z_]\w*)", name, re.ASCII)


@dataclass(frozen=True)
class Frame:
    name: str
    slot: int
    bases: dict

    def marker(self, section, name):
        return (section == ".data" and name in (self.name, "__FRAME_BEGIN__")
                or section == TABLE and TABLE in self.bases and name == "__EXCEPTION_TABLE__")


def _instructions(code, body):
    """Each advance_loc4 and save/CFA rule must describe the actual prologue."""
    i = pc = stack = 0
    saved, slots = set(), set()
    while i < len(body) and body[i]:
        require(body[i] == 4 and i+7 <= len(body), "invalid frame advance")
        step, = struct.unpack_from("<I", body, i+1)
        pc += step
        require(step and not step % 4 and pc <= len(code), "frame advance outside function")
        op = body[i+5]
        i += 6
        if op in (5, 12):
            require(i+2 <= len(body) and body[i] == (64 if op == 5 else 30), "invalid frame register")
            i += 1
        # The measured prologues need one or two bytes of canonical ULEB128.
        value = body[i]
        i += 1
        if value & 128:
            require(i < len(body) and 0 < body[i] < 128, "invalid frame offset")
            value = (value & 127) + (body[i] << 7)
            i += 1
        require(op not in saved, "duplicate frame rule")
        saved.add(op)
        if op == 14:  # DW_CFA_def_cfa_offset
            require(len(saved) == 1 and value and not value % 16, "invalid stack frame")
            stack = value
            expected = 0x27bd0000 | (-stack & 65535)
        elif op == 12:  # DW_CFA_def_cfa
            require(0x9e in saved and stack == value, "invalid frame pointer")
            expected = 0x03a0f02d
        else:
            require((op == 5 or 0x90 <= op <= 0x97 or op == 0x9e or 0xb4 <= op <= 0xbf)
                    and 0 < value*8 <= stack and value not in slots, "invalid frame save")
            slots.add(value)
            store = 0xffbf if op == 5 else (0xffa0 if op < 0xa0 else 0xe7a0) | (op & 31)
            expected = (store << 16) | (stack - value*8)
        require(struct.unpack_from("<I", code, pc-4)[0] == expected, "frame rule disagrees with prologue")
    require(len(body)-i < 4 and not any(body[i:]), "invalid frame padding")


def _handlers(retail, start, functions):
    """Triples of relocated offsets within one function, then two -1 words."""
    sec = retail.section(TABLE)
    require(sec.data is not None and len(sec.data) == sec.size, "missing or incomplete exception table")
    pc = start
    while True:
        require(not pc % 4 and sec.address <= pc <= sec.address+sec.size-8, "truncated exception table")
        if retail.read(pc, 8) == b"\xff"*8:
            require(pc > start, "empty exception table")
            return pc+8
        require(pc+12 <= sec.address+sec.size, "truncated exception entry")
        lo, hi, handler = struct.unpack("<III", retail.read(pc, 12))
        require(not (lo | hi | handler) % 4
                and any(a <= lo < hi <= handler < a+n for a, n in functions),
                "invalid exception range or landing pad")
        pc += 12


def _series(retail, root, limit, numeric):
    data = retail.section(".data")
    require(not root % 4 and data.address <= root < limit <= data.address+data.size, "invalid frame root")
    fields = {}
    handler = None
    if retail.read(root, len(_CIE)) == _CIE:
        cursor = root+len(_CIE)
    else:
        cie = retail.read(root, len(_EH))
        require(cie and cie[:12] + bytes(4) + cie[16:] == _EH, "invalid frame CIE")
        handler = retail.word(root+12)
        fields[root+12] = TABLE
        cursor = root+len(_EH)
    numeric.update((pc, "frame CIE") for pc in range(root+8, cursor, 4) if pc not in fields)
    functions = []
    while cursor+4 <= limit:
        length = retail.word(cursor)
        if not length:
            break
        end = cursor+4+length
        require(length >= 12 and not length % 4 and end <= limit
                and retail.word(cursor+4) == cursor+4-root, "invalid frame extent or CIE back-reference")
        pc, size = retail.word(cursor+8), retail.word(cursor+12)
        fn = retail.function_at.get(pc)
        require(fn and len(retail.at[pc]) == 1 and not pc % 8 and size > 0 and not size % 4
                and 0 <= fn.span-size < 8 and (not functions or pc == (sum(functions[-1])+7) & ~7),
                "invalid frame function")
        _instructions(retail.read(pc, size), retail.read(cursor+16, length-12))
        numeric.update((a, "frame CFI") for a in range(cursor+16, end, 4))
        functions.append((pc, size))
        fields[cursor+8] = ".text"
        cursor = end
    require(functions and cursor+4 <= limit, "unterminated frame series")
    table = (handler, _handlers(retail, handler, functions)) if handler is not None else None
    return functions, fields, cursor+4, table


def _registry(retail):
    data = retail.section(".data")
    for sec in (data, retail.section(".text")):
        require(sec.data is not None and len(sec.data) == sec.size, "missing or incomplete frame input")
    entries = retail.at.get(data.address, ())
    require(len(entries) == 1 and not entries[0].is_func and 8 <= entries[0].size <= data.size
            and not entries[0].size % 4, "invalid frame registry")
    stop = data.address+entries[0].size
    slots = {retail.word(pc): pc for pc in range(data.address, stop-4, 4)}
    require(not retail.word(stop-4) and len(slots)*4 == entries[0].size-4 and min(slots) >= stop,
            "invalid frame registration")
    numeric, records, registered = {}, {}, set()
    ordered = sorted(slots)
    for root, limit in zip(ordered, [*ordered[1:], data.address+data.size]):
        series = _series(retail, root, limit, numeric)
        starts = {pc for pc, _ in series[0]}
        require(registered.isdisjoint(starts), "duplicate frame registration")
        registered.update(starts)
        records[root] = (series, slots[root])
    return records, numeric


def scalars(retail):
    """Only decoded CIE/CFI words, never relocated PCs or exception pointers."""
    try:
        return _registry(retail)[1]
    except (ValueError, binary.BinaryError):
        return {}


def _replay(retail, part, base, end, fields, starts):
    require(part.data is not None and len(part.data) == part.size == end-base, "wrong frame section extent")
    payload = bytearray(part.data)
    for r in part.relocs:
        pc = base+r.offset
        section = fields.pop(pc, None)
        require(section and r.type == compare.R_MIPS_32
                and r.symbol == compare.ObjSymbol(section, section, 0, 0, "section", True),
                "invalid frame relocation")
        offset, = struct.unpack_from("<I", payload, r.offset)
        target = starts[section]+offset
        require(target == retail.word(pc), "wrong frame pointer")
        struct.pack_into("<I", payload, r.offset, target)
    require(not fields and retail.read(base, part.size) == payload, "unproven frame bytes or missing relocation")


def _markers(obj):
    alias = [s for s in obj.symbols if s.name.startswith("_GLOBAL_$F$")]
    begins = [s for s in obj.symbols if s.name == "__FRAME_BEGIN__"]
    handlers = [s for s in obj.symbols if s.name == "__EXCEPTION_TABLE__"]
    has_table = TABLE in obj.sections
    if not (alias or begins or handlers or has_table):
        return None
    require(len(alias) == len(begins) == 1 and ".data" in obj.sections, "missing or duplicate frame marker")
    name, offset = alias[0].name, begins[0].value
    first = next((s for s in obj.symbols if not s.local and s.section and s.kind in ("object", "func")), None)
    require(key(name) and first and key(name)[1] == first.name and offset >= 0 and not offset % 4
            and begins[0] == compare.ObjSymbol("__FRAME_BEGIN__", ".data", offset, 0, "notype", True)
            and alias[0] == compare.ObjSymbol(name, ".data", offset, 0, "object", False),
            "invalid frame marker")
    expected = [compare.ObjSymbol("__EXCEPTION_TABLE__", TABLE, 0, 0, "notype", True)] if has_table else []
    require(handlers == expected == [s for s in obj.symbols if s.section == TABLE and s.kind != "section"],
            "invalid exception marker")
    return name, offset, has_table


def prove(obj, retail, base, *, allow_boundary=False):
    """Check a complete object's frame aliases, function extents, bytes and RELs."""
    markers = _markers(obj)
    if not markers:
        return None
    name, offset, has_table = markers
    functions = sorted((base+s.value, s.size) for s in obj.symbols if s.kind == "func" and s.section == ".text")
    matches = [(root, record, slot) for root, (record, slot) in _registry(retail)[0].items()
               if record[0] == functions]
    if not matches and allow_boundary and not offset and not has_table:
        return retained(obj, retail, base)
    require(len(matches) == 1, "missing or ambiguous registered function series")
    root, (_, fields, end, table), slot = matches[0]
    start = root-offset
    require(start >= retail.section(".data").address and has_table == bool(table), "invalid frame placement")
    bases = {".data": start}
    if table:
        a, b = table
        bases[TABLE] = a
        _replay(retail, obj.sections[TABLE], a, b, {p: ".text" for p in range(a, b-8, 4)}, {".text": base})
    # Only complete callback objects may precede the CIE.
    members = [s for s in obj.symbols if s.section == ".data" and s.kind != "section"
               and s.name not in (name, "__FRAME_BEGIN__")]
    cursor = start
    for s in sorted(members, key=lambda s: s.value):
        require(s.kind == "object" and s.size == 4 and start+s.value == cursor < root
                and retail.word(cursor) in {pc for pc, _ in functions}, "invalid frame data prefix")
        fields[cursor] = ".text"
        cursor += 4
    require(cursor == root, "unowned frame data prefix")
    _replay(retail, obj.sections[".data"], start, end, fields, {**bases, ".text": base})
    return Frame(name, slot, bases)


def _address(retail, high, low, reg):
    a, b = retail.word(high), retail.word(low)
    value = ((a & 65535) << 16) + stage6.signed(b)
    require(0 <= value < 2**32 and (a, b) == address_pair(value, reg), "invalid vtable address pair")
    return value


def _exception_table(retail, sym, ledger, *, parent=False):
    """Three zero-adjustment slots: type descriptor, deleting destructor and what()."""
    tag = re.fullmatch(r"_vt\$([1-9][0-9]*)([A-Za-z_]\w*)", sym.name, re.ASCII)
    require(tag and tag[1] == str(len(tag[2])) and not sym.address % 8 and sym.size == 24
            and constructors.mapped(retail, sym.name, ".rodata") == sym, "invalid exception vtable")
    raw = retail.read(sym.address, 24)
    require(raw is not None, "truncated exception vtable")
    a, fn, b, dtor, c, what = struct.unpack("<6I", raw)
    require(a == b == c == 0 and len({fn, dtor, what}) == 3, "invalid exception vtable slots")
    for pc, sizes in ((fn, (64, 80)), (dtor, (48,)), (what, (40,))):
        entries = [e for e in ledger if e.address == pc]
        require(len(entries) == 1 and entries[0].size in sizes and pc in retail.function_at
                and len(retail.at[pc]) == 1 and retail.function_at[pc].span == entries[0].size,
                "invalid vtable callback extent")
    require(sequence(retail, what, 0x27bdfff0, 0x8c830000, 0xffbf0000, 0x8c620004, 0x0040f809, 0,
                     0x8c420000, 0xdfbf0000, 0x03e00008, 0x27bd0010), "invalid virtual dispatch")
    # The deleting destructor restores the base vptr even for a derived exception.
    base = _address(retail, dtor, dtor+8, 2)
    call = retail.word(dtor+28)
    require(retail.word(dtor+4) == 0x27bdfff0 and call >> 26 == 3 and (call & 0x3ffffff)*4 in retail.function_at
            and sequence(retail, dtor+12, 0xffbf0000, 0x30a50001, 0x10a00003, 0xac820000, call, 0, 0xdfbf0000,
                         0x03e00008, 0x27bd0010), "invalid deleting destructor")
    if base == sym.address:
        helper = constructors.mapped(retail, "__rtti_user", ".text").address
        require(retail.function_at[fn].span == 64 and sequence(retail, fn+32, 0x0200202d, 0x0c000000 | helper >> 2),
                "invalid base RTTI call")
        name = _address(retail, fn+28, fn+40, 5)
    else:
        require(not parent and len(retail.at.get(base, ())) == 1 and retail.function_at[fn].span == 80,
                "invalid base exception table")
        root, method, release = _exception_table(retail, retail.at[base][0], ledger, parent=True)
        helper = constructors.mapped(retail, "__rtti_si", ".text").address
        require(method == what and release == call and sequence(retail, fn+28, 0x0c000000 | root >> 2, 0)
                and sequence(retail, fn+52, 0x0c000000 | helper >> 2, 0x0200202d), "invalid derived RTTI call")
        name = _address(retail, fn+36, fn+44, 5)
    text = sym.name[4:].encode("ascii") + b"\0"
    require(retail.section_of(name) == retail.section(".rodata") and retail.read(name, len(text)) == text,
            "invalid exception RTTI name")
    return fn, what, call


def vtable_extent(retail, mapped, ledger):
    """Supply an extent for an implicit zero-size C++ vtable declaration."""
    _exception_table(retail, mapped, ledger)
    return mapped.size


@dataclass(frozen=True)
class Retained:
    """Discard only a redundant CIE. Its complete retail series remain registered."""
    name: str
    size: int
    entries: tuple  # (function address, size, registered pointer site)
    tables: tuple   # (registry slot, CIE, end of series)
    members: tuple = ()  # (native selector, address, size) of each live descriptor

    def joined(self, native):
        """Comparison view for check_section_data. Keep the actual input untouched."""
        if not self.members:
            return native
        prefix = b"".join(native.sections[name].data for name, _, _ in self.members)
        delta = len(prefix)
        original = native.sections[".data"]
        section = replace(original, data=prefix+original.data, size=delta+original.size,
                          relocs=[replace(r, offset=delta+r.offset) for r in original.relocs])
        offsets = {name: pc-self.members[0][1] for name, pc, _ in self.members}
        symbols = []
        for s in native.symbols:
            if s.section in offsets:
                if s.kind == "section":
                    continue
                s = replace(s, section=".data", value=offsets[s.section])
            elif s.section == ".data" and s.kind != "section":
                s = replace(s, value=delta)
            symbols.append(s)
        parts = {n: p for n, p in native.sections.items() if n not in offsets}
        return replace(native, sections={**parts, ".data": section}, symbols=symbols)

    def check_retained(self, owned, redirects):
        for slot, start, end in self.tables:
            require(all(pc not in owned for pc in range(slot, slot+4))
                    and all(pc not in owned for pc in range(start, end)), "overwritten frame registration")
        fields = {(site, pc) for site, pc, _ in redirects}
        require(all((site, pc) in fields for pc, _, site in self.entries), "missing retained frame edge")


def _references(obj, retail, text, origins):
    """Resolve every descriptor user, in the checker's and split object's coordinates."""
    result = []
    for name, part in obj.sections.items():
        partners = compare._pair_hi_lo(part.relocs)
        for r in part.relocs:
            target = r.symbol.section
            if not target or not (target == ".data" or target.startswith(".data.")):
                continue
            require(name in text and target in origins and part.data and id(r) in partners
                    and r.symbol == compare.ObjSymbol(target, target, 0, 0, "section", True),
                    "invalid descriptor reference")
            off, mate = r.offset, partners[id(r)].offset
            require(all(not i % 4 and 0 <= i <= len(part.data)-4 for i in (off, mate)), "invalid descriptor field")
            pc = text[name]
            a, b = (struct.unpack_from("<I", part.data, i)[0] for i in (off, mate))
            value = origins[target] + compare._decode(r.type, a, b, 0, 0)
            require((target == ".data" or value == origins[target])
                    and compare._decode(r.type, retail.word(pc+off), retail.word(pc+mate), 0, 0) == value,
                    "changed descriptor address")
            result.append((pc+off, r.type, value))
    return sorted(result)


def _whole_text(original, native, frame):
    """Only descriptor HI/LO fields may change when splitting data alone.

    Compare the real code sections directly. All unrelated bytes, RELs and
    definitions must agree after accounting for the separate local objects.
    """
    view = frame.joined(native)
    require(original.gp0 == view.gp0 and original.sections.keys() == view.sections.keys()
            and all(a == view.sections[k] for k, a in original.sections.items() if k != ".text")
            and Counter(map(astuple, original.symbols)) == Counter(map(astuple, view.symbols)),
            "changed descriptor variant inventory")
    a, b = original.sections[".text"], view.sections[".text"]
    require(a.data and b.data and len(a.data) == a.size == b.size == len(b.data)
            and len(a.relocs) == len(b.relocs), "changed descriptor code extent")
    offsets = {name: addr-frame.members[0][1] for name, addr, _ in frame.members}
    changed = set()
    for old, new in zip(a.relocs, b.relocs):
        if old == new:
            continue
        off = old.offset
        require(old.type in (compare.R_MIPS_HI16, compare.R_MIPS_LO16)
                and old.symbol.section == ".data" and new.symbol.section in offsets
                and (old.type, off) == (new.type, new.offset) and 0 <= off <= a.size-4
                and not off % 4 and off not in changed, "unexpected descriptor REL")
        offset = offsets[new.symbol.section]
        expected = 0 if old.type == compare.R_MIPS_HI16 else offset
        require(0 <= offset < 32768 and struct.unpack_from("<H", a.data, off)[0] == expected
                and b.data[off:off+2] == bytes(2), "wrong descriptor addend")
        changed.update((off, off+1))
    require(all(x == y or i in changed for i, (x, y) in enumerate(zip(a.data, b.data))),
            "changed descriptor instructions")


def _descriptors(obj, native, retail, base, start, offset):
    """Prove a complete run of live local (name, vptr) pairs before the CIE."""
    names = sorted((s for s in obj.symbols if s.section == ".data" and s.kind == "object" and s.local),
                   key=lambda s: s.value)
    require(len(names) >= 2 and offset == len(names)*8 and not start % 8
            and retail.read(start, offset) == obj.sections[".data"].data[:offset] == bytes(offset),
            "wrong descriptor interval")
    members = []
    for i, s in enumerate(names):
        selector = ".data."+s.name
        require(re.fullmatch(r"[A-Za-z_]\w*", s.name, re.ASCII) and s.value == i*8 and s.size == 8
                and native.sections.get(selector) == compare.ObjSection(selector, bytes(8), 8, [])
                and [t for t in native.symbols if t.section == selector] == [
                    compare.ObjSymbol(selector, selector, 0, 0, "section", True),
                    replace(s, section=selector, value=0)], "invalid separated descriptor")
        members.append((selector, start+s.value, s.size))
    starts = {name: addr for name, addr, _ in members}
    require(len(starts) == len(members) and starts.keys() == {n for n in native.sections if n.startswith(".data.")}
            and constructors.mapped(retail, names[0].name, ".data") == binary.Symbol(names[0].name, start, False, 8),
            "unproven descriptor base")
    code = {".text."+s.name: base+s.value for s in obj.symbols if s.kind == "func" and s.section == ".text"}
    if native.sections.get(".text") and native.sections[".text"].size:
        code = {".text": base}
    refs = _references(native, retail, code, starts)
    require(refs == _references(obj, retail, {".text": base}, {".data": start})
            and {addr for _, _, addr in refs} == set(starts.values()), "unanchored descriptors")
    return tuple(members)


def retained(obj, retail, base, *, native=None):
    """Match the two sides of an input boundary crossing a retail CIE.

    Every retained FDE must agree, including instructions and padding. Only
    the CIE back-reference and REL field depend on the input's own layout.
    The sectioned companion must also pass check_section_data.
    """
    markers = _markers(obj)
    if not markers:
        return None
    name, offset, table = markers
    require(not table and name not in retail.by_name, "live frame registration or handler table")
    functions = sorted((base+s.value, s.size) for s in obj.symbols if s.section == ".text" and s.kind == "func")
    records, _ = _registry(retail)
    selected = []
    entries = []
    expected = bytearray(_CIE)
    rels = []
    text = compare.ObjSymbol(".text", ".text", 0, 0, "section", True)
    for root, ((group, fields, end, handler), slot) in records.items():
        if not set(group).intersection(functions):
            continue
        require(not handler, "cannot retain an exception table")
        selected.append((slot, root, end))
        for (pc, size), site in zip(group, fields, strict=True):
            if (pc, size) in functions:
                length = retail.word(site-8)
                rels.append(compare.Reloc(offset+len(expected)+8, compare.R_MIPS_32, text))
                expected += struct.pack("<III", length, len(expected)+4, pc-base) + retail.read(site+4, length-8)
                entries.append((pc, size, site))
    expected += bytes(4)
    data = obj.sections[".data"]
    require(data.data and data.size == offset+len(expected) and data.data[offset:] == expected
            and data.relocs == rels and [(a, n) for a, n, _ in entries] == functions, "changed frame data")
    groups = [records[root][0][0] for _, root, _ in selected]
    members = ()
    if offset:
        require(len(groups) == 1 and functions and len(functions) < len(groups[0])
                and functions == groups[0][-len(functions):] and native and _markers(native) == (name, 0, False),
                "invalid frame suffix")
        start = selected[0][1]-offset
        require(any(end == start and not handler and (sum(group[-1])+7) & ~7 == groups[0][0][0]
                    for (group, _, end, handler), _ in records.values()), "unproven frame neighbour")
        members = _descriptors(obj, native, retail, base, start, offset)
    else:
        require(len(groups) == 2 and len(groups[0]) < len(functions) < len(groups[0])+len(groups[1])
                and functions == (groups[0]+groups[1])[:len(functions)]
                and (sum(groups[0][-1])+7) & ~7 == groups[1][0][0], "invalid split frame boundary")
        require(all(s.kind == "section" or s.name in (name, "__FRAME_BEGIN__") for s in obj.symbols
                    if s.section == ".data")
                and all(r.symbol.section != ".data" and r.symbol.name != name
                        for part in obj.sections.values() for r in part.relocs), "live or mixed frame data")
    result = Retained(name, len(expected), tuple(entries), tuple(selected), members)
    if members and native.sections.get(".text") and native.sections[".text"].size:
        _whole_text(obj, native, result)
    return result
