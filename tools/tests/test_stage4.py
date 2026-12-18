"""Synthetic evidence faults. Real stage 4 is selected separately."""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

import pytest

import kl2build
from test_mixed import PROVIDER, stage3, tiny_link
import stage4
from kl2lib import mixed, rebuild


@pytest.mark.parametrize("name", ["mixed.map", "mixed.elf"])
def test_successful_process_cannot_reuse_old_link(tmp_path, name):
    (tmp_path / name).write_bytes(b"previous run")
    with pytest.raises(ValueError, match="pre-existing"):
        mixed.execute(tmp_path, "gold", [sys.executable, "-c", "pass"])


@pytest.mark.parametrize("name", ["check.json", "checker.sha256", "drawof.json"])
@pytest.mark.parametrize("fault", ["incomplete", "changed"])
def test_admission_documents(tmp_path, name, fault):
    path = tmp_path / name
    data = b"one\ntwo\n"
    expected = hashlib.sha256(data).hexdigest()
    path.write_bytes(data)
    assert mixed.pin(path, expected) == data
    path.write_bytes(data[:-4] if fault == "incomplete" else b"one\nold\n")
    with pytest.raises(ValueError, match="SHA-256"):
        mixed.pin(path, expected)


@pytest.mark.parametrize("fault", ["replace", "modify", "restore"])
def test_provider_changed_after_authentication(tmp_path, fault):
    obj = tmp_path / "drawof.o"
    obj.write_bytes(b"approved")
    stamp = mixed.snapshot([obj])
    if fault == "replace":
        other = tmp_path / "different.o"
        other.write_bytes(b"approved")
        other.replace(obj)
    else:
        obj.write_bytes(b"altered")
        if fault == "restore":
            obj.write_bytes(b"approved")
    with pytest.raises(ValueError, match="drawof.o"):
        mixed.recheck(stamp)


@pytest.mark.parametrize("fault", ["mixed.map", "mixed.elf", "interrupt", "ok"])
def test_only_publish_after_intact_validation(tmp_path, fault):
    work = tmp_path / "mixed"
    work.mkdir()
    for name in ("mixed.elf", "mixed.map", "commands.jsonl", "gold.log"):
        (work / name).write_bytes(b"current")
    result = tmp_path / "after.sha256"

    def validate():
        with mixed.products(work) as evidence:
            assert not result.exists()
            if fault == "interrupt":
                raise KeyboardInterrupt
            if fault != "ok":
                old = tmp_path / fault
                old.write_bytes(b"current")  # identical bytes, different execution
                old.replace(work / fault)
            (work / "edges.tsv").write_bytes(b"edges")
            evidence.update(mixed.snapshot([work / "edges.tsv"]))

    if fault == "ok":
        validate()
        assert len(result.read_text().splitlines()) == 5
    else:
        with pytest.raises(KeyboardInterrupt if fault == "interrupt" else ValueError):
            validate()
        assert not result.exists()


@pytest.mark.parametrize("fault", ["control", "extra", "wrong", "truncated", "swapped"])
def test_causal_delta_is_exact(fault):
    a = bytes.fromhex("aa 8000022a bb")
    b = bytes.fromhex("aa 7f00022a bb")
    stage4.delta(a, b, 1)
    x, y = {"control": (a, a), "extra": (a, b[:-1]+b"x"), "wrong": (a, b[:1]+b"~"+b[2:]),
            "truncated": (a, b[:-1]), "swapped": (b, a)}[fault]
    with pytest.raises(ValueError, match="delta"):
        stage4.delta(x, y, 1)


@pytest.mark.parametrize("offset", [52, 84, 4096, 0x8eed4, 0x2fd187])
def test_packaging_cannot_hide_linked_bytes(offset):
    raw = bytearray(0x2fd188)
    packed = bytes(raw)
    raw[offset] = 1
    with pytest.raises(ValueError, match="packaging"):
        stage4.preserved(raw, packed)


def test_invalid_layout_cannot_be_packaged(tmp_path):
    with pytest.raises(rebuild.LayoutError, match="PT_LOAD"):
        rebuild.package(tmp_path, bytes(0x2fd188), [])


