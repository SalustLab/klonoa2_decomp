"""Prove section-relative HI/LO anchors and their uses in retained callers."""
import struct
from functools import lru_cache

from . import binary, hilo_proof, mixed
from .compare import R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16
from .ownership import instruction
from .stage6 import signed


def _anchors(proof, owner, name, target):
    """Replay a compiler pair inside one complete, independently placed function."""
    retail = proof.retail
    fields = [(pc, kind) for pc, kind, n, addr in owner.relocations
              if (n, addr) == (name, target)]
    for low, kind in fields:
        if kind != R_MIPS_LO16 or low % 4 or not owner.covers(low):
            continue
        matches = [s for s in owner.symbols if s.obj == owner.obj and s.section == ".text"
                   and s.kind == "STT_FUNC" and s.address <= low <= s.address+s.size-4]
        if len(matches) != 1:
            continue
        fn, = matches
        word = retail.word(low)
        reg = word >> 21 & 31
        if (not reg or word >> 26 not in (9, 35, 43) or word & 65535 != target & 65535
                or word >> 26 != 43 and not word >> 16 & 31 or not owner.covers(fn.address, fn.size)):
            continue
        defs = hilo_proof.reaching_uppers(retail, fn.address, fn.address+fn.size, low, reg, proof.incoming)
        upper = 0x3c000000 | reg << 16 | (target+32768) >> 16
        if defs and all((pc, R_MIPS_HI16) in fields and retail.word(pc) == upper for pc in defs):
            yield fn, low


def _owner(proof, units, dest, target):
    owners = [(u, p) for u in units for p in u.data if p.start <= target < p.start+p.size]
    if len(owners) != 1:
        return None
    owner, part = owners[0]
    retail = proof.retail
    section = retail.section_of(target)
    if (owner.obj != part.obj or owner.section != ".text" or part.section != part.selector
            or not section or section.name != part.section or part.start < section.address
            or (part.section == ".bss") != (section.data is None)
            or part.start+part.size > section.address+section.size):
        return None
    matches = [s for s in owner.symbols if s.address <= target < s.address+max(s.size, 1)]
    if len(matches) != 1:
        return None
    sym, = matches
    if ((sym.address, sym.section, sym.obj) != (target, part.section, owner.obj)
            or dest != (None if sym.local else sym)):
        return None
    table = (part.section == ".bss" and sym.kind == "STT_NOTYPE" and sym.local and sym.size == 0
             and sym.address == part.start and part.size >= 4 and not part.size % 4
             and [s for s in owner.symbols if s.section == part.section] == [sym])
    if not table and (part.section != ".data" or sym.kind != "STT_OBJECT" or sym.size < 4
                      or sym.local and sym.size != 4 or sym.address+sym.size > part.start+part.size):
        return None
    size = part.size if table else sym.size
    if any(s != sym and target < s.address < target+size for s in owner.symbols):
        return None
    mapped = [s for addr, syms in retail.at.items() if addr < target+size
              for s in syms if target < addr+max(1, s.size)]
    # A zero-sized local labels only the mapped first word, never the rest of BSS.
    expected = binary.Symbol(sym.name, target, False, 4 if table else sym.size)
    if mapped or sym.local or sym.name in retail.by_name:
        if mapped != [expected] or retail.by_name.get(sym.name) != [expected]:
            return None
    # Unnamed retail data and unsized BSS need corroboration by distinct functions.
    anchors = {f.address for f, low in _anchors(proof, owner, part.section, target)
               if not table or retail.word(low) >> 26 == 9}
    if len(anchors) >= (2 if table or not mapped else 1):
        return owner, sym


