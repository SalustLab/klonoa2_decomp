"""Prove retained MIPS register paths and replay compiler relocation evidence."""
import struct
from bisect import bisect_right
from functools import cached_property
from pathlib import Path

from . import compare, mixed
from .ownership import instruction, require
from .stage6 import signed


def writes(ins, word, reg):
    return ((ins.modifiesRd() and word >> 11 & 31 == reg)
            or (ins.modifiesRt() and word >> 16 & 31 == reg)
            or (ins.modifiesRs() and word >> 21 & 31 == reg))


def saved_across_call(retail, word, reg):
    """Only direct calls under the saved-register ABI. Check the callee too."""
    pc = (word & 0x3ffffff) << 2
    fn = retail.function_at.get(pc)
    if word >> 26 != 3 or not 16 <= reg <= 23 or not fn or len(retail.at[pc]) != 1:
        return False
    # If the callee writes this register, demand a matching stack save
    # before its first branch and a restore on the single return path.
    frame = retail.word(pc)
    saved = restored = None
    branches = []
    for addr in range(pc, pc+fn.span, 4):
        w = retail.word(addr)
        ins = instruction(w, addr)
        if not ins.isValid():
            return False
        if w >> 16 == 0xffa0 | reg and not branches and saved is None:
            saved = signed(w)
            if (frame >> 16 != 0x27bd or saved < 0 or saved % 8 or saved+8 > -signed(frame)):
                return False
        elif saved is not None and restored is None:
            if writes(ins, w, 29):
                return False
            # Even a quadword store must not overlap the saved slot.
            if ins.doesStore() and w >> 21 & 31 == 29 and saved-16 < signed(w) < saved+8:
                return False
        if ins.hasDelaySlot():
            branches.append((addr, ins))
        if writes(ins, w, reg):
            if saved is None or restored is not None:
                return False
            if w == 0xdfa00000 | reg << 16 | saved:
                restored = addr
    if saved is None:
        return True
    return (restored is not None and branches and retail.word(branches[-1][0]) == 0x03e00008
            and restored < branches[-1][0] and all(addr+4 < restored and
                (ins.doesLink() or ins.isBranch() and pc <= ins.getBranchVramGeneric() <= restored)
                for addr, ins in branches[:-1]))


def reaching_uppers(retail, begin, end, low, reg, incoming):
    """Walk every predecessor of a signed low to its nearest definition.

    Edges originate after the slot, except on the untaken side of a
    likely branch. A loop is harmless only if no path changes the base.
    """
    pending, seen, uppers = [low], set(), set()
    while pending:
        pc = pending.pop()
        if pc in seen:
            if pc == low and writes(instruction(retail.word(pc), pc), retail.word(pc), reg):
                return set()
            continue
        seen.add(pc)
        if not begin <= pc < end:
            return set()
        word = retail.word(pc)
        ins = instruction(word, pc)
        if not ins.isValid():
            return set()
        if pc != low and writes(ins, word, reg):
            if word >> 16 != 0x3c00 | reg:
                return set()
            uppers.add(pc)
            continue
        if pc == begin:
            return set()
        for source in incoming.get(pc, ()):
            if not begin <= source < end or not instruction(retail.word(source), source).isBranch():
                return set()
            pending.append(source+4)
        prev = pc-4
        if pc in incoming and instruction(retail.word(prev), prev).hasDelaySlot():
            return set()
        if pc >= begin+8:
            transfer = retail.word(pc-8)
            branch = instruction(transfer, pc-8)
            if branch.hasDelaySlot():
                if prev in incoming:
                    return set()
                if branch.doesLink():
                    if not saved_across_call(retail, transfer, reg):
                        return set()
                elif not branch.isBranch() or branch.isUnconditionalBranch():
                    continue
                elif branch.isBranchLikely():
                    prev = pc-8
        pending.append(prev)
    return uppers


