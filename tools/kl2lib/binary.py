"""The reference binary: ISO extraction, the retail ELF, the symbol map and the function table."""

import hashlib
import io
import re
import struct
from dataclasses import dataclass
from pathlib import Path

# Verified on 2026-12-03 against the maintainer's disc image (see docs/toolchain.md, "Target executable").
RETAIL_NAME = "SLUS_201.51"
RETAIL_SHA1 = "8c44fae1ded2a5b9a8a702ae9fdc5cc156210745"
GP = 0x3FE070  # set by the entry code at 0x00100048 (lui $a0, 0x40 / addiu $a0, -0x1F90)

SECTOR = 2048


class BinaryError(Exception):
    pass


# --- ISO 9660 (2048-byte sectors only) --------------------------------------------------------

def _iso_dir_entries(f, lba, size):
    f.seek(lba * SECTOR)
    data = f.read(size)
    pos = 0
    while pos < len(data):
        rec_len = data[pos]
        if rec_len == 0:  # records never cross a sector; skip to the next one
            pos = (pos // SECTOR + 1) * SECTOR
            continue
        rec = data[pos:pos + rec_len]
        name = rec[33:33 + rec[32]].decode("ascii", "replace")
        yield name, struct.unpack_from("<I", rec, 2)[0], struct.unpack_from("<I", rec, 10)[0], bool(rec[25] & 2)
        pos += rec_len


def _iso_read(f, path):
    """Read a file from an ISO 9660 image by its path, e.g. 'SYSTEM.CNF;1'."""
    f.seek(16 * SECTOR)
    pvd = f.read(SECTOR)
    if pvd[0] != 1 or pvd[1:6] != b"CD001":
        raise BinaryError("not an ISO 9660 image with 2048-byte sectors")
    lba, size = struct.unpack_from("<I", pvd, 156 + 2)[0], struct.unpack_from("<I", pvd, 156 + 10)[0]
    parts = path.upper().strip("\\/").replace("\\", "/").split("/")
    for i, part in enumerate(parts):
        last = i == len(parts) - 1
        for name, e_lba, e_size, is_dir in _iso_dir_entries(f, lba, size):
            if (name if last else name.split(";")[0]) == part and is_dir != last:
                lba, size = e_lba, e_size
                break
        else:
            raise BinaryError(f"{path} not found in the image")
    f.seek(lba * SECTOR)
    return f.read(size)


def boot_name(system_cnf: bytes) -> str:
    """'BOOT2 = cdrom0:\\SLUS_201.51;1' -> 'SLUS_201.51;1'"""
    m = re.search(rb"BOOT2\s*=\s*cdrom0:\\?([^\r\n]+)", system_cnf)
    if not m:
        raise BinaryError("SYSTEM.CNF has no BOOT2 line")
    return m[1].decode("ascii").strip()


def check_retail(data: bytes, where) -> None:
    sha1 = hashlib.sha1(data).hexdigest()
    if sha1 != RETAIL_SHA1:
        raise BinaryError(f"{where}: SHA-1 {sha1} is not the target {RETAIL_NAME} ({RETAIL_SHA1})")


def extract_retail(iso_path: Path, out_path: Path) -> str:
    """Extract the boot ELF named by SYSTEM.CNF and check it is the retail target. Returns a status line."""
    with open(iso_path, "rb") as f:
        name = boot_name(_iso_read(f, "SYSTEM.CNF;1"))
        data = _iso_read(f, name)
    check_retail(data, f"{iso_path} ({name})")
    if out_path.exists():
        if hashlib.sha1(out_path.read_bytes()).hexdigest() != RETAIL_SHA1:
            raise BinaryError(f"{out_path} exists with another SHA-1; move it away and run again")
        return f"{out_path} already present (SHA-1 OK)"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(data)
    return f"extracted {name} -> {out_path} (SHA-1 OK)"


# --- Symbol map --------------------------------------------------------------------------------

@dataclass(frozen=True)
class Symbol:
    name: str
    address: int
    is_func: bool
    size: int = 0  # the map's `size:` attribute, 0 when absent


_SYM_LINE = re.compile(r"^\s*(?P<name>\S.*?)\s*=\s*(?P<addr>0x[0-9A-Fa-f]+)\s*;\s*(?://(?P<attrs>.*))?$")


def load_symbols(path: Path) -> list[Symbol]:
    """Parse a splat-style symbol_addrs file ('name = 0xADDR; // type:func')."""
    out = []
    for n, line in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        m = _SYM_LINE.match(line)
        if not m:
            raise BinaryError(f"{path}:{n}: cannot parse {line!r}")
        size = re.search(r"size:(0x[0-9A-Fa-f]+)", m["attrs"] or "")
        out.append(Symbol(m["name"], int(m["addr"], 16), "type:func" in (m["attrs"] or ""),
                          int(size[1], 16) if size else 0))
    return out


# --- Retail ELF ----------------------------------------------------------------------------------

@dataclass
class Section:
    name: str
    address: int
    size: int
    data: bytes | None  # None for NOBITS


@dataclass(frozen=True)
class Function:
    name: str
    address: int
    span: int  # bytes up to the next known function (code + alignment padding)


class Retail:
    """The retail executable plus the symbol map: everything the checker compares against."""

    def __init__(self, sections: list[Section], symbols: list[Symbol], gp: int = GP):
        self.sections = sections
        text = self.section(".text")
        self.gp = gp
        self.by_name: dict[str, list[Symbol]] = {}
        self.at: dict[int, list[Symbol]] = {}
        for s in symbols:
            self.by_name.setdefault(s.name, []).append(s)
            self.at.setdefault(s.address, []).append(s)
        funcs = sorted((s for s in symbols if s.is_func and text.address <= s.address < text.address + text.size),
                       key=lambda s: s.address)
        ends = [f.address for f in funcs[1:]] + [text.address + text.size]
        self.functions = [Function(f.name, f.address, end - f.address) for f, end in zip(funcs, ends)]
        self.function_at = {f.address: f for f in self.functions}

    @classmethod
    def load(cls, elf_path: Path, symbols: list[Symbol]) -> "Retail":
        data = elf_path.read_bytes()
        check_retail(data, elf_path)
        return cls(_elf_sections(data), symbols)

    def section(self, name: str) -> Section:
        for s in self.sections:
            if s.name == name:
                return s
        raise BinaryError(f"retail ELF has no {name} section")

    def section_of(self, address: int) -> Section | None:
        for s in self.sections:
            if s.size and s.address <= address < s.address + s.size:
                return s
        return None

    def read(self, address: int, size: int) -> bytes | None:
        """Bytes at a virtual address, or None if the range is not inside one PROGBITS section."""
        s = self.section_of(address)
        if s is None or s.data is None or address + size > s.address + s.size:
            return None
        return s.data[address - s.address:address - s.address + size]

    def word(self, address: int) -> int:
        b = self.read(address, 4)
        if b is None:
            raise BinaryError(f"0x{address:08X} is not inside a loaded section")
        return struct.unpack("<I", b)[0]

    def addresses_of(self, name: str) -> list[int]:
        return [s.address for s in self.by_name.get(name, [])]

    def lookup(self, query: str) -> Function:
        """A function by name or by hex address (0x...)."""
        if query.lower().startswith("0x"):
            try:
                f = self.function_at.get(int(query, 16))
            except ValueError:
                raise BinaryError(f"{query} is not a hex address") from None
            if f is None:
                raise BinaryError(f"no function starts at {query}")
            return f
        hits = [self.function_at[a] for a in self.addresses_of(query) if a in self.function_at]
        if len(hits) != 1:
            where = ", ".join(f"0x{f.address:08X}" for f in hits) or "none"
            raise BinaryError(f"{query!r} names {len(hits)} functions ({where}); use the address")
        return hits[0]


def _elf_sections(data: bytes) -> list[Section]:
    from elftools.elf.elffile import ELFFile

    elf = ELFFile(io.BytesIO(data))
    return [Section(s.name, s["sh_addr"], s["sh_size"], None if s["sh_type"] == "SHT_NOBITS" else s.data())
            for s in elf.iter_sections() if s["sh_addr"]]
