"""Structural evidence for non-pointer words in the pinned NTSC-U image.

Only a full local light array with same-object REL consumers has a
compiled-data proof. No witness applies to a reference into text padding.
"""
import struct
from itertools import pairwise

from . import binary, rebuild
from .compare import R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction, require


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


def route_distances(retail):
    """PT96A commands reached through the counted game-puppet descriptor list."""
    init = retail.lookup("hr_init_obcon")
    factory = retail.lookup("hr_init_obconM")
    handler = retail.lookup("hr_gipt_check")
    check = retail.lookup("hr_strt_check")
    word = retail.word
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
        if (high, low) != address_pair(addr, 5) or addr % 16 or retail.section_of(addr) != data:
            continue
        count = word(addr)
        if not count or addr+4+12*count > data.address+data.size:
            continue
        for i in range(count):
            cmd = word(addr+4+12*i)
            if cmd % 16 or not data.address <= cmd < cmd+12 <= addr:
                continue
            if word(cmd) == 0x307 and word(cmd+4) >> 16 in (1, 65535):
                result.add(cmd+8)
    return result


def ambient_colours(retail):
    """Follow the selected 40-byte light preset to its final four u8 channels."""
    funcs = [f for f in retail.functions if f.name == "_nkLightInit"]
    if len(funcs) != 1:
        return set()
    func, = funcs
    code = retail.read(func.address, func.span)
    # Low vision byte zero selects the LUI/ADDIU pair into saved register s5.
    selector = struct.pack("<II", 0x308200ff, 0x14400004)
    # a0 = 0, s2 = s5+36, then store float(s2[a0])/255 for a0 = 0..3.
    loop = struct.pack("<19I", 0x202d, 0x27a50060, 0x26b20024, 0x3c01437f, 0x44810800, 0,
                       0x41880, 0xa31821, 0x2441021, 0x90420000, 0x44820000, 0x46800020,
                       0, 0, 0x46010003, 0x24840001, 0x28820004, 0x1440fff4, 0xe4600000)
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

    # Take the forward BNEs past the other presets. Check every instruction
    # in the bounded direction/colour loops, including all delay slots.
    pc, stop = func.address+start+20, func.address+end
    resume = None
    while pc < stop:
        word = retail.word(pc)
        ins = instruction(word, pc)
        if (not ins.isValid() or (word >> 11 & 31 == 21 and ins.modifiesRd())
                or (word >> 16 & 31 == 21 and ins.modifiesRt())
                or (word >> 21 & 31 == 21 and ins.modifiesRs())):
            return set()
        if ins.hasDelaySlot():
            if resume is not None or (pc+4 == stop and word != 0x1440ffec):
                return set()
            if word >> 16 == 0x1462 and 1 < word & 65535 < 32768:
                resume = pc+4+4*(word & 65535)
            elif word >> 26 == 3:
                target = retail.function_at.get(ins.getBranchVramGeneric())
                if not target or target.name not in ("sinf", "cosf"):
                    return set()
                resume = pc+8
            elif word in (0x1440ffb4, 0x1440fff2, 0x1440ffec):
                if (ins.getBranchVramGeneric() < func.address+start+20
                        or retail.word(pc-4) not in (0x2a820003, 0x28820004)):
                    return set()
                resume = pc+8
            else:
                return set()
            pc += 4
        else:
            pc, resume = resume or pc+4, None
    # The last back edge may carry the zero initialiser in its slot.
    return {addr+36} if pc == stop and resume in (None, stop+4) else set()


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
    points_rel = [r for r in fields if r[2] == "kzWM_Get_PointInfo"]
    ro = retail.section(".rodata")
    digits = two_over_pi()
    start = ro.data.find(digits)
    require(start >= 0 and not start % 4 and ro.data.rfind(digits) == start, "range reduction table")
    base = ro.address+start
    groups = {
        "VIF MPG": overlays(image, rebuild.sections(image)),
        "2/pi": range(base, base+len(digits), 4),
        "CIE CFA": frame_headers(retail),
        "font dimensions and codes": glyphs(retail, font, languages),
        "point event ids": point_events(retail, points, points_rel),
        "route distance": route_distances(retail),
        "DMA image": dma_images(retail, fields),
        "light colours": light_colours(retail, units),
        "ambient colour": ambient_colours(retail),
    }
    result = {}
    for kind, sites in groups.items():
        for pc in sites:
            require(pc not in result, f"ambiguous scalar at {pc:#x}")
            result[pc] = kind
    return result
