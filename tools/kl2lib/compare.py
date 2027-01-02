"""Decide whether a compiled function matches the retail function, resolving relocations.

EXACT means every word was verified: plain words are equal, and every relocated word encodes the
address its symbol has in the retail image. Functions and variables defined elsewhere are found by
their map names. This file's own data is found by its layout: each section sits at one place, inside
the retail section of the same name, and holds retail's bytes there. Anything that cannot be verified
is an ERROR, never a match.
"""

import hashlib
import re
import struct
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

from .binary import Retail

EXACT, DIFFER, ERROR = "EXACT", "DIFFER", "ERROR"
PADDING_LIMIT = 8  # functions are 8-byte aligned: fewer zero bytes than this after one are padding, not nops

R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, R_MIPS_LITERAL = 2, 4, 5, 6, 7, 8
FIELD = {R_MIPS_32: 0xFFFFFFFF, R_MIPS_26: 0x03FFFFFF, R_MIPS_HI16: 0xFFFF, R_MIPS_LO16: 0xFFFF,
         R_MIPS_GPREL16: 0xFFFF, R_MIPS_LITERAL: 0xFFFF}
COMPILER_MARKERS = ("gcc2_compiled.", "__gnu_compiled_c", "__gnu_compiled_cplusplus")  # NOTYPE labels at .text+0


class Unverifiable(Exception):
    """A reference the checker cannot prove right or wrong."""


@dataclass
class ObjSymbol:
    name: str
    section: str | None  # defining section; None when undefined or common
    value: int
    size: int
    kind: str  # func, object, section, notype, file
    local: bool


@dataclass
class Reloc:
    offset: int
    type: int
    symbol: ObjSymbol


@dataclass
class ObjSection:
    name: str
    data: bytes | None  # None for NOBITS
    size: int
    relocs: list[Reloc]


@dataclass
class ObjectFile:
    sections: dict[str, ObjSection]
    symbols: list[ObjSymbol]
    gp0: int = 0


@dataclass
class Result:
    symbol: str
    address: int | None
    size: int
    status: str = EXACT
    notes: list[str] = field(default_factory=list)
    diffs: dict[int, str] = field(default_factory=dict)  # function offset -> reason
    inline_asm: bool = False  # non-exempt assembly prevents a match from counting
    # For the rules check_object applies to the whole file: where this function places each data section,
    # and the items it uses there, (section, start) -> (name, confirmed: the map places it there, or
    # retail holds its bytes there and they are not all zeros).
    placements: dict[str, int] = field(default_factory=dict)
    variables: dict[tuple[str, int], tuple[str | None, bool]] = field(default_factory=dict)

    def differ(self, offset: int, reason: str):
        self.diffs.setdefault(offset, reason)
        if self.status == EXACT:
            self.status = DIFFER

    def mismatch(self, note: str):
        self.notes.append(note)
        if self.status == EXACT:
            self.status = DIFFER

    def error(self, note: str):
        self.notes.append(note)
        self.status = ERROR


