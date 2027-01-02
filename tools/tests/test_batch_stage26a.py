"""Stage 26A candidate selection. A released TU still needs full provider proof."""
import hashlib
from dataclasses import replace
from pathlib import Path

import pytest

import stage10b
from kl2lib import batch, binary, hilo_proof, progress
from kl2lib.ownership import require
from test_batch_literals import COLOURS
from test_ownership import RET, elf, words

CONTAINER = "src/abe/ab_container.cc"
RELEASED = frozenset({
    "src/harada/hr_obcon4.c", "src/harada/hr_vpa.c", "src/hato/ht_bdraw.c",
    "src/hoshino/h_cdvd.c", "src/hoshino/h_str.c", "src/kazuya/bios.c",
    "src/kazuya/interfac.c", "src/kazuya/obj_klo.c", "src/kazuya/wm_job.c",
    "src/nakano/gimmick/hpobj.c", "src/nakano/mapview.c", "src/okanoyo/okzklo.c",
    "src/okanoyo/okzroute.c", "src/take/sfxbios.c",
})


def select(rows, core, pins, additions, reserved):
    require(set(reserved) == RELEASED and additions <= RELEASED | {CONTAINER},
            "unexpected Stage 26A candidates")
    return stage10b.select(rows, core, pins, additions, set(reserved) - RELEASED)


def cohort():
    rows = [dict(source=s, object="/" + str(Path(s).with_suffix(".o")))
            for s in ["src/core.c", CONTAINER, *sorted(RELEASED), "src/abe/ab_particle_model.cc"]]
    core = {"src/core.c": ("/src/core.o", "old")}
    pins = {Path(r["object"]): "old" for r in rows}
    return rows, core, pins


def test_release_is_scoped_to_stage26a():
    inputs = cohort()
    assert len(RELEASED) == 14
    for source in RELEASED:
        with pytest.raises(ValueError, match="reserved"):
            stage10b.select(*inputs, {source}, RELEASED)
        selected = select(*inputs, {CONTAINER, source}, RELEASED)
        assert [(r["source"], r["optional"]) for r in selected] == [
            ("src/core.c", False), (CONTAINER, True), (source, True)]


def test_no_extra_candidates_or_changed_core():
    rows, core, pins = cohort()
    partial = "src/abe/ab_particle_model.cc"
    with pytest.raises(ValueError):
        select(rows, core, pins, {partial}, RELEASED)
    with pytest.raises(ValueError):
        select(rows, core, pins, {CONTAINER}, RELEASED | {partial})
    pins[Path("/src/core.o")] = "changed"
    with pytest.raises(ValueError, match="unexpected core"):
        select(rows, core, pins, {CONTAINER}, RELEASED)