def redirects_return(retail, pc):
    """Recognise a frame unwinder that returns through a local jump to a0.

    The normal continuation of a JAL is not an edge in this case. Require
    the only exit to overwrite the saved RA before restoring it, with no
    branch into the sequence, no other return and no reliance on a name.
    """
    fn = retail.function_at.get(pc)
    if not fn or len(retail.at[pc]) != 1 or fn.span < 84 or fn.span % 4:
        return False
    first = retail.word(pc)
    if first >> 16 != 0x27bd or signed(first) >= 0:
        return False
    code = struct.unpack(f"<{fn.span//4}I", retail.read(pc, fn.span))
    end = len(code) - (code[-1] == 0)
    if code[end-2:end] != (0x03e00008, 0x27bd0000 | -signed(first)):
        return False
    # The epilogue may restore other saved registers, never ra twice.
    i = end-2
    while i and (code[i-1] >> 21 == 0x6fd and 16 <= code[i-1] >> 16 & 31 <= 30
                 or code[i-1] >> 21 == 0x63d):
        i -= 1
    if i < 18 or code[i-1] >> 16 != 0xdfbf:
        return False
    slot = signed(code[i-1])
    start = i-15
    if (slot < 0 or slot % 8 or slot+8 > -signed(first)
            or code[start] >> 16 != 0x3c03 or code[start+1] >> 16 != 0x8fc8
            or code[start+2] >> 16 != 0x2465 or code[start+10] >> 16 != 0x8fc2
            or ((code[start] & 65535) << 16) + signed(code[start+2]) != pc+4*(start+11)
            or code[start+3:start+10] != (0x8cc30000, 0x27c40000 | slot, 0x8d070000,
                                          0xac850000, 0x0040202d, 0x00671823, 0x10000003)
            or code[start+11:start+14] != (0x00800008, 0x03a3e821, 0x03c0e82d)):
        return False
    prefix = code[:start]
    if (0xffbf0000 | slot) not in prefix or prefix.count(0x03a0f02d) != 1:
        return False
    frame = prefix.index(0x03a0f02d)
    for n, word in enumerate(prefix):
        ins = instruction(word, pc+4*n)
        if ins.hasDelaySlot():
            if n+1 == start:
                return False
            if ins.doesLink() and (word >> 26 == 3 or word == 0x0040f809):
                continue
            if (not ins.isBranch() or n <= frame
                    or not pc+4*frame < ins.getBranchVramGeneric() < pc+4*start):
                return False
        if not ins.isValid() or n != frame and writes(ins, word, 30):
            return False
    return True


def overwrites_v0(retail, call):
    """Prove an unconditional kill before any possible read of the incoming v0.

    Accept only a direct JAL and the measured straight-line prefixes. One
    stack-only wrapper may forward to a second direct call with a NOP slot.
    Nothing here says a different register (or another callee) is dead.
    """
    for depth in range(2):
        if call >> 26 != 3:
            return False
        pc = (call & 0x3ffffff) << 2
        fn = retail.function_at.get(pc)
        if not fn or fn.span < 8 or len(retail.at[pc]) != 1:
            return False
        first, second = struct.unpack("<II", retail.read(pc, 8))
        # A mask or unsigned bound on an argument defines v0 at entry.
        if first >> 26 in (11, 12) and 4 <= first >> 21 & 31 <= 7 and first >> 16 & 31 == 2:
            return True
        # Two signed halfword arguments, then an address upper and
        # a constant result. No instruction reads the incoming v0.
        if (fn.span >= 24 and first == 0x00042400 and second == 0x00042403
                and retail.read(pc+8, 8) == struct.pack("<II", 0x00052c00, 0x00052c03)
                and retail.word(pc+16) >> 16 == 0x3c03 and retail.word(pc+20) >> 16 == 0x2402):
            return True
        # Indexed pointer getter. The caller's delay slot still sees the
        # incoming v0, but the first LUI replaces it before the table load.
        if (not depth and fn.span == 24 and first >> 16 == 0x3c02 and second >> 16 == 0x2442
                and retail.read(pc+8, 16) == struct.pack("<4I", 0x42080, 0x822021, 0x3e00008, 0x8c820000)):
            return True
        # daddu a1,a0,zero / lui v0,imm or a frame / addiu v0,zero,imm
        if first == 0x0080282d and second >> 16 == 0x3c02:
            return True
        if first >> 16 != 0x27bd or not first & 0x8000:
            return False
        if second >> 16 == 0x2402:
            return True
        if depth or fn.span < 16 or first != 0x27bdfff0 or second != 0xffbf0000:
            return False
        call, slot = struct.unpack("<II", retail.read(pc+8, 8))
        if slot:
            return False
    return False