@pytest.mark.parametrize("status,message,stdout", [
    (2, "missing required provider", ""), (1, "wrong tool", ""),
    (1, "missing required provider", "Stage 3 raw ELF PASS"),
    (1, "missing required provider\nanother error", ""),
])
def test_incidental_failure_is_not_a_negative(status, message, stdout):
    with pytest.raises(ValueError, match="rejection"):
        stage4.rejected(status, stdout, message, "missing required provider")


def test_omission_rejects_incidental_linker_error():
    log = "ld: error: unrelated\nretained.o(.pre+0x8): error: undefined reference to 'one'\n"
    with pytest.raises(ValueError, match="omission"):
        stage4.omission(log, Path("ld"), {"expected_functions": [], "incoming": []})


def test_stale_products_cannot_be_published(tmp_path):
    work = tmp_path / "mixed"
    work.mkdir()
    for name in ("mixed.elf", "mixed.map", "commands.jsonl", "gold.log", "edges.tsv"):
        (work / name).write_bytes(b"stale")
    with pytest.raises(ValueError, match="pre-existing"):
        with mixed.products(work):
            pass
    assert not (tmp_path / "after.sha256").exists()


def test_assembly_substitution_is_rejected_at_equal_bytes():
    from test_mixed import LAYOUT, MAP, PROVIDER, REC, ROW

    with pytest.raises(ValueError, match="map provider"):
        mixed.check_map(MAP.replace(ROW, ROW.replace(str(PROVIDER), "retained.o")), PROVIDER, LAYOUT, REC)


def test_normal_cli_has_no_provider_override():
    import kl2build
    with pytest.raises(SystemExit) as exc:
        kl2build.main(["stage3", "--gold", "g", "--check", "c", "--out", "x", "--object", "other.o"])
    assert exc.value.code == 2


def test_gold_reports_four_sites_per_undefined_symbol():
    record = {"symbols": [[0, "one"]], "expected_functions": [[0, "0x18de88", "0x18def8"]],
              "incoming": [[hex(pc), "0x18de88", 0] for pc in range(0x100008, 0x100030, 8)]}
    lines = ["ld: error: size .text", "ld: error: undefined symbol 'one' referenced in expression",
             "ld: error: address one"]
    for site in ("0x8", "0x10", "0x18", "0x20"):
        lines.append(f"retained.o(.pre+{site}): error: undefined reference to 'one'")
    stage4.omission("\n".join(lines), Path("ld"), record)
    with pytest.raises(ValueError, match="omission"):
        stage4.omission("\n".join(lines + ["ld: error: unreadable file"]), Path("ld"), record)


def test_transfer_report_changed_during_raw_checks(tmp_path):
    work = tmp_path / "mixed"
    work.mkdir()
    for name in ("mixed.elf", "mixed.map", "commands.jsonl", "gold.log"):
        (work / name).write_bytes(b"current")
    with pytest.raises(ValueError, match="edges.tsv"):
        with mixed.products(work) as evidence:
            mixed.write_edges(work, [])
            evidence.update(mixed.snapshot([work / "edges.tsv"]))
            (work / "edges.tsv").write_bytes(b"stale")
    assert not (tmp_path / "after.sha256").exists()


@pytest.mark.parametrize("name", ["positive/mixed/experimental.elf", "causal/mixed/experimental.elf",
                                  "omitted/mixed/mixed.map", "missing-view/processes.jsonl", "causal/validation.log"])
@pytest.mark.parametrize("fault", ["missing", "replaced"])
def test_late_evidence_loss(tmp_path, name, fault):
    path = tmp_path / name
    path.parent.mkdir(parents=True)
    path.write_bytes(b"verified")
    saved = mixed.snapshot([path])
    if fault == "missing":
        path.unlink()
    else:
        other = tmp_path / "other"
        other.write_bytes(b"verified")
        other.replace(path)
    with pytest.raises(ValueError, match="evidence"):
        stage4.publish(tmp_path, saved)
    assert not (tmp_path / "complete.sha256").exists()


