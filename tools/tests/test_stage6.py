"""Synthetic tests for one original text provider and its preserved import."""
import io
import struct
from pathlib import Path

import pytest
from elftools.elf.elffile import ELFFile

from kl2lib import mixed, stage6
from test_mixed import ASM, LAYOUT, MAP, PROVIDER, REC, ROW
from test_ownership import elf, words

IMPORT = ("item", 0, 8, 16, 0)
DEST = {"name": "item", "size": 8, "address": "0x100040", "section": ".data", "index": 1}
CODE = words(0x3c020000, 0x8c420004)
REL = words(0, 0x105, 4, 0x106)


def resolve(body=CODE, rel=REL, symbol=IMPORT, extra=(), address=0x107ffc, size=8, link=3, info=1):
    obj = elf(body, [symbol, *extra], [(".rel.text", 9, 0, rel, link, info, 4, 8)])
    return stage6.relocate(ELFFile(io.BytesIO(obj)), dict(DEST, address=hex(address), size=size))


def test_carry_and_sign():
    body, rows = resolve()
    assert body == words(0x3c020011, 0x8c428000)
    assert rows[0]["addend"] == "0x4"
    body, rows = resolve(words(0x3c020001, 0x8c42fffc), size=0x10000,
                         symbol=("item", 0, 0x10000, 16, 0), address=0x110000)
    assert body == words(0x3c020012, 0x8c42fffc)
    assert rows[0]["addend"] == "0xfffc"


def test_two_pending_highs_share_the_next_low():
    body, rows = resolve(words(0x3c020000, 0x3c030000, 0x8c420004),
                         words(4, 0x105, 0, 0x105, 8, 0x106))
    assert body == words(0x3c020011, 0x3c030011, 0x8c428000)
    assert [r["offsets"] for r in rows] == [["0x4", "0x8"], ["0x0", "0x8"]]


@pytest.mark.parametrize("changes", [
    dict(body=words(0x3c020000, 0x8c420008)), dict(body=words(0x3c020000, 0x8c42ffff)),
    dict(body=words(0x24020000, 0x8c420004)), dict(body=words(0x3c020000, 0x34420004)),
    dict(rel=REL[:8]), dict(rel=REL[8:]), dict(rel=REL[8:]+REL[:8]), dict(rel=REL+REL),
    dict(rel=words(0, 0x105, 4, 0x206)), dict(rel=words(0, 0x105, 4, 0x206), extra=[IMPORT]),
    dict(rel=words(0, 0x105, 4, 0x206), extra=[("other", 0, 8, 16, 0)]),
    dict(rel=words(8, 0x105, 4, 0x106)), dict(rel=words(1, 0x105, 4, 0x106)),
    dict(rel=words(0, 0x105, 0, 0x106)), dict(rel=REL+b'\0'), dict(rel=b''),
    dict(symbol=("item", 0, 8, 16, 0xfff1)), dict(symbol=("alias", 0, 8, 16, 0)),
    dict(symbol=("item", 0, 8, 32, 0)), dict(symbol=("item", 0, 4, 16, 0)),
    dict(link=1), dict(info=2), dict(address=0xfffffffc)
])
def test_bad_rel(changes):
    with pytest.raises(ValueError):
        resolve(**changes)


def test_retained_tail_without_label():
    source = ASM.replace("L00100028:", "    nop\nL0010002C:").replace("L00100028", "L0010002C")
    tail = dict(REC, preserved=DEST, neighbors=[REC["neighbors"][0], ["after", "0x10002c", "0x100034"]])
    assert '.section .post,"ax"\n    nop\nL0010002C:' in mixed.cut(source, tail)
    with pytest.raises(ValueError):
        mixed.cut(source.replace("    nop\nL0010002C:", "    break\nL0010002C:"), tail)


@pytest.mark.parametrize("body,tail", [(b"\1\0\0\0", bytes(4)), (bytes(4), b"\1\0\0\0"),
                                        (bytes(4), b""), (b"", bytes(4))])
def test_padding_is_storage(body, tail):
    with pytest.raises(ValueError):
        stage6.padding(0x100130, bytes(12)+body+bytes(20), tail, [(0, 12), (16, 20)])


def test_distinct_padding_owners():
    assert stage6.padding(0x100130, bytes(36), bytes(4), [(0, 12), (16, 20)]) == [
        ["compiled", "0x10013c", "0x100140", 0], ["preserved", "0x100154", "0x100158", 0]]


