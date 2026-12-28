"""Static check for drawof. See docs/phase3b-plan.md for evidence and usage."""
import argparse
import hashlib
import io
import json
import struct
from pathlib import Path

import rabbitizer
from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile

from . import binary, elf_symbols, progress, rebuild
from .compare import COMPILER_MARKERS, R_MIPS_26, R_MIPS_GPREL16

SOURCE = "src/nakano/drawof.c"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_object(obj, digest):
    require(hashlib.sha256(obj).hexdigest() == digest, "checker object SHA-256 mismatch")


def authenticate(image, obj, digest):
    binary.check_retail(image, binary.RETAIL_NAME)
    check_object(obj, digest)


def section(elf, name):
    matches = [(i, s) for i, s in enumerate(elf.iter_sections()) if s.name == name]
    require(len(matches) == 1, f"missing or duplicate section {name}")
    return matches[0]


def text_base(elf, ledger, source):
    """Test every FUNC, including locals, before applying code-only restrictions."""
    index, _ = section(elf, ".text")
    _, table = section(elf, ".symtab")
    entries = {e.symbol: e for e in ledger if e.source == source}
    bases = {}
    for sym in table.iter_symbols():
        if sym["st_info"]["type"] != "STT_FUNC":
            continue
        name = sym.name
        require(name not in bases, f"duplicate function {name}")
        require(sym["st_shndx"] == index, f"{name}: wrong provider section")
        require(name in entries, f"{name}: missing ledger entry")
        require(sym["st_size"] == entries[name].size, f"{name}: ledger size mismatch")
        bases[name] = entries[name].address - sym["st_value"]
    require(bases and bases.keys() == entries.keys(), f"{source}: incomplete ledger symbol coverage")
    require(len(set(bases.values())) == 1, "incompatible bases: " +
            ", ".join(f"{name}={base:#x}" for name, base in bases.items()))
    return next(iter(bases.values()))


SECTIONS = {
    "": ("SHT_NULL", 0, "reserved"),
    ".text": ("SHT_PROGBITS", 6, "compiled"),
    ".data": ("SHT_PROGBITS", 3, "empty"),
    ".bss": ("SHT_NOBITS", 3, "empty"),
    ".reginfo": ("SHT_MIPS_REGINFO", 0, "read gp0 then discard"),
    ".mdebug": ("SHT_MIPS_DEBUG", 0, "discard debug"),
    ".symtab": ("SHT_SYMTAB", 0, "symbol metadata"),
    ".strtab": ("SHT_STRTAB", 0, "symbol names"),
    ".shstrtab": ("SHT_STRTAB", 0, "section names"),
}


def inventory(elf, length, *, text_rel=False, data_word=False, compiled=None):
    allowed = SECTIONS | ({".rel.text": ("SHT_REL", 0, "apply REL")} if text_rel else {})
    if compiled:
        allowed.update(compiled)
    if data_word:
        allowed.update({".text": ("SHT_PROGBITS", 6, "empty"),
                        ".sdata": ("SHT_PROGBITS", 0x10000003, "compiled")})
    rows, seen, gp0 = [], set(), None
    for i, s in enumerate(elf.iter_sections()):
        name, size = s.name, s["sh_size"]
        require(name in allowed and name not in seen, f"orphan or duplicate section {name}")
        seen.add(name)
        kind, flags, disposition = allowed[name]
        require((s["sh_type"], s["sh_flags"], s["sh_addr"]) == (kind, flags, 0),
                f"invalid section type, flags or address: {name}")
        if disposition in ("empty", "reserved"):
            require(size == 0, f"unexpected storage in section {name}")
        if kind != "SHT_NOBITS":
            require(s["sh_offset"] + size <= length, f"truncated section {name}")
        if name == ".reginfo":
            require(size == 24, "invalid .reginfo size")
            gp0 = struct.unpack_from("<i", s.data(), 20)[0]
        rows.append([i, name, kind, flags, s["sh_addralign"], hex(s["sh_offset"]), hex(size), disposition])
    return rows, gp0