def classify(data, start, text, offset, high, low, target, dest, *, external=None):
    """Both instructions must be in this function. Keep ambiguous paths closed."""
    hi, lo = high-start, low-start
    if not (0 <= hi <= len(data)-4 and 0 <= lo <= len(data)-4 and hi != lo):
        return None
    upper, lower = (struct.unpack_from("<I", data, i)[0] for i in (hi, lo))
    raw = text.data[offset:offset+len(data)]
    fields = [r for r in text.relocs if r.offset-offset in (hi, lo)]
    if lower >> 26 == 13:
        # A constant switch arm jumps directly to a signed integer quotient
        # followed by a left shift in the return slot. No memory use or REL.
        if (fields or lo != hi+8 or upper >> 16 != 0x3c02 or lower >> 16 != 0x3442
                or target != (upper & 65535) << 16 | (lower & 65535)):
            return None
        branch, = struct.unpack_from("<I", data, hi+4)
        end = hi+8+4*(branch & 65535)
        if branch >> 15 != 0x2000 or not lo < end or end+28 != len(data):
            return None
        size, div, mflo, guard, trap, ret, shift = struct.unpack_from("<7I", data, end)
        if (size >> 16 == 0x2403 and 1 < size & 65535 < 32768 and
                (div, mflo, guard, trap, ret) == (0x43001a, 0x1012, 0x50600001, 0x1cd, 0x3e00008)
                and shift & ~0x7c0 == 0x21000 and shift & 0x7c0 and data[hi:lo+4] == raw[hi:lo+4]
                and data[end:] == raw[end:] and not any(hi <= r.offset-offset <= lo
                or end <= r.offset-offset < len(data) for r in text.relocs)):
            return "literal"
        return None
    if (not dest or len(fields) != 2 or {(r.offset-offset, r.type) for r in fields} != {
            (hi, compare.R_MIPS_HI16), (lo, compare.R_MIPS_LO16)}):
        return None
    symbol = fields[0].symbol
    if (symbol is not fields[1].symbol or symbol.local or symbol.section is not None
            or symbol.value or symbol.name != dest.name or not dest.address <= target < dest.address+dest.size):
        return None
    first, second = (struct.unpack_from("<I", raw, i)[0] for i in (hi, lo))
    addend = target-dest.address
    # REL order can group a HI with a different use on another branch.
    # Replay each field with its own table partner, including the carry.
    partners = compare._pair_hi_lo(text.relocs)
    for field in fields:
        other = partners.get(id(field))
        if not other or not 0 <= other.offset <= text.size-4 or other.offset % 4:
            return None
        here = field.offset-offset
        there = other.offset-offset
        raw_partner, = struct.unpack_from("<I", text.data, other.offset)
        if 0 <= there <= len(data)-4:
            partner, = struct.unpack_from("<I", data, there)
        elif external and other.offset in external:
            partner = external[other.offset]
        else:
            return None
        original, = struct.unpack_from("<I", raw, here)
        final, = struct.unpack_from("<I", data, here)
        if (partner >> 16 != raw_partner >> 16
                or compare._decode(field.type, original, raw_partner, 0, 0) != addend
                or compare._decode(field.type, final, partner, 0, 0) != target):
            return None
    if (upper >> 21 != 0x1e0 or (upper & 65535) != (target+32768) >> 16 or lower & 65535 != target & 65535
            or first != upper & ~65535 | (addend+32768) >> 16 or second != lower & ~65535 | addend & 65535):
        return None
    return "relocation"