def _word(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def _sext16(w: int) -> int:
    return (w & 0xFFFF) - ((w & 0x8000) << 1)


def _decode(rtype: int, w: int, partner: int, region: int, gp: int) -> int:
    """The address a relocated word encodes (with its %hi/%lo partner word where needed).

    On an object word this is the addend; on a retail word, the final address.
    """
    if rtype == R_MIPS_26:
        return ((w & 0x03FFFFFF) << 2) | region
    if rtype == R_MIPS_HI16:
        return ((w & 0xFFFF) << 16) + _sext16(partner)
    if rtype == R_MIPS_LO16:
        return ((partner & 0xFFFF) << 16) + _sext16(w)
    if rtype in (R_MIPS_GPREL16, R_MIPS_LITERAL):
        return gp + _sext16(w)
    return w  # R_MIPS_32


def _pair_hi_lo(table: list[Reloc]) -> dict[int, Reloc]:
    """%hi -> the next %lo of the same symbol; %lo -> the closest %hi before it (relocation table order)."""
    partners = {}
    for k, r in enumerate(table):
        if r.type == R_MIPS_HI16:
            other = next((x for x in table[k + 1:] if x.type == R_MIPS_LO16 and x.symbol is r.symbol), None)
        elif r.type == R_MIPS_LO16:
            other = next((x for x in reversed(table[:k]) if x.type == R_MIPS_HI16 and x.symbol is r.symbol), None)
        else:
            continue
        if other is not None:
            partners[id(r)] = other
    return partners


def _number(s: str) -> tuple[int, str]:
    m = re.match(r"\d+", s)
    if not m:
        raise ValueError(s)
    return int(m[0]), s[m.end():]


def _class(s: str) -> tuple[str, str]:
    """A GCC2 class name (6randMT, Q2<names>, t<name><count>Z<arg>...) -> (spelling, rest)."""
    if s.startswith("Q"):
        if not s[1:2].isdigit():
            raise ValueError(s)  # Q_<n>_ (ten or more levels) is not handled
        count, s = int(s[1]), s[2:]
        parts = []
        for _ in range(count):
            part, s = _class(s)
            parts.append(part)
        return "::".join(parts), s
    if s.startswith("t"):
        n, s = _number(s[1:])
        base, s = s[:n], s[n:]
        count, s = _number(s)
        args = []
        for _ in range(count):
            if not s.startswith("Z"):
                raise ValueError(s)  # non-type template arguments are not handled
            arg, s = _class(s[1:])
            args.append(arg)
        return f"{base}<{', '.join(args)}>", s
    n, s = _number(s)
    if len(s) < n:
        raise ValueError(s)
    return s[:n], s[n:]


def demangle(name: str) -> str | None:
    """A GCC 2.9 C++ name in the symbol map's spelling (Class::method, Class::ctor, Tmpl<Arg>::method).

    None when `name` is not a mangled name this understands, such as a plain C name.
    """
    try:
        if name.startswith("_$_"):
            return f"{_class(name[3:])[0]}::dtor"
        if name.startswith("__") and name[2:3] and (name[2].isdigit() or name[2] in "Qt"):
            return f"{_class(name[2:])[0]}::ctor"
    except ValueError:
        return None
    i = name.find("__", 1)
    while i > 0:
        base, rest = name[:i], name[i + 2:]
        try:
            if rest.startswith("F"):
                return base
            if rest.startswith("H"):  # function template: H<count>Z<arg>..._<class><params>
                count, rest = _number(rest[1:])
                args = []
                for _ in range(count):
                    if not rest.startswith("Z"):
                        raise ValueError(rest)
                    arg, rest = _class(rest[1:])
                    args.append(arg)
                if not rest.startswith("_"):
                    raise ValueError(rest)
                fn = f"{base}<{', '.join(args)}>"
                rest = rest[1:]
                return f"{_class(rest)[0]}::{fn}" if rest[:1].isdigit() or rest[:1] in ("Q", "t") else fn
            return f"{_class(rest)[0]}::{base}"
        except ValueError:
            i = name.find("__", i + 1)
    return None


def retail_addresses(retail: Retail, name: str) -> list[int]:
    """Addresses the symbol map gives an object symbol, by its own name or its demangled spelling."""
    found = retail.addresses_of(name)
    if not found and (readable := demangle(name)):
        found = retail.addresses_of(readable)
    return found


def _referenced_offsets(obj: ObjectFile) -> dict[str, set[int]]:
    """Per section, every offset a symbol or relocation points at: the edges of literals and data items."""
    refs: dict[str, set[int]] = {}
    for s in obj.symbols:
        if s.section and s.kind not in ("section", "file"):
            refs.setdefault(s.section, set()).add(s.value)
    for sec in obj.sections.values():
        partners = _pair_hi_lo(sec.relocs)
        for r in sec.relocs:
            if r.symbol.section is None or r.type not in FIELD or sec.data is None:
                continue
            p = partners.get(id(r))
            a = _decode(r.type, _word(sec.data, r.offset), _word(sec.data, p.offset) if p else 0, 0,
                        obj.gp0 if r.symbol.local else 0)
            refs.setdefault(r.symbol.section, set()).add(a + (0 if r.symbol.kind == "section" else r.symbol.value))
    return refs


class _Check:
    """Resolves the references of one function against retail."""

    def __init__(self, obj: ObjectFile, func: ObjSymbol, retail: Retail, address: int, known: dict[str, int]):
        self.obj, self.func, self.retail, self.address = obj, func, retail, address
        self.known = known  # this object's functions -> the retail addresses check_object resolved
        self.refs = _referenced_offsets(obj)
        self.bases: dict[str, int] = {}  # object section -> retail address it must start at
        self.variables: dict[tuple[str, int], tuple[str | None, bool]] = {}  # see Result.variables
        self.seen: set[tuple[str, int, int]] = set()

    def reference(self, sym: ObjSymbol, value: int, addend: int) -> str | None:
        """None if retail's encoded `value` (symbol value S) is right for `sym`, else the reason it is wrong."""
        if sym.kind == "section":
            if sym.section is None:
                raise Unverifiable("reference to a section the object does not load")
            named = self._symbol_containing(sym.section, addend)
            if named is not None:
                return self.reference(named, value + named.value, addend - named.value)
            return self._item(sym.section, value, addend)
        data_here = sym.section is not None and sym.section != self.func.section
        if sym.local and data_here:
            # A static variable: its name is per file and the map may give it to another file's static,
            # so check it like anonymous data, against this object's own layout and contents.
            return self._item(sym.section, value - sym.value, sym.value + addend)
        if sym is self.func:
            candidates = [self.address]
        elif sym.name in self.known:
            candidates = [self.known[sym.name]]
        else:
            candidates = retail_addresses(self.retail, sym.name)
        if len(candidates) == 1:
            if value != candidates[0]:
                where = f"{sym.name}+0x{addend:X}" if addend else sym.name
                return f"encodes 0x{value + addend:08X} for {where}, but {sym.name} is at 0x{candidates[0]:08X}"
            # a variable defined here is checked like the file's other data, and the map confirms its place
            return self._item(sym.section, value - sym.value, sym.value + addend, named=True) if data_here else None
        if data_here:  # defined in this file, but the map does not say where: check it like a static
            return self._item(sym.section, value - sym.value, sym.value + addend)
        if candidates:
            at = ", ".join(f"0x{a:08X}" for a in candidates)
            raise Unverifiable(f"the map gives {sym.name} several addresses ({at}); nothing tells which is meant")
        raise Unverifiable(f"{sym.name} is not in the symbol map")

    def _symbol_containing(self, section: str, offset: int) -> ObjSymbol | None:
        """The named function or variable at section+offset (file-scope .lcomm statics are NOTYPE, size 0)."""
        for s in self.obj.symbols:
            if s.section == section and s.name and s.name not in COMPILER_MARKERS and \
                    s.kind in ("func", "object", "notype") and \
                    (s.value == offset or s.value <= offset < s.value + s.size):
                return s
        return None

    def _item(self, section: str, base: int, offset: int, named: bool = False) -> str | None:
        """A reference to this object's data (literal, jump table, variable) at section+offset, section at base.

        The section must sit at one place, inside the retail section of the same name, and the item must
        hold retail's bytes there. named: the map places the item there, which confirms the place.
        """
        sec = self.obj.sections.get(section)
        if sec is None or section == self.func.section:
            raise Unverifiable(f"anonymous reference to {section}+0x{offset:X}")
        address = base + offset
        start, name = self._variable(section, offset)
        known = self.bases.setdefault(section, base)
        rs = self.retail.section_of(address)
        confirmed = False
        if known != base:
            problem = f"places {section} at 0x{base:08X}, but another reference places it at 0x{known:08X}"
        elif rs is None or rs.name != section:
            problem = f"{section}+0x{offset:X} would be at 0x{address:08X}, in retail {rs.name if rs else 'no section'}"
        elif sec.data is None:
            problem, confirmed = None, named
        else:
            first = (section, offset, address) not in self.seen
            problem = self._content(sec, offset, address)
            end = self._end(sec, offset)
            confirmed = problem is None and (named or first and (
                any(sec.data[offset:end]) or any(offset <= r.offset < end for r in sec.relocs)))
        old = self.variables.get((section, start), (name, False))
        self.variables[(section, start)] = (name, confirmed or old[1])
        return problem

    def _variable(self, section: str, offset: int) -> tuple[int, str | None]:
        """(start, name) of the variable holding section+offset: the nearest named symbol at or before it."""
        best = None
        for s in self.obj.symbols:
            if s.section == section and s.name and s.kind in ("object", "notype", "func") and \
                    s.name not in COMPILER_MARKERS and s.value <= offset and (best is None or s.value > best.value):
                best = s
        return (best.value, best.name) if best else (offset, None)

    def _end(self, sec: ObjSection, offset: int) -> int:
        """Where the item at offset ends: the next offset anything points at, or the end of the section."""
        return min([x for x in self.refs.get(sec.name, ()) if x > offset] + [sec.size])

    def _content(self, sec: ObjSection, offset: int, address: int) -> str | None:
        if (sec.name, offset, address) in self.seen:
            return None
        self.seen.add((sec.name, offset, address))
        end = self._end(sec, offset)
        want, have = sec.data[offset:end], self.retail.read(address, end - offset)
        if have is None:
            return f"{sec.name}+0x{offset:X} would be at 0x{address:08X}, outside retail data"
        relocated = set()
        for r in sec.relocs:
            if not offset <= r.offset < end:
                continue
            i = r.offset - offset
            if r.type != R_MIPS_32 or i + 4 > len(want):
                raise Unverifiable(f"relocation type {r.type} at {sec.name}+0x{r.offset:X}")
            relocated.update(range(i, i + 4))
            ow, rw = _word(want, i), _word(have, i)
            try:
                problem = self.reference(r.symbol, (rw - ow) & 0xFFFFFFFF, ow)
            except Unverifiable as e:
                raise Unverifiable(f"{sec.name}+0x{r.offset:X}: {e}") from None
            if problem:
                return f"{sec.name}+0x{r.offset:X}: {problem}"
        if any(want[k] != have[k] for k in range(len(want)) if k not in relocated):
            return f"{sec.name}+0x{offset:X} holds other bytes than retail 0x{address:08X}"
        return None


def _partner_offset(r: Reloc, i: int, p: Reloc | None, relocs: dict[int, Reloc], code: bytes, section: bytes,
                    start: int) -> int:
    """Function offset of the %lo/%hi that completes r's address.

    GNU as pairs a %hi with any %lo of the same symbol and addend, so two functions using the same
    literal can trade partners. An equivalent partner (same symbol, same field) inside the function
    then gives the same address.
    """
    if p is None:
        raise Unverifiable("%hi without a matching %lo" if r.type == R_MIPS_HI16 else "%lo without a %hi")
    if 0 <= p.offset - start < len(code):
        return p.offset - start
    field = _word(section, p.offset) & 0xFFFF
    same = [k for k, q in relocs.items() if q.type == p.type and q.symbol is p.symbol and _word(code, k) & 0xFFFF == field]
    if not same:
        raise Unverifiable("the paired %hi/%lo is outside the function")
    return min(same, key=lambda k: abs(k - i))


def compare_function(obj: ObjectFile, func: ObjSymbol, retail: Retail, address: int,
                     known: dict[str, int] | None = None) -> Result:
    """Compare one function with retail at `address`; `known` gives the addresses of the object's other functions."""
    res = Result(func.name, address, func.size)
    fn = retail.function_at.get(address)
    if fn is None:
        res.error(f"no retail function starts at 0x{address:08X}")
        return res
    size = min(func.size, fn.span)
    pad = fn.span - func.size
    tail = retail.read(address + func.size, pad) if pad > 0 else b""
    if pad < 0 or tail is None or any(tail) or pad >= PADDING_LIMIT:
        res.mismatch(f"size: candidate is {func.size} bytes, retail function is {fn.span}"
                     + ("" if pad < 0 else " (the rest is not alignment padding)"))
        for i in range(size, max(func.size, fn.span), 4):
            res.differ(i, "instruction")  # a word only one side has, so the distance stays honest
    code = obj.sections[func.section].data[func.value:func.value + size]
    target = retail.read(address, size)
    table = obj.sections[func.section].relocs
    relocs = {r.offset - func.value: r for r in table if func.value <= r.offset < func.value + size}
    partners = _pair_hi_lo(table)
    check = _Check(obj, func, retail, address, known or {})
    for i in range(0, size, 4):
        ow, rw = _word(code, i), _word(target, i)
        r = relocs.get(i)
        if r is None:
            if ow != rw:
                res.differ(i, "instruction")
            continue
        mask = FIELD.get(r.type)
        if mask is None:
            res.error(f"+0x{i:X}: unsupported relocation type {r.type}")
            continue
        if ow & ~mask != rw & ~mask:
            res.differ(i, "instruction")
            continue
        try:
            opw = rpw = 0
            if r.type in (R_MIPS_HI16, R_MIPS_LO16):
                j = _partner_offset(r, i, partners.get(id(r)), relocs, code, obj.sections[func.section].data,
                                    func.value)
                opw, rpw = _word(code, j), _word(target, j)
            a = _decode(r.type, ow, opw, 0, obj.gp0 if r.symbol.local else 0)
            t = _decode(r.type, rw, rpw, (address + i + 4) & 0xF0000000, retail.gp)
            problem = check.reference(r.symbol, (t - a) & 0xFFFFFFFF, a)
        except Unverifiable as e:
            res.error(f"+0x{i:X}: {e}")
            continue
        if problem:
            res.differ(i, problem)
    res.placements, res.variables = check.bases, check.variables
    return res


def check_object(obj: ObjectFile, retail: Retail, pins: dict[str, int] | None = None,
                 inline_asm: frozenset[str] | set[str] = frozenset()) -> list[Result]:
    """Compare every function the object defines with its retail counterpart.

    The retail function is the one the symbol map names (pins override). A name several translation
    units share resolves to the copy that sits at the same distance from one of this object's
    uniquely named functions as in the object. In a section where no function has a unique name,
    the copies resolve only through the one placement that keeps the most of its functions at their
    distances in the object; a tie leaves them unresolved.
    """
    pins = pins or {}
    funcs = sorted((s for s in obj.symbols if s.kind == "func" and s.section in obj.sections),
                   key=lambda s: (s.section, s.value))
    pinned = {f.name: pins.get(f.name, pins.get(demangle(f.name) or "")) for f in funcs}
    found = {f.name: [pinned[f.name]] if pinned[f.name] is not None else
             [a for a in retail_addresses(retail, f.name) if a in retail.function_at] for f in funcs}
    bases = {(f.section, found[f.name][0] - f.value) for f in funcs if len(found[f.name]) == 1}
    anchored = {section for section, _ in bases}
    layout = Counter((f.section, a - f.value) for f in funcs if f.section not in anchored for a in set(found[f.name]))
    for section in {s for s, _ in layout}:
        ranked = sorted(((n, base) for (s, base), n in layout.items() if s == section), reverse=True)
        if [n for n, _ in ranked].count(ranked[0][0]) == 1:  # one function alone always ties: it has 2+ copies
            bases.add((section, ranked[0][1]))
    resolved = {}
    for f in funcs:
        candidates = found[f.name]
        if len(candidates) > 1:
            candidates = [a for a in candidates if (f.section, a - f.value) in bases]
        if len(candidates) == 1:
            resolved[f.name] = candidates[0]
    shared = Counter(resolved.values())  # one retail function cannot be two of this file's functions
    clashes = {name: a for name, a in resolved.items() if shared[a] > 1}
    resolved = {name: a for name, a in resolved.items() if shared[a] == 1}
    results = []
    for f in funcs:
        if f.name in resolved:
            res = compare_function(obj, f, retail, resolved[f.name], resolved)
        else:
            res = Result(f.name, None, f.size)
            if f.name in clashes:
                res.error(f"another function of this file also resolves to 0x{clashes[f.name]:08X}")
            elif not found[f.name]:
                res.error("not in the symbol map; pin it with NAME=0xADDRESS")
            else:
                at = ", ".join(f"0x{a:08X}" for a in found[f.name])
                res.error(f"several retail functions have this name ({at}); pin one with NAME=0xADDRESS")
        res.inline_asm = f.name in inline_asm
        results.append(res)
    _check_placement(retail, results, {n: sec.size for n, sec in obj.sections.items()})
    return results


def _check_placement(retail: Retail, results: list[Result], size: dict[str, int]):
    """The file's own data must sit at one place, and something must show that place is right.

    One function cannot see that another places the same section elsewhere. And where no item of a
    section has a non-zero byte or a pointer that matched retail (they are zero-initialized, or their
    other bytes differ), the references prove only the distances between the items: retail may read
    another file's globals there. Then only the symbol map confirms the place: it names one of the
    items there, or, for two or more items, a symbol of exactly the section's size starts there.
    It guards against a false EXACT only.
    """
    bases: dict[str, set[int]] = {}
    used: dict[str, dict[int, tuple[str | None, bool]]] = {}
    for r in results:
        for section, base in r.placements.items():
            bases.setdefault(section, set()).add(base)
        for (section, start), (name, confirmed) in r.variables.items():
            old = used.setdefault(section, {}).get(start, (name, False))
            used[section][start] = (name, confirmed or old[1])
    for r in results:
        for section, base in r.placements.items():
            if others := bases[section] - {base}:
                r.mismatch(f"places {section} at 0x{base:08X}, but other functions of this file place it at "
                           + ", ".join(f"0x{b:08X}" for b in sorted(others)))
            elif r.status == EXACT and not _place_confirmed(retail, base, used[section], size[section]):
                r.error(f"nothing confirms where this file's {section} is (0x{base:08X}): no non-zero byte or "
                        "pointer of its items matched retail, and the map names none of them there")


def _place_confirmed(retail: Retail, base: int, items: dict[int, tuple[str | None, bool]], size: int) -> bool:
    if any(confirmed for _, confirmed in items.values()):
        return True
    if any(name and base + start in retail_addresses(retail, name) for start, (name, _) in items.items()):
        return True
    # a symbol covering a single item is that item under another name, which decides nothing
    return len(items) > 1 and any(s.size == size for s in retail.at.get(base, ()))


def link_problems(objects: dict[str, ObjectFile]) -> list[str]:
    """What a link of these objects would reject, which comparing one function at a time cannot see.

    A global defined in two files; a mangled name no file defines (a C function declared without
    extern "C"); a name one file uses that another file defines only as a static.
    """
    defined, statics, used = {}, {}, {}
    for source, obj in objects.items():
        for s in obj.symbols:
            if s.kind in ("section", "file") or not s.name or s.name in COMPILER_MARKERS:
                continue
            if s.section is not None:
                (statics if s.local else defined).setdefault(s.name, []).append(source)
            elif not s.local:  # undefined, or COMMON
                used.setdefault(s.name, source)
    problems = [f"{name} is defined in {', '.join(sources)}" for name, sources in sorted(defined.items())
                if len(sources) > 1]
    for name, source in sorted(used.items()):
        if name in defined:
            continue
        if demangle(name):
            problems.append(f"{source} uses {name}, which no file defines (a C function declared without extern \"C\"?)")
        elif name in statics:
            problems.append(f"{source} uses {name}, which only {', '.join(statics[name])} defines, as a static")
    return problems


# Relative to the actual compiler input tree (which can be the WSL mirror). Add individual
# audited headers here, never a basename or a suffix match against an arbitrary build path.
HARDWARE_HEADERS = (r"include/sdk/(?:[\w.-]+\.h|cmath)",)
FILE_STAB = re.compile(r'\.stabs\s+"([^"]*)",(?:100|132),0,0,\S+')
LINE_STAB = re.compile(r'\.stabn\s+68,0,(\d{1,10}),\S+')
CPP_MARKER = re.compile(r'# (\d{1,10}) "([^"]+)"(.*)')
ASM_TOKEN = re.compile(r'\b(?:asm|__asm|__asm__)\b')
COMMENTS_AND_LITERALS = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""", re.S)


def _has_line_directive(source: str) -> bool:
    code = COMMENTS_AND_LITERALS.sub(" ", source.replace("\\\n", ""))
    return bool(re.search(r"(?m)^[ \t]*#[ \t]*(?:line\b|\d)", code))


# The MMIO helpers take no parameters. Bind each address calculation to the
# inspected physical header and to every nonblank expanded line with its line
# number. A macro changing the pointer base or return expression invalidates it.
MMIO_HEADER = "include/sdk/ee_mmio.h"
MMIO_SOURCE = "f63cdbb94ab152b56d349bbbcfbbc530606b07a6947e98659a2ef57ff4d1ba08"
MMIO_EXPANSION = "88a36e2cb1792cf24a4739f80d5abe6fb0dec60a2ca904a27498991aeb31da92"


# Only the body of ee_transpose_columns is pinned. Other vector helpers have
# their own rules. Its physical lines 300..358 survive preprocessing verbatim.
VECTOR_HEADER = "include/sdk/ee_vu0_vectors.h"
TRANSPOSE_BODY = "6d4bb5c52b2edfd4b31a2fc5583d514a3d62ffb77bc7f02151db59345b292432"
TRANSPOSE_MMI = {
    330: "pextlw $12, $9, $8",
    331: "pextuw $13, $9, $8",
    332: "pextlw $14, $11, $10",
    333: "pextuw $15, $11, $10",
    334: "pcpyld $8, $14, $12",
    335: "pcpyud $9, $12, $14",
    336: "pcpyld $10, $15, $13",
    352: "pcpyud $11, $13, $15",
}
# Selector and ordered #APP lines, including the inverse's three VU0 blocks.
TRANSPOSE_CALLERS = {
    "sceVu0TransposeMatrix": (0, tuple(TRANSPOSE_MMI)),
    "sceVu0InversMatrix": (1, (316, 330, 331, 332, 333, 334, 335, 336, 338, 350)),
}


def _transpose_body(lines: list[str]) -> bool:
    return hashlib.sha256("\n".join(lines).encode()).hexdigest() == TRANSPOSE_BODY


CD_PUBLISH_HEADER = "include/sdk/ee_cd_publish.h"
PINNED_HEADERS = {
    MMIO_HEADER: MMIO_SOURCE,
    CD_PUBLISH_HEADER: "644747fd00f05fcd065894c35d0a903131cacd1086eaece08a214bfdb2b821c7",
}


def _header_asm_lines(root: Path, filename: str) -> dict[int, str] | None:
    """Read only real headers under the build root. None means we cannot trust this inclusion."""
    path = Path(filename)
    try:
        relative = path.relative_to(root)
        real = path.resolve(strict=True)
        if real != root.resolve() / relative or not real.is_file():
            return None
        source = real.read_text(errors="replace")
    except (OSError, ValueError, RuntimeError):
        return None
    if _has_line_directive(source):
        return None
    expected = PINNED_HEADERS.get(relative.as_posix())
    if expected and hashlib.sha256(source.encode()).hexdigest() != expected:
        return {}
    # Preserve physical line numbers across block comments and continued strings.
    code = COMMENTS_AND_LITERALS.sub(lambda m: " " + "\n" * m[0].count("\n"), source)
    lines = source.split("\n")
    sites = {i: lines[i - 1].strip() for i, line in enumerate(code.split("\n"), 1) if ASM_TOKEN.search(line)}
    if relative.as_posix() == VECTOR_HEADER and not _transpose_body(lines[299:358]):
        return {i: line for i, line in sites.items() if not 300 <= i <= 358}
    return sites


def _hardware_sites(root: Path, preprocessed: str, source: str) -> dict[tuple[str, int], str]:
    """Return header sites. Preserve the literal only when the physical and expanded lines agree."""
    # ee-gcc accepts user-written line markers even with the GNU "enter file" flag.
    if _has_line_directive(source):
        return {}
    sites, parents = {}, []
    mmio_path = str(root / MMIO_HEADER)
    mmio_lines = []
    vector_path = str(root / VECTOR_HEADER)
    transpose_lines = []
    filename, number, allowed = "", 0, False
    headers: dict[str, dict[int, str]] = {}
    for line in preprocessed.splitlines():
        if marker := CPP_MARKER.fullmatch(line):
            number = int(marker[1])
            path, flags = marker[2], marker[3].split()
            if "1" in flags:
                parents.append((filename, allowed))
                relative = path.removeprefix(f"{root}/")
                allowed = (number == 1 and relative != path
                           and any(re.fullmatch(pattern, relative) for pattern in HARDWARE_HEADERS))
            elif "2" in flags:
                if not parents or parents[-1][0] != path:
                    return {}
                _, allowed = parents.pop()
            elif filename and path != filename:
                return {}  # remapped filename, not an include
            filename = path
        else:
            if allowed and filename == mmio_path and line.strip():
                mmio_lines.append(f"{number}:{line.strip()}")
            if allowed and filename == vector_path and 300 <= number <= 358:
                if number != 300 + len(transpose_lines):
                    return {}
                transpose_lines.append(line)
            if allowed and ASM_TOKEN.search(line):
                # A local header can forge balanced markers, even for a real SDK asm line.
                for name in [p for p, _ in parents[1:]] + [filename]:
                    if name not in headers:
                        lines = _header_asm_lines(root, name)
                        if lines is None:
                            return {}
                        headers[name] = lines
                if number in headers[filename]:
                    physical = headers[filename][number]
                    sites[filename, number] = physical if physical == line.strip() else ""
            number += 1
    if mmio_lines and hashlib.sha256("\n".join(mmio_lines).encode()).hexdigest() != MMIO_EXPANSION:
        sites = {k: v for k, v in sites.items() if k[0] != mmio_path}
    if transpose_lines and not _transpose_body(transpose_lines):
        for number in range(300, 359):
            sites.pop((vector_path, number), None)
    return {} if parents else sites


# Exact EE macro-mode mnemonics. No vcallms/vcallmsr or bc2*. Check memory operands separately.
GPR = r"\$(?:[0-9]|[12][0-9]|3[01]|zero|at|v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra)"
HARDWARE_OPS = frozenset("""
    qmtc2 qmfc2 cfc2 ctc2
    qmtc2.i qmfc2.i cfc2.i ctc2.i qmtc2.ni qmfc2.ni cfc2.ni ctc2.ni
    vdiv vrsqrt vsqrt viadd viaddi visub viand vior
    vrinit vrxor vclipw.xyz
""".split())
VECTOR_OPS = frozenset("""
    vabs vmove vmr32 vmfir vmtir vlqi vlqd vsqi vsqd vilwr viswr vrget vrnext
    vftoi0 vftoi4 vftoi12 vftoi15 vitof0 vitof4 vitof12 vitof15 vopmula vopmsub
""".split()) | {
    op + suffix
    for op in ("vadd", "vadda", "vsub", "vsuba", "vmul", "vmula", "vmadd", "vmadda", "vmsub", "vmsuba",
               "vmax", "vmini")
    for suffix in ("", "x", "y", "z", "w", "i", "q")
    if suffix != "q" or op not in ("vmax", "vmini")
}


def _hardware_instruction(text: str) -> bool:
    # One instruction per line. Reject labels, directives, statement separators and continuations.
    if not re.fullmatch(r"[a-zA-Z0-9.$,()+ \t-]+", text):
        return False
    parts = text.lower().split(maxsplit=1)
    op = parts[0]
    if len(parts) == 1:
        return op in {"sync", "sync.l", "sync.p", "ei", "di", "vwaitq", "vnop"}
    if op in ("lqc2", "sqc2", "lq", "sq"):
        # A symbol or large displacement can make the assembler synthesize address arithmetic.
        reg, base = (GPR, GPR) if op in ("lq", "sq") else (r"\$vf\d+", r"\$\w+")
        mem = re.fullmatch(reg + r",\s*(-?(?:0x[0-9a-f]{1,4}|\d{1,5}))\(" + base + r"\)", parts[1])
        if not mem:
            return False
        offset = int(mem[1], 16 if "x" in mem[1] else 10)
        return -32768 <= offset <= 32767
    if op in HARDWARE_OPS:
        return True
    base, dot, mask = op.partition(".")
    return base in VECTOR_OPS and (not dot or bool(mask and re.fullmatch("x?y?z?w?", mask)))


def _mmio_address(block: list[str], site: str) -> bool:
    """The only two temporaries in the measured LUI/ORI pairs are v0 and v1."""
    if len(block) != 1:
        return False
    match = re.fullmatch(r"ori (\$[23]), \1, (0x[0-9A-F]{4})", block[0])
    return bool(match and site == f'__asm__("ori %0, %0, {match[2]}" : "+r" (p));')


def _geometry_block(root: Path, filename: str, block: list[str]) -> bool:
    """The mask, delay and XYZ stores are indivisible, header-specific forms."""
    if filename == f"{root}/include/sdk/ee_vu0_geometry.h":
        return block in (
            ["cfc2 $2, $vi16", "andi $2, $2, 0xC0"],
            ["sqc2 $vf7, 0($4)", "sqc2 $vf8, 0($5)", "nop"],
        )
    if filename == f"{root}/include/sdk/ee_qword.h":
        return block in (
            ["sd $6, 0($4)", "pexew $6, $6", "sw $6, 8($4)"],
            ["sd $7, 16($4)", "pexew $7, $7", "sw $7, 24($4)"],
            ["sd $8, 32($4)", "pexew $8, $8", "sw $8, 40($4)"],
        )
    return False


def _hardware_block(block: list[str]) -> bool:
    """Check exceptional forms as entire blocks, never as composable instructions."""
    # The FPU transfers belong only to this complete VU0 square root.
    if block == ["mfc1 $6, $f0", "qmtc2 $6, $vf4", "vsqrt Q, $vf4x",
                 "vwaitq", "cfc2 $6, $vi22", "mtc1 $6, $f0"]:
        return True
    if len(block) == 1 and re.fullmatch(r"mfc0[ \t]+" + GPR + r",[ \t]*\$12", block[0]):
        return True
    if not block or block[0] != ".set noreorder":
        return bool(block) and all(_hardware_instruction(line) for line in block)
    if (len(block) == 3
            and re.fullmatch(r"lq[ \t]+\$14,[ \t]*0\(" + GPR + r"\)", block[1])
            and re.fullmatch(r"sq[ \t]+\$14,[ \t]*0\(" + GPR + r"\)", block[2])):
        return True
    has_vu_op = False
    for line in block[1:]:
        if not _hardware_instruction(line):
            return False
        op = line.lower().split(maxsplit=1)[0]
        if op in ("vnop", "vwaitq"):
            continue
        if op not in ("lqc2", "sqc2") and op not in HARDWARE_OPS and op.partition(".")[0] not in VECTOR_OPS:
            return False
        has_vu_op = True
    return has_vu_op


# libgcc 2.95.2 expands the MIPS umul_ppmm macro at two sites in libgcc2.c.
# Each entry binds the build selector, exact macro call line, single instruction
# and SHA-256 of the complete preprocessed *input*. Only path prefixes vary.
GNU_PRODUCTS = {
    "muldi3": (300, "multu $4,$5", "16880807f377afabeb5d8373fb5f2d4013edbea723054ba3512d70c597a5013e"),
    "divdi3": (631, "multu $5,$8", "82e0927df91ff67ca9c71ecf7706ccc683a39d3287579b699b734e75131fbec4"),
    "udivdi3": (631, "multu $5,$9", "25a84da47fddf5092b06a5f1509215c4458dd7ee0651cf0e7141213cfaf68670"),
    "moddi3": (631, "multu $2,$8", "840cca4ef30353579d96286ad3479fc2250902728bf80c83fe4816dc631f1d38"),
    "umoddi3": (631, "multu $2,$8", "457c4fabf0d2b98e0ee7770b72747ce28ad048545b80346012dd3a6a48a546a0"),
}


def _gnu_product(root: Path, source_path: str, source: str, preprocessed: str):
    """The authorised GNU expansion is never a general SDK hardware instruction."""
    from . import toolchain

    selector = Path(source_path).stem
    if selector not in GNU_PRODUCTS or source_path != f"src/runtime/libgcc/{selector}.c":
        return None
    wrapper = root / source_path
    if source != ("/* Public libgcc 2.95.2. See docs/toolchain.md for provenance and COPYING. */\n"
                  f"#define L_{selector}\n#include <gcc/libgcc2.c>\n"):
        return None
    cache = toolchain.cache_dir()
    gcc = toolchain.runtime_sources(cache)["gcc"] / "gcc"
    try:
        if wrapper.resolve(strict=True) != root.resolve() / source_path or wrapper.read_text() != source:
            return None
    except (OSError, RuntimeError, UnicodeError):
        return None
    if (not preprocessed.startswith(f'# 1 "{wrapper}"\n')
            or f'# 1 "{gcc}/libgcc2.c" 1\n' not in preprocessed
            or f'# 1 "{gcc}/longlong.h" 1\n' not in preprocessed
            or "<build>/" in preprocessed or "<cache>/" in preprocessed):
        return None
    normalized = preprocessed.replace(f"{root}/", "<build>/").replace(f"{cache}/", "<cache>/")
    number, instruction, digest = GNU_PRODUCTS[selector]
    if hashlib.sha256(normalized.encode()).hexdigest() != digest:
        return None
    return "__" + selector, str(gcc / "libgcc2.c"), number, instruction


# Only the two interrupt queue operations need the selector and trap in one block.
INTERRUPTED_THREAD_READ = r'__asm__ volatile("addiu $3, $0, -47\nsyscall" : "=r" (result) : : "$3", "memory");'


CD_PUBLICATION_SITES = {
    "cdvd_exit": "cb_semid",
    "sceCdBreak": "_sceCd_scmd_semid",
    **dict.fromkeys(("sceCdReadChain", "sceCdRead", "sceCdReadIOPm", "sceCdGetToc",
                     "sceCdSeek", "sceCdStandby", "sceCdStop", "sceCdPause"), "ncmd_semid"),
}


def _cd_publications(text: str) -> set[str]:
    """The empty block loses its memory operand. Check the caller before and after preprocessing."""
    code = COMMENTS_AND_LITERALS.sub(" ", text.replace("\\\n", ""))
    valid = set()
    for name, sema in CD_PUBLICATION_SITES.items():
        bodies = re.findall(rf"^(?:void|int) {name}\([^)]*\) \{{(.*?)^\}}", code, re.M | re.S)
        pair = rf"^ +cdPublishBeforeSignal\(&{sema}\);\s+SignalSema\({sema}\);$"
        if len(bodies) == 1 and bodies[0].count("cdPublishBeforeSignal") == 1 and re.search(pair, bodies[0], re.M):
            valid.add(name)
    return valid


def _sdk_block(root: Path, filename: str, site: str, source_path: str,
               current: str, block: list[str], publications: set[str]) -> tuple[bool, bool]:
    """Return (allowed, must be the function's only block) for an evidenced SDK site."""
    if filename == f"{root}/{CD_PUBLISH_HEADER}":
        publication = (
            not block and current in publications
            and site == '__asm__ volatile("" : : "m"(*id) : "memory");'
        )
        return publication, True
    if filename == f"{root}/include/sdk/ee_syscall.h":
        trap = block == ["syscall"] or (
            block == ["addiu $3, $0, -47", "syscall"]
            and source_path == "src/sdk/libkernel.c" and current in ("iWakeupThread", "iSuspendThread")
            and site == INTERRUPTED_THREAD_READ
        )
        return trap, True
    if filename == f"{root}/{MMIO_HEADER}":
        return Path(source_path).parent == Path("src/sdk") and _mmio_address(block, site), False
    return _hardware_block(block) or _geometry_block(root, filename, block), False


def functions_with_inline_asm(asm: str, obj: ObjectFile, *, root: Path | None = None,
                              preprocessed: str = "", source: str = "", source_path: str = "") -> set[str]:
    """Flag every function except compiler output with zero or exclusively audited asm blocks."""
    product = _gnu_product(root, source_path, source, preprocessed) if root and source_path and preprocessed else None
    sites = _hardware_sites(root, preprocessed, source) if root and preprocessed and source else {}
    publications = set()
    if source_path == "src/sdk/libcdvd.c":
        publications = _cd_publications(source) & _cd_publications(preprocessed)
    functions = {s.name for s in obj.symbols if s.kind == "func"}
    generated, found = set(), set()
    blocks, isolated = set(), set()
    transpose_sites = {}
    between_blocks = None
    current = block = None
    filename, number = "", 0
    for line in asm.splitlines():
        text = line.strip()
        if block is not None:
            if text == "#NO_APP":
                if current:
                    allowed = exclusive = len(block) == 1 and product == (current, filename, number, block[0])
                    if current in TRANSPOSE_CALLERS and source_path == "src/sdk/libvu0.c":
                        transpose_sites.setdefault(current, []).append(number)
                        allowed = (root is not None and filename == str(root / VECTOR_HEADER)
                                   and bool(sites.get((filename, number)))
                                   and (block == [TRANSPOSE_MMI[number]] if number in TRANSPOSE_MMI
                                        else _hardware_block(block)))
                    elif root and (filename, number) in sites:
                        allowed, exclusive = _sdk_block(
                            root, filename, sites[filename, number], source_path, current, block, publications
                        )
                    if exclusive:
                        isolated.add(current)
                    if not allowed or (current in isolated and current in blocks):
                        found.add(current)
                    blocks.add(current)
                block = None
                number = 0  # another block needs its own line record
            elif text:
                block.append(text)
            continue
        parts = text.split()
        if text == "#APP":
            if current is None:
                # Two top-level blocks can be one asm string with forged delimiters.
                # No intervening .ent proves compiler origin, even with balanced markers.
                if between_blocks is not None:
                    found.update(between_blocks)
                between_blocks = set()
            block = []
        elif text == "#NO_APP":
            return functions  # unmatched delimiter: function boundaries cannot be trusted
        elif parts[:1] == [".ent"] and len(parts) > 1:
            current = parts[1]
            generated.add(current)
            if between_blocks is not None:
                between_blocks.add(current)
            # GCC identifies the included libgcc2.c just before .ent.
            # Ordinary SDK sites still require a fresh record inside .ent.
            filename = filename if product and filename == product[1] else ""
            number = 0
        elif parts[:1] == [".end"]:
            current = None
        elif (current or product) and parts[:1] == [".stabs"] and re.search(r'"\s*,\s*(?:100|132)\b', text):
            marker = FILE_STAB.fullmatch(text)
            filename, number = (marker[1] if marker else ""), 0
        elif current and parts[:1] == [".stabn"] and re.match(r"\.stabn\s+68\b", text):
            marker = LINE_STAB.fullmatch(text)
            number = int(marker[1]) if marker else 0
    if current and block is not None:
        found.add(current)
    for name, numbers in transpose_sites.items():
        selector, expected = TRANSPOSE_CALLERS[name]
        caller = (f"void {name}(sceVu0FMATRIX out, sceVu0FMATRIX src) {{\n"
                  f"    ee_transpose_columns(out, src, {selector});\n}}")
        if tuple(numbers) != expected or source.count(caller) != 1 or preprocessed.count(caller) != 1:
            found.add(name)
    # A top-level asm or included .s cannot supply its own compiler .ent.
    return found | (functions - generated)


def read_object(path) -> ObjectFile:
    """The allocated sections, symbols and relocations of a MIPS relocatable object."""
    from elftools.elf.constants import SH_FLAGS
    from elftools.elf.elffile import ELFFile

    with open(path, "rb") as f:
        elf = ELFFile(f)
        if elf["e_machine"] != "EM_MIPS" or elf["e_type"] != "ET_REL":
            raise ValueError(f"{path} is not a MIPS relocatable object")
        names, sections = {}, {}
        for i, s in enumerate(elf.iter_sections()):
            if s["sh_flags"] & SH_FLAGS.SHF_ALLOC and s["sh_type"] in ("SHT_PROGBITS", "SHT_NOBITS"):
                names[i] = s.name
                sections[s.name] = ObjSection(s.name, None if s["sh_type"] == "SHT_NOBITS" else s.data(),
                                              s["sh_size"], [])
        kinds = {"STT_FUNC": "func", "STT_OBJECT": "object", "STT_SECTION": "section", "STT_FILE": "file"}
        symbols = []
        for sym in elf.get_section_by_name(".symtab").iter_symbols():
            shndx = sym["st_shndx"]
            section = names.get(shndx) if isinstance(shndx, int) else None
            kind = kinds.get(sym["st_info"]["type"], "notype")
            symbols.append(ObjSymbol((section if kind == "section" else sym.name) or "", section, sym["st_value"],
                                     sym["st_size"], kind, sym["st_info"]["bind"] == "STB_LOCAL"))
        for s in elf.iter_sections():
            if s["sh_type"] == "SHT_RELA":
                raise ValueError(f"{path}: unexpected RELA section {s.name}")
            if s["sh_type"] == "SHT_REL" and (target := elf.get_section(s["sh_info"]).name) in sections:
                sections[target].relocs = [Reloc(r["r_offset"], r["r_info_type"], symbols[r["r_info_sym"]])
                                           for r in s.iter_relocations()]
        reginfo = elf.get_section_by_name(".reginfo")
        gp0 = struct.unpack_from("<i", reginfo.data(), 20)[0] if reginfo else 0
    return ObjectFile(sections, symbols, gp0)
