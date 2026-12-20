"""The paired experiment is opt-in. These checks need only the two public records."""
import json
from pathlib import Path

import pytest

import stage7
from kl2lib import rebuild
from test_mixed import ASM, REC


def records():
    tools = Path(__file__).resolve().parents[1]
    return [json.loads((tools / name).read_bytes()) for name in ("ht_bcommon.json", "ht_gblpara.json")]


def test_pair_matches_import_to_other_object():
    code, data = records()
    assert stage7.dependency(code, data) == [0x1227bc, 0x1227c4, 0x1227c8, 0x1227e8]


@pytest.mark.parametrize("fault", [
    "va", "file", "padding", "gp", "name", "size", "alignment", "alias", "wrong-owner", "absolute",
    "missing", "duplicate", "site", "type", "addend", "symbol", "target", "stale", "other-consumer",
])
def test_contradictory_records(fault):
    code, data = records()
    item = data["owned"]
    rel = code["outgoing_relocations"]
    if fault in ("va", "file"):
        data[fault] = code[fault]
    elif fault == "padding":
        code["padding"][0][0] = "compiled"
    elif fault == "gp":
        data["gp"] = "0x20e070"
    elif fault in ("name", "size", "alignment"):
        item[fault] = {"name": "other", "size": 8, "alignment": 8}[fault]
    elif fault == "alias":
        data["symbols"].append(data["symbols"][9].copy())
    elif fault == "wrong-owner":
        code["symbols"][9][4] = 1
    elif fault == "absolute":
        data["symbols"][9][4] = "SHN_ABS"
    elif fault == "missing":
        rel.pop()
    elif fault == "duplicate":
        rel[1] = rel[0]
    elif fault == "site":
        rel[0]["offset"] = "0x10"
    elif fault == "stale":
        data["phase3a_sha256"] = "0"*64
    elif fault == "other-consumer":
        data["incoming"].append(["0x122800", "0x3fa804", 9, "0x22800", "0x0"])
    else:
        rel[0][fault] = {"type": "R_MIPS_26", "addend": "0x4", "symbol": 8, "target": "0x3fa808"}[fault]
    with pytest.raises(ValueError):
        stage7.dependency(code, data)


def test_combined_cut_keeps_padding_and_leaves_no_assembly_provider(tmp_path):
    source = ASM.replace("L00100028:", "    nop\nL0010002C:").replace("L00100028", "L0010002C")
    source = source.replace("    jr $31", "    sw $2,%gp_rel(base_sdata+0x584)($28)")
    source = source.replace("    nop\nL00100020:", "    sw $2,%gp_rel(base_sdata+0x584)($28)\nL00100020:")
    source = source.replace("    addiu $2,$0,1", "    lw $2,%gp_rel(base_sdata+0x584)($28)")
    (tmp_path / "text.s").write_text(source)
    (tmp_path / "data.s").write_text('.section .part.vutext,"0x6",@progbits\n'
                                     '.section .part.sdata,"0x10000003",@progbits\n.incbin "sdata.bin"\n')
    result = stage7.assembly(tmp_path, dict(REC, preserved={}))
    assert "jal one" in result and '.section .post,"ax"\n    nop\nL0010002C:' in result
    assert "ht_g_rand" not in result and "gp_rel" not in result
    assert result.endswith('.section .spre,"0x10000003",@progbits\n.incbin "../split/sdata.bin",0,1412\n'
                           '.section .spost,"0x10000003",@progbits\n.incbin "../split/sdata.bin",1416\n')
    (tmp_path / "text.s").write_text(source.replace("    bne", "    ht_g_rand: bne"))
    with pytest.raises(ValueError):
        stage7.assembly(tmp_path, dict(REC, preserved={}))


def test_script_has_two_exact_selectors_and_no_absolute_substitute():
    layout = [rebuild.Section(".text", 1, 6, 0x100000, 4096, 0x22df14, 0, 0, 64, 0),
              rebuild.Section(".sdata", 1, 0x10000003, 0x3fa280, 0x2fb280, 0x1f08, 0, 0, 128, 0)]
    text = stage7.script(layout, *records())
    assert 'ht_gblpara.o"(.text) retained.o(.pre)' in text
    assert 'ht_bcommon.o"(.text) retained.o(.post)' in text
    assert 'ht_gblpara.o"(.sdata) retained.o(.spost)' in text
    assert "ASSERT(ht_g_rand == 0x3fa804" in text
    assert "ht_g_rand = " not in text and ".part.sdata" not in text


@pytest.mark.parametrize("bad", ["report", "linker", "out"])
def test_ambiguous_paths_stop_before_creating_a_run(tmp_path, bad):
    paths = {name: tmp_path / name for name in ("out", "linker", "report")}
    paths[bad] = tmp_path / (bad + "\n")
    with pytest.raises(ValueError, match="invalid experiment path"):
        stage7.attempt(**paths)
    assert not list(tmp_path.iterdir())


def test_reject_same_size_stale_report_before_reading_providers(tmp_path):
    report = tmp_path / "report"
    report.write_bytes(b"[]" + b" " * 784519)
    with pytest.raises(ValueError, match="SHA-256 mismatch"):
        stage7.attempt(tmp_path / "out", tmp_path / "unused", report)
    assert not (tmp_path / "out").exists()