def change_receipt(positive, fault):
    """Corrupt one completed delivery, including consistent but false manifests."""
    before = positive / "before.sha256"
    after = positive / "after.sha256"
    log = positive / "mixed/commands.jsonl"
    package = positive / "control/SLUS_201.51"
    mapping = positive / "control/link.map"

    def replace(path, data, manifest):
        rows = manifest.read_bytes()
        old = f"{mixed.digest(path)}  {path}\n".encode()
        assert rows.count(old) == 1
        if data is None:
            path.unlink()
            new = b""
        else:
            path.write_bytes(data)
            new = f"{hashlib.sha256(data).hexdigest()}  {path}\n".encode()
        manifest.write_bytes(rows.replace(old, new))

    if fault.startswith("gas-"):
        gas, gold = log.read_bytes().splitlines(keepends=True)
        assert json.loads(gas)["argv"][0] == rebuild.AS
        assert json.loads(gold)["argv"][0].endswith("ld.gold")
        data = {"gas-missing": gold, "gas-short": gas[:-3] + gold, "gas-twice": gas + gas + gold,
                "gas-last": gold + gas, "gas-argv": gas.replace(b"retained.s", b"replaced.s") + gold,
                "gas-status": gas.replace(b'"exit": 0', b'"exit": 1') + gold,
                "gas-stale-hash": gold, "gas-gold-status": gas + gold.replace(b'"exit": 0', b'"exit": 1')}
        if fault == "gas-stale-hash":
            log.write_bytes(gold)
        else:
            replace(log, data[fault], after)
        return "after.sha256" if fault == "gas-stale-hash" else log.name
    if fault in ("missing", "changed", "map"):
        path = mapping if fault == "map" else package
        original = path.read_bytes()
        replacement = original[:4096] + b"\xff" + original[4097:] if fault == "changed" else None
        replace(path, replacement, before)
        return path.name
    if fault in ("provider", "retained", "short-object"):
        path = stage4.OBJ if fault == "provider" else positive / "mixed/retained.o"
        replace(path, b"bad" if fault == "short-object" else path.read_bytes() + b"!", before)
        return path.name
    if fault in ("coherent-map", "coherent-data", "coherent-split", "coherent-script"):
        name = {"coherent-map": "control/link.map", "coherent-data": "control/data.o",
                "coherent-split": "split/text.s", "coherent-script": "mixed/mixed.ld"}[fault]
        path = positive / name
        replace(path, b"!" + path.read_bytes()[1:], before)
        return path.name
    if fault in ("same-size", "other", "redirect"):
        if fault == "redirect":
            mapping.symlink_to(mapping.rename(positive.parent / "old"))
        else:
            mapping.write_bytes(b"BAD" if fault == "same-size" else (positive / "mixed/mixed.map").read_bytes())
        return mapping.name
    if fault in ("extra", "empty-dir"):
        path = positive / "mixed/extra"
        if fault == "empty-dir":
            path.mkdir()
        else:
            path.touch()
        return "extra"
    if fault == "split":
        replace(positive / "split/mask.bin", None, before)
        return "mask.bin"
    if fault == "control":
        replace(positive / "control/text.o", b"wrong", before)
        return "text.o"
    if fault == "diagnostic":
        replace(positive / "mixed/as.log", b"warning", before)
        return "as.log"
    if fault == "ok":
        return "unexpected loop"
    file, change = fault.split("-")
    path = positive / (file + ".sha256")
    first, *rest = path.read_bytes().splitlines(keepends=True)
    bad = {"duplicate": first * 2, "missing": b"", "digest": b"0" * 64 + first[64:],
           "path": first[:66] + b"../unexpected\n"}
    path.write_bytes(bad[change] + b"".join(rest))
    return path.name