def _saved_in_slot(proof, word, reg, *, prologue=False):
    """The first JAL executes SD in its slot before any callee code.
    A caller argument may also use an ordinary prologue save. Require a
    fixed frame and one matching LD outside all slots on every exit.
    """
    retail = proof.retail
    start = (word & 0x3ffffff) << 2
    fn = retail.function_at.get(start)
    if word >> 26 != 3 or not fn or len(retail.at[start]) != 1 or fn.span < 24:
        return False
    end = start+fn.span
    first = retail.word(start)
    size = -signed(first)
    if (first >> 16 != 0x27bd or size <= 0 or size % 16 or retail.word(end-8) != 0x03e00008
            or retail.word(end-4) != 0x27bd0000 | size):
        return False
    save = restore = saved = None
    targets = []
    for pc in range(start+4, end-8, 4):
        w = retail.word(pc)
        ins = instruction(w, pc)
        if (not ins.isValid() or hilo_proof.writes(ins, w, 29)
                or any(not start <= s < end for s in proof.incoming.get(pc, ()))):
            return False
        if prologue and save is None and w >> 16 == 0xffa0 | reg:
            save, saved = pc, signed(w)
            if not 0 <= saved <= size-8 or saved % 8:
                return False
        if ins.hasDelaySlot():
            if (pc+8 >= end or pc+4 in proof.incoming or instruction(retail.word(pc+4), pc+4).hasDelaySlot()
                    or restore is not None):
                return False
            if save is None:
                slot = retail.word(pc+4)
                saved = signed(slot)
                if (prologue or w >> 26 != 3 or slot >> 16 != 0xffa0 | reg
                        or not 0 <= saved <= size-8 or saved % 8):
                    return False
                save = pc+4
            elif ins.isBranch() and not ins.doesLink():
                targets.append(ins.getBranchVramGeneric())
            elif w >> 26 != 3:
                return False
        if save is not None and pc > save and ins.doesStore() and w >> 21 & 31 == 29:
            if saved-16 < signed(w) < saved+8:
                return False
        if hilo_proof.writes(ins, w, reg):
            if save is None or restore is not None:
                return False
            if w == 0xdfa00000 | reg << 16 | saved:
                if instruction(retail.word(pc-4), pc-4).hasDelaySlot():
                    return False
                restore = pc
    return (restore is not None and all(save < t <= restore for t in targets)
            and end-4 not in proof.incoming and end-8 not in proof.incoming)


def _closed_calls(proof, fn, high, low, reg):
    """A single saved upper dominates a closed loop or a prefix with exits.

    Include every backedge and slot. No branch, including an annulled one,
    may skip the upper, enter a delay slot or change the register.
    """
    retail = proof.retail
    begin = fn.address
    frame = retail.word(begin)
    size = -signed(frame)
    if not 16 <= reg <= 23 or frame >> 16 != 0x27bd or size <= 0 or size % 16:
        return ()
    pc, stop = begin+4, low+4
    head, saves, indirect = None, {}, []
    while pc < stop:
        if pc >= begin+fn.span:
            return ()
        for src in proof.incoming.get(pc, ()):
            if pc <= high or not begin <= src < begin+fn.span or not instruction(retail.word(src), src).isBranch():
                return ()
            head = head or pc
            stop = max(stop, src+8)
        w = retail.word(pc)
        ins = instruction(w, pc)
        if (not ins.isValid() or hilo_proof.writes(ins, w, 29)
                or pc != high and hilo_proof.writes(ins, w, reg)):
            return ()
        if ins.doesStore() and w >> 21 & 31 == 29:
            r, off = w >> 16 & 31, signed(w)
            if (head or w >> 26 != 63 or r in saves or off in saves.values()
                    or not 0 <= off <= size-8 or off % 8):
                return ()
            saves[r] = off
        if pc == high and reg not in saves:
            return ()
        if ins.hasDelaySlot():
            if (pc <= high or 31 not in saves or pc+8 > begin+fn.span or pc+4 in proof.incoming
                    or instruction(retail.word(pc+4), pc+4).hasDelaySlot()):
                return ()
            head = head or pc
            if w >> 26 == 3:
                if not hilo_proof.saved_across_call(retail, w, reg) and not _saved_in_slot(proof, w, reg):
                    return ()
            elif w & ~0x03e00000 == 0xf809 and 2 <= w >> 21 & 31 <= 15:
                indirect.append(pc)
            elif (ins.doesLink() or not ins.isBranch()
                  or not head <= ins.getBranchVramGeneric() < begin+fn.span):
                return ()
        pc += 4
    return tuple(indirect)


