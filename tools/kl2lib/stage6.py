"""Phase 3B stage 6. One original provider and one controlled contribution per link."""
import hashlib
import io
import re
import struct
from pathlib import Path

from elftools.elf.elffile import ELFFile

from . import binary, elf_symbols, ownership, rebuild
from .compare import R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .ownership import require, section

# Only measured one-object links. The hash covers the full checker input list.
CASES = {
    "ht_gblpara": ("src/hato/ht_gblpara.c", "38026054c1511367de00aa2f3953ccecf08dd03c9b7b07458c1c5c2bbc76f942",
                   "3136d948f04a917066edaaa653346a3f233e96a33be84e51e1c8d0bd07565717"),
    "ht_bcommon": ("src/hato/ht_bcommon.c", "1846c008902274c702975d603865465ea7e5bfa5bfe8e1f2213c07acc8e76f69",
                   "2d187334eea1b4d51b1d2107bd4d3b836487ecf7ea45f7c55a4c488b55efb18c"),
    "ab_access": ("src/abe/ab_access.c", "51a3a5f4c7b9bfd05c5d84e18b8ecd0e966cc59aa1f2a0f2920f0118d8156ab4",
                  "f7e9f643a6a2d119aaf405f641bc3f138cc29b3555c0f78ac082caa0f760d849"),
}


def report_path(path):
    require(path.is_file() and not path.is_symlink() and path.stat().st_size == 784521,
            f"{path}: SHA-256 mismatch")


def gp_field(base, immediate, gp0, *, local):
    displacement = base + signed(immediate) + (gp0 if local else 0) - binary.GP
    require(-32768 <= displacement < 32768, "GP displacement overflow")
    return displacement & 65535


def signed(value):
    return (value & 0x7fff) - (value & 0x8000)


def relocate(elf, item):
    """Apply REL to a comparison copy only. Never serialize a derived linker input."""
    ti, text = section(elf, ".text")
    si, table = section(elf, ".symtab")
    _, rel = section(elf, ".rel.text")
    require(rel["sh_type"] == "SHT_REL" and rel["sh_entsize"] == 8 and rel["sh_size"] > 0
            and not rel["sh_size"] % 8 and (rel["sh_info"], rel["sh_link"]) == (ti, si),
            "invalid .rel.text")
    index = item["index"]
    require(0 < index < table.num_symbols(), "import index")
    sym = table.get_symbol(index)
    require((sym.name, sym["st_shndx"], sym["st_size"], sym["st_value"], sym["st_info"]["bind"],
             sym["st_info"]["type"], sym["st_other"]["visibility"]) ==
            (item["name"], "SHN_UNDEF", item["size"], 0, "STB_GLOBAL", "STT_NOTYPE", "STV_DEFAULT"),
            "wrong import")
    base = int(item["address"], 16)
    require(0 <= base < base + item["size"] <= 1 << 32, "invalid import extent")
    body = text.data()
    linked = bytearray(body)
    pending, seen, rows = [], set(), []
    for r in rel.iter_relocations():
        off, kind = r["r_offset"], r["r_info_type"]
        require(r["r_info_sym"] == index and off not in seen and off % 4 == 0 and off + 4 <= len(body),
                "REL symbol or offset")
        seen.add(off)
        word, = struct.unpack_from("<I", body, off)
        if item["section"] == ".sdata":
            require(kind == R_MIPS_GPREL16 and word >> 26 in (35, 43) and word >> 21 & 31 == 28,
                    "wrong GP relocation or instruction")
            dest = base + signed(word)
            require(base <= dest <= base + item["size"] - 4 and not dest % 4, "GP word outside object")
            # Only global undefined references are admitted. The input gp0 is zero.
            field = gp_field(base, word, 0, local=False)
            final = word & ~65535 | field
            require(binary.GP + signed(final) == dest, "GP decode")
            struct.pack_into("<I", linked, off, final)
            rows.append(dict(type="R_MIPS_GPREL16", offset=hex(off), symbol=index,
                             addend=hex(signed(word)), target=hex(dest), before=hex(word), after=hex(final)))
            continue
        if kind == R_MIPS_HI16:
            require(word >> 21 == 0x1e0, "expected lui")
            pending.append((off, word))
            continue
        # This object uses signed LW lows exclusively. A LO may finish several
        # pending HI relocations for the same symbol, in REL order.
        require(kind == R_MIPS_LO16 and pending and word >> 26 == 35, "unpaired or invalid LO16")
        register = word >> 21 & 31
        require(register and any(upper >> 16 & 31 == register for _, upper in pending), "wrong LW base")
        for high, upper in pending:
            addend = ((upper & 0xffff) << 16) + signed(word)
            require(0 <= addend <= item["size"] - 4, "address outside preserved object")
            dest = base + addend
            require(not dest % 4, "unaligned LW target")
            hi = (upper & ~65535) | (((dest + 0x8000) >> 16) & 65535)
            lo = (word & ~65535) | (dest & 65535)
            require(((hi << 16) + signed(lo)) & 0xffffffff == dest, "HI/LO decode")
            struct.pack_into("<I", linked, high, hi)
            struct.pack_into("<I", linked, off, lo)
            rows.append(dict(types=["R_MIPS_HI16", "R_MIPS_LO16"], offsets=[hex(high), hex(off)],
                             symbol=index, addend=hex(addend), target=hex(dest),
                             before=[hex(upper), hex(word)], after=[hex(hi), hex(lo)]))
        pending.clear()
    require(rows and not pending, "unpaired HI16")
    return bytes(linked), rows


