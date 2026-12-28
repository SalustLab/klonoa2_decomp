"""Experimental whole-object ownership for the NTSC-U mixed link.

Only text-only C inputs and the separately measured stage 6 word are admitted.
The order of selection does not affect placement. No linker input is patched.
"""
import io
import re
import struct
from dataclasses import dataclass, replace
from pathlib import Path

from elftools.elf.elffile import ELFFile

from . import binary, compare, elf_symbols, gold, mixed, ownership, rebuild, stage6
from .compare import R_MIPS_26, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .ownership import require, section

RETAINED = "retained.o"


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


def identifier(name):
    require(re.fullmatch(r"[A-Za-z_]\w*", name, re.ASCII) and name != "_gp"
            and not name.startswith("base_") and not re.fullmatch(r"L[0-9A-F]{8}", name),
            f"unsafe or reserved symbol {name!r}")
    return name


def partition(layout, cuts):
    """Validate ordered half-open intervals and compute their exact complement."""
    pieces = []
    remaining = iter(cuts)
    cut = next(remaining, None)
    for sec in layout:
        cursor, i = sec.addr, 0
        stop = cursor + sec.size
        while cut and cut.section == sec.name:
            require(cursor <= cut.start < cut.start + cut.size <= stop and cut.obj != RETAINED
                    and cut.selector == sec.name, f"overlapping, unordered or invalid cut: {cut}")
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
            require(retained.setdefault(s.name, s) == s, f"inconsistent import {s.name}")
    return tuple(sorted(retained.values(), key=lambda s: (s.address, s.name)))


def binding(retail, name, declared):
    matches = retail.by_name.get(identifier(name), [])
    require(len(matches) == 1, f"missing or ambiguous import {name}")
    mapped = matches[0]
    sec = retail.section_of(mapped.address)
    require(sec and (sec.name == ".text") == mapped.is_func, f"unproven section for {name}")
    # UND size is a consumer's declaration. Where the map and declaration
    # disagree we can still prove the referenced address, not an object extent.
    size = declared if declared == mapped.size else 0
    require(mapped.address + size <= sec.address + sec.size, f"import extent {name}")
    return Symbol(name, mapped.address, size, sec.name, RETAINED,
                  "STT_FUNC" if mapped.is_func else "STT_OBJECT", False)


def sites(obj, imports, base, retail, functions):
    """Reconcile every allocated REL with actual code. check_object proves full
    addends, HI/LO pairing in table order, and every non-relocated bit.
    """
    body = obj.sections[".text"]
    by_name = {s.name: s for s in imports}
    result, used, seen = [], set(), set()
    partners = compare._pair_hi_lo(body.relocs)
    for r in body.relocs:
        off, kind, sym = r.offset, r.type, r.symbol
        pc = base + off
        require(off not in seen and not off % 4 and any(
            s.address <= pc < s.address + s.size for s in functions), f"invalid REL at {pc:#x}")
        seen.add(off)
        word, = struct.unpack_from("<I", body.data, off)
        final = retail.word(pc)
        if sym.local:
            require(kind == R_MIPS_26 and sym.kind == "section" and sym.section == ".text",
                    f"unexpected local reference at {pc:#x}")
            target = base + ((word & 0x3ffffff) << 2)
            require(any(s.address <= target < s.address + s.size for s in functions),
                    f"local jump outside functions at {pc:#x}")
        else:
            require(sym.name in by_name and sym.section is None, f"unsupported import at {pc:#x}")
            target = by_name[sym.name].address
            used.add(sym.name)
        if kind == R_MIPS_26:
            require(word >> 26 in (2, 3) and (sym.local or not (word & 0x3ffffff))
                    and target == (final & 0x3ffffff) << 2 and target in retail.function_at,
                    f"invalid jump at {pc:#x}")
        else:
            require(kind in (R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16)
                    and by_name[sym.name].kind == "STT_OBJECT", f"unsupported REL at {pc:#x}")
            if kind == R_MIPS_GPREL16:
                require(word >> 21 & 31 == 28 and stage6.gp_field(target, word, 0, local=False) == final & 65535,
                        f"invalid GP field at {pc:#x}")
            if kind == R_MIPS_HI16:
                require(word >> 21 == 0x1e0 and not word & 65535 and id(r) in partners,
                        f"unsupported or unpaired LUI at {pc:#x}")
                word, = struct.unpack_from("<I", body.data, partners[id(r)].offset)
            target += stage6.signed(word)
            require(retail.section_of(target) == retail.section_of(by_name[sym.name].address),
                    f"addend leaves section at {pc:#x}")
        result.append((pc, kind, sym.name, target))
    require(used == by_name.keys(), "unused or missing import")
    return tuple(result)