@pytest.mark.parametrize("fault", [
    "ok", "missing", "changed", "map", "gas-missing", "gas-short", "gas-last", "gas-twice",
    "gas-argv", "gas-status", "gas-gold-status", "gas-stale-hash", "same-size", "other", "redirect",
    "extra", "empty-dir", "split", "control", "diagnostic", "checker-missing", "before-missing",
    "provider", "retained", "short-object", "newline", "coherent-map", "coherent-data", "coherent-split",
    "coherent-script", "before-duplicate", "before-path", "before-digest", "after-duplicate", "after-path", "after-digest",
])
def test_stage4_receipt(stage3, tmp_path, monkeypatch, capsys, fault):
    """Use the stage 3 CLI fixture. Its tiny TU has no pilot loop, the next independent gate."""
    _, calls, args = stage3
    source = tmp_path / "src/test.c"
    source.parent.mkdir()
    source.write_bytes(b"/* synthetic, intentionally no pilot loop */")
    obj = tmp_path / "test.o"
    monkeypatch.setattr(mixed, "INPUTS", hashlib.sha256(mixed.checker_inputs(tmp_path, obj).encode()).hexdigest())
    monkeypatch.setattr(stage4, "ROOT", tmp_path)
    monkeypatch.setattr(stage4, "RETAIL", tmp_path / "game/SLUS_201.51")
    monkeypatch.setattr(stage4, "CACHE", tmp_path)
    monkeypatch.setattr(stage4, "OBJ", obj)
    raw, mapping = tiny_link()
    edges = (b"site\topcode\ttarget\tsymbol_or_section\tword\tslot\n"
             b"0x100000\tjal\t0x100010\tone\t0c040004\t00000000\n"
             b"0x100010\tbeqz\t0x100018\t.text\t10800001\t00000000\n"
             b"0x100018\tjr\t-\t.text\t03e00008\t00000000\n"
             b"0x100020\tjr\t-\t.text\t03e00008\t24020001\n")
    monkeypatch.setattr(stage4, "RAW", hashlib.sha256(raw).hexdigest())
    monkeypatch.setattr(stage4, "MAP", hashlib.sha256(mapping.replace(str(PROVIDER), str(obj)).encode()).hexdigest())
    monkeypatch.setattr(stage4, "EDGES", hashlib.sha256(edges).hexdigest())
    if fault == "newline":
        report = tmp_path / "untrusted\nreport.json"
        original = Path(args[4])
        report.write_bytes(original.read_bytes())
        args[4] = str(report)
    monkeypatch.setattr(sys, "argv", ["stage4.py", *args[1:5]])
    tool = subprocess.run
    events = []

    def execute(cmd, cwd, **kwargs):
        if cmd[0] != sys.executable:
            return tool(cmd, cwd, **kwargs)
        assert cmd[2] == "stage3"
        positive = cmd[-1]
        producer = list(map(str, cmd[2:]))
        if fault == "newline":
            # Reconstruct a legacy delivery so the receiver still has to reject it independently.
            assert producer[4] == str(report)
            producer[4] = str(original)
        status = kl2build.main(producer)
        stdout, stderr = capsys.readouterr()
        assert status == 0 and not stderr and stdout.endswith("Stage 3 raw ELF PASS\n")
        rows = (positive / "mixed/commands.jsonl").read_bytes().splitlines()
        assert [json.loads(line)["argv"] for line in rows] == calls[-2:]
        if fault == "newline":
            before = positive / "before.sha256"
            rows = before.read_bytes()
            assert rows.count(bytes(original)) == 1
            before.write_bytes(rows.replace(bytes(original), bytes(report)))
            expected = f"invalid manifest path: {report!r}"
        else:
            expected = change_receipt(positive, fault)
        events.append((cwd, expected))
        return subprocess.CompletedProcess(cmd, status, stdout, stderr)

    monkeypatch.setattr(subprocess, "run", execute)
    status = stage4.main()
    _, err = capsys.readouterr()
    (root, expected), = events
    assert status == 1 and err.startswith("stage4 failed: "), (fault, err)
    # A stale after hash was already rejected by the original driver.
    assert expected in err or (expected == "after.sha256" and "incomplete positive link" in err), (fault, err)
    assert not (root / "complete.sha256").exists()
    assert not (root / "clean").exists()


