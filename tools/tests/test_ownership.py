"""Standalone ELF32 fixtures. No game, compiler, assembly build or prior reports."""
import hashlib
import json
import struct

import pytest

from kl2lib import binary, ownership, progress


def words(*values):
    return struct.pack(f"<{len(values)}I", *values)


RET = 0x03E00008
BODY = words(0x10800001, 0, RET, 0, RET, 0x24020001)
LEFT = words(RET, 0x24020002)
RIGHT = words(RET, 0x24020003)
FUNCS = [("one", 0, 16, 0x12, 1), ("two", 16, 8, 0x12, 1)]
SOURCE = "src/test.c"


def elf(code, symbols=(), extra=(), *, phase=False, executable=False, align=8):
    # .text at file 56, then shared strings, symbols and any extra sections.
    name = ".part.text" if phase else ".text"
    strings = bytearray(b"\0")

    def index(text):
        if not text:
            return 0
        pos = len(strings)
        strings.extend(text.encode() + b"\0")
        return pos

    names = [index(n) for n in [name, ".strtab", ".symtab", *(s[0] for s in extra)]]
    table = bytes(16) + b"".join(struct.pack("<IIIBBH", index(n), v, size, info, 0, sec)
                                 for n, v, size, info, sec in symbols)
    data = bytearray(56)
    headers = bytearray(40)
    sections = [(name, 1, 6, code, 0, 0, align, 0), (".strtab", 3, 0, strings, 0, 0, 1, 0),
                (".symtab", 2, 0, table, 2, 1 + sum(s[3] < 16 for s in symbols), 4, 16), *extra]
    for n, (_, kind, flags, payload, link, info, alignment, entsize) in zip(names, sections):
        data.extend(bytes(-len(data) % alignment))
        addr = 0x100000 if executable and flags == 6 else 0
        headers.extend(words(n, kind, flags, addr, len(data), len(payload), link, info, alignment, entsize))
        data.extend(payload)
    data.extend(bytes(-len(data) % 4))
    data[:52] = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01", 2 if executable else 1,
                            8, 1, 0, 0, len(data), 0x20924001, 52, 0, 0, 40, len(sections)+1, 2)
    return bytes(data + headers)


def sample(*, code=BODY, funcs=FUNCS, extra=(), align=8, left=LEFT, right=RIGHT,
           jump=0x0C040004, rel=words(0, 0x104), addend=4, provider=1):
    ledger = [progress.Entry(0x100008, "before", "src/a.c", 8),
              progress.Entry(0x100010, "one", SOURCE, 16),
              progress.Entry(0x100020, "two", SOURCE, 8),
              progress.Entry(0x100028, "after", "src/b.c", 8)]
    symbols = [binary.Symbol(e.symbol, e.address, True) for e in ledger]
    labels = [("", 0, 0, 3, provider)] + [(f"L{pc:08X}", pc-0x100000, 0, 0, 1)
                                          for pc in (0x100010, 0x100018, 0x100020)]
    part = words(0x0C000000 | addend, 0) + left + code + right
    phase = elf(part, labels, [(".rel.part.text", 9, 64, rel, 3, 1, 4, 8)], phase=True)
    image = elf(words(jump, 0) + left + code + right, executable=True)
    return dict(obj=elf(code, funcs, extra, align=align), image=image, phase=phase,
                ledger=ledger, symbols=symbols, source=SOURCE)


def test_full_coverage():
    data = sample()
    observed = ownership.derive(**data)
    expected = {
        "revision": "NTSC-U SLUS_201.51", "retail_sha1": hashlib.sha1(data["image"]).hexdigest(),
        "source": "src/test.c", "object": "test.o", "object_sha256": hashlib.sha256(data["obj"]).hexdigest(),
        "abi": {"osabi": "ELFOSABI_SYSV", "abi_version": 0, "e_flags": "0x20924001",
                "symbol_count": 3, "sh_info": 1, "first_nonlocal": 1, "locals_at_or_after_sh_info": [],
                "nonlocals_before_sh_info": [], "locals_after_nonlocal": []},
        "sections": [[0, "", "SHT_NULL", 0, 0, "0x0", "0x0", "reserved"],
                     [1, ".text", "SHT_PROGBITS", 6, 8, "0x38", "0x18", "compiled"],
                     [2, ".strtab", "SHT_STRTAB", 0, 1, "0x50", "0x1f", "symbol names"],
                     [3, ".symtab", "SHT_SYMTAB", 0, 4, "0x70", "0x30", "symbol metadata"]],
        "gp0": None,
        "symbols": [[0, "", "STB_LOCAL", "STT_NOTYPE", "SHN_UNDEF", "0x0", "0x0"],
                    [1, "one", "STB_GLOBAL", "STT_FUNC", 1, "0x0", "0x10"],
                    [2, "two", "STB_GLOBAL", "STT_FUNC", 1, "0x10", "0x8"]],
        "input": ["0x0", "0x18"], "text_sha256": hashlib.sha256(BODY).hexdigest(),
        "va": ["0x100010", "0x100028"], "file": ["0x48", "0x60"],
        "neighbors": [["before", "0x100008", "0x100010"], ["after", "0x100028", "0x100030"]],
        "expected_functions": [[1, "0x100010", "0x100020"], [2, "0x100020", "0x100028"]],
        "incoming": [["0x100000", "0x100010", 1, "0x0", "0x10"]],
        "control": [["0x100010", "branch", "0x100018", "0x100014"],
                    ["0x100018", "return", None, "0x10001c"],
                    ["0x100020", "return", None, "0x100024"]],
        "phase3a_sha256": hashlib.sha256(data["phase"]).hexdigest(),
        "phase3a_reference": "jal R_MIPS_26 .part.text", "outgoing_relocations": [],
        "expected_output": ".text", "padding": [], "linked_extent": None,
        "evidence_and_limits": "docs/phase3b-plan.md#stage-2-static-ownership",
    }
    assert observed == expected
    ownership.compare_record(json.dumps(expected), observed)


