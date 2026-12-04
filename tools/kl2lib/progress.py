"""The ledger of verified matches and the progress numbers derived from it.

A function enters the ledger only through `check --record` with an EXACT result from C/C++ code;
`verify` re-proves every entry. Progress is ledger entries over all functions the symbol map
places in the retail .text section; bytes are each function's span (code plus alignment padding).
"""

from dataclasses import dataclass
from pathlib import Path

from .binary import Retail
from .compare import EXACT, Result, retail_addresses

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
    entries, seen, functions = [], set(), set()
    for n, line in enumerate(lines[1:], 2):
        try:
            address, symbol, source, size = line.split("\t")
            entry = Entry(int(address, 16), symbol, source, int(size))
        except ValueError:
            raise LedgerError(f"{path}:{n}: expected address<TAB>symbol<TAB>source<TAB>size, got {line!r}") from None
        if entry.address in seen:
            raise LedgerError(f"{path}:{n}: 0x{entry.address:08X} is listed twice")
        if (entry.source, entry.symbol) in functions:
            raise LedgerError(f"{path}:{n}: {entry.symbol} of {entry.source} is listed twice")
        seen.add(entry.address)
        functions.add((entry.source, entry.symbol))
        entries.append(entry)
    return entries


def write_ledger(path: Path, entries: list[Entry]):
    rows = [f"0x{e.address:08X}\t{e.symbol}\t{e.source}\t{e.size}" for e in sorted(entries, key=lambda e: e.address)]
    path.write_text("\n".join([HEADER, *rows]) + "\n", encoding="utf-8", newline="\n")


def record(entries: list[Entry], results: list[Result], source: str,
           retail: Retail) -> tuple[list[Entry], list[tuple[Result, str]]]:
    """Add the EXACT results to the ledger. Returns (new ledger, [(EXACT result refused, why)]).

    An entry also needs the map to name the function at its address (a pin can make code EXACT at
    another function's identical bytes), and an address another file holds is never taken over.
    """
    by_address = {e.address: e for e in entries}
    refused = []
    for r in results:
        if r.status != EXACT:
            continue
        held = by_address.get(r.address)
        if r.inline_asm:
            refused.append((r, "matches through inline asm"))
        elif r.address not in retail_addresses(retail, r.symbol):
            refused.append((r, f"the map does not name 0x{r.address:08X} {r.symbol}; name it there, with evidence"))
        elif held is not None and held.source != source:
            refused.append((r, f"0x{r.address:08X} is already recorded for {held.symbol} in {held.source}"))
        else:  # a function of this file that moved or was renamed keeps one line
            by_address = {a: e for a, e in by_address.items() if (e.source, e.symbol) != (source, r.symbol)}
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
