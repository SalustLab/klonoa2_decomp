"""Cross-section placement evidence is independent of TU names and retail addresses."""
import struct
from dataclasses import replace

import pytest

from kl2lib import batch, binary, compare, mixed, section_data


def words(*values):
    return struct.pack(f"<{len(values)}I", *values)


def storage(name, start, data):
    return binary.Section(name, start, len(data), data)


def test_unique_string_pair_needs_both_raw_relocations_and_a_mapped_neighbour():
    data, large, small = 0x310000, 0x320000, 0x330000
    title, key = b"SAMPLE LABEL\0", b"X\0"
    label = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    tag = replace(label, name=".sdata", section=".sdata")
    record = compare.ObjSymbol("record.1", ".data", 0, 12, "object", True)
    export = compare.ObjSymbol("next", ".data", 12, 4, "object", False)
    mapped = binary.Symbol("next", data+12, False, 4)
    fields = [compare.Reloc(0, 2, label), compare.Reloc(4, 2, tag)]

    def check(refs=fields, raw=words(0, 0, 7, 0), table=words(large, small, 7, 0),
              names=(record, export), extra=(), pool=title, tag_pool=key, source=title, reloc=()):
        obj = compare.ObjectFile({
            ".data": compare.ObjSection(".data", raw, len(raw), refs),
            ".rodata": compare.ObjSection(".rodata", source, len(source), list(reloc)),
            ".sdata": compare.ObjSection(".sdata", key, len(key), [])}, list(names))
        retail = binary.Retail([storage(".text", mixed.BASE, bytes(8)), storage(".data", data, table),
                                storage(".rodata", large, pool), storage(".sdata", small, tag_pool)],
                               [mapped, *extra])
        return section_data.paired_strings(obj, retail)

    assert check() == {".rodata": large, ".sdata": small}
    for change in (dict(refs=fields[:1]), dict(refs=[*fields, fields[0]]),
                   dict(refs=[replace(fields[0], type=4), fields[1]]),
                   dict(refs=[replace(fields[0], offset=4), fields[1]]),
                   dict(refs=[fields[0], replace(fields[1], symbol=replace(tag, local=False))]),
                   dict(refs=[fields[0], replace(fields[1], symbol=replace(tag, value=1))]),
                   dict(raw=words(0, 1, 7, 0)), dict(table=words(large, small+4, 7, 0)),
                   dict(table=words(large, small, 8, 0)), dict(names=[record]),
                   dict(names=[replace(record, size=8), export]), dict(extra=[mapped]),
                   dict(extra=[replace(mapped, address=data)]), dict(pool=title*2), dict(tag_pool=key*2),
                   dict(pool=title[:-1], source=title[:-1]), dict(reloc=fields)):
        assert check(**change) == {}


def test_unreferenced_common_must_fill_one_gap_between_independent_anchors():
    start = 0x410100
    left = batch.Symbol("head", start-32, 32, ".bss", batch.RETAINED, "STT_OBJECT", False)
    piece = batch.Piece(".bss", start+64, 24, "u.o", ".bss")
    tail = batch.Symbol("state", start+64, 0, ".bss", "u.o", "STT_NOTYPE", True)
    mapped = [binary.Symbol("head", start-32, False, 32), binary.Symbol("state", start+64, False, 24)]
    users = {("head", start-32, 32)}
    fields = [(mixed.BASE, 5, ".bss", start+64), (mixed.BASE+4, 6, ".bss", start+64)]
    pending = [("scratch", 16, 64)]

    def check(unknown=pending, predecessors=(left,), parts=(piece,), symbols=(tail,), rels=fields,
              consumers=users, extra=(), bss=None):
        retail = binary.Retail([storage(".text", mixed.BASE, bytes(8)),
                                binary.Section(".bss", start-128, 512, bss)], mapped+list(extra))
        return section_data.common_gap(retail, unknown, predecessors, parts, symbols, rels, consumers)

    assert check() == batch.Symbol("scratch", start, 64, ".bss", batch.RETAINED, "STT_OBJECT", False)
    for bad in (dict(unknown=[]), dict(unknown=pending*2), dict(unknown=[("scratch", 3, 64)]),
                dict(unknown=[("scratch", 16, 48)]), dict(unknown=[("scratch", 16, 80)]),
                dict(unknown=[("alias;", 16, 64)]), dict(unknown=[("scratch", 512, 64)]),
                dict(predecessors=[]), dict(predecessors=[replace(left, size=16)]),
                dict(predecessors=[replace(left, local=True)]), dict(parts=[]),
                dict(parts=[replace(piece, size=20)]), dict(symbols=[replace(tail, local=False)]),
                dict(symbols=[replace(tail, obj="other.o")]), dict(rels=fields[:1]), dict(consumers=set()),
                dict(extra=[binary.Symbol("alias", start+8, False, 4)]), dict(extra=[mapped[0]]),
                dict(extra=[binary.Symbol("scratch", start-80, False, 32)]), dict(bss=bytes(512))):
        with pytest.raises(ValueError):
            check(**bad)


