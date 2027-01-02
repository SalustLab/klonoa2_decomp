"""Structural evidence for non-pointer words in the pinned NTSC-U image.

Light arrays, packed messages and route commands require additional
REL evidence in compiled data. No witness applies to a reference into text padding.
"""
import re
import struct
from itertools import pairwise

from . import binary, compare, format_fields, message_fields, rebuild, section_data
from .compare import R_MIPS_26, R_MIPS_32, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction, require
from .ui_fields import rows, sequence


def overlays(image, sections):
    """Cross-check DVP directory entries with the actual VIF MPG commands."""
    by_name = {s.name: s for s in sections}
    vu, tab, strings = (by_name[n] for n in (".vudata", ".DVP.ovlytab", ".DVP.ovlystrtab"))
    entries = [s for s in sections if s.kind == 0x7ffff421]
    require(tab.kind == 0x7ffff420 and tab.entsize == 12 and tab.size == 12*len(entries)
            and tab.link == sections.index(strings) and strings.kind == 3, "overlay directory")
    names = image[strings.offset:strings.offset+strings.size]
    result = set()
    for i, sec in enumerate(entries):
        key, start, dest = struct.unpack_from("<III", image, tab.offset+12*i)
        off = key - strings.addr
        require(0 < off < len(names) and not names[off-1] and names.startswith(sec.name.encode()+b"\0", off)
                and sec.flags == 5 and sec.name.startswith(".DVP.overlay."), "overlay identity")
        if not vu.addr <= start < vu.addr+vu.size:
            continue
        stop = start + sec.size
        require(start >= vu.addr+4 and not start % 8 and stop <= vu.addr+vu.size
                and 0 < sec.size <= 2048 and not sec.size % 8 and not dest % 8
                and dest + sec.size <= 16384, "overlay bounds")
        command, = struct.unpack_from("<I", image, vu.offset+start-vu.addr-4)
        require(command == 0x4a000000 | (sec.size//8 % 256) << 16 | dest//8
                and result.isdisjoint(range(start-4, stop, 4)), "ambiguous MPG payload")
        result.update(range(start, stop, 4))
    return result


def two_over_pi():
    """66 base-2^24 digits. Machin's formula with 64 guard bits."""
    scale = 1 << (66*24 + 64)

    def atan_inverse(x):
        total, power, divisor = 0, scale//x, 1
        while power:
            total += power // divisor
            power = -(abs(power)//(x*x)) if power > 0 else abs(power)//(x*x)
            divisor += 2
        return total

    pi = 16*atan_inverse(5) - 4*atan_inverse(239)
    digits = (2*scale*scale//pi >> 64).to_bytes(66*3, "big")
    return b"".join(digits[i:i+3][::-1]+b"\0" for i in range(0, len(digits), 3))


def reduction_limbs(retail):
    """Find the complete range reduction table, never an isolated digit."""
    ro = retail.section(".rodata")
    digits = two_over_pi()
    start = ro.data.find(digits)
    if start < 0 or (ro.address+start) % 4 or ro.data.rfind(digits) != start:
        return range(0)
    base = ro.address+start
    return range(base, base+len(digits), 4)


def ascii_literal(listing, payload):
    """Bind one aligned GCC string (possibly split over several .ascii lines) to a .rdata label."""
    if not re.fullmatch(rb"[\t -~]+\0", payload):
        return False
    encoded = payload[:-1].replace(b"\\", b"\\\\").replace(b"\t", b"\\t").replace(b'"', b'\\"') + b"\\000"
    groups = re.finditer(rb'(?m)^\t\.align\t3\n\$LC[0-9]+:\n((?:\t\.ascii\t"[^\n]*"\n)+)', listing)
    matches = 0
    for group in groups:
        if b"".join(line[9:-1] for line in group[1].splitlines()) != encoded:
            continue
        switches = re.findall(rb"(?m)^\t\.(?:[sr]?data|s?bss|text|rodata|section|previous)\b.*", listing[:group.start()])
        if not switches or switches[-1] != b"\t.rdata":
            return False
        matches += 1
    return matches == 1


def compiled_literal(retail, unit, site, listing):
    """Verify a complete compiler constant, independent of the address its last word resembles."""
    parts = [p for p in unit.data if p.section == p.selector == ".rodata" and p.obj == unit.obj
             and p.start <= site and site+4 <= p.start+p.size]
    if len(parts) != 1 or site % 4:
        return None
    part, = parts
    limbs = reduction_limbs(retail)
    digits = site in limbs
    if digits:
        base, end = limbs.start, limbs.stop
    else:
        end = site+4
        raw = retail.read(part.start, end-part.start)
        if not raw:
            return None
        start = raw.rfind(b"\0", 0, len(raw)-1)+1
        base = part.start+start
        if base % 8 or not ascii_literal(listing, raw[start:]):
            return None
    if (base < part.start or end > part.start+part.size
            or any(a < end and base < a+max(1, s.size) for a, row in retail.at.items() for s in row)
            or any(base <= pc < end for pc, *_ in unit.relocations)):
        return None
    members = [s for s in unit.symbols if s.section == ".rodata" and s.address < end
               and base < s.address+max(1, s.size)]
    if digits:
        if not (len(members) == 1 and members[0].local and members[0].kind == "STT_OBJECT"
                and members[0].obj == unit.obj and members[0].address == base and members[0].size == end-base):
            return None
    elif members:
        return None
    refs = [(pc, kind) for pc, kind, name, addr in unit.relocations if name == ".rodata" and addr == base]
    for high, kind in refs:
        if kind == R_MIPS_32 and not digits and any(
                s.obj == unit.obj and s.section in (".data", ".sdata") and s.kind == "STT_OBJECT"
                and s.address <= high <= s.address+s.size-4 and (high-s.address) % 4 == 0 for s in unit.symbols):
            return "ASCII terminator"
        if kind != R_MIPS_HI16:
            continue
        reg = retail.word(high) >> 16 & 31
        if reg and any(k == R_MIPS_LO16 and high < low
                       and (retail.word(high), retail.word(low)) == address_pair(base, reg)
                       and any(s.kind == "STT_FUNC" and s.obj == unit.obj and s.address <= high
                               and low <= s.address+s.size-4 for s in unit.symbols) for low, k in refs):
            return "2/pi" if digits else "ASCII terminator"
    return None


def frame_headers(retail):
    """Only the CIE's CFA rule, never a frame's initial code address."""
    data = retail.section(".data")
    code = retail.section(".text")
    word = retail.word
    result = set()
    # reg_frame passes the null-terminated vector at the head of .data.
    for offset in range(0, data.size-3, 4):
        cie = word(data.address+offset)
        if not cie:
            return result
        if cie % 4 or retail.section_of(cie) != data:
            return set()
        # v1, empty augmentation, alignment 1/-8, RA 64, def_cfa sp,0.
        if retail.read(cie, 20) != struct.pack("<5I", 16, 0, 0x78010001, 0x1d0c40, 0x1f4009):
            continue
        cursor = cie + 20
        while cursor+4 <= data.address+data.size:
            length = word(cursor)
            if not length:
                if cursor > cie+20:
                    result.add(cie+12)
                break
            if length < 12 or length % 4 or cursor+4+length > data.address+data.size:
                break
            pc, size = word(cursor+8), word(cursor+12)
            if (cursor+4-word(cursor+4) != cie or (pc | size) & 3
                    or not code.address <= pc < pc+size <= code.address+code.size):
                break
            cursor += length+4
    return set()


def _saved_registers(retail, start, size, begin, end):
    """Decode a complete v1 CFI prologue. Cross-check each rule against the EE store."""
    data = retail.read(begin, end-begin)
    offset = frame = 0
    pc = start
    seen = set()
    while offset < len(data) and data[offset]:
        if data[offset] != 4 or offset+6 > len(data):  # DW_CFA_advance_loc4
            return set()
        step = struct.unpack_from("<I", data, offset+1)[0]
        if not step or step % 4 or pc + step > start + size:
            return set()
        pc += step
        offset += 5
        op = data[offset]
        offset += 1
        if offset >= len(data):
            return set()
        value = data[offset]
        offset += 1
        if not frame:
            if op != 14 or step != 4:  # DW_CFA_def_cfa_offset
                return set()
            if value & 128:
                if offset == len(data) or not 0 < data[offset] < 128:
                    return set()
                value = (value & 127) + (data[offset] << 7)
                offset += 1
            if not value or value % 16 or retail.word(start) != 0x27bd0000 | (-value & 65535):
                return set()
            frame = value
            continue
        if op == 5 and value == 64 and offset < len(data):  # extended return column
            reg, value = 31, data[offset]
            offset += 1
        elif 0x90 <= op <= 0x97 or op == 0x9e:
            reg = op & 63
        else:
            return set()
        if not 0 < value < 128 or value*8 > frame or reg in seen:
            return set()
        if retail.word(pc-4) != 0xffa00000 | reg << 16 | (frame - value*8):
            return set()
        seen.add(reg)
    # Only a final aligned word ending in a compact register rule and zero fill.
    if not seen or any(data[offset:]) or len(data)-offset > 2 or data[offset-2] >> 6 != 2:
        return set()
    return {end-4}


def frame_offsets(retail):
    result = set()
    for header in frame_headers(retail):
        cursor = header+8
        while retail.word(cursor):
            end = cursor+4+retail.word(cursor)
            result.update(_saved_registers(retail, retail.word(cursor+8), retail.word(cursor+12), cursor+16, end))
            cursor = end
    return result


def glyphs(retail, fonts, languages):
    """Follow the exact renderer's GIM_FORM and terminated s16 tables."""
    data = retail.section(".data")

    def pointers(addr, size):
        require(0 < size and not (addr | size) & 3 and data.address <= addr
                and addr+size <= data.address+data.size, "table bounds")
        return [retail.word(p) for p in range(addr, addr+size, 4)]

    result, counts = set(), []
    for table in pointers(*fonts):
        first = pointers(table, 4)[0]
        require(data.address <= first < table < fonts[0] and not (table-first) % 16, "font extent")
        count = (table-first)//16
        require(pointers(table, 4*count) == list(range(first, table, 16)), "font form pointers")
        counts.append(count)
        for form in range(first, table, 16):
            width, height = struct.unpack("<hh", retail.read(form+12, 4))
            require(0 < width <= 128 and 0 < height <= 128, "glyph dimensions")
            result.add(form+12)
    lower = sum(fonts)
    for table, size in sorted(languages):
        entries = pointers(table, size)
        require(entries[0] == lower, "string pool start")
        for a, b in pairwise(entries+[table]):
            require(a < b <= table and not a % 8, "string extent")
            font, *codes = struct.unpack(f"<{(b-a)//2}h", retail.read(a, b-a))
            require(0 <= font < len(counts) and 0 in codes, "font or terminator")
            end = codes.index(0)
            require(not any(codes[end:]) and len(codes)-end <= 4 and
                    all(-1050 <= c <= counts[font] for c in codes[:end]), "glyph code or padding")
            result.update(range(a, a+2*(end+1), 4))
        lower = table+size
    return result


def address_pair(addr, reg):
    return (0x3c000000 | reg << 16 | (addr+0x8000) >> 16,
            0x24000000 | reg << 21 | reg << 16 | addr & 65535)


def point_events(retail, table, fields):
    """Prove the two s16 fields via an indexed LH on the returned record."""
    addr, size = table
    result = set()
    for pc, kind, _, dest in fields:
        if kind != R_MIPS_26 or retail.word(pc) != 0x0c000000 | dest >> 2:
            continue
        # Load a table entry indexed by a0, returning the record in v0.
        if retail.read(dest, 24) != struct.pack("<6I", *address_pair(addr, 2), 0x42080, 0x822021,
                                               0x03e00008, 0x8c820000):
            continue
        slot = retail.word(pc+4)
        index = slot & 65535
        if slot >> 16 != 0x2404 or 4*index >= size or retail.word(pc+8) != 0x0040202d:
            continue
        record = retail.word(addr+4*index)
        mapped = retail.at.get(record, ())
        if len(mapped) != 1 or mapped[0].is_func or mapped[0].size != 28:
            continue
        # (index & 1) << 1, +20 from a0, indexed signed halfword.
        pair = struct.pack("<5I", 0x30630001, 0x31840, 0x24820014, 0x431021, 0x84420000)
        # The longer form branches away on a set game flag. On the
        # fallthrough the branch-likely slot is annulled, preserving a0.
        guard = struct.pack("<8I", 0x3c020035, 0xdc430788, 0x3c020040, 0x621024,
                            0x54400012, 0x200202d, 0x31af8, 0x3183f)
        if (retail.read(pc+12, len(pair)) == pair or
                retail.read(pc+12, len(guard+pair)) == guard+pair):
            result.add(record+20)
    return result


def point_event_sites(retail, table, fields):
    """Direct event loads need a sibling proving both signed halves of the same record layout."""
    calls = [r for r in fields if r[2] == "kzWM_Get_PointInfo"]
    result = point_events(retail, table, calls)
    addr, size = table
    records = rows(retail, addr, 32)
    if (size != 4*len(records) or not any(r+20 in result for r in records)
            or retail.addresses_of("Points") != [addr]):
        return result
    rels = set(fields)
    relocated = {pc for pc, _, _, _ in fields}
    event, vision = (retail.addresses_of(n) for n in ("clear_event_no", "point_vision"))
    if (len(event) != 1 or len(vision) != 1 or event == vision
            or any(a % 4 or not -32768 <= a-retail.gp < 32768 for a in event+vision)):
        return result
    for pc, kind, name, getter in calls:
        if (kind != R_MIPS_26 or retail.addresses_of(name) != [getter]
                or (getter, R_MIPS_HI16, "Points", addr) not in rels
                or (getter+4, R_MIPS_LO16, "Points", addr) not in rels
                or not sequence(retail, getter, *address_pair(addr, 2), 0x42080, 0x822021, 0x03e00008, 0x8c820000)
                or (pc+12, R_MIPS_GPREL16, "clear_event_no", event[0]) not in rels
                or (pc+20, R_MIPS_GPREL16, "point_vision", vision[0]) not in rels):
            continue
        index = retail.word(pc+4) & 65535
        if (index >= len(records) or not sequence(retail, pc, 0x0c000000 | getter >> 2, 0x24040000 | index,
                0x84430014, 0xaf830000 | (event[0]-retail.gp) & 65535,
                0x84420010, 0xaf820000 | (vision[0]-retail.gp) & 65535)):
            continue
        record = records[index]
        mapped = retail.at.get(record, ())
        # These handlers use only the first entry. Require duplicate vision, event and place pairs.
        if (len(mapped) == 1 and not mapped[0].is_func and mapped[0].size == 28 and not retail.word(record+28)
                and all(retail.read(record+i, 2) == retail.read(record+i+2, 2) for i in (16, 20, 24))
                and relocated.isdisjoint(range(record+20, record+24))):
            result.add(record+20)
    return result


def dma_images(retail, fields):
    """Recognise a relocated image argument followed by a DMAREF / DIRECT writer."""
    refs = {pc: (kind, name, dest) for pc, kind, name, dest in fields}
    result = set()
    for pc, (kind, name, addr) in refs.items():
        if kind != R_MIPS_HI16 or addr % 16 or refs.get(pc+4) != (R_MIPS_LO16, name, addr):
            continue
        call = refs.get(pc+8)
        if not call or call[0] != R_MIPS_26 or retail.section_of(addr) != retail.section(".data"):
            continue
        dest = call[2]
        func = retail.function_at.get(dest)
        if not func or func.name != call[1] or retail.word(pc+12) >> 16 != 0x24c6:
            continue
        if retail.read(pc, 12) != struct.pack("<3I", *address_pair(addr, 5), 0x0c000000 | dest >> 2):
            continue
        # The straight-line packet writer preserves a1 until the REF.
        # GIF IMAGE, REF and VIF DIRECT must agree on the transfer size.
        for site in range(dest, dest+func.span-35, 4):
            op = retail.word(site)
            if op != 0x5283c:
                major = op >> 26
                if major == 0:
                    if op & 63 not in (37, 60) or op >> 11 & 31 == 5:  # or, dsll32
                        break
                elif major not in (9, 13, 15, 43, 63) or op >> 16 & 31 == 5:
                    break
                continue
            count = retail.word(site+8) & 65535
            tag = struct.pack("<6I", 0x3c021800, 0x2103c, 0x34428000 | count,
                              0xfc820060, 0xfc830068, 0x24830070)
            if not 0 < count < 0x8000 or site < dest+24 or retail.read(site-24, 24) != tag:
                break
            tail = struct.pack("<9I", 0x5283c, 0x3c023000, 0x34420000 | count, 0xa22825,
                               0xfc850070, 0xac600008, 0x3c025000, 0x34420000 | count, 0xac62000c)
            if retail.read(site, len(tail)) == tail and retail.read(addr, count*16) is not None:
                result.update(range(addr, addr+count*16, 4))
            break
    return result


def _gim_argument(retail, unit, start):
    """Track a0 to s1 and keep it live across the two width paths and packet calls."""
    delay = False
    for pc in range(start, start+0x1d8, 4):
        word = retail.word(pc)
        ins = instruction(word, pc)
        reg = 4 if pc <= start+0x40 else 17
        if (not ins.isValid() or (word >> 11 & 31 == reg and ins.modifiesRd())
                or (word >> 16 & 31 == reg and ins.modifiesRt())
                or (word >> 21 & 31 == reg and ins.modifiesRs())):
            return False
        if ins.hasDelaySlot():
            if delay or pc <= start+0x40:
                return False
            if word >> 26 == 3:
                dest = ins.getInstrIndexAsVram()
                if (dest not in retail.function_at or start <= dest < start+0x390
                        or (pc, R_MIPS_26, ".text", dest) not in unit.relocations):
                    return False
            elif (pc-start, word) not in ((0xf0, 0x1040000d), (0x120, 0x1000000b)):
                return False
        elif ins.getOpcodeName() not in ("nop", "addiu", "and", "andi", "daddu", "dsll", "dsll32",
                                         "dsrl", "lbu", "ld", "lhu", "lui", "movn", "or", "ori",
                                         "sb", "sd", "sh", "slt", "sra", "sw"):
            return False
        delay = ins.hasDelaySlot()
    return not delay and retail.word(start+0x40) == 0x0080882d


def _gim_upload(retail, unit, start):
    """Follow the compiled PSMT4 switch arm through the single GIF image transfer."""
    # Save a0 in s1. The format byte at +19 selects one of 21 cases,
    # with the pixel argument (s1+32) loaded in the branch delay slot.
    high, case = start+0x1e8, start+0x224
    tables = [a for pc, kind, name, a in unit.relocations
              if pc == high and kind == R_MIPS_HI16 and name == ".rodata"]
    if len(tables) != 1:
        return False
    table, = tables
    if (table % 4 or retail.section_of(table) != retail.section(".rodata")
            or not any(p.section == ".rodata" and p.obj == unit.obj and p.start <= table
                       and table+84 <= p.start+p.size for p in unit.data)
            or (high+8, R_MIPS_LO16, ".rodata", table) not in unit.relocations
            or (table+80, R_MIPS_32, ".text", case) not in unit.relocations
            or not sequence(retail, table+80, case)):
        return False
    hi, lo = address_pair(table, 2)
    return (_gim_argument(retail, unit, start)
            and sequence(retail, high-16, 0x92230013, 0x2c620015, 0x10400012, 0x26250020, hi,
                         0x31880, lo, 0x621821, 0x8c640000, 0x800008, 0)
            # Case 20 sets four bits per pixel. Multiply by width and height,
            # round the byte count up to qwords and skip the split at <= 0x7fff.
            and sequence(retail, case, 0x10000002, 0x24020004, 0x102d, 0x962c001c, 0xa0582d, 0x962d001e,
                         0x4c1018, 0x8e040010, 0x4d1018, 0x210c2, 0x2442000f, 0x10800005, 0x25102,
                         0xde020018, 0x8e030020, 0x431025, 0xfc820000, 0x24027fff, 0x4a102b,
                         0x10400028, 0xae000020)
            # The unsplit path uses t2 for both counts and t3 for the DMA address.
            and sequence(retail, start+0x314, 0x8e090000, 0x8e020004, 0x3c031000, 0x8e070008,
                         0xa303c, 0x24420001, 0x3c044000, 0x431025, 0x6303e, 0x34038000, 0x31b3c,
                         0x24e50001, 0xc33025, 0x8e08000c, 0x1442025, 0x2103c, 0xfe060018, 0x2103e,
                         0x52900, 0x4203c, 0xfd020000, 0xa92821, 0x71900, 0x4203e, 0xb303c,
                         0x24a20010, 0x862025, 0x1231821, 0x24e70003, 0xae030010, 0xfca40000))


def gim_pixels(retail, units):
    """Only complete retained four-bit pixel qwords between the image and CLUT headers."""
    data, text = retail.section(".data"), retail.section(".text")
    header = struct.pack("<4s6I", b"GIM\0", 1, 0, 0, 0x14010000, 0, 0)
    off = data.data.find(header)
    base = data.address+off
    if off < 0 or off != data.data.rfind(header) or base % 16 or off+32 > data.size:
        return set()
    width, height = struct.unpack_from("<HH", data.data, off+28)
    pixels = width*height
    begin = base+32
    clut = begin+pixels//2
    end = clut+16+16*4
    after = retail.at.get(end, ())
    mapped = [s for a, row in retail.at.items() for s in row if a < end and base < a+max(1, s.size)]
    if (not width or not height or pixels % 32 or pixels//32 > 0x7fff or end > data.address+data.size
            or not sequence(retail, clut, 0x10000, 0, 0, 0x20008)
            or len(after) != 1 or after[0].is_func
            or any(p.start < end and base < p.start+p.size for u in units for p in u.data)):
        return set()

    # The non-zero field takes the fallthrough. LUI in the delay slot
    # and ADDIU form the image address in s0, then pass it intact as a0.
    hi, lo = address_pair(base, 16)
    setup = struct.pack("<8I", 0x8c620010, 0x10400019, hi, 0x0260282d, lo, 0x24063e40, 0x0200202d, 0x24073e00)
    pos = text.data.find(setup)
    pc = text.address+pos
    if (pos < 0 or pos != text.data.rfind(setup) or pc % 4
            or not any(f.address <= pc and pc+112 <= f.address+f.span for f in retail.functions)):
        return set()
    call, slot = struct.unpack_from("<II", text.data, pos+32)
    target = ((pc+36) & 0xf0000000) | ((call & 0x3ffffff) << 2)
    fn = retail.function_at.get(target)
    if call >> 26 != 3 or slot != 0x264824e0 or not fn or len(retail.at[target]) != 1:
        return set()
    owners = [u for u in units for s in u.symbols if s.address == target and s.kind == "STT_FUNC"
              and s.section == ".text" and s.obj == u.obj and not s.local and 0x390 <= s.size <= fn.span
              and u.covers(target, s.size)]
    if len(owners) != 1 or not _gim_upload(retail, owners[0], target):
        return set()
    callers = [u for u in units for p in u.text_sections if p.start < pc+40 and pc < p.start+p.size]
    if callers or mapped:
        # A compiled caller replaces the retained argument proof only when its
        # RELs name the full mapped image and the verified PSMT4 uploader.
        if len(callers) != 1 or len(mapped) != 1:
            return set()
        caller, = callers
        item, = mapped
        if (item.is_func or item.address != base or item.size != end-base or retail.by_name[item.name] != mapped
                or not caller.covers(pc, 40)
                or not any(s.name == item.name and s.section == ".data" and s.address == base
                           and s.kind == "STT_OBJECT" and s.size in (0, item.size) for s in caller.imports)
                or not {(pc+8, R_MIPS_HI16, item.name, base), (pc+16, R_MIPS_LO16, item.name, base),
                        (pc+32, R_MIPS_26, fn.name, target)} <= set(caller.relocations)):
            return set()
    return set(range(begin, clut, 4))


def route_distances(retail, *, compiled=False):
    """PT96A commands reached through the counted game-puppet descriptor list."""
    init = retail.lookup("hr_init_obcon")
    factory = retail.lookup("hr_init_obconM")
    handler = retail.lookup("hr_gipt_check")
    check = retail.lookup("hr_strt_check")
    word = retail.word
    # The dispatch loads a halfword. Only the full compiled REL proof can
    # establish the eight-byte-aligned layout and the optional flag at +2.
    alignment = 8 if compiled else 16
    headers = (0x307, 0x10307) if compiled else (0x307,)
    # Command 0x307 dispatches to the comparison of mc with the u32 at +8.
    body = retail.read(handler.address, handler.span)
    compare = retail.read(check.address, check.span)
    if (struct.pack("<I", 0x24170307) not in body or
            struct.pack("<II", 0x8c820008, 0x00c2102b) not in compare):
        return set()
    call = struct.pack("<4I", 0x0260202d, 0x8fa50004, 0x8fa60000, 0x0c000000 | check.address >> 2)
    for pc in range(handler.address, handler.address+handler.span-7, 4):
        branch = word(pc+4)
        if word(pc) == 0x96630000 and branch >> 16 == 0x1077:
            target = pc+8+4*(branch & 65535)
            if target+len(call) <= handler.address+handler.span and retail.read(target, len(call)) == call:
                break
    else:
        return set()
    data = retail.section(".data")
    result = set()
    for pc in range(init.address, init.address+init.span-15, 4):
        if word(pc) != 0x24040002 or word(pc+8) != 0x0c000000 | factory.address >> 2:
            continue
        high, low = word(pc+4), word(pc+12)
        addr = ((high & 65535) << 16) + ((low & 65535) ^ 32768) - 32768
        if (high, low) != address_pair(addr, 5) or addr % alignment or retail.section_of(addr) != data:
            continue
        count = word(addr)
        if not count or addr+4+12*count > data.address+data.size:
            continue
        for i in range(count):
            cmd = word(addr+4+12*i)
            if cmd % alignment or not data.address <= cmd < cmd+12 <= addr:
                continue
            if word(cmd) in headers and word(cmd+4) >> 16 in (1, 65535):
                result.add(cmd+8)
    return result


def compiled_route_distance(retail, units, site):
    """Require the live descriptor, setter and dispatch RELs for a compiled PT96A."""
    if site not in route_distances(retail, compiled=True):
        return False
    command = site-8
    init = retail.lookup("hr_init_obcon")
    factory = retail.lookup("hr_init_obconM")
    setter = retail.lookup("hr_gpt_getset")
    dispatch = retail.lookup("hr_game_puppet")
    handler = retail.lookup("hr_gipt_check")
    check = retail.lookup("hr_strt_check")

    def sequence(pc, *ops):
        return retail.read(pc, 4*len(ops)) == struct.pack(f"<{len(ops)}I", *ops)

    def contains(fn, *ops):
        pattern = struct.pack(f"<{len(ops)}I", *ops)
        body = retail.read(fn.address, fn.span)
        return any(body[i:i+len(pattern)] == pattern for i in range(0, len(body)-len(pattern)+1, 4))

    # The setter saves the count and advances the work pointer by one word.
    # The non-mini path loads the command through the first word of each triple.
    if not (sequence(setter.address, 0x8ca20000, 0xac820090, 0x24a50004, 0xac800094, 0x03e00008, 0xac850018)
            and contains(handler, 0x0080882d) and contains(handler, 0x8e300018, 0x24120001, 0x8e220090)
            and contains(handler, 0x8622001e, 0x54560006, 0x8e130000) and contains(handler, 0x2610000c)):
        return False

    owners = [u for u in units if any(p.obj == u.obj and p.section == ".data"
              and p.start <= command and command+12 <= p.start+p.size for p in u.data)]
    if len(owners) != 1:
        return False
    owner, = owners
    objects = {s.address: s for s in owner.symbols if s.obj == owner.obj
               and s.section == ".data" and s.kind == "STT_OBJECT"}
    rels = {(p, kind, target) for p, kind, _, target in owner.relocations}
    if (command not in objects or objects[command].size != 12
            or any(command <= p < command+12 for p, _, _ in rels)
            or not any(handler.address <= p < handler.address+handler.span and kind == R_MIPS_26
                       and dest == check.address for p, kind, dest in rels)):
        return False

    # The initial state indexes entry zero of the relocated handler array.
    if not any((table, R_MIPS_32, handler.address) in rels
               and (p+4, R_MIPS_LO16, table) in rels
               and sequence(p, *address_pair(table, 3), 0x84820024, 0x21080, 0x431021, 0x8c420000, 0x40f809, 0)
               for p, k, table in rels if k == R_MIPS_HI16 and dispatch.address <= p < dispatch.address+dispatch.span):
        return False

    for u in units:
        # A relocated case-2 jump must forward the saved table to this setter.
        refs = {p: (k, dest) for p, k, _, dest in u.relocations}
        for p, (kind, switch) in refs.items():
            if kind != R_MIPS_HI16 or not factory.address <= p < factory.address+factory.span:
                continue
            jump, case = refs.get(switch+8, (None, None))
            if (refs.get(p+4) == (R_MIPS_LO16, switch) and jump == R_MIPS_32
                    and factory.address <= case < factory.address+factory.span
                    and sequence(p, *address_pair(switch, 2), 0x101880, 0x621821, 0x8c620000, 0x400008, 0)
                    and contains(factory, 0x00a0982d) and refs.get(case+12) == (R_MIPS_26, setter.address)
                    and sequence(case+8, 0x220202d, 0x0c000000 | setter.address >> 2, 0x260282d)):
                break
        else:
            continue
        for high, kind, name, table in u.relocations:
            if (kind != R_MIPS_HI16 or not init.address <= high < init.address+init.span
                    or table not in objects or objects[table].name != name
                    or refs.get(high+4) != (R_MIPS_26, factory.address)
                    or (high+8, R_MIPS_LO16, name, table) not in u.relocations):
                continue
            hi, lo = address_pair(table, 5)
            count = retail.word(table)
            if (0 < count and objects[table].size == 4+12*count
                    and sequence(high-4, 0x24040002, hi, 0x0c000000 | factory.address >> 2, lo)
                    and any(piece.section == ".data" and piece.obj == owner.obj and piece.start <= table
                            and table+objects[table].size <= piece.start+piece.size for piece in owner.data)
                    and any((table+4+12*i, R_MIPS_32, command) in rels
                            and retail.word(table+4+12*i) == command for i in range(count))):
                return True
    return False


def puppet_flags(retail, units):
    """Identify pairs of signed halfwords read by a counted flag loop."""
    getter = retail.lookup("hr_pflag_check").address
    reset = retail.lookup("hr_gpt_resReg1")
    loop = struct.pack("<17I", 0x00a0882d, 0x1240000f, 0x00c0982d, 0x24140001, 0x1a60000c, 0x802d,
                       0x0c000000 | getter >> 2, 0x86240000, 0x10400004, 0x26100001, 0x8e420094,
                       0x2821025, 0xae420094, 0x14a040, 0x213102a, 0x1440fff6, 0x26310002)
    if not any(reset.address <= pc-24 and pc-24+len(loop) <= reset.address+reset.span
               and retail.read(pc-24, len(loop)) == loop for u in units for pc, kind, _, target in u.relocations
               if kind == R_MIPS_26 and target == getter):
        return set()
    result = set()
    for u in units:
        for pc, kind, name, addr in u.relocations:
            if kind != R_MIPS_GPREL16 or name != ".sdata" or addr % 4 or not u.covers(pc, 12):
                continue
            offset = addr-retail.gp
            if not -32768 <= offset < 32768 or retail.word(pc) != (0x27850000 | (offset & 65535)):
                continue
            # A direct call moves v0 to a0 immediately before loading a1.
            # The shared tail performs that move in the branch delay slot.
            branch = retail.word(pc+4)
            if branch >> 16 == 0x1000 and retail.word(pc+8) == 0x0040202d:
                call = pc+8+4*((branch & 65535) - (branch & 32768)*2)
            elif u.covers(pc-4, 16) and retail.word(pc-4) == 0x0040202d:
                call = pc+4
            else:
                continue
            if (not u.covers(call, 8) or (call, R_MIPS_26, reset.name, reset.address) not in u.relocations
                    or retail.word(call) != (0x0c000000 | reset.address >> 2)):
                continue
            count = retail.word(call+4)
            size = 2*(count & 65535)
            if (count >> 16 == 0x2406 and 4 <= size < 65536
                    and any(s.address == addr and s.section == name and s.size == size and s.obj == u.obj
                            and s.local and s.kind == "STT_OBJECT" for s in u.symbols)
                    and any(p.obj == u.obj and p.section == name and p.start <= addr and addr+size <= p.start+p.size
                            for p in u.data)
                    and not any(addr <= site < addr+size for site, *_ in u.relocations)):
                result.update(range(addr, addr+size-3, 4))
    return result


# a0 = 0, s2 = s5+36, then store float(s2[a0])/255 for a0 = 0..3.
AMBIENT_LOOP = struct.pack("<19I", 0x202d, 0x27a50060, 0x26b20024, 0x3c01437f, 0x44810800, 0,
                   0x41880, 0xa31821, 0x2441021, 0x90420000, 0x44820000, 0x46800020,
                   0, 0, 0x46010003, 0x24840001, 0x28820004, 0x1440fff4, 0xe4600000)


def ambient_colours(retail):
    """Follow the selected 40-byte light preset to its final four u8 channels."""
    funcs = [f for f in retail.functions if f.name == "_nkLightInit"]
    if len(funcs) != 1:
        return set()
    func, = funcs
    code = retail.read(func.address, func.span)
    # Low vision byte zero selects the LUI/ADDIU pair into saved register s5.
    selector = struct.pack("<II", 0x308200ff, 0x14400004)
    loop = AMBIENT_LOOP
    start, end = code.find(selector), code.find(loop)
    if (start < 0 or start % 4 or start != code.rfind(selector) or end < start+20
            or end % 4 or end != code.rfind(loop)):
        return set()
    slot, high, low = struct.unpack_from("<3I", code, start+8)
    if slot >> 16 != 0x3c02 or high >> 16 != 0x3c02 or low >> 16 != 0x2455:
        return set()
    addr = ((high & 65535) << 16) + ((low & 65535) ^ 32768) - 32768
    data = retail.section(".data")
    records = retail.at.get(addr, [])
    if (addr % 4 or not data.address <= addr <= data.address+data.size-40
            or len(records) != 1 or records[0].is_func or records[0].size != 40):
        return set()

    return {addr+36} if preset_path(retail, func.address+start+20, func.address+end, ambient=True) else set()


def vision_test(retail, pc):
    """Recover a comparison of GameGbl.vision / 256 with a positive constant."""
    game = retail.by_name.get("GameGbl", ())
    if len(game) != 1 or game[0].is_func or game[0].size < 8:
        return None
    addr = game[0].address+4
    high, load, *calc, limit = struct.unpack("<8I", retail.read(pc, 32))
    if (high != address_pair(addr, 2)[0] or load & 65535 != addr & 65535
            or limit >> 16 != 0x2402 or not 0 < limit & 65535 < 256):
        return None
    if (load >> 16, *calc) not in (
            (0x8c44, 0x248300ff, 0x2402ffff, 0x44102a, 0x82180b, 0x31a03),
            (0x8c43, 0x246400ff, 0x2402ffff, 0x43102a, 0x82180a, 0x31a03)):
        return None
    return limit & 65535


def preset_case(retail, begin, function):
    """Follow a bounded low-byte switch to the selected s5 assignment."""
    if function is None:
        return None
    # The initial assignment immediately follows the frame saves. Vision
    # zero skips every positive group test without replacing s5.
    if begin == function+52 and retail.read(function, 44) == struct.pack(
            "<11I", 0x27bdff00, 0xffbf00e0, 0xffb600d0, 0xffb500c0, 0xffb400b0, 0xffb300a0,
            0xffb20090, 0xffb10080, 0xffb00070, 0xe7b500f8, 0xe7b400f0):
        return 0
    # A single group falls through to the s5 assignment. The other path
    # hoists the next vision load's high half into the BNE slot.
    if (begin >= function+48 and retail.word(begin-8) >> 16 == 0x3c02
            and retail.word(begin-4) >> 16 == 0x2455):
        slot = retail.word(begin)
        pc = begin-48
        if retail.word(pc+32) == 0x14620004 and retail.word(pc+36) == retail.word(pc) == slot:
            return vision_test(retail, pc)
        # Some groups additionally require that the low byte is zero.
        pc = begin-60
        if (pc >= function and retail.word(pc) == slot and retail.word(pc+4) >> 16 == 0x8c44
                and retail.read(pc+32, 20) == struct.pack("<5I", 0x14620007, slot, 0x308200ff, 0x14400004, slot)):
            return vision_test(retail, pc)
    # The two-way switch tests low bytes zero and three directly. Its BEQ
    # reaches the second LUI, whose paired ADDIU ends at begin.
    pc = begin-88
    if pc >= function and retail.word(pc+4) >> 16 == 0x8c44:
        group = vision_test(retail, pc)
        if group and retail.read(pc+32, 28) == struct.pack("<7I", 0x1462000e, retail.word(pc),
                                                            0x308300ff, 0x10600005, 0x24020003,
                                                            0x10620006, retail.word(pc)):
            return group
    pc = begin-100
    if pc < function:
        return None
    vision = vision_test(retail, pc)
    if not vision or retail.word(pc+4) >> 16 != 0x8c44:
        return None
    branch, slot, mask, bound, skip, hi, lo, *jump = struct.unpack("<12I", retail.read(pc+32, 48))
    table = ((hi & 65535) << 16) + ((lo & 65535) ^ 32768) - 32768
    count = bound & 65535
    if (branch != 0x14620011 or slot != retail.word(pc) or mask != 0x308300ff
            or bound >> 16 != 0x2c62 or not 0 < count <= 256 or skip != 0x1040000c
            or (hi, lo) != address_pair(table, 2) or table % 4
            or jump != [0x31880, 0x621821, 0x8c620000, 0x400008, 0]
            or retail.section_of(table) != retail.section(".rodata")):
        return None
    raw = retail.read(table, 4*count)
    if raw and begin-8 in struct.unpack(f"<{count}I", raw):
        return vision
    return None


def preset_path(retail, begin, stop, *, ambient=False, function=None):
    # Take the forward BNEs past the other presets. Check every instruction
    # in the bounded direction/colour loops, including all delay slots.
    pc = begin
    resume = None
    block = begin
    while pc < stop:
        word = retail.word(pc)
        ins = instruction(word, pc)
        if (not ins.isValid() or (word >> 11 & 31 == 21 and ins.modifiesRd())
                or (word >> 16 & 31 == 21 and ins.modifiesRt())
                or (word >> 21 & 31 == 21 and ins.modifiesRs())):
            return False
        if ins.hasDelaySlot():
            if resume is not None or (pc+4 == stop and word != 0x1440ffec):
                return False
            if word >> 16 == 0x1462 and 1 < word & 65535 < 32768:
                if not ambient:
                    # Each skipped assignment must test a different vision
                    # from the case that selected this preset.
                    if pc != block+32:
                        return False
                    selected = preset_case(retail, begin, function)
                    other = vision_test(retail, block)
                    if selected is None or not other or selected == other:
                        return False
                resume = pc+4+4*(word & 65535)
                block = resume
                # A taken branch may supply the next LUI in its delay slot.
                if resume <= stop and retail.word(pc+4) == retail.word(resume-4):
                    block -= 4
            elif word >> 26 == 3:
                target = retail.function_at.get(ins.getBranchVramGeneric())
                if not target or target.name not in ("sinf", "cosf"):
                    return False
                resume = pc+8
            elif word in (0x1440ffb4, 0x1440fff2, 0x1440ffec):
                if (ins.getBranchVramGeneric() < begin
                        or retail.word(pc-4) not in (0x2a820003, 0x28820004)):
                    return False
                resume = pc+8
            else:
                return False
            pc += 4
        else:
            pc, resume = resume or pc+4, None
    # The last back edge may carry the zero initialiser in its slot.
    return pc == stop and (resume is None or ambient and resume == stop+4)


def literal_label(asm, obj, section, offset, payload):
    """Bind the exact bytes to integer or ASCII directives in the pinned listing."""
    if section == ".sdata":
        if re.fullmatch(rb"[a-zA-Z ]{7}\0", payload):
            string = payload[:7]
        elif payload[:3].isalpha() and payload[3:] == bytes(5):
            string = payload[:3]
        else:
            return None
        item = b'\t.ascii\t"'+string+b'\\000"\n'
        names = re.findall(rb'(?m)^\t\.align\t3\n(\$LC[0-9]+):\n'+re.escape(item), asm)
        return names[0] if len(names) == 1 else None

    symbols = [s for s in obj.symbols if s.section == section and s.kind != "section"
               and s.value < offset+40 and offset < s.value+max(1, s.size)]
    if (len(symbols) != 1 or not symbols[0].local or symbols[0].kind != "object"
            or symbols[0].value != offset or symbols[0].size != 40
            or not re.fullmatch(r"[A-Za-z_]\w*", symbols[0].name, re.ASCII)):
        return None
    label = symbols[0].name.encode()
    lines = b"\t.size\t "+label+b",40\n"+label+b":\n"
    lines += b"".join(b"\t.word\t%d\n" % v for v in struct.unpack("<6i", payload[:24]))
    lines += b"".join(b"\t.byte\t%d\n" % v for v in payload[24:])
    return label if asm.count(lines) == 1 else None


def retained_literal(proof, site, section, owned, compiled, *, provider=None, ambient=False):
    """Bind a literal to its entire input and exact caller, both retained or both compiled."""
    retail = proof.retail
    upper = 2
    wide = section == ".sdata" and site % 8 == 4
    if wide:
        base, size, reg, kind = site-4, 8, 7, "ASCII doubleword"
        upper = 3
        loop = struct.pack("<4I", 0x68e40007, 0x6ce40000, 0xb0440007, 0xb4440000)
    elif section == ".sdata":
        base, size, reg, kind = site, 8, 7, "ASCII copy"
        # LWL/LWR and SWL/SWR copy a terminated three-letter string.
        loop = struct.pack("<4I", 0x88e80003, 0x98e80000, 0xa8a80003, 0xb8a80000)
    elif section == ".data":
        base, size, reg, kind = site-24, 40, 21, "light channels"
        # For each of three rows, convert four bytes from s5+24 to floats / 255.
        loop = struct.pack("<28I", 0xa02d, 0x27a80030, 0x26a70018, 0x3c01437f, 0x44810800, 0x202d, 0,
                           0x143100, 0x142880, 0x41880, 0x661821, 0x1031821, 0x851021, 0xe21021,
                           0x90420000, 0x44820000, 0x46800020, 0, 0, 0x46010003, 0x24840001, 0x28820004,
                           0x1440fff2, 0xe4600000, 0x26940001, 0x2a820003, 0x1440ffec, 0x202d)
        if ambient:
            # The zeroing move is also the last branch's delay slot.
            loop += AMBIENT_LOOP[4:]
    else:
        return None
    data, code = retail.section(section), retail.section(".text")
    if base % 8 or not data.address <= base <= data.address+data.size-size:
        return None

    gap = b""

    def pair(addr):
        return (struct.pack("<I", 0x3c000000 | upper << 16 | (addr+0x8000) >> 16) + gap
                + struct.pack("<I", 0x24000000 | upper << 21 | reg << 16 | addr & 65535))

    pos = code.data.find(pair(base))
    if pos < 0 and provider and section == ".data":
        # The zero arm of the two-way switch puts the ADDIU in a branch
        # slot, skipping the second arm's two instructions to reach the join.
        gap = struct.pack("<I", 0x10000003)
        pos = code.data.find(pair(base))
    if pos < 0 or pos % 4 or code.data.rfind(pair(base)) != pos:
        return None
    high = code.address+pos
    low = high+4+len(gap)
    resume = high+20 if gap else high+8
    found = proof.exact(high, low)
    if not found:
        return None
    entry, obj, start, _ = found
    if gap and (resume >= entry.address+entry.size or high-68 < entry.address
                or retail.word(high-24) != 0x10600005 or not preset_case(retail, resume, entry.address)):
        return None
    if section not in obj.sections:
        return None
    if provider:
        if (entry.source != provider.source
                or (high, R_MIPS_HI16, section, base) not in provider.relocations
                or (low, R_MIPS_LO16, section, base) not in provider.relocations):
            return None
        if section == ".data":
            # The pinned checker and link inputs can use different text
            # layouts. Bind the exact named caller and local record in both.
            members = [s for s in provider.symbols if s.section == section
                       and s.address < base+size and base < s.address+max(1, s.size)]
            if (not provider.covers(entry.address, entry.size)
                    or not any(s.obj == provider.obj and s.kind == "STT_FUNC" and s.name == entry.symbol
                               and s.address == entry.address and s.size == entry.size for s in provider.symbols)
                    or len(members) != 1 or not members[0].local or members[0].kind != "STT_OBJECT"
                    or members[0].obj != provider.obj or members[0].address != base or members[0].size != size
                    or any(base <= pc < base+size for pc, *_ in provider.relocations)):
                return None
        elif (proof.rows[entry.source]["object"] != provider.obj
              or entry.address != provider.start+start or not provider.covers(entry.address, entry.size)):
            return None
    elif any(i in compiled for i in range(entry.address, entry.address+entry.size, 4)):
        return None
    part = obj.sections[section]
    if not part.data or part.relocs:
        return None
    begin = data.data.find(part.data)
    addr = data.address+begin
    off = base-addr
    if begin < 0 or data.data.rfind(part.data) != begin or not 0 <= off <= len(part.data)-size:
        return None
    if provider:
        piece = owned.get(site)
        if (not piece or piece.obj != provider.obj or piece.section != section or piece.start != addr
                or piece.size != len(part.data) or piece not in provider.data):
            return None
    elif any(a in owned for a in range(addr, addr+len(part.data))):
        return None
    payload = part.data[off:off+size]
    if section == ".sdata" and wide != bool(payload[4]):
        return None
    literal = payload[:4] if section == ".sdata" and not wide else payload
    if part.data.find(literal) != off or part.data.rfind(literal) != off:
        return None
    field = start+high-entry.address
    text = obj.sections[".text"]
    last = field+low-high
    rels = [r for r in text.relocs if field <= r.offset <= last]
    if ([(r.offset, r.type) for r in rels] != [(field, R_MIPS_HI16), (last, R_MIPS_LO16)]
            or rels[0].symbol is not rels[1].symbol or not rels[0].symbol.local
            or rels[0].symbol.kind != "section" or rels[0].symbol.section != section
            or rels[0].symbol.value or compare._pair_hi_lo(text.relocs).get(id(rels[1])) is not rels[0]
            or text.data[field:last+4] != pair(off)):
        return None

    tail = retail.read(resume, entry.address+entry.size-resume)
    end = tail.find(loop)
    if end < 0 or end % 4 or (section == ".sdata" and end):
        return None
    if section == ".data" and (end != tail.rfind(loop)
                               or not preset_path(retail, resume, resume+end, function=entry.address)):
        return None
    asm = proof.listing(entry)
    label = literal_label(asm, obj, section, off, payload)
    if not label or asm.count(b"\n"+label+b":\n") != 1:
        return None
    if provider and section == ".data" and members[0].name.encode() != label:
        return None
    before = asm[:asm.index(b"\n"+label+b":\n")]
    switches = re.findall(rb"(?m)^[ \t]*\.(?:[sr]?data|s?bss|text|rodata|section|"
                          rb"pushsection|popsection|previous)\b.*", before)
    if not switches or switches[-1].strip() != section.encode():
        return None
    fn = entry.symbol.encode()
    begin, stop = b"\n\t.ent\t"+fn+b"\n", b"\n\t.end\t"+fn+b"\n"
    if asm.count(begin) != 1 or asm.count(stop) != 1 or asm.index(stop) <= asm.index(begin):
        return None
    caller = [line.split(b"#", 1)[0].rstrip() for line in asm[asm.index(begin):asm.index(stop)].splitlines()]
    hi = b"\tlui\t$%d,%%hi(%s)" % (upper, label)
    lo = b"\taddiu\t$%d,$%d,%%lo(%s)" % (reg, upper, label)
    if caller.count(hi) != 1 or caller.count(lo) != 1 or caller.index(lo) <= caller.index(hi):
        return None
    return kind, high, entry.source, entry.symbol


def compiled_light(unit, addr, high):
    """Check the input that owns both the array and the normalisation loop."""
    arrays = [s for s in unit.symbols if s.section == ".data" and s.address == addr]
    return (len(arrays) == 1 and arrays[0].local and arrays[0].kind == "STT_OBJECT"
            and arrays[0].obj == unit.obj and arrays[0].size == 16
            and any(p.section == ".data" and p.obj == unit.obj and p.start <= addr <= p.start+p.size-16
                    for p in unit.data)
            and any(s.kind == "STT_FUNC" and s.obj == unit.obj and s.address <= high-8
                    and high+108 <= s.address+s.size for s in unit.symbols)
            and (high, R_MIPS_HI16, ".data", addr) in unit.relocations
            and (high+4, R_MIPS_LO16, ".data", addr) in unit.relocations
            and not any(addr <= site < addr+16 for site, *_ in unit.relocations))


def light_colours(retail, units=()):
    """Four RGBA vectors. Each LBU feeds a float conversion and division by 255."""
    text = retail.section(".text")
    data = retail.section(".data")
    prefix = struct.pack("<II", 0x982d, 0x27a70030)  # row = 0, output = sp + 48
    loop = struct.pack(
        "<25I", 0x3c01437f, 0x44810800, 0x202d, 0,
        0x133100, 0x132880, 0x41880, 0x661821, 0xe31821, 0x851021, 0x481021,
        0x90420000, 0x44820000, 0x46800020, 0, 0, 0x46010003,
        0x24840001, 0x28820004, 0x1440fff2, 0xe4600000, 0x26730001, 0x2a620004, 0x1440ffec, 0x202d)
    result = set()
    pos = text.data.find(loop)
    while pos >= 0:
        pc = text.address+pos
        if (pos >= 16 and not pc % 4 and retail.read(pc-16, 8) == prefix and
                any(f.address <= pc-16 and pc+len(loop) <= f.address+f.span for f in retail.functions)):
            high, low = retail.word(pc-8), retail.word(pc-4)
            addr = ((high & 65535) << 16) + ((low & 65535) ^ 32768) - 32768
            if (high >> 16 == 0x3c02 and low >> 16 == 0x2448 and not addr % 4
                    and data.address <= addr <= data.address+data.size-16):
                owners = [u for u in units for p in u.data if p.start < addr+16 and addr < p.start+p.size]
                if not owners or len(owners) == 1 and compiled_light(owners[0], addr, pc-8):
                    result.update(range(addr, addr+16, 4))
        pos = text.data.find(loop, pos+1)
    return result


def evidence(image, retail, units):
    """Bind the layout witnesses to the authenticated image and actual REL consumers."""
    binary.check_retail(image, "stored words")
    fields = [r for u in units for r in u.relocations]
    loads = {(n, dest) for _, kind, n, dest in fields if kind == R_MIPS_HI16}

    def mapped(name, *, loaded=True):
        matches = retail.by_name.get(name, [])
        require(len(matches) == 1 and not matches[0].is_func, f"ambiguous table {name}")
        sym = matches[0]
        require(not loaded or (name, sym.address) in loads, f"missing table consumer {name}")
        return sym.address, sym.size

    # The compiled string renderer indexes all five pointer arrays and
    # selects a font by the first halfword of each string.
    languages = [mapped(n) for n in ("E_Strings", "F_Strings", "S_Strings", "G_Strings", "D_35CD80")]
    font = mapped("FontTables")
    require(font[1] == 24 and all(size == 0x588 for _, size in languages), "renderer table sizes")
    points = mapped("Points", loaded=False)
    groups = {
        "VIF MPG": overlays(image, rebuild.sections(image)),
        "2/pi": reduction_limbs(retail),
        "CIE CFA": frame_headers(retail),
        "saved register offsets": frame_offsets(retail),
        "font dimensions and codes": glyphs(retail, font, languages),
        "point event ids": point_event_sites(retail, points, fields),
        "route distance": route_distances(retail),
        "puppet flags": puppet_flags(retail, units),
        "DMA image": dma_images(retail, fields),
        "GIM pixels": gim_pixels(retail, units),
        "light colours": light_colours(retail, units),
        "window message fields": message_fields.sites(retail, units),
        "hex format suffix": format_fields.sites(retail, units),
        "ambient colour": ambient_colours(retail),
        "draw positions": section_data.draw_positions(retail, units),
    }
    result = {}
    require(groups["2/pi"], "range reduction table")
    for kind, sites in groups.items():
        for pc in sites:
            require(pc not in result, f"ambiguous scalar at {pc:#x}")
            result[pc] = kind
    return result


def compiled_route_limit(retail, units, site, *, lower=False):
    """Prove a signed lower or upper bound in a counted array of route intervals."""
    owners = [u for u in units if any(p.section == ".data" and p.obj == u.obj
              and p.start <= site and site+4 <= p.start+p.size for p in u.data)]
    if len(owners) != 1:
        return False
    owner, = owners
    funcs = {s.name: s for s in owner.symbols if s.obj == owner.obj
             and s.section == ".text" and s.kind == "STT_FUNC"}
    names = ("hr_mapexpl_set", "hr_mapexpl_after", "hr_route_clip", "hr_route_clipM")
    if not all(name in funcs for name in names):
        return False
    setter, after, clip, check = (funcs[name] for name in names)
    if setter.size < 44 or after.size < 24 or clip.size < 56 or check.size != 80:
        return False
    rels = {(pc, kind, dest) for pc, kind, _, dest in owner.relocations}
    # The work item receives a pointer to a 48-byte record. Its callback
    # forwards that pointer to the clipper, which passes count and array.
    if not ({(after.address+16, R_MIPS_26, clip.address),
             (clip.address+48, R_MIPS_26, check.address)} <= rels
            and sequence(retail, after.address+12, 0x0080802d, 0x0c000000 | clip.address >> 2, 0x8e0400c4)
            and retail.word(clip.address+16) == 0x0080802d
            and sequence(retail, clip.address+36, 0x8e040024, 0x8e050020, 0x0040302d,
                         0x0c000000 | check.address >> 2, 0x8e27008c)):
        return False
    # The loop compares route number, lower and upper limits, advances
    # by 16 bytes and returns a one-based index or zero.
    if not sequence(retail, check.address, 0x18a00011, 0x0000182d, 0x8c820000, 0x54c2000b,
                    0x24630001, 0x8c820004, 0x00e2102a, 0x54400007, 0x24630001, 0x8c820008,
                    0x0047102a, 0x54400003, 0x24630001, 0x03e00008, 0x24620001, 0x0065102a,
                    0x1440fff1, 0x24840010, 0x03e00008, 0x0000102d):
        return False
    objects = [s for s in owner.symbols if s.obj == owner.obj and s.kind == "STT_OBJECT"
               and s.section == ".data" and s.size and any(p.section == ".data" and p.obj == owner.obj
               and p.start <= s.address and s.address+s.size <= p.start+p.size for p in owner.data)]
    arrays = [s for s in objects if s.address <= site < s.address+s.size]
    if len(arrays) != 1:
        return False
    array, = arrays
    start = array.address
    if (array.size % 16 or (site-start) % 16 != (4 if lower else 8)
            or any(start <= pc < start+array.size for pc, _, _ in rels)):
        return False
    for table in objects:
        addr = table.address
        if (table.size % 48 or (setter.address+28, R_MIPS_HI16, addr) not in rels
                or (setter.address+32, R_MIPS_LO16, addr) not in rels
                or not sequence(retail, setter.address+16, 0x0080802d, 0x24020030, 0x00a22818,
                                *address_pair(addr, 2), 0x00a21021, 0xae0200c4)):
            continue
        for record in range(addr, addr+table.size, 48):
            if ((record+36, R_MIPS_32, start) in rels and retail.word(record+36) == start
                    and retail.word(record+32) == array.size//16):
                return True
    return False
