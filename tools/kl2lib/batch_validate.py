"""Validate a multi-object Gold link against its measured contributions and retail."""
import io
import re
import struct
from bisect import bisect_right
from collections import Counter
from operator import attrgetter

from elftools.elf.elffile import ELFFile

from . import batch, binary, ownership, rebuild, scalars, section_pairs, stage6
from .compare import R_MIPS_26, R_MIPS_32, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .mixed import BASE, PC16
from .ownership import require, section

KEEP = "retained.o"
ENTRY = "L00100008"
NOTE = struct.pack("<III", 4, 9, 4) + b"GNU\0gold 1.16\0\0\0"


def _find(parts, address):
    i = bisect_right(parts, address, key=attrgetter("start")) - 1
    if i >= 0 and address < parts[i].start + parts[i].size:
        return parts[i]


def _part(parts, address):
    p = _find(parts, address)
    require(p, f"no retained storage at {address:#x}")
    return p


def _symbols(elf, definitions, parts, labels, *, linked=False, undefined=(), omitted=()):
    """Count full identities, not names. Different objects can have identical local markers."""
    _, table = section(elf, ".symtab")
    require(table["sh_type"] == "SHT_SYMTAB" and table["sh_entsize"] == 16
            and not table["sh_size"] % 16 and table["sh_link"] == elf.get_section_index(".strtab")
            and table.data()[:16] == bytes(16) and not any(table.data()[13::16]), "invalid symbol table")
    expected = Counter()
    expected["", "SHN_UNDEF", 0, 0, "STT_NOTYPE", True] += 1
    for name, size in undefined:
        expected[name, "SHN_UNDEF", 0, size, "STT_NOTYPE", False] += 1
    for name, (size, kind) in omitted:
        require(linked, "omitted global in retained input")
        expected[name, "SHN_UNDEF", 0, size, kind, False] += 1
    if linked:
        expected["_gp", "SHN_ABS", binary.GP, 0, "STT_NOTYPE", False] += 1
        for i, sec in enumerate(elf.iter_sections()):
            if sec["sh_flags"] & 2:
                expected["base_" + sec.name[1:], i, sec["sh_addr"], 0, "STT_NOTYPE", False] += 1
    else:
        for i, sec in enumerate(elf.iter_sections()):
            if sec["sh_type"] not in ("SHT_NULL", "SHT_REL", "SHT_SYMTAB", "SHT_STRTAB"):
                expected["", i, 0, 0, "STT_SECTION", True] += 1
    for sym in definitions:
        if sym.section == ".reginfo" and sym.obj == KEEP:
            idx, value = "SHN_ABS", sym.address
        elif linked:
            idx, value = elf.get_section_index(sym.section), sym.address
        elif sym.obj == KEEP:
            p = _part(parts, sym.address)
            require(p.section == sym.section and sym.address + sym.size <= p.start + p.size, f"owner {sym.name}")
            idx, value = elf.get_section_index(p.selector), sym.address - p.start
        else:
            continue
        expected[sym.name, idx, value, sym.size, sym.kind, sym.local] += 1
    require(ENTRY in labels, "entry label")
    for name in labels:
        addr = int(name[1:], 16)
        p = _part(parts, addr)
        require(p.section == ".text" and name == f"L{addr:08X}" and not addr % 4, f"bad label {name}")
        idx = elf.get_section_index(".text" if linked else p.selector)
        expected[name, idx, addr if linked else addr-p.start, 0, "STT_NOTYPE", name != ENTRY] += 1

    symbols = list(table.iter_symbols())
    for i, sym in enumerate(symbols):
        local = i < table["sh_info"]
        name, sh, kind = sym.name, sym["st_shndx"], sym["st_info"]["type"]
        require(sym["st_info"]["bind"] == ("STB_LOCAL" if local else "STB_GLOBAL"),
                f"binding or local partition at {i}: {name}")
        key = name, sh, sym["st_value"], sym["st_size"], kind, local
        require(expected[key] > 0, f"unexpected symbol {i}: {key}")
        expected[key] -= 1
    missing = next(expected.elements(), None)
    require(missing is None, f"missing symbol {missing}")
    if linked:
        # Gold interns repeated marker names at their first occurrence.
        strings = b"".join(name.encode() + b"\0" for name in dict.fromkeys(s.name for s in symbols))
        require(elf.get_section_by_name(".strtab").data() == strings, "symbol strings")
    return symbols