def providers(elf, base, *, imported=None):
    index, text = section(elf, ".text")
    _, table = section(elf, ".symtab")
    align = text["sh_addralign"]
    require(align and not align & (align - 1) and base % align == 0, "invalid text alignment")
    names, rows, functions = set(), [], []
    for i, s in enumerate(table.iter_symbols()):
        name, sec, value, size = s.name, s["st_shndx"], s["st_value"], s["st_size"]
        bind, kind = s["st_info"]["bind"], s["st_info"]["type"]
        rows.append([i, name, bind, kind, sec, hex(value), hex(size)])
        require(s["st_other"]["visibility"] == "STV_DEFAULT", f"symbol {i}: visibility")
        if imported and i == imported["index"]:
            require((name, bind, kind, sec, value, size) ==
                    (imported["name"], "STB_GLOBAL", "STT_NOTYPE", "SHN_UNDEF", 0, imported["size"]),
                    "unexpected import")
            continue
        if kind == "STT_FUNC":
            require(bind == "STB_GLOBAL", f"{name}: wrong binding")
            require(size > 0 and not (size | value) & 3, f"{name}: invalid size or offset")
            functions.append((value, size, i))
            continue
        require(bind == "STB_LOCAL" and not size and not value, f"unexpected symbol {i} {name}")
        if i == 0:
            require(not name and kind == "STT_NOTYPE" and sec == "SHN_UNDEF", "invalid null symbol")
        elif kind == "STT_SECTION":
            require(not name and isinstance(sec, int) and 0 < sec < elf.num_sections(),
                    f"invalid section symbol {i}")
        else:
            require(kind == "STT_NOTYPE" and sec == index and name not in names
                    and name in COMPILER_MARKERS, f"unexpected symbol {i} {name}")
            names.add(name)
    cursor, spans = 0, []
    for offset, size, i in sorted(functions):
        require(offset >= cursor, f"overlap at symbol {i}")
        if imported and offset > cursor:
            require(cursor and offset == (cursor + 7) & ~7 and not any(text.data()[cursor:offset]),
                    f"unowned padding before symbol {i}")
            cursor = offset
        require(offset == cursor, f"gap before symbol {i}")
        cursor += size
        spans.append([i, hex(base + offset), hex(base + cursor)])
    require(cursor == text["sh_size"], "incomplete .text coverage or unowned padding")
    return text.data(), rows, spans


def instruction(word, pc):
    return rabbitizer.Instruction(word, pc, rabbitizer.InstrCategory.R5900)


def boundaries(ledger, symbols, source, base, end, code, origin):
    ordered = sorted(ledger, key=lambda e: e.address)
    left = [e for e in ordered if e.address < base]
    right = [e for e in ordered if e.address >= end]
    require(left and right, "missing neighbor")
    prev, following = left[-1], right[0]
    require(prev.address + prev.size == base and following.address == end
            and all(e.address + e.size <= base for e in left)
            and all(e.source == source for e in ordered if base <= e.address < end),
            "neighbor gap or intrusion")
    stop = following.address + following.size
    require(origin <= prev.address and stop <= origin + len(code), "neighbor outside retail text")
    region = [e for e in ordered if prev.address <= e.address < stop]
    names = {e.symbol: e.size for e in region}
    for s in symbols:
        if s.name in names and s.size:
            require(s.size == names[s.name], f"map size disagrees for {s.name}")
    mapped = sorted((s.address, s.name, s.is_func) for s in symbols
                    if prev.address <= s.address < stop or s.name in names
                    or s.address < base < s.address + s.size)
    require(mapped == [(e.address, e.symbol, True) for e in region], "map alias or boundary disagreement")
    for pc in (base - 8, stop - 8):
        word, slot = struct.unpack_from("<II", code, pc - origin)
        require((word >> 26 == 2 or instruction(word, pc).isJrRa())
                and not instruction(slot, pc + 4).hasDelaySlot(), f"open neighbor boundary at {pc:#x}")
    return [[e.symbol, hex(e.address), hex(e.address + e.size)] for e in (prev, following)]


def scan(code, origin, entries, end, *, early_return=False):
    base = min(entries)
    calls, control, labels = {}, [], set(entries)
    delay = None
    for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
        pc = origin + 4 * i
        if rebuild.MASK <= pc < rebuild.MASK + 16:
            require(not base <= pc < end, "opaque mask inside contribution")
            continue
        ins = instruction(word, pc)
        direct = ins.isBranch() or ins.isJumpWithAddress()
        target = ins.getBranchVramGeneric() if direct else None
        if not base <= pc < end:
            if direct and base <= target < end:
                require(target in entries, f"external reference to interior at {pc:#x}")
                require(word >> 26 == 3 and pc + 8 <= origin + len(code), f"invalid incoming JAL at {pc:#x}")
                calls[pc] = target
            continue
        if pc in entries:
            start, limit = pc, entries[pc][1]
        require(ins.isValid(), f"undecoded instruction at {pc:#x}")
        if ins.hasDelaySlot():
            require(pc != delay and pc + 8 <= limit, f"invalid delay slot at {pc:#x}")
            delay = pc + 4
            if direct:
                require(ins.isBranch() and start <= target < limit, f"branch escapes function at {pc:#x}")
                labels.add(target)
                kind = "likely" if ins.isBranchLikely() else "branch"
            elif ins.isJrRa():
                require(pc + 8 == limit or (early_return and pc + 8 < limit and pc + 8 in labels),
                        f"unowned tail after return at {pc:#x}")
                kind = "return"
            else:
                require(ins.getOpcodeName() == "jalr", f"unknown indirect transfer at {pc:#x}")
                kind = f"jalr r{(word >> 21) & 31}"
            control.append([hex(pc), kind, hex(target) if direct else None, hex(delay)])
        if pc + 4 == limit:
            require(delay == pc and control[-1][1] == "return", f"missing return and delay at {pc:#x}")
    require(calls, "no incoming witnesses")
    return calls, control, labels