@pytest.mark.parametrize("key", ["va", "file"])
def test_reject_reversed_code_cut(key):
    code, data = records()
    code[key].reverse()
    with pytest.raises(ValueError):
        stage7.dependency(code, data)


def test_only_one_provenance_per_local_marker():
    from test_mixed import BODY, LABELS, OTHER, SYMS, TEXT
    from test_ownership import elf
    from kl2lib import mixed

    code, data = records()
    names = ("gcc2_compiled.", "__gnu_compiled_c")
    record = dict(REC, symbols=REC["symbols"] + code["symbols"][6:8])
    markers = [(n, a, 0, 0, 1) for a in (0x100010, 0x100000) for n in names]

    def check(rows):
        raw = elf(TEXT, OTHER[:1] + rows + OTHER[1:] + SYMS, executable=True)
        mixed.check_provider(raw, TEXT, BODY, record, LABELS, second=data)

    check(markers)
    for bad in (markers[:-1], markers + markers[:1], markers[:2]*2, markers[1:] + [(names[0], 0x100010, 0, 0, 2)]):
        with pytest.raises(ValueError):
            check(bad)


def test_join_requires_exact_four_call_sites_even_if_both_records_shift():
    code, data = records()
    code["outgoing_relocations"][0]["offset"] = "0x8"
    data["incoming"][0][0] = "0x1227b8"
    data["incoming"][0][3] = "0x227b8"
    with pytest.raises(ValueError):
        stage7.dependency(code, data)


@pytest.mark.parametrize("fault", ["missing", "reordered", "duplicate", "wrong-name", "changed"])
def test_pair_receipt_rechecks_order_and_paths(tmp_path, fault):
    from kl2lib import mixed

    saved = {p: mixed.create(p, p.name.encode()) for p in (tmp_path / "code", tmp_path / "data")}
    path = tmp_path / "before.sha256"
    raw = mixed.manifest(saved).encode()
    path.write_bytes(raw)
    stage7.receipt(path, saved)
    a, b = raw.splitlines(True)
    path.write_bytes({"missing": a, "reordered": b+a, "duplicate": a+b+b, "wrong-name": a+b.replace(b"data", b"code"),
                      "changed": b"f"*64 + raw[64:]}[fault])
    with pytest.raises(ValueError):
        stage7.receipt(path, saved)


@pytest.mark.parametrize("fault", ["missing", "late", "interrupt", "same-bytes", "extra", "clean"])
def test_pair_completion(tmp_path, monkeypatch, fault):
    import stage7_run
    from kl2lib import mixed

    target = tmp_path / "mixed.elf"
    evidence = {target: mixed.create(target, b"load+metadata")}
    create = mixed.create

    def change(path, content):
        stamp = create(path, content)
        if fault == "interrupt":
            raise KeyboardInterrupt
        if fault == "missing":
            target.unlink()
        if fault == "late":
            target.write_bytes(b"load+tampered")
        if fault == "same-bytes":
            target.unlink()
            target.write_bytes(b"load+metadata")
        if fault == "extra":
            (tmp_path / "undeclared").write_bytes(b"extra")
        return stamp

    monkeypatch.setattr(mixed, "create", change)
    result = tmp_path / "complete.sha256"
    if fault == "clean":
        stage7_run.publish(tmp_path, evidence)
        assert result.read_text() == mixed.manifest(evidence)
    else:
        with pytest.raises(KeyboardInterrupt if fault == "interrupt" else ValueError):
            stage7_run.publish(tmp_path, evidence)
        assert not result.exists()


def test_omission_checks_all_four_sites():
    import stage7_run

    rows = stage7_run.data_errors(Path("/gold"))
    assert len(rows) == 15
    for off in ("0xc", "0x14", "0x18", "0x38"):
        assert sum(f"(.text+{off}): error: undefined reference to 'ht_g_rand'" in r for r in rows) == 1


def test_recheck_archived_inputs_before_completion(tmp_path, monkeypatch):
    import stage7_run
    from kl2lib import mixed, toolchain

    (tmp_path / "src").mkdir()
    files = [tmp_path / name for name in ("src/u.c", "tools/kl2.py", "tools/kl2lib/toolchain.py",
             "tools/kl2lib/binary.py", "tools/kl2lib/compare.py", "tools/kl2lib/progress.py",
             "tools/matched.tsv", "tools/symbol_addrs_all.txt", "compiler/cc")]
    for p in files:
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(b"initial")
    monkeypatch.setattr(toolchain, "compiler_dir", lambda: tmp_path / "compiler")
    monkeypatch.setattr(stage7_run, "ROOT", tmp_path)
    for c in stage7.CASES:
        obj = tmp_path / c.name / "clean" / c.obj.name
        obj.parent.mkdir(parents=True)
        for suffix in (".i", ".s"):
            obj.with_suffix(suffix).write_bytes(b"checked")
        receipt = tmp_path / (c.name + ".sha256")
        receipt.write_text(mixed.checker_inputs(tmp_path, obj))
        monkeypatch.setattr(c, "checker", mixed.digest(receipt))
    stage7_run.check_sources(tmp_path)
    files[0].write_bytes(b"changed")
    with pytest.raises(ValueError, match="changed checker inputs"):
        stage7_run.check_sources(tmp_path)