def verified_pairs(proof, units, references):
    """GAS may group one HI with a later LO. Replay both redirected uses."""
    verified = set()
    for (hi, lo, target), record in list(proof.used.items()):
        source, name, kind = record
        if kind == "relocation":
            verified.add((hi, lo))
        elif kind in ("section pair", "guarded callback", "table callbacks"):
            matches = [s for u in units if u.source == source for s in u.symbols
                       if s.name == name and s.address == target]
            require(len(matches) == 1, "unbound pair owner")
            sym, = matches
            label = "base_"+sym.section[1:] if sym.local else name
            offset = target-proof.retail.section(sym.section).address if sym.local else 0
            require(references.get(hi) == (label, R_MIPS_HI16, offset)
                    and references.get(lo) == (label, R_MIPS_LO16, offset)
                    and section_pairs.prove(proof, hi, lo, target, None if sym.local else sym, units) == kind
                    and proof.used[hi, lo, target] == record, "unproven section pair")
            verified.add((hi, lo))
    return verified


def early_low(pc, idx, refs, paired, verified):
    """An early LO needs two proven uses of the same symbol and addend."""
    return any(i == idx and high < pc < low and (high, pc) in verified and any(l == low for _, l in verified)
               and refs.get(pc) == refs.get(low) and refs.get(pc) is not None
               and refs.get(high) == (refs[pc][0], R_MIPS_HI16, refs[pc][2])
               for i, high, low in paired)


def _fields(elf, parts, table, references, verified=()):
    """Verify REL destinations and HI/LO pairing in input table order."""
    destinations = {".rel" + p.selector: p for p in parts}
    fields = {}
    for rel in elf.iter_sections():
        if rel["sh_type"] not in ("SHT_REL", "SHT_RELA"):
            continue
        p = destinations.get(rel.name)
        require(p and rel["sh_type"] == "SHT_REL" and rel["sh_entsize"] == 8 and rel["sh_link"] == table
                and rel["sh_addr"] == 0 and rel["sh_addralign"] == 4 and rel["sh_flags"] == 0x40
                and rel["sh_info"] == elf.get_section_index(p.selector) and rel["sh_size"]
                and not rel["sh_size"] % 8, f"unexpected relocations {rel.name}")
        pending, early, paired = {}, [], []
        for off, info in struct.iter_unpack("<II", rel.data()):
            pc = p.start + off
            require(pc % 4 == 0 and off + 4 <= p.size and pc not in fields, f"bad relocation offset {pc:#x}")
            kind, idx = fields[pc] = info & 255, info >> 8
            if kind == R_MIPS_HI16:
                pending.setdefault(idx, []).append(pc)
            elif kind == R_MIPS_LO16:
                if idx not in pending:
                    early.append((pc, idx))
                    continue
                for high in pending[idx]:
                    require(high in references and pc in references and references[high][-1] == references[pc][-1],
                            f"wrong HI/LO addend at {pc:#x}")
                    paired.append((idx, high, pc))
                pending[idx].clear()
        require(not any(pending.values()), f"unpaired HI16 in {rel.name}")
        for pc, idx in early:
            require(early_low(pc, idx, references, paired, verified), f"LO16 before HI16 at {pc:#x}")
    return fields


def _redirect(pc, kind, target, exports, fields, references, symbols):
    require(pc in references and pc in fields, f"missing redirect at {pc:#x}")
    actual, idx = fields.pop(pc)
    ref = references.pop(pc)
    name, declared, addend = (ref, kind, 0) if isinstance(ref, str) else ref
    dest = exports.get(name)
    require(actual == declared == kind and 0 < idx < len(symbols)
            and symbols[idx].name == name and symbols[idx]["st_shndx"] == "SHN_UNDEF"
            and dest and dest.address + addend == target
            and (dest.kind == "STT_FUNC" and addend == 0 if kind == R_MIPS_26
                 else dest.kind == "STT_OBJECT" and (0 <= addend < dest.size or
                      isinstance(dest, batch._FrameSymbol) and kind == R_MIPS_32 and pc == dest.slot and not addend)),
            f"wrong compiled target at {pc:#x}")
    return addend


