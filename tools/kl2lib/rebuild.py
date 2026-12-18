"""Offline assembly baseline for SLUS_201.51. See docs/toolchain.md, Phase 3A."""
import hashlib
import json
import struct
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory
from typing import NamedTuple

import rabbitizer

from kl2lib import binary

# Ubuntu noble amd64 binutils-mips-linux-gnu 2.42-2ubuntu1cross5, external tools only.
AS = "/usr/bin/mips-linux-gnu-as"
LD = "/usr/bin/mips-linux-gnu-ld.bfd"
PINS = {
    AS: "f93b44ae7ab70c91f757e1af36f3e23c9ac80f09085fb8b6c6b4c983dd76bf79",
    LD: "736965c24a79202cfe30c9b6740fe539a36f9d7d28c93244e4ffe26872d1aaf5",
    "/usr/lib/x86_64-linux-gnu/libbfd-2.42-mips.so":
        "0ca3a6304d3a9222c2cfa32586d383f787318d1fc3453c11e38a34a23d9afc30",
    "/usr/lib/x86_64-linux-gnu/libopcodes-2.42-mips.so":
        "c33f17b63da7e9e2b9be1df990c3e05999b27a9d476e94f44c2c47a3d24af7b8",
    "/usr/lib/x86_64-linux-gnu/libctf-mips.so.0":
        "2bc3d446ab219fe94a281ec7a3ab4f2ef27ab1425f00722cedf1c689c1839ea3",
}
EH = struct.Struct("<16sHHIIIIIHHHHHH")
PH = struct.Struct("<8I")
SH = struct.Struct("<10I")
LOAD = PH.pack(1, 0x1000, 0x100000, 0x100000, 0x2fc188, 0x565a44, 7, 0x1000)
START, END = 0x1000, 0x2fd188
SHOFF = 0x30ec14
MASK = 0x3154a0  # 16 bytes of repeated halfword masks embedded in .text
OUTPUTS = ("text.o", "data.o", "linked.elf", "link.map", binary.RETAIL_NAME)


class LayoutError(Exception):
    """Link or file layout inconsistent with the target."""


class Section(NamedTuple):
    name: str
    kind: int
    flags: int
    addr: int
    offset: int
    size: int
    link: int
    info: int
    align: int
    entsize: int

    @property
    def loaded(self):
        return bool(self.flags & 2) and self.size != 0

    @property
    def stored(self):
        return self.kind != 8 and self.size != 0


def sections(image):
    """Read raw ELF32 fields, including the processor-specific DVP types."""
    header = EH.unpack_from(image)
    table, count, names = header[6], header[-2], header[-1]
    if count > 64 or names >= count or table + count * SH.size > len(image):
        raise LayoutError("invalid section table")
    rows = list(SH.iter_unpack(image[table:table + count * SH.size]))
    start, size = rows[names][4:6]
    strings = image[start:start + size]
    return [Section(strings[n:].split(b"\0", 1)[0].decode("ascii"), *fields) for n, *fields in rows]


def reference(path):
    data = path.read_bytes()
    binary.check_retail(data, path)
    return data


def regions(layout):
    """Partition the file in physical order. NOBITS occupies no file range."""
    end = EH.size + PH.size
    for i, sec in sorted(enumerate(layout), key=lambda pair: pair[1].offset):
        if not sec.stored:
            continue
        if sec.offset < end or sec.offset + sec.size > SHOFF:
            raise LayoutError(f"overlap or out of bounds: {sec.name}")
        if sec.offset > end:
            yield end, sec.offset, None
        end = sec.offset + sec.size
        yield sec.offset, end, i
    if end < SHOFF:
        yield end, SHOFF, None