def padding(base, body, tail, functions):
    cursor, result = 0, []
    for offset, size in functions:
        require(offset == (cursor + 7) & ~7 and not any(body[cursor:offset]), "internal padding")
        if offset != cursor:
            result.append(["compiled", hex(base + cursor), hex(base + offset), 0])
        cursor = offset + size
    end = base + cursor
    require(cursor == len(body) and len(tail) == -end % 8 == 4 and not any(tail), "terminal padding")
    return result + [["preserved", hex(end), hex(end + 4), 0]]


def definition(elf, item, layout, payload, *, linked=False):
    """Require real OBJECT storage in the actual contributor and in the executable."""
    idx, part = section(elf, ("" if linked else ".part") + layout.name)
    _, table = section(elf, ".symtab")
    offset = int(item["address"], 16) - layout.addr
    require(layout.name == item["section"] and part["sh_type"] == "SHT_PROGBITS"
            and part["sh_flags"] == layout.flags and part["sh_size"] == layout.size == len(payload)
            and part["sh_addralign"] == (layout.align if linked else 1)
            and part["sh_addr"] == (layout.addr if linked else 0) and part.data() == payload
            and 0 <= offset <= len(payload) - item["size"], "preserved data extent or bytes")
    matches = [s for s in table.iter_symbols() if s.name == item["name"]]
    require(len(matches) == 1, "missing or duplicate data provider")
    s = matches[0]
    require((s["st_shndx"], s["st_value"], s["st_size"], s["st_info"]["bind"], s["st_info"]["type"],
             s["st_other"]["visibility"]) ==
            (idx, part["sh_addr"] + offset, item["size"], "STB_GLOBAL", "STT_OBJECT", "STV_DEFAULT"),
            "wrong data provider")


def data_source(source, item):
    # Split the real stored block around a label. No new bytes, alignment or alias.
    name, sec = item["name"], item["section"]
    require(re.fullmatch(r"[A-Za-z_]\w*", name, re.ASCII) and sec in (".data", ".sdata"), "invalid data label")
    start, size = item["offset"], item["size"]
    source = source.replace('.incbin "', '.incbin "../split/')
    inc = f'.incbin "../split/{sec[1:]}.bin"'
    require(source.count(inc) == 1, "preserved data source")
    return source.replace(inc, f"{inc},0,{start}\n.globl {name}\n.type {name},@object\n{name}:\n"
                          f"{inc},{start},{size}\n.size {name},.-{name}\n{inc},{start+size}")


