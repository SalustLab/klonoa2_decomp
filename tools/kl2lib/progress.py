"""The ledger of verified matches and the progress numbers derived from it.

A function enters the ledger only through `check --record` with an EXACT result from C/C++ code;
`verify` re-proves every entry. Progress is ledger entries over all functions the symbol map
places in the retail .text section; bytes are each function's span (code plus alignment padding).
"""

from dataclasses import dataclass
from pathlib import Path

from .binary import Retail
from .compare import EXACT, Result

HEADER = "address\tsymbol\tsource\tsize"


class LedgerError(Exception):
    pass


@dataclass(frozen=True)
class Entry:
    address: int
    symbol: str   # name in the compiled object (mangled for C++)
    source: str   # repository-relative path of the translation unit
    size: int     # bytes of code in the object


def read_ledger(path: Path) -> list[Entry]:
    if not path.exists():
        raise LedgerError(f"{path} does not exist")
    lines = path.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0] != HEADER:
        raise LedgerError(f"{path}: first line must be the header {HEADER!r}")
    entries, seen = [], set()
    for n, line in enumerate(lines[1:], 2):
        try:
            address, symbol, source, size = line.split("\t")
            entry = Entry(int(address, 16), symbol, source, int(size))
        except ValueError:
            raise LedgerError(f"{path}:{n}: expected address<TAB>symbol<TAB>source<TAB>size, got {line!r}") from None
        if entry.address in seen:
            raise LedgerError(f"{path}:{n}: 0x{entry.address:08X} is listed twice")
        seen.add(entry.address)
        entries.append(entry)
    return entries


def write_ledger(path: Path, entries: list[Entry]):
    rows = [f"0x{e.address:08X}\t{e.symbol}\t{e.source}\t{e.size}" for e in sorted(entries, key=lambda e: e.address)]
    path.write_text("\n".join([HEADER, *rows]) + "\n", encoding="utf-8", newline="\n")


def record(entries: list[Entry], results: list[Result], source: str) -> tuple[list[Entry], list[Result]]:
    """Add the EXACT results to the ledger. Returns (new ledger, EXACT results refused for inline asm)."""
    by_address = {e.address: e for e in entries}
    refused = []
    for r in results:
        if r.status != EXACT:
            continue
        if r.inline_asm:
            refused.append(r)
            continue
        by_address[r.address] = Entry(r.address, r.symbol, source, r.size)
    return sorted(by_address.values(), key=lambda e: e.address), refused


def summarize(retail: Retail, entries: list[Entry]) -> dict:
    text = retail.section(".text")
    total_bytes = sum(f.span for f in retail.functions)
    matched = [retail.function_at[e.address] for e in entries if e.address in retail.function_at]
    return {
        "functions": {"matched": len(matched), "total": len(retail.functions)},
        "bytes": {"matched": sum(f.span for f in matched), "total": total_bytes},
        "unmapped_text_bytes": text.size - total_bytes,
        "invalid_entries": [f"0x{e.address:08X} {e.symbol}" for e in entries if e.address not in retail.function_at],
    }