def phase_edges(phase, code, origin, base, body, calls, labels, entries, *, gp_sites=None):
    elf = ELFFile(io.BytesIO(phase))
    idx, part = section(elf, ".part.text")
    table_idx, table = section(elf, ".symtab")
    _, rel = section(elf, ".rel.part.text")
    require(elf["e_type"] == "ET_REL" and elf["e_machine"] == "EM_MIPS" and elf.elfclass == 32
            and elf.little_endian and part["sh_type"] == "SHT_PROGBITS" and part["sh_flags"] == 6
            and table["sh_type"] == "SHT_SYMTAB" and table["sh_entsize"] == 16, "invalid 3A section or ABI")
    data = part.data()
    pos = base - origin
    expected = bytearray(body)
    gp = dict(gp_sites or {})
    for site, delta in gp.items():
        require(0 <= site <= len(body)-4 and not site % 4 and 0 <= delta < 32768, "invalid GP site")
        struct.pack_into("<H", expected, site, delta)
    require(len(data) == len(code) and data[pos:pos + len(body)] == expected, "3A body mismatch")
    require(sum(s["sh_type"] in ("SHT_REL", "SHT_RELA") for s in elf.iter_sections()) == 1
            and rel["sh_type"] == "SHT_REL" and rel["sh_link"] == table_idx and rel["sh_info"] == idx
            and rel["sh_entsize"] == 8 and rel["sh_size"] % 8 == 0, "invalid 3A relocation section")
    # Check both directions. Filtering on just the claimed addend can hide extra sites.
    jumps = {4*i: w for i, (w,) in enumerate(struct.iter_unpack("<I", code)) if w >> 26 in (2, 3)}
    found, seen = {}, set()
    for r in rel.iter_relocations():
        offset, kind = r["r_offset"], r["r_info_type"]
        pc = origin + offset
        require(offset not in seen, f"duplicate relocation at {pc:#x}")
        seen.add(offset)
        if offset - pos in gp:
            require(kind == R_MIPS_GPREL16 and 0 < r["r_info_sym"] < table.num_symbols(), "3A GP index")
            s = table.get_symbol(r["r_info_sym"])
            require((s.name, s["st_shndx"], s["st_value"], s["st_size"], s["st_info"]["bind"],
                     s["st_info"]["type"]) == ("base_sdata", "SHN_UNDEF", 0, 0, "STB_GLOBAL", "STT_NOTYPE"),
                    "3A GP provider")
            del gp[offset - pos]
            continue
        require(offset % 4 == 0 and offset + 4 <= len(data) and not pos <= offset < pos + len(body)
                and pc - 4 not in calls, f"unexpected relocation at {pc:#x}")
        if kind != R_MIPS_26:
            original = struct.unpack_from("<I", code, offset)[0]
            require(kind == R_MIPS_GPREL16 and (original >> 21) & 31 == 28
                    and (original >> 26 == 9 or instruction(original, pc).doesDereference()),
                    f"wrong relocation at {pc:#x}")
            continue
        require(offset in jumps, f"additional relocation at {pc:#x}")
        require(r["r_info_sym"] < table.num_symbols(), "invalid provider index")
        provider = table.get_symbol(r["r_info_sym"])
        require(provider["st_shndx"] == idx and provider["st_info"]["type"] == "STT_SECTION"
                and provider["st_info"]["bind"] == "STB_LOCAL" and not provider["st_value"],
                f"wrong relocation provider at {pc:#x}")
        word = struct.unpack_from("<I", data, offset)[0]
        addend = (word & 0x3ffffff) << 2
        retail = jumps.pop(offset)
        require(word >> 26 == retail >> 26 and origin + addend == (retail & 0x3ffffff) << 2,
                f"wrong opcode or addend at {pc:#x}")
        if pc in calls:
            target = calls[pc]
            require(data[offset+4:offset+8] == code[offset+4:offset+8], f"3A delay mismatch at {pc:#x}")
            found[pc] = [hex(pc), hex(target), entries[target][0], hex(offset), hex(addend)]
    require(not jumps and not gp and found.keys() == calls.keys(), "missing 3A call relocation")
    actual = [(s.name, origin + s["st_value"]) for s in table.iter_symbols()
              if s["st_shndx"] == idx and pos <= s["st_value"] < pos + len(body)]
    require(sorted(actual) == sorted((f"L{pc:08X}", pc) for pc in labels), "3A label mismatch")
    return [found[pc] for pc in sorted(found)]


