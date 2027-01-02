"""Experimental input section ownership for the NTSC-U mixed link.

Admit C and C++ inputs with proven text and data placements.
The order of selection does not affect placement. No linker input is patched.
"""
import io
import re
import struct
from collections import Counter
from dataclasses import astuple, dataclass, replace
from pathlib import Path

from elftools.elf.elffile import ELFFile

from . import binary, compare, constructors, elf_symbols, gold, hilo_proof, mixed, ownership, rebuild, retained_fields, scalars, stage6, ui_fields
from .compare import R_MIPS_26, R_MIPS_32, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LITERAL, R_MIPS_LO16
from . import frame_data, section_data, section_pairs, section_refs
from .ownership import require, section

RETAINED = "retained.o"
# Reserved tokens in the qualified Gold 2.42 script lexer (gold/script.cc).
# For example SIZEOF_HEADERS would silently turn a name into a constant.
SCRIPT_KEYWORDS = frozenset("""
    ABSOLUTE ADDR ALIGN ALIGNOF ASSERT AS_NEEDED AT BIND BLOCK BYTE CONSTANT CONSTRUCTORS COPY
    CREATE_OBJECT_SYMBOLS DATA_SEGMENT_ALIGN DATA_SEGMENT_END DATA_SEGMENT_RELRO_END DEFINED DSECT
    ENTRY EXCLUDE_FILE EXTERN FILL FLOAT FORCE_COMMON_ALLOCATION GROUP HIDDEN HLL INCLUDE INFO
    INHIBIT_COMMON_ALLOCATION INPUT KEEP LENGTH LOADADDR LONG MAP MAX MEMORY MIN NEXT NOCROSSREFS
    NOFLOAT NOLOAD ONLY_IF_RO ONLY_IF_RW OPTION ORIGIN OUTPUT OUTPUT_ARCH OUTPUT_FORMAT OVERLAY
    PHDRS PROVIDE PROVIDE_HIDDEN QUAD SEARCH_DIR SECTIONS SEGMENT_START SHORT SIZEOF SIZEOF_HEADERS
    SORT SORT_BY_ALIGNMENT SORT_BY_INIT_PRIORITY SORT_BY_NAME SPECIAL SQUAD STARTUP SUBALIGN SYSLIB
    TARGET TRUNCATE VERSION global l len local o org sizeof_headers
""".split())
DATA = {
    frame_data.TABLE: ("SHT_PROGBITS", 3, "compiled"),
    ".data": ("SHT_PROGBITS", 3, "compiled"),
    ".rodata": ("SHT_PROGBITS", 2, "compiled"),
    ".lit4": ("SHT_PROGBITS", 0x10000003, "compiled"),
    ".sdata": ("SHT_PROGBITS", 0x10000003, "compiled"),
    ".sbss": ("SHT_NOBITS", 0x10000003, "compiled"),
    ".bss": ("SHT_NOBITS", 3, "compiled"),
}
POINTER_SECTIONS = (".rodata", ".data", ".sdata", frame_data.TABLE)
ALLOCATED = DATA | {".rel"+n: ("SHT_REL", 0, "apply REL") for n in (".text", *POINTER_SECTIONS)}


@dataclass(frozen=True)
class Piece:
    section: str
    start: int
    size: int
    obj: str
    selector: str


@dataclass(frozen=True)
class Symbol:
    name: str
    address: int
    size: int
    section: str
    obj: str
    kind: str
    local: bool


@dataclass(frozen=True)
class _FrameSymbol(Symbol):
    slot: int


@dataclass(frozen=True)
class Unit:
    source: str
    obj: str
    sha256: str
    section: str
    start: int
    size: int
    internal_padding: int
    tail_span_padding: int
    symbols: tuple[Symbol, ...]
    imports: tuple[Symbol, ...]
    # Absolute site, REL type, input symbol and decoded retail target.
    relocations: tuple[tuple[int, int, str, int], ...]
    data: tuple[Piece, ...] = ()
    gp0: int = 0
    # Global UND declarations with no referencing REL index in this object.
    unused: tuple[tuple[str, int], ...] = ()

    @property
    def text_sections(self):
        if self.section != ".text":
            return ()
        return (Piece(".text", self.start, self.size, self.obj, ".text"),)

    def text_words(self):
        for p in self.text_sections:
            yield from range(p.start, p.start+p.size, 4)

    def covers(self, address, length=4):
        return any(p.start <= address and address+length <= p.start+p.size for p in self.text_sections)


@dataclass(frozen=True)
class CommonUnit(Unit):
    """Unused COMMON requests overridden by independently required strong definitions."""
    overridden: tuple[tuple[str, int, int, int], ...] = ()


@dataclass(frozen=True, kw_only=True)
class FilteredUnit(Unit):
    """Keep the complete .text and prove each omitted data section separately."""
    discarded: tuple[tuple[str, int], ...] = ()
    private_data: tuple[tuple[str, str, int, int], ...] = ()
    retained_frame: frame_data.Retained | None = None

    def validate(self):
        live = {p.selector for p in (*self.text_sections, *self.data)}
        require(len(dict(self.discarded)) == len(self.discarded), "duplicate discard")
        if self.retained_frame:
            f = self.retained_frame
            functions = sorted((s for s in self.symbols if s.kind == "STT_FUNC"), key=lambda s: s.address)
            require(self.discarded == ((".data", f.size),) and frame_data.key(f.name)
                    and [(s.address, s.size) for s in functions] == [(a, n) for a, n, _ in f.entries],
                    "wrong retained frame inventory")
        descriptors = tuple((p.selector, p.start, p.size) for p in self.data
                            if p.section == ".data" and p.selector != ".data")
        require(descriptors == (self.retained_frame.members if self.retained_frame else ())
                and (not descriptors or isinstance(self, (SectionedUnit, AuxiliaryUnit))), "wrong split data")
        pools = {n: size for n, size in self.discarded if n in (".data", ".rodata") and not self.retained_frame}
        require(set(pools) == {n for n, _, _, _ in self.private_data}
                and all(constant_extent((offset, length) for sec, _, offset, length in self.private_data if sec == n)
                        == size for n, size in pools.items()), "inconsistent private data")
        for name, size in self.discarded:
            require(size > 0 and name not in live and (name == ".sbss" and size == 4 or name in pools or
                    name == ".data" and self.retained_frame or
                    isinstance(self, SectionedUnit) and name.startswith(".text.") and identifier(name[6:])), "invalid discard")


@dataclass(frozen=True, kw_only=True)
class AuxiliaryUnit(FilteredUnit):
    """One verified C++ data change with a contiguous, complete code section."""
    profile: str

    def validate(self):
        super().validate()
        require(self.section == ".text" and (
            self.profile == "-fno-rtti" and not self.discarded and not self.retained_frame
            or self.profile == "-fdata-sections" and self.retained_frame and self.retained_frame.members),
            "invalid whole-text profile")


@dataclass(frozen=True)
class SectionedUnit(FilteredUnit):
    """Each input owns only its complete named sections. size excludes gaps."""
    text_sections: tuple[Piece, ...] = ()
    literal_loads: tuple[tuple[int, int], ...] = ()
    unmapped_functions: tuple[str, ...] = ()
    vector_loads: tuple[tuple[int, int], ...] = ()

    def validate(self):
        functions = sorted((s for s in self.symbols if s.kind == "STT_FUNC"), key=lambda s: s.address)
        require(functions and self.section == ".text" and self.start == functions[0].address
                and self.size == sum(s.size for s in functions) and not self.internal_padding and not self.tail_span_padding
                and len({s.name for s in functions}) == len(functions)
                and all(s.section == ".text" and s.obj == self.obj and s.size > 0
                        and not s.size % 4 and not s.address % 8 for s in functions)
                and self.text_sections == tuple(Piece(".text", s.address, s.size, self.obj,
                                                     ".text."+symbol_name(s, True)) for s in functions),
                "inconsistent function sections")
        for name in self.unmapped_functions:
            require(self.unmapped_functions.count(name) == 1 and ".text."+identifier(name) in dict(self.discarded)
                    and all(s.name != name for s in self.symbols+self.imports)
                    and all(n not in (name, ".text."+name) for _, _, n, _ in self.relocations),
                    "live unmapped function")
        super().validate()


def identifier(name, *, quoted=False):
    # The measured GCC 2 forms with '$' are vtables and static members.
    # Neither GAS nor the link script gets a free-form expression.
    plain = re.fullmatch(r"[A-Za-z_]\w*", name, re.ASCII)
    special = re.fullmatch(r"(?:_vt\$|_)([1-9][0-9]*)([A-Za-z_]\w*)(\$[A-Za-z_]\w*)?", name, re.ASCII)
    valid = special and str(len(special[2])) == special[1] and bool(special[3]) != name.startswith("_vt$")
    dtor = re.fullmatch(r"_\$_([1-9][0-9]*)([A-Za-z_]\w*)", name, re.ASCII)
    valid = valid or dtor and str(len(dtor[2])) == dtor[1]
    require((plain or valid) and (quoted or name not in SCRIPT_KEYWORDS) and name != "_gp"
            and name not in compare.COMPILER_MARKERS
            and not name.startswith("base_") and not re.fullmatch(r"L[0-9A-F]{8}", name),
            f"unsafe or reserved symbol {name!r}")
    return name


def partition(layout, cuts, *, named=()):
    """Validate ordered half-open intervals and compute their exact complement."""
    pieces = []
    remaining = iter(cuts)
    cut = next(remaining, None)
    for sec in layout:
        cursor, i = sec.addr, 0
        stop = cursor + sec.size
        while cut and cut.section == sec.name:
            pooled = (cut.selector == "COMMON" and sec.name == ".bss" and sec.kind == 8
                      and cut.start == sec.addr and not sec.addr % 256)
            require(cursor <= cut.start < cut.start + cut.size <= stop and cut.obj != RETAINED
                    and (cut.selector == sec.name or pooled or cut in named),
                    f"overlapping, unordered or invalid cut: {cut}")
            if cursor < cut.start:
                pieces.append(Piece(sec.name, cursor, cut.start-cursor, RETAINED, f".part{sec.name}.{i}"))
                i += 1
            pieces.append(cut)
            cursor = cut.start + cut.size
            cut = next(remaining, None)
        if cursor < stop:
            pieces.append(Piece(sec.name, cursor, stop-cursor, RETAINED, f".part{sec.name}.{i}"))
    require(cut is None, f"unordered or unknown section: {cut}")
    return tuple(pieces)


def resolve(cuts, definitions, imports):
    """A name inside a cut can be satisfied only by its actual global definition."""
    exports, retained = {}, {}
    for s in definitions:
        if not s.local:
            require(s.name not in exports, f"duplicate export {s.name}")
            exports[s.name] = s
    for s in imports:
        owner = exports.get(s.name)
        if owner:
            require((s.address, s.section, s.kind) == (owner.address, owner.section, owner.kind)
                    and (not s.size or s.size == owner.size), f"provider disagreement: {s.name}")
        else:
            require(not any(p.start < s.address + max(1, s.size) and s.address < p.start + p.size
                            for p in cuts), f"retained fallback for {s.name}")
            prior = retained.setdefault(s.name, s)
            require(replace(prior, size=s.size) == s and (not prior.size or not s.size or prior.size == s.size),
                    f"inconsistent import {s.name}")
            if prior.size != s.size:
                retained[s.name] = replace(s, size=0)
    return tuple(sorted(retained.values(), key=lambda s: (s.address, s.name)))


def cpp_symbol(retail, name, ledger, *, definition=None):
    """Join a raw name to one map entry. The ledger keeps the full signature
    even when the map only has a readable label at the verified address.
    """
    return _cpp_mapping(retail, identifier(name), ledger, definition)


def _cpp_mapping(retail, name, ledger, definition=None, *, local_source=None):
    matches = retail.by_name.get(name, [])
    entries = [e for e in ledger if e.symbol == name]
    # Static C-linkage functions may reuse a raw name in different objects.
    # Only a definition placed by text_base has both an owner and an address.
    if local_source and matches:
        matches = [s for s in matches if s.address == definition and s.is_func]
        entries = [e for e in entries if e.source == local_source and e.address == definition]
        require(len(matches) == len(entries) == 1, f"ambiguous local definition {name}")
    if not matches and len(entries) == 1:
        matches = retail.at.get(entries[0].address, [])
    require(len(matches) == 1 and len(entries) <= 1, f"missing or ambiguous C++ symbol {name}")
    mapped = matches[0]
    # Check the label only after the raw lookup. Never choose an address
    # from a demangled name, which can lose the signature of an overload.
    # A placed FUNC has an independent address from the object's single
    # text base. A repeated readable label is safe only at that address
    # with one raw signature in the ledger. Imports still need uniqueness.
    placed = (definition == mapped.address and mapped.is_func and (mapped.name != name or local_source is not None)
              and len(entries) == 1 and entries[0].address == definition)
    require(len(retail.at[mapped.address]) == 1 and (len(retail.by_name[mapped.name]) == 1 or placed)
            and (mapped.name == name or mapped.name == compare.demangle(name))
            and (not entries or mapped.is_func and mapped.address == entries[0].address)
            and all(e.symbol == name for e in ledger if e.address == mapped.address),
            f"ambiguous C++ mapping for {name}")
    return mapped


def binding(retail, name, declared, *, cpp_ledger=None, quoted=False):
    return _binding(retail, identifier(name, quoted=quoted and cpp_ledger is None), declared, cpp_ledger, quoted)


def _binding(retail, name, declared, cpp_ledger, quoted):
    matches = (retail.by_name.get(name, []) if cpp_ledger is None
               else [_cpp_mapping(retail, name, cpp_ledger)])
    require(len(matches) == 1, f"missing or ambiguous import {name}")
    mapped = matches[0]
    sec = retail.section_of(mapped.address)
    require(sec and (sec.name == ".text") == mapped.is_func, f"unproven section for {name}")
    # UND size is a consumer's declaration. Where the map and declaration
    # disagree we can still prove the referenced address, not an object extent.
    size = declared if declared == mapped.size else 0
    if name in SCRIPT_KEYWORDS:
        require(quoted and size and not mapped.is_func, f"unproven reserved import {name}")
    if name.startswith("_vt$"):
        if declared == 0 and cpp_ledger is not None and quoted:
            size = frame_data.vtable_extent(retail, mapped, cpp_ledger)
        require(sec.name == ".rodata" and size > 0, f"unproven vtable extent {name}")
    require(mapped.address + size <= sec.address + sec.size, f"import extent {name}")
    return Symbol(name, mapped.address, size, sec.name, RETAINED,
                  "STT_FUNC" if mapped.is_func else "STT_OBJECT", False)


