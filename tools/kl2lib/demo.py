"""Demo Disc 2.3's build: its functions, read from ccc's JSON dump, aligned with retail's.

The demo is auxiliary evidence (AGENTS.md). A pairing is a lead for a map or source change, never proof:
decide each change on retail bytes and measure it with `check --all --json`.
"""

import bisect
import hashlib
import json
import struct
from collections import Counter
from pathlib import Path

from .binary import BinaryError, Retail, _elf_sections

# /KLONOA2/MAIN.ELF on "PlayStation 2 Demo Disc Version 2.3 (USA)" (docs/status.md, Findings, "Phase 2").
DEMO_SHA1 = "a3bb363a7b97f4f0bb4059b0d55dd38ca2a27082"

# Opcodes whose 16-bit immediate is usually an address part: addiu, ori, lui, and every load and store.
_ADDRESS_IMMEDIATE = {0x09, 0x0D, 0x0F} | set(range(0x18, 0x40))


def masked(code: bytes) -> bytes:
    """Code with what relocation changes between builds cleared: J/JAL targets and address immediates.
    Trailing zero words (alignment padding) are dropped."""
    out = []
    for (w,) in struct.iter_unpack("<I", code[: len(code) & ~3]):
        op = w >> 26
        if op in (2, 3):
            w &= 0xFC000000
        elif op in _ADDRESS_IMMEDIATE:
            w &= 0xFFFF0000
        out.append(w)
    while out and out[-1] == 0:
        out.pop()
    return struct.pack(f"<{len(out)}I", *out)


def signature(code: bytes) -> str:
    return hashlib.sha1(masked(code)).hexdigest()[:16]


def _increasing(pairs: list[tuple[int, int]]) -> list[tuple[int, int]]:
    """Longest run of (retail, demo) pairs, sorted by retail index, whose demo index strictly increases."""
    tails, tail_at, prev = [], [], [-1] * len(pairs)
    for i, (_, d) in enumerate(pairs):
        k = bisect.bisect_left(tails, d)
        if k == len(tails):
            tails.append(d)
            tail_at.append(i)
        else:
            tails[k], tail_at[k] = d, i
        prev[i] = tail_at[k - 1] if k else -1
    out, i = [], tail_at[-1] if tail_at else -1
    while i != -1:
        out.append(pairs[i])
        i = prev[i]
    return out[::-1]


def _unique_pairs(rs, ds, key_r, key_d):
    kr, kd = Counter(key_r(r) for r in rs), Counter(key_d(d) for d in ds)
    d_of = {key_d(d): d for d in ds}
    return _increasing([(r, d_of[key_r(r)]) for r in rs if kr[key_r(r)] == 1 and kd.get(key_r(r)) == 1])


def align(retail: list[tuple[str, str]], demo: list[tuple[str, str]]) -> dict[int, tuple[int, str]]:
    """Pair functions of two builds, each a list of (name, code signature) in address order.

    Returns {retail index: (demo index, method)}. Pairs never cross. Anchors are names that occur once in
    each build ("name"). Each gap between pairs is then filled, until nothing changes, by the first rule
    that pairs anything there: names unique inside the gap ("gap-name"), signatures unique inside the gap
    ("gap-code"), or, for gaps of equal length, position ("order").
    """
    rn, dn = Counter(n for n, _ in retail), Counter(n for n, _ in demo)
    d_pos = {n: i for i, (n, _) in enumerate(demo)}
    anchors = _increasing([(i, d_pos[n]) for i, (n, _) in enumerate(retail) if rn[n] == 1 and dn.get(n) == 1])
    pairs = {r: (d, "name") for r, d in anchors}
    while True:
        before = len(pairs)
        fixed = sorted((r, d) for r, (d, _) in pairs.items())
        for (r0, d0), (r1, d1) in zip([(-1, -1)] + fixed, fixed + [(len(retail), len(demo))]):
            rs, ds = range(r0 + 1, r1), range(d0 + 1, d1)
            if not rs or not ds:
                continue
            for how, key in (("gap-name", 0), ("gap-code", 1)):
                found = _unique_pairs(rs, ds, lambda r: retail[r][key], lambda d: demo[d][key])
                if found:
                    pairs.update((r, (d, how)) for r, d in found)
                    break
            else:
                if len(rs) == len(ds):
                    pairs.update((r, (d, "order")) for r, d in zip(rs, ds))
        if len(pairs) == before:
            return pairs


def load_demo(json_path: Path, elf_path: Path) -> list[dict]:
    """The demo's .text functions in address order: name, address, size, source file, storage, signature.
    `json_path` is ccc's `stdump json MAIN.ELF` output; `elf_path` the ELF it was made from."""
    data = elf_path.read_bytes()
    if (sha1 := hashlib.sha1(data).hexdigest()) != DEMO_SHA1:
        raise BinaryError(f"{elf_path}: SHA-1 {sha1} is not the Demo Disc 2.3 MAIN.ELF ({DEMO_SHA1})")
    text = next((s for s in _elf_sections(data) if s.name == ".text"), None)
    if text is None or text.data is None:
        raise BinaryError(f"{elf_path} has no .text section")
    db = json.loads(json_path.read_text(encoding="utf-8"))
    file_of = {i: s["command_line_path"] for s in db["source_files"] for i in s.get("functions", [])}
    funcs, seen = [], set()
    for i, f in sorted(enumerate(db["functions"]), key=lambda x: x[1]["address"]):
        a, size = f["address"], f.get("size")
        if not size or not text.address <= a < text.address + text.size or a in seen:
            continue  # outside .text, sizeless, or a second symbol at one address
        seen.add(a)
        off = a - text.address
        funcs.append({"name": f["name"], "address": a, "size": size, "file": file_of.get(i, "?"),
                      "static": f.get("storage_class") or "", "sig": signature(text.data[off:off + size])})
    return funcs


COLUMNS = ("retail", "span", "map_name", "demo_addr", "demo_size", "demo_name", "demo_file", "static",
           "method", "code", "agree")


def correlate(retail: Retail, demo: list[dict]) -> tuple[list[tuple], Counter]:
    """One row per retail function (COLUMNS), and counts by (method, code, agree)."""
    rsig = [signature(retail.read(f.address, f.span) or b"") for f in retail.functions]
    pairs = align([(f.name, s) for f, s in zip(retail.functions, rsig)], [(g["name"], g["sig"]) for g in demo])
    rows, stats = [], Counter()
    for i, f in enumerate(retail.functions):
        if i not in pairs:
            rows.append((f"0x{f.address:08X}", f.span, f.name, "", "", "", "", "", "none", "", ""))
            stats["none", "", ""] += 1
            continue
        d, how = pairs[i]
        g = demo[d]
        code = "same" if g["sig"] == rsig[i] else "differs"
        agree = "yes" if g["name"] == f.name else "map-unnamed" if f.name.startswith("func_") else "NO"
        rows.append((f"0x{f.address:08X}", f.span, f.name, f"0x{g['address']:08X}", g["size"], g["name"],
                     g["file"], g["static"], how, code, agree))
        stats[how, code, agree] += 1
    return rows, stats