def _data(elf, parts, image, layout, owned, exports, fields, references, symbols, *,
          definitions=(), proof=None, literals=(), compiled=(), units=()):
    """Only aligned pointers into provider data may differ from the original bytes."""
    numeric = None
    recorded = {r[0]: r for r in literals}
    require(len(recorded) == len(literals), "duplicate literal witness")
    storage = {a: p for p in owned for a in range(p.start, p.start+p.size)} if recorded else {}
    for p in parts:
        s = layout[p.section]
        if p.section == ".text" or not s.stored:
            continue
        offset = s.offset + p.start - s.addr
        expected = bytearray(image[offset:offset+p.size])
        if not s.flags & 4:
            for i in range(-p.start % 4, p.size-3, 4):
                target, = struct.unpack_from("<I", expected, i)
                if _find(owned, target):
                    pc = p.start+i
                    if pc in recorded:
                        dest = next((s for s in exports.values() if s.address <= target < s.address+s.size), None)
                        if proof and numeric is None and batch.needs_numeric(
                                proof, dest, p.section, storage[target], target, units):
                            numeric = scalars.evidence(image, proof.retail, units)
                        if dest and proof:
                            witness = batch.export_literal(proof, pc, p.section, target, storage, compiled,
                                                           dest, numeric)
                        else:
                            witness = batch.literal_proof(proof, pc, p.section, target, storage, compiled,
                                                          definitions, units=units, numeric=numeric)
                        require(witness and recorded.pop(pc) == witness and pc not in fields and pc not in references,
                                f"unproven or relocated literal at {pc:#x}")
                        continue
                    addend = _redirect(pc, R_MIPS_32, target, exports, fields, references, symbols)
                    struct.pack_into("<I", expected, i, addend)
        require(elf.get_section_by_name(p.selector).data() == expected, f"wrong bytes {p.selector}")
    require(not recorded, "unused literal witness")


def section_pair(retail, units, part, references, high, low, target, indirect, *, proof=None):
    """Recheck the owner and both operands before accepting a section-relative REL."""
    owners = [u for u in units if u.obj == part.obj and part in u.data]
    require(len(owners) == 1, "unbound section owner")
    unit, = owners
    if part.section == ".sdata":
        require(not indirect and batch.shared_string(retail, unit, part, high, low, target), "private string pair")
    elif part.section == ".sbss":
        require(not indirect and batch.startup_clear(retail, high, low, target), "invalid startup clear")
    elif not (not indirect and batch.section_data.vector_pair(retail, unit, part, high, low, target)
              or proof and proof.retail is retail and part.section in (".data", ".bss")
              and section_pairs.prove(proof, high, low, target, None, units)):
        require(batch.private_block(retail, part, unit.symbols, unit.relocations)
                and not target % 4 and part.start <= target <= part.start+part.size-4
                and retail.word(low) >> 26 in (9, 35)
                and (not indirect or batch.private_path(retail.section(".text").data, high, low, target)),
                "private BSS pair")
    name = "base_" + part.section[1:]
    addend = target - retail.section(part.section).address
    require(references.get(high) == (name, R_MIPS_HI16, addend)
            and references.get(low) == (name, R_MIPS_LO16, addend), "wrong section-relative pair")
    return name