def instruction(word, pc, small, labels):
    ins = rabbitizer.Instruction(word, pc, rabbitizer.InstrCategory.R5900)
    ins.flag_r5900UseDollar = rabbitizer.TrinaryValue.TRUE
    if ins.isBranch() or ins.isJumpWithAddress():
        target = ins.getBranchVramGeneric()
        labels.add(target)
        return ins.disassemble(f"L{target:08X}")
    if (word >> 21) & 31 == 28 and (word >> 26 == 9 or ins.doesDereference()):
        address = binary.GP + ins.getProcessedImmediate()
        for sec in small:
            if sec.addr <= address < sec.addr + sec.size:
                return ins.disassemble(f"%gp_rel(base_{sec.name[1:]}+{address - sec.addr:#x})")
        raise LayoutError(f"unknown GP reference at {pc:#x}")
    text = ins.disassemble()
    op = ins.getOpcodeName()
    if op in ("div", "divu"):
        return f"{op} $0, {text.split(None, 1)[1]}"  # two operands expand to a macro
    if op == "cvt.w.s":
        return text.replace(op, "trunc.w.s")
    if op == "vsqrt":
        # GAS vsqrt sets bit 21. The EE code leaves it clear.
        return f"c2 {word & 0x1ffffff:#x}  # {text}"
    if text.startswith("."):
        raise LayoutError(f"undecoded instruction at {pc:#x}")
    return text


def assembly(code, layout, symbols):
    base = layout[1].addr
    small = [s for s in layout if s.flags & 0x10000000]
    labels = {s.address for s in binary.load_symbols(symbols) if s.is_func}
    lines = []
    config = rabbitizer.config
    saved = config.pseudos_enablePseudos, config.regNames_namedRegisters, config.toolchainTweaks_gnuMode
    try:
        config.pseudos_enablePseudos = config.regNames_namedRegisters = config.toolchainTweaks_gnuMode = False
        for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
            pc = base + i * 4
            if pc == MASK:
                lines.append('    .incbin "mask.bin"')
            elif not MASK < pc < MASK + 16:
                lines.append("    " + instruction(word, pc, small, labels))
            else:
                lines.append("")
    finally:
        config.pseudos_enablePseudos, config.regNames_namedRegisters, config.toolchainTweaks_gnuMode = saved
    for pc in labels:
        if base <= pc < base + len(code):
            i = (pc - base) // 4
            lines[i] = f"L{pc:08X}:\n{lines[i]}"
    return '\n'.join(['.section .part.text,"ax"', '.set noreorder', '.set noat', '.set nomacro',
                      '.globl L00100008', *lines, ''])


def extract(elf, symbols, dest):
    data = reference(elf)
    if hashlib.sha256(Path(rabbitizer.__file__).read_bytes()).hexdigest() != \
            "a23001669800203009416ecf6561253b14f215c82a36e31e98e3f1cce83dd0c7":
        raise OSError("unexpected Rabbitizer binary, see docs/toolchain.md")
    layout = sections(data)
    script = ["ENTRY(L00100008)", "PHDRS { retail PT_LOAD FLAGS(7); }", "SECTIONS {",
              f"    _gp = {binary.GP:#x};",
              "    /DISCARD/ : { *(.text .data .bss .reginfo .MIPS.abiflags .pdr .gnu.attributes) }"]
    parts = []
    files = {}
    for sec in layout:
        if not sec.loaded:
            continue
        name = sec.name
        # The retail .bss header claims 32 KiB, incompatible with its actual VMA.
        alignment = 256 if name == ".bss" else sec.align
        script.append(f"    {name} {sec.addr:#x} : ALIGN({alignment}) "
                      f"{{ base_{name[1:]} = .; *(.part{name}) }} :retail")
        if name == ".text":
            continue
        kind = "progbits" if sec.stored else "nobits"
        parts.append(f'.section .part{name},"{sec.flags:#x}",@{kind}')
        parts.append(f'.incbin "{name[1:]}.bin"' if sec.stored else f".space {sec.size}")
    for start, end, i in regions(layout):
        block = data[start:end]
        if i is None:
            if any(block):
                raise LayoutError(f"nonzero padding at {start:#x}")
        elif i == 1:
            at = MASK - layout[i].addr
            files["mask.bin"] = block[at:at + 16]
            files["text.s"] = assembly(block, layout, symbols).encode()
        elif layout[i].loaded:
            files[layout[i].name[1:] + ".bin"] = block
        elif layout[i].name != ".shstrtab":
            files[f"section{i:02}.bin"] = block
    files["retail.ld"] = "\n".join([*script, "}", ""]).encode()
    files["data.s"] = "\n".join([*parts, ""]).encode()
    files["layout.json"] = (json.dumps([s._asdict() for s in layout], indent=2) + "\n").encode()
    dest.mkdir(parents=True, exist_ok=True)
    for name, content in files.items():
        path = dest / name
        if path.exists():
            if path.read_bytes() != content:
                raise LayoutError(f"refusing to overwrite edited input {path}")
        else:
            with path.open("xb") as f:
                f.write(content)
    print(f"{dest}: {(layout[1].size - 16) // 4} instruction slots, 16 embedded data bytes")
    return files