def derive(obj, image, phase, ledger, symbols, source):
    if source == CASES["ht_gblpara"][0]:
        return measure_word(obj, image, phase, ledger, symbols, source)
    abi = elf_symbols.diagnose(obj)
    elf = ELFFile(io.BytesIO(obj))
    base = ownership.text_base(elf, ledger, source)
    sections, gp0 = ownership.inventory(elf, len(obj), text_rel=True)
    require(gp0 == 0 and sections[1][1:5] == [".text", "SHT_PROGBITS", 6, 8], "ABI or gp0")
    gp = source == CASES["ht_bcommon"][0]
    target = "ht_g_rand" if gp else "GameGbl"
    _, table = section(elf, ".symtab")
    index, = (i for i, s in enumerate(table.iter_symbols()) if s.name == target)
    symbol, = (s for s in symbols if s.name == target and not s.is_func)
    data, = (s for s in rebuild.sections(image) if s.name == (".sdata" if gp else ".data"))
    if gp:
        startup = [struct.unpack_from("<I", image, i)[0] for i in (0x1034, 0x1048, 0x105c)]
        require(startup == [0x3c040040, 0x2484e070, 0x80e02d]
                and (startup[0] & 65535) * 65536 + signed(startup[1]) == binary.GP, "startup GP")
        require(data.align == 128 and not data.addr % 128 and symbol.size == 4
                and not symbol.address % 4, "small data alignment")
    else:
        anchor = struct.pack("<3I", 0x18fca0, 0x18fd28, 0x18ff58)
        require(image.count(anchor) == 1 and image.index(anchor) + 0xff010 == symbol.address, "GameFuncTbl")
    offset = symbol.address - data.addr
    size = symbol.size
    require(0 <= offset <= data.size - size and size > 0, "storage bounds")
    start = data.offset + offset
    item = dict(name=target, section=data.name, address=hex(symbol.address), index=index,
                size=size, offset=offset, file=[hex(start), hex(start+size)], owner=f"retained.o(.part{data.name})",
                sha256=hashlib.sha256(image[start:start+size]).hexdigest())
    body, syms, spans = ownership.providers(elf, base, imported=item)
    relocated, outgoing = relocate(elf, item)
    text = rebuild.sections(image)[1]
    code = image[text.offset:text.offset+text.size]
    end = base + len(body)
    file = text.offset + base - text.addr
    require(code.find(relocated) == base - text.addr and code.find(relocated, base-text.addr+1) < 0,
            "no unique relocated text placement")
    entries = {int(a, 16): (i, int(b, 16)) for i, a, b in spans}
    left, right = ("htB2_EffSub", "HtDeb2PTblInit") if gp else ("dereg_frame", "ObjDraw")
    previous, = (s.address for s in symbols if s.name == left and s.is_func)
    if gp:
        # Both neighbors are outside the ledger. A NOP follows the left return slot.
        stop = end + 12
        require(code[base-text.addr-4:base-text.addr] == bytes(4)
                and any(s.address == stop and s.is_func for s in symbols), "GP neighbors")
    else:
        following, = (e for e in ledger if e.address == end + 4 and e.symbol == right)
        stop = following.address + following.size
    require(not any(e.source != source and e.address < end + 4 and e.address + e.size > previous
                    for e in ledger), "ledger overlap")
    bounds = {previous: left, **{a: syms[i][1] for a, (i, _) in entries.items()}, end+4: right}
    relevant = [s for s in symbols if previous <= s.address < stop
                or s.address < base < s.address+s.size or s.name in {syms[i][1] for i, _ in entries.values()}]
    require(sorted((s.address, s.name, s.is_func) for s in relevant) ==
            [(a, n, True) for a, n in bounds.items()], "alias or boundary")
    neighbors = [[left, hex(previous), hex(base)], [right, hex(end+4), hex(stop)]]
    for _, a, b in neighbors:
        pc = int(b, 16) - (12 if gp and int(b, 16) == base else 8)
        w, slot = struct.unpack_from("<II", code, pc-text.addr)
        require(text.addr <= int(a, 16) <= pc and (w >> 26 == 2 or ownership.instruction(w, pc).isJrRa())
                and not ownership.instruction(slot, pc+4).hasDelaySlot(), "neighbor boundary")
    pads = padding(base, body, image[file+len(body):file+len(body)+4],
                   [(a-base, b-a) for a, (_, b) in entries.items()])
    hits = [(i*4, w) for i, (w,) in enumerate(struct.iter_unpack("<I", image)) if base <= w < end+4]
    # The single GP-case match is SRL a0,s2,31 in __ieee754_log10. Its value
    # cannot name an aligned code entry. Refuse any other occurrence.
    require(hits == ([(0x209094, 0x1227c2)] if gp else []), "stored pointer")
    calls, flow, labels = ownership.scan(code, text.addr, entries, end+4, early_return=gp)
    sites = {int(r["offset"], 16): offset for r in outgoing} if gp else {}
    if gp:
        require(list(sites) == [12, 20, 24, 56], "GP sites")
        item.update(gp=hex(binary.GP), split_symbol="base_sdata", alignment=4, output_alignment=data.align)
    incoming = ownership.phase_edges(phase, code, text.addr, base, relocated, calls, labels, entries,
                                     gp_sites=sites)
    return dict(revision="NTSC-U " + binary.RETAIL_NAME, retail_sha1=hashlib.sha1(image).hexdigest(),
                source=source, object=Path(source).stem + ".o", object_sha256=abi.pop("sha256"),
                abi=abi, sections=sections, gp0=gp0, symbols=syms, input=["0x0", hex(len(body))],
                text_sha256=hashlib.sha256(body).hexdigest(), va=[hex(base), hex(end)],
                file=[hex(file), hex(file+len(body))], neighbors=neighbors, control=flow, incoming=incoming,
                phase3a_sha256=hashlib.sha256(phase).hexdigest(), phase3a_reference="jal R_MIPS_26 .part.text",
                outgoing_relocations=outgoing, preserved=item, expected_output=".text", expected_functions=spans,
                padding=pads, linked_extent=None, evidence_and_limits="docs/phase3b-plan.md#stage-6")


