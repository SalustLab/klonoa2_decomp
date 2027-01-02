"""Typed retained fields that can resemble incoming data pointers."""
import re
import struct

from . import scalars
from .compare import R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16
from .ui_fields import sequence


def menu_label(retail, site, owned):
    """Three menu descriptors end at the function table. Each pairs name and _name."""
    base = site-4
    if base % 8 or any(a in owned for a in range(base, base+16)):
        return None

    for name, entries in retail.by_name.items():
        if not name.endswith("MenuFuncTbl") or len(entries) != 1:
            continue
        data = retail.section(".data")
        end = entries[0].address
        if (entries[0].is_func or entries[0].size != 8 or not data.address+48 <= end <= data.address+data.size
                or any(a in owned for a in range(end-48, end))):
            continue
        rows = list(struct.iter_unpack("<4I", retail.read(end-48, 48)))
        if rows[-1][:2] != (base+8, base) or rows[-1][2] != 3:
            continue
        for index, (plain, marked, number, pad) in enumerate(rows, 1):
            pair = retail.read(marked, 16)
            if (marked % 8 or plain != marked+8 or pad or number != (3 if marked == base else index) or not pair
                    or retail.section_of(marked).name != ".sdata"
                    or not re.fullmatch(rb"_[A-Za-z][A-Za-z0-9]{1,5}\0+", pair[:8])
                    or pair[1:8]+b"\0" != pair[8:]):
                break
        else:
            return "menu label", base, end, name
    return None


def place_pair(retail, site, fields):
    """Connect a constant point lookup to the place-name getter's indexed LH."""
    records = retail.at.get(site-24, ())
    tables = retail.by_name.get("Points", ())
    getters = retail.addresses_of("kz_Get_PlaceStrNo")
    if (len(records) != 1 or records[0].is_func or records[0].size != 28 or len(tables) != 1
            or tables[0].is_func or len(getters) != 1):
        return None
    table = tables[0].address
    call = getters[0]+20
    for pc, kind, name, dest in fields:
        if kind != R_MIPS_26 or name != "kzWM_Get_PointInfo" or retail.addresses_of(name) != [dest]:
            continue
        index = retail.word(pc+4) & 65535
        jump = 0x0c000000 | dest >> 2
        if (index in (1, 2, 6) or 4*index+4 > tables[0].size or retail.word(table+4*index) != site-24
                or not sequence(retail, pc, jump, 0x24040000 | index, 0x84430014)
                or (dest, R_MIPS_HI16, "Points", table) not in fields
                or (dest+4, R_MIPS_LO16, "Points", table) not in fields
                or not sequence(retail, dest, *scalars.address_pair(table, 2), 0x42080, 0x822021, 0x3e00008, 0x8c820000)):
            continue
        # The default arm keeps the pointer in a2. Both paths branch to
        # LH 24(v0) with v0 = a2 + 2*index in the delay slot.
        if (sequence(retail, call, jump, 0x0200202d, 0x0040302d, 0x24020002, 0x12020013, 0x282d,
                     0x2a020003, 0x10400005, 0x24020001, 0x12020008, 0x51040, 0x1000001d,
                     0xc21021, 0x24020006, 0x12020012, 0x51040, 0x10000018, 0xc21021)
                and sequence(retail, call+164, 0x84420018)):
            return "point places", site-24, pc, call
    return None


def unique_code(retail, pattern):
    text = retail.section(".text")
    offset = text.data.find(pattern)
    if offset >= 0 and not offset % 4 and text.data.rfind(pattern) == offset:
        return text.address+offset
    return None


def error_text(retail, site):
    """An aligned, terminated diagnostic goes directly to the error reporter."""
    section = retail.section(".rodata")
    end = site+4-section.address
    if not 4 <= end <= section.size or section.data[end-1]:
        return None
    start = section.data.rfind(b"\0", 0, end-1)+1
    message = section.data[start:end-1]
    base = section.address+start
    dest = retail.addresses_of("_sceMpegError")
    if (base % 8 or len(dest) != 1 or dest[0] not in retail.function_at
            or not re.fullmatch(rb"[A-Za-z]+(?: [A-Za-z]+){2,}", message)):
        return None
    hi, lo = scalars.address_pair(base, 4)
    pc = unique_code(retail, struct.pack("<3I", hi, 0x0c000000 | dest[0] >> 2, lo))
    if pc:
        return "diagnostic", base, pc, dest[0]
    return None