def check_link(raw, layout):
    if len(raw) < END or raw[EH.size:EH.size + PH.size] != LOAD:
        raise LayoutError("PT_LOAD layout")
    header = EH.unpack_from(raw)
    if (header[0] != b"\x7fELF\x01\x01\x01" + bytes(9) or header[1:6] != (2, 8, 1, 0x100008, 52)
            or header[7:12] != (0x20924001, 52, 32, 1, 40)):
        raise LayoutError("ELF header or entry")
    linked = [s for s in sections(raw) if s.loaded]
    expected = [s for s in layout if s.loaded]
    if len(linked) != len(expected):
        raise LayoutError("allocated section count")
    for got, want in zip(linked, expected):
        if got[:4] != want[:4] or got.size != want.size or (want.stored and got.offset != want.offset):
            raise LayoutError(f"layout {want.name}: got {got}")
        if got.align != (256 if want.name == ".bss" else want.align):
            raise LayoutError(f"alignment {want.name}: got {got.align}")


def package(src, raw, layout):
    """Serialize stripped ELF metadata around an unmodified, independently linked segment."""
    check_link(raw, layout)
    names = bytearray(b"\0.symtab\0.strtab\0.shstrtab\0")
    table = bytearray()
    for i, sec in enumerate(layout):
        pos = 0
        if sec.name == ".shstrtab":
            pos = names.index(b".shstrtab")
        elif i:
            pos = len(names)
            names.extend(sec.name.encode("ascii") + b"\0")
        table.extend(SH.pack(pos, *sec[1:]))
    header = list(EH.unpack_from(raw))
    header[6], header[-2], header[-1] = SHOFF, len(layout), len(layout) - 1
    image = bytearray(EH.pack(*header))
    image.extend(raw[EH.size:END])  # program header, leading padding and all of PT_LOAD
    for start, end, i in regions(layout):
        if end <= END:
            continue
        if start != len(image):
            raise LayoutError(f"unexpected offset {start:#x}")
        if i is None:
            image.extend(bytes(end - start))
        elif layout[i].name == ".shstrtab":
            image.extend(names)
        else:
            image.extend((src / f"section{i:02}.bin").read_bytes())
        if len(image) != end:
            raise LayoutError(f"wrong length at {start:#x}")
    return image + table


def clean(dest):
    for name in OUTPUTS:
        (dest / name).unlink(missing_ok=True)


def build(src, dest, *, observe=None):
    """No reference ELF argument. All code and allocated data must pass through as and ld."""
    for path, expected in PINS.items():
        if hashlib.sha256(Path(path).read_bytes()).hexdigest() != expected:
            raise OSError(f"{path}: unexpected SHA-256, see docs/toolchain.md")
    layout = [Section(**row) for row in json.loads((src / "layout.json").read_text())]
    dest.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest) as tmp:
        work = Path(tmp).resolve()
        for part in ("text", "data"):
            subprocess.run([AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
                            "--fatal-warnings", "-o", work / (part + ".o"), part + ".s"], cwd=src, check=True)
            if observe:
                observe(work / (part + ".o"))
        subprocess.run([LD, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096", "--fatal-warnings",
                        "-T", src.resolve() / "retail.ld", "-Map=link.map", "-o", "linked.elf", "text.o", "data.o"],
                       cwd=work, check=True)
        if observe:
            observe(work / "linked.elf", work / "link.map")
        result = package(src, (work / "linked.elf").read_bytes(), layout)
        try:
            with (work / binary.RETAIL_NAME).open("xb") as package_file:
                package_file.write(result)
        except FileExistsError as exc:
            raise LayoutError(f"pre-existing package: {exc.filename}") from exc
        if observe:
            observe(work / binary.RETAIL_NAME, expected=result)
        for name in OUTPUTS:
            target = dest / name
            if observe and (target.exists() or target.is_symlink()):
                raise LayoutError(f"pre-existing control product: {target}")
            (work / name).replace(target)
    print(f"{dest / binary.RETAIL_NAME}: {len(result)} bytes, SHA-1 {hashlib.sha1(result).hexdigest()}")


