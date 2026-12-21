"""The published metrics must agree with kl2.py even without the retail ELF."""

import base64
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import pytest

import progress_badges as badges
from kl2lib.binary import Retail, Section, load_symbols
from kl2lib.progress import read_ledger, summarize

ROOT = Path(__file__).resolve().parents[2]
BG = ROOT / "docs/assets/progress-card-bg.jpg"


@pytest.fixture
def sample(tmp_path):
    tools = tmp_path / "tools"
    tools.mkdir()
    (tools / "symbol_addrs_all.txt").write_text(
        "f = 0x100008; // type:func\ng = 0x100018; // type:func\nh = 0x100020; // type:func\n"
        "outside = 0x32df14; // type:func\n")
    (tools / "matched.tsv").write_text(
        "address\tsymbol\tsource\tsize\n100008\tf\tsrc/a.c\t12\n100018\tg\tsrc/a.c\t8\n")
    (tmp_path / "src/sub").mkdir(parents=True)
    for file in ("a.c", "sub/b.cc", "sub/b.h"):
        (tmp_path / "src" / file).touch()
    return tmp_path


def test_parity(sample):
    for root in (sample, ROOT):
        symbols = load_symbols(root / "tools/symbol_addrs_all.txt")
        retail = Retail([Section(".text", 0x100000, 0x22df14, None)], symbols)
        expected = summarize(retail, read_ledger(root / "tools/matched.tsv"))
        actual = badges.compute_metrics(root)
        assert {k: actual[k] for k in expected} == expected
    result = badges.compute_metrics(sample)
    assert result["bytes"] == {"matched": 24, "total": 2285324}
    assert result["functions"] == {"matched": 2, "total": 3}
    assert result["tus"] == {"matched": 1, "total": 2}


@pytest.mark.parametrize("background", [False, True])
def test_publish(sample, background):
    out = sample / "out"
    args = ["--out", str(out)]
    if background:
        args.extend(["--bg", str(BG)])
    badges.main(args, root=sample)
    summary = json.loads((out / "progress.json").read_text())
    assert re.fullmatch("[0-9a-f]{40}", summary["commit"])
    assert summary["timestamp"]
    for key, label, message in (("bytes", "Code Bytes", "0.00%"),
                                ("functions", "Functions", "66.67%"), ("tus", "TUs", "1/2")):
        badge = json.loads((out / f"{key}.json").read_text())
        assert badge == dict(schemaVersion=1, label=label, message=message, color=badge["color"])
        assert badge["color"]
    svg = ET.parse(out / "progress-card.svg").getroot()
    assert (svg.get("width"), svg.get("height")) == ("860", "165")
    assert "0.00 %" in "".join(svg.itertext())
    assert "66.67% (2/3)" in "".join(svg.itertext())
    assert svg.find(".//{*}linearGradient") is not None
    image = svg.find(".//{*}image")
    if background:
        assert image.get("href") == "data:image/jpeg;base64," + base64.b64encode(BG.read_bytes()).decode()
    else:
        assert image is None


@pytest.mark.parametrize("file", ["tools/matched.tsv", "tools/symbol_addrs_all.txt", "bg.jpg"])
@pytest.mark.parametrize("malformed", [False, True])
def test_invalid_input(sample, file, malformed, capsys):
    path = sample / file
    if malformed:
        path.write_text("bad input")
    elif path.exists():
        path.unlink()
    with pytest.raises(SystemExit) as exc:
        badges.main(["--out", str(sample / "out"), "--bg", str(path if file == "bg.jpg" else BG)], root=sample)
    error = capsys.readouterr().err
    assert exc.value.code == 2 and file in error and "Traceback" not in error


def test_cli_without_site_packages(tmp_path):
    subprocess.run([sys.executable, "-S", "tools/progress_badges.py", "--out", str(tmp_path)],
                   cwd=ROOT, check=True)
    assert (tmp_path / "progress.json").exists()