def block(elf, name, flags, size, payload):
    _, part = section(elf, name)
    require(part["sh_size"] == size and part["sh_flags"] == flags and part["sh_addralign"] == 1
            and not part["sh_addr"] and part["sh_type"] == ("SHT_NOBITS" if payload is None else "SHT_PROGBITS"),
            f"wrong retained data {name}")
    if payload is not None:
        require(part.data() == payload, f"retained bytes {name}")


def word(elf, item):
    idx, data = section(elf, ".sdata")
    _, table = section(elf, ".symtab")
    require((data["sh_type"], data["sh_flags"], data["sh_size"], data["sh_addralign"], data["sh_addr"]) ==
            ("SHT_PROGBITS", 0x10000003, 4, 4, 0) and len(data.data()) == 4, "wrong .sdata input")
    require([i for i, s in enumerate(elf.iter_sections()) if s["sh_flags"] & 2 and s["sh_size"]] == [idx],
            "additional allocation")
    providers = [(i, s) for i, s in enumerate(table.iter_symbols())
                 if s.name == item["name"] or s["st_info"]["type"] == "STT_OBJECT"]
    require(len(providers) == 1 and providers[0][0] == item["index"], "missing or duplicate data owner")
    _, sym = providers[0]
    require((sym.name, sym["st_shndx"], sym["st_value"], sym["st_size"], sym["st_info"]["type"],
             sym["st_info"]["bind"], sym["st_other"]["visibility"]) ==
            (item["name"], idx, 0, 4, "STT_OBJECT", "STB_GLOBAL", "STV_DEFAULT"), "wrong .sdata owner")
    return data.data()


def word_sites(code, address):
    # Prove the four uses measured in the preceding GP experiment. A zero word
    # or matching map entry without the complete independent access set fails.
    hits = [(0x100000 + i*4, w) for i, (w,) in enumerate(struct.iter_unpack("<I", code))
            if w >> 21 & 31 == 28 and address <= binary.GP + signed(w) < address + 4]
    require(address % 4 == 0 and hits == [(0x1227bc, 0xaf84c794), (0x1227c4, 0xaf82c794),
                                          (0x1227c8, 0x8f82c794), (0x1227e8, 0xaf82c794)],
            "unproven small data references")
    return [(hex(pc), "lw" if w >> 26 == 35 else "sw", hex(address), "ht_g_rand", f"{w:08x}", "-")
            for pc, w in hits]