def pointer_table(obj, retail):
    """Seed missing bases only for unique string pools with local R_MIPS_32 users."""
    small, table = obj.sections.get(".sdata"), obj.sections.get(".data")
    if not small or not small.data or not table or not table.data or small.relocs:
        return {}
    fields = [r for r in table.relocs if r.symbol.section == ".sdata"]
    if len(fields) < 2 or not small.data.endswith(b"\0"):
        return {}
    sec = retail.section(".sdata")
    offset = sec.data.find(small.data)
    if offset < 0 or offset != sec.data.rfind(small.data):
        return {}
    base = sec.address + offset
    payload = bytearray(table.data)
    targets = set()
    for r in fields:
        if (r.type != R_MIPS_32 or not r.symbol.local or r.symbol.kind != "section"
                or r.symbol.value or r.offset % 4 or not 0 <= r.offset <= len(payload)-4):
            return {}
        pos, = struct.unpack_from("<I", payload, r.offset)
        if (pos >= small.size or not small.data[pos] or pos and small.data[pos-1]
                or not small.data[pos:small.data.index(0, pos)].isascii()):
            return {}
        targets.add(pos)
        struct.pack_into("<I", payload, r.offset, base + pos)
    if len(targets) < 2:
        return {}
    if len(fields) != len(table.relocs):
        # The rest of this table must have its own anchor and pass full REL replay.
        return {".sdata": base}
    sec = retail.section(".data")
    offset = sec.data.find(payload)
    if offset < 0 or offset != sec.data.rfind(payload):
        return {}
    return {".sdata": base, ".data": sec.address + offset}


def data_layout(elf, obj, results, retail, path, *, assisted=False, discarded=(), native=None, frame=None):
    """A reference anchors the entire input section. Unreferenced tables
    additionally need a mapped export and a unique relocated byte sequence.
    """
    pieces = []
    for name, body in obj.sections.items():
        if name == ".text" or name in discarded or not body.size:
            continue
        sec = retail.section(name)
        align = elf.get_section_by_name(name)["sh_addralign"]
        bases = {f.placements[name] for f in results if name in f.placements}
        if frame and name in frame.bases:
            bases.add(frame.bases[name])
        end = 0
        for sym in sorted((s for s in obj.symbols if s.section == name and s.kind != "section"),
                          key=lambda s: s.value):
            if frame and frame.marker(name, sym.name):
                continue
            require(sym.value >= end, f"overlapping symbols in {name}")
            end = sym.value + max(1, sym.size)
            if not sym.local:
                candidates = {a - sym.value for a in retail.addresses_of(sym.name)}
                if len(candidates) == 1:
                    bases.update(candidates)
                require(not candidates or bases & candidates, f"unproven export {sym.name}")
        if not bases and assisted and name in (".sdata", ".data"):
            hint = pointer_table(obj, retail)
            if name in hint:
                bases.add(hint[name])
        if not bases and assisted and name in (".sdata", ".rodata"):
            hint = section_data.paired_strings(obj, retail)
            if name in hint:
                bases.add(hint[name])
        if not bases and assisted and name == ".lit4" and native:
            candidate = single_literal(retail, body, native, discarded)
            if candidate is not None:
                bases.add(candidate)
        require(len(bases) == 1, f"incompatible or missing {name} bases: {sorted(map(hex, bases))}")
        base, = bases
        require(align > 0 and not align & (align-1) and not base % align, f"alignment {name} at {base:#x}")
        require(sec.address <= base < base+body.size <= sec.address+sec.size
                and (sec.data is None) == (body.data is None), f"invalid {name} extent or storage")
        pieces.append(Piece(name, base, body.size, path, name))
    return tuple(pieces)


def overlaps_map(retail, base, length):
    return [s for a, group in retail.at.items() for s in group
            if a < base+length and base < a+max(1, s.size)]


def private_slots(retail, part, symbols, anchors):
    """Dense private words have either a whole-block map or a bounded unused prefix."""
    start, end = part.start, part.start+part.size
    if (part.section != ".sbss" or part.size < 12 or part.size % 4
            or not all(s.local and s.kind == "notype" and not s.size for s in symbols)
            or sorted(s.value for s in symbols) != list(range(0, part.size, 4))):
        return False
    mapped = overlaps_map(retail, start, part.size)
    if len(mapped) != 1 or mapped[0].is_func:
        return False
    item, = mapped
    if item.address == start and item.size == part.size:
        return {start, end-4} <= anchors
    # The only named slot is the last word. Its REL fixes the whole input
    # between two consecutive mapped neighbours with no room for padding.
    tail = next(s for s in symbols if s.value == part.size-4)
    if anchors != {end-4} or item != binary.Symbol(tail.name, end-4, False, 4):
        return False
    sec = retail.section(".sbss")
    return (sec.data is None and sec.address <= start-4 and end+4 <= sec.address+sec.size
            and all(len(items) == 1 and not items[0].is_func and items[0].size == 4 and items[0].address == a
                    for a in (start-4, end) for items in [overlaps_map(retail, a, 4)]))


def imported_object(part, symbols, consumers):
    """Each export must fill its interval and have a separately verified consumer."""
    if not (part.section == ".sdata" and len(symbols) == 1 or part.section == ".data" and len(symbols) > 1):
        return False
    cursor = 0
    for s in sorted(symbols, key=lambda s: s.value):
        if (s.section != part.section or s.kind != "object" or s.local or not s.size or s.value != cursor
                or (s.name, part.start+cursor, s.size) not in consumers):
            return False
        cursor += s.size
    return cursor == part.size


def constant_extent(members):
    cursor = 0
    for offset, size in sorted(members):
        if offset != cursor or size not in (4, 8):
            return None
        cursor += size
    return cursor


def private_constants(obj, name):
    """Only discard a complete local pool with no incoming or outgoing reference."""
    part = obj.sections.get(name)
    if (name not in (".data", ".rodata") or not part or not part.data or len(part.data) != part.size
            or part.relocs or any(r.symbol.section == name for b in obj.sections.values() for r in b.relocs)):
        return False
    members = [s for s in obj.symbols if s.section == name and s.kind != "section"]
    return (all(s.local and s.kind == "object" for s in members)
            and constant_extent((s.value, s.size) for s in members) == part.size)


def unused_types(obj):
    """The whole pool is one GCC 2 class tag. Its type object has no users in this input."""
    pool = obj.sections.get(".rodata")
    if not pool or not pool.data or pool.relocs:
        return []
    tag = re.fullmatch(rb"([1-9][0-9]*)([A-Za-z_]\w*)\0", pool.data)
    if not tag or tag[1] != str(len(tag[2])).encode():
        return []
    name = "__ti"+pool.data[:-1].decode("ascii")
    symbols = [s for s in obj.symbols if s.section == ".rodata" or s.name.startswith("__ti")]
    section_symbol = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    definitions = [s for s in symbols if s.kind == "object"]
    if len(definitions) != 1 or definitions[0] not in [
            compare.ObjSymbol(name, None, 8, n, "object", False) for n in (8, 12)]:
        return []
    for s in symbols:
        if s not in (section_symbol, definitions[0]) and not (
                s.section is None and not s.value and s.kind == "notype" and not s.local
                and s.size in (8, 12) and re.fullmatch(r"__ti[1-9][0-9]*[A-Za-z_]\w*", s.name, re.ASCII)):
            return []
    return [] if any(r.symbol in symbols for b in obj.sections.values() for r in b.relocs) else symbols


def check_no_rtti(standard, variant):
    removed = unused_types(standard)
    require(removed and ".rodata" not in variant.sections and standard.gp0 == variant.gp0
            and standard.sections == {**variant.sections, ".rodata": standard.sections[".rodata"]}
            and Counter(map(astuple, standard.symbols))
            == Counter(map(astuple, variant.symbols)) + Counter(map(astuple, removed)),
            "unexpected change with -fno-rtti")


def unplaced_function(retail, ledger, native, record, result):
    """An unmapped global can only be omitted. It provides no definition or target."""
    name = result.symbol
    spelling = compare.demangle(name)
    names = {name, spelling}
    section_name = ".text."+name
    return (bool(spelling) and spelling != name and record["inline_asm"] is False
            and record["status"] == result.status == "ERROR"
            and record["symbol"] == name and record["address"] is result.address is None
            and record["size"] == result.size > 0
            and result.notes == ["not in the symbol map; pin it with NAME=0xADDRESS"]
            and not any(n in retail.by_name for n in names)
            and not any(e.symbol in names or compare.demangle(e.symbol) in names for e in ledger)
            and [s for s in native.symbols if s.name == name or s.section == section_name and s.kind != "section"]
            == [compare.ObjSymbol(name, section_name, 0, result.size, "func", False)]
            and not any(r.symbol.section == section_name or r.symbol.name == name
                        for body in native.sections.values() for r in body.relocs))


def checked_retained(retail, record, result):
    """A flagged match can identify an existing callback. Its body stays in retained.o."""
    if (record["inline_asm"] is not True or record["status"] != "EXACT" or result.status != "EXACT"
            or (record["symbol"], int(record["address"], 16), record["size"])
            != (result.symbol, result.address, result.size)):
        return None
    fn = retail.function_at.get(result.address)
    if (fn and fn.name == result.symbol and len(retail.at[fn.address]) == 1
            and 0 < result.size <= fn.span and not result.size % 4):
        return Symbol(fn.name, fn.address, result.size, ".text", RETAINED, "STT_FUNC", False)


def single_literal(retail, body, native, discarded):
    """An isolated float absent from live code still needs an exact LWC1 witness."""
    sec = retail.section(".lit4")
    if (body.name != ".lit4" or body.size != 4 or not body.data or len(body.data) != 4
            or body.relocs or native.sections.get(".lit4") != body):
        return None
    offset = sec.data.find(body.data)
    part = Piece(".lit4", sec.address+offset, 4, "", ".lit4")
    if (offset >= 0 and not offset % 4 and offset == sec.data.rfind(body.data)
            and not overlaps_map(retail, part.start, 4)
            and len(retained_literals(retail, part, native, discarded)) == 1):
        return part.start
    return None


def retained_literals(retail, part, obj, discarded, retained_calls=()):
    """Match the offsets loaded in a discarded function to that routine in retail.

    Its code never enters the link. Only an actual retained LWC1 and a local
    R_MIPS_LITERAL for the same pool word can anchor an otherwise unused slot.
    """
    loads = set()
    for name in discarded:
        if not name.startswith(".text."):
            continue
        mapped = retail.by_name.get(name[6:], ())
        if len(mapped) > 1:
            identified = {s.address for s in retained_calls if s.name == name[6:] and s.size}
            mapped = [s for s in mapped if s.address in identified]
        if len(mapped) != 1 or not mapped[0].is_func or retail.at[mapped[0].address] != mapped:
            continue
        fn = retail.function_at[mapped[0].address]
        body = obj.sections[name]
        expected, actual = [], []
        for r in sorted(body.relocs, key=lambda r: r.offset):
            if (r.type == R_MIPS_LITERAL and r.symbol.section == ".lit4"
                    and r.symbol.local and r.symbol.kind == "section"):
                word, = struct.unpack_from("<I", body.data, r.offset)
                if word >> 21 == 0x63c:  # lwc1 ..., disp(gp)
                    expected.append((word >> 16, part.start + obj.gp0 + stage6.signed(word)))
        for pc in range(fn.address, fn.address+fn.span, 4):
            word = retail.word(pc)
            target = retail.gp + stage6.signed(word)
            if word >> 21 == 0x63c and part.start <= target <= part.start+part.size-4 and not target % 4:
                actual.append((pc, word >> 16, target))
        # A DIFFER body may schedule a load earlier or later. Still require
        # the same destinations, registers, order and multiplicity.
        if expected == [(op, addr) for _, op, addr in actual]:
            loads.update((pc, target) for pc, _, target in actual)
    return loads


def literal_load(unit, part, pc, target, word):
    return (isinstance(unit, SectionedUnit) and part in unit.data and part.obj == unit.obj
            and part.section == part.selector == ".lit4" and not target % 4
            and part.start <= target <= part.start+part.size-4 and (pc, target) in unit.literal_loads
            and word >> 21 == 0x63c and binary.GP + stage6.signed(word) == target)


def reference_word(kind, word, section):
    """A direct jump or the address of a function entry, always with a zero addend."""
    if section in POINTER_SECTIONS:
        return kind == R_MIPS_32 and word == 0
    if not section.startswith(".text."):
        return False
    return (kind == R_MIPS_26 and word in (0x08000000, 0x0c000000)
            or kind == R_MIPS_HI16 and word >> 21 == 0x1e0 and not word & 0xffff
            or kind == R_MIPS_LO16 and word >> 26 == 9 and not word & 0xffff)


