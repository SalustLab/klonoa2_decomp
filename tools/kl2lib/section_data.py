"""Structural placement evidence for the experimental mixed link."""
import struct

from . import batch, binary, hilo_proof, stage6
from .compare import R_MIPS_26, R_MIPS_32, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction, require
from .ui_fields import sequence


def paired_strings(obj, retail):
    """Two local pointers start a record immediately before a mapped export.

    Both strings must occur exactly once in their own pools. The mapped
    neighbour locates the record independently of either pointer.
    """
    table = obj.sections.get(".data")
    members = sorted((s for s in obj.symbols if s.section == ".data" and s.kind != "section"),
                     key=lambda s: s.value)
    if not table or not table.data or len(members) != 2:
        return {}
    record, export = members
    if (not record.local or record.kind != "object" or record.value or record.size < 8
            or export.local or export.kind != "object" or not export.size
            or record.size != export.value or export.value+export.size != table.size):
        return {}
    mapped = retail.by_name.get(export.name, ())
    if len(mapped) != 1 or mapped[0].is_func or mapped[0].size != export.size:
        return {}
    base = mapped[0].address-record.size
    if (retail.section_of(base) != retail.section(".data")
            or batch.overlaps_map(retail, base, table.size) != mapped
            or retail.read(base+8, record.size-8) != table.data[8:record.size]
            or table.data[:8] != bytes(8)):
        return {}
    fields = sorted((r for r in table.relocs if r.offset < record.size), key=lambda r: r.offset)
    if [r.offset for r in fields] != [0, 4] or {r.symbol.section for r in fields} != {".rodata", ".sdata"}:
        return {}
    bases = {}
    for field in fields:
        sym = field.symbol
        name = sym.section
        pool = obj.sections.get(name)
        if (field.type != R_MIPS_32 or sym.kind != "section" or not sym.local or sym.value
                or not pool or pool.relocs or not pool.data or pool.data[-1] or not pool.data[:-1]
                or not all(32 <= c < 127 for c in pool.data[:-1])):
            return {}
        section = retail.section(name)
        offset = section.data.find(pool.data)
        address = section.address+offset
        if (offset < 0 or section.data.rfind(pool.data) != offset
                or retail.read(base+field.offset, 4) != struct.pack("<I", address)
                or batch.overlaps_map(retail, address, pool.size)):
            return {}
        bases[name] = address
    return bases


def common_gap(retail, pending, tentative, parts, symbols, relocations, consumers):
    """Bind a sole unused tentative to retained BSS between two verified neighbours.

    The lower bound comes from a mapped COMMON in the same object used
    by a qualified peer. The upper bound comes from this object's private
    BSS and its own relocated instructions. No storage is claimed.
    """
    blocks = [p for p in parts if p.section == ".bss"]
    locals_ = [s for s in symbols if s.section == ".bss"]
    require(len(pending) == len(blocks) == len(locals_) == 1, "ambiguous COMMON gap")
    name, align, length = pending[0]
    part, local = blocks[0], locals_[0]
    start = part.start-length
    sec = retail.section(".bss")
    require(not retail.by_name.get(batch.identifier(name)) and length > 0
            and 0 < align <= 256 and not align & (align-1) and not start % align
            and sec.data is None and sec.address < start < part.start
            and part.start < part.start+part.size <= sec.address+sec.size
            and not batch.overlaps_map(retail, start, length), "invalid COMMON gap")
    previous = [s for s in tentative if s.address+s.size == start]
    require(len(previous) == 1, "missing COMMON predecessor")
    before, = previous
    item = binary.Symbol(before.name, before.address, False, before.size)
    require(before.obj == batch.RETAINED and before.section == ".bss" and before.kind == "STT_OBJECT"
            and not before.local and before.size > 0 and before.address >= sec.address
            and (before.name, before.address, before.size) in consumers
            and retail.by_name.get(before.name) == batch.overlaps_map(retail, before.address, before.size) == [item],
            "unconfirmed COMMON predecessor")
    fields = {kind for _, kind, target, address in relocations if target == ".bss" and address == part.start}
    require(part.selector == ".bss" and local.local and local.obj == part.obj and local.address == part.start
            and local.kind == "STT_NOTYPE" and not local.size and {R_MIPS_HI16, R_MIPS_LO16} <= fields
            and batch.overlaps_map(retail, part.start, part.size)
            == [binary.Symbol(local.name, part.start, False, part.size)], "unconfirmed COMMON successor")
    return batch.Symbol(name, start, length, ".bss", batch.RETAINED, "STT_OBJECT", False)