@lru_cache(maxsize=1)
def _slot_uses(code, address, start, size):
    """Enumerate even speculative address uses, without call-kill pruning."""
    from .batch import hilo

    uses = set()
    for _, low, target, _ in hilo(code, [address, *range(start, start+size, 4)]):
        if start <= target < start+size or address < target < address+4:
            return ()
        if target == address:
            uses.add(low)
    return tuple(sorted(uses))


def _guarded(proof, fn, owner, call):
    """A null-initialised callback behind a mandatory BEQZ.

    Its only static writer is an isolated compiled setter. Reject jumps,
    stored pointers, address formation and any other use except word loads.
    """
    retail = proof.retail
    r = retail.word(call) >> 21 & 31
    guard = call-4
    while guard >= fn.address+4:
        w = retail.word(guard)
        ins = instruction(w, guard)
        if guard in proof.incoming or hilo_proof.writes(ins, w, r):
            return False
        if ins.hasDelaySlot():
            if (not ins.isBranch() or ins.doesLink() or ins.isBranchLikely()
                    or ins.getBranchVramGeneric() < call+8):
                return False
            if w >> 16 == 0x1000 | r << 5:
                break
        guard -= 4
    else:
        return False
    load = retail.word(guard-4)
    base = load >> 21 & 31
    if (call in proof.incoming or guard+4 >= call or guard < fn.address+8 or load >> 26 != 35
            or instruction(retail.word(guard-8), guard-8).hasDelaySlot()
            or load >> 16 & 31 != r or not 16 <= base <= 23):
        return False
    defs = [pc for pc in range(fn.address, fn.address+fn.span, 4)
            if hilo_proof.writes(instruction(retail.word(pc), pc), retail.word(pc), base)]
    if (len(defs) != 1 or retail.word(defs[0]) >> 16 != 0x3c00 | base
            or defs[0] >= guard-4 or any(instruction(retail.word(pc), pc).hasDelaySlot()
                                         for pc in range(fn.address, defs[0], 4))):
        return False
    if _closed_calls(proof, fn, defs[0], call+4, base) != (call,):
        return False
    address = ((retail.word(defs[0]) & 65535) << 16) + signed(load)
    slot = [s for s in owner.symbols if s.address == address and s.section == ".data" and not s.local
            and s.size == 4 and s.kind == "STT_OBJECT"]
    if (len(slot) != 1 or retail.at.get(address) != [binary.Symbol(slot[0].name, address, False, 4)]
            or not _owner(proof, [owner], slot[0], address)
            or retail.word(address) or address % 4 or -32768 <= address-retail.gp <= 32767):
        return False
    stores = [(s, pc) for s, pc in _anchors(proof, owner, ".data", address) if retail.word(pc) >> 26 == 43]
    if len(stores) != 1:
        return False
    setter, store = stores[0]
    start, end = setter.address, setter.address+setter.size
    if (start-4 in proof.incoming or retail.read(start-8, 4) != struct.pack("<I", 0x03e00008)
            or instruction(retail.word(start-4), start-4).hasDelaySlot()
            or retail.read(start-12, 4) and instruction(retail.word(start-12), start-12).hasDelaySlot()
            or max(start, retail.gp-32768) < min(end, retail.gp+32768)
            or any(not start <= src < end for pc in range(start, end, 4)
                   for src in proof.incoming.get(pc, ()))):
        return False
    text = retail.section(".text")
    if text.address != mixed.BASE or any(sec is not text and sec.data and struct.pack("<I", address) in sec.data
                                         for sec in retail.sections):
        return False
    uses = _slot_uses(text.data, address, start, setter.size)
    return (store in uses and guard-4 in uses and all(pc == store or retail.word(pc) >> 26 == 35
                                                    for pc in uses))