@pytest.mark.parametrize("field,value", [
    ("object_sha256", "stale"), ("retail_sha1", "wrong"), ("source", "src/alias.c"),
    ("va", ["0x100008", "0x100020"]), ("file", ["0x48", "0x64"]), ("input", ["0x4", "0x18"]),
    ("expected_functions", [[1, "0x100010", "0x100024"], [2, "0x100020", "0x100028"]]),
    ("expected_functions", [[2, "0x100010", "0x100020"], [1, "0x100020", "0x100028"]]),
    ("symbols", []), ("sections", []), ("neighbors", []), ("padding", ["unknown"]),
    ("incoming", []), ("incoming", [["0x100000", "0x100010", 2, "0x0", "0x10"]]),
    ("control", []), ("linked_extent", 24), ("gp0", False),
])
def test_record_cannot_override_evidence(field, value):
    observed = ownership.derive(**sample())
    with pytest.raises(ValueError, match=field):
        ownership.compare_record(json.dumps({**observed, field: value}), observed)


def test_duplicate_key():
    with pytest.raises(ValueError, match="duplicate"):
        ownership.compare_record('{"va":0,"va":1}', {"va": 1})


@pytest.mark.parametrize("changes,message", [
    (dict(funcs=FUNCS[1:]), "ledger"),
    (dict(funcs=FUNCS + FUNCS[:1]), "duplicate"),
    (dict(funcs=[("alias", 0, 16, 0x12, 1), FUNCS[1]]), "ledger"),
    (dict(funcs=[("one", 0, 16, 2, 1), FUNCS[1]]), "binding"),
    (dict(funcs=[("one", 0, 16, 0x11, 1), FUNCS[1]]), "symbol"),
    (dict(funcs=[("one", 0, 20, 0x12, 1), FUNCS[1]]), "size"),
    (dict(funcs=[("one", 0, 16, 0x12, 2), FUNCS[1]]), "section"),
    (dict(funcs=[("one", 0, 16, 0x12, 0xfff1), FUNCS[1]]), "section"),
    (dict(funcs=[FUNCS[0], ("two", 8, 8, 0x12, 1)]), "bases"),
    (dict(funcs=FUNCS+[("alias", 0, 0, 0x10, 1)]), "symbol"),
    (dict(funcs=FUNCS+[("common", 4, 8, 0x11, 0xff03)]), "symbol"),
    (dict(funcs=FUNCS+[("import", 0, 0, 0x10, 0)]), "symbol"),
    (dict(extra=[(".data", 1, 3, bytes(4), 0, 0, 4, 0)]), "section"),
    (dict(extra=[(".bss", 8, 3, bytes(4), 0, 0, 4, 0)]), "section"),
    (dict(extra=[(".orphan", 1, 0, b"", 0, 0, 1, 0)]), "section"),
    (dict(extra=[(".rel.text", 9, 64, words(0, 0x104), 3, 1, 4, 8)]), "section"),
    (dict(code=BODY+bytes(8)), "coverage"),
    (dict(align=32), "align"),
    (dict(jump=0x0C040005), "interior"),
    (dict(jump=0x10000004), "interior"),
    (dict(rel=b""), "relocation"),
    (dict(rel=words(0, 0x104, 0, 0x104)), "duplicate"),
    (dict(rel=words(0, 0x107)), "relocation"),
    (dict(rel=words(0, 0x104, 4, 0x104)), "relocation"),
    (dict(rel=words(0, 0x204)), "provider"),
    (dict(provider=0xfff1), "provider"),
    (dict(addend=5), "addend"),
    (dict(code=words(0x10800003)+BODY[4:]), "branch"),
    (dict(code=BODY[:-8]+words(0x24020005, RET)), "delay"),
    (dict(left=words(0, RET)), "boundary"),
    (dict(right=words(RET, 0x100014)), "pointer"),
])
def test_reject_bad_evidence(changes, message):
    with pytest.raises(ValueError, match=message):
        ownership.derive(**sample(**changes))