def test_zero_word_group_needs_peer_anchors_and_no_access_to_unattested_slots():
    base = binary.GP-64
    part = batch.Piece(".sdata", base, 16, "u.o", ".sdata")
    members = [compare.ObjSymbol(name, ".sdata", offset, 4, "object", False)
               for offset, name in enumerate(("a", "b", "c", "d"))]
    members = [replace(s, value=s.value*4) for s in members]
    names = [binary.Symbol("a", base, False, 4), binary.Symbol("c", base+8, False, 4),
             binary.Symbol("d", base+12, False, 4)]
    consumers = {("a", base, 4), ("d", base+12, 4)}

    def check(p=part, slots=members, labels=names, users=consumers, raw=bytes(16),
              code=words(0x8f82ffc0, 0x8f83ffcc), data=bytes(8)):
        retail = binary.Retail([storage(".text", mixed.BASE, code), storage(".sdata", base, raw),
                                storage(".data", 0x300000, data)], labels)
        return section_data.zero_words(retail, p, slots, users)

    assert check()
    # The GP fields at -64 and -52 refer to the two attested edge words.
    # Little-endian left/right transfers can end or start inside either word.
    for safe in (words(0x6b82ffc2, 0x6f83ffcd), words(0xb382ffc2, 0xb783ffcd),
                 words(0x8b82ffc3, 0x9b83ffcc), words(0xab82ffc3, 0xbb83ffcc),
                 words(0x3c020040, 0x6843e032, 0x6c43e03d),
                 words(0x3c020040, 0x8c43e030, 0xac43e03c)):
        assert check(code=safe)
    for overlap in (words(0xdf82ffc0, 0x8f83ffcc), words(0xff82ffc0), words(0x7b82ffc0),
                    words(0x7f82ffcc), words(0xdb82ffc0), words(0xfb82ffc0),
                    words(0x6b82ffcc), words(0x6f82ffc2), words(0xb382ffcc), words(0xb782ffc2),
                    words(0x3c020040, 0xdc43e030), words(0x3c020040, 0xfc43e030),
                    words(0x3c020040, 0x7843e030), words(0x3c020040, 0x7c43e030),
                    words(0x3c020040, 0x6843e03c), words(0x3c020040, 0x6c43e032),
                    words(0x3c020040, 0xb043e03c), words(0x3c020040, 0xb443e032)):
        assert not check(code=overlap)
    for bad in (dict(p=replace(part, section=".data")), dict(p=replace(part, start=base+4)),
                dict(slots=members[1:]), dict(slots=[*members, members[2]]),
                dict(slots=[members[0], replace(members[1], size=2), *members[2:]]),
                dict(slots=[members[0], replace(members[1], local=True), *members[2:]]),
                dict(labels=names+[names[0]]), dict(labels=names+[binary.Symbol("gap", base+6, False)]),
                dict(labels=names+[binary.Symbol("b", base+32, False, 4)]),
                dict(users={("a", base, 4)}), dict(users={("d", base+12, 4)}),
                dict(raw=words(0, 0, 1, 0)), dict(code=words(0x8f83ffc4)), dict(code=words(0xaf83ffc8)),
                dict(code=words(0x3c020040, 0x2442e034)), dict(data=words(base+5, 0))):
        assert not check(**bad)