def _leaf(proof, start, limit, reg):
    """A table entry must be an isolated leaf with one return and internal branches."""
    retail = proof.retail
    if retail.read(start-4, 4) and instruction(retail.word(start-4), start-4).hasDelaySlot():
        return False
    branches, origins = set(), set()
    for pc in range(start, limit-4, 4):
        w = retail.word(pc)
        ins = instruction(w, pc)
        origins.update(s for s in proof.incoming.get(pc, ()) if not (s == -1 and pc == start))
        if not ins.isValid() or any(hilo_proof.writes(ins, w, r) for r in (reg, 29, 31)):
            return False
        if ins.hasDelaySlot():
            slot = retail.word(pc+4)
            if pc+4 in proof.incoming or instruction(slot, pc+4).hasDelaySlot():
                return False
            if w == 0x03e00008:
                return not slot and all(start <= t <= pc for t in branches | origins)
            if not ins.isBranch() or ins.doesLink():
                return False
            branches.add(ins.getBranchVramGeneric())
    return False


def _preserved(proof, call, reg):
    """Keep only verified saved registers. GCC can allocate fp as one too."""
    retail = proof.retail
    if reg != 30:
        return 16 <= reg <= 23 and hilo_proof.saved_across_call(retail, call, reg)
    pc = (call & 0x3ffffff) << 2
    fn = retail.function_at.get(pc)
    if not fn or len(retail.at[pc]) != 1:
        return False
    for addr in range(pc, pc+fn.span, 4):
        w = retail.word(addr)
        ins = instruction(w, addr)
        if (not ins.isValid() or ins.doesLink()
                or ins.hasDelaySlot() and not ins.isBranch() and w != 0x03e00008
                or ins.isBranch() and not pc <= ins.getBranchVramGeneric() < pc+fn.span):
            return False
        if hilo_proof.writes(ins, w, reg):
            return _saved_in_slot(proof, call, reg, prologue=True)
    return True


def _merge(a, b):
    """Union possible bits. A missing register or stack slot means unknown."""
    return {r: a[r] | b[r] for r in a.keys() & b.keys()}


def _step(state, w, pc, shifts):
    """Follow unsigned masks, index shifts and word spills in one fixed frame."""
    ins = instruction(w, pc)
    op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
    out = state.copy()
    for r in (rs, rt, rd):
        if hilo_proof.writes(ins, w, r):
            out.pop(r, None)
    if op == 9 and not rs and signed(w) >= 0:
        out[rt] = signed(w)
    elif op == 12:
        out[rt] = state.get(rs, 65535) & w & 65535
    elif not op and w & 2047 == 45 and not rt and rs in state:
        out[rd] = state[rs]
    elif not op and w & 2047 == 37 and rs in state and rt in state:
        out[rd] = state[rs] | state[rt]
    elif not op and not rs and not w & 63 and rt in state:
        amount = w >> 6 & 31
        mask = state[rt] << amount
        if mask < 1 << 31:
            out[rd] = mask
            if amount == 2 and rd:
                shifts[pc] = mask
    elif rs == 29 and ins.doesStore():
        # Even a quadword store may alias the word being tracked.
        width = {40: 1, 41: 2, 43: 4, 63: 8}.get(op)
        for key in state:
            if isinstance(key, tuple) and (not width or signed(w)-4 < key[1] < signed(w)+width):
                out.pop(key, None)
        if op == 43 and not signed(w) % 4 and rt in state:
            out["sp", signed(w)] = state[rt]
    elif op == 35 and rs == 29 and ("sp", signed(w)) in state:
        out[rt] = state["sp", signed(w)]
    out[0] = 0
    return out


