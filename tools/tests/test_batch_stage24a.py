"""Synthetic placement and relocation evidence for the experimental reader."""
from dataclasses import replace

import pytest

from kl2lib import batch, batch_validate, binary
from test_batch import BASE, BSS, TEXT
from test_batch_data import fixture
from test_batch_stage10b_data import common
from test_ownership import RET, words


def test_explicit_bss_after_retained_prefix(tmp_path):
    with pytest.raises(ValueError, match="COMMON pool starts"):
        common(tmp_path, address=BSS.addr+8)
    unit = fixture(tmp_path, ".bss", 8, 3, 0x400008, bytes(8),
                   words(0x3c020000, 0x24420000, RET, 0), words(0x3c020040, 0x24420008, RET, 0),
                   (0, 0x505, 4, 0x506), symbols=[("cell", 0, 8, 17, 4)], align=8)
    layout = [TEXT, BSS._replace(name=".bss", flags=3)]
    _, pieces, definitions = batch.plan([unit], layout)
    assert unit.relocations == ((BASE, 5, "cell", 0x400008), (BASE+4, 6, "cell", 0x400008))
    assert unit.data == (batch.Piece(".bss", 0x400008, 8, unit.obj, ".bss"),)
    assert f'"{unit.obj}"(.bss)' in batch.script(layout, pieces, definitions)
    with pytest.raises(ValueError, match="overlapping"):
        batch.partition(layout, unit.data * 2)


VU = TEXT._replace(name=".vutext", addr=0x320000, size=0x120)
META = TEXT._replace(name=".reginfo", kind=0x70000006, flags=0, addr=0x320120, size=24)
END = batch.Symbol("limit", 0x320128, 0, ".reginfo", batch.RETAINED, "STT_OBJECT", False)
START = batch.Symbol("micro", 0x320010, 0, ".vutext", batch.RETAINED, "STT_OBJECT", False)
BODY = words(0x3c020032, 0x24420128, 0x3c050032, 0x24a50010, 0x451023, 0x21102, 0x3c033000,
             0x431025, 0x2103c, 0x2103e, 0x5283c, 0x451025, 0xfc820000, 0xac800008, 0x3c051100,
             0xac85000c, 0x24830010, 0x3c021000, 0xfc820010, 0x3c021500, 0xac620008, 0xac65000c,
             RET, 0x24820020)
FUNC = batch.Symbol("packet", BASE, 96, ".text", "/unit.o", "STT_FUNC", False)
PAIR = ((BASE, 5, "limit", 0x320128), (BASE+4, 6, "limit", 0x320128),
        (BASE+8, 5, "micro", 0x320010), (BASE+12, 6, "micro", 0x320010))
UNIT = batch.Unit("unit.c", "/unit.o", "sha", ".text", BASE, 96, 0, 0, (FUNC,), (START, END), PAIR)


def test_dma_endpoint_is_an_absolute_value_without_metadata_storage():
    layout = [TEXT._replace(size=96), VU]
    _, pieces, definitions = batch.plan([UNIT], layout)
    assert not any(p.section == ".reginfo" for p in pieces)
    assert ".equ limit,0x320128" in batch.assembly("", layout, pieces, definitions, {})
    batch_validate.vu_limits([UNIT], definitions, [*layout, META], BODY)


@pytest.mark.parametrize("change", [
    dict(relocations=PAIR[1:]), dict(relocations=PAIR[:-1]), dict(relocations=PAIR + (PAIR[1],)),
    dict(relocations=PAIR + ((BASE+16, 2, "limit", 0x320128),)),
    dict(relocations=PAIR[:2] + ((BASE+8, 5, "micro", 0x320014), PAIR[-1])),
    dict(symbols=(replace(FUNC, size=92),)), dict(imports=(END,)),
    dict(imports=(START, replace(END, size=1))), dict(imports=(START, replace(END, address=0x320120))),
    dict(imports=(START, replace(END, kind="STT_FUNC"))),
])
def test_reject_ambiguous_dma_limit(change):
    with pytest.raises(ValueError):
        batch.plan([replace(UNIT, **change)], [TEXT._replace(size=96), VU])


