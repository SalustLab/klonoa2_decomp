#!/usr/bin/env python3
"""Publish ledger progress without the disc, compiler or SDK."""

import argparse
import base64
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path

from kl2lib.binary import BinaryError, Retail, Section, load_symbols
from kl2lib.progress import LedgerError, read_ledger, summarize

ROOT = Path(__file__).resolve().parents[1]


def compute_metrics(root: Path = ROOT) -> dict:
    # SLUS_201.51, docs/toolchain.md. Only the section bounds matter for function spans.
    text = Section(".text", 0x00100000, 0x22DF14, None)
    symbols = load_symbols(root / "tools/symbol_addrs_all.txt")
    entries = read_ledger(root / "tools/matched.tsv")
    summary = summarize(Retail([text], symbols), entries)
    if not summary["functions"]["total"]:
        raise ValueError("tools/symbol_addrs_all.txt: no functions in .text")
    if summary["invalid_entries"]:
        raise ValueError(f"tools/matched.tsv: unmapped entry {summary['invalid_entries'][0]}")
    sources = {p.relative_to(root).as_posix() for p in (root / "src").rglob("*")
               if p.suffix in (".c", ".cc") and p.is_file()}
    matched = {e.source for e in entries}
    if matched - sources:
        raise ValueError(f"tools/matched.tsv: unknown source {min(matched - sources)}")
    summary["tus"] = {"matched": len(matched), "total": len(sources)}
    return summary


def ratio(counts):
    return counts["matched"] / counts["total"]


def card(metrics, bg):
    image = ""
    if bg:
        data = bg.read_bytes()
        if not data.startswith(b"\xff\xd8\xff") or not data.endswith(b"\xff\xd9"):
            raise ValueError(f"{bg}: expected a JPEG background")
        encoded = base64.b64encode(data).decode("ascii")
        image = (f'<image width="860" height="165" preserveAspectRatio="xMidYMid slice" '
                 f'href="data:image/jpeg;base64,{encoded}"/>')

    code, funcs = metrics["bytes"], metrics["functions"]
    fraction = ratio(code)
    kb = code["matched"] / 1024
    size = f"{kb:.2f} KB" if kb < 1024 else f"{kb / 1024:.2f} MB"
    return f"""<svg xmlns="http://www.w3.org/2000/svg" width="860" height="165" viewBox="0 0 860 165">
  <title>Klonoa 2: {fraction:.2%} of code bytes matched</title>
  <defs>
    <clipPath id="card"><rect width="860" height="165" rx="12"/></clipPath>
    <linearGradient id="shade" x2="100%" y2="50%">
      <stop stop-color="#0d1117" stop-opacity=".88"/>
      <stop offset=".55" stop-color="#0d1117" stop-opacity=".78"/>
      <stop offset="1" stop-color="#0d1117" stop-opacity=".88"/>
    </linearGradient>
  </defs>
  <g clip-path="url(#card)" font-family="Arial, sans-serif" font-size="15" fill="#d8e2ed">
    <rect width="860" height="165" fill="#204665"/>
    {image}
    <rect width="860" height="165" fill="url(#shade)"/>
    <text x="26" y="41" font-size="25" font-weight="bold" fill="white">Klonoa 2: Lunatea's Veil</text>
    <text x="26" y="67">matching decompilation · 2001 · SLUS-20151</text>
    <g text-anchor="end">
      <text x="834" y="43" font-size="34" font-weight="bold" fill="#7dd3fc">{fraction * 100:.2f} %</text>
      <text x="834" y="67">functions {ratio(funcs):.2%} ({funcs['matched']}/{funcs['total']})</text>
      <text x="834" y="141">{size} of {code['total'] / 1048576:.2f} MB code matched</text>
    </g>
    <rect x="26" y="89" width="808" height="15" rx="7.5" fill="#475569" fill-opacity=".78"/>
    <rect x="26" y="89" width="{808 * fraction:.3f}" height="15" rx="7.5" fill="#7dd3fc"/>
    <g stroke="#d8e2ed" stroke-width="1.7" fill="none">
      <circle cx="29" cy="129" r="2.4"/><circle cx="41" cy="129" r="2.4"/>
      <path d="M29 132v1q0 3 6 3t6-3v-1M35 136v3"/><circle cx="35" cy="142" r="2.4"/>
    </g>
    <text x="52" y="141">SalustLab/klonoa2_decomp · {metrics['tus']['total']} TUs</text>
  </g>
</svg>
"""


def main(argv=None, root=ROOT):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--bg", type=Path, help="optional JPEG background")
    args = parser.parse_args(argv)
    try:
        metrics = compute_metrics(root)
        svg = card(metrics, args.bg)
        metrics["commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
        metrics["timestamp"] = datetime.now(timezone.utc).isoformat()
        args.out.mkdir(parents=True, exist_ok=True)
        (args.out / "progress-card.svg").write_text(svg, encoding="utf-8")
        files = {"progress": metrics}
        for key, label in (("bytes", "Code Bytes"), ("functions", "Functions"), ("tus", "TUs")):
            counts = metrics[key]
            message = "{matched}/{total}".format(**counts) if key == "tus" else f"{ratio(counts):.2%}"
            files[key] = dict(schemaVersion=1, label=label, message=message, color="7dd3fc")
        for key, content in files.items():
            (args.out / f"{key}.json").write_text(json.dumps(content, indent=2) + "\n", encoding="utf-8")
    except (BinaryError, LedgerError, ValueError, OSError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