def sites(obj, imports, base, retail, functions, data=(), *, assisted=False, consumers=(), common=(), text=(),
          retained_calls=(), literal_loads=()):
    """Resolve original REL fields, including pointers outside checker-referenced items."""
    by_name = {s.name: s for s in (*imports, *common, *retained_calls)}
    external = {s.name for s in retained_calls}
    code = {p.selector: p.start for p in text} if text else {".text": base}
    bases = {**code, **{p.selector: p.start for p in data}}
    result, used = [], set()
    for name, start in bases.items():
        body = obj.sections[name]
        if body.data is None:
            require(not body.relocs, f"relocation in {name}")
            continue
        payload = bytearray(body.data)
        seen = set()
        partners = compare._pair_hi_lo(body.relocs)
        for r in body.relocs:
            off, kind, sym = r.offset, r.type, r.symbol
            pc = start + off
            require(off not in seen and not pc % 4 and off+4 <= body.size, f"invalid REL at {pc:#x}")
            seen.add(off)
            if name in code:
                require(kind in (R_MIPS_26, R_MIPS_GPREL16, R_MIPS_LITERAL, R_MIPS_HI16, R_MIPS_LO16)
                        and any(s.address <= pc < s.address+s.size for s in functions), f"invalid REL at {pc:#x}")
            else:
                require(name in POINTER_SECTIONS and kind == R_MIPS_32, f"invalid pointer at {pc:#x}")
            word, = struct.unpack_from("<I", body.data, off)
            final = retail.word(pc)
            if sym.name in external:
                ref = by_name[sym.name]
                require(reference_word(kind, word, name) and (kind == R_MIPS_26 or 0 < ref.size == sym.size)
                        and sym.kind == "func" and not sym.local and not sym.value
                        and sym.section == ".text."+sym.name and sym.section not in code,
                        f"invalid retained call at {pc:#x}")
            if sym.name == "_gp":
                require(assisted and name in code
                        and section_refs.gp_pair(retail, body, start, r, partners, functions),
                        f"invalid linker GP at {pc:#x}")
                origin, section_name = retail.gp, "SHN_ABS"
            elif sym.section is None or sym.name in external:
                require(not sym.local and sym.name in by_name, f"unsupported import at {pc:#x}")
                dest = by_name[sym.name]
                origin, section_name = dest.address, dest.section
                used.add(sym.name)
            else:
                require(sym.section in bases and sym.kind in ("section", "object", "func", "notype"),
                        f"unplaced symbol at {pc:#x}")
                origin, section_name = bases[sym.section] + sym.value, sym.section
            other = 0
            if kind in (R_MIPS_HI16, R_MIPS_LO16):
                require(id(r) in partners and (kind != R_MIPS_HI16 or word >> 21 == 0x1e0),
                        f"invalid HI/LO at {pc:#x}")
                other, = struct.unpack_from("<I", body.data, partners[id(r)].offset)
            addend = compare._decode(kind, word, other, 0, obj.gp0 if sym.local else 0)
            target = (origin + addend) & 0xffffffff
            if sym.section and sym.name not in external:
                require(bases[section_name] <= target < bases[section_name]+obj.sections[section_name].size,
                        f"addend leaves owned {section_name} at {pc:#x}")
            else:
                require(retail.section_of(target) == retail.section_of(origin), f"addend leaves section at {pc:#x}")
                if sym.name.startswith("_vt$"):
                    require(origin <= target < origin + dest.size, f"vtable addend outside extent at {pc:#x}")
            if section_name in code:
                section_name = ".text"
            if section_name == ".text":
                require(target % 4 == 0 and (any(s.address <= target < s.address+s.size for s in functions)
                                            if sym.section and sym.name not in external else target in retail.function_at),
                        f"invalid code pointer at {pc:#x}")
            if kind == R_MIPS_26:
                require(word >> 26 in (2, 3) and section_name == ".text" and target in retail.function_at
                        and (sym.local or not addend), f"invalid jump at {pc:#x}")
                field = target >> 2
            elif kind in (R_MIPS_GPREL16, R_MIPS_LITERAL):
                require(word >> 21 & 31 == 28 and (word >> 26 == 9 or ownership.instruction(word, pc).doesDereference())
                        and (section_name == ".lit4" and sym.local and not target % 4 if kind == R_MIPS_LITERAL
                             else section_name in (".sdata", ".sbss")), f"invalid GP field at {pc:#x}")
                field = stage6.gp_field(origin, word, obj.gp0, local=sym.local)
            else:
                field = (target + 0x8000) >> 16 if kind == R_MIPS_HI16 else target
            mask = compare.FIELD[kind]
            require((word & ~mask | field & mask) == final, f"wrong relocation at {pc:#x}")
            struct.pack_into("<I", payload, off, final)
            result.append((pc, kind, sym.name, target))
        if name not in code or text:
            require(retail.read(start, body.size) == payload, f"unproven {name} bytes or padding at {start:#x}")
    for p in data:
        members = [s for s in obj.symbols if s.section == p.selector and s.kind != "section"]
        anchors = {target for pc, _, _, target in result if p.start <= target < p.start+p.size
                   and any(s.address <= pc < s.address+s.size for s in functions)}
        if p.section == ".lit4":
            require(not p.size % 4 and anchors | {addr for _, addr in literal_loads}
                    == set(range(p.start, p.start+p.size, 4)),
                    f"unanchored literal in {p.obj}")
        elif p.section in (".bss", ".sbss"):
            starts = {p.start+s.value for s in members}
            require(p.start in starts and (starts <= anchors or assisted and private_slots(retail, p, members, anchors)),
                    f"unanchored reservation in {p.obj}")
        elif not anchors:
            blob = retail.read(p.start, p.size)
            stored = retail.section(p.section).data
            require((blob and any(blob) and stored.find(blob) == stored.rfind(blob))
                    or (assisted and (imported_object(p, members, consumers)
                                      or section_data.zero_words(retail, p, members, consumers)
                                      or section_refs.indirect_string(retail, obj, p, data, functions, result))),
                    f"ambiguous unreferenced {p.section} at {p.start:#x}")
    require(used | {s.name for s in common} == by_name.keys(), "unused or missing import")
    for s in common:
        require((s.name, s.address, s.size) in consumers or s.name in used, f"unreferenced COMMON {s.name}")
        require(all(s.address <= dest < s.address+s.size for _, _, n, dest in result if n == s.name),
                f"addend leaves COMMON {s.name}")
    return tuple(result)


def retained_common(retail, name, align, length, data):
    """A retained strong definition resolves the tentative symbol without allocating a common pool."""
    mapped = retail.by_name.get(identifier(name), [])
    bss = retail.section_of(mapped[0].address) if len(mapped) == 1 else None
    require(bss and bss.name in (".bss", ".sbss") and bss.data is None
            and not mapped[0].is_func and 0 < mapped[0].size <= length
            and (bss.name == ".bss" or mapped[0].size == length), f"unproven COMMON extent {name}")
    base = mapped[0].address
    end = base+length
    require(0 < align <= 256 and not align & (align-1) and not base % align
            and bss.address < base < end <= bss.address+bss.size
            and [s for s in overlaps_map(retail, base, length) if not section_refs.linker_gp(retail, s)] == mapped,
            f"unproven COMMON interval {name}")
    if mapped[0].size != length:
        # Only a complete, anchored private BSS piece belonging to this same input
        # can establish the end of an array with a shorter symbol-map entry.
        after = retail.at.get(end, ())
        require(len(after) == 1 and not after[0].is_func and after[0].size > 0
                and any(p.section == p.selector == ".bss" and p.start == end and p.size == after[0].size
                        for p in data), f"missing COMMON successor {name}")
    return Symbol(name, base, length, bss.name, RETAINED, "STT_OBJECT", False)


def overridden_common(retail, name, align, length):
    """Record a request, never its allocation. A one-byte map label only proves a base."""
    mapped = retail.by_name.get(identifier(name), [])
    bss = retail.section(".bss")
    require(len(mapped) == 1 and not mapped[0].is_func and mapped[0].size == 1
            and bss.data is None and bss.address < mapped[0].address < bss.address+bss.size
            and 1 < align <= 256 and not align & (align-1) and not mapped[0].address % align
            and align <= length <= bss.size and not length % align
            and overlaps_map(retail, mapped[0].address, 1) == mapped, f"invalid overridden COMMON {name}")
    return name, mapped[0].address, align, length


def check_overrides(units, retained):
    """A tentative declaration may neither create a definition nor justify a use.

    Other objects must already require exactly the same unsized strong
    retained label through complete text HI/LO pairs. The map and linked
    symbol inventory then verify that Gold allocated no common storage.
    """
    seen = set()
    for u in units:
        if not isinstance(u, CommonUnit):
            continue
        for name, base, _, _ in u.overridden:
            label = Symbol(name, base, 0, ".bss", RETAINED, "STT_OBJECT", False)
            require(name not in seen and label in retained and all(n != name for _, _, n, _ in u.relocations),
                    f"missing independent COMMON override {name}")
            seen.add(name)
            consumers = set()
            for peer in units:
                if peer is u or label not in peer.imports:
                    continue
                fields = {kind for pc, kind, n, addr in peer.relocations
                          if n == name and addr == base and peer.covers(pc)}
                if {R_MIPS_HI16, R_MIPS_LO16} <= fields:
                    consumers.add(peer.source)
            require(len(consumers) >= 2, f"insufficient COMMON consumers {name}")


def common_symbol(retail, name, align, length, path):
    """The pinned reader emits a single common pool before any scripted .bss input."""
    mapped = retail.by_name.get(identifier(name), [])
    bss = retail.section(".bss")
    require(len(mapped) == 1 and not mapped[0].is_func and mapped[0].size == length
            and 0 < length <= bss.size and bss.data is None, f"unproven COMMON extent {name}")
    base = mapped[0].address
    require(0 < align <= 256 and not align & (align-1) and not base % align and not bss.address % 256,
            f"COMMON alignment {name}")
    require(base == bss.address, f"Gold COMMON pool starts at {bss.address:#x}, {name} at {base:#x}")
    require(overlaps_map(retail, base, length) == mapped, f"non-exclusive COMMON {name}")
    return Symbol(name, base, length, ".bss", str(path), "STT_OBJECT", False)


def pointed_export(retail, item, symbols, rels):
    """A unique array ends at a mapped object. An addressed local pointer names its start."""
    if item.section != ".data" or not item.size or overlaps_map(retail, item.address, item.size):
        return False
    blob = retail.read(item.address, item.size)
    data = retail.section(".data").data
    if not blob or not any(blob) or data.find(blob) != data.rfind(blob):
        return False

    def mapped(s):
        return (s.obj == item.obj and s.kind == "STT_OBJECT" and s.size > 0
                and retail.by_name.get(s.name) == [binary.Symbol(s.name, s.address, False, s.size)]
                and overlaps_map(retail, s.address, s.size) == retail.by_name[s.name])

    end = item.address + item.size
    if not any(s.section == ".data" and not s.local and s.address == end and mapped(s) for s in symbols):
        return False
    fields = {(kind, name, dest) for _, kind, name, dest in rels}
    if not all((kind, ".data", end) in fields for kind in (R_MIPS_HI16, R_MIPS_LO16)):
        return False
    return any(s.section == ".sdata" and s.local and s.size == 4 and mapped(s)
               and (R_MIPS_GPREL16, ".sdata", s.address) in fields
               and (s.address, R_MIPS_32, ".data", item.address) in rels
               and retail.word(s.address) == item.address for s in symbols)


def static_member(retail, item, rels, declarations):
    """A raw static member declared by a peer, placed by a section-relative GP load."""
    _, sep, field = item.name.partition("$")
    if (not sep or item.name.startswith("_vt$") or item.section != ".sdata" or item.size != 4 or item.address % 4
            or (item.name, item.size) not in declarations or item.name in retail.by_name):
        return False
    expected = [binary.Symbol(field, item.address, False, 4)]
    offset = item.address - retail.gp
    return (retail.by_name.get(field) == expected and overlaps_map(retail, item.address, 4) == expected
            and -32768 <= offset < 32768
            and any(kind == R_MIPS_GPREL16 and name == item.section and target == item.address
                    and retail.word(pc) & 0xffe0ffff == 0x8f800000 | (offset & 65535)
                    and retail.word(pc) & 0x1f0000 for pc, kind, name, target in rels))


def forwarded_arrays(code, start, relocations):
    """A peer loads the receiver into s0, calls init and tail-calls a second method."""
    fields = {pc: (k, name, addr) for pc, k, name, addr in relocations}
    for pc, (kind, name, addr) in fields.items():
        if kind != R_MIPS_HI16 or fields.get(pc+8) != (R_MIPS_LO16, name, addr):
            continue
        init, tail = fields.get(pc+12), fields.get(pc+32)
        if not (init and tail and init[0] == tail[0] == R_MIPS_26 and start <= pc <= start+len(code)-40):
            continue
        hi, lo = scalars.address_pair(addr, 16)
        if struct.unpack_from("<10I", code, pc-start) == (
                hi, 0xffbf0010, lo, 0x0c000000 | init[2] >> 2, 0x0200202d, 0x0200202d,
                0xdfbf0010, 0xdfb00000, 0x08000000 | tail[2] >> 2, 0x27bd0020):
            yield name, addr, tail[1], tail[2]