def _text(elf, parts, code, small, owned, exports, fields, references, symbols, proof=None, units=()):
    section_refs = {}
    pairs = {}
    addresses = {a for p in owned for a in range(p.start, p.start+p.size)}
    for high, low, target, indirect in batch.hilo(code, addresses, retail=proof.retail if proof else None):
        if target not in addresses:
            continue
        a, b = _find(parts, high), _find(parts, low)
        require(a == b, f"split HI/LO at {high:#x}")
        if a:
            if references.get(high, (None,))[0] in ("base_sbss", "base_bss", "base_sdata", "base_data"):
                require(proof, "missing section proof")
                part = _part(owned, target)
                name = section_pair(proof.retail, units, part, references, high, low, target, indirect, proof=proof)
                base = proof.retail.section(part.section).address
                section_refs[high] = section_refs[low] = {name: batch.Symbol(
                    name, base, target-base+1, part.section, part.obj, "STT_OBJECT", False)}
            elif (indirect or struct.unpack_from("<I", code, low-BASE)[0] >> 26 == 13
                  or proof and (high, low, target) in proof.used):
                dest = next((s for s in exports.values() if s.address <= target < s.address+s.size), None)
                witness = proof and proof(high, low, target, dest)
                if not witness and proof:
                    witness = (proof.joined(high, low, target, dest, units)
                               or section_pairs.prove(proof, high, low, target, dest, units))
                require(witness, f"ambiguous HI/LO at {high:#x}")
                if witness in ("literal", "call result"):
                    require(high not in references and low not in references, "relocated scalar")
                    continue
            for pc, kind in ((high, R_MIPS_HI16), (low, R_MIPS_LO16)):
                require(pairs.setdefault(pc, (kind, target)) == (kind, target), f"ambiguous HI/LO at {pc:#x}")
    for p in parts:
        if p.section != ".text":
            continue
        data = elf.get_section_by_name(p.selector).data()
        for i, (word,) in enumerate(struct.iter_unpack("<I", data)):
            pc = p.start + 4*i
            final, = struct.unpack_from("<I", code, pc - BASE)
            ins = ownership.instruction(final, pc)
            jump = final >> 26 in (2, 3)
            branch = ins.isBranch() and not rebuild.MASK <= pc < rebuild.MASK + 16
            target = ins.getBranchVramGeneric() if jump or branch else None
            gp = final >> 21 & 31 == 28 and (final >> 26 == 9 or ins.doesDereference())
            if gp:
                target = binary.GP + stage6.signed(final)
            if pc in pairs or pc in references:
                require(pc in pairs or jump or gp, f"unexpected redirect at {pc:#x}")
                kind, target = pairs.get(pc, (R_MIPS_GPREL16 if gp else R_MIPS_26, target))
                if gp and references.get(pc, (None,))[0] in ("base_sbss", "base_lit4"):
                    part = _part(owned, target)
                    owners = [u for u in units if u.obj == part.obj and part in u.data]
                    require(proof and len(owners) == 1 and
                            (batch.literal_load(owners[0], part, pc, target, final)
                             or batch.private_gp_load(proof.retail, owners[0], part, target, final)),
                            f"unproven private GP load at {pc:#x}")
                    sec = proof.retail.section(part.section)
                    name = "base_" + sec.name[1:]
                    section_refs[pc] = {name: batch.Symbol(
                        name, sec.address, sec.size, sec.name, part.obj, "STT_OBJECT", False)}
                addend = _redirect(pc, kind, target, section_refs.get(pc, exports), fields, references, symbols)
                if kind == R_MIPS_HI16:
                    require(final & 0xffff == (target + 0x8000) >> 16, f"wrong HI16 carry at {pc:#x}")
                    addend = (addend + 0x8000) >> 16
                if kind == R_MIPS_GPREL16:
                    require(stage6.signed(word) == addend, f"GP addend overflow at {pc:#x}")
                mask = 0x3ffffff if jump else 0xffff
                require(word == (final & ~mask | addend & mask), f"wrong REL addend at {pc:#x}")
                continue
            if not (jump or gp or (branch and not p.start <= target < p.start+p.size)):
                require(word == final, f"changed assembly at {pc:#x}")
                continue
            require(pc in fields, f"missing REL at {pc:#x}")
            kind, idx = fields.pop(pc)
            require(0 < idx < len(symbols), f"bad symbol index at {pc:#x}")
            sym = symbols[idx]
            if gp:
                s = small.get(sym.name)
                require(s and s.addr <= target < s.addr+s.size and _part(parts, target).section == s.name
                        and sym["st_shndx"] == "SHN_UNDEF", f"wrong GP base at {pc:#x}")
                expected = R_MIPS_GPREL16, final & ~65535 | (target - s.addr)
            elif jump:
                dest = _part(parts, target)
                require(dest.section == ".text" and sym["st_info"]["type"] == "STT_SECTION"
                        and sym["st_shndx"] == elf.get_section_index(dest.selector), f"wrong jump at {pc:#x}")
                expected = R_MIPS_26, final & ~0x3ffffff | (target - dest.start) >> 2
            else:
                require(sym.name == f"L{target:08X}", f"wrong branch at {pc:#x}")
                expected = PC16, final | 65535
            require((kind, word) == expected, f"wrong REL or addend at {pc:#x}")
    require(not fields and not references, "extra REL or missing reference")