def _flow(proof, fn, args, *, writer=False):
    """Forward-only body. A likely slot affects only the taken edge.

    Return masks for scaled word offsets and each JAL's outgoing stack
    arguments. A stored pointer or other entry discards all prior facts.
    """
    retail = proof.retail
    begin, end = fn.address, fn.address+fn.size
    first = retail.word(begin)
    frame = -signed(first) if first >> 16 == 0x27bd else 0
    if (frame < 0 or frame % 16 or fn.size < 8 or retail.word(end-8) != 0x03e00008
            or retail.word(end-4) != (0x27bd0000 | frame if frame else 0)
            or end-4 in proof.incoming or end-8 in proof.incoming):
        return {}, {}
    pc = begin+4 if frame else begin
    states = {pc: {0: 0, **{("sp", frame+k): mask for k, mask in args.items()}}}
    shifts, calls, kept = {}, {}, {}

    def edge(dest, state):
        states[dest] = _merge(states[dest], state) if dest in states else state

    while pc < end-8:
        w = retail.word(pc)
        ins = instruction(w, pc)
        if (not ins.isValid() or hilo_proof.writes(ins, w, 29)
                or writer and (ins.doesLink() or hilo_proof.writes(ins, w, 31))):
            return {}, {}
        state = states.get(pc, {0: 0})
        if pc != begin and any(not begin <= s < end for s in proof.incoming.get(pc, ())):
            if writer:
                return {}, {}
            state = {0: 0}
        if not ins.hasDelaySlot():
            edge(pc+4, _step(state, w, pc, shifts))
            pc += 4
            continue
        slot = retail.word(pc+4)
        delay = instruction(slot, pc+4)
        if (pc+8 > end-8 or pc+4 in proof.incoming or not delay.isValid() or delay.hasDelaySlot()
                or hilo_proof.writes(delay, slot, 29) or writer and hilo_proof.writes(delay, slot, 31)):
            return {}, {}
        if ins.doesLink():
            state.pop(31, None)
        after = _step(state, slot, pc+4, shifts)
        if w >> 26 == 3:
            calls[pc] = {k[1]: v for k, v in after.items() if isinstance(k, tuple) and 0 <= k[1] < frame}
            live = {0: 0}
            for r in after:
                if not isinstance(r, int) or not r:
                    continue
                if (w, r) not in kept:
                    kept[w, r] = _preserved(proof, w, r)
                if kept[w, r]:
                    live[r] = after[r]
            edge(pc+8, live)
        elif ins.isBranch() and not ins.doesLink():
            target = ins.getBranchVramGeneric()
            if not pc+8 <= target < end-8:
                return {}, {}
            edge(target, after)
            if not ins.isUnconditionalBranch():
                edge(pc+8, state if ins.isBranchLikely() else after)
        else:
            return {}, {}
        pc += 8
    return shifts, calls


def _indices(proof, owner, fn):
    """Recover stack argument masks from every direct, relocated owner call."""
    incoming = set(proof.incoming.get(fn.address, ()))
    calls = {pc for pc, kind, name, addr in owner.relocations
             if (kind, addr) == (R_MIPS_26, fn.address) and name in (fn.name, ".text."+fn.name)}
    if calls != incoming:
        return {}
    arguments = None
    callers = {}
    for pc in sorted(calls):
        hits = [s for s in owner.symbols if s.kind == "STT_FUNC" and s.obj == owner.obj and s != fn
                and s.section == ".text" and s.address <= pc and pc+8 <= s.address+s.size
                and owner.covers(s.address, s.size)]
        if len(hits) != 1 or proof.retail.word(pc) != 0x0c000000 | fn.address >> 2:
            return {}
        caller, = hits
        if caller not in callers:
            callers[caller] = _flow(proof, caller, {})[1]
        values = callers[caller].get(pc)
        if values is None:
            return {}
        arguments = values if arguments is None else _merge(arguments, values)
    return _flow(proof, fn, arguments or {}, writer=True)[0]


