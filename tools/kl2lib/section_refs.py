"""Structural witnesses for references whose targets cannot be identified by bytes alone."""
from . import binary, compare, hilo_proof
from .compare import R_MIPS_32, R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction


def linker_gp(retail, symbol):
    """Only the script's unique absolute _gp denotes a value without storage."""
    return (retail.gp == binary.GP and symbol == binary.Symbol("_gp", retail.gp, False)
            and retail.by_name.get("_gp") == retail.at.get(retail.gp) == [symbol])


def _direct_pair(retail, high, low, target, functions, opcode):
    """Check one LUI and its signed low on a straight path inside a single function."""
    owners = [f for f in functions if f.address <= high < low <= f.address+f.size-4]
    if len(owners) != 1 or (high | low) & 3:
        return False
    upper, lower = retail.word(high), retail.word(low)
    reg = upper >> 16 & 31
    dest = lower >> 16 & 31
    if (not reg or not dest or upper != 0x3c000000 | reg << 16 | (target+0x8000) >> 16
            or lower != opcode << 26 | reg << 21 | dest << 16 | target & 65535
            or opcode == 9 and dest != reg):
        return False
    owner, = owners
    for pc in range(owner.address, owner.address+owner.size, 4):
        word = retail.word(pc)
        ins = instruction(word, pc)
        if (ins.isBranch() or ins.isJumpWithAddress()) and high < ins.getBranchVramGeneric() <= low:
            return False
        if high-4 <= pc < low and ins.hasDelaySlot():
            # Only an ordinary conditional branch executes its slot before falling through.
            if (pc != high-4 or not ins.isBranch() or ins.doesLink()
                    or ins.isUnconditionalBranch() or ins.isBranchLikely()):
                return False
        if high < pc < low and (not ins.isValid() or hilo_proof.writes(ins, word, reg)):
            return False
    return True


def gp_pair(retail, body, start, field, partners, functions):
    """The linker supplies _gp. Accept only a reciprocal, zero-addend HI/LO pair."""
    other = partners.get(id(field))
    if (not other or partners.get(id(other)) is not field or other.symbol is not field.symbol
            or field.symbol != compare.ObjSymbol("_gp", None, 0, 0, "notype", False)
            or not linker_gp(retail, binary.Symbol("_gp", retail.gp, False))):
        return False
    hi, lo = (field, other) if field.type == R_MIPS_HI16 else (other, field)
    return ((hi.type, lo.type) == (R_MIPS_HI16, R_MIPS_LO16)
            and 0 <= hi.offset < lo.offset <= body.size-4
            and body.data[hi.offset:hi.offset+2] == body.data[lo.offset:lo.offset+2] == b"\0\0"
            and _direct_pair(retail, start+hi.offset, start+lo.offset, retail.gp, functions, 9))


def indirect_string(retail, obj, part, data, functions, fields):
    """Find a text-loaded pointer to a complete, possibly repeated .rodata string.

    sites() has replayed every field and compared both data sections to retail.
    Require a mapped four-byte owner and a local R_MIPS_32 to the first byte.
    """
    if part.section != ".rodata" or part.selector != part.section:
        return False
    ro = obj.sections[part.section]
    if (ro.relocs or not ro.data or len(ro.data) < 2 or ro.data[-1]
            or any(not 32 <= c <= 126 for c in ro.data[:-1])):
        return False
    tables = [p for p in data if p.obj == part.obj and p.section == p.selector == ".data"]
    if len(tables) != 1:
        return False
    table, = tables
    rels = obj.sections[table.section].relocs
    section = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    for r in rels:
        pc = table.start+r.offset
        if (r.type != R_MIPS_32 or r.symbol != section or (pc, R_MIPS_32, ".rodata", part.start) not in fields
                or retail.word(pc) != part.start):
            continue
        owners = [s for s in obj.symbols if s.section == table.section and s.value == r.offset
                  and s.kind == "object" and s.size == 4 and not s.local]
        if len(owners) != 1:
            continue
        item = binary.Symbol(owners[0].name, pc, False, 4)
        if retail.at.get(pc) != [item] or retail.by_name.get(item.name) != [item]:
            continue
        loads = [(site, kind) for site, kind, name, addr in fields if name == table.section and addr == pc]
        if any(_direct_pair(retail, high, low, pc, functions, 35)
               for high, h in loads if h == R_MIPS_HI16 for low, l in loads if l == R_MIPS_LO16):
            return True
    return False


def reservation(retail, unit, part, target, listing):
    """Two complete functions materialise opposite bounds of a private aligned buffer."""
    if (part not in unit.data or unit.obj != part.obj or part.section != ".bss" or part.selector != ".bss"
            or not part.start < target < part.start+part.size):
        return None
    members = [s for s in unit.symbols if s.section == part.section]
    left = max((s.address for s in members if s.address < target), default=0)
    right = min((s.address for s in members if s.address >= target), default=0)
    pair = sorted((s for s in members if left <= s.address <= right), key=lambda s: s.address)
    if (not part.start <= left < target < right < part.start+part.size or (left | right) % 64
            or len(pair) != 2 or any(s.obj != part.obj or not s.local or s.size or s.kind != "STT_NOTYPE"
                                     for s in pair)
            or any(a < right and left < a+max(1, s.size) for a, items in retail.at.items() for s in items)):
        return None
    before, after = (s.name.encode() for s in pair)
    start = b"\t.section\t.bss\n%s:\n\t.align\t6\n\t.space\t%d\n\t.previous\n" % (before, right-left)
    end = b"\t.section\t.bss\n%s:\n\t.align\t6\n\t.space\t" % after
    if listing.count(start) != 1 or listing.count(end) != 1:
        return None
    rest = listing.split(start)[1].split(b"\n", 1)
    if (len(rest) != 2 or not rest[0].startswith(b'.stabs "'+after+b':')
            or not rest[0].endswith(b'",40,0,0,'+after) or not rest[1].startswith(end)):
        return None
    functions = [s for s in unit.symbols if s.kind == "STT_FUNC" and s.obj == part.obj and s.section == ".text"]
    anchors = {}
    for pc, kind, name, addr in unit.relocations:
        if (kind == R_MIPS_HI16 and name == part.section and addr in (left, right)
                and (pc+8, R_MIPS_LO16, name, addr) in unit.relocations and unit.covers(pc, 12)
                and _direct_pair(retail, pc, pc+8, addr, functions, 9)):
            if addr in anchors:
                return None
            anchors[addr] = pc, next(f for f in functions if f.address <= pc < f.address+f.size)
    if len(anchors) == 2 and anchors[left][1] != anchors[right][1]:
        return left, right, anchors[left][0]
    return None
