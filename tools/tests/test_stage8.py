"""Stage 8 preflight with synthetic ELF inputs. No checker cache or game required."""
import hashlib
import json

import pytest

import stage8
from kl2lib import mixed, ownership, progress, stage6
from test_mixed import stage3
from test_ownership import BODY, FUNCS, LEFT, RIGHT, SOURCE, elf, sample, words


def provider(*, code=BODY, debug=b"old!", flags=0, funcs=FUNCS, rel=0x104, seed=0):
    return elf(code, funcs, [
        (".mdebug", 0x70000005, flags, debug, 0, 0, 4, 1),
        (".rel.text", 9, 0, words(0, rel), 3, 1, 4, 8),
        (".sdata", 1, 3, words(seed), 0, 0, 4, 0),
    ])


def test_only_debug_bytes_can_differ():
    assert stage8.debug_only(provider(), provider(debug=b"new!"))
    assert not stage8.debug_only(provider(), provider())
    assert not stage8.debug_only(provider(flags=2), provider(flags=2, debug=b"new!"))


@pytest.mark.parametrize("changed", [
    provider(code=BODY + words(0)),  # Historical prefix is intact but the TU grew.
    provider(code=words(0) + BODY[4:]), provider(rel=0x204), provider(seed=1),
    provider(funcs=[FUNCS[0], ("two", 16, 8, 0x12, 0xfff1)]),
    provider(funcs=[FUNCS[0], ("two", 8, 8, 0x12, 1)]),
    provider(debug=b"more debug"), provider() + b"trailer",
])
def test_debug_drift_cannot_hide_other_changes(changed):
    assert not stage8.debug_only(provider(), changed.replace(b"old!", b"new!"))


def test_missing_changed_or_redirected_input(tmp_path):
    path = tmp_path / "provider.o"
    pin = hashlib.sha256(provider()).hexdigest()
    with pytest.raises(ValueError, match="missing"):
        stage8.original(path, pin)
    path.write_bytes(provider(debug=b"new!"))
    with pytest.raises(ValueError, match="SHA-256"):
        stage8.original(path, pin)
    link = tmp_path / "alias"
    link.symlink_to(path)
    with pytest.raises(ValueError, match="redirected"):
        stage8.original(link, hashlib.sha256(provider(debug=b"new!")).hexdigest())


def test_stale_report_refused_before_provider_lookup(tmp_path):
    report = tmp_path / "check.json"
    report.write_bytes(b"[]")
    with pytest.raises(ValueError, match="SHA-256"):
        stage8.inspect(report, tmp_path, tmp_path / "text.o")


def test_growing_a_tu_cannot_reuse_a_valid_prefix():
    original = sample()
    record = ownership.derive(**original)
    current = sample(code=BODY + words(0x03e00008, 0), funcs=FUNCS + [("three", 24, 8, 0x12, 1)])
    current["ledger"].append(progress.Entry(0x100030, "three", SOURCE, 8))
    with pytest.raises(ValueError, match="incompatible bases"):
        stage8.rederive(ownership.derive, record, original["obj"], **current)


def debug_sample(body):
    return sample(extra=[(".mdebug", 0x70000005, 0, body, 0, 0, 4, 1)])


def test_rederived_record_rejects_an_incorrect_claim_even_after_debug_drift():
    old, current = debug_sample(b"old!"), debug_sample(b"new!")
    record = ownership.derive(**old)
    assert stage8.rederive(ownership.derive, record, old["obj"], **current) == ownership.derive(**current)
    record["incoming"] = []
    with pytest.raises(ValueError, match="incoming"):
        stage8.rederive(ownership.derive, record, old["obj"], **current)


def test_cli_reports_both_providers_before_exiting_on_a_block(stage3, tmp_path, monkeypatch, capsys):
    _, calls, _ = stage3
    tools, report, phase = tmp_path / "tools", tmp_path / "check.json", tmp_path / "text.o"
    samples = tmp_path / "samples"
    samples.mkdir()
    monkeypatch.setattr(stage8, "ROOT", tmp_path)
    monkeypatch.setattr(stage8, "RETAIL", tmp_path / "game/SLUS_201.51")

    # The two neighbours surround the valid TU in retail but are adjacent in their object.
    source = stage6.CASES["ht_bcommon"][0]
    before = progress.Entry(0x100008, "before", source, 8)
    after = progress.Entry(0x100028, "after", source, 8)
    data = debug_sample(b"old!")
    progress.write_ledger(tools / "matched.tsv", [before, *data["ledger"][1:3], after])
    bad = tmp_path / "ht_bcommon.o"
    funcs = [("before", 0, 8, 0x12, 1), ("after", 8, 8, 0x12, 1)]
    bad.write_bytes(provider(code=LEFT + RIGHT, funcs=funcs))
    for suffix in (".s", ".i"):
        bad.with_suffix(suffix).touch()
    old = samples / bad.name
    old.write_bytes(provider(code=LEFT, funcs=funcs[:1]))
    record = tools / "ht_bcommon.json"
    record.write_text(json.dumps(dict(source=source, object=bad.name, object_sha256=mixed.digest(old))))
    monkeypatch.setitem(stage6.CASES, "ht_bcommon", (source, mixed.digest(record), ""))

    good = tmp_path / "test.o"
    (samples / good.name).write_bytes(data["obj"])
    good.write_bytes(debug_sample(b"new!")["obj"])
    valid = tools / "drawof.json"
    valid.write_text(json.dumps(ownership.derive(**dict(data, image=stage8.RETAIL.read_bytes()))))
    monkeypatch.setattr(mixed, "RECORD", mixed.digest(valid))
    phase.write_bytes(data["phase"])
    monkeypatch.setattr(stage8, "PHASE", mixed.digest(phase))
    functions = [dict(symbol=e.symbol, address=hex(e.address), size=8, status="EXACT", inline_asm=False)
                 for e in (before, after)]
    rows = json.loads(report.read_text())
    rows.append(dict(source=source, object=str(bad), functions=functions))
    report.write_text(json.dumps(rows))
    monkeypatch.setattr(stage8, "CHECK", mixed.digest(report))
    pins = {}
    for name, obj in (("ht_bcommon", bad), ("drawof", good)):
        receipt = mixed.checker_inputs(tmp_path, obj).encode()
        pins[name] = mixed.digest(obj), hashlib.sha256(receipt).hexdigest()
    monkeypatch.setattr(stage8, "PINS", pins)

    with pytest.raises(SystemExit, match="Stage 8 blocked before mixed link"):
        stage8.main(["--check", str(report), "--samples", str(samples), "--phase", str(phase)])
    results = json.loads(capsys.readouterr().out)
    assert results["ht_bcommon"]["blocked"] == "incompatible bases: before=0x100008, after=0x100020"
    assert "record" not in results["ht_bcommon"]
    assert results["drawof"]["debug_only"] and "blocked" not in results["drawof"]
    assert results["drawof"]["record"]["va"] == ["0x100010", "0x100028"]
    assert not calls