def test_halfword_origins_require_both_wrapper_paths_and_independent_coordinate_math():
    pc, a, b, lookup, core = 0x100000, 0x100040, 0x1000a0, 0x1000b0, 0x1000c0
    first, second = binary.GP-128, binary.GP-120
    fields = [(pc, 7, "p", first), (pc+12, 4, "indexed", a), (pc+20, 7, "q", second),
              (pc+32, 5, "string", 0x310020), (pc+36, 4, "direct", b), (pc+40, 6, "string", 0x310020)]
    paths = [(a+32, 4, ".text", lookup), (a+56, 5, "glyph", 0x101000), (a+60, 6, "glyph", 0x101000),
             (a+80, 4, ".text", core), (b, 5, "glyph", 0x101000), (b+4, 4, ".text", core),
             (b+8, 6, "glyph", 0x101000)]
    positions = [batch.Symbol("p", first, 4, ".sdata", batch.RETAINED, "STT_OBJECT", False),
                 batch.Symbol("q", second, 4, ".sdata", batch.RETAINED, "STT_OBJECT", False)]
    functions = [batch.Symbol(name, addr, size, ".text", "render", "STT_FUNC", local)
                 for name, addr, size, local in (("indexed", a, 88, False), ("direct", b, 12, False),
                                                ("fetch", lookup, 8, False), ("apply", core, 224, True))]
    names = [binary.Symbol("p", first, False, 4), binary.Symbol("q", second, False, 4)]
    names.extend(binary.Symbol(f.name, f.address, True) for f in functions)
    text = bytearray(0x1a0)

    def put(addr, *values):
        struct.pack_into(f"<{len(values)}I", text, addr-pc, *values)

    put(pc, 0x2784ff80, 0x3405ffff, 0x03a0302d, 0x0c040010, 0x24070017,
        0x2784ff88, 0x3405ffff, 0x03a0302d, 0x3c070031, 0x0c040028, 0x24e70020)
    put(a, 0x27bdffc0, 0xffbf0030, 0xffb20020, 0xffb10010, 0xffb00000, 0x0080802d,
        0x00a0882d, 0x00c0902d, 0x0c04002c, 0x00e0202d, 0x0200202d, 0x0220282d, 0x0240302d,
        0x0040382d, 0x3c080010, 0x25081000, 0xdfbf0030, 0xdfb20020, 0xdfb10010, 0xdfb00000,
        0x08040030, 0x27bd0040)
    put(b, 0x3c080010, 0x08040030, 0x25081000)
    put(lookup, 0x03e00008, 0)
    put(core, 0x27bdff70, 0xffbf0080, 0xffb60070, 0xffb50060, 0xffb40050, 0xffb30040,
        0xffb20030, 0xffb10020, 0xffb00010, 0x0080902d, 0x00a0b02d, 0x00c0a82d, 0x00e0882d,
        0x96420000, 0xa7a20000, 0x96420002, 0xa7a20002)
    put(core+120, 0x96420000, 0xa7a20000, 0x97a20002, 0x2442fc18, 0x00431023, 0x10000014, 0xa7a20002)
    put(core+208, 0x97a20000, 0x9603000c, 0x00431021, 0xa7a20000)

    def check(call=fields, rels=paths, imports=positions, symbols=functions, labels=names, edit=None, other=()):
        data = bytearray(text)
        if edit:
            address, word = edit
            if isinstance(word, tuple):
                struct.pack_into(f"<{len(word)}I", data, address-pc, *word)
            else:
                struct.pack_into("<I", data, address-pc, word)
        retail = binary.Retail([storage(".text", pc, bytes(data)),
                                storage(".sdata", first, words(0x350040, 0, 0x350080)), *other], labels)
        caller = batch.Unit("a", "call", "", ".text", pc, 44, 0, 0, (), tuple(imports), tuple(call))
        renderer = batch.Unit("b", "render", "", ".text", a, 352, 0, 0, tuple(symbols), (), tuple(rels))
        return section_data.draw_positions(retail, [caller, renderer])

    assert check() == {first, second}
    for i in range(len(fields)):
        assert not check(call=fields[:i]+fields[i+1:])
    for i in range(len(paths)):
        assert not check(rels=paths[:i]+paths[i+1:])
    for change in (dict(imports=positions[:1]), dict(imports=[replace(positions[0], local=True), positions[1]]),
                   dict(symbols=functions[:-1]), dict(symbols=functions+[functions[-1]]),
                   dict(labels=names+[names[0]]), dict(labels=names+[binary.Symbol("alias", first+2, False)]),
                   dict(call=fields+[(pc+16, 7, "p", first+2)]), dict(call=fields+[fields[0]]),
                   dict(edit=(pc, 0x8f84ff80)), dict(edit=(pc+36, 0x0c040010)), dict(edit=(a+40, 0x0220202d)),
                   dict(edit=(b+4, 0x08040031)), dict(edit=(lookup+4, 0x24100000)),
                   dict(other=[storage(".data", 0x300000, words(second+1))]),
                   dict(edit=(core+180, 0x8f83ff82)), dict(edit=(core+180, (0x3c020040, 0x2442dff0))),
                   dict(rels=paths+[paths[1]]), dict(rels=paths+[paths[3]]),
                   dict(edit=(core+52, 0x8e420000)), dict(edit=(core+60, 0x96420000)),
                   dict(edit=(core+144, 0xafa20000)), dict(edit=(core+220, 0xa7a20002))):
        assert not check(**change)