def returned_store(retail, obj, offset, high, low, target):
    """A local BSS pair precedes a call. The store uses the returned v0 via s0."""
    text = obj.sections[".text"]
    bss = obj.sections.get(".bss")
    call = low-16
    if not bss or call < high+12 or low-high > 256 or (low-high) % 4:
        return None
    fields = [(high+r.offset-offset, r.type, r.symbol) for r in text.relocs
              if offset <= r.offset <= offset+low-high]
    fields.sort(key=lambda r: r[0])
    if [(pc, kind) for pc, kind, _ in fields] != [(high, compare.R_MIPS_HI16), (high+4, compare.R_MIPS_LO16),
                                                (high+8, compare.R_MIPS_LO16), (call, compare.R_MIPS_26)]:
        return None
    sym, fn = fields[0][2], fields[-1][2]
    if (not sym.local or sym.section != ".bss" or sym.kind != "section" or sym.value
            or any(r[2] is not sym for r in fields[1:3]) or fn.local or fn.section or fn.value):
        return None
    start = ((retail.word(high) & 65535) << 16) + ((retail.word(high+4) & 65535) ^ 32768)-32768
    mapped = retail.at.get(start, ())
    objects = [s for s in obj.symbols if s.section == ".bss" and s.kind != "section"]
    callees = retail.by_name.get(fn.name, ())
    if (len(mapped) != 1 or mapped[0].is_func or mapped[0].size != bss.size or bss.size < 68
            or len(objects) != 1 or not objects[0].local or objects[0].value or objects[0].name != mapped[0].name
            or len(callees) != 1 or not callees[0].is_func or start <= target < start+bss.size):
        return None
    dest = callees[0].address
    body = retail.read(high, low-high+4)
    original = text.data[offset:offset+len(body)]
    if (original[:12] != struct.pack("<3I", 0x3c020000, 0x24510000, 0xac400000)
            or original[-20:-16] != struct.pack("<I", 0x0c000000)
            or original[12:-20] != body[12:-20] or original[-16:] != body[-16:]
            or body[:12] != struct.pack("<3I", 0x3c020000 | (start+32768) >> 16,
                                        0x24510000 | start & 65535, 0xac400000 | start & 65535)
            or body[-20:] != struct.pack("<5I", 0x0c000000 | dest >> 2, 0x2404000c, 0x40802d, 0xae300040, 0xae120054)
            or target != (start+32768) & ~65535 | 0x54
            or any(instruction(retail.word(pc), pc).hasDelaySlot() for pc in range(high+12, call, 4))):
        return None
    return dest


def returns_object(retail, start, size):
    """Require a single return, with s1 holding the object factory result."""
    factory = retail.addresses_of("SetSfxObject")
    end = start+size-40
    if (size < 52 or len(factory) != 1 or factory[0] not in retail.function_at
            or retail.read(end, 40) != struct.pack("<10I", 0x0220102d, 0xdfbf0030, 0xdfb20020, 0xdfb10010,
                                                   0xdfb00000, 0xc7b60050, 0xc7b50048, 0xc7b40040,
                                                   0x03e00008, 0x27bd0060)):
        return False
    save = None
    for pc in range(start, end, 4):
        word = retail.word(pc)
        ins = instruction(word, pc)
        if not ins.isValid() or (ins.hasDelaySlot() and word >> 26 != 3):
            return False
        if save and pc > save and ((word >> 11 & 31 == 17 and ins.modifiesRd())
                                   or (word >> 16 & 31 == 17 and ins.modifiesRt())):
            return False
        if word == 0x0c000000 | factory[0] >> 2:
            if save or pc+12 > end or retail.read(pc+4, 8) != struct.pack("<2I", 0x0040202d, 0x0040882d):
                return False
            save = pc+8
    return save is not None


