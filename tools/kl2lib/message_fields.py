"""Prove packed fields in compiled tables of ten-byte window messages."""
from .compare import R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction


def _conditional(retail, begin, pc, word):
    # Distinct registers may still hold known constants. Only follow tests
    # of a call result or a global value against zero or an immediate.
    if pc < begin+8:
        return False
    if word >> 16 in (0x1040, 0x1440):  # beqz/bnez v0 just after jal and its slot
        return retail.word(pc-8) >> 26 == 3
    if word >> 16 not in (0x1062, 0x1462) or retail.word(pc-4) >> 16 != 0x2402:
        return False
    source = retail.word(pc-8)
    if source == 0x0040182d:  # daddu v1, v0, zero after jal
        return pc >= begin+16 and retail.word(pc-16) >> 26 == 3
    # lw v1, offset(gp) cannot supply the comparison from a call's delay slot.
    return source >> 16 == 0x8f83 and (pc < begin+12 or retail.word(pc-12) >> 26 != 3)


def _reads_fields(retail, high, addr, begin, end):
    # Multiply the index by ten, materialise the table, then keep the row in s0.
    prefix = (0x2402000a, 0x00621818, 0x3c020000 | (addr+0x8000) >> 16,
              0x24420000 | addr & 0xffff, 0x00628021)
    if any(retail.word(high-8+4*i) != word for i, word in enumerate(prefix)):
        return False
    # Follow one fall-through path from the function entry. Direct calls
    # preserve s0 by the ABI. A conditional branch may leave this path,
    # but its slot must execute before the next ordinary instruction.
    window = delay = False
    for pc in range(begin, end, 4):
        if pc == high-8 and delay:
            return False
        if high-8 <= pc < high+12:
            continue
        word = retail.word(pc)
        ins = instruction(word, pc)
        if (not ins.isValid() or (word >> 11 & 31 == 16 and ins.modifiesRd())
                or (word >> 16 & 31 == 16 and ins.modifiesRt())
                or (word >> 21 & 31 == 16 and ins.modifiesRs())):
            return False
        if pc >= high+12 and not delay:
            # Signed page and plate arguments to one call, including its slot.
            if (word == 0x82050002 and pc+12 <= end and retail.word(pc+4) >> 26 == 3
                    and retail.word(pc+8) == 0x82060003):
                window = True
            # Branch likely selects +6 or +4 for the same word store.
            if (window and word == 0x54600002 and pc+16 <= end
                    and retail.word(pc+4) == 0x86020006 and retail.word(pc+8) == 0x86020004
                    and retail.word(pc+12) >> 16 == 0xaf82):
                return pc
        op = word >> 26
        if op == 3:
            target = ins.getInstrIndexAsVram()
            if delay or target not in retail.function_at or begin <= target < end:
                return False
        elif op in (4, 5):  # conditional beq or bne with a forward target
            target = pc + 4 + 4*(word & 0xffff)
            if delay or not pc+8 <= target < end or not _conditional(retail, begin, pc, word):
                return False
        elif (word and (word & 0xfc00003f) != 0x2d  # daddu
              and op not in (9, 32, 33, 35, 55, 63)):  # addiu, lb, lh, lw, ld, sd
            return False
        delay = op in (3, 4, 5)
    return False


def sites(retail, units):
    """Aligned fields in an unrelocated, fully owned ten-byte array."""
    result = set()
    for unit in units:
        for pc, kind, name, addr in unit.relocations:
            if (kind != R_MIPS_HI16 or name != ".data" or addr % 4
                    or (pc+4, R_MIPS_LO16, name, addr) not in unit.relocations):
                continue
            tables = [s for s in unit.symbols if s.section == name and s.address == addr]
            if len(tables) != 1:
                continue
            table, = tables
            if (table.obj != unit.obj or table.kind != "STT_OBJECT" or table.size < 20 or table.size % 10
                    or not any(p.obj == unit.obj and p.section == name and p.start == addr and p.size == table.size
                               for p in unit.data)
                    or any(addr <= site < addr+table.size for site, *_ in unit.relocations)):
                continue
            for s in unit.symbols:
                if (s.kind != "STT_FUNC" or s.obj != unit.obj or pc-8 < s.address
                        or pc+40 > s.address+s.size):
                    continue
                branch = _reads_fields(retail, pc, addr, s.address, s.address+s.size)
                if not branch:
                    continue
                result.update(range(addr+12, addr+table.size, 20))
                # Even rows align +4 and +6. A call supplies status, 16 skips
                # the store and the delay slot restores ra, preserving v1.
                # _conditional already verified the call and forward branch.
                if (branch >= pc+36 and retail.word(branch-16) == 0x0040182d
                        and retail.word(branch-12) == 0x24020010
                        and retail.word(branch-8) >> 16 == 0x1062
                        and retail.word(branch-8) & 0xffff >= 5
                        and retail.word(branch-4) >> 16 == 0xdfbf):
                    result.update(range(addr+4, addr+table.size, 20))
    return result