def zero_words(retail, part, members, consumers):
    """Check a complete zero-filled GP block bracketed by independent consumers.

    Permit interior words without consumers only if the whole image has
    no GP field, HI/LO path or stored address into any of those words.
    """
    if (part.section != ".sdata" or part.selector != ".sdata" or part.start % 4 or len(members) < 2
            or part.size != 4*len(members) or retail.section_of(part.start) != retail.section(".sdata")
            or retail.read(part.start, part.size) != bytes(part.size)):
        return False
    unused = set()
    for i, sym in enumerate(sorted(members, key=lambda s: s.value)):
        if (sym.local or sym.kind != "object" or sym.section != part.section
                or sym.size != 4 or sym.value != 4*i):
            return False
        address = part.start+sym.value
        mapped = batch.overlaps_map(retail, address, 4)
        if (retail.by_name.get(sym.name, []) != mapped
                or mapped and mapped != [binary.Symbol(sym.name, address, False, 4)]):
            return False
        if not mapped or (sym.name, address, 4) not in consumers:
            if i in (0, len(members)-1):
                return False
            unused.update(range(address, address+4))
    return not unused or _only_gp_users(retail, unused, set())


_WIDTHS = {"BYTE": 1, "SHORT": 2, "WORD": 4, "FLOAT": 4,
           "DOUBLEWORD": 8, "DOUBLEFLOAT": 8, "QUADWORD": 16}


def _touches(word, pc, target, addresses):
    """Check the complete little-endian transfer, even for a partial load/store."""
    if target in addresses:
        return True
    ins = instruction(word, pc)
    if not ins.doesDereference():
        return False
    kind, _, side = ins.getAccessType().name.partition("_")
    require(kind in _WIDTHS and side in ("", "LEFT", "RIGHT"), "unknown transfer extent")
    size = _WIDTHS[kind]
    aligned = target & -size
    if side == "LEFT":
        extent = range(aligned, target+1)
    elif side == "RIGHT":
        extent = range(target, aligned+size)
    elif kind == "QUADWORD":
        # Include a rounded-down EE quadword as well as the nominal span.
        extent = range(aligned, target+size)
    else:
        extent = range(target, target+size)
    return not addresses.isdisjoint(extent)