@pytest.mark.parametrize("length,message", [(12, "gap"), (20, "overlap")])
def test_ledger_and_symbols_agree_but_partition_is_wrong(length, message):
    data = sample(funcs=[("one", 0, length, 0x12, 1), FUNCS[1]])
    data["ledger"][1] = progress.Entry(0x100010, "one", SOURCE, length)
    with pytest.raises(ValueError, match=message):
        ownership.derive(**data)


def test_map_alias_and_neighbor_intrusion():
    data = sample()
    data["symbols"].append(binary.Symbol("alias", 0x100010, False))
    with pytest.raises(ValueError, match="map"):
        ownership.derive(**data)
    data["symbols"].pop()
    data["ledger"][0] = progress.Entry(0x100008, "before", "src/a.c", 12)
    with pytest.raises(ValueError, match="neighbor"):
        ownership.derive(**data)


def test_wrong_bytes_and_wrong_revision():
    data = sample()
    data["obj"] = elf(BODY[:-4]+words(0x24020004), FUNCS)
    with pytest.raises(ValueError, match="retail"):
        ownership.derive(**data)
    with pytest.raises(binary.BinaryError, match="SHA-1"):
        ownership.authenticate(data["image"], data["obj"], "invalid")


def test_stale_object_even_with_identical_text():
    data = sample()
    with pytest.raises(ValueError, match="SHA-256"):
        ownership.check_object(data["obj"] + b"junk", hashlib.sha256(data["obj"]).hexdigest())


def test_missing_reference_and_multiple_occurrences():
    with pytest.raises(ValueError, match="incoming"):
        ownership.derive(**sample(jump=0, rel=b""))
    with pytest.raises(ValueError, match="unique"):
        ownership.derive(**sample(right=BODY))


def test_3a_body_mismatch():
    data = sample()
    data["phase"] = sample(code=BODY[:-4]+words(0x24020004))["phase"]
    with pytest.raises(ValueError, match="3A"):
        ownership.derive(**data)


def test_wrong_slot_and_indirect_edge():
    data = sample()
    data["phase"] = data["phase"].replace(words(0x0c000004, 0), words(0x0c000004, 1))
    with pytest.raises(ValueError, match="delay"):
        ownership.derive(**data)
    data = sample(code=words(0x0060f809, 0) + BODY[8:])
    # This removes the branch, so the old branch label must disappear as well.
    with pytest.raises(ValueError, match="label"):
        ownership.derive(**data)


def test_unlisted_relocation_section():
    data = sample()
    data["phase"] = elf(words(0x0c000004, 0) + LEFT + BODY + RIGHT, [("", 0, 0, 3, 1)],
                        [(".rel.part.text", 9, 64, words(0, 0x104), 3, 1, 4, 8),
                         (".rel.other", 9, 64, words(16, 0x104), 3, 1, 4, 8)], phase=True)
    with pytest.raises(ValueError, match="relocation section"):
        ownership.derive(**data)


@pytest.mark.parametrize("index,size", [(0, 12), (1, 12), (3, 4)])
def test_explicit_map_size_conflicts_with_ledger(index, size):
    data = sample()
    entry = data["ledger"][index]
    data["symbols"][index] = binary.Symbol(entry.symbol, entry.address, True, size)
    with pytest.raises(ValueError, match="map size"):
        ownership.derive(**data)


@pytest.mark.parametrize("index,kind", [(1, 8), (3, 1)])
def test_malformed_3a_sections(index, kind):
    data = sample()
    phase = bytearray(data["phase"])
    headers = struct.unpack_from("<I", phase, 32)[0]
    struct.pack_into("<I", phase, headers + index * 40 + 4, kind)
    data["phase"] = bytes(phase)
    with pytest.raises(ValueError, match="3A section"):
        ownership.derive(**data)


def test_record_points_to_scope_and_limitations():
    observed = ownership.derive(**sample())
    assert observed["evidence_and_limits"] == "docs/phase3b-plan.md#stage-2-static-ownership"


def test_indirect_target_remains_unknown():
    data = sample(code=words(0x0060f809, 0, 0x03e00008, 0, RET, 0x24020001))
    data["phase"] = elf(words(0x0c000004, 0) + LEFT + words(0x0060f809, 0) + BODY[8:] + RIGHT,
                        [("", 0, 0, 3, 1), ("L00100010", 16, 0, 0, 1), ("L00100020", 32, 0, 0, 1)],
                        [(".rel.part.text", 9, 64, words(0, 0x104), 3, 1, 4, 8)], phase=True)
    assert ownership.derive(**data)["control"][0] == ["0x100010", "jalr r3", None, "0x100014"]


def test_relocation_on_non_gp_instruction():
    with pytest.raises(ValueError, match="relocation"):
        ownership.derive(**sample(rel=words(0, 0x104, 40, 0x107)))


def test_boolean_not_numeric():
    with pytest.raises(ValueError, match="gp0"):
        ownership.compare_record('{"gp0": false}', {"gp0": 0})
