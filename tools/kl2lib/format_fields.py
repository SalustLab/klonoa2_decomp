"""Recognise the final aligned word of a retained hexadecimal format string."""
import re
import struct


def sites(retail, units):
    printed = retail.by_name.get("sprintf", [])
    if (len(printed) != 1 or printed[0].address not in retail.function_at
            or len(retail.at[printed[0].address]) != 1 or printed[0].address % 4):
        return set()
    text, ro = retail.section(".text"), retail.section(".rodata")
    cuts = [(p.start, p.start+p.size) for u in units for p in (u, *u.data)]

    def retained(start, end):
        return not any(a < end and start < b for a, b in cuts)

    def calls(target):
        needle = struct.pack("<I", 0x0c000000 | (target >> 2 & 0x03ffffff))
        off = text.data.find(needle)
        while off != -1:
            pc = text.address + off
            if not pc % 4 and (pc+4) >> 28 == target >> 28:
                yield pc
            off = text.data.find(needle, off+1)

    result = set()
    for call in calls(printed[0].address):
        # At entry, move the value to a2, the format to a1 and the new
        # 256-byte stack buffer to a0 in the delay slot of jal sprintf.
        wrapper = call-16
        fn = retail.function_at.get(wrapper)
        if (not fn or fn.span < 24 or len(retail.at[wrapper]) != 1 or not retained(wrapper, call+8)
                or retail.read(wrapper, 16) != struct.pack("<4I", 0x00a0302d, 0x27bdfef0, 0x0080282d, 0xffbf0100)
                or retail.word(call+4) != 0x03a0202d):
            continue
        for pc in calls(wrapper):
            begin = pc-20
            if not retained(begin, pc+8) or not any(
                    f.address <= begin and pc+16 <= f.address+f.span for f in retail.functions):
                continue
            # Load a1 and test its low bits. On failure pass the literal
            # via LUI a0 and ADDIU a0,a0 in the call's delay slot.
            load, mask, skip, clear, high, _, low = struct.unpack("<7I", retail.read(begin, 28))
            if (load >> 16 != 0x8e05 or mask >> 16 != 0x30a2 or not mask & 0xffff
                    or skip != 0x10400006 or clear != 0xae000000
                    or high >> 16 != 0x3c04 or low >> 16 != 0x2484):
                continue
            start = ((high & 0xffff) << 16) + (low & 0x7fff) - (low & 0x8000)
            offset = start-ro.address
            if start % 8 or not 0 < offset < ro.size or ro.data[offset-1]:
                continue
            # Only one conversion. Even after expansion it must fit the buffer.
            fmt = re.match(rb"[\x20-\x24\x26-\x7e]+%08x\)\0", ro.data[offset:offset+248])
            if not fmt:
                continue
            end = start + fmt.end()
            if not end % 4 and retained(start, end) and not any(
                    a < end and start < a + max(1, s.size) for a, rows in retail.at.items() for s in rows):
                result.add(end-4)
    return result