def _table_stores(proof, owner, fn, start, stride, arrays):
    """Follow two indexed table loads to stores in the same indexed record.

    Track only origins formed in a straight-line compiler suffix. A value
    without a recognised definition loses its origin on every write.
    """
    retail = proof.retail
    imports = {}
    for s in owner.imports:
        if s.section != ".data" or s.kind != "STT_OBJECT" or s.local:
            continue
        mapped = retail.at.get(s.address)
        if (not mapped or len(mapped) != 1 or mapped != retail.by_name.get(s.name)
                or mapped[0].is_func or not mapped[0].size or mapped[0].size % 4):
            continue
        for f, low in _anchors(proof, owner, s.name, s.address):
            if f == fn and low > start:
                imports[low] = mapped[0]
    if len(imports) < 2:
        return None
    offsets = _indices(proof, owner, fn)
    if not offsets:
        return None
    regs, stores = [None]*32, {}
    # _flow validated the only return and its precise stack-pop or NOP slot.
    for pc in range(start, fn.address+fn.size-8, 4):
        w = retail.word(pc)
        ins = instruction(w, pc)
        if pc in proof.incoming or not ins.isValid() or ins.hasDelaySlot():
            return None
        rs, rt, rd = w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
        left, right = regs[rs], regs[rt]
        for r in (rs, rt, rd):
            if hilo_proof.writes(ins, w, r):
                regs[r] = None
        op = w >> 26
        if len(stores) == 2 and ins.doesStore() and not (op == 43 and left == "tail" and not signed(w)):
            return None
        if op == 9 and pc == start:
            regs[rt] = "records"
        elif op == 9 and pc in imports:
            regs[rt] = ("table", imports[pc])
        elif (op == 9 and left == "records" and not signed(w) % 4
              and 2*arrays[1]-arrays[0] <= signed(w) <= stride-4):
            regs[rt] = "tail offset"
        elif op == 9 and not rs and signed(w) == stride:
            regs[rt] = "stride"
        elif op == 35 and left == "records" and signed(w) == 2*stride:
            regs[rt] = "index"
        elif not op and w & 2047 == 24 and (left, right) == ("index", "stride"):
            regs[rd] = "record offset"
        elif not op and not rs and w & 2047 == 128 and rt and right is None:
            regs[rd] = ("word index", pc)
        elif not op and w & 2047 == 33:
            if left and left[0] == "word index" and right == "record offset":
                regs[rd] = ("indexed offset", left[1])
            elif left == "records" and right and right[0] == "indexed offset":
                regs[rd] = ("record", right[1])
            elif left == "record offset" and right == "tail offset":
                regs[rd] = "tail"
            elif (left and left[0] == "word index" and right and right[0] == "table"
                  and left[1] in offsets and offsets[left[1]] <= right[1].size-4):
                regs[rd] = ("entry", right[1])
        elif not op and w & 2047 == 45 and not rt:
            regs[rd] = left
        elif op == 35 and not signed(w) and left and left[0] == "entry":
            regs[rt] = ("callback", left[1])
        elif op == 43 and signed(w) in arrays and left and left[0] == "record":
            if signed(w) in stores or not right or right[0] != "callback":
                return None
            stores[signed(w)] = (left[1], right[1])
        regs[0] = None
    if len(stores) == 2 and len({idx for idx, _ in stores.values()}) == 1:
        return tuple(stores[off][1] for off in arrays)