@pytest.mark.parametrize("fault", ["valid", "absent", "duplicate", "alias", "assembly", "shift", "discard", "fill"])
def test_preserved_map(fault):
    data = " .part.data 0x100040 0x8 retained.o\n"
    label = "                0x00100040 item\n"
    text = MAP.replace("../control/data.o", "retained.o")
    text = text.replace(" .text 0x0 0x0 retained.o\n .data 0x0 0x0 retained.o\n"
                        " .bss 0x0 0x0 retained.o\n .pdr 0x0 0x0 retained.o\n", "", 1)
    rec = dict(REC, preserved=DEST)
    if fault == "valid":
        mixed.check_map(text.replace(data, data+label), PROVIDER, LAYOUT, rec)
        return
    bad = {"absent": data, "duplicate": data+label*2, "alias": data+label.replace("item", "other"),
           "assembly": data+label+ROW, "shift": data+label.replace("40", "44"),
           "discard": data.replace("retained.o", str(PROVIDER))+label, "fill": "** fill 0x100040 0x8\n"+label}
    with pytest.raises(ValueError):
        mixed.check_map(text.replace(data, bad[fault]), PROVIDER, LAYOUT, rec)


@pytest.mark.parametrize("fault", ["valid", "absolute", "wrong-section", "wrong-offset", "weak", "duplicate",
                                   "wrong-bytes", "alias", "wrong-size"])
def test_preserved_object(fault):
    sym = ("item", 0, 8, 17, 4)
    rows = {"absolute": [("item", 0x100040, 8, 17, 0xfff1)], "wrong-section": [("item", 0, 8, 17, 1)],
            "wrong-offset": [("item", 4, 8, 17, 4)], "duplicate": [sym, sym],
            "weak": [("item", 0, 8, 33, 4)], "alias": [("other", 0, 8, 17, 4)],
            "wrong-size": [("item", 0, 4, 17, 4)]}.get(fault, [sym])
    payload = bytes(8) if fault != "wrong-bytes" else words(1, 0)
    raw = elf(bytes(4), rows, [(".part.data", 1, 3, payload, 0, 0, 1, 0)])
    args = ELFFile(io.BytesIO(raw)), DEST, LAYOUT[1], bytes(8)
    if fault == "valid":
        stage6.definition(*args)
    else:
        with pytest.raises(ValueError):
            stage6.definition(*args)


def test_stage6_omission_uses_actual_cut():
    import stage4
    rec = dict(REC, preserved=DEST, incoming=[["0x100030", "0x100010", 1]])
    msg = ("ld: error: size .text\nld: error: undefined symbol 'one' referenced in expression\n"
           "ld: error: address one\nld: error: undefined symbol 'two' referenced in expression\n"
           "ld: error: address two\nretained.o(.post+0x8): error: undefined reference to 'one'\n")
    stage4.omission(msg, Path("ld"), rec)
    with pytest.raises(ValueError):
        stage4.omission(msg.replace("0x8", "0x4"), Path("ld"), rec)


@pytest.mark.parametrize("wrong", [False, True])
def test_exact_mutation(wrong):
    from stage6_run import delta
    if wrong:
        with pytest.raises(ValueError):
            delta(b"abc", b"xdc", (1, 98, 100))
    else:
        delta(b"abc", b"adc", (1, 98, 100))


def test_label_cannot_escape_split():
    with pytest.raises(ValueError):
        stage6.data_source('.incbin "data.bin"\n', dict(DEST, name="x\n.space 4", offset=0))


def gp_word(word=0x8f820000, address=0x3fa804, kind=7, size=4, bind=16):
    fixture = elf(words(word), [("rand", 0, size, bind, 0)],
                  [(".rel.text", 9, 0, words(0, 0x100+kind), 3, 1, 4, 8)])
    item = dict(DEST, name="rand", address=hex(address), section=".sdata", size=size)
    return stage6.relocate(ELFFile(io.BytesIO(fixture)), item)


def test_signed_gp_and_external_addend():
    assert gp_word()[0] == words(0x8f82c794)
    assert gp_word(0xaf840004, address=0x3fa800, size=8)[0] == words(0xaf84c794)
    assert gp_word(address=0x3f6070)[0] == words(0x8f828000)
    assert gp_word(address=0x40606c)[0] == words(0x8f827ffc)


@pytest.mark.parametrize("changes", [dict(address=0x3f606c), dict(address=0x406070),
                                    dict(address=0x3fa805), dict(word=0x8f82fffc),
                                    dict(word=0x8f820004), dict(word=0x8c820000),
                                    dict(word=0x27820000), dict(kind=5), dict(bind=0)])