@pytest.mark.parametrize("metadata,body", [
    ([], BODY), ([META, META], BODY), ([META._replace(flags=2)], BODY),
    ([META._replace(kind=1)], BODY), ([META._replace(addr=0x320118)], BODY),
    ([META], BODY[:16] + words(0x8c420000) + BODY[20:]), ([META], BODY[:-4]),
    ([META], BODY[:4] + words(0x24420124) + BODY[8:]), ([META], BODY[:-4] + words(0)),
])
def test_recheck_dma_consumer_and_metadata(metadata, body):
    with pytest.raises(ValueError):
        batch_validate.vu_limits([UNIT], [FUNC, START, END], [TEXT._replace(size=96), VU, *metadata], body)


def calls(body, *, entry=True, conflict=False, alias=False, saved=False, jump=0x0c040008, slot=0):
    # A second path can bypass the call and carry the upper to the same use.
    prefix = 0x10800003 if alias else 0
    upper, copy = (0x3c12003f, 0x0240802d) if saved else (0x3c02003f, 0x0040802d)
    code = words(upper, prefix, 0, jump, slot, copy, 0x8e030000, 0) + body
    symbols = [binary.Symbol("caller", BASE, True), binary.Symbol("inner", BASE+48, True)]
    if entry:
        symbols.append(binary.Symbol("callee", BASE+32, True))
    if conflict:
        symbols.append(binary.Symbol("alias", BASE+32, True))
    retail = binary.Retail([binary.Section(".text", BASE, len(code), code)], symbols)
    return code, retail


def live(code, retail):
    return (BASE, BASE+24, 0x3f0000, True) in batch.hilo(code, {0x3f0000}, retail=retail)


WRAPPER = words(0x27bdfff0, 0xffbf0000, 0x0c04000c, 0, 0x0080282d, 0x3c02003e, RET, 0)


def test_overwritten_return_register_is_not_the_pre_call_upper():
    code, retail = calls(WRAPPER)
    assert live(code, None)
    assert not live(code, retail)
    assert not live(*calls(words(0x27bdff50, 0x24020066, RET, 0)))
    assert live(*calls(WRAPPER, saved=True))
    assert live(*calls(WRAPPER, alias=True))
    # The call slot still sees the original value.
    code, retail = calls(WRAPPER, slot=0x8c430000)
    assert (BASE, BASE+16, 0x3f0000, False) in batch.hilo(code, {0x3f0000}, retail=retail)


@pytest.mark.parametrize("options", [
    dict(entry=False), dict(conflict=True), dict(jump=0x0320f809), dict(jump=0x0c040009),
    dict(jump=0x04110004), dict(jump=0x0c07ffff),
])
def test_unproven_call_preserves_candidate(options):
    assert live(*calls(WRAPPER, **options))


@pytest.mark.parametrize("offset,word", [
    (0, 0x0040202d), (4, 0xffa20000), (8, 0x0c040008), (12, 0x0040802d),
    (16, 0x0040282d), (20, 0x24420066), (20, 0x3c03003e), (20, RET), (20, 0x10400001),
])
def test_unknown_or_conditional_clobber_cannot_erase_a_pair(offset, word):
    assert live(*calls(WRAPPER[:offset] + words(word) + WRAPPER[offset+4:]))


def test_branch_into_call_slot_does_not_inherit_the_call():
    code, _ = calls(WRAPPER)
    code = code[:4] + words(0x10800002) + code[8:]
    _, retail = calls(WRAPPER)
    retail.section(".text").data = code
    assert live(code, retail)


def test_disagreeing_code_cannot_certify_a_call():
    code, retail = calls(WRAPPER)
    with pytest.raises(ValueError, match="HI/LO image"):
        live(code[:-4] + words(1), retail)


def test_dma_limit_needs_the_retained_start_symbol():
    with pytest.raises(ValueError):
        batch_validate.vu_limits([UNIT], [FUNC, END], [TEXT._replace(size=96), VU, META], BODY)


def test_standalone_particle_constructors_follow_the_shared_declarations():
    from pathlib import Path

    source = Path(__file__).resolve().parents[2] / "src/taka/tk_partman.cc"
    body = source.read_text()
    header = source.with_suffix(".h").read_text()
    for name in ("CPart", "CPartMan"):
        for prefix, end in [(f"struct {name} ", "};"), (f"{name}::{name}()", "}")]:
            start = header.index(prefix)
            assert header[start:header.index(end, start)+len(end)] in body