def test_zero_vector_record_needs_two_copy_calls_and_the_next_boundary():
    site, data = 0x100000, 0x318000
    target, copy = data+16, site+36
    code = words(0x3c020032, 0x0220282d, 0x24528010, 0x0c040009, 0x0240202d,
                 0x3c040032, 0x0220282d, 0x0c040009, 0x24848010, 0x78a60000, 0x03e00008, 0x7c860000)
    item = batch.Symbol("vectors", data, 48, ".data", "x.o", "STT_OBJECT", False)
    part = batch.Piece(".data", data, 48, "x.o", ".data")
    callers = [batch.Symbol("a", site, 20, ".text", "x.o", "STT_FUNC", False),
               batch.Symbol("b", site+20, 16, ".text", "x.o", "STT_FUNC", False)]
    fields = [(site, 5, ".data", target), (site+8, 6, ".data", target), (site+12, 4, "copy", copy),
              (site+20, 5, ".data", target), (site+28, 4, "copy", copy), (site+32, 6, ".data", target)]
    labels = [binary.Symbol("copy", copy, True), binary.Symbol("vectors", data, False, 36),
              binary.Symbol("end", data+48, False)]

    def check(body=code, symbols=labels, rels=fields, raw=bytes(48), fns=callers, extent=part):
        retail = binary.Retail([storage(".text", site, body), storage(".data", data, raw)], symbols)
        return section_data.vector_extent(retail, item, [extent], fns, rels)

    assert check()
    for i in range(len(fields)):
        assert not check(rels=fields[:i]+fields[i+1:])
    for i in (0, 8, 12, 16, 20, 28, 32, 36, 40, 44):
        assert not check(body=code[:i]+words(0)+code[i+4:])
    assert not check(symbols=labels[:2])
    assert not check(symbols=[*labels, binary.Symbol("other", data+40, False, 4)])
    assert not check(symbols=[labels[0], replace(labels[1], size=28), labels[2]])
    assert not check(raw=bytes(47)+b"1")
    assert not check(extent=replace(part, size=64))
    assert not check(fns=callers[:1])