def derive(obj, image, phase, ledger, symbols, source):
    """Measure authenticated inputs without reading any proposed ownership fields."""
    abi = elf_symbols.diagnose(obj)
    elf = ELFFile(io.BytesIO(obj))
    base = text_base(elf, ledger, source)
    sections, gp0 = inventory(elf, len(obj))
    body, rows, spans = providers(elf, base)
    _, text = section(ELFFile(io.BytesIO(image)), ".text")
    code, origin = text.data(), text["sh_addr"]
    pos = code.find(body)
    require(pos >= 0 and code.find(body, pos + 1) < 0, "no unique retail .text placement")
    require(origin + pos == base and base % 4 == 0, "retail base disagreement")
    end = base + len(body)
    offset = text["sh_offset"] + pos
    entries = {int(start, 16): (i, int(stop, 16)) for i, start, stop in spans}
    for start, (_, stop) in entries.items():
        function = code[start-origin:stop-origin]
        require(code.find(function) == start-origin and code.find(function, start-origin+1) < 0,
                f"no unique retail body at {start:#x}")
    neighbors = boundaries(ledger, symbols, source, base, end, code, origin)
    for i, (word,) in enumerate(struct.iter_unpack("<I", image)):
        if base <= word < end:
            raise ValueError(f"possible stored pointer at file {4*i:#x}")
    calls, control, labels = scan(code, origin, entries, end)
    incoming = phase_edges(phase, code, origin, base, body, calls, labels, entries)
    return {
        "revision": "NTSC-U " + binary.RETAIL_NAME, "retail_sha1": hashlib.sha1(image).hexdigest(),
        "source": source, "object": Path(source).stem + ".o", "object_sha256": abi.pop("sha256"),
        "abi": abi, "sections": sections, "gp0": gp0, "symbols": rows,
        "input": ["0x0", hex(len(body))], "text_sha256": hashlib.sha256(body).hexdigest(),
        "va": [hex(base), hex(end)], "file": [hex(offset), hex(offset + len(body))],
        "neighbors": neighbors, "control": control, "incoming": incoming,
        "phase3a_sha256": hashlib.sha256(phase).hexdigest(),
        "phase3a_reference": "jal R_MIPS_26 .part.text", "outgoing_relocations": [],
        "expected_output": ".text", "expected_functions": spans, "padding": [],
        "linked_extent": None,
        "evidence_and_limits": "docs/phase3b-plan.md#stage-2-static-ownership",
    }


def compare_record(record, observed):
    def unique(pairs):
        result = dict(pairs)
        require(len(result) == len(pairs), "duplicate record key")
        return result

    expected = json.loads(record, object_pairs_hook=unique)
    require(isinstance(expected, dict), "expected a JSON object")
    for key in sorted(expected.keys() | observed.keys()):
        require(key in expected and key in observed, f"missing or extra field {key}")
        # Python equality alone accepts false for 0 and true for 1.
        require(json.dumps(expected[key], sort_keys=True) == json.dumps(observed[key], sort_keys=True),
                f"{key} differs from evidence: observed {observed[key]!r}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", type=Path, help="original drawof.o reported by check")
    parser.add_argument("sha256", help="independently preserved checker digest")
    args = parser.parse_args()
    try:
        require(args.object.name == "drawof.o", "expected drawof.o")
        image = (Path("game") / binary.RETAIL_NAME).read_bytes()
        obj = args.object.read_bytes()
        authenticate(image, obj, args.sha256)
        observed = derive(obj, image, Path("local/phase3a/build/text.o").read_bytes(),
                          progress.read_ledger(Path("tools/matched.tsv")),
                          binary.load_symbols(Path("tools/symbol_addrs_all.txt")), SOURCE)
        compare_record(Path("tools/drawof.json").read_text(), observed)
    except (OSError, ELFError, ValueError, binary.BinaryError, progress.LedgerError, struct.error) as exc:
        parser.error(str(exc))
    print(f"Static ownership PASS: {SOURCE}, {observed['va']}, {len(observed['incoming'])} incoming calls")


if __name__ == "__main__":
    main()