def vu_limits(units, definitions, sections, code):
    """The rounded-down byte difference describes only complete VU quadwords."""
    limits = [s for s in definitions if s.section == ".reginfo"]
    uses = [(u, s) for u in units for s in u.imports if s.section == ".reginfo"]
    require(Counter(limits) == Counter(s for _, s in uses), "missing or shared VU limit")
    for unit, limit in uses:
        meta = [s for s in sections if s.name == ".reginfo"]
        pair = batch.vu_range(unit, limit, sections)
        require(pair and len(meta) == 1 and meta[0].kind == 0x70000006 and not meta[0].flags
                and meta[0].size == 24 and meta[0].addr+8 == limit.address
                and not any(s.loaded and s.addr <= limit.address < s.addr+s.size for s in sections),
                "unproven VU endpoint")
        pc, start = pair
        starts = [s for s in unit.imports if s.section == ".vutext" and s.address == start]
        require(len(starts) == 1 and definitions.count(starts[0]) == 1, "missing VU start")
        # subu / srl 4, DMA REF tag with the start in its upper word, then
        # a count tag. Check through the return slot to exclude any other use.
        end = limit.address
        expected = struct.pack("<24I",
            0x3c020000 | (end+32768) >> 16, 0x24420000 | end & 65535,
            0x3c050000 | (start+32768) >> 16, 0x24a50000 | start & 65535,
            0x451023, 0x21102, 0x3c033000, 0x431025, 0x2103c, 0x2103e, 0x5283c, 0x451025,
            0xfc820000, 0xac800008, 0x3c051100, 0xac85000c, 0x24830010, 0x3c021000,
            0xfc820010, 0x3c021500, 0xac620008, 0xac65000c, 0x3e00008, 0x24820020)
        require(pc >= BASE and code[pc-BASE:pc-BASE+96] == expected, "invalid DMA range computation")


def retained(data, image, pieces, definitions, references, labels, *, proof=None, literals=(), units=()):
    """Prove the input partition and every retained word before invoking Gold."""
    elf = ELFFile(io.BytesIO(data))
    require(elf.elfclass == 32 and elf.little_endian and elf["e_type"] == "ET_REL"
            and elf["e_machine"] == "EM_MIPS" and elf["e_flags"] == 0x20924001, "retained ABI")
    parts = [p for p in pieces if p.obj == KEEP]
    by_name = {p.selector: p for p in parts}
    layout = {s.name: s for s in rebuild.sections(image) if s.loaded}
    small = {"base_" + s.name[1:]: s for s in layout.values() if s.flags & 0x10000000}
    defaults = {"": 0, ".text": 0, ".data": 0, ".bss": 0, ".pdr": 0,
                ".reginfo": 24, ".MIPS.abiflags": 24, ".gnu.attributes": 16}
    seen = set()
    for sec in elf.iter_sections():
        name = sec.name
        require(name not in seen, f"duplicate retained section {name}")
        seen.add(name)
        if name not in by_name:
            if name in (".symtab", ".strtab", ".shstrtab") or sec["sh_type"] == "SHT_REL":
                require(not sec["sh_flags"] & 2, f"allocated metadata {name}")
            else:
                require(defaults.get(name) == sec["sh_size"], f"orphan or changed section {name}")
            continue
        p = by_name.pop(name)
        s = layout[p.section]
        require(sec["sh_type"] == ("SHT_PROGBITS" if s.stored else "SHT_NOBITS")
                and sec["sh_flags"] == s.flags and sec["sh_size"] == p.size and sec["sh_addralign"] == 1
                and sec["sh_addr"] == 0, f"wrong retained section {name}")
    require(not by_name, f"missing retained sections {list(by_name)}")
    verified = verified_pairs(proof, units, references) if proof else set()
    fields = _fields(elf, parts, elf.get_section_index(".symtab"), references, verified)
    # Undefined names must be redirected imports or GP bases used by the remaining references.
    _, table = section(elf, ".symtab")
    indices = {idx for pc, (kind, idx) in fields.items() if kind == R_MIPS_GPREL16 and pc not in references}
    bases = {table.get_symbol(i).name for i in indices if i < table.num_symbols()}
    require(bases <= small.keys(), "unexpected GP symbol")
    names = {r if isinstance(r, str) else r[0] for r in references.values()}
    symbols = _symbols(elf, definitions, parts, labels, undefined=((n, 0) for n in bases | names))
    exports = {s.name: s for s in definitions if not s.local and s.obj != KEEP}
    owned = [p for p in pieces if p.obj != KEEP and p.section != ".text"]
    for sym in exports.values():
        p = _find(pieces, sym.address)
        require(p and p.obj == sym.obj and p.section == sym.section and sym.address + sym.size <= p.start + p.size,
                f"wrong contribution for {sym.name}")
    pending = dict(references)
    compiled = {a for p in pieces if p.obj != KEEP and p.section == ".text"
                for a in range(p.start, p.start+p.size, 4)} if literals else set()
    _data(elf, parts, image, layout, owned, exports, fields, pending, symbols,
          definitions=definitions, proof=proof, literals=literals, compiled=compiled, units=units)
    s = layout[".text"]
    vu_limits(units, definitions, rebuild.sections(image), image[s.offset:s.offset+s.size])
    _text(elf, parts, image[s.offset:s.offset+s.size], small, owned, exports, fields, pending, symbols, proof, units)


