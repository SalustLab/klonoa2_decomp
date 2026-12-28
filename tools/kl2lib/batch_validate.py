"""Validate a multi-object Gold link against its measured contributions and retail."""
import io
import re
import struct
from bisect import bisect_right
from collections import Counter
from operator import attrgetter

from elftools.elf.elffile import ELFFile

from . import binary, ownership, rebuild, stage6
from .compare import R_MIPS_26, R_MIPS_GPREL16
from .mixed import BASE, PC16
from .ownership import require, section

KEEP = "retained.o"
ENTRY = "L00100008"
NOTE = struct.pack("<III", 4, 9, 4) + b"GNU\0gold 1.16\0\0\0"


def _part(parts, address):
    i = bisect_right(parts, address, key=attrgetter("start")) - 1
    require(i >= 0 and address < parts[i].start + parts[i].size, f"no retained storage at {address:#x}")
    return parts[i]


def _symbols(elf, definitions, parts, labels, *, linked=False, undefined=()):
    """Count full identities, not names. Different objects can have identical local markers."""
    _, table = section(elf, ".symtab")
    require(table["sh_type"] == "SHT_SYMTAB" and table["sh_entsize"] == 16
            and not table["sh_size"] % 16 and table["sh_link"] == elf.get_section_index(".strtab")
            and table.data()[:16] == bytes(16) and not any(table.data()[13::16]), "invalid symbol table")
    expected = Counter()
    expected["", "SHN_UNDEF", 0, 0, "STT_NOTYPE", True] += 1
    for name in undefined:
        expected[name, "SHN_UNDEF", 0, 0, "STT_NOTYPE", False] += 1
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
        if linked:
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


def _fields(elf, parts, table):
    """Collect REL only from retained code, including short fragments with no relocations."""
    text = {".rel" + p.selector: p for p in parts if p.section == ".text"}
    fields = {}
    for rel in elf.iter_sections():
        if rel["sh_type"] not in ("SHT_REL", "SHT_RELA"):
            continue
        p = text.get(rel.name)
        require(p and rel["sh_type"] == "SHT_REL" and rel["sh_entsize"] == 8 and rel["sh_link"] == table
                and rel["sh_info"] == elf.get_section_index(p.selector) and rel["sh_size"]
                and not rel["sh_size"] % 8, f"unexpected relocations {rel.name}")
        for off, info in struct.iter_unpack("<II", rel.data()):
            pc = p.start + off
            require(off % 4 == 0 and off < p.size and pc not in fields, f"bad relocation offset {pc:#x}")
            fields[pc] = info & 255, info >> 8
    return fields


def _text(elf, parts, code, small, exports, fields, references, symbols):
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
            if not (jump or gp or (branch and not p.start <= target < p.start+p.size)):
                require(word == final, f"changed assembly at {pc:#x}")
                continue
            require(pc in fields, f"missing REL at {pc:#x}")
            kind, idx = fields.pop(pc)
            require(0 < idx < len(symbols), f"bad symbol index at {pc:#x}")
            sym = symbols[idx]
            if gp:
                target = binary.GP + stage6.signed(final)
            if pc in references:
                name = references.pop(pc)
                require((jump or gp) and sym.name == name and sym["st_shndx"] == "SHN_UNDEF"
                        and exports.get(name) == target, f"wrong compiled target at {pc:#x}")
                expected = (R_MIPS_GPREL16, final & ~65535) if gp else (R_MIPS_26, final & ~0x3ffffff)
            elif gp:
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


def retained(data, image, pieces, definitions, references, labels):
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
        if p.section != ".text" and s.stored:
            offset = s.offset + p.start - s.addr
            require(sec.data() == image[offset:offset+p.size], f"wrong bytes {name}")
    require(not by_name, f"missing retained sections {list(by_name)}")
    fields = _fields(elf, parts, elf.get_section_index(".symtab"))
    # Only section bases actually used in GP relocations may remain undefined.
    _, table = section(elf, ".symtab")
    indices = {idx for pc, (kind, idx) in fields.items() if kind == R_MIPS_GPREL16 and pc not in references}
    bases = {table.get_symbol(i).name for i in indices if i < table.num_symbols()}
    require(bases <= small.keys(), "unexpected GP symbol")
    symbols = _symbols(elf, definitions, parts, labels, undefined=bases | set(references.values()))
    exports = {s.name: s.address for s in definitions if not s.local and s.obj != KEEP}
    s = layout[".text"]
    _text(elf, parts, image[s.offset:s.offset+s.size], small, exports, fields, dict(references), symbols)


def _map(mapping, layout, pieces, definitions, metadata):
    """Match each global to its preceding input row, including in split data sections."""
    discard, sep, body = mapping.partition("Memory map")
    rows = [row.split() for row in discard.splitlines() if row.strip()]
    require(sep and rows and rows.pop(0) == ["Discarded", "input", "sections"], "map headings")
    unused = {(name, p.obj) for p in pieces for name in (".data", ".bss")}
    unused.update({(".text", KEEP), (".pdr", KEEP)})
    for row in rows:
        require(len(row) == 4 and int(row[1], 16) == int(row[2], 16) == 0
                and (row[0], row[3]) in unused, f"unexpected discard {row}")
        unused.remove((row[0], row[3]))
    require(not unused, f"missing discarded rows {unused}")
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
    names = {s.name: (s.address, s.obj, s.section) for s in definitions if not s.local}
    names[ENTRY] = (0x100008, KEEP, ".text")
    body = re.sub(r"^( ?\.\S+)\n +(?=0x)", r"\1 ", body, flags=re.M)
    current = None
    for line in body.splitlines():
        fields = line.split()
        if not fields:
            continue
        if len(fields) == 2 and fields[0].startswith("0x"):
            addr, name = int(fields[0], 16), fields[1]
            require(current and current[1] <= addr < current[1]+current[2]
                    and names.pop(name, None) == (addr, current[3], current[4]), f"map owner {name}")
        else:
            require(rows and len(fields) in (3, 4), f"unexpected map row {line}")
            current = rows.pop(0)
            require((fields[0], int(fields[1], 16), int(fields[2], 16), fields[3] if len(fields) == 4 else None)
                    == current[:4], f"expected {current}, saw {line}")
    require(not rows and not names, "incomplete map")


def linked(raw, mapping, image, pieces, definitions, labels):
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
    _map(mapping, layout, pieces, definitions, metadata)
    _symbols(ELFFile(io.BytesIO(raw)), definitions, [p for p in pieces if p.obj == KEEP], labels, linked=True)