def provider(row, pin, ledger, retail, image=None, phase=None):
    source, path = row["source"], Path(row["object"])
    require(path.is_file() and gold.unredirected(path), f"missing or redirected provider: {path}")
    require(source.endswith(".c") and path.name == Path(source).stem + ".o", "checker path")
    data = mixed.pin(path, pin)
    abi = elf_symbols.diagnose(data)
    require(abi["e_flags"] in ("0x20924000", "0x20924001") and not abi["nonlocals_before_sh_info"], "invalid input ABI")
    elf = ELFFile(io.BytesIO(data))
    entries = [e for e in ledger if e.source == source]
    expected = sorted((e.symbol, e.address, e.size) for e in entries)
    require(all(f["status"] == "EXACT" and f["inline_asm"] is False for f in row["functions"])
            and sorted((f["symbol"], int(f["address"], 16), f["size"]) for f in row["functions"]) == expected,
            f"{source}: checker or ledger disagreement")
    word = source == stage6.CASES["ht_gblpara"][0]
    _, gp0 = ownership.inventory(elf, len(data), text_rel=not word, data_word=word)
    require(gp0 == 0, "unexpected gp0")
    idx, text = section(elf, ".text")
    si, table = section(elf, ".symtab")
    if word:
        measured = stage6.measure_word(data, image, phase, ledger,
                                       [s for group in retail.by_name.values() for s in group], source)
        item = measured["owned"]
        base, size, name = int(item["address"], 16), item["size"], item["section"]
    else:
        base = ownership.text_base(elf, entries, source)
        size, name = text["sh_size"], ".text"
        require(text["sh_addralign"] == 8 and base % 8 == 0, "unaligned text base")
    symbols, imports, markers = [], [], []
    for i, sym in enumerate(table.iter_symbols()):
        sh, info, n = sym["st_shndx"], sym["st_info"], sym.name
        local, kind = info["bind"] == "STB_LOCAL", info["type"]
        value, length = sym["st_value"], sym["st_size"]
        require(sh not in ("SHN_ABS", "SHN_COMMON", 0xff03) and (not isinstance(sh, int) or sh < 0xff00),
                f"forbidden section {sh} for {n}")
        require(info["bind"] in ("STB_GLOBAL", "STB_LOCAL") and sym["st_other"]["visibility"] == "STV_DEFAULT",
                f"invalid binding: {n}")
        if i == 0 or kind == "STT_SECTION":
            require(local and not n and not value and not length and
                    ((not i and kind == "STT_NOTYPE" and sh == "SHN_UNDEF")
                     or (i and isinstance(sh, int) and 0 < sh < elf.num_sections())), "invalid null or section")
        elif sh == "SHN_UNDEF":
            require(not local and not word and not value and kind == "STT_NOTYPE", f"invalid import {n}")
            imports.append(binding(retail, n, length))
        elif kind == "STT_NOTYPE":
            require(local and sh == idx and not value and not length, f"invalid marker {n}")
            markers.append(n)
            symbols.append(Symbol(n, mixed.BASE if word else base, 0, ".text", str(path), kind, True))
        else:
            require((word and kind == "STT_OBJECT" and sh == item["input_section"]) or
                    (not word and kind == "STT_FUNC" and sh == idx), f"unexpected definition {n}")
            symbols.append(Symbol(identifier(n), base + value, length, name, str(path), kind, local))
    require(tuple(markers) == compare.COMPILER_MARKERS[:2], "compiler markers")
    internal = tail = 0
    relocations = ()
    if not word:
        functions = sorted((s for s in symbols if s.kind == "STT_FUNC"), key=lambda s: s.address)
        cursor = base
        for s in functions:
            mapped = retail.function_at.get(s.address)
            require(mapped and mapped.name == s.name and len(retail.at[s.address]) == 1 and s.size > 0
                    and not s.size % 4 and s.address == (cursor+7) & ~7, f"function placement {s.name}")
            gap = s.address - cursor
            require(not any(text.data()[cursor-base:s.address-base]) and retail.read(cursor, gap) == bytes(gap),
                    "internal padding")
            internal += gap
            cursor = s.address + s.size
            tail = mapped.span - s.size
        require(cursor == base + size and 0 <= tail < 8 and retail.read(cursor, tail) == bytes(tail),
                "text extent or terminal padding")
        rel = elf.get_section_by_name(".rel.text")
        if rel:
            require(rel["sh_info"] == idx and rel["sh_link"] == si and rel["sh_entsize"] == 8
                    and not rel["sh_size"] % 8, "invalid REL header")
        obj = compare.read_object(path)
        results = compare.check_object(obj, retail)
        require(all(f.status == "EXACT" for f in results) and
                sorted((f.symbol, f.address, f.size) for f in results) == expected, f"retail mismatch: {source}")
        relocations = sites(obj, imports, base, retail, functions)
    return Unit(source, str(path), pin, name, base, size, internal, tail, tuple(symbols), tuple(imports), relocations)