def route_limit(retail, high, low, target):
    """A route distance interval check. SLTU destroys the ORI value before the branch."""
    route = retail.addresses_of("GetMichiNo")
    if low != high+4 or len(route) != 1 or route[0] not in retail.function_at:
        return None
    begin = high-28
    fn = next((f for f in retail.functions if f.address <= begin < f.address+f.span), None)
    if not fn or fn.address+fn.span < begin+128:
        return None
    end = fn.address+fn.span-32
    jump = 0x0c000000 | route[0] >> 2
    first = (end-high-16)//4
    # Both route tests restore ra in their delay slots and share the
    # epilogue. Neither threshold reaches an address-forming instruction.
    if (11 < first < 32768 and retail.read(begin, 96) == struct.pack(
            "<24I", jump, 0x8e040084, 0x24030002, 0x14430008, 0x3c03ffb0, 0x8e02008c,
            0x431021, 0x3c030000 | target >> 16, 0x34630000 | target & 65535, 0x62182b,
            0x14600000 | first, 0xdfbf0110, jump, 0x8e040084, 0x24030006, 0x54430008,
            0x8e920018, 0x8e03008c, 0x3c020066, 0x3442ffff, 0x43102a,
            0x10400000 | (first-11), 0xdfbf0110, 0x8e920018)
            and retail.read(end, 32) == struct.pack("<8I", 0xdfb50100, 0xdfb400f0, 0xdfb300e0, 0xdfb200d0,
                                                    0xdfb100c0, 0xdfb000b0, 0x03e00008, 0x27bd0120)):
        return route[0]
    return None