def test_bad_gp(changes):
    with pytest.raises(ValueError):
        gp_word(**changes)


def test_global_gp_does_not_consume_local_gp0():
    assert stage6.gp_field(0x3fa804, 0, 0x1234, local=False) == 0xc794
    assert stage6.gp_field(0x3fa800, 0xfffc, 8, local=True) == 0xc794


def test_early_return_needs_a_branch_to_the_next_instruction():
    from kl2lib import ownership
    code = words(0x0c040002, 0, 0x10800003, 0, 0x03e00008, 0, 0x03e00008, 0)
    args = 0x100000, {0x100008: (8, 0x100020)}, 0x100020
    assert ownership.scan(code, *args, early_return=True)[2] == {0x100008, 0x100018}
    with pytest.raises(ValueError):
        ownership.scan(code[:8]+bytes(4)+code[12:], *args, early_return=True)


@pytest.mark.parametrize("fault", ["valid", "wrong", "missing", "shifted", "index"])
def test_split_gp(fault):
    from kl2lib import ownership
    rel = {"missing": b"", "index": words(0, 0x207)}.get(fault, words(0, 0x107))
    name = "other" if fault == "wrong" else "base_sdata"
    phase = elf(words(0x8f820588 if fault == "shifted" else 0x8f820584), [(name, 0, 0, 16, 0)],
                [(".rel.part.text", 9, 0, rel, 3, 1, 4, 8)], phase=True)
    retail = words(0x8f82c794)
    args = phase, retail, 0x100000, 0x100000, retail, {}, set(), {}
    if fault == "valid":
        assert ownership.phase_edges(*args, gp_sites={0: 0x584}) == []
    else:
        with pytest.raises(ValueError):
            ownership.phase_edges(*args, gp_sites={0: 0x584})


def test_private_report_rejects_non_files_and_wrong_size(tmp_path):
    report = tmp_path / "report"
    report.write_bytes(b"short")
    link = tmp_path / "link"
    target = tmp_path / "right-size"
    target.write_bytes(bytes(784521))
    stage6.report_path(target)
    link.symlink_to(target)
    for path in (report, link, tmp_path):
        with pytest.raises(ValueError):
            stage6.report_path(path)


RAND = dict(name="ht_g_rand", section=".sdata", index=1, size=4, offset=4, address="0x3fa804")
SMALL = 0x10000003


@pytest.mark.parametrize("fault", ["valid", "aligned16", "nobits", "larger", "local", "absolute", "alias",
                                   "common", "duplicate", "zerofill", "shift"])
def test_whole_data_object(fault):
    name = "other" if fault == "alias" else RAND["name"]
    bind = 1 if fault == "local" else 17
    sh = {"absolute": 0xfff1, "common": 0xfff2}.get(fault, 4)
    extra = [(".sdata", 8 if fault == "nobits" else 1, SMALL, bytes(8 if fault == "larger" else 4),
              0, 0, 16 if fault == "aligned16" else 4, 0)]
    if fault == "zerofill":
        extra.append((".sbss", 8, SMALL, bytes(4), 0, 0, 4, 0))
    syms = [(name, 4 if fault == "shift" else 0, 4, bind, sh)] * (2 if fault == "duplicate" else 1)
    obj = ELFFile(io.BytesIO(elf(b"", syms, extra)))
    if fault == "valid":
        assert stage6.word(obj, RAND) == bytes(4)
    else:
        with pytest.raises(ValueError):
            stage6.word(obj, RAND)


@pytest.mark.parametrize("fault", ["valid", "unreferenced", "misaligned", "same-zero", "extra", "wrong-op"])
def test_data_requires_four_distinct_references(fault):
    code = bytearray(0x227ec)
    if fault != "unreferenced":
        for site, w in zip([0x227bc, 0x227c4, 0x227c8, 0x227e8],
                           [0xaf84c794, 0xaf82c794, 0x8f82c794, 0xaf82c794]):
            struct.pack_into("<I", code, site, w)
    if fault in ("extra", "wrong-op"):
        struct.pack_into("<I", code, 4 if fault == "extra" else 0x227c8, 0xaf84c794)
    addr = 0x3fa804 + {"misaligned": 1, "same-zero": 4}.get(fault, 0)
    if fault == "valid":
        assert len(stage6.word_sites(code, addr)) == 4
    else:
        with pytest.raises(ValueError):
            stage6.word_sites(code, addr)