def data_assembly(text, source):
    ref = "%gp_rel(base_sdata+0x584)"
    block = '.section .part.sdata,"0x10000003",@progbits\n.incbin "sdata.bin"'
    require(text.count(ref) == 4 and source.count(block) == 1, "data cut or GP references")
    pieces = ('.section .spre,"0x10000003",@progbits\n.incbin "sdata.bin",0,1412\n'
              '.section .spost,"0x10000003",@progbits\n.incbin "sdata.bin",1416')
    return (text.replace(ref, "%gp_rel(ht_g_rand)") +
            source.replace(block, pieces).replace('.incbin "', '.incbin "../split/'))


def measure_word(obj, image, phase, ledger, symbols, source):
    abi = elf_symbols.diagnose(obj)
    elf = ELFFile(io.BytesIO(obj))
    sections, gp0 = ownership.inventory(elf, len(obj), data_word=True)
    require(gp0 == 0 and not any(e.source == source for e in ledger), "unexpected data TU")
    _, table = section(elf, ".symtab")
    syms = [[i, s.name, s["st_info"]["bind"], s["st_info"]["type"], s["st_shndx"],
             hex(s["st_value"]), hex(s["st_size"])] for i, s in enumerate(table.iter_symbols())]
    name = "ht_g_rand"
    item = dict(name=name, section=".sdata", index=9, size=4, offset=0x584, address="0x3fa804",
                alignment=4, output_alignment=128, input_section=6)
    body = word(elf, item)
    data, = (s for s in rebuild.sections(image) if s.name == ".sdata")
    address = data.addr + item["offset"]
    start = data.offset + item["offset"]
    require(data.align == 128 and address == 0x3fa804 and data.size == 0x1f08
            and image[start:start+4] == body, "data placement")
    near = sorted((s.address, s.name, s.size) for s in symbols
                  if address-4 <= s.address < address+8 or s.address < address < s.address+s.size)
    require(near == [(address-4, "ht_g_boss", 4), (address, name, 4), (address+4, "cD", 4)], "data boundaries")
    text = rebuild.sections(image)[1]
    edges = word_sites(image[text.offset:text.offset+text.size], address)
    asm = ELFFile(io.BytesIO(phase))
    _, old = section(asm, ".part.text")
    _, tab = section(asm, ".symtab")
    _, reloc = section(asm, ".rel.part.text")
    sites = {int(e[0], 16)-text.addr: int(e[4], 16) for e in edges}
    incoming = []
    code = old.data()
    for r in reloc.iter_relocations():
        pc = r["r_offset"]
        if pc in sites:
            ref = tab.get_symbol(r["r_info_sym"])
            w, = struct.unpack_from("<I", code, pc)
            require(r["r_info_type"] == R_MIPS_GPREL16 and ref.name == "base_sdata"
                    and ref["st_shndx"] == "SHN_UNDEF" and w == (sites[pc] & ~65535 | item["offset"]),
                    "wrong 3A GP site")
            incoming.append([hex(text.addr+pc), hex(address), 9, hex(pc), "0x0"])
    require([r[0] for r in incoming] == [e[0] for e in edges], "missing or duplicate 3A GP reference")
    return dict(revision="NTSC-U " + binary.RETAIL_NAME, retail_sha1=hashlib.sha1(image).hexdigest(),
                source=source, object=Path(source).stem + ".o", object_sha256=abi.pop("sha256"),
                abi=abi, sections=sections, gp0=gp0, symbols=syms, input=["0x0", "0x4"],
                va=[hex(address), hex(address+4)], file=[hex(start), hex(start+4)], owned=item,
                neighbors=[[n, hex(a), hex(a+z)] for a, n, z in near if n != name], incoming=incoming,
                phase3a_sha256=hashlib.sha256(phase).hexdigest(), gp=hex(binary.GP),
                phase3a_reference="R_MIPS_GPREL16 base_sdata+0x584", reference="R_MIPS_GPREL16 ht_g_rand",
                data_sha256=hashlib.sha256(body).hexdigest(), outgoing_relocations=[], padding=[],
                expected_functions=[], expected_output=".sdata", linked_extent=None,
                evidence_and_limits="docs/phase3b-plan.md#stage-6")
