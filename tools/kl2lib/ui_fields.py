"""Retained UI data whose packed halfwords resemble interior text addresses."""
import struct

from . import binary, compare
from .compare import R_MIPS_26, R_MIPS_GPREL16, R_MIPS_HI16, R_MIPS_LO16


def rows(retail, table, stride):
    """The records end precisely where the array of pointers to them begins."""
    data = retail.section(".data")
    if table % 4 or not data.address <= table <= data.address+data.size-4:
        return ()
    start = retail.word(table)
    if start % 8 or not data.address <= start < table or (table-start) % stride:
        return ()
    items = range(start, table, stride)
    if len(items) > 256 or table+4*len(items) > data.address+data.size:
        return ()
    if any(retail.word(table+4*i) != record for i, record in enumerate(items)):
        return ()
    return items


def sequence(retail, pc, *words):
    return retail.read(pc, len(words)*4) == struct.pack(f"<{len(words)}I", *words)


def indexed(retail, fields, name, high, reg, ops):
    items = retail.by_name.get(name, ())
    if len(items) != 1 or items[0].is_func:
        return None
    addr = items[0].address
    if ((high, R_MIPS_HI16, name, addr) in fields and (high+4, R_MIPS_LO16, name, addr) in fields
            and sequence(retail, high, 0x3c000000 | reg << 16 | (addr+32768) >> 16,
                         0x24000000 | reg << 21 | reg << 16 | addr & 65535, *ops)):
        return addr
    return None


def vector(retail, obj, asm, item, pc, offset, name, draw, count, *, jump=12):
    """An exact caller passes a pair of compiler-emitted halfwords as the sprite position."""
    data = obj.sections.get(".sdata")
    text = obj.sections[".text"]
    symbols = [s for s in obj.symbols if s.name == item.name]
    if not data or not data.data or len(symbols) != 1 or item.is_func or item.size != 4:
        return False
    sym, = symbols
    pos = sym.value
    if (sym.local or sym.section != ".sdata" or sym.kind != "object" or sym.size != 4 or pos % 4
            or pos+4 > data.size or any(pos <= r.offset < pos+4 for r in data.relocs)
            or retail.read(item.address, 4) != data.data[pos:pos+4]):
        return False
    x, y = struct.unpack_from("<hh", data.data, pos)
    label = item.name.encode()
    if asm.count(b"\t.size\t "+label+b",4\n"+label+b":\n\t.half\t%d\n\t.half\t%d\n" % (x, y)) != 1:
        return False
    rels = [r for r in text.relocs if r.offset in (offset, offset+jump)]
    if len(rels) != 2:
        return False
    first, call = sorted(rels, key=lambda r: r.offset)
    arg = struct.unpack_from("<I", text.data, offset)[0]
    return (first.offset == offset and first.type == R_MIPS_GPREL16 and first.symbol.local
            and first.symbol.section == ".sdata" and first.symbol.kind == "section" and not first.symbol.value
            and arg >> 16 == 0x2784 and compare._decode(first.type, arg, 0, 0, obj.gp0) == pos
            and call.offset == offset+jump and call.type == R_MIPS_26 and call.symbol.name == name
            and call.symbol.section is None and not call.symbol.local
            and draw_arguments(retail, item, pc, jump, draw, count))