@pytest.mark.parametrize("fault", [
    "ok", "clean", "mutant", "mirror", "extra-input", "sources", "lost-input", "intermediate",
    "object", "lost-process", "edited-process",
])
def test_compiler_archive(tmp_path, monkeypatch, fault):
    """Use isolated directories and synthetic compiler outputs at the two external boundaries."""
    from test_ownership import elf

    base = tmp_path / "run"
    base.mkdir()
    src = tmp_path / "src/nakano/drawof.c"
    src.parent.mkdir(parents=True)
    clean = b"void DrawObjFunc(\n" + b"\n"*5 + b"for (i = 0; i < 128; i++) {\n"*4
    mutant = clean.replace(b"128", b"127", 1)
    src.write_bytes(clean)
    body = bytes(76) + bytes.fromhex("8000022a") + bytes(368)
    original = elf(body)
    retail = bytes(0x8ee88) + body
    record = {"expected_functions": [[0, "0x18de88", "0x18def8"]], "symbols": [[0, "DrawObjFunc"]]}
    mirror = tmp_path / "mirror"
    obj = tmp_path / "obj/drawof.o"
    monkeypatch.setattr(stage4, "ROOT", tmp_path)
    monkeypatch.setattr(stage4, "MIRROR", mirror)
    monkeypatch.setattr(stage4, "OBJ", obj)
    monkeypatch.setenv("KL2_CACHE", str(tmp_path))
    for name in ("kl2.py", "kl2lib/toolchain.py", "kl2lib/binary.py", "kl2lib/compare.py",
                 "kl2lib/progress.py", "matched.tsv", "symbol_addrs_all.txt"):
        path = tmp_path / "tools" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
    events = []

    def isolate(folder, *args):
        # Stand in for private tmpfs mounts only.
        for path in (mirror, obj.parent):
            if path.exists():
                path.rename(tmp_path / ("prior-" + path.name))
            path.mkdir()
        for n in range(2):
            stage4.run(folder, [sys.executable, "-c", "pass"], *args)
            if n == 0 and folder.name == "clean" and fault.endswith("-process"):
                events.append(fault)
                log = folder / "processes.jsonl"
                if fault == "lost-process":
                    log.unlink()
                else:
                    log.write_bytes(b"{}\n")

    def build(root):
        target = mirror / "src/nakano/drawof.c"
        target.parent.mkdir(parents=True)
        target.write_bytes(clean)
        return mirror

    def compile_source(root, name, tree):
        source = tree / name
        data = source.read_bytes()
        assert data in (clean, mutant)
        number = b"128" if data == clean else b"127"
        obj.write_bytes(original if data == clean else original[:132] + b"\x7f" + original[133:])
        obj.with_suffix(".i").write_bytes(data)
        obj.with_suffix(".s").write_bytes(b"slt\t$2,$16," + number)
        if fault == "mirror" and data == clean:
            events.append(fault)
            source.write_bytes(mutant)
        if data == clean:
            monkeypatch.setattr(mixed, "INPUTS", hashlib.sha256(mixed.checker_inputs(tmp_path, obj).encode()).hexdigest())
        if data == mutant and fault == "extra-input":
            events.append(fault)
            (tree / "extra.h").touch()
        if data == mutant and fault in ("clean", "sources", "intermediate", "object", "lost-input"):
            events.append(fault)
            archive = base / "clean"
            assert (archive / "drawof.o").read_bytes() == original
            if fault == "clean":
                (archive / "drawof.c").write_bytes(mutant)
            elif fault == "sources":
                (archive / "sources.sha256").write_bytes(b"")
            elif fault == "lost-input":
                (archive / "drawof.i").unlink()
            elif fault == "intermediate":
                (archive / "drawof.i").write_bytes(clean + b"\n")
                obj.with_suffix(".i").write_bytes(mutant + b"\n")
            else:
                (archive / "drawof.o").write_bytes(obj.read_bytes())
        return stage4.toolchain.Compiled(name, obj, obj.with_suffix(".s"), obj.with_suffix(".i"))

    monkeypatch.setattr(stage4, "fresh_cache", isolate)
    monkeypatch.setattr(stage4.toolchain, "build_root", build)
    monkeypatch.setattr(stage4.toolchain, "compile_source", compile_source)
    read = Path.read_bytes

    def inject(path):
        if (not events and fault == "mutant" and path == base / "clean/drawof.i"
                and (base / "mutant/drawof.o").exists()):
            events.append(fault)
            (base / "mutant/drawof.c").write_bytes(clean)
        return read(path)

    monkeypatch.setattr(Path, "read_bytes", inject)
    if fault == "ok":
        stage4.compile_pair(base, record, original, retail)
        assert (base / "clean/drawof.c").read_bytes() == clean
        assert (base / "mutant/drawof.c").read_bytes() == mutant
    else:
        with pytest.raises(ValueError, match="drawof|sources.sha256|processes.jsonl|mirror"):
            stage4.compile_pair(base, record, original, retail)
        assert events == [fault]
    assert not (base / "complete.sha256").exists()