def transfers(code, phase, units):
    """Check transfers against the unsplit BFD input. Only retained callers
    need new RELs. Compiled callers must already refer to the right object.
    """
    owners = {pc: u.obj for u in units if u.section == ".text"
              for pc in range(u.start, u.start + u.size, 4)}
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


def stored_entries(image, layout, units):
    """Record aligned non-code references. A local function may be addressed
    by a table, but the address cannot land in padding or in its interior.
    """
    starts = {s.address: s.name for u in units for s in u.symbols if s.kind == "STT_FUNC"}
    owned = {pc for u in units if u.section == ".text" for pc in range(u.start, u.start+u.size, 4)}
    result = []
    for sec in layout:
        if sec.stored and not sec.flags & 4:
            for i, (addr,) in enumerate(struct.iter_unpack("<I", image[sec.offset:sec.offset+sec.size])):
                if addr in owned:
                    require(addr in starts, f"stored interior reference at {sec.addr + 4*i:#x}")
                    result.append((sec.addr + 4*i, addr, starts[addr]))
    return result


def plan(units, layout):
    units = tuple(sorted(units, key=lambda u: u.start))
    require(units and len({u.obj for u in units}) == len({u.source for u in units}) == len(units),
            "empty or duplicate providers")
    cuts = [Piece(u.section, u.start, u.size, u.obj, u.section) for u in units]
    # Keep each data-only TU's local markers at its empty .text base.
    empty = tuple(Piece(".text", mixed.BASE, 0, u.obj, ".text") for u in units if u.section != ".text")
    pieces = empty + partition(layout, cuts)
    defined = tuple(s for u in units for s in u.symbols)
    retained = resolve(cuts, defined, (s for u in units for s in u.imports))
    definitions = defined + retained
    owners = {s.name: s for s in definitions if not s.local}
    units = tuple(replace(u, imports=tuple(owners[s.name] for s in u.imports)) for u in units)
    return units, pieces, definitions


def label(s):
    name = identifier(s.name)
    kind = "function" if s.kind == "STT_FUNC" else "object"
    return [f".globl {name}", f".type {name},@{kind}", f"{name}:", f".size {name},{s.size}"]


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
                    dest = targets[pending.pop(pc)]
                    if dest.kind == "STT_FUNC":
                        old = f"L{dest.address:08X}"
                        require(line.split() in (["jal", old], ["j", old]), f"wrong jump at {pc:#x}")
                    else:
                        base = next(s.addr for s in layout if s.name == dest.section)
                        old = f"base_{dest.section[1:]}+{dest.address-base:#x}"
                        require(f"%gp_rel({old})" in line, f"wrong GP reference at {pc:#x}")
                    line = line.replace(old, identifier(dest.name))
                if "L" in line:
                    used.update(re.findall(r"\bL[0-9A-F]{8}\b", line))
                lines.append(line)
            pc += 4
        require(used <= labels and not pending, "dangling transfer")
        require(pc == mixed.BASE + layout[0].size, "split size")
    sections = {s.name: s for s in layout}
    for p in pieces:
        if p.obj != RETAINED or p.section == ".text":
            continue
        sec = sections[p.section]
        kind = "progbits" if sec.stored else "nobits"
        lines.append(f'.section {p.selector},"{sec.flags:#x}",@{kind}')
        cursor, end = p.start, p.start + p.size
        for pos in sorted(a for a in retained if cursor <= a < end) + [end]:
            if cursor < pos:
                lines.append(f'.incbin "../split/{p.section[1:]}.bin",{cursor-sec.addr},{pos-cursor}'
                             if sec.stored else f".space {pos-cursor}")
            if pos != end:
                lines.extend(label(retained.pop(pos)))
            cursor = pos
    require(not retained and not pending, "unplaced definition or reference")
    return "\n".join(lines) + "\n"


def script(layout, pieces, definitions):
    lines = ["ENTRY(L00100008)", "PHDRS { retail PT_LOAD FLAGS(7); }", "SECTIONS {",
             f"  _gp = {binary.GP:#x};", "  /DISCARD/ : { retained.o(.text)",
             "    *(.data .bss .reginfo .MIPS.abiflags .pdr .gnu.attributes .mdebug) }"]
    for sec in layout:
        align = 256 if sec.name == ".bss" else sec.align
        lines.append(f"  {sec.name} {sec.addr:#x} : ALIGN({align}) {{ base_{sec.name[1:]} = .;")
        for p in pieces:
            if p.section == sec.name:
                require(p.obj == RETAINED or re.fullmatch(r"/[A-Za-z0-9_./+-]+", p.obj), "unsafe selector")
                lines.append(f'    "{p.obj}"({p.selector})')
        lines.append("  } :retail")
        lines.append(f'  ASSERT(SIZEOF({sec.name}) == {sec.size:#x}, "size {sec.name}")')
    for s in definitions:
        if not s.local:
            name = identifier(s.name)
            lines.append(f'  ASSERT({name} == {s.address:#x}, "address {name}")')
    return "\n".join([*lines, "}", ""])