def draw_arguments(retail, item, pc, jump, draw, count):
    return (retail.word(pc) == 0x27840000 | (item.address-retail.gp) & 65535
            and (retail.word(pc+4) == 0x3405ffff if jump == 12 else
                 sequence(retail, pc+4, 0x10000000 | (jump-12)//4, 0x3405ffff))
            and retail.word(pc+jump-4) >> 16 == 0x2786 and retail.word(pc+jump) == 0x0c000000 | draw >> 2
            and retail.word(pc+jump+4) >> 16 == 0x2407 and retail.word(pc+jump+4) & 65535 < count)


def prompt_size(retail, fields, sizes):
    """Recover the unused prompt extent between the two string drawing paths."""
    # Demo/title origins, base extent and RGBA, then best-time string and digits.
    # The first five four-byte objects each have four bytes of alignment padding.
    block = struct.pack("<hh4xhh4xhh4x4B4xhh4xhh", 270, 402, 60, 292, 148, 20, 0, 0, 0, 32, 49, 54, 120, 75)
    small = retail.section(".sdata")
    off = small.data.find(block)
    start = small.address+off
    if off < 0 or start % 8 or small.data.rfind(block) != off:
        return set()
    site = start+16
    if (sum(retail.word(a) == retail.word(site) for a in sizes) != 1
            or any(a < site+16 and site < a+max(s.size, 1) for a, group in retail.at.items() for s in group)):
        return set()
    # Bind the two positions selected by MOVZ and the two following positions
    # to distinct mapped GP objects in the same compiled renderer.
    anchors = []
    for delta in (0, 8, 32, 40):
        addr = start+delta
        items = retail.at.get(addr, ())
        if len(items) != 1 or items[0].is_func or items[0].size != 4:
            return set()
        loads = [pc for pc, k, name, dest in fields if k == R_MIPS_GPREL16 and name == items[0].name
                 and dest == addr]
        if len(loads) != 1 or not -32768 <= addr-binary.GP < 32768:
            return set()
        anchors.append(loads[0])
    demo, title, best, time = anchors
    calls = {(pc, dest) for pc, k, name, dest in fields if k == R_MIPS_26 and name == "kzSTR_Draw"}
    gp = (start-binary.GP) & 65535
    for pc, draw in calls:
        jump = 0x0c000000 | draw >> 2
        if (demo == title+4 and pc == title+20 and best > pc+4 and time == best+20 and (best+12, draw) in calls
                and sequence(retail, title, 0x27820000 | (gp+8) & 65535, 0x27840000 | gp,
                             0x0050200a, 0x3405ffff, 0x03a0302d, jump, 0x24070021)
                and retail.word(best) == 0x27840000 | (gp+32) & 65535
                and retail.word(best+4) == 0x3405ffff and retail.word(best+8) >> 16 == 0x2786
                and sequence(retail, best+12, jump, 0x24070112, 0x27840000 | (gp+40) & 65535)):
            return {site}
    return set()


def sprite_arguments(retail, fields, call):
    """The glyph and sprite renderers pass the same texture and two DVECTORs."""
    texture = [dest for pc, kind, name, dest in fields
               if pc == call and kind == R_MIPS_26 and name == "kz_Set_Tex0_Imd"]
    if len(texture) != 1 or retail.word(call) != 0x0c000000 | texture[0] >> 2:
        return False
    jumps = [dest for pc, kind, name, dest in fields
             if pc == call+48 and kind == R_MIPS_26 and name == "kz_Set_SprtUV"]
    if len(jumps) != 1:
        return False
    dest, = jumps
    if (not sequence(retail, call+4, 0xde040000, 0x0220202d, 0x0240282d, 0x2606000c, 0x26070008)
            or retail.word(call+48) != 0x08000000 | dest >> 2
            or any(retail.word(dest+off) != word for off, word in (
                (12, 0x94820000), (36, 0x94c30000), (64, 0x94820002), (88, 0x94cf0002),
                (116, 0x94e40000), (148, 0x94e30002)))):
        return False
    return True


def glyph_origins(retail, fields, draw):
    """Follow FontTables[font][code-1] through every contiguous array of 16-byte forms."""
    high = draw+48
    fonts = indexed(retail, fields, "FontTables", high, 3,
                    (0x71080, 0x431021, 0x8c430000, 0x81080, 0x431021, 0x8c50fffc))
    if (not fonts or retail.by_name["FontTables"][0].size != 24
            or not sprite_arguments(retail, fields, high+32)):
        return set()
    result = set()
    end = fonts
    for ptr in range(fonts+20, fonts-4, -4):
        table = retail.word(ptr)
        forms = rows(retail, table, 16)
        if not forms or table+4*len(forms) != end:
            return set()
        result.update(form+8 for form in forms)
        end = forms.start
    return result


def sprite_fields(retail, fields, draw, proof):
    # The renderer takes a texture and two DVECTORs at offsets 12 and 8.
    high = draw+36
    table = indexed(retail, fields, "GimForms", high, 2, (0x73880, 0xe23821, 0x8cf00000))
    items = rows(retail, table, 16) if table else ()
    if not items or retail.by_name["GimForms"][0].size != 4*len(items):
        return set()
    if not sprite_arguments(retail, fields, high+20):
        return set()
    result = {a+off for a in items for off in (8, 12)}
    # The caller may still be retained. Bind both its listing and object through the checker index.
    if proof:
        result.update(prompt_size(retail, fields, (a+12 for a in items)))
        text = retail.section(".text")
        jump = struct.pack("<I", 0x0c000000 | draw >> 2)
        pos = text.data.find(jump, 12)
        while pos >= 0:
            pc = text.address + pos - 12
            pos = text.data.find(jump, pos+1)
            if pc % 4 or retail.word(pc) >> 16 != 0x2784:
                continue
            address = compare._decode(R_MIPS_GPREL16, retail.word(pc), 0, 0, binary.GP)
            mapped = retail.at.get(address, ())
            if (len(mapped) != 1 or retail.section_of(address) != retail.section(".sdata")
                    or not text.address <= retail.word(address) < text.address+text.size):
                continue
            found = proof.exact(pc, pc+16)
            if found:
                entry, obj, start, _ = found
                if vector(retail, obj, proof.listing(entry), mapped[0], pc, start+pc-entry.address,
                          "kzGIM_Draw", draw, len(items)):
                    result.add(address)
    return result


def window_fields(retail, fields, ground, window):
    # Draw_Ground compares both halfword dimensions against two.
    grounds = indexed(retail, fields, "Grounds", ground+44, 2,
                      (0x52880, 0xa22821, 0x8cb20000, 0x86420004, 0x28420002,
                       0x144000de, 0x0080b02d, 0x86420006, 0x28420002))
    windows = indexed(retail, fields, "Windows", window+24, 2,
                      (0x42080, 0x822021, 0x8c910000, 0x82250002, 0x8e330008))
    # Draw_Window adds the ground origin and string displacement one halfword at a time.
    if (not grounds or not windows or indexed(retail, fields, "Grounds", window+80, 3,
            (0x51080, 0x431021, 0x8c500000)) != grounds
            or not sequence(retail, window+116, 0x96020000, 0x96230004, 0x431021, 0xa7a20000,
                            0x96020002, 0x96230006, 0x431021, 0xa7a20002)):
        return set()
    bases, panels = rows(retail, grounds, 16), rows(retail, windows, 24)
    if not bases or not panels or grounds+4*len(bases) != panels.start:
        return set()
    return {a+off for a in bases for off in (0, 4)} | {a+4 for a in panels}


def selector_fields(retail, fields, draw, plate):
    table = indexed(retail, fields, "Selectors", draw+20, 2, (0x42080, 0x822021))
    selectors = rows(retail, table, 48) if table else ()
    # Dispatch through plates[idx]->draw(sel, idx). The callback uses idx % cols to load offset_y.
    if (not selectors or retail.word(draw+40) != 0x8c900000
            or not sequence(retail, draw+128, 0x8e020028, 0x621821, 0x8c630000, 0x90620000,
                            0x50400005, 0x26310001, 0x8c62000c, 0x40f809, 0x200202d)
            or not sequence(retail, plate+36, 0x80902d, 0x8e430028, 0x141080, 0x431021, 0x8c530000)
            or not sequence(retail, plate+80, 0x8246000d, 0x286001a, 0x1012, 0x2810)
            or not sequence(retail, plate+148, 0x8e42001c, 0x52840, 0xa22821, 0x96420002,
                            0x94a30000, 0x431021, 0xa7a20022)):
        return set()
    data = retail.section(".data")
    result = set()
    for sel in selectors:
        count, cols = struct.unpack("<bb", retail.read(sel+12, 2))
        offsets, plates = retail.word(sel+28), retail.word(sel+40)
        if (not 2 <= cols <= count or (offsets | plates) % 4 or offsets+cols*2 > selectors.start
                or not data.address <= plates < plates+count*4 <= offsets):
            continue
        for i in range(0, cols-1, 2):
            pair = [retail.word(plates+4*j) for j in (i, i+1)]
            if all(data.address <= p <= plates-24 and not p % 8 and retail.word(p+12) == plate for p in pair):
                result.add(offsets+2*i)
    return result


def selector_origins(retail, fields, draw, mark, sprite):
    """Only the origin of an indexed selector dispatched to the proven mark renderer."""
    table = indexed(retail, fields, "Selectors", draw+20, 2, (0x42080, 0x822021))
    selectors = rows(retail, table, 48) if table else ()
    # The delay slots load s0 from Selectors[i] and pass it to sel->draw_mark at +44.
    if (not selectors or retail.by_name["Selectors"][0].size < 4*len(selectors)
            or not sequence(retail, draw+40, 0x8c900000)
            or not sequence(retail, draw+316, 0x8e02002c, 0x40f809, 0x200202d)
            or not sequence(retail, mark+12, 0x80802d)):
        return set()
    # The callback adds the up offset to x and y separately and passes the stack pair to kzGIM_Draw.
    if ((mark+204, R_MIPS_26, ".text", sprite) not in fields
            or not sequence(retail, mark+160, 0x27a40040, 0x96020000, 0x96030004, 0x431021, 0xa7a20040,
                            0x96020002, 0x96030006, 0x431021, 0xa7a20042, 0x3405ffff,
                            0x2786d608, 0x0c000000 | sprite >> 2, 0x2407006c)):
        return set()
    return {sel for sel in selectors if retail.word(sel+44) == mark}


def sites(retail, units, proof):
    names = ("kzGIM_Draw", "kzTD_Draw_Ground", "kzTD_Draw_Window", "kzTD_Draw_Selector", "kzTD_Draw_Plate_Std")
    result = set()
    for unit in units:
        functions = {s.name: s.address for s in unit.symbols if s.kind == "STT_FUNC" and not s.local}
        if "kzCHR_Draw_Direct" in functions:
            result.update(glyph_origins(retail, unit.relocations, functions["kzCHR_Draw_Direct"]))
        if not all(name in functions for name in names):
            continue
        draw, ground, window, selector, plate = (functions[n] for n in names)
        fields = unit.relocations
        result.update(sprite_fields(retail, fields, draw, proof))
        result.update(window_fields(retail, fields, ground, window))
        result.update(selector_fields(retail, fields, selector, plate))
        if "kzTD_Draw_Mark_Std" in functions:
            result.update(selector_origins(retail, fields, selector, functions["kzTD_Draw_Mark_Std"], draw))
    return result


def drawn_vector(retail, proof, owner, item, pc, *, external=False):
    """Some switch arms put the depth in the delay slot and share a single draw call."""
    move = retail.word(pc+4)
    jump = 12 + 4*(move & 65535) if move >> 16 == 0x1000 else 12
    calls = [(n, target) for site, k, n, target in owner.relocations if site == pc+jump and k == R_MIPS_26]
    if len(calls) != 1 or not any(s.kind == "STT_FUNC" and s.obj == owner.obj and s.section == ".text"
                                 and s.address <= pc and pc+jump+8 <= s.address+s.size for s in owner.symbols):
        return False
    name, draw = calls[0]
    table = {"kzGIM_Draw": "GimForms", "kzSTR_Draw": "E_Strings"}.get(name)
    mapped = retail.by_name.get(table, ())
    found = proof.exact(pc, pc+jump+4)
    if (not found or len(mapped) != 1 or mapped[0].is_func or retail.addresses_of(name) != [draw]
            or draw not in retail.function_at):
        return False
    entry, obj, start, _ = found
    if (entry.source != owner.source or proof.rows[entry.source]["object"] != owner.obj
            or owner.start+start != entry.address):
        return False
    count = mapped[0].size//4
    if external:
        return (any(s.name == item.name and s.section == ".sdata" and s.address == item.address
                    and s.size == 4 and not s.local and s.kind == "STT_OBJECT" for s in owner.imports)
                and draw_arguments(retail, item, pc, jump, draw, count))
    return vector(retail, obj, proof.listing(entry), item, pc, start+pc-entry.address,
                  name, draw, count, jump=jump)


def compiled_vector(retail, units, addr, *, proof=None):
    """Check all uses of a compiled pair, either stack copies or direct renderer calls."""
    offset = addr - retail.gp
    mapped = retail.at.get(addr, ())
    if addr % 4 or not -32768 <= offset <= 32765 or not (mapped or proof):
        return False
    owners = [u for u in units if any(p.obj == u.obj and p.section == ".sdata"
              and p.start <= addr and addr+4 <= p.start+p.size for p in u.data)]
    if len(owners) != 1:
        return False
    owner, = owners
    items = [binary.Symbol(s.name, addr, False, 4) for s in owner.symbols if s.obj == owner.obj
             and s.section == ".sdata" and s.address == addr and s.size == 4 and s.kind == "STT_OBJECT" and not s.local]
    if len(items) != 1 or mapped and mapped != items:
        return False
    uses = set()
    for u in units:
        for pc, kind, name, target in u.relocations:
            if addr <= pc < addr+4:
                return False
            if addr <= target < addr+4:
                if (proof and u is not owner and (kind, name, target) == (R_MIPS_GPREL16, items[0].name, addr)
                        and drawn_vector(retail, proof, u, items[0], pc, external=True)):
                    continue
                if u is not owner or kind != R_MIPS_GPREL16 or name != ".sdata":
                    return False
                uses.add((pc, target))
    starts = {pc for pc, target in uses if target == addr}
    if proof:
        return bool(starts and len(starts) == len(uses)
                    and all(drawn_vector(retail, proof, owner, items[0], pc) for pc in starts))
    if not starts or uses != {(pc+d, addr+i) for pc in starts for d, i in ((0, 0), (12, 2))}:
        return False
    for pc in starts:
        if not any(s.kind == "STT_FUNC" and s.obj == owner.obj and s.section == ".text"
                   and s.address <= pc and pc+20 <= s.address+s.size for s in owner.symbols):
            return False
        add = retail.word(pc+4)
        if (add & ~0x1f0000 != 0x00401021 or not add & 0x1f0000
                or not sequence(retail, pc, 0x97820000 | (offset & 65535), add, 0xa7a20000,
                                0x97820000 | ((offset+2) & 65535), 0xa7a20002)):
            return False
    return True


def gradient_size(retail, units, addr):
    """Every use passes this small object as the two dimensions of a gradient box."""
    offset = addr - retail.gp
    if addr % 4 or not -32768 <= offset <= 32767:
        return False
    owners = [u for u in units if any(p.obj == u.obj and p.section == ".sdata"
              and p.start <= addr and addr+4 <= p.start+p.size for p in u.data)]
    if len(owners) != 1:
        return False
    owner, = owners
    if not any(s.obj == owner.obj and s.section == ".sdata" and s.address == addr
               and s.size == 4 and s.kind == "STT_OBJECT" for s in owner.symbols):
        return False
    uses = set()
    for u in units:
        for pc, kind, name, target in u.relocations:
            if addr <= pc < addr+4:
                return False
            if addr <= target < addr+4:
                if u is not owner or (kind, name, target) != (R_MIPS_GPREL16, ".sdata", addr):
                    return False
                uses.add(pc)
    if not uses:
        return False
    box = retail.lookup("kz_Set_Box_VGrad")
    word = retail.word
    for pc in uses:
        if (not any(s.obj == owner.obj and s.section == ".text" and s.kind == "STT_FUNC"
                    and s.address <= pc and pc+20 <= s.address+s.size for s in owner.symbols)
                or (pc+12, R_MIPS_26, "kz_Set_Box_VGrad", box.address) not in owner.relocations
                or word(pc) != 0x27860000 | (offset & 65535)
                or word(pc+4) >> 16 != 0x2788 or word(pc+8) >> 16 != 0x2789
                or word(pc+12) != 0x0c000000 | box.address >> 2 or word(pc+16) != 0x24070002):
            return False
    # Both coordinates receive the corresponding unsigned halfword minus the inset.
    if box.span < 112:
        return False
    for delta in (0, 2):
        pc = box.address + 60 + delta*16
        if (word(pc) != 0x94820000 | delta or word(pc+4) != 0x94c30000 | delta
                or word(pc+8) != 0x00431021 or word(pc+12) != 0x00471023
                or word(pc+16) >> 16 != 0xa782):
            return False
    return True