def text_kind(offset, expected, actual):
    """Classify changed fields, without assuming why they changed or masking them."""
    if MASK <= offset - START + 0x100000 < MASK + 16:
        return "data .text"
    pos = offset & ~3
    a = int.from_bytes(expected[pos:pos + 4], "little")
    b = int.from_bytes(actual[pos:pos + 4], "little")
    if a >> 26 in (2, 3) and a >> 26 == b >> 26:
        return "relocation R_MIPS_26 .text"
    if (a >> 21) & 31 == 28 and (a >> 26 == 9 or a >> 26 >= 32) and a >> 16 == b >> 16:
        return "relocation R_MIPS_GPREL16 .text"
    return "code .text"


def ranges(layout, candidate):
    """Walk the trusted file map. Never use candidate offsets to decide which bytes matter."""
    yield 0, 7, "metadata ELF identification", True
    yield 7, 16, "metadata ELF ABI and padding", False
    yield 16, EH.size, "metadata ELF header", True
    yield EH.size, EH.size + 28, "layout PT_LOAD", True
    yield EH.size + 28, EH.size + PH.size, "alignment PT_LOAD", True
    for start, end, i in regions(layout):
        if i is None:
            yield start, end, "padding", START <= start < END
            continue
        sec = layout[i]
        if sec.name == ".text":
            kind = "code"
        elif sec.name in (".vutext", ".vudata") or sec.name.startswith(".DVP."):
            kind = "opaque"
        else:
            kind = "data" if sec.loaded else "metadata"
        yield start, end, f"{kind} {sec.name}", sec.loaded
    for i, sec in enumerate(layout):
        start = SHOFF + SH.size * i
        # A zero-size section can grow, and a non-allocated section can acquire SHF_ALLOC.
        allocated = bool(sec.flags & 2 or (start + 8 < len(candidate) and candidate[start + 8] & 2))
        yield start, start + 32, f"layout {sec.name or 'NULL'}", allocated
        yield start + 32, start + 36, f"alignment {sec.name}", allocated
        yield start + 36, start + SH.size, f"metadata {sec.name}", allocated


def report(expected, candidate, start, end, kind, prefix=""):
    changed = {}
    for offset in range(start, min(end, len(candidate))):
        if candidate[offset] != expected[offset]:
            label = text_kind(offset, expected, candidate) if kind == "code .text" else kind
            first, count = changed.get(label, (offset, 0))
            changed[label] = first, count + 1
    for label, (first, count) in changed.items():
        print(f"{prefix}{label}: {count} bytes, first file offset {first:#x}, "
              f"{expected[first]:02x} -> {candidate[first]:02x}")
    if len(candidate) < end:
        print(f"{prefix}{kind}: missing bytes at {max(start, len(candidate)):#x}")


def compare(elf, candidate, linked=None):
    expected = reference(elf)
    layout = sections(expected)
    level_a = True
    if linked is not None:
        try:
            check_link(linked, layout)
        except (LayoutError, ValueError, struct.error) as e:
            print(f"linked.elf: {e}")
            level_a = False
    for start, end, kind, loaded in ranges(layout, candidate):
        target = expected[start:end]
        if linked is not None and START <= start < END and linked[start:end] != target:
            report(expected, linked, start, end, kind, "linked.elf: ")
            level_a = False
        if candidate[start:end] != target:
            report(expected, candidate, start, end, kind)
            if loaded:
                level_a = False
    if len(candidate) != len(expected):
        print(f"size: expected {len(expected)}, got {len(candidate)}")
    digest = hashlib.sha1(candidate).hexdigest()
    level_b = candidate == expected and digest == binary.RETAIL_SHA1
    print(f"A {'PASS' if level_a else 'FAIL'} (PT_LOAD and allocated sections)")
    print(f"B {'PASS' if level_b else 'FAIL'} ({len(candidate)} bytes, SHA-1 {digest})")
    return 0 if level_a and level_b else 1


def validate(elf, dest):
    return compare(elf, (dest / binary.RETAIL_NAME).read_bytes(), (dest / "linked.elf").read_bytes())