@pytest.mark.parametrize("fault", ["valid", "repeat", "short", "offset", "reserve", "prefix"])
def test_retained_blocks(fault):
    from kl2lib import rebuild
    sec = rebuild.Section(".lit4", 1, SMALL, 0x3f6100, 0, 12, 0, 0, 4, 0)
    literal = 0x40490fd8
    original = words(literal, 0, literal)
    part = {"repeat": words(literal, literal, 0), "short": original[:8]}.get(fault, original)
    before = bytes(8) if fault in ("prefix", "offset") else bytes(4)
    after = b"" if fault == "offset" else bytes(4)
    block = elf(b"", [], [(".part.lit4", 1, SMALL, part, 0, 0, 1, 0),
                          (".spre", 1, SMALL, before, 0, 0, 1, 0),
                          (".spost", 1, SMALL, after, 0, 0, 1, 0),
                          (".part.sbss", 1 if fault == "reserve" else 8, SMALL, bytes(4), 0, 0, 1, 0)])
    obj = ELFFile(io.BytesIO(block))

    def check():
        stage6.block(obj, ".part.lit4", sec.flags, 12, original)
        stage6.block(obj, ".part.sbss", SMALL, 4, None)
        stage6.block(obj, ".spre", SMALL, 4, bytes(4))
        stage6.block(obj, ".spost", SMALL, 4, bytes(4))

    if fault == "valid":
        check()
    else:
        with pytest.raises(ValueError):
            check()


@pytest.mark.parametrize("owner", ["compiled", "preserved"])
def test_identical_padding_cannot_change_owner(owner):
    import json
    from kl2lib.ownership import compare_record
    pads = stage6.padding(0x100130, bytes(36), bytes(4), [(0, 12), (16, 20)])
    proposal = [[owner, *row[1:]] for row in pads]
    with pytest.raises(ValueError, match="padding differs"):
        compare_record(json.dumps({"padding": proposal}), {"padding": pads})


@pytest.mark.parametrize("misplaced", [False, True])
def test_data_label_belongs_to_input_row(misplaced):
    from kl2lib import rebuild
    layout = [LAYOUT[0], rebuild.Section(".sdata", 1, SMALL, 0x3fa800, 120, 12, 0, 0, 128, 0)]
    record = dict(REC, expected_functions=[], symbols=[], va=["0x3fa804", "0x3fa808"],
                  owned=dict(RAND, input_section=1), sections=[None, [1, ".sdata", "SHT_PROGBITS", SMALL, 4]])
    head = MAP.split(" .text 0x0 0x0 ../control/data.o")[0]
    label = "                0x003fa804 ht_g_rand\n"
    output = ".sdata 0x003fa800 0xc\n"
    text = (head + "Memory map\n.text 0x00100000 0x30\n .text 0x00100000 0x0 /checker/drawof.o\n"
            " .part.text 0x00100000 0x30 retained.o\n                0x00100008 L00100008\n" + output +
            " .spre 0x003fa800 0x4 retained.o\n .sdata 0x003fa804 0x4 /checker/drawof.o\n" + label +
            " .spost 0x003fa808 0x4 retained.o\n.note" + MAP.split(".note")[1])
    if misplaced:
        with pytest.raises(ValueError, match="map data provider"):
            mixed.check_map(text.replace(label, "").replace(output, output+label), PROVIDER, layout, record)
    else:
        mixed.check_map(text, PROVIDER, layout, record)


def test_private_linker_authenticated_before_inventory(tmp_path):
    from stage6_run import link_inputs
    bad = tmp_path / "bad"
    bad.write_bytes(b"not a qualified linker")
    bad.chmod(0o700)
    with pytest.raises(OSError, match="SHA-256"):
        link_inputs([tmp_path / "absent"], bad)
    with pytest.raises(FileNotFoundError, match="regular"):
        link_inputs([], tmp_path)


@pytest.mark.parametrize("lui,lw", [(0x3c020000, 0x8c420001), (0x3c020000, 0x8c620004),
                                    (0x3c000000, 0x8c020004)])
def test_signed_low_requires_aligned_word_and_live_base(lui, lw):
    with pytest.raises(ValueError):
        resolve(words(lui, lw))


def test_stale_report_is_well_formed_and_same_size():
    from stage4 import stale_report
    original = b'[{"status":"EXACT"}]\n'
    assert stale_report(original, True) == b'[{"status":"EXACT"}] '
    assert stale_report(original, False) == original + b"\n"