def common_owner(lines, pieces, definitions):
    pools = [p for p in pieces if p.selector == "COMMON"]
    if not pools:
        return None
    require(len(pools) == 1 and len(lines) >= 3 and lines[:2] == [
        "Allocating common symbols", "Common symbol size file"], "COMMON header")
    p, = pools
    owners = [s for s in definitions if s.obj == p.obj and s.section == ".bss"]
    require(len(owners) == 1 and p.section == ".bss" and p.obj != KEEP and not owners[0].local
            and owners[0].kind == "STT_OBJECT" and (owners[0].address, owners[0].size) == (p.start, p.size)
            and lines[2].split() == [owners[0].name, hex(p.size), p.obj], "COMMON allocation")
    del lines[:3]
    return owners[0]


def discards(rows, pieces, units):
    """Bind each omission to its exact path, selector and input size."""
    unused = {(name, p.obj): 0 for p in pieces for name in (".data", ".bss")}
    for p in pieces:
        unused.pop((p.selector, p.obj), None)
    unused.update({(".text", KEEP): 0, (".pdr", KEEP): 0})
    for u in units:
        if isinstance(u, batch.FilteredUnit):
            u.validate()
            unused.update({(name, u.obj): size for name, size in u.discarded})
    for row in rows:
        require(len(row) == 4 and int(row[1], 16) == 0
                and unused.pop((row[0], row[3]), None) == int(row[2], 16), f"unexpected discard {row}")
    require(not unused, f"missing discarded rows {unused}")


def _map(mapping, layout, pieces, definitions, metadata, *, units=()):
    """Match each global to its preceding input row, including in split data sections."""
    mapping = re.sub(r"^( ?\.\S+)\n +(?=0x)", r"\1 ", mapping, flags=re.M)
    discard, sep, body = mapping.partition("Memory map")
    lines = [" ".join(row.split()) for row in discard.splitlines() if row.strip()]
    pooled = common_owner(lines, pieces, definitions)
    rows = [row.split() for row in lines]
    require(sep and rows and rows.pop(0) == ["Discarded", "input", "sections"], "map headings")
    discards(rows, pieces, units)
    body, sep, trailer = body.partition(".note.gnu.gold-version")
    expected = ("0x00000000 0x1c ** note header 0x00000000 0x10 ** fill 0x00000010 0x9 "
                "** zero fill 0x00000019 0x3")
    for sec in metadata[1:]:
        label = "symtab" if sec.name == ".symtab" else "string table"
        expected += f" {sec.name} 0x00000000 {sec.size:#x} ** {label} 0x00000000 {sec.size:#x}"
    require(sep and " ".join(trailer.split()) == expected, "map metadata")
    rows = []
    for s in layout:
        rows.append((s.name, s.addr, s.size, None, None))
        rows.extend((p.selector, p.start, p.size, p.obj, p.section) for p in pieces if p.section == s.name)
    # Compare the raw spelling, including GCC 2 signatures and '$' symbols.
    names = {batch.symbol_name(s, True): (s.address, s.obj, s.section)
             for s in definitions if not s.local and s != pooled and s.section != ".reginfo"}
    names[ENTRY] = (0x100008, KEEP, ".text")
    current = None
    for line in body.splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[:2] == ["**", "common"]:
            require(pooled and len(fields) == 4, "unexpected COMMON row")
            fields = ["COMMON", *fields[2:], pooled.obj]
            pooled = None
        if len(fields) == 2 and fields[0].startswith("0x"):
            addr, name = int(fields[0], 16), fields[1]
            require(current and current[1] <= addr < current[1]+current[2]
                    and names.pop(name, None) == (addr, current[3], current[4]), f"map owner {name}")
        else:
            require(rows and len(fields) in (3, 4), f"unexpected map row {line}")
            current = rows.pop(0)
            require((fields[0], int(fields[1], 16), int(fields[2], 16), fields[3] if len(fields) == 4 else None)
                    == current[:4], f"expected {current}, saw {line}")
    require(not rows and not names and not pooled, "incomplete map")