def _tables(proof, owner, sym, fn, high, low, calls):
    """A pair of callback arrays, populated from two complete pointer tables."""
    retail = proof.retail
    first, second = calls
    word = retail.word
    if (second != first+20 or first < high+36 or first+44 > low or high < fn.address+12
            or word(high) >> 16 != 0x3c15 or word(high-4) != 0x02822818
            or word(fn.address+4) >> 16 != 0x2402 or word(fn.address+12) != 0x0080a02d
            or word(high+8) != 0x26a40000 | sym.address & 65535
            or word(low) != 0x26a50000 | sym.address & 65535 or word(first-28) >> 16 != 0x2483):
        return False
    stride = signed(word(fn.address+4))
    offset, gap = signed(word(first-28)), signed(word(first-12))
    if (stride <= 0 or sym.size != 2*stride+8 or gap >= 0 or gap % 4 or offset % 4
            or offset+gap < 0 or offset-gap > stride):
        return False
    # The likely backedge reloads the first callback only on its taken side.
    loop = (0x00a38021, 0x8e020000 | gap & 65535, 0, 0x0220202d, 0x0040f809,
            0x26520001, 0x8e030000, 0x26240070, 0x26100004, 0x0060f809, 0x2631001c,
            0x8e620000, 0x0242102a, 0x5440fff5, 0x8e020000 | gap & 65535)
    if retail.read(first-16, 60) != struct.pack("<15I", *loop):
        return False
    for pc in range(fn.address+8, first+44, 4):
        w = word(pc)
        ins = instruction(w, pc)
        if (pc in proof.incoming and (pc != first-4 or proof.incoming[pc] != [first+36])
                or pc < high-4 and hilo_proof.writes(ins, w, 2)
                or fn.address+12 < pc < high-4 and hilo_proof.writes(ins, w, 20)
                or high-4 < pc < first-16 and hilo_proof.writes(ins, w, 5)
                or high+8 < pc < first-28 and hilo_proof.writes(ins, w, 4)
                or first-28 < pc < first-16 and hilo_proof.writes(ins, w, 3)):
            return False
    for f, start in _anchors(proof, owner, sym.section, sym.address):
        tables = _table_stores(proof, owner, f, start, stride, (offset+gap, offset))
        if not tables:
            continue
        left, right = tables
        if left.address+left.size != right.address or left.size != right.size or left.address % 4:
            return False
        data = retail.read(left.address, left.size*2)
        if data is None:
            return False
        entries = sorted(v for v, in struct.iter_unpack("<I", data))
        if (len(set(entries)) != len(entries) or entries[0] <= low
                or any(t % 4 or -1 not in proof.incoming.get(t, ()) for t in entries)):
            return False
        return all(_leaf(proof, pc, limit, 21) for pc, limit in
                   zip(entries, entries[1:]+[fn.address+fn.span]))
    return False


def prove(proof, high, low, target, dest, units):
    """Record a witness only for the exact start of a compiler-owned object."""
    retail = proof.retail
    if (high >= low or (high | low | target) & 3 or retail.read(low, 4) is None):
        return None
    fn = next((f for f in retail.functions if f.address <= high < low <= f.address+f.span-4), None)
    if not fn or len(retail.at[fn.address]) != 1 or fn.address in proof.entries:
        return None
    word = retail.word(low)
    reg = word >> 21 & 31
    if (not reg or word >> 26 not in (9, 35, 43) or word >> 26 != 43 and not word >> 16 & 31
            or retail.word(high) != 0x3c000000 | reg << 16 | (target+32768) >> 16
            or word & 65535 != target & 65535):
        return None
    found = _owner(proof, units, dest, target)
    if not found:
        return None
    owner, sym = found
    defs = hilo_proof.reaching_uppers(retail, fn.address, fn.address+fn.span, low, reg, proof.incoming)
    if high in defs and all(retail.word(pc) == retail.word(high) for pc in defs):
        label = "section pair"
    else:
        calls = _closed_calls(proof, fn, high, low, reg)
        if len(calls) == 1 and _guarded(proof, fn, owner, calls[0]):
            label = "guarded callback"
        elif len(calls) == 2 and _tables(proof, owner, sym, fn, high, low, calls):
            label = "table callbacks"
        else:
            return None
    proof.used[high, low, target] = (owner.source, sym.name, label)
    return label