def _only_gp_users(retail, addresses, expected):
    """Check every byte against GP fields, HI/LO pairs and stored pointers."""
    text = retail.section(".text")
    # Include adjacent starts even across an HI16 carry boundary.
    width = max(_WIDTHS.values())
    nearby = {a+d for a in addresses for d in range(1-width, width)}
    accesses = set()
    for i, (word,) in enumerate(struct.iter_unpack("<I", text.data)):
        if word >> 21 & 31 != 28:
            continue
        pc, target = text.address+4*i, retail.gp+stage6.signed(word)
        if target in nearby and _touches(word, pc, target, addresses):
            accesses.add((pc, target))
    if accesses != expected:
        return False
    for _, low, target, _ in batch.hilo(text.data, nearby, retail=retail):
        if target in nearby and _touches(retail.word(low), low, target, addresses):
            return False
    return not any(address in addresses for section in retail.sections if section.data and section.name != ".text"
                   for address, in struct.iter_unpack("<I", section.data[:section.size//4*4]))


def _renderer(retail, unit, indexed, direct):
    """The indexed and direct wrappers preserve a0 and jump to the same renderer."""
    a, b = indexed, direct
    wrappers = [r for r in unit.relocations if a <= r[0] < a+88 or b <= r[0] < b+12]
    if len(wrappers) != 7 or len({pc for pc, *_ in wrappers}) != 7:
        return False
    targets = {pc: dest for pc, kind, _, dest in wrappers if kind == R_MIPS_26}
    core, lookup = targets.get(a+80), targets.get(a+32)
    if not core or not lookup or targets.get(b+4) != core:
        return False
    defs = [f for f in unit.symbols if f.kind == "STT_FUNC" and f.obj == unit.obj and f.section == ".text"]
    for address, length in ((a, 88), (b, 12), (lookup, 8), (core, 224)):
        functions = [f for f in defs if f.address == address]
        if len(functions) != 1 or functions[0].size < length or not unit.covers(address, length):
            return False
    # Both routes also supply the same callback. The lookup in the indexed
    # path must leave s0 intact from the save of a0 to the restore of a0.
    fields = {(pc, kind, dest) for pc, kind, _, dest in wrappers}
    callbacks = [dest for pc, kind, dest in fields if pc == b and kind == R_MIPS_HI16]
    if len(callbacks) != 1:
        return False
    fn, = callbacks
    high, low = 0x3c080000 | (fn+32768) >> 16, 0x25080000 | fn & 65535
    call, jump = 0x0c000000 | lookup >> 2, 0x08000000 | core >> 2
    if not ({(a+56, R_MIPS_HI16, fn), (a+60, R_MIPS_LO16, fn), (b+8, R_MIPS_LO16, fn)} <= fields
            and sequence(retail, b, high, jump, low)
            and sequence(retail, a, 0x27bdffc0, 0xffbf0030, 0xffb20020, 0xffb10010, 0xffb00000,
                         0x0080802d, 0x00a0882d, 0x00c0902d, call, 0x00e0202d, 0x0200202d,
                         0x0220282d, 0x0240302d, 0x0040382d, high, low, 0xdfbf0030, 0xdfb20020,
                         0xdfb10010, 0xdfb00000, jump, 0x27bd0040)
            and hilo_proof.saved_across_call(retail, call, 16)):
        return False
    # LHU/SH copies both lanes from a0 to the stack. A line break resets
    # x and adjusts y, while a glyph advances x by its halfword width.
    return (sequence(retail, core, 0x27bdff70, 0xffbf0080, 0xffb60070, 0xffb50060, 0xffb40050,
                     0xffb30040, 0xffb20030, 0xffb10020, 0xffb00010, 0x0080902d, 0x00a0b02d,
                     0x00c0a82d, 0x00e0882d, 0x96420000, 0xa7a20000, 0x96420002, 0xa7a20002)
            and sequence(retail, core+120, 0x96420000, 0xa7a20000, 0x97a20002, 0x2442fc18,
                         0x00431023, 0x10000014, 0xa7a20002)
            and sequence(retail, core+208, 0x97a20000, 0x9603000c, 0x00431021, 0xa7a20000))


def draw_positions(retail, units):
    """A pair of named, retained GP objects used only as two-halfword positions."""
    result = set()
    for caller in units:
        for pc, kind, name, first in caller.relocations:
            if (kind != R_MIPS_GPREL16 or not caller.covers(pc, 44)
                    or not sequence(retail, pc+4, 0x3405ffff, 0x03a0302d)
                    or not sequence(retail, pc+24, 0x3405ffff, 0x03a0302d)):
                continue
            fields = sorted(r for r in caller.relocations if pc <= r[0] < pc+44)
            if [(p-pc, k) for p, k, _, _ in fields] != [
                    (0, R_MIPS_GPREL16), (12, R_MIPS_26), (20, R_MIPS_GPREL16),
                    (32, R_MIPS_HI16), (36, R_MIPS_26), (40, R_MIPS_LO16)]:
                continue
            a, second, arg, b = (r[3] for r in fields[1:5])
            if (fields[3][2:] != fields[5][2:] or retail.word(pc+16) >> 16 != 0x2407
                    or retail.word(pc+12) != 0x0c000000 | a >> 2
                    or not sequence(retail, pc+32, 0x3c070000 | (arg+32768) >> 16, 0x0c000000 | b >> 2,
                                    0x24e70000 | arg & 65535)):
                continue
            for site, _, label, dest in (fields[0], fields[2]):
                item = batch.Symbol(label, dest, 4, ".sdata", batch.RETAINED, "STT_OBJECT", False)
                if (dest % 4 or not -32768 <= dest-retail.gp < 32768
                        or retail.section_of(dest) != retail.section(".sdata") or not retail.read(dest, 4)
                        or retail.word(site) != 0x27840000 | (dest-retail.gp) & 65535
                        or caller.imports.count(item) != 1
                        or retail.by_name.get(label) != [binary.Symbol(label, dest, False, 4)]
                        or retail.by_name[label] != batch.overlaps_map(retail, dest, 4)
                        or [p for u in units for p, _, _, t in u.relocations if dest <= t < dest+4] != [site]):
                    break
            else:
                renderers = [u for u in units if u.covers(a) and u.covers(b)]
                addresses = {start+i for start in (first, second) for i in range(4)}
                if (len(renderers) == 1 and _renderer(retail, renderers[0], a, b)
                        and _only_gp_users(retail, addresses, {(pc, first), (pc+20, second)})):
                    result.update((first, second))
    return result



def vector_extent(retail, item, parts, functions, fields):
    """A zeroed object ends at the next label after rounding its map size to a quadword.

    Two compiled paths must pass the same interior aligned vector to
    an exact LQ/JR/SQ copy. Neither path can use the alignment tail.
    """
    base, size = item.address, item.size
    mapped = batch.overlaps_map(retail, base, size)
    after = retail.at.get(base+size, ())
    if (item.section != ".data" or item.local or item.kind != "STT_OBJECT" or base % 16
            or len(mapped) != 1 or mapped != retail.by_name.get(item.name) or mapped[0].is_func
            or mapped[0].address != base or not 0 < mapped[0].size < size == (mapped[0].size+15) & ~15
            or len(after) != 1 or after[0].is_func
            or batch.Piece(".data", base, size, item.obj, ".data") not in parts
            or retail.read(base, size) != bytes(size)):
        return False
    refs = sorted(r for r in fields if base <= r[3] < base+size)
    if ([(k, n) for _, k, n, _ in refs] != [(R_MIPS_HI16, ".data"), (R_MIPS_LO16, ".data")]*2
            or len({t for _, _, _, t in refs}) != 1):
        return False
    a, b = refs[0][0], refs[2][0]
    target = refs[0][3]
    if (not base < target <= base+mapped[0].size-16 or target % 16
            or refs[1][0] != a+8 or refs[3][0] != b+12):
        return False
    owners = [s.address for pc, length in ((a, 20), (b, 16)) for s in functions
              if s.obj == item.obj and s.kind == "STT_FUNC" and s.address <= pc <= s.address+s.size-length]
    calls = [(n, t) for pc, k, n, t in fields if k == R_MIPS_26 and pc in (a+12, b+8)]
    if len(owners) != 2 or owners[0] == owners[1] or len(calls) != 2 or calls[0] != calls[1]:
        return False
    name, copy = calls[0]
    hi, lo = (target+32768) >> 16, target & 65535
    jal = 0x0c000000 | copy >> 2
    return (retail.at.get(copy) == [binary.Symbol(name, copy, True)]
            and sequence(retail, copy, 0x78a60000, 0x03e00008, 0x7c860000)
            and sequence(retail, a, 0x3c020000 | hi, 0x0220282d, 0x24520000 | lo, jal, 0x0240202d)
            and sequence(retail, b, 0x3c040000 | hi, 0x0220282d, jal, 0x24840000 | lo))


def vector_prefix(retail, part, obj, discarded, label, live):
    """A local untyped prefix is exactly one vector before two named quadwords.

    The discarded function has a relocated load of the prefix. Require
    the same unique load in the retained routine, independently of its offset.
    """
    data = obj.sections[".data"]
    members = sorted((s for s in obj.symbols if s.section == ".data" and s.kind != "section"),
                     key=lambda s: s.value)
    if (part.section != ".data" or part.size != 48 or part.start % 16 or data.size != 48 or data.relocs
            or not data.data or retail.read(part.start, 48) != data.data
            or batch.overlaps_map(retail, part.start, 48)
            or len(members) != 3 or members[0].name != label or not all(s.local for s in members)
            or [(s.kind, s.value, s.size) for s in members]
            != [("notype", 0, 0), ("object", 16, 16), ("object", 32, 16)]):
        return False
    # The same table can occur in multiple pools. Two independent live
    # vector loads at +16 and +32 must select this exact copy.
    offsets = []
    for p in live:
        body = obj.sections[p.selector]
        refs = sorted((r for r in body.relocs if r.symbol.section == ".data"), key=lambda r: r.offset)
        if not refs:
            continue
        if (p.obj != part.obj or p.section != ".text" or len(refs) != 2
                or refs[0].type != R_MIPS_HI16 or refs[1].type != R_MIPS_LO16
                or refs[0].symbol != refs[1].symbol or refs[0].symbol.kind != "section"
                or not refs[0].symbol.local or refs[0].symbol.value or refs[1].offset != refs[0].offset+4):
            return False
        pos = refs[0].offset
        if pos < 0 or pos+12 > p.size:
            return False
        offset = struct.unpack_from("<H", body.data, pos+4)[0]
        addr = part.start+offset
        if (body.data[pos:pos+12] != struct.pack("<3I", 0x3c060000, 0x24c60000 | offset, 0xd8cb0000)
                or not sequence(retail, p.start+pos, 0x3c060000 | (addr+32768) >> 16,
                                0x24c60000 | addr & 65535, 0xd8cb0000)):
            return False
        offsets.append(offset)
    if sorted(offsets) != [16, 32]:
        return False
    hits = []
    for section in discarded:
        if not section.startswith(".text."):
            continue
        body = obj.sections[section]
        rels = sorted((r for r in body.relocs if r.symbol.section == ".data"), key=lambda r: r.offset)
        if not rels:
            continue
        if (len(rels) != 2 or rels[0].type != R_MIPS_HI16 or rels[1].type != R_MIPS_LO16
                or rels[0].symbol != rels[1].symbol or rels[0].symbol.kind != "section"
                or not rels[0].symbol.local or rels[0].symbol.value or rels[1].offset != rels[0].offset+4):
            return False
        pos = rels[0].offset
        if body.data[pos:pos+12] != struct.pack("<3I", 0x3c080000, 0x25080000, 0xd90c0000):
            return False
        symbols = retail.by_name.get(section[6:], ())
        if len(symbols) != 1 or not symbols[0].is_func or retail.at[symbols[0].address] != symbols:
            return False
        fn = retail.function_at[symbols[0].address]
        code = retail.read(fn.address, fn.span)
        load = struct.pack("<3I", 0x3c080000 | (part.start+32768) >> 16,
                           0x25080000 | part.start & 65535, 0xd90c0000)
        if code.find(load) < 0 or code.find(load) % 4 or code.find(load) != code.rfind(load):
            return False
        hits.append(fn.address+code.find(load))
    return hits[0] if len(hits) == 1 else None


def vector_pair(retail, unit, part, high, low, target):
    """Bind the retained HI/LO to the compiler-proven vector load."""
    if (not isinstance(unit, batch.SectionedUnit) or unit.vector_loads != ((high, target),)
            or part != batch.Piece(".data", target, 48, unit.obj, ".data") or part not in unit.data
            or low != high+4 or target % 16 or batch.overlaps_map(retail, target, 48)
            or not sequence(retail, high, 0x3c080000 | (target+32768) >> 16,
                            0x25080000 | target & 65535, 0xd90c0000)):
        return False
    members = [s for s in unit.symbols if s.section == part.section and s.address == target]
    return (len(members) == 1 and members[0].local and not members[0].size and members[0].obj == part.obj
            and members[0].kind == "STT_NOTYPE" and any(fn.address <= high <= fn.address+fn.span-12
                and ".text."+fn.name in dict(unit.discarded) for fn in retail.functions))