class Callers:
    """Read pinned intermediates on demand. No witness object is added to the link."""

    def __init__(self, rows, pins, entries, retail):
        self.rows = {r["source"]: r for r in rows}
        self.pins, self.retail = pins, retail
        self.entries = {e.address: e for e in entries}
        require(len(self.entries) == len(entries) and len(self.rows) == len(rows), "ambiguous caller index")
        self.starts = sorted(self.entries)
        self.objects = {}
        self.used = {}

    def partners(self, obj, row, proven):
        # The assembler can group HIs with a LO in another function. Only
        # exact non-asm functions in the same pinned object may supply it.
        allowed = {(int(f["address"], 16), f["symbol"], f["size"]) for f in row["functions"]
                   if f["status"] == "EXACT" and f["inline_asm"] is False}
        allowed &= proven
        words = {}
        for pc, name, size in allowed:
            entry = self.entries.get(pc)
            if not entry or (entry.source, entry.symbol, entry.size) != (row["source"], name, size):
                continue
            syms = [s for s in obj.symbols if s.kind == "func" and s.section == ".text" and s.name == name]
            if len(syms) != 1 or syms[0].size != size:
                continue
            for i in range(0, size, 4):
                off = syms[0].value+i
                require(off not in words, "overlapping caller bodies")
                words[off] = self.retail.word(pc+i)
        return words

    def exact(self, high, low):
        """Locate two sites in one independently rechecked compiler function."""
        i = bisect_right(self.starts, high)
        if not i:
            return None
        e = self.entries[self.starts[i-1]]
        if (not e.address <= high < e.address+e.size or not e.address <= low < e.address+e.size
                or e.source not in self.rows):
            return None
        row = self.rows[e.source]
        matches = [f for f in row["functions"] if f["symbol"] == e.symbol and f["status"] == "EXACT"
                   and f["inline_asm"] is False and f["size"] == e.size and int(f["address"], 16) == e.address]
        if len(matches) != 1:
            return None
        path = Path(row["object"])
        if path not in self.objects:
            mixed.pin(path, self.pins[path])
            obj = compare.read_object(path)
            results = compare.check_object(obj, self.retail)
            proven = {(f.address, f.symbol, f.size) for f in results if f.status == "EXACT"}
            self.objects[path] = obj, proven, self.partners(obj, row, proven)
        obj, proven, external = self.objects[path]
        symbols = [s for s in obj.symbols if s.kind == "func" and s.section == ".text" and s.name == e.symbol]
        if len(symbols) != 1 or symbols[0].size != e.size or (e.address, e.symbol, e.size) not in proven:
            return None
        return e, obj, symbols[0].value, external

    def listing(self, entry):
        path = Path(self.rows[entry.source]["asm"])
        require(path == Path(self.rows[entry.source]["object"]).with_suffix(".s") and path in self.pins,
                "unbound compiler listing")
        return mixed.pin(path, self.pins[path])

    @cached_property
    def incoming(self):
        text = self.retail.section(".text")
        sources = {}
        for i, (word,) in enumerate(struct.iter_unpack("<I", text.data)):
            pc = text.address+4*i
            ins = instruction(word, pc)
            if ins.isBranch() or ins.isJumpWithAddress():
                sources.setdefault(ins.getBranchVramGeneric(), []).append(pc)
        # A stored code pointer can bypass the fallthrough path, e.g. a
        # switch target. Mark it as an entry with no known predecessor.
        for sec in self.retail.sections:
            if sec is text or not sec.data:
                continue
            for target, in struct.iter_unpack("<I", sec.data[:sec.size & ~3]):
                if text.address <= target < text.address+text.size:
                    sources.setdefault(target, []).append(-1)
        return sources

    def joined(self, high, low, target, dest, units):
        """Prove a retained field from all reaching LUIs and a compiled peer."""
        if (not dest or dest.local or dest.section != ".data" or dest.kind != "STT_OBJECT"
                or target % 4 or not dest.address <= target <= dest.address+dest.size-4
                or high >= low or (high | low) % 4):
            return None
        retail = self.retail
        mapped = retail.by_name.get(dest.name, [])
        section = retail.section_of(target)
        if (len(mapped) != 1 or retail.at.get(dest.address) != mapped or mapped[0].is_func
                or mapped[0].size != dest.size or not section or section.name != dest.section):
            return None
        if retail.read(low, 4) is None:
            return None
        lower = retail.word(low)
        reg = lower >> 21 & 31
        op = lower >> 26
        if (not reg or op not in (9, 43, 49) or op == 43 and lower >> 16 & 31
                or lower & 65535 != target & 65535):
            return None
        fn = next((f for f in retail.functions if f.address <= high < low < f.address+f.span), None)
        if not fn or fn.address in self.entries or len(retail.at[fn.address]) != 1:
            return None
        # Require another provider to name this very field through an
        # adjacent REL pair. SW zero and LWC1 both access a four-byte word.
        for peer in units:
            if peer.section != ".text" or peer.obj == dest.obj or not any(
                    (s.name, s.address, s.size, s.section, s.kind, s.local) ==
                    (dest.name, dest.address, dest.size, dest.section, dest.kind, False) for s in peer.imports):
                continue
            fields = set(peer.relocations)
            for pc, kind, name, addr in peer.relocations:
                if ((kind, name, addr) != (compare.R_MIPS_HI16, dest.name, target)
                        or (pc+4, compare.R_MIPS_LO16, name, addr) not in fields
                        or not peer.start <= pc <= peer.start+peer.size-8):
                    continue
                hi, lo = retail.word(pc), retail.word(pc+4)
                if (hi >> 21 != 0x1e0 or not hi >> 16 & 31 or hi >> 16 & 31 != lo >> 21 & 31
                        or lo >> 26 != (49 if op == 43 else op)
                        or ((hi & 65535) << 16) + signed(lo) != target):
                    continue
                defs = reaching_uppers(retail, fn.address, fn.address+fn.span, low, reg, self.incoming)
                upper = 0x3c000000 | reg << 16 | (target+32768) >> 16
                if high not in defs or any(retail.word(a) != upper for a in defs):
                    return None
                self.used[high, low, target] = (peer.source, dest.name, "reaching definitions")
                return "reaching definitions"
        return None

    def __call__(self, high, low, target, dest):
        found = self.exact(high, low)
        if not found:
            if (dest and dest.section == ".data" and dest.kind == "STT_OBJECT" and not dest.local
                    and dest.address < target < dest.address+dest.size
                    and not any(e.address <= high < e.address+e.size for e in self.entries.values())):
                route = route_limit(self.retail, high, low, target)
                getter = route and self.exact(route, route)
                if getter and getter[0].address == route and getter[0].symbol == "GetMichiNo":
                    self.used[high, low, target] = (getter[0].source, getter[0].symbol, "route limit")
                    return "literal"
            return None
        e, obj, offset, external = found
        result = classify(self.retail.read(e.address, e.size), e.address, obj.sections[".text"], offset,
                          high, low, target, dest, external=external)
        if not result and dest is None and high < low and self.retail.word(low) >> 26 == 43:
            callee = returned_store(self.retail, obj, offset+high-e.address, high, low, target)
            found = callee and self.exact(callee, callee)
            if found and found[0].address == callee and returns_object(self.retail, callee, found[0].size):
                result = "call result"
        if result:
            self.used[high, low, target] = (e.source, e.symbol, result)
        return result
