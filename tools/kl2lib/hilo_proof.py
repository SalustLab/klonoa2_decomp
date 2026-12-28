"""Supplement the retained-code scan with evidence from exact caller functions."""
import struct
from bisect import bisect_right
from pathlib import Path

from . import compare, mixed
from .ownership import require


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

    def __call__(self, high, low, target, dest):
        found = self.exact(high, low)
        if not found:
            return None
        e, obj, offset, external = found
        result = classify(self.retail.read(e.address, e.size), e.address, obj.sections[".text"], offset,
                          high, low, target, dest, external=external)
        if result:
            self.used[high, low, target] = (e.source, e.symbol, result)
        return result