def test_data_prefix_needs_a_complete_relocated_retained_vector_load():
    start, data = 0x100000, 0x318000
    part = batch.Piece(".data", data, 48, "x.o", ".data")
    words3 = words(0x3c080032, 0x25088000, 0xd90c0000)
    raw = words(*range(12))
    sym = compare.ObjSymbol(".data", ".data", 0, 0, "section", True)
    prefix = compare.ObjSymbol("table", ".data", 0, 0, "notype", True)
    items = [prefix, replace(prefix, name="x", value=16, kind="object", size=16),
             replace(prefix, name="y", value=32, kind="object", size=16)]
    rels = [compare.Reloc(0, 5, sym), compare.Reloc(4, 6, sym)]
    text = words(0x3c080000, 0x25080000, 0xd90c0000)

    loads = words(0x3c060032, 0x24c68010, 0xd8cb0000, 0x3c060032, 0x24c68020, 0xd8cb0000)

    def check(code=words3, symbols=items, refs=rels, listing=text, more=(), stored=raw, anchors=loads):
        retail = binary.Retail([storage(".text", start, code+anchors), storage(".data", data, stored)],
                               [binary.Symbol("draw", start, True), binary.Symbol("uses", start+len(code), True), *more])
        sections = {".text.draw": compare.ObjSection(".text.draw", listing, len(listing), refs),
                    ".data": compare.ObjSection(".data", raw, 48, [])}
        live = []
        for i, name in enumerate((".text.sine", ".text.cosine")):
            body = words(0x3c060000, 0x24c60010+i*16, 0xd8cb0000)
            sections[name] = compare.ObjSection(name, body, 12, rels)
            live.append(batch.Piece(".text", start+len(code)+12*i, 12, "x.o", name))
        obj = compare.ObjectFile(sections, [sym, *symbols])
        return section_data.vector_prefix(retail, part, obj, {".text.draw": len(listing)}, "table", live)

    assert check()
    assert not check(code=words3*2)
    assert check(stored=raw*2)
    assert not check(stored=raw*2, anchors=loads[:4]+words(0x24c68040)+loads[8:])
    assert not check(anchors=loads[:12]+loads[:12])
    assert not check(symbols=[replace(prefix, local=False), *items[1:]])
    assert not check(symbols=items[:-1])
    assert not check(refs=rels[:1])
    assert not check(refs=[rels[0], replace(rels[1], type=4)])
    assert not check(listing=text[:8]+words(0))
    assert not check(more=[binary.Symbol("other", data+4, False, 8)])
    for i in (0, 4, 8):
        assert not check(code=words3[:i]+words(0)+words3[i+4:])



def test_retained_vector_redirect_requires_validated_prefix_and_both_addends():
    from kl2lib import batch_validate

    start, target = 0x100000, 0x318000
    p = batch.Piece(".data", target, 48, "x.o", ".data")
    sym = batch.Symbol("table", target, 0, ".data", "x.o", "STT_NOTYPE", True)
    code = words(0x3c080032, 0x25088000, 0xd90c0000)
    retail = binary.Retail([storage(".text", start, code), storage(".data", target, bytes(48))],
                           [binary.Symbol("draw", start, True)])
    body = batch.SectionedUnit("src/x.c", "x.o", "", ".text", start+16, 8, 0, 0,
                               (sym,), (), (), (p,), discarded=((".text.draw", 16),),
                               vector_loads=((start, target),))
    refs = {start: ("base_data", 5, 0), start+4: ("base_data", 6, 0)}

    def run(unit=body, operands=refs, addr=target, indirect=False):
        return batch_validate.section_pair(retail, [unit], p, operands, start, start+4, addr, indirect)

    assert run() == "base_data"
    for bad in (dict(unit=replace(body, symbols=())), dict(unit=replace(body, vector_loads=())),
                dict(unit=replace(body, discarded=())), dict(addr=target+4), dict(indirect=True),
                dict(operands={**refs, start+4: ("base_data", 6, 4)})):
        with pytest.raises(ValueError):
            run(**bad)