def type_name(retail, site):
    """A length-prefixed C++ name is passed as a1 to the RTTI constructor."""
    dest = retail.addresses_of("__rtti_si")
    if len(dest) != 1 or dest[0] not in retail.function_at:
        return None
    for base in range(site-4, site-64, -4):
        items = retail.at.get(base, ())
        if len(items) != 1 or items[0].is_func or items[0].size != site+4-base:
            continue
        match = re.fullmatch(rb"([1-9][0-9]?)([A-Za-z_]\w*)\0", retail.read(base, items[0].size) or b"")
        if not match or int(match[1]) != len(match[2]):
            continue
        hi, lo = scalars.address_pair(base, 5)
        jump = 0x0c000000 | dest[0] >> 2
        tail = unique_code(retail, struct.pack("<2I", jump, lo))
        pc = tail-12 if tail else None
        if pc and sequence(retail, pc, hi, 0x0200202d) and retail.word(pc+8) >> 16 == 0x2786:
            return "RTTI name", base, pc, dest[0]
    return None


def private_word(proof, site, section, owned, units):
    retail = proof.retail
    if section == ".data":
        return place_pair(retail, site, [r for u in units for r in u.relocations])
    if section == ".rodata":
        error = error_text(retail, site)
        if error:
            return error
    if section in (".sdata", ".rodata"):
        rtti = type_name(retail, site)
        if rtti:
            _, base, pc, _ = rtti
            if not any(a in owned for a in range(base, site+4)) and proof.exact(pc, pc+16):
                return rtti
        elif section == ".sdata":
            return menu_label(retail, site, owned)
    return None


def dma_format(retail, site):
    """Bind a CHCR format argument to the matching DMA register read in the JAL slot."""
    base = site-12
    dest = retail.addresses_of("printf")
    text = retail.read(base, 16)
    if not text or base % 8 or len(dest) != 1 or dest[0] not in retail.function_at:
        return None
    match = re.fullmatch(rb"\t<D([12])_CHCR=%08x:\0", text)
    if not match:
        return None
    channel = int(match[1])
    hi, lo = scalars.address_pair(base, 4)
    pattern = struct.pack("<6I", 0x3c031000, hi, 0x34638000 + channel*4096, lo,
                          0x0c000000 | dest[0] >> 2, 0x8c650000)
    pc = unique_code(retail, pattern)
    if pc:
        return "DMA diagnostic", base, pc, channel
    return None


def digit_copy(retail, site):
    """The renderer copies ten sequential character codes to a stack array."""
    base = site-8
    if base % 8 or retail.read(base, 20) != struct.pack("<10h", *range(53, 63)):
        return None
    pattern = struct.pack("<14I", scalars.address_pair(base, 2)[0], 0x24460000 | base & 65535,
                          0x68c30007, 0x6cc30000, 0x68c4000f, 0x6cc40008, 0x88c50013, 0x98c50010,
                          0xb3a30007, 0xb7a30000, 0xb3a4000f, 0xb7a40008, 0xaba50013, 0xbba50010)
    return unique_code(retail, pattern)


def digit_pair(proof, site, owned, *, provider=None):
    retail = proof.retail
    pc = digit_copy(retail, site)
    if not pc or not provider and any(a in owned for a in range(site-8, site+12)):
        return None
    found = proof.exact(pc, pc+256)
    draw = retail.addresses_of("kzCHR_Draw_Direct")
    if not found or len(draw) != 1:
        return None
    entry, obj, start, _ = found
    if provider:
        base = site-8
        piece = owned.get(base)
        if (entry.source != provider.source or proof.rows[entry.source]["object"] != provider.obj
                or provider.start+start != entry.address or not piece or piece not in provider.data
                or piece.start != base or piece.obj != provider.obj or piece.section != ".rodata"
                or any(owned.get(a) != piece for a in range(base, base+20))
                or (pc, R_MIPS_HI16, ".rodata", base) not in provider.relocations
                or (pc+4, R_MIPS_LO16, ".rodata", base) not in provider.relocations
                or (pc+252, R_MIPS_26, "kzCHR_Draw_Direct", draw[0]) not in provider.relocations):
            return None
    codes = obj.sections.get(".rodata")
    if (not codes or not codes.data or codes.data[:20] != retail.read(site-8, 20)
            or any(r.offset < 20 for r in codes.relocs)):
        return None
    listing = b"".join(b"\t.half\t%d\n" % i for i in range(53, 63))
    if proof.listing(entry).count(listing) != 1:
        return None
    if digit_draw(retail, pc+208, draw[0]):
        return "character codes", site-8, pc, pc+252
    return None


def digit_draw(retail, pc, draw):
    # Divide the frame count by 60. Only argument setup may intervene
    # between the stack index calculation and LH in the call delay slot.
    return (sequence(retail, pc, 0x2402003c, 0x62001a, 0x1812, 0x50400001, 0x1cd, 0x31840, 0x3a31021)
            and retail.word(pc+28) >> 16 == 0x2784 and retail.word(pc+32) == 0x3405ffff
            and retail.word(pc+36) >> 16 == 0x2786
            and sequence(retail, pc+40, 0x24070005, 0x0c000000 | draw >> 2, 0x84480000))