def omitted_symbols(units, defined, declarations):
    """Gold preserves the type and size of an unreferenced discarded global as UND."""
    omitted = {}
    for u in units:
        if not isinstance(u, batch.FilteredUnit):
            continue
        u.validate()
        unused = {}
        if isinstance(u, batch.SectionedUnit):
            sizes = dict(u.discarded)
            unused = {name: (sizes[".text."+name], "STT_FUNC") for name in u.unmapped_functions}
        if u.retained_frame:
            unused[u.retained_frame.name] = (0, "STT_OBJECT")
        for name, identity in unused.items():
            require(name not in defined and name not in declarations and name not in omitted
                    and not any(n == name for owner in units for _, _, n, _ in owner.relocations),
                    f"live omitted symbol {name}")
            omitted[name] = identity
    return omitted


def linked(raw, mapping, image, pieces, definitions, labels, *, declarations=(), units=()):
    """Supplement mixed.check_raw's load and BFD checks with the full Gold output contract."""
    layout = [s for s in rebuild.sections(image) if s.loaded]
    sections = rebuild.sections(raw)
    start = len(layout) + 1
    metadata = sections[start:]
    require([s.name for s in sections] == ["", *(s.name for s in layout), ".note.gnu.gold-version",
                                         ".symtab", ".strtab", ".shstrtab"], "unexpected output sections")
    note, table, strings, names = metadata
    require(raw[rebuild.END:rebuild.END+len(NOTE)] == NOTE, "Gold note")
    cursor = rebuild.END
    for sec, kind, link, info, align, stride in [
        (note, 7, 0, 0, 4, 0), (table, 2, start+2, table.info, 4, 16),
        (strings, 3, 0, 0, 1, 0), (names, 3, 0, 0, 1, 0),
    ]:
        require(sec == rebuild.Section(sec.name, kind, 0, 0, cursor, sec.size, link, info, align, stride)
                and (kind != 7 or sec.size == len(NOTE)), f"invalid {sec.name}")
        cursor += sec.size
    header = rebuild.EH.unpack_from(raw)
    require(header[-1] == len(sections)-1 and header[6] == (cursor+3) & ~3 and not any(raw[cursor:header[6]])
            and len(raw) == header[6]+len(sections)*40 and raw[header[6]:header[6]+40] == bytes(40),
            "section table or trailing bytes")
    expected = sorted((s.name for s in sections[1:]), key=lambda name: name[::-1], reverse=True)
    require(raw[names.offset:cursor] == b"\0" + b"".join(n.encode() + b"\0" for n in expected), "section names")
    _map(mapping, layout, pieces, definitions, metadata, units=units)
    # Gold coalesces unused declarations, retaining a single UND only
    # when no real global definition satisfied the name in this link.
    defined = {s.name for s in definitions if not s.local}
    unresolved = {}
    for name, size in declarations:
        if name not in defined:
            require(unresolved.setdefault(name, size) == size, f"inconsistent declarations for {name}")
    _symbols(ELFFile(io.BytesIO(raw)), definitions, [p for p in pieces if p.obj == KEEP], labels,
             linked=True, undefined=unresolved.items(), omitted=omitted_symbols(units, defined, unresolved).items())