def light_proof(tmp_path, *, loop=COLOURS, alias=False, rel=True, directive="byte",
                prefix=b"", gap=b"", tail=b"", extra=()):
    channels = bytes([1, 2, 3, 0, 4, 0, 18, 0, 5, 6, 7, 0, 8, 9, 10, 0])
    data = words(1, 2, 3, 4, 5, 6) + channels
    listing = tmp_path / "lamp.s"
    listing.write_text(
        "\t.data\n\t.size\t lamp,40\nlamp:\n"
        + "".join(f"\t.word\t{i}\n" for i in range(1, 7))
        + "".join(f"\t{'.'+directive if i == 4 else '.byte'}\t{v}\n" for i, v in enumerate(channels))
        + "\t.text\n\t.ent\tuse\nuse:\n\tlui\t$2,%hi(lamp)\n\taddiu\t$21,$2,%lo(lamp)\n\t.end\tuse\n")
    body = tail + loop + words(RET, 0)
    code = prefix + words(0x3c020031) + gap + words(0x24558000) + body
    obj = tmp_path / "lamp.o"
    symbols = [("", 0, 0, 3, 4), ("lamp", 0, 40, 1, 4), ("use", 0, len(code), 18, 1)]
    parts = [(".data", 1, 3, data, 0, 0, 8, 0), (".reginfo", 0x70000006, 0, bytes(24), 0, 0, 4, 1),
             (".rel.text", 9, 0, words(len(prefix), 0x105, len(prefix)+4+len(gap), 0x106)
              if rel else words(0, 0x105), 3, 1, 4, 8)]
    obj.write_bytes(elf(prefix + words(0x3c020000) + gap + words(0x24550000) + body, symbols, parts))
    labels = [binary.Symbol("use", 0x100000, True), binary.Symbol("lamp", 0x308000, False, 40), *extra]
    if alias:
        labels.append(binary.Symbol("alias", 0x30801c, False, 4))
    retail = binary.Retail([binary.Section(".text", 0x100000, len(code), code),
                            binary.Section(".data", 0x308000, 40, data)], labels)
    fn = dict(symbol="use", address="0x100000", size=len(code), status="EXACT", inline_asm=False)
    row = dict(source="src/lamp.c", object=str(obj), asm=str(listing), functions=[fn])
    pins = {p: hashlib.sha256(p.read_bytes()).hexdigest() for p in (listing, obj)}
    ledger = [progress.Entry(0x100000, "use", row["source"], len(code))]
    return hilo_proof.Callers([row], pins, ledger, retail)


def test_second_light_row_needs_retained_storage_and_function_interior(tmp_path):
    proof = light_proof(tmp_path)
    func = batch.Symbol("draw", 0x120000, 8, ".text", "draw.o", "STT_FUNC", False)

    def accepted(symbol=func, data=(), code=()):
        return batch.retained_light_row(proof, 0x30801c, 0x120004, data, code, [symbol])

    assert accepted()
    assert not accepted(replace(func, address=0x120004))
    assert not accepted(replace(func, size=4))
    assert not accepted(data={0x308000})
    assert not accepted(code={0x100000})


@pytest.mark.parametrize("fault", [
    dict(alias=True), dict(rel=False), dict(directive="word"),
    dict(loop=COLOURS.replace(words(0x90420000), words(0x8c420000))),
    dict(loop=COLOURS.replace(words(0x2a820003), words(0x2a820001))),
])
def test_second_light_row_rejects_broken_evidence(tmp_path, fault):
    proof = light_proof(tmp_path, **fault)
    func = batch.Symbol("draw", 0x120000, 8, ".text", "draw.o", "STT_FUNC", False)
    assert not batch.retained_light_row(proof, 0x30801c, 0x120004, (), (), [func])


def test_indexed_getter_overwrites_v0_only_after_the_call_slot():
    base = 0x100000
    caller = words(0x3c020035, 0x0c040008, 0x8c4407d0, 0x0040982d, 0x82620008, RET, 0, 0)
    getter = words(0x3c020036, 0x24425ba0, 0x42080, 0x822021, RET, 0x8c820000)

    def pairs(body, extra=(), prefix=caller):
        code = prefix + body
        labels = [binary.Symbol("caller", base, True), binary.Symbol("get", base+32, True), *extra]
        retail = binary.Retail([binary.Section(".text", base, len(code), code)], labels)
        return list(batch.hilo(code, {0x3507d0}, retail=retail))

    load = (base, base+8, 0x3507d0, False)
    stale = (base, base+16, 0x350008, True)
    assert pairs(getter) == [load]
    assert stale in pairs(words(0x3c030036) + getter[4:])
    assert stale in pairs(getter[:-4] + words(0))
    assert stale in pairs(getter, [binary.Symbol("alias", base+32, True)])
    assert stale in pairs(getter, [binary.Symbol("slot", base+8, True)])
    # A copy saved in the slot still carries the upper after the call.
    assert stale in pairs(getter, prefix=caller[:8] + words(0x0040982d, 0) + caller[16:])