def paired_array(retail, item, parts, symbols, rels, callers):
    """A peer passes the array to a method advancing this and a local buffer twice."""
    def bounded(name, start, size):
        mapped = retail.by_name.get(name, ())
        after = retail.at.get(start+size, ())
        return (len(mapped) == 1 and mapped[0].address == start and not mapped[0].is_func
                and 0 < mapped[0].size < size and overlaps_map(retail, start, size) == mapped
                and len(after) == 1 and not after[0].is_func and after[0].size > 0)

    blocks = [p for p in parts if p.obj == item.obj and p.section == ".bss"]
    locals_ = [s for s in symbols if s.obj == item.obj and s.section == ".bss"]
    if (item.section != ".data" or len(blocks) != 1 or len(locals_) != 1
            or not any(p.section == item.section and p.obj == item.obj and p.start <= item.address
                       and item.address+item.size == p.start+p.size for p in parts)
            or not bounded(item.name, item.address, item.size)):
        return False
    buf, local = blocks[0], locals_[0]
    if (not local.local or local.address != buf.start or local.size or not bounded(local.name, buf.start, buf.size)
            or retail.by_name[local.name][0].size*2 != buf.size
            or any(n % 2 or not 0 < n < 65536 for n in (buf.size, item.size))):
        return False
    for fn in symbols:
        pc = fn.address
        if (fn.kind != "STT_FUNC" or fn.local or fn.size < 76 or fn.obj != item.obj
                or (item.name, item.address, item.size, fn.name, pc) not in callers
                or (pc+4, R_MIPS_HI16, ".bss", buf.start) not in rels
                or (pc+24, R_MIPS_LO16, ".bss", buf.start) not in rels):
            continue
        for site, kind, name, target in rels:
            if site != pc+52 or kind != R_MIPS_26 or name != ".text":
                continue
            if ui_fields.sequence(retail, pc, 0x27bdffb0, 0x3c020000 | (buf.start+32768) >> 16,
                                  0xffb30030, 0xffb20020, 0x80982d, 0xffb10010, 0x24520000 | (buf.start & 65535),
                                  0xffb00000, 0x24110001, 0xffbf0040, 0x260802d, 0, 0x200202d,
                                  0x0c000000 | target >> 2, 0x240282d, 0x26520000 | buf.size//2,
                                  0x2631ffff, 0x621fffa, 0x26100000 | item.size//2):
                return True
    return False


def check_section_data(original, native, *, cpp=False):
    """Splitting code may rebase a data pointer, never move or change the underlying data."""
    def members(obj):
        return sorted((s.name, s.section, s.value, s.size, s.kind, s.local) for s in obj.symbols if s.section in names)

    names = DATA.keys() & original.sections.keys()
    omitted = set()
    if cpp and ".rodata" in names and ".rodata" not in native.sections and unused_types(original):
        omitted.add(".rodata")
        names.remove(".rodata")
    require(original.gp0 == native.gp0 and names == DATA.keys() & native.sections.keys()
            and members(original) == members(native), "changed data inventory")
    functions = {s.name: s for s in original.symbols if s.kind == "func"}
    for name in names:
        a, b = original.sections[name], native.sections[name]
        if a == b:
            continue
        require(name in POINTER_SECTIONS and a.size == b.size and a.data is not None and b.data is not None
                and len(a.relocs) == len(b.relocs), f"changed native section {name}")
        # The old assembler uses section symbols, including for switch
        # destinations inside functions. Compare in original .text coordinates.
        normalised = bytearray(b.data)
        for x, y in zip(a.relocs, b.relocs):
            if x == y:
                continue
            src, dest = x.symbol, y.symbol
            require(x.offset == y.offset and not x.offset % 4 and 0 <= x.offset <= a.size-4
                    and x.type == y.type == R_MIPS_32 and src.kind == "section"
                    and src.local and not src.value and not dest.value
                    and src.section == ".text" and dest.section and dest.section.startswith(".text."),
                    f"changed native relocation in {name}")
            fn = functions.get(dest.section[6:])
            offset, = struct.unpack_from("<I", b.data, y.offset)
            require(fn and fn.section == ".text" and not offset % 4 and offset < fn.size
                    and (dest.kind == "section" and dest.local or dest.kind == "func" and not dest.local
                         and dest.name == fn.name and not offset and dest.size == fn.size),
                    f"invalid section pointer in {name}")
            struct.pack_into("<I", normalised, y.offset, fn.value+offset)
        require(a.data == normalised, f"changed native data in {name}")
    return omitted


def function_sections(elf, obj, row, entries, path, retail):
    """Bind every named code section to its original function, including discarded ones."""
    source = row["source"]
    expected = {f["symbol"]: f["size"] for f in row["functions"]}
    keep = {e.symbol: e for e in entries}
    original = {s.name: s for s in obj.symbols if s.kind == "func"}
    _, text = section(elf, ".text")
    _, table = section(elf, ".symtab")
    require(keep and len(keep) == len(entries) and len(expected) == len(row["functions"]) and expected == {
        n: s.size for n, s in original.items()} and text["sh_size"] == 0,
        f"{source}: incomplete function inventory")
    parts, dropped, seen = {}, {}, set()
    for s in table.iter_symbols():
        if s["st_info"]["type"] != "STT_FUNC":
            continue
        key = constructors.function_key(s.name) if source.endswith(".cc") else None
        if key:
            require(s.name in keep and key[1] in original and original[key[1]].value == 0
                    and not original[key[1]].local, "invalid constructor key")
        else:
            identifier(s.name)
        name, index = s.name, s["st_shndx"]
        require(name in original and name not in seen and isinstance(index, int) and 0 < index < elf.num_sections(),
                f"unexpected split function {name}")
        sec = elf.get_section(index)
        require(sec.name == ".text."+name and sec["sh_addralign"] == 8 and not s["st_value"]
                and 0 < sec["sh_size"] == expected[name] == s["st_size"] and not s["st_size"] % 4,
                f"wrong section or extent for {name}")
        seen.add(name)
        # A mapped entry can double as the previous routine's delay slot.
        # Leave it with that routine, even when it is EXACT on its own.
        entry = keep.get(name)
        previous = entry.address-4 if entry else None
        if (entry and previous >= retail.section(".text").address
                and ownership.instruction(retail.word(previous), previous).hasDelaySlot()):
            del keep[name]
        if name in keep:
            require(original[name].local == (s["st_info"]["bind"] == "STB_LOCAL"), f"changed binding {name}")
            parts[index] = Piece(".text", keep[name].address, keep[name].size, str(path), sec.name)
        else:
            dropped[sec.name] = sec["sh_size"]
    require(seen == expected.keys() and parts and len(parts) == len(keep), "missing function section")
    return parts, dropped


def provider(row, pin, ledger, retail, image=None, phase=None, *, allow_unused=True, assisted=False, native=None,
             bind_common=False):
    source, path = row["source"], Path(row["object"])
    require(path.is_file() and gold.unredirected(path), f"missing or redirected provider: {path}")
    cpp = source.endswith(".cc")
    require((cpp or source.endswith(".c")) and path.name == Path(source).stem + ".o", "checker path")
    data = mixed.pin(path, pin)
    checker = path
    if native:
        path, pin = native
        require(path.name == checker.name and gold.unredirected(path) and path.is_file() and path != checker,
                "invalid native object")
        data = mixed.pin(path, pin)
    abi = elf_symbols.diagnose(data)
    require(abi["e_flags"] in ("0x20924000", "0x20924001") and not abi["nonlocals_before_sh_info"], "invalid input ABI")
    elf = ELFFile(io.BytesIO(data))
    entries = [e for e in ledger if e.source == source]
    expected = sorted((e.symbol, e.address, e.size) for e in entries)
    proven = [f for f in row["functions"] if f["status"] == "EXACT" and f["inline_asm"] is False]
    sectioned = native and not section(elf, ".text")[1]["sh_size"]
    require((sectioned or len(proven) == len(row["functions"]))
            and sorted((f["symbol"], int(f["address"], 16), f["size"]) for f in proven) == expected,
            f"{source}: checker or ledger disagreement")
    word = source == stage6.CASES["ht_gblpara"][0]
    named, discarded, callbacks = {}, {}, {}
    absent = []
    allowed = ALLOCATED.copy()
    if native:
        require(not word, "data-only provider")
        original = compare.read_object(checker)
        if sectioned:
            named, discarded = function_sections(elf, original, row, entries, path, retail)
            for name in [*(p.selector for p in named.values()), *discarded]:
                allowed[name] = ownership.SECTIONS[".text"]
                allowed[".rel"+name] = ALLOCATED[".rel.text"]
        else:
            require(cpp and assisted and bind_common, "unexpected whole-text variant")
        if assisted and cpp:
            for s in original.symbols:
                if s.section == ".data" and s.kind == "object" and s.local and s.size == 8:
                    allowed[".data."+s.name] = DATA[".data"]
    _, gp0 = ownership.inventory(elf, len(data), compiled=None if word else allowed, data_word=word)
    require(gp0 == 0 or (not word and gp0 == 0x4000), "unexpected gp0")
    frame = held = None
    data_pieces = ()
    idx, text = section(elf, ".text")
    si, table = section(elf, ".symtab")
    referenced = set()
    if word:
        measured = stage6.measure_word(data, image, phase, ledger,
                                       [s for group in retail.by_name.values() for s in group], source)
        item = measured["owned"]
        base, size, name = int(item["address"], 16), item["size"], item["section"]
    else:
        if sectioned:
            base = min(p.start for p in named.values())
            size, name = sum(p.size for p in named.values()), ".text"
        else:
            base = ownership.text_base(elf, entries, source)
            size, name = text["sh_size"], ".text"
            require(text["sh_addralign"] == 8 and base % 8 == 0, "unaligned text base")
        for sec in elf.iter_sections():
            if sec["sh_type"] == "SHT_REL":
                target = sec.name[4:]
                require(sec["sh_info"] == elf.get_section_index(target) and sec["sh_link"] == si
                        and sec["sh_entsize"] == 8 and sec["sh_size"] and not sec["sh_size"] % 8,
                        f"invalid REL header {sec.name}")
                limit = elf.get_section(sec["sh_info"])["sh_size"]
                for off, info in struct.iter_unpack("<II", sec.data()):
                    require(not off % 4 and off+4 <= limit and 0 < info >> 8 < table.num_symbols(),
                            f"invalid REL entry in {sec.name}")
                    if target not in discarded:
                        referenced.add(info >> 8)
        obj = compare.read_object(path)
        omitted = set()
        if native:
            if assisted:
                held = frame_data.retained(original, retail, base, native=obj)
            split = {n for n in obj.sections if n.startswith(".data.")}
            require(split == ({n for n, _, _ in held.members} if held else set()), "unproved split data")
            omitted = check_section_data(original, held.joined(obj) if held else obj, cpp=cpp)
            if not sectioned:
                if held:
                    require(held.members and not omitted, "unexpected whole-text frame")
                else:
                    check_no_rtti(original, obj)
        else:
            original = obj
        results = compare.check_object(original, retail)
        if sectioned:
            kept = {e.symbol for e in entries}
            reports = {f["symbol"]: f for f in row["functions"]}
            callbacks = {f.symbol: checked_retained(retail, reports[f.symbol], f)
                         for f in results if f.symbol not in kept}
            if cpp and assisted:
                absent = [f.symbol for f in results if f.symbol not in kept
                          and unplaced_function(retail, ledger, obj, reports[f.symbol], f)]
            results = [f for f in results if f.symbol in kept]
        if native or assisted and bind_common:
            # The compiler can reserve an unused file-local word with no placement evidence.
            sbss = obj.sections.get(".sbss")
            scratch = [s for s in obj.symbols if s.section == ".sbss" and s.kind != "section"]
            if (sbss and sbss.size == 4 and not sbss.relocs and len(scratch) == 1
                    and scratch[0].local and scratch[0].kind == "notype" and not scratch[0].value
                    and not scratch[0].size and scratch[0].name not in retail.by_name
                    and not any(r.symbol.section == ".sbss" for b in obj.sections.values() for r in b.relocs)):
                discarded[".sbss"] = sbss.size
            for section_name in (".data", ".rodata"):
                if private_constants(obj, section_name) and original.sections.get(section_name) == obj.sections[section_name]:
                    discarded[section_name] = obj.sections[section_name].size
        require(all(f.status == "EXACT" for f in results) and
                sorted((f.symbol, f.address, f.size) for f in results) == expected, f"retail mismatch: {source}")
        if assisted and not native:
            frame = frame_data.prove(original, retail, base, allow_boundary=cpp and bind_common)
            if isinstance(frame, frame_data.Retained):
                held, frame = frame, None
        if held:
            require(not discarded and not omitted, "incomplete frame contributor")
            discarded[".data"] = held.size
        require(frame or frame_data.TABLE not in obj.sections, "unproven exception table")
        data_pieces = data_layout(elf, original, results, retail, str(path), assisted=assisted, frame=frame,
                                  discarded=discarded.keys() | omitted, native=obj if native else None)
        if held:
            for selector, addr, length in held.members:
                require(elf.get_section_by_name(selector)["sh_addralign"] == 8, "descriptor alignment")
                data_pieces += (Piece(".data", addr, length, str(path), selector),)
        require(not gp0 or any(p.section in (".lit4", ".sdata", ".sbss") for p in data_pieces),
                "gp0 without small data")
    data_indices = {elf.get_section_index(p.selector): p for p in data_pieces}
    symbols, imports, markers = [], [], []
    retained_calls, retained_labels, private_data = [], [], []
    vector_loads = []
    unmapped, resized = [], []
    common, tentative, unplaced, overridden = [], [], [], []
    # Names of counted initialisers are provisional until the whole proof succeeds.
    ctor = cpp and assisted and any(constructors.initialiser(e.symbol) for e in entries)
    unused, globals_seen = [], set()
    for i, sym in enumerate(table.iter_symbols()):
        sh, info, n = sym["st_shndx"], sym["st_info"], sym.name
        local, kind = info["bind"] == "STB_LOCAL", info["type"]
        value, length = sym["st_value"], sym["st_size"]
        require(sh != 0xff03, f"forbidden SCOMMON for {n}")
        require(sh != "SHN_ABS" and (sh != "SHN_COMMON" or assisted and not word and not cpp)
                and (not isinstance(sh, int) or sh < 0xff00),
                f"forbidden section {sh} for {n}")
        dropped = isinstance(sh, int) and elf.get_section(sh).name in discarded
        weak = info["bind"] == "STB_WEAK"
        require((info["bind"] in ("STB_GLOBAL", "STB_LOCAL") or weak and dropped and kind == "STT_FUNC")
                and sym["st_other"]["visibility"] == "STV_DEFAULT",
                f"invalid binding {info['bind']} for {n}")
        if not local:
            require(n not in globals_seen, f"duplicate global {n}")
            globals_seen.add(n)
        if i == 0 or kind == "STT_SECTION":
            require(local and not n and not value and not length and
                    ((not i and kind == "STT_NOTYPE" and sh == "SHN_UNDEF")
                     or (i and isinstance(sh, int) and 0 < sh < elf.num_sections())), "invalid null or section")
        elif sh == "SHN_COMMON":
            require(not local and kind == "STT_OBJECT", f"invalid COMMON {n}")
            if not bind_common or retail.addresses_of(n) == [retail.section(".bss").address]:
                require(not common and not any(p.section == ".bss" for p in data_pieces),
                        f"unsupported COMMON pool {n}")
                common.append(common_symbol(retail, n, value, length, path))
                symbols.extend(common)
            elif assisted and not native and i not in referenced and n not in retail.by_name:
                unplaced.append((n, value, length))
            elif (assisted and not native and i not in referenced and length > 1
                  and len(retail.by_name[n]) == 1 and retail.by_name[n][0].size == 1):
                overridden.append(overridden_common(retail, n, value, length))
            else:
                tentative.append(retained_common(retail, n, value, length, data_pieces))
        elif sh == "SHN_UNDEF":
            require(not local and not word and not value and kind == "STT_NOTYPE", f"invalid import {n}")
            if bind_common and assisted and n == "_gp" and i in referenced:
                require(not length, "sized linker GP")
            elif allow_unused and i not in referenced:
                unused.append((identifier(n), length))
            elif ctor and constructors.vtable(n):
                imports.append(_binding(retail, n, length, ledger, False))
            else:
                imports.append(binding(retail, n, length, cpp_ledger=ledger if cpp else None, quoted=assisted))
        elif sectioned and sh in named:
            p = named[sh]
            require(kind == "STT_FUNC", f"unexpected text definition {n}")
            symbols.append(Symbol(n, p.start, length, ".text", str(path), kind, local))
        elif dropped:
            if held and elf.get_section(sh).name == ".data":
                require(i not in referenced and not value and not length and
                        ((local and kind == "STT_NOTYPE" and n == "__FRAME_BEGIN__")
                         or (not local and kind == "STT_OBJECT" and n == held.name)), "live frame alias")
                continue
            if elf.get_section(sh).name in (".data", ".rodata"):
                require(local and kind == "STT_OBJECT" and i not in referenced, f"live discarded data {n}")
                private_data.append((elf.get_section(sh).name, n, value, length))
                continue
            if local and kind == "STT_NOTYPE":
                require(i not in referenced and not length and value < elf.get_section(sh)["sh_size"],
                        f"invalid discarded label {n}")
                continue
            require(kind == "STT_FUNC" and weak == (i in referenced), f"live discarded function {n}")
            if n in absent:
                require(not local and not weak and not value and length == discarded[".text."+n],
                        "unproven omitted definition")
            elif not local:
                dest = callbacks.get(n) or binding(retail, n, 0, cpp_ledger=ledger if cpp else None)
                require(dest.kind == "STT_FUNC" and dest.size in (0, length), f"invalid retained function {n}")
                (retained_calls if weak else retained_labels).append(dest)
        elif sh in data_indices:
            p = data_indices[sh]
            if frame and frame.marker(p.section, n):
                require(not length and value < p.size and ((not local and kind == "STT_OBJECT" and n == frame.name)
                        or (local and kind == "STT_NOTYPE" and n != frame.name)), "invalid frame alias")
                marker = Symbol(n, p.start + value, 0, p.section, str(path), kind, local)
                symbols.append(marker if local else _FrameSymbol(**vars(marker), slot=frame.slot))
                continue
            anchored = (assisted and local and p.section == ".data" and not length
                        and any((p.section, value) in f.variables for f in results))
            prefix = (sectioned and assisted and kind == "STT_NOTYPE" and local and not value and not length
                      and p.section == ".data" and section_data.vector_prefix(retail, p, obj, discarded, n, named.values()))
            if prefix:
                vector_loads.append((prefix, p.start))
            require(kind == "STT_OBJECT" and (length or anchored) or prefix or
                    (kind == "STT_NOTYPE" and local and not length and p.section in (".bss", ".sbss")),
                    f"invalid data definition {n}")
            require(value + max(1, length) <= p.size, f"data symbol extent {n}")
            if local:
                require(re.fullmatch(r"[A-Za-z_][.\w]*", n, re.ASCII), f"invalid local {n}")
            else:
                identifier(n)
                if cpp and assisted and n not in retail.by_name and not any(e.symbol == n for e in ledger):
                    unmapped.append(n)
                elif cpp:
                    mapped = cpp_symbol(retail, n, ledger)
                    require(not mapped.is_func and mapped.address == p.start + value, f"unproven data export {n}")
                    if mapped.size and mapped.size != length:
                        require(assisted, f"unproven data export {n}")
                        resized.append(n)
            symbols.append(Symbol(n, p.start + value, length, p.section, str(path), kind, local))
        elif kind == "STT_NOTYPE":
            require(local and sh == idx and not value and not length, f"invalid marker {n}")
            markers.append(n)
            symbols.append(Symbol(n, mixed.BASE if word or sectioned else base, 0, ".text", str(path), kind, True))
        else:
            require((word and kind == "STT_OBJECT" and sh == item["input_section"]) or
                    (not word and kind == "STT_FUNC" and sh == idx), f"unexpected definition {n}")
            if not (ctor and constructors.initialiser(n)):
                identifier(n)
            symbols.append(Symbol(n, base + value, length, name, str(path), kind, local))
    gcc, c, cxx = compare.COMPILER_MARKERS
    require(tuple(markers) == (gcc, cxx if cpp else c), "compiler markers")
    internal = tail = 0
    relocations = ()
    if not word:
        functions = sorted((s for s in symbols if s.kind == "STT_FUNC"), key=lambda s: s.address)
        cursor = base
        body = text.data()
        for s in functions:
            mapped = retail.function_at.get(s.address)
            expected_name = s.name
            if cpp:
                expected_name = _cpp_mapping(retail, s.name, ledger, definition=s.address,
                                             local_source=source if s.local else None).name
            require(mapped and mapped.name == expected_name and len(retail.at[s.address]) == 1 and s.size > 0
                    and not s.size % 4 and (sectioned or s.address == (cursor+7) & ~7), f"function placement {s.name}")
            if sectioned:
                continue
            gap = s.address - cursor
            require(not any(body[cursor-base:s.address-base]) and retail.read(cursor, gap) == bytes(gap),
                    "internal padding")
            internal += gap
            cursor = s.address + s.size
            tail = mapped.span - s.size
        require(sectioned or cursor == base + size and 0 <= tail < 8 and retail.read(cursor, tail) == bytes(tail),
                "text extent or terminal padding")
        parts = tuple(sorted(named.values(), key=lambda p: p.start))
        loads = tuple(sorted(pair for p in data_pieces if sectioned and p.section == ".lit4"
                             for pair in retained_literals(retail, p, obj, discarded, retained_calls)))
        relocations = sites(obj, imports, base, retail, functions, data_pieces, assisted=assisted,
                            consumers=row.get("consumers", ()), common=common+tentative, text=parts,
                            retained_calls=retained_calls, literal_loads=loads)
        for sym in symbols:
            if not sym.local and sym.name in unmapped:
                require(pointed_export(retail, sym, symbols, relocations)
                        or static_member(retail, sym, relocations, row.get("declarations", ())),
                        f"unproven data export {sym.name}")
            if not sym.local and sym.name in resized:
                require(paired_array(retail, sym, data_pieces, symbols, relocations, row.get("callers", ()))
                        or (sectioned and elf.get_section_by_name(sym.section)["sh_addralign"] == 16
                            and section_data.vector_extent(retail, sym, data_pieces, functions, relocations)),
                        f"unproven data extent {sym.name}")
        for s in tentative:
            if retail.by_name[s.name][0].size != s.size:
                require(any(p.start == s.address+s.size and private_block(retail, p, symbols, relocations)
                            for p in data_pieces), f"unanchored COMMON boundary {s.name}")
        if unplaced:
            imports.append(section_data.common_gap(retail, unplaced, tentative, data_pieces, symbols,
                                                   relocations, row.get("consumers", ())))
        imports.extend(tentative)
        data_pieces += tuple(Piece(".bss", s.address, s.size, s.obj, "COMMON") for s in common)
    if sectioned:
        unit = SectionedUnit(source, str(path), pin, name, base, size, 0, 0, tuple(symbols),
                             tuple(imports + retained_calls + retained_labels), relocations, data_pieces, gp0,
                             tuple(unused), text_sections=parts, discarded=tuple(sorted(discarded.items())),
                             literal_loads=loads, private_data=tuple(private_data), unmapped_functions=tuple(absent),
                             vector_loads=tuple(vector_loads), retained_frame=held)
        if ctor:
            unit = checked_handlers(retail, unit)
        unit.validate()
        return unit
    fields = (source, str(path), pin, name, base, size, internal, tail, tuple(symbols), tuple(imports),
              relocations, data_pieces, gp0, tuple(unused))
    if native:
        unit = AuxiliaryUnit(*fields, discarded=tuple(sorted(discarded.items())), retained_frame=held,
                             profile="-fdata-sections" if held else "-fno-rtti")
        unit.validate()
    elif discarded:
        require(not overridden, "mixed COMMON and discarded data")
        unit = FilteredUnit(*fields, discarded=tuple(sorted(discarded.items())),
                            private_data=tuple(private_data), retained_frame=held)
        unit.validate()
    else:
        unit = CommonUnit(*fields, overridden=tuple(overridden)) if overridden else Unit(*fields)
    return checked_handlers(retail, unit) if ctor else unit


class _HandlerSymbol(Symbol):
    """Only the verified constructor and its read-only imports may carry these names."""


def checked_handlers(retail, unit):
    constructors.verify(retail, unit)

    def mark(items, predicate):
        return tuple(_HandlerSymbol(**vars(s)) if predicate(s.name) else s for s in items)

    return replace(unit, symbols=mark(unit.symbols, constructors.initialiser),
                   imports=mark(unit.imports, constructors.vtable))


def hilo(code, targets, *, retail=None):
    """Follow each relevant LUI to signed lows and ORI. A branch may skip
    a register kill. Reject indirect paths and copies reaching owned data.
    """
    uppers = {t >> 16 for t in targets} | {(t + 0x8000) >> 16 for t in targets}
    if not uppers:
        return
    end = mixed.BASE + len(code)
    starts, after, likely, calls = [], {}, set(), set()
    kills, unwinds = set(), set()
    if retail:
        text = retail.section(".text")
        require(text.address == mixed.BASE and text.data == code and text.size == len(code), "HI/LO image")
    for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
        pc = mixed.BASE + 4*i
        if word >> 21 == 0x1e0 and word & 65535 in uppers and word >> 16 & 31:
            starts.append((pc, word >> 16 & 31, (word & 65535) << 16))
        ins = ownership.instruction(word, pc)
        if ins.hasDelaySlot():
            # Edges leave the delay instruction. Calls resume at the return
            # site. Indirect jump destinations are outside this static proof.
            paths = []
            if ins.doesLink():
                calls.add(pc+4)
                if retail and hilo_proof.overwrites_v0(retail, word):
                    kills.add(pc+4)
            if ins.doesLink() or ins.isBranch() and not ins.isUnconditionalBranch():
                if ins.isBranchLikely():
                    likely.add(pc)
                else:
                    paths.append(pc+8)
            if not ins.doesLink() and (ins.isBranch() or ins.isJumpWithAddress()):
                paths.append(ins.getBranchVramGeneric())
            after[pc+4] = paths
    if retail:
        # Check each direct callee once. A separate entry into the delay
        # slot bypasses the call and still falls through to its successor.
        redirects = {pc for pc in retail.function_at if hilo_proof.redirects_return(retail, pc)}
        unwinds = {slot for slot in calls if retail.word(slot-4) >> 26 == 3
                   and (retail.word(slot-4) & 0x3ffffff) << 2 in redirects}
    if kills or unwinds:
        entries = set(retail.function_at)
        entries.update(dest for paths in after.values() for dest in paths)
        kills.difference_update(entries)
        for slot in unwinds - entries:
            after[slot] = []
    for high, register, value in starts:
        # A LUI in an ordinary branch slot still dominates the direct
        # fallthrough, but a call may clobber that register before returning.
        if register == 2 and high in kills:
            continue
        pending = [(pc, register, pc != high+4 or high in calls) for pc in after.get(high, (high+4,))]
        seen = set()
        while pending:
            pc, reg, indirect = state = pending.pop()
            if state in seen or not mixed.BASE <= pc < end:
                continue
            seen.add(state)
            word, = struct.unpack_from("<I", code, pc-mixed.BASE)
            ins = ownership.instruction(word, pc)
            op, rs, rt, rd = word >> 26, word >> 21 & 31, word >> 16 & 31, word >> 11 & 31
            if rs == reg and (op in (8, 9, 13, 24, 25) or ins.doesDereference()):
                low = word & 65535 if op == 13 else stage6.signed(word)
                yield high, pc, value + low, indirect
            if pc in likely:
                pending.append((pc+8, reg, True))
            next_pcs = after.get(pc, (pc+4,))
            # Calls take effect after their delay slot. A saved copy in
            # that slot survives even if the original register does not.
            if not (reg == 2 and pc in kills or hilo_proof.writes(ins, word, reg)):
                pending.extend((n, reg, indirect or pc in after) for n in next_pcs)
            # Copies do not prove direct pairs. Track their uses to reject
            # ambiguous references instead of preserving linked immediates.
            copy, fn = 0, word & 63
            if op == 0 and fn in (10, 11) and reg in (rd, rs):  # movz, movn
                copy = rd
            elif op == 0 and fn in (32, 33, 37, 38, 44, 45) and {rs, rt} == {reg, 0}:
                copy = rd
            elif op == 0 and fn in (0, 2, 3, 56, 58, 59) and not word >> 6 & 31 and rt == reg:
                copy = rd
            elif op in (8, 9, 13, 24, 25) and rs == reg and not word & 65535:
                copy = rt
            if copy and not (copy == 2 and pc in kills):
                pending.extend((n, copy, True) for n in next_pcs)


def transfers(code, phase, units):
    """Check transfers against the unsplit BFD input. Only retained callers
    need new RELs. Compiled callers must already refer to the right object.
    """
    owners = {pc: u.obj for u in units for pc in u.text_words()}
    entries = {s.address: s for u in units for s in u.symbols if s.kind == "STT_FUNC"}
    calls = {pc: name for u in units for pc, kind, name, _ in u.relocations if kind == R_MIPS_26}
    elf = ELFFile(io.BytesIO(phase))
    idx, part = section(elf, ".part.text")
    si, table = section(elf, ".symtab")
    _, rel = section(elf, ".rel.part.text")
    require(rel["sh_info"] == idx and rel["sh_link"] == si and part["sh_size"] == len(code),
            "invalid 3A text control")
    data = part.data()
    jumps = {}
    for r in rel.iter_relocations():
        if r["r_info_type"] == R_MIPS_26:
            pc = mixed.BASE + r["r_offset"]
            require(pc not in jumps, "duplicate 3A jump")
            jumps[pc] = r["r_info_sym"]
    text_symbols = {i for i, s in enumerate(table.iter_symbols()) if s["st_shndx"] == idx and
                    s["st_info"]["type"] == "STT_SECTION" and not s["st_value"]}
    redirects, edges = {}, []
    for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
        pc = mixed.BASE + 4*i
        if rebuild.MASK <= pc < rebuild.MASK + 16:
            require(pc not in owners, "mask inside provider")
            continue
        ins = ownership.instruction(word, pc)
        if not ins.hasDelaySlot():
            continue
        jump = word >> 26 in (2, 3)
        target = ins.getBranchVramGeneric() if jump or ins.isBranch() else None
        if jump:
            old, = struct.unpack_from("<I", data, 4*i)
            require(jumps.pop(pc, None) in text_symbols and word >> 26 == old >> 26
                    and target == mixed.BASE + ((old & 0x3ffffff) << 2), f"3A jump at {pc:#x}")
        dest = entries.get(target)
        if pc in owners and jump:
            require(pc in calls, f"unrelocated provider jump at {pc:#x}")
        if target in owners and owners.get(pc) != owners[target]:
            require(jump and dest and not dest.local, f"ambiguous external transfer at {pc:#x}")
            if pc in owners:
                require(calls.get(pc) == dest.name, f"wrong inter-object call at {pc:#x}")
            else:
                redirects[pc] = dest.name
        require(4*i+8 <= len(code) and owners.get(pc) == owners.get(pc+4), f"split delay at {pc:#x}")
        slot, = struct.unpack_from("<I", code, 4*i+4)
        edges.append((hex(pc), ins.getOpcodeName(), hex(target) if target else "-",
                      dest.name if dest else ".text", f"{word:08x}", f"{slot:08x}"))
    require(not jumps, "extra 3A jumps")
    for u in units:
        if u.section == ".sdata":
            for edge in stage6.word_sites(code, u.start):
                pc = int(edge[0], 16)
                if pc not in owners:
                    redirects[pc] = edge[3]
                edges.append(edge)
    return redirects, sorted(edges, key=lambda e: int(e[0], 16))


def private_array(proof, part, target, units):
    """Prove an unmapped local allocation by its listing and two adjacent address loads."""
    owners = [u for u in units if part in u.data and u.obj == part.obj]
    if part.section != ".bss" or part.selector != ".bss" or len(owners) != 1:
        return None
    unit, = owners
    retail = proof.retail
    symbols = [s for s in unit.symbols if s.section == part.section]
    fields = {pc: (k, name, addr) for pc, k, name, addr in unit.relocations}
    for pc, kind, name, base in unit.relocations:
        if (kind != R_MIPS_HI16 or name != part.section or not part.start <= base < target
                or fields.get(pc+4) != (R_MIPS_LO16, name, base) or pc+8 not in fields):
            continue
        # The compiler materialises both pointers in distinct callee-saved registers.
        end = fields[pc+8][2]
        if (not target < end < part.start+part.size or (base | end) % 16
                or fields[pc+8] != (R_MIPS_HI16, name, end) or fields.get(pc+12) != (R_MIPS_LO16, name, end)
                or not ui_fields.sequence(retail, pc, scalars.address_pair(base, 2)[0], 0x24520000 | base & 65535,
                                          scalars.address_pair(end, 2)[0], 0x24540000 | end & 65535)
                or overlaps_map(retail, base, end-base)):
            continue
        pair = sorted((s for s in symbols if base <= s.address <= end), key=lambda s: s.address)
        if ([s.address for s in pair] != [base, end]
                or any(not s.local or s.obj != part.obj or s.kind != "STT_NOTYPE" or s.size for s in pair)):
            continue
        found = proof.exact(pc, pc+12)
        if not found:
            continue
        entry, obj, _, _ = found
        if (entry.source != unit.source or not any(s.kind == "STT_FUNC" and s.name == entry.symbol
                and s.address == entry.address and s.size == entry.size and s.obj == unit.obj for s in unit.symbols)
                or name not in obj.sections or obj.sections[name].size != part.size
                or any(compare.ObjSymbol(s.name, name, s.address-part.start, 0, "notype", True) not in obj.symbols
                       for s in pair)):
            continue
        declaration = (b"\t.section\t.bss\n%s:\n\t.align\t4\n\t.space\t%d\n\t.previous\n\t.section\t.bss\n%s:\n"
                       % (pair[0].name.encode(), end-base, pair[1].name.encode()))
        if proof.listing(entry).count(declaration) == 1:
            return base, end, pc
    # For a complete checker object the two loads can be in distinct functions.
    if isinstance(proof, hilo_proof.Callers) and proof.rows.get(unit.source, {}).get("object") == unit.obj:
        entry = proof.entries.get(unit.start)
        if entry and entry.source == unit.source:
            return section_refs.reservation(retail, unit, part, target, proof.listing(entry))
    return None


def private_bss(retail, part, target, definitions):
    """Require a strict interior address in one named private allocation."""
    if part.section != ".bss":
        return False
    matches = overlaps_map(retail, target, 1)
    if len(matches) != 1:
        return False
    item = matches[0]
    members = [s for s in definitions if s.section == ".bss"
               and s.address < item.address+item.size and item.address < s.address+max(1, s.size)]
    return (not item.is_func and part.start <= item.address < target < item.address+item.size <= part.start+part.size
            and overlaps_map(retail, item.address, item.size) == matches and len(members) == 1
            and members[0].local and members[0].obj == part.obj and members[0].name == item.name
            and members[0].address == item.address and members[0].size in (0, item.size))


def loaded_float(retail, part, slot, units):
    """Match one named .lit4 float to its bytes and an owning LWC1 REL."""
    names = overlaps_map(retail, slot, 4)
    if len(names) != 1:
        return False
    item, = names
    if (item.is_func or item.address != slot or item.size != 4 or not re.fullmatch(r"-?[0-9]{1,9}\.[0-9]{1,9}f", item.name)
            or retail.read(slot, 4) != struct.pack("<f", float(item.name[:-1]))
            or not -32768 <= slot-binary.GP < 32768):
        return False
    return any(u.obj == part.obj and part in u.data and u.covers(pc)
               and (kind, name, dest) == (R_MIPS_LITERAL, ".lit4", slot)
               and retail.word(pc) & 0xffe0ffff == 0xc7800000 | (slot-binary.GP) & 65535
               for u in units for pc, kind, name, dest in u.relocations)


def field_map(retail, pc, kind):
    """A mapped field must belong to its sole typed container."""
    items = overlaps_map(retail, pc, 4)
    if not items:
        return kind not in ("point places", "RTTI name")
    if len(items) != 1 or items[0].is_func:
        return False
    item, = items
    if kind == "RTTI name":
        return item.address < pc and item.address+item.size == pc+4
    size = {"point places": 28, "light channels": 40}.get(kind)
    return item.address == pc-24 and item.size == size


def export_literal(proof, pc, section, target, owned, compiled, dest, numeric):
    """A numeric field stays literal even if its bits land inside an exported array."""
    if (not proof or dest.local or dest.section != ".data" or dest.obj != owned[target].obj
            or dest.kind != "STT_OBJECT" or not dest.address < target < dest.address+dest.size
            or proof.retail.word(pc) != target):
        return None
    kind = numeric.get(pc)
    if kind == "draw positions" and section == ".sdata":
        require(overlaps_map(proof.retail, dest.address, dest.size)
                == [binary.Symbol(dest.name, dest.address, False, dest.size)], "ambiguous draw target")
        return pc, target, kind, dest.name, dest.address, dest.size
    if kind in ("font dimensions and codes", "VIF MPG", "2/pi"):
        require(field_map(proof.retail, pc, kind), f"conflicting scalar map at {pc:#x}")
        return pc, target, kind, dest.name, dest.address, dest.size
    if section == ".rodata":
        witness = retained_fields.dma_format(proof.retail, pc) or retained_fields.digit_pair(proof, pc, owned)
    elif section == ".data":
        witness = scalars.retained_literal(proof, pc, section, owned, compiled)
    else:
        return None
    if witness:
        require(field_map(proof.retail, pc, witness[0]), f"conflicting scalar map at {pc:#x}")
        return pc, target, *witness
    return None


def literal_proof(proof, pc, section, target, owned, compiled, definitions, *, provider=None, units=(),
                  numeric=None):
    part = owned[target]
    if (proof and not provider and section == ".data" and part.section == ".bss"
            and proof.retail.word(pc) == target):
        bounds = private_array(proof, part, target, units)
        if bounds:
            if (numeric and numeric.get(pc) == "font dimensions and codes" and target % 4
                    and field_map(proof.retail, pc, numeric[pc])):
                return pc, target, numeric[pc], *bounds
            places = retained_fields.place_pair(proof.retail, pc, [r for u in units for r in u.relocations])
            if places and target >> 16 == target & 65535 and field_map(proof.retail, pc, places[0]):
                return pc, target, *places
    # A retained pair of s16 glyphs may encode a byte inside a private
    # string pool. Reuse the renderer proof and require a relocated owner.
    if (proof and not provider and section == ".data" and part.section == part.selector == ".rodata"
            and numeric and numeric.get(pc) == "font dimensions and codes"
            and proof.retail.word(pc) == target and not overlaps_map(proof.retail, pc, 4)):
        for unit in units:
            if unit.obj != part.obj or part not in unit.data:
                continue
            for site, kind, name, addr in unit.relocations:
                if (kind == R_MIPS_HI16 and name == part.section and addr == part.start
                        and unit.covers(site, 8)
                        and (site+4, R_MIPS_LO16, name, addr) in unit.relocations):
                    return pc, target, numeric[pc], part.section, part.start, part.size
    if (proof and not provider and section == ".rodata" and part.section == part.selector == ".lit4"
            and target % 4 and not (part.start | part.size) % 4):
        retail = proof.retail
        limbs = scalars.reduction_limbs(retail)
        slot = target & ~3
        if (pc in limbs and retail.word(pc) == target
                and not any(a in owned for a in range(limbs.start, limbs.stop))
                and not overlaps_map(retail, pc, 4) and loaded_float(retail, part, slot, units)
                and not any(s.address < slot+4 and slot < s.address+max(1, s.size) for s in definitions)):
            return pc, target, "2/pi", limbs.start, limbs.index(pc), slot
    if (proof and private_bss(proof.retail, owned[target], target, definitions)
            and proof.retail.word(pc) == target):
        if not provider:
            witness = retained_fields.private_word(proof, pc, section, owned, units)
            if witness and (target % 4 or witness[0] == "menu label") and field_map(proof.retail, pc, witness[0]):
                return pc, target, *witness
        elif section == ".sdata" and target % 4:
            witness = retained_fields.type_name(proof.retail, pc)
            if witness:
                kind, base, high, dest = witness
                size = pc+4-base
                fields = provider.relocations
                if (Piece(section, base, size, provider.obj, section) in provider.data
                        and len(overlaps_map(proof.retail, base, size)) == 1
                        and provider.covers(high, 20)
                        and (high, R_MIPS_HI16, section, base) in fields
                        and (high+12, R_MIPS_26, "__rtti_si", dest) in fields
                        and (high+16, R_MIPS_LO16, section, base) in fields
                        and not any(base <= site < pc+4 for site, *_ in fields)):
                    return pc, target, "compiled " + kind, base, high, dest, section
        if not target % 4 or overlaps_map(proof.retail, pc, 4):
            return None
        witness = scalars.retained_literal(proof, pc, section, owned, compiled, provider=provider)
        if witness:
            if provider:
                return pc, target, "compiled " + witness[0], *witness[1:], section
            return pc, target, *witness
    return None


def shared_string(retail, unit, part, high, low, target):
    """Prove a merged short printf literal through compiled and retained argument loads."""
    if (part.section != ".sdata" or part.selector != ".sdata" or part.obj != unit.obj
            or target != part.start or not 2 <= part.size <= 8 or overlaps_map(retail, target, part.size)
            or any(s.section == part.section for s in unit.symbols)
            or any(target <= pc < target+part.size for pc, *_ in unit.relocations)):
        return False
    data = retail.read(target, part.size)
    if not data or data[-1] or any(c not in (9, 10) and not 32 <= c <= 126 for c in data[:-1]) or b"%" in data:
        return False
    functions = retail.by_name.get("printf", ())
    if len(functions) != 1 or not functions[0].is_func or functions[0].address not in retail.function_at:
        return False
    dest = functions[0].address
    hi, lo = scalars.address_pair(target, 4)
    call = 0x0c000000 | dest >> 2
    fields = set(unit.relocations)
    if not any(unit.covers(pc, 12)
               and (pc+4, R_MIPS_26, "printf", dest) in fields
               and (pc+8, R_MIPS_LO16, part.section, target) in fields
               and ui_fields.sequence(retail, pc, hi, call, lo)
               for pc, kind, name, addr in fields if (kind, name, addr) == (R_MIPS_HI16, part.section, target)):
        return False
    if low == high+8:
        return ui_fields.sequence(retail, high, hi, call, lo)
    if low != high+4 or not ui_fields.sequence(retail, high, hi, lo):
        return False
    # A tail call restores ra and zero or more saved registers before j printf.
    for n in range(9):
        restore = [0xdfbf0000 | n*16] + [0xdfb00000 | i << 16 | i*16 for i in reversed(range(n))]
        if ui_fields.sequence(retail, low+4, *restore, 0x08000000 | dest >> 2, 0x27bd0000 | (n+1)*16):
            return True
    return False


def private_gp_load(retail, owner, part, target, word):
    """A retained LW reads the exact private word loaded and stored by the owner."""
    if (part.section != ".sbss" or part.selector != ".sbss" or target % 4
            or not part.start <= target <= part.start+part.size-4 or word & 0xffe00000 != 0x8f800000
            or not word & 0x1f0000 or retail.gp + stage6.signed(word) != target):
        return False
    slots = [s for s in owner.symbols if s.section == ".sbss"
             and s.address < target+4 and target < s.address+max(1, s.size)]
    if len(slots) != 1:
        return False
    slot, = slots
    item = binary.Symbol(slot.name, target, False, 4)
    if (not slot.local or slot.kind != "STT_NOTYPE" or slot.size or slot.address != target
            or retail.by_name.get(slot.name) != [item] or overlaps_map(retail, target, 4) != [item]):
        return False
    accesses = set()
    for pc, kind, name, addr in owner.relocations:
        if (kind, name, addr) == (R_MIPS_GPREL16, ".sbss", target) and owner.covers(pc):
            op = retail.word(pc)
            if op & 0x1f0000 and retail.gp + stage6.signed(op) == target:
                accesses.add(op & 0xffe00000)
    return {0x8f800000, 0xaf800000} <= accesses


def private_block(retail, part, symbols, rels):
    """Prove an entire private NOBITS contribution using the original section RELs."""
    members = [s for s in symbols if s.obj == part.obj and s.section == part.section]
    if part.section != ".bss" or part.selector != ".bss" or len(members) != 1:
        return False
    s, = members
    item = binary.Symbol(s.name, part.start, False, part.size)
    return (s.local and s.address == part.start and s.size in (0, part.size)
            and retail.by_name.get(s.name) == [item] and overlaps_map(retail, part.start, part.size) == [item]
            and {R_MIPS_HI16, R_MIPS_LO16} <= {kind for _, kind, name, target in rels
                                              if name == ".bss" and target == part.start})


def private_path(code, high, low, target):
    """Check a branch join or repeated ADDIU through calls on an ABI-preserved register."""
    if (high | low) % 4 or not mixed.BASE <= high < low <= mixed.BASE+len(code)-4 or low-high > 64:
        return False

    def word(pc):
        return struct.unpack_from("<I", code, pc-mixed.BASE)[0]

    upper, lower = word(high), word(low)
    reg = upper >> 16 & 31
    if (not reg or upper >> 21 != 0x1e0 or lower >> 21 != (9 << 5 | reg)
            or (upper & 65535) * 65536 + stage6.signed(lower) != target):
        return False
    if high > mixed.BASE:
        branch = word(high-4)
        if (branch >> 26 in (4, 5) and high + 4*stage6.signed(branch) == low
                and low >= high+8 and word(low-4) == upper):
            return True
    if not 16 <= reg <= 23 or low < high+12 or word(high+4) >> 26 != 3:
        return False
    first = word(high+8)
    if first >> 21 != lower >> 21 or (first ^ lower) & 65535 or word(low-4) >> 26 not in (4, 5):
        return False
    for pc in range(high+8, low-4, 4):
        op = word(pc)
        ins = ownership.instruction(op, pc)
        if (not ins.isValid() or (ins.hasDelaySlot() and op >> 26 != 3) or (ins.modifiesRt() and op >> 16 & 31 == reg)
                or (ins.modifiesRd() and op >> 11 & 31 == reg) or (ins.modifiesRs() and op >> 21 & 31 == reg)):
            return False
    return True


def private_join(code, high, low, target, edges):
    """Only the branch with LUI in its slot may enter directly at the shared low."""
    return (high > mixed.BASE and low >= high+8 and private_path(code, high, low, target)
            and code[high-mixed.BASE:high-mixed.BASE+4] == code[low-mixed.BASE-4:low-mixed.BASE]
            and {int(e[0], 16) for e in edges if e[2] == hex(low)} == {high-4})


def startup_clear(retail, high, low, target):
    """The entry loop clears the whole NOBITS region. Its lower bound is a section base."""
    small, large = retail.section(".sbss"), retail.section(".bss")
    end = large.address + large.size
    if (small.data is not None or large.data is not None or target != small.address or target % 16
            or high != mixed.BASE+8 or low != high+8 or not target < small.address+small.size <= large.address < end):
        return False
    loop = (0x3c020000 | (target+32768) >> 16, 0x3c030000 | (end+32768) >> 16,
            0x24420000 | target & 65535, 0x24630000 | end & 65535, 0, 0,
            0x7c400000, 0x0043082b, 0, 0x1420fffa, 0x24420010)
    return retail.read(high, 44) == struct.pack("<11I", *loop)


def scalar_destination(retail, part, dest, target):
    """A mapped export must contain this byte with no competing labels anywhere in its extent."""
    if (dest.local or dest.kind != "STT_OBJECT" or dest.obj != part.obj or dest.section != part.section
            or dest.section not in (".data", ".bss")
            or not part.start <= dest.address < target < dest.address+dest.size <= part.start+part.size):
        return False
    mapped = overlaps_map(retail, dest.address, dest.size)
    return not mapped or (len(mapped) == 1 and not mapped[0].is_func and mapped[0].name == dest.name
                          and mapped[0].address == dest.address and target-dest.address < mapped[0].size <= dest.size)


def compiled_pool(proof, unit, pc):
    entry = next((proof.entries[s.address] for s in unit.symbols if s.kind == "STT_FUNC"
                  and s.address in proof.entries and proof.entries[s.address].source == unit.source), None)
    if entry:
        return scalars.compiled_literal(proof.retail, unit, pc, proof.listing(entry))


def compiled_scalar(proof, units, owned, dest, pc, target, section):
    """Require an interior target and a typed, independently checked consumer."""
    retail = proof.retail
    part = owned[target]
    if retail.word(pc) != target:
        return None
    if section == ".rodata":
        owner = next(u for u in units if u.obj == owned[pc].obj)
        kind = compiled_pool(proof, owner, pc)
        if kind:
            return pc, target, "compiled " + kind
    if dest:
        if not scalar_destination(retail, part, dest, target):
            return None
    elif not target % 4:
        return None
    elif section == ".data":
        if not private_bss(retail, part, target, (s for u in units for s in u.symbols)):
            return None
    elif not private_array(proof, part, target, units):
        return None
    unit = next(u for u in units if u.obj == owned[pc].obj)
    if section == ".data" and (target % 4 or dest and dest.section == ".data" and
            overlaps_map(retail, dest.address, dest.size) == [binary.Symbol(dest.name, dest.address, False, dest.size)]):
        if compiled_light_row(proof, unit, pc, None):
            return pc, target, "compiled light channels"
    if section == ".sdata" and ui_fields.compiled_vector(retail, units, pc, proof=proof):
        return pc, target, "compiled draw vector"
    base = owned[pc].start
    if section == ".rodata" and pc < base+20 and not overlaps_map(retail, base, 20):
        digits = retained_fields.digit_pair(proof, base+8, owned, provider=unit)
        if digits:
            return pc, target, "compiled "+digits[0], *digits[1:], section
    return None


def needs_numeric(proof, dest, section, part, target, units):
    return (dest and dest.section == ".data" or section == ".data" and
            (part.section == ".rodata" or private_array(proof, part, target, units)))


def incoming(code, image, layout, units, refs, edges, *, proof=None, evidence=None):
    """Redirect retained references to bounded exports, or proven NOBITS section offsets.
    The stage 6 seed already has a separate four-site proof.
    """
    owned = {a: p for u in units for p in u.data for a in range(p.start, p.start+p.size)}
    exports = {a: s for u in units for s in u.symbols if not s.local and s.kind == "STT_OBJECT"
               for a in range(s.address, s.address+s.size)}
    compiled = {a for u in units for a in u.text_words()}
    fields = {pc: (kind, target) for u in units for pc, kind, _, target in u.relocations}

    slots = {s.slot: s for u in units for s in u.symbols if isinstance(s, _FrameSymbol)}
    sources = {u.obj: u.source for u in units}

    def check(target, condition, reason):
        if not condition:
            raise UnprovenReference(sources[owned[target].obj], reason)

    def redirect(pc, kind, target, *, private=False):
        dest = exports.get(target)
        if private:
            sec = proof.retail.section(owned[target].section)
            dest = Symbol("base_" + sec.name[1:], sec.address, sec.size, sec.name, owned[target].obj,
                          "STT_OBJECT", False)
        check(target, dest and dest.obj == owned[target].obj, f"ambiguous data target {target:#x} at {pc:#x}")
        addend = target - dest.address
        ref = dest.name if kind == R_MIPS_GPREL16 and not addend else (dest.name, kind, addend)
        if pc in refs:
            check(target, refs[pc] == ref, f"ambiguous shared field at {pc:#x}")
            return
        refs[pc] = ref
        if kind != R_MIPS_32:
            word, = struct.unpack_from("<I", code, pc-mixed.BASE)
            op = ownership.instruction(word, pc).getOpcodeName()
            edges.append((hex(pc), op, hex(target), dest.name, f"{word:08x}", "-"))

    for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
        pc = mixed.BASE + 4*i
        if pc in compiled or word >> 21 & 31 != 28:
            continue
        target = binary.GP + stage6.signed(word)
        if target in owned:
            check(target, word >> 26 not in (8, 24, 25), f"unsupported GP instruction at {pc:#x}")
            if word >> 26 == 9 or ownership.instruction(word, pc).doesDereference():
                local = False
                if proof and target not in exports and owned[target].section in (".sbss", ".lit4"):
                    owner = next(u for u in units if u.obj == owned[target].obj)
                    local = (literal_load(owner, owned[target], pc, target, word)
                             or private_gp_load(proof.retail, owner, owned[target], target, word))
                redirect(pc, R_MIPS_GPREL16, target, private=local)
    pairs = list(hilo(code, owned, retail=proof.retail if proof else None))
    private = {p for u in units for p in u.data if proof and p.section == ".bss"
               and private_block(proof.retail, p, u.symbols, u.relocations)}
    joins = {(lo, target) for hi, lo, target, indirect in pairs
             if indirect and owned.get(target) in private and private_join(code, hi, lo, target, edges)}
    selected = {}
    labels = {int(e[2], 16) for e in edges if e[2] != "-"}
    for high, low, target, indirect in pairs:
        if target not in owned or high in compiled and low in compiled:
            continue
        word, = struct.unpack_from("<I", code, low-mixed.BASE)
        check(target, high not in compiled and low not in compiled, f"split HI/LO path at {high:#x}")
        local = owned[target] in private
        if (proof and not local and target not in exports and owned[target].section in (".data", ".bss")
                and section_pairs.prove(proof, high, low, target, None, units)):
            local = True
        elif (proof and owned[target].section == ".data" and not indirect and target not in exports
              and any(section_data.vector_pair(proof.retail, u, owned[target], high, low, target)
                      for u in units if u.obj == owned[target].obj)):
            local = True
        elif (proof and owned[target].section == ".sbss" and not indirect
                and startup_clear(proof.retail, high, low, target)):
            local = True
        elif proof and owned[target].section == ".sdata" and not indirect and target not in exports:
            part = owned[target]
            owner = next(u for u in units if u.obj == part.obj)
            local = (not any(pc in labels for pc in range(high+4, low+4, 4))
                     and shared_string(proof.retail, owner, part, high, low, target))
        elif local:
            if (indirect and word >> 26 == 43 and high not in refs and low not in refs
                    and not any(pc in labels for pc in range(high+4, low+4, 4))
                    and proof(high, low, target, None) == "call result"):
                continue
            check(target, word >> 26 in (9, 35) and not target % 4 and target+4 <= owned[target].start+owned[target].size
                  and (not indirect or private_path(code, high, low, target))
                  and all(pc not in labels or pc in (low-4, low) and (low, target) in joins
                          for pc in range(high+4, low+4, 4)), f"unproven private pair at {high:#x}")
        elif indirect or word >> 26 == 13 or any(pc in labels for pc in range(high+4, low+4, 4)):
            witness = proof and proof(high, low, target, exports.get(target))
            if not witness and proof:
                witness = (proof.joined(high, low, target, exports.get(target), units)
                           or section_pairs.prove(proof, high, low, target, exports.get(target), units))
            check(target, witness, f"ambiguous HI/LO path at {high:#x}")
            if witness == "literal":
                continue
        selected[high] = target
        redirect(high, R_MIPS_HI16, target, private=local)
        redirect(low, R_MIPS_LO16, target, private=local)
    for high, _, target, _ in pairs:
        if high in selected:
            check(selected[high], target in owned, f"ambiguous shared HI16 at {high:#x}")
    if proof:
        # GAS can place the HI next to a later LO in REL order. Record
        # independently matched sibling uses before writing the manifest.
        shared = {dest for h, _, dest in proof.used if h in selected}
        for high, low, target, _ in pairs:
            if target in shared and target == selected.get(high):
                proof(high, low, target, exports.get(target))
    numeric = None
    for sec in layout:
        if sec.stored and not sec.flags & 4:
            for i, (target,) in enumerate(struct.iter_unpack("<I", image[sec.offset:sec.offset+sec.size])):
                if target not in owned:
                    continue
                pc = sec.addr + 4*i
                require(all(owned.get(pc+j) == owned.get(pc) for j in range(4)), f"split pointer at {pc:#x}")
                if pc in slots:
                    s = slots.pop(pc)
                    require(pc not in owned and pc not in refs and sec.name == ".data" and target == s.address
                            and owned[target].obj == s.obj, "wrong frame registration")
                    refs[pc] = (s.name, R_MIPS_32, 0)
                    continue
                if pc in owned:
                    if proof and evidence is not None and pc not in fields:
                        witness = compiled_scalar(proof, units, owned, exports.get(target), pc, target, sec.name)
                        if witness:
                            evidence.append(witness)
                            continue
                    if evidence is not None and pc not in fields and target not in exports and sec.name == ".sdata":
                        unit = next(u for u in units if u.obj == owned[pc].obj)
                        witness = literal_proof(proof, pc, sec.name, target, owned, compiled,
                                                (s for u in units for s in u.symbols), provider=unit)
                        if witness:
                            evidence.append(witness)
                            continue
                    check(pc, fields.get(pc) == (R_MIPS_32, target), f"unrelocated data pointer at {pc:#x}")
                else:
                    if proof and evidence is not None and pc not in refs:
                        if numeric is None and needs_numeric(proof, exports.get(target), sec.name,
                                                            owned[target], target, units):
                            numeric = scalars.evidence(image, proof.retail, units)
                        if target in exports:
                            witness = export_literal(proof, pc, sec.name, target, owned, compiled,
                                                     exports[target], numeric)
                        else:
                            witness = literal_proof(proof, pc, sec.name, target, owned, compiled,
                                                    (s for u in units for s in u.symbols), units=units, numeric=numeric)
                        if witness:
                            evidence.append(witness)
                            continue
                    redirect(pc, R_MIPS_32, target)
    require(not slots, "missing frame registration")
    edges.sort(key=lambda e: int(e[0], 16))


class UnprovenReference(ValueError):
    def __init__(self, source, reason):
        self.source = source
        super().__init__(reason)


def retained_light_row(proof, pc, target, data, compiled, functions):
    """The proven three-row byte loop also consumes the second RGBA word."""
    base = pc-28
    records = overlaps_map(proof.retail, base, 40)
    if (len(records) != 1 or records[0].is_func or records[0].address != base or records[0].size != 40
            or proof.retail.word(pc) != target or any(s.address == target for s in functions)
            or not any(s.address < target < s.address+s.size for s in functions)):
        return False
    # retained_literal takes the first row at +24. It checks the whole
    # record, the paired RELs and the complete 3 x 4 normalisation loop.
    return bool(scalars.retained_literal(proof, base+24, ".data", data, compiled))


def compiled_light_row(proof, unit, pc, kind):
    """The first loop reads three RGBA rows. The ambient loop reads the last."""
    records = overlaps_map(proof.retail, pc, 4)
    if len(records) != 1 or records[0].is_func or records[0].size != 40 or pc % 4:
        return False
    base = records[0].address
    if (pc-base not in ((36,) if kind == "ambient colour" else (24, 28, 32, 36))
            or overlaps_map(proof.retail, base, 40) != records):
        return False
    parts = {base+24: p for p in unit.data if p.start <= base <= p.start+p.size-40}
    return bool(scalars.retained_literal(proof, base+24, ".data", parts, (), provider=unit,
                                         ambient=pc-base == 36))


def stored_entries(image, layout, units, *, retail=None, evidence=None, proof=None):
    """A scalar needs a structural witness that covers its storage class."""
    for u in units:
        if any(constructors.initialiser(s.name) for s in u.symbols):
            require(retail is not None, "missing constructor evidence")
            constructors.verify_graph(retail, u, units)
    numeric = scalars.evidence(image, retail, units) if retail is not None else {}
    frame_words = frame_data.scalars(retail) if retail and evidence is not None else {}
    if retail is not None and proof:
        require(proof.retail is retail, "unbound UI proof")
        for pc in ui_fields.sites(retail, units, proof):
            require(pc not in numeric, f"ambiguous UI field at {pc:#x}")
            numeric[pc] = "UI halfwords"
    functions = [s for u in units for s in u.symbols if s.kind == "STT_FUNC"]
    starts = {s.address: s.name for u in units for s in u.symbols if s.kind == "STT_FUNC"}
    owned = {pc: u.source for u in units for pc in u.text_words()}
    fields = {pc: target for u in units for pc, kind, _, target in u.relocations if kind == R_MIPS_32}
    data = {a: u.source for u in units for p in u.data for a in range(p.start, p.start+p.size)}
    result = []
    for sec in layout:
        if sec.stored and not sec.flags & 4:
            for i, (addr,) in enumerate(struct.iter_unpack("<I", image[sec.offset:sec.offset+sec.size])):
                if addr in owned:
                    pc = sec.addr + 4*i
                    require(all(data.get(pc+j) == data.get(pc) for j in range(1, 4)),
                            f"split stored word at {pc:#x}")
                    if pc in frame_words and pc in data:
                        require(pc not in fields and numeric.get(pc) in (None, "CIE CFA", "saved register offsets")
                                and retail.word(pc) == addr
                                and any(s.address <= addr < s.address+s.size for s in functions), "invalid frame scalar")
                        evidence.append((pc, addr, frame_words[pc]))
                        continue
                    if pc in data:
                        if fields.get(pc) == addr:
                            continue
                        kind = numeric.get(pc)
                        proven = kind in ("light colours", "window message fields", "puppet flags")
                        if kind == "UI halfwords" and proof:
                            proven = ui_fields.compiled_vector(retail, units, pc, proof=proof)
                        if retail is not None and evidence is not None and kind in (None, "route distance"):
                            if kind is None and ui_fields.compiled_vector(retail, units, pc):
                                numeric[pc] = "vector halfwords"
                                proven = True
                            elif kind is None and ui_fields.gradient_size(retail, units, pc):
                                numeric[pc] = "gradient dimensions"
                                proven = True
                            elif kind is None and scalars.compiled_route_limit(retail, units, pc):
                                numeric[pc] = "route upper limit"
                                proven = True
                            elif kind is None and scalars.compiled_route_limit(retail, units, pc, lower=True):
                                numeric[pc] = "route lower limit"
                                proven = True
                            elif scalars.compiled_route_distance(retail, units, pc):
                                numeric[pc] = "route distance"
                                proven = True
                        if proof and sec.name == ".data" and kind in (None, "ambient colour") and not proven:
                            unit = next(u for u in units if u.source == data[pc])
                            if compiled_light_row(proof, unit, pc, kind):
                                numeric[pc] = kind or "light channels"
                                proven = True
                        if proof and sec.name == ".rodata" and kind in (None, "2/pi") and not proven:
                            unit = next(u for u in units if u.source == data[pc])
                            literal = compiled_pool(proof, unit, pc)
                            if literal:
                                numeric[pc] = literal
                                proven = True
                        if pc in fields or addr in starts or not proven:
                            raise UnprovenReference(data[pc], f"unrelocated table at {pc:#x}")
                    if addr not in starts:
                        if pc in numeric and any(s.address < addr < s.address+s.size for s in functions):
                            require(evidence is not None and retail.word(pc) == addr, "missing scalar evidence")
                            kind = ("compiled " if pc in data else "") + numeric[pc]
                            evidence.append((pc, addr, kind))
                            continue
                        if (proof and retail is not None and evidence is not None and sec.name == ".data"
                                and pc not in data and pc not in numeric
                                and retained_light_row(proof, pc, addr, data, owned, functions)):
                            evidence.append((pc, addr, "retained light second row"))
                            continue
                        raise UnprovenReference(owned[addr], f"stored interior reference at {pc:#x} to {addr:#x}")
                    result.append((pc, addr, starts[addr]))
    for u in units:
        if isinstance(u, FilteredUnit) and u.retained_frame:
            u.retained_frame.check_retained(data, result)
    return result


def vu_range(unit, limit, layout):
    """Two address pairs start a complete DMA packet builder. No metadata is loaded."""
    vu = [s for s in layout if s.name == ".vutext" and s.loaded and s.kind == 1 and s.flags == 6]
    uses = [r for r in unit.relocations if r[2] == limit.name]
    if (len(vu) != 1 or len(uses) != 2 or unit.section != ".text"
            or limit != Symbol(limit.name, vu[0].addr+vu[0].size+8, 0, ".reginfo", RETAINED, "STT_OBJECT", False)):
        return None
    pc = min(r[0] for r in uses)
    fields = sorted(r for r in unit.relocations if pc <= r[0] < pc+96)
    if len(fields) != 4:
        return None
    starts = [s for s in unit.imports if s.section == ".vutext" and s.name == fields[2][2]]
    if (len(starts) != 1 or not unit.covers(pc, 96)
            or not any(s.kind == "STT_FUNC" and s.address == pc and s.size == 96 and s.obj == unit.obj
                       for s in unit.symbols)):
        return None
    start, = starts
    if (start.kind != "STT_OBJECT" or start.local or start.obj != RETAINED or start.address % 16
            or not vu[0].addr <= start.address < limit.address-8 or limit.address % 16 != 8
            or not 0 < (limit.address-start.address) >> 4 <= 65535):
        return None
    expected = [(pc+i, kind, s.name, s.address) for i, kind, s in (
        (0, R_MIPS_HI16, limit), (4, R_MIPS_LO16, limit), (8, R_MIPS_HI16, start), (12, R_MIPS_LO16, start))]
    if fields == expected:
        return pc, start.address


def plan(units, layout):
    units = tuple(sorted(units, key=lambda u: u.start))
    require(units and len({u.obj for u in units}) == len({u.source for u in units}) == len(units),
            "empty or duplicate providers")
    named = set()
    cuts = []
    for u in units:
        if isinstance(u, FilteredUnit):
            u.validate()
            named.update(p for p in u.data if p.section == ".data" and p.selector.startswith(".data."))
        if isinstance(u, SectionedUnit):
            named.update(u.text_sections)
            cuts.extend(u.text_sections)
        else:
            cuts.append(Piece(u.section, u.start, u.size, u.obj, u.section))
    cuts.extend(p for u in units for p in u.data)
    cuts.sort(key=lambda p: p.start)
    # Keep each data-only TU's local markers at its empty .text base.
    empty = tuple(Piece(".text", mixed.BASE, 0, u.obj, ".text") for u in units
                  if u.section != ".text" or isinstance(u, SectionedUnit))
    pieces = empty + partition(layout, cuts, named=named)
    loaded = {sec.name for sec in layout if sec.loaded}
    for u in units:
        for s in u.imports:
            if s.section not in loaded and not (s.section == ".reginfo" and vu_range(u, s, layout)):
                raise UnprovenReference(u.source, f"import {s.name} outside load image in {s.section}")
            if any(p.start < s.address + max(1, s.size) and s.address < p.start + p.size for p in u.data):
                raise UnprovenReference(u.source, f"undefined {s.name} at {s.address:#x} overlaps own {s.section}")
    defined = tuple(s for u in units for s in u.symbols)
    retained = resolve(cuts, defined, (s for u in units for s in u.imports))
    check_overrides(units, retained)
    definitions = defined + retained
    owners = {s.name: s for s in definitions if not s.local}
    units = tuple(replace(u, imports=tuple(owners[s.name] for s in u.imports)) for u in units)
    # Even an import bound outside a cut could address it through an addend.
    for u in units:
        imports = {s.name: s for s in u.imports}
        if isinstance(u, SectionedUnit):
            for raw in u.unmapped_functions:
                require(raw not in owners and all(compare.demangle(n) != compare.demangle(raw) for n in owners),
                        f"unexpected definition for {raw}")
            for name, _ in u.discarded:
                if name.startswith(".text.") and name[6:] in imports:
                    require(imports[name[6:]].obj == RETAINED, f"compiled fallback for discarded {name}")
        for pc, _, name, target in u.relocations:
            if name in imports:
                owner = next((p.obj for p in cuts if p.start <= target < p.start+p.size), RETAINED)
                require(owner == imports[name].obj, f"wrong target owner for {name} at {pc:#x}")
    return units, pieces, definitions


def symbol_name(s, quoted):
    if (quoted and isinstance(s, _FrameSymbol) and not s.local and not s.size and s.obj != RETAINED
            and s.section == ".data" and s.kind == "STT_OBJECT" and frame_data.key(s.name)):
        return s.name
    if quoted and isinstance(s, _HandlerSymbol) and not s.local:
        if s.obj != RETAINED and s.kind == "STT_FUNC" and constructors.initialiser(s.name):
            return s.name
        if s.obj == RETAINED and s.kind == "STT_OBJECT" and constructors.vtable(s.name):
            return s.name
    return identifier(s.name, quoted=quoted and s.obj == RETAINED and s.kind == "STT_OBJECT" and s.size > 0)


def label(s):
    name = symbol_name(s, True)
    kind = "function" if s.kind == "STT_FUNC" else "object"
    return [f".globl {name}", f".type {name},@{kind}", f"{name}:", f".size {name},{s.size}"]


def expression(dest, addend):
    if isinstance(dest, _FrameSymbol):
        require(type(addend) is int and addend == 0, "invalid frame addend")
        return symbol_name(dest, True)
    name = identifier(dest.name)
    require(type(addend) is int and 0 <= addend < dest.size, f"bad addend for {name}")
    return f"{name}+{addend}" if addend else name


def redirect_instruction(line, pc, ref, targets, layout):
    if isinstance(ref, str) and targets[ref].kind == "STT_FUNC":
        old = f"L{targets[ref].address:08X}"
        require(line.split() in (["jal", old], ["j", old]), f"wrong jump at {pc:#x}")
        return line.replace(old, identifier(ref))
    name, kind, addend = (ref, R_MIPS_GPREL16, 0) if isinstance(ref, str) else ref
    if name in ("base_bss", "base_sbss", "base_sdata", "base_lit4", "base_data"):
        sec = next(s for s in layout if "base_" + s.name[1:] == name)
        if name in ("base_sbss", "base_lit4") and kind == R_MIPS_GPREL16:
            require(type(addend) is int and 0 <= addend <= sec.size-4
                    and line.count(f"%gp_rel({name}+{addend:#x})") == 1, f"wrong GP reference at {pc:#x}")
            return line
        require(name != "base_lit4" and kind in (R_MIPS_HI16, R_MIPS_LO16)
                and type(addend) is int and 0 <= addend < sec.size,
                "invalid section-relative reference")
        expr = f"{name}+{addend}"
        value = sec.addr + addend
    else:
        dest = targets[name]
        expr = expression(dest, addend)
        value = dest.address + addend
    if kind == R_MIPS_GPREL16:
        base = next(s.addr for s in layout if s.name == dest.section)
        old = f"base_{dest.section[1:]}+{dest.address+addend-base:#x}"
        require(line.count(f"%gp_rel({old})") == 1, f"wrong GP reference at {pc:#x}")
        return line.replace(f"%gp_rel({old})", f"%gp_rel({expr})")
    require(kind in (R_MIPS_HI16, R_MIPS_LO16), f"wrong instruction reference at {pc:#x}")
    match = re.search(r"(-?(?:0x[\da-fA-F]+|\d+))(?=(?:\(\$\d+\))?$)", line)
    high = kind == R_MIPS_HI16
    field = (value + 0x8000) >> 16 if high else value & 65535
    require(match and int(match[0], 0) & 65535 == field, f"wrong HI/LO at {pc:#x}")
    return line[:match.start()] + ("%hi" if high else "%lo") + f"({expr})" + line[match.end():]


def assembly(source, layout, pieces, definitions, references):
    """Split at exact input extents, leaving all external padding in GAS."""
    blocks = {p.start: p for p in pieces if p.size}
    retained = {s.address: s for s in definitions if s.obj == RETAINED}
    targets = {s.name: s for s in definitions if not s.local}
    pending = dict(references)
    lines, labels, used = [], set(), set()
    if source:
        original = source.splitlines()
        require(original[0] == '.section .part.text,"ax"', "unexpected split")
        lines.extend(original[1:5])
        pc = mixed.BASE
        block = None
        for line in original[5:]:
            if pc in blocks and blocks[pc] != block:
                block = blocks[pc]
                if block.obj == RETAINED:
                    lines.append(f'.section {block.selector},"ax"')
            if line.startswith("L"):
                require(line == f"L{pc:08X}:", f"bad label at {pc:#x}")
                if block.obj == RETAINED:
                    labels.add(line[:-1])
                    lines.append(line)
                continue
            if block.obj == RETAINED:
                if pc in retained:
                    lines.extend(label(retained.pop(pc)))
                if pc in pending:
                    line = redirect_instruction(line, pc, pending.pop(pc), targets, layout)
                if "L" in line:
                    used.update(re.findall(r"\bL[0-9A-F]{8}\b", line))
                lines.append(line)
            pc += 4
        require(used <= labels and all(a >= pc for a in pending), "dangling transfer")
        require(pc == mixed.BASE + layout[0].size, "split size")
    sections = {s.name: s for s in layout}
    for p in pieces:
        if p.obj != RETAINED or p.section == ".text":
            continue
        sec = sections[p.section]
        kind = "progbits" if sec.stored else "nobits"
        lines.append(f'.section {p.selector},"{sec.flags:#x}",@{kind}')
        cursor, end = p.start, p.start + p.size
        positions = retained.keys() | pending.keys()
        for pos in sorted(a for a in positions if cursor <= a < end) + [end]:
            require(cursor <= pos, f"split pointer at {pos:#x}")
            if cursor < pos:
                lines.append(f'.incbin "../split/{p.section[1:]}.bin",{cursor-sec.addr},{pos-cursor}'
                             if sec.stored else f".space {pos-cursor}")
            if pos in retained and pos != end:
                lines.extend(label(retained.pop(pos)))
            cursor = pos
            if pos in pending and pos != end:
                name, rel, addend = pending.pop(pos)
                require(sec.stored and rel == R_MIPS_32 and not pos % 4 and pos+4 <= end,
                        f"invalid pointer at {pos:#x}")
                lines.append(".4byte " + expression(targets[name], addend))
                cursor += 4
    for s in tuple(retained.values()):
        if s.section == ".reginfo":
            name = identifier(s.name)
            lines.extend([f".globl {name}", f".type {name},@object", f".equ {name},{s.address:#x}"])
            del retained[s.address]
    require(not retained and not pending, "unplaced definition or reference")
    return "\n".join(lines) + "\n"


def script(layout, pieces, definitions, *, quote_imports=False, units=()):
    lines = ["ENTRY(L00100008)", "PHDRS { retail PT_LOAD FLAGS(7); }", "SECTIONS {",
             f"  _gp = {binary.GP:#x};", "  /DISCARD/ : { retained.o(.text)",
             "    *(.reginfo .MIPS.abiflags .pdr .gnu.attributes .mdebug) }"]
    for u in units:
        if isinstance(u, FilteredUnit):
            u.validate()
            require(re.fullmatch(r"/[A-Za-z0-9_./+-]+", u.obj), "unsafe discard path")
            lines[-1:-1] = [f'    "{u.obj}"({name})' for name, _ in u.discarded]
    for sec in layout:
        align = 256 if sec.name == ".bss" else sec.align
        lines.append(f"  {sec.name} {sec.addr:#x} : ALIGN({align}) {{ base_{sec.name[1:]} = .;")
        for p in pieces:
            if p.section == sec.name:
                require((p.obj == RETAINED or re.fullmatch(r"/[A-Za-z0-9_./+-]+", p.obj))
                        and re.fullmatch(r"(?:COMMON|\.[A-Za-z0-9_.$]+)", p.selector), "unsafe selector")
                lines.append(f'    "{p.obj}"({p.selector})')
        lines.append("  } :retail")
        lines.append(f'  ASSERT(SIZEOF({sec.name}) == {sec.size:#x}, "size {sec.name}")')
    lines.append("  /DISCARD/ : { *(.data .bss) }")
    for s in definitions:
        if not s.local:
            name = symbol_name(s, quote_imports)
            if name in SCRIPT_KEYWORDS:
                name = f'"{name}"'
            lines.append(f'  ASSERT({name} == {s.address:#x}, "address {s.name}")')
    return "\n".join([*lines, "}", ""])