@pytest.mark.parametrize("fault", ["ok", "late", "extra", "pending", "interrupt", "reuse"])
def test_final_inventory(tmp_path, monkeypatch, fault):
    path = tmp_path / "proof"
    path.write_bytes(b"verified")
    saved = mixed.snapshot([path])
    complete = tmp_path / "complete.sha256"
    pending = tmp_path / "complete.tmp"
    events = []
    open_file = Path.open

    def inject(p, *args, **kwargs):
        stream = open_file(p, *args, **kwargs)
        if p == pending and "x" in stream.mode:
            events.append(fault)
            if fault == "late":
                path.write_bytes(b"altered!")
            elif fault == "extra":
                (tmp_path / "extra").touch()
            elif fault == "pending":
                p.write_bytes(b"wrong" * 100)
            elif fault == "interrupt":
                stream.close()
                raise KeyboardInterrupt
        return stream

    monkeypatch.setattr(Path, "open", inject)
    if fault in ("ok", "reuse"):
        stage4.publish(tmp_path, saved)
        expected = f"{hashlib.sha256(b'verified').hexdigest()}  {path}\n".encode()
        assert complete.read_bytes() == expected
        if fault == "reuse":
            with pytest.raises(ValueError):
                stage4.publish(tmp_path, saved)
            assert complete.read_bytes() == expected
    else:
        with pytest.raises(KeyboardInterrupt if fault == "interrupt" else ValueError):
            stage4.publish(tmp_path, saved)
        assert not complete.exists()
        if fault == "interrupt":
            with pytest.raises(ValueError):
                stage4.publish(tmp_path, saved)
            assert not complete.exists()
    assert events == [fault]



@pytest.mark.parametrize("truncate", [False, True])
def test_omitted_map(stage3, tmp_path, monkeypatch, truncate):
    """A failed Gold invocation still owes the entire map, including the final tables."""
    from types import SimpleNamespace

    _, _, args = stage3
    linker = Path(args[2])
    obj = tmp_path / "private/test.o"
    base = tmp_path / "trial"
    positive = base / "positive"
    for sub in ("positive/mixed", "positive/control", "clean"):
        (base / sub).mkdir(parents=True)
    for name in ("mixed/retained.o", "mixed/local.ver", "mixed/mixed.ld", "control/data.o"):
        (positive / name).write_bytes(b"input")
    (positive / "checker.sha256").write_text(mixed.checker_inputs(tmp_path, tmp_path / "test.o"))
    for name in ("test.i", "test.s"):
        (base / "clean" / name).touch()
    mapping = b".text 0x00100000 0x22df14\n .post 0x0018e048\n.symtab 0x95850\n.strtab 0x5d74f\n"
    (positive / "mixed/mixed.map").write_bytes(mapping)
    monkeypatch.setattr(stage4, "MAP", hashlib.sha256(mapping).hexdigest())
    monkeypatch.setattr(stage4, "ROOT", tmp_path)
    monkeypatch.setattr(stage4, "OBJ", obj)
    monkeypatch.setattr(stage4, "CACHE", tmp_path)
    monkeypatch.setattr(stage4, "fresh_cache", lambda *args: None)  # empty tmp_path replaces mounts
    monkeypatch.setattr(stage4.os, "statvfs", lambda p: SimpleNamespace(f_flag=stage4.os.ST_RDONLY))
    events = []

    def process(cmd, cwd, **kwargs):
        if cmd[0] == "/usr/bin/mount":
            return subprocess.CompletedProcess(cmd, 0, "", "")
        assert cmd[0] == linker and obj not in cmd and not obj.exists()
        data = b".text 0x00100000 0x22dd54\n .post 0x0018de88\n.symtab 0x95830\n.strtab 0x5d72f\n"
        (cwd / "mixed.map").write_bytes(data.splitlines(True)[0] if truncate else data)
        events.append(truncate)
        return subprocess.CompletedProcess(cmd, 1, "", f"{linker}: error: size .text\n")

    monkeypatch.setattr(subprocess, "run", process)
    saved = mixed.snapshot(p for p in base.rglob("*") if p.is_file())
    record = {"expected_functions": [], "incoming": []}
    if truncate:
        with pytest.raises(ValueError, match="mixed.map"):
            stage4.link(base, linker, record, None, saved)
    else:
        stage4.link(base, linker, record, None, saved)
    assert events == [truncate] and not (base / "complete.sha256").exists()
