"""Relocated references to linker-owned GP and repeated private strings."""
import hashlib
from dataclasses import replace

import pytest

from kl2lib import batch, binary, compare, progress
from test_batch import ALPHA, BASE
from test_ownership import RET, elf, words

GP = binary.Symbol("_gp", binary.GP, False)


def linked_gp(tmp_path, *, symbols=(GP,), size=0, upper=0x3c050000, gap=0, lower=0x24a50000,
              final=0x24a5e070, assisted=True, bind_common=True):
    code = words(upper, gap, lower, RET, 0)
    obj = tmp_path / "test.o"
    blob = elf(code, [("gcc2_compiled.", 0, 0, 0, 1), ("__gnu_compiled_c", 0, 0, 0, 1),
                      ("start", 0, 20, 0x12, 1), ("_gp", 0, size, 0x10, 0)],
               [(".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
                (".rel.text", 9, 0, words(0, 0x405, 8, 0x406), 3, 1, 4, 8)])
    obj.write_bytes(blob)
    target = words(upper | 0x40, gap, final, RET, 0)
    retail = binary.Retail([binary.Section(".text", BASE, 24, target+bytes(4))],
                           [binary.Symbol("start", BASE, True), *symbols])
    row = dict(source="src/test.c", object=str(obj), functions=[
        dict(symbol="start", address=hex(BASE), size=20, status="EXACT", inline_asm=False)])
    ledger = [progress.Entry(BASE, "start", row["source"], 20)]
    return batch.provider(row, hashlib.sha256(blob).hexdigest(), ledger, retail,
                          assisted=assisted, bind_common=bind_common)


def test_linker_gp_is_a_relocated_constant_without_storage(tmp_path):
    unit = linked_gp(tmp_path)
    assert unit.relocations == ((BASE, 5, "_gp", binary.GP), (BASE+8, 6, "_gp", binary.GP))
    assert not unit.imports and not unit.data
    with pytest.raises(ValueError):
        batch.identifier("_gp")


@pytest.mark.parametrize("bad", [
    dict(symbols=()), dict(symbols=(GP, GP)), dict(symbols=(replace(GP, size=4),)), dict(size=4),
    dict(symbols=(GP, replace(GP, name="alias"))), dict(symbols=(replace(GP, is_func=True),)),
    dict(gap=0x24050000), dict(gap=0x10000002), dict(lower=0x24a40000, final=0x24a4e070),
    dict(lower=0x8ca50000, final=0x8ca5e070), dict(lower=0x24a50004, final=0x24a5e074),
    dict(assisted=False), dict(bind_common=False),
])
def test_linker_gp_requires_the_mapped_base_and_unchanged_register(tmp_path, bad):
    with pytest.raises(ValueError):
        linked_gp(tmp_path, **bad)


def test_common_may_span_the_linker_value_but_no_real_symbol():
    start = binary.GP-16
    sections = [binary.Section(".text", BASE, 4, bytes(4)), binary.Section(".bss", start-16, 64, None)]
    item = binary.Symbol("array", start, False, 32)

    def owner(*extra):
        return batch.retained_common(binary.Retail(sections, [item, *extra]), "array", 8, 32, ())

    assert owner(GP).address == start
    for others in [(GP, GP), (replace(GP, address=start+4),), (replace(GP, size=1),),
                   (replace(GP, name="label"),), (GP, replace(GP, name="alias"))]:
        with pytest.raises(ValueError):
            owner(*others)


def pointed_string(*, value=b"abc\0", offset=0, symbol_size=4, mapped_size=4, load=0x8c450000,
                   local=False, gap=0, field=True, anchor=True, prefix=0):
    src, dst = 0x301000, 0x302000
    pointer = compare.ObjSymbol("pointer", ".data", 0, symbol_size, "object", local)
    table = compare.ObjSymbol(".data", ".data", 0, 0, "section", True)
    literal = compare.ObjSymbol(".rodata", ".rodata", 0, 0, "section", True)
    refs = [compare.Reloc(4, 5, table), compare.Reloc(12, 6, table)] if anchor else []
    code = compare.ObjSection(".text", words(prefix, 0x3c020000, gap, load, RET, 0), 24, refs)
    data = compare.ObjSection(".data", words(offset if field else dst), 4,
                              [compare.Reloc(0, 2, literal)] if field else [])
    ro = compare.ObjSection(".rodata", value, len(value), [])
    obj = compare.ObjectFile({s.name: s for s in (code, data, ro)}, [pointer, table, literal])
    target = words(prefix, 0x3c020030, gap, load | 0x1000, RET, 0)
    retail = binary.Retail([binary.Section(".text", ALPHA.address, 24, target),
                            binary.Section(".data", src, 4, words(dst+offset)),
                            binary.Section(".rodata", dst, len(value)*2, value*2)],
                           [binary.Symbol("pointer", src, False, mapped_size)])
    parts = [batch.Piece(".data", src, 4, ALPHA.obj, ".data"),
             batch.Piece(".rodata", dst, len(value), ALPHA.obj, ".rodata")]
    return batch.sites(obj, (), ALPHA.address, retail, [replace(ALPHA, size=24)], parts, assisted=True)


def test_repeated_string_requires_a_loaded_pointer_to_the_exact_copy():
    expected = ((BASE+20, 5, ".data", 0x301000), (BASE+28, 6, ".data", 0x301000),
                (0x301000, 2, ".rodata", 0x302000))
    assert pointed_string() == expected
    assert pointed_string(prefix=0x10400003) == expected  # LUI in an ordinary BEQ delay slot
    for change in [dict(prefix=0x10400002), dict(prefix=0x50400003), dict(prefix=0x10000003),
                   dict(field=False), dict(anchor=False), dict(offset=1), dict(symbol_size=2),
                   dict(mapped_size=2), dict(local=True), dict(gap=0x24020000), dict(load=0xac450000),
                   dict(value=b"abc"), dict(value=b"a\0b\0"), dict(value=b"\xff\0")]:
        with pytest.raises(ValueError):
            pointed_string(**change)


def test_private_reservation_is_bracketed_by_two_local_address_loads():
    from kl2lib import section_refs

    data = 0x400000
    block = batch.Piece(".bss", data, 256, ALPHA.obj, ".bss")
    first = batch.Symbol("records", data, 0, ".bss", block.obj, "STT_NOTYPE", True)
    second = replace(first, name="after", address=data+192)
    reader = replace(ALPHA, address=BASE)
    writer = replace(reader, name="writer", address=BASE+12)
    rels = ((BASE, 5, ".bss", data), (BASE+8, 6, ".bss", data),
            (BASE+12, 5, ".bss", data+192), (BASE+20, 6, ".bss", data+192))
    code = words(0x3c100040, 0x24510020, 0x26100000, 0x3c100040, 0x24510010, 0x261000c0)
    listing = (b"\t.section\t.bss\nrecords:\n\t.align\t6\n\t.space\t192\n\t.previous\n"
               b'.stabs "after:S12",40,0,0,after\n'
               b"\t.section\t.bss\nafter:\n\t.align\t6\n\t.space\t64\n\t.previous\n")
    unit = batch.Unit("src/table.c", block.obj, "", ".text", BASE, 24, 0, 0,
                      (first, second, reader, writer), (), rels, (block,))

    def hits(owner=unit, target=data+166, raw=code, asm=listing, symbols=()):
        retail = binary.Retail([binary.Section(".text", BASE, 24, raw),
                                binary.Section(".bss", data, 256, None)], list(symbols))
        return section_refs.reservation(retail, owner, block, target, asm)

    assert hits() == (data, data+192, BASE)
    for i in range(4):
        assert not hits(replace(unit, relocations=rels[:i]+rels[i+1:]))
    for altered in (listing*2, listing.replace(b"192", b"196"), listing.replace(b".align\t6", b".align\t5"),
                    listing.replace(b".stabs", b".word"), listing.replace(b"after:", b"other:")):
        assert not hits(asm=altered)
    for address in (data, data+192, data+200):
        assert not hits(target=address)
    assert not hits(symbols=[binary.Symbol("overlap", data+44, False, 4)])
    assert not hits(raw=code[:4]+words(0x24100000)+code[8:])
    assert not hits(replace(unit, symbols=(replace(first, local=False), second, reader, writer)))
    assert not hits(replace(unit, symbols=(first, second, reader, writer, replace(first, address=data+4))))
    assert not hits(replace(unit, symbols=(first, second, replace(reader, size=24))))
