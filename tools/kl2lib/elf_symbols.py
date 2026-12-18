"""Report ABI fields and .symtab ordering for existing checker objects, one JSON line per file.

    python tools/kl2lib/elf_symbols.py FILE.o [FILE.o ...]

first_nonlocal is null for an all-local table. Indices include the reserved entry at zero.
Exit 0 means consistent symbol ordering only, 1 an ordering fault, 2 invalid input.
"""

import argparse
import hashlib
import io
import json
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile


def diagnose(data: bytes) -> dict:
    """Compare the declared local prefix with the bindings in original symbol index order."""
    elf = ELFFile(io.BytesIO(data))
    if (elf.elfclass != 32 or not elf.little_endian or elf["e_type"] != "ET_REL"
            or elf["e_machine"] != "EM_MIPS"):
        raise ValueError("expected a little-endian ELF32 MIPS relocatable object")
    tables = list(elf.iter_sections(type="SHT_SYMTAB"))
    if len(tables) != 1 or tables[0].name != ".symtab":
        raise ValueError("expected one .symtab symbol table")
    table = tables[0]
    start = table["sh_offset"]
    end = start + table["sh_size"]
    if table["sh_entsize"] != 16 or start < 52 or end > len(data):
        raise ValueError("invalid ELF32 .symtab extent or entry size")
    headers = elf["e_shoff"]
    if start < headers + elf.num_sections() * elf["e_shentsize"] and end > headers:
        raise ValueError(".symtab overlaps section headers")
    info = table["sh_info"]
    if not 1 <= info <= table.num_symbols():
        raise ValueError(f".symtab sh_info {info} outside 1..{table.num_symbols()}")

    first = None
    late_locals, early_nonlocals, interleaved = [], [], []
    for index, symbol in enumerate(table.iter_symbols()):
        if symbol["st_info"]["bind"] == "STB_LOCAL":
            if index >= info:
                late_locals.append(index)
            # Interleaving is independent of the declared boundary.
            if first is not None:
                interleaved.append(index)
        else:
            if first is None:
                first = index
            if index < info:
                early_nonlocals.append(index)

    return {
        "sha256": hashlib.sha256(data).hexdigest(),
        "osabi": elf["e_ident"]["EI_OSABI"],
        "abi_version": elf["e_ident"]["EI_ABIVERSION"],
        "e_flags": f"0x{elf['e_flags']:08x}",
        "symbol_count": table.num_symbols(),
        "sh_info": info,
        "first_nonlocal": first,
        "locals_at_or_after_sh_info": late_locals,
        "nonlocals_before_sh_info": early_nonlocals,
        "locals_after_nonlocal": interleaved,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("objects", metavar="FILE.o", type=Path, nargs="+")
    failed = False
    for path in parser.parse_args(argv).objects:
        try:
            report = diagnose(path.read_bytes())
        except (OSError, ELFError, ValueError) as error:
            parser.error(f"{path}: {error}")
        print(json.dumps({"object": str(path), **report}))
        if report["locals_at_or_after_sh_info"] or report["nonlocals_before_sh_info"]:
            failed = True
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
