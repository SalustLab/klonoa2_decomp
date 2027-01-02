"""Private single-provider links and shared raw checks for the stage 7 pair."""
import hashlib
import io
import json
import os
import re
import struct
import subprocess
from contextlib import contextmanager
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile

from . import binary, ownership, progress, rebuild, stage6, toolchain
from .compare import COMPILER_MARKERS, R_MIPS_26, R_MIPS_GPREL16
from .gold import READER, authenticated, unredirected
from .ownership import require, section

RECORD = "a25c1a3878c8bec1da99f0dec9f9fccd294e4fefaa4f419a97fda6110ce364dd"
# The approved checker run includes path-dependent debug and preprocessor output.
CHECK = "6b444d1f7cfffadad51b7ab9cbe048657b85254d57507fac9ce71b392f12b780"
INPUTS = "4614a7eaa7b280a26bb17b070524c40b56f2b62cb98fe4911bf8fa16d8cbf509"
BASE = 0x100000
DATA = "../control/data.o"
PC16 = 10


def pin(path, expected):
    data = path.read_bytes()
    require(hashlib.sha256(data).hexdigest() == expected, f"{path}: SHA-256 mismatch")
    return data


def new_run(root, dest):
    folder = root / "local/phase3b-research"
    require(dest.parent.parent == folder and dest.parent.name.startswith("stage3.")
            and dest == dest.resolve(), "expected a fresh local/phase3b-research/stage3.*/run directory")
    dest.mkdir()


def exports(record):
    return {record["symbols"][i][1]: (int(lo, 16), int(hi, 16) - int(lo, 16))
            for i, lo, hi in record["expected_functions"]}


def cut(source, record):
    """One GAS input, two independent sections. Keep local labels local across the cut."""
    lo, hi = (int(x, 16) for x in record["va"])
    calls = {int(pc, 16): (int(target, 16), record["symbols"][i][1])
             for pc, target, i, *_ in record["incoming"]}
    removed = {addr for addr, _ in exports(record).values()}
    removed.update(int(t, 16) for _, _, t, _ in record["control"] if t)
    lines = source.splitlines()
    require(lines[0] == '.section .part.text,"ax"', "unexpected split")
    result = ['.section .pre,"ax"', *lines[1:5]]
    pc = BASE
    tail = "preserved" in record
    labels, targets = set(), {BASE + 8, hi + (4 if tail else 0)}
    for line in lines[5:]:
        if pc == hi and tail:
            require(line.strip() == "nop", "missing preserved terminal padding")
            result.append('.section .post,"ax"')
        if line.startswith("L"):
            require(line == f"L{pc:08X}:" and pc not in labels, f"bad label at {pc:#x}")
            labels.add(pc)
            if pc == hi:
                result.append('.section .post,"ax"')
            if not lo <= pc < hi:
                result.append(line)
            continue
        if not lo <= pc < hi:
            if pc in calls:
                target, name = calls.pop(pc)
                require(line.split() == ["jal", f"L{target:08X}"], f"wrong call at {pc:#x}")
                line = line.replace(f"L{target:08X}", name)
            targets.update(int(t, 16) for t in re.findall(r"\bL([0-9A-F]{8})\b", line))
            result.append(line)
        pc += 4
    require(not calls and {p for p in labels if lo <= p < hi} == removed, "cut labels or calls")
    require(targets <= labels - removed, "dangling reference")
    return "\n".join(result) + "\n"


def assembly(split, record):
    text = (split / "text.s").read_text()
    if "owned" in record:
        return stage6.data_assembly(text, (split / "data.s").read_text())
    source = cut(text, record)
    if "preserved" in record:
        source += stage6.data_source((split / "data.s").read_text(), record["preserved"])
    return source


def script(layout, obj, record):
    require(re.fullmatch(r"/[A-Za-z0-9_./+-]+", str(obj)), "unsafe object selector")
    owned = record.get("owned")
    item = owned or record.get("preserved")
    data = "retained.o" if item else DATA
    extra = "" if item else f' "{DATA}"(.text)'
    lines = ["ENTRY(L00100008)", "PHDRS { retail PT_LOAD FLAGS(7); }", "SECTIONS {",
             f"  _gp = {binary.GP:#x};",
             f'  /DISCARD/ : {{ retained.o(.text){extra}',
             "    *(.data .bss .reginfo .MIPS.abiflags .pdr .gnu.attributes .mdebug) }"]
    for s in layout:
        align = 256 if s.name == ".bss" else s.align
        parts = (f'retained.o(.pre) "{obj}"(.text) retained.o(.post)' if s.name == ".text"
                 else f'"{data}"(.part{s.name})')
        if owned and s.name == ".text":
            parts = f'"{obj}"(.text) retained.o(.part.text)'
        if owned and s.name == ".sdata":
            parts = f'retained.o(.spre) "{obj}"(.sdata) retained.o(.spost)'
        lines.append(f"  {s.name} {s.addr:#x} : ALIGN({align}) {{ base_{s.name[1:]} = .; {parts} }} :retail")
        lines.append(f'  ASSERT(SIZEOF({s.name}) == {s.size:#x}, "size {s.name}")')
    for name, (addr, _) in exports(record).items():
        lines.append(f'  ASSERT({name} == {addr:#x}, "address {name}")')
    if item:
        name = item["name"]
        require(re.fullmatch(r"[A-Za-z_]\w*", name, re.ASCII), "unsafe data symbol")
        lines.append(f'  ASSERT({name} == {int(item["address"], 16):#x}, "address {name}")')
    return "\n".join([*lines, "}", ""])


def check_map(text, obj, layout, record, *, reader=False, second=None):
    """Read Gold's actual input rows, including long names on a separate line."""
    lo, hi = (int(x, 16) for x in record["va"])
    index = record["owned"]["input_section"] if "owned" in record else 1
    require(lo % record["sections"][index][4] == 0, "provider alignment")
    owned = record.get("owned")
    item = owned or record.get("preserved")
    data = "retained.o" if item else DATA
    storage = second or (obj if owned else None)
    expected = []
    for s in layout:
        expected.append((s.name, s.addr, s.size, None))
        if owned and s.name == ".text":
            expected.extend([(".text", BASE, 0, str(obj)), (".part.text", BASE, s.size, "retained.o")])
        elif storage and s.name == ".sdata":
            start = int(item["address"], 16)
            stop = start + item["size"]
            require(s.addr <= start < stop <= s.addr+s.size, "small data cut")
            expected.extend([(".spre", s.addr, start-s.addr, "retained.o"),
                             (".sdata", start, stop-start, str(storage)),
                             (".spost", stop, s.addr+s.size-stop, "retained.o")])
        elif s.name == ".text":
            if second:
                expected.append((".text", BASE, 0, str(second)))
            expected.extend([(".pre", BASE, lo-BASE, "retained.o"), (".text", lo, hi-lo, str(obj)),
                             (".post", hi, BASE+s.size-hi, "retained.o")])
        else:
            expected.append((".part" + s.name, s.addr, s.size, data))
    require(text.count("Memory map") == 1, "missing or duplicate memory map")
    discard, body = text.split("Memory map")
    rows = [row.split() for row in discard.splitlines() if row.strip()]
    require(rows and rows[0] == ["Discarded", "input", "sections"], "missing discard list")
    unused = set()
    for fields in rows[1:]:
        require(len(fields) == 4 and int(fields[1], 16) == int(fields[2], 16) == 0,
                f"unexpected discard: {fields}")
        unused.add((fields[0], fields[3]))
    expected_unused = {(n, f) for f in {"retained.o", data} for n in (".text", ".data", ".bss", ".pdr")}
    expected_unused.update({(".data", str(obj)), (".bss", str(obj))})
    if second:
        expected_unused.update({(".data", str(second)), (".bss", str(second))})
    require(unused == expected_unused and len(rows) == len(unused)+1, "wrong discarded sections")
    actual, names = [], {}
    entry = False
    body, note, trailer = body.partition(".note.gnu.gold-version")
    # Gold's own non-allocated note is the only permitted map fill. Check the
    # generated bytes and each table extent separately from the load partition.
    expected_note = ("0x00000000 0x1c ** note header 0x00000000 0x10 ** fill 0x00000010 0x9 "
                     "** zero fill 0x00000019 0x3")
    meta = " ".join(trailer.split())
    require(note and meta.startswith(expected_note), "missing or changed Gold note")
    meta = meta[len(expected_note):]
    sizes = {note: 28}
    for name in (".symtab", ".strtab", ".shstrtab"):
        label = "symtab" if name == ".symtab" else "string table"
        row = re.match(rf" {re.escape(name)} 0x00000000 (0x[0-9a-f]+) \*\* {label} 0x00000000 \1(?= |$)", meta)
        require(row, f"invalid map metadata {name}")
        sizes[name] = int(row[1], 16)
        meta = meta[row.end():]
    require(not meta, "unexpected trailing map rows")
    body = re.sub(r"^( ?\.\S+)\n +(?=0x)", r"\1 ", body, flags=re.M)
    for row in body.splitlines():
        fields = row.split()
        if not fields:
            continue
        if fields[0].startswith("0x") and len(fields) == 2:
            addr, name = int(fields[0], 16), fields[1]
            if name == "L00100008":
                require(not entry and addr == BASE+8 and actual and actual[-1] == expected[2 if storage else 1], "map entry")
                entry = True
            elif item and name == item["name"]:
                provider = item["section"] if storage else ".part" + item["section"]
                require(actual and actual[-1] in expected and actual[-1][0] == provider
                        and actual[-1][3] == (str(storage) if storage else "retained.o") and name not in names
                        and addr == int(item["address"], 16), "map data provider")
                names[name] = addr
            else:
                require(actual and actual[-1] == expected[1 if owned else 3 if second else 2] and name not in names,
                        f"map provider {name}")
                names[name] = addr
            continue
        require(fields[0].startswith(".") and len(fields) in (3, 4), f"map: {row}")
        actual.append((fields[0], int(fields[1], 16), int(fields[2], 16), fields[3] if len(fields) == 4 else None))
    require(entry and actual == expected, f"map contributions differ: {actual}")
    if item:
        require(names.pop(item["name"], None) == int(item["address"], 16), "missing map data")
    require(names == {name: addr for name, (addr, _) in exports(record).items()} |
            {s[1]: BASE if owned else lo for s in record["symbols"] if not reader and s and s[1] in COMPILER_MARKERS},
            f"map exports differ: {names}")
    return sizes


def check_retained(data, code, record, layout, image=None, *, paired=False):
    """Reconcile all REL fields against decoded retail targets and the two real sections."""
    elf = ELFFile(io.BytesIO(data))
    lo, hi = (int(x, 16) for x in record["va"])
    owned = record.get("owned")
    ranges = ({".part.text": (BASE, BASE + len(code))} if owned else
              {".pre": (BASE, lo), ".post": (hi, BASE + len(code))})
    calls = {int(pc, 16): record["symbols"][i][1] for pc, _, i, *_ in record["incoming"]}
    small = {"base_" + s.name[1:]: s for s in layout if s.flags & 0x10000000}
    tab, table = section(elf, ".symtab")
    syms = list(table.iter_symbols())
    functions = exports(record)
    parts = set()
    if item := owned or record.get("preserved"):
        if paired:
            require(not any(s.name == item["name"] for s in syms), "residual assembly provider")
        if owned:
            imports = [s for s in syms if s.name == item["name"]]
            require(len(imports) == 1 and imports[0]["st_shndx"] == "SHN_UNDEF"
                    and imports[0]["st_info"]["type"] == "STT_NOTYPE" and not imports[0]["st_size"],
                    "retained data fallback")
        for s in layout[1:]:
            payload = image[s.offset:s.offset+s.size] if s.stored else None
            if (owned or paired) and s.name == item["section"]:
                start = int(item["address"], 16) - s.addr
                stop = start + item["size"]
                parts.update((".spre", ".spost"))
                stage6.block(elf, ".spre", s.flags, start, payload[:start])
                stage6.block(elf, ".spost", s.flags, s.size-stop, payload[stop:])
                continue
            name = ".part" + s.name
            parts.add(name)
            stage6.block(elf, name, s.flags, s.size, payload)
            if s.name == item["section"]:
                stage6.definition(elf, item, s, payload)
    for s in syms:
        if s.name in functions:
            require(s["st_shndx"] == "SHN_UNDEF", "assembly provider")
    for sec in elf.iter_sections():
        if sec["sh_flags"] & 2 and sec["sh_size"]:
            require(sec.name in (*ranges, *parts, ".MIPS.abiflags", ".reginfo"), f"orphan {sec.name}")
        if sec["sh_type"] in ("SHT_REL", "SHT_RELA"):
            require(sec.name in {".rel" + n for n in ranges}, f"unexpected relocation section {sec.name}")
    for name, (start, stop) in ranges.items():
        idx, part = section(elf, name)
        _, rel = section(elf, ".rel" + name)
        require(part["sh_type"] == "SHT_PROGBITS" and part["sh_flags"] == 6 and part["sh_addralign"] == 1
                and part["sh_size"] == stop-start, f"assembly extent {name}")
        require(rel["sh_type"] == "SHT_REL" and rel["sh_link"] == tab and rel["sh_info"] == idx
                and rel["sh_entsize"] == 8 and rel["sh_size"] % 8 == 0, f"bad REL {name}")
        fields = {}
        for r in rel.iter_relocations():
            pc = start + r["r_offset"]
            require(pc not in fields and r["r_info_sym"] < len(syms), f"invalid REL at {pc:#x}")
            fields[pc] = r["r_info_type"], syms[r["r_info_sym"]]
        for i, (word,) in enumerate(struct.iter_unpack("<I", part.data())):
            pc = start + 4*i
            final, = struct.unpack_from("<I", code, pc-BASE)
            ins = ownership.instruction(final, pc)
            jump = final >> 26 in (2, 3)
            branch = ins.isBranch() and not rebuild.MASK <= pc < rebuild.MASK + 16
            target = ins.getBranchVramGeneric() if jump or branch else None
            gp = (final >> 21) & 31 == 28 and (final >> 26 == 9 or ins.doesDereference())
            if not (jump or (branch and not start <= target < stop) or gp):
                require(word == final, f"changed assembly at {pc:#x}")
                continue
            require(pc in fields, f"missing relocation at {pc:#x}")
            kind, sym = fields.pop(pc)
            sh = sym["st_shndx"]
            external = sh == "SHN_UNDEF" and sym["st_info"]["bind"] == "STB_GLOBAL" and not sym["st_value"]
            if gp and owned and pc in calls:
                valid = (kind == R_MIPS_GPREL16 and external and sym.name == calls.pop(pc) and not word & 65535
                         and word >> 16 == final >> 16 and binary.GP + stage6.signed(final) == lo)
            elif gp:
                base = small.get(sym.name)
                offset = word & 0xffff
                valid = (kind == R_MIPS_GPREL16 and external and base and offset < base.size
                         and word >> 16 == final >> 16 and base.addr + offset == binary.GP + ins.getProcessedImmediate())
            elif pc in calls:
                valid = (kind == R_MIPS_26 and external and word == 0x0c000000 and sym.name == calls.pop(pc)
                         and target == functions[sym.name][0])
            else:
                provider = ".part.text" if owned else (".pre" if target < lo else ".post")
                addr = ranges[provider][0] + sym["st_value"]
                valid = sh == elf.get_section_index(provider) and not lo <= target < hi
                if jump:
                    valid = (valid and kind == R_MIPS_26 and sym["st_info"]["type"] == "STT_SECTION"
                             and word >> 26 == final >> 26 and addr + ((word & 0x3ffffff) << 2) == target)
                else:
                    valid = (valid and kind == PC16 and addr == target and sym.name == f"L{target:08X}"
                             and word == (final | 0xffff))
            require(valid, f"wrong relocation at {pc:#x}: {kind} {sym.name}")
        require(not fields, f"extra REL in {name}")
    require(not calls, "missing calls")


def check_provider(raw, retail_code, body, record, labels, image=None, *, second=None):
    elf = ELFFile(io.BytesIO(raw))
    idx, text = section(elf, ".text")
    _, table = section(elf, ".symtab")
    lo, hi = (int(x, 16) for x in record["va"])
    start, end = (int(x, 16) for x in record["file"])
    code = text.data()
    owned = record.get("owned")
    require(text["sh_addr"] == BASE and end-start == hi-lo and raw[start:end] == body, "body")
    if owned:
        require(code == retail_code and image[start:end] == body, "data body or retained text")
    else:
        require(text["sh_offset"] + lo-BASE == start and
                code[lo-BASE:hi-BASE] == body == retail_code[lo-BASE:hi-BASE], "body")
    sections = rebuild.sections(raw)
    metadata = {".note.gnu.gold-version": 7, ".strtab": 3, ".shstrtab": 3, ".symtab": 2}
    bases = {}
    for index, s in enumerate(sections[1:], 1):
        if s.flags & 2:
            bases["base_" + s.name[1:]] = (index, s.addr)
        else:
            require(metadata.pop(s.name, None) == s.kind and not s.flags and not s.addr
                    and s.offset >= text["sh_offset"] + len(code) and s.offset + s.size <= elf["e_shoff"],
                    f"unexpected output metadata {s.name}")
    expected = {n: (a, size, "STB_GLOBAL", "STT_FUNC") for n, (a, size) in exports(record).items()}
    # A local name is not an identity. Each object contributes its own
    # labels at its own input .text base, including an empty text section.
    markers = {(s[1], BASE if owned else lo) for s in record["symbols"] if s and s[1] in COMPILER_MARKERS}
    if second:
        markers.update((s[1], BASE) for s in second["symbols"] if s and s[1] in COMPILER_MARKERS)
    found, missing = {}, set(labels)
    bases["_gp"] = ("SHN_ABS", binary.GP)
    if item := owned or record.get("preserved"):
        index, layout = next((i, s) for i, s in enumerate(sections) if s.name == item["section"])
        stage6.definition(elf, item, layout, image[layout.offset:layout.offset+layout.size], linked=True)
        expected[item["name"]] = (int(item["address"], 16), item["size"], "STB_GLOBAL", "STT_OBJECT")
    for i, sym in enumerate(table.iter_symbols()):
        bind, kind = sym["st_info"]["bind"], sym["st_info"]["type"]
        name, addr, size, sh = sym.name, sym["st_value"], sym["st_size"], sym["st_shndx"]
        require((bind == "STB_LOCAL") == (i < table["sh_info"]), f"local partition at {i}")
        require(sym["st_other"]["visibility"] == "STV_DEFAULT", f"visibility {name}")
        if i == 0:
            require(not name and sh == "SHN_UNDEF" and not addr and not size, "null symbol")
        elif (name, addr) in markers:
            require(sh == idx and (bind, kind, size) == ("STB_LOCAL", "STT_NOTYPE", 0), "marker scope")
            markers.remove((name, addr))
        elif name in expected:
            owner = index if item and name == item["name"] else idx
            require(name not in found and sh == owner, f"wrong or duplicate provider {name}")
            found[name] = addr, size, bind, kind
        elif name in missing:
            scope = "STB_GLOBAL" if name == "L00100008" else "STB_LOCAL"
            require(name == f"L{addr:08X}" and sh == idx and not lo <= addr < hi
                    and (bind, kind, size) == (scope, "STT_NOTYPE", 0), f"retained label {name}")
            missing.remove(name)
        else:
            require(bases.pop(name, None) == (sh, addr) and (bind, kind, size) == ("STB_GLOBAL", "STT_NOTYPE", 0),
                    f"unexpected symbol or base {name}")
    require(not markers and not missing and not bases and found == expected, f"incomplete output symbols: {found}")
    if owned:
        return stage6.word_sites(code, lo)
    for name, a, b in record["neighbors"]:
        i, j = int(a, 16)-BASE, int(b, 16)-BASE
        require(code[i:j] == retail_code[i:j] and len(code) >= j, f"neighbor {name}")
    entries = {int(a, 16): (i, int(b, 16)) for i, a, b in record["expected_functions"]}
    calls, flow, _ = ownership.scan(code, BASE, entries, hi, early_return=record.get("source") == "src/hato/ht_bcommon.c")
    providers = {int(pc, 16): found[record["symbols"][i][1]][0] for pc, _, i, *_ in record["incoming"]}
    require(calls == providers and flow == record["control"], "call or internal control flow")
    edges = []
    for i, (word,) in enumerate(struct.iter_unpack("<I", code)):
        pc = BASE + i*4
        if rebuild.MASK <= pc < rebuild.MASK + 16:
            continue
        ins = ownership.instruction(word, pc)
        if not ins.hasDelaySlot():
            continue
        target = ins.getBranchVramGeneric() if ins.isBranch() or ins.isJumpWithAddress() else None
        if lo <= pc < hi or pc in calls or (target is not None and min(pc, target) < lo <= hi <= max(pc, target)):
            site = pc - BASE
            require(code[site:site+8] == retail_code[site:site+8] and site+8 <= len(code), f"edge {pc:#x}")
            slot, = struct.unpack_from("<I", code, site+4)
            edges.append((hex(pc), ins.getOpcodeName(), hex(target) if target else "-",
                          record["symbols"][entries[target][0]][1] if pc in calls else text.name,
                          f"{word:08x}", f"{slot:08x}"))
    return edges


def write_edges(work, edges):
    with io.StringIO() as out:
        print("site\topcode\ttarget\tsymbol_or_section\tword\tslot", file=out)
        for edge in edges:
            print(*edge, sep="\t", file=out)
        return create(work / "edges.tsv", out.getvalue().encode())


def check_raw(raw, retail, control):
    layout = rebuild.sections(retail)
    rebuild.check_link(control, layout)
    if control[52:rebuild.END] != retail[52:rebuild.END]:
        raise rebuild.LayoutError("control program header, padding or stored load bytes")
    if raw[52:rebuild.END] != retail[52:rebuild.END]:
        raise rebuild.LayoutError("mixed program header, padding or stored load bytes")
    if [s for s in rebuild.sections(raw) if s.flags & 2] != [
            s for s in rebuild.sections(control) if s.flags & 2]:
        raise rebuild.LayoutError("allocated section headers differ from control")
    print("Allocated headers and bytes [0x34, 0x2fd188) PASS against control")
    try:
        rebuild.check_link(raw, layout)
    except rebuild.LayoutError as exc:
        count = rebuild.EH.unpack_from(raw)[10]
        raise rebuild.LayoutError(f"raw ELF: {exc} (e_phnum={count}, expected 1)") from exc


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def manifest_row(checksum, path):
    # Match the receiver: even a trailing line break can change which file a row names.
    name = str(path)
    require(name.splitlines() == [name], f"invalid manifest path: {name!r}")
    return f"{checksum}  {name}\n"


def checker_inputs(root, obj=None):
    # Pin the complete input set of the isolated checker reproduction, including
    # compiler components and saved outputs. No compilation in the original cache.
    compiler = toolchain.compiler_dir()
    files = sorted(p for d in ("src", "include") for p in (root / d).rglob("*") if p.is_file())
    files += [root / "tools" / n for n in ("kl2.py", "kl2lib/toolchain.py", "kl2lib/binary.py",
                                           "kl2lib/compare.py", "kl2lib/progress.py",
                                           "matched.tsv", "symbol_addrs_all.txt")]
    rows = [(p, p.relative_to(root)) for p in files]
    rows.extend((p, "cc/" + str(p.relative_to(compiler))) for p in sorted(compiler.rglob("*")) if p.is_file())
    if obj is not None:
        rows.extend((p, p.name) for p in (obj.with_suffix(".i"), obj.with_suffix(".s")))
    return "".join(manifest_row(digest(p), key) for p, key in rows)


def identity(st):
    return st.st_dev, st.st_ino, st.st_ctime_ns, st.st_mtime_ns


def snapshot(paths):
    """Bind each digest to a file identity, even for byte-identical replacements."""
    result = {}
    for path in paths:
        st = path.stat()
        result[path] = digest(path), *identity(st)
    return result


def recheck(saved):
    for path, value in snapshot(saved).items():
        require(value == saved[path], f"changed file: {path}")


def manifest(saved):
    return "".join(manifest_row(value[0], path) for path, value in saved.items())


def witness(path, expected=None):
    """Check generated files separately from external inputs (which may have hard links)."""
    require(unredirected(path) and path.is_file() and path.stat().st_nlink == 1,
            f"missing or redirected evidence: {path}")
    value = snapshot([path])[path]
    st = path.lstat()
    require(st.st_nlink == 1 and value[1:] == identity(st),
            f"changed file: {path}")
    if expected is not None:
        require(value[0] == hashlib.sha256(expected).hexdigest(), f"changed file: {path}")
    return value


def create(path, data):
    require(unredirected(path.parent) and not path.exists() and not path.is_symlink(),
            f"pre-existing or redirected evidence: {path}")
    with path.open("xb") as stream:
        stream.write(data)
        st = os.fstat(stream.fileno())
    value = witness(path, data)
    require(value[1:3] == (st.st_dev, st.st_ino), f"changed file: {path}")
    return value


def inventory(folder, saved, subdirs=(), *, metadata_only=False):
    require(folder.is_dir() and unredirected(folder), f"missing or redirected directory: {folder}")
    expected = {p for p in saved if p.parent == folder}
    difference = (expected | set(subdirs)) ^ set(folder.iterdir())
    if difference:
        raise ValueError(f"unexpected or missing evidence: {min(difference)}")
    for path in expected:
        if metadata_only:
            st = path.lstat()
            require(st.st_nlink == 1 and identity(st) == saved[path][1:], f"changed file: {path}")
        else:
            require(witness(path) == saved[path], f"changed file: {path}")


def control_build(retail, symbols, split, control):
    split.mkdir()
    files = rebuild.extract(retail, symbols, split)
    saved = {split / name: witness(split / name, files[name]) for name in sorted(files)}
    inventory(split, saved)
    produced = {}

    def observe(*paths, expected=None):
        # Stamp BOTH linker outputs before spending time reading either one.
        initial = {p: identity(p.lstat()) for p in paths}
        for path in paths:
            value = witness(path, expected)
            require(value[1:] == initial[path], f"changed file: {path}")
            produced[path.name] = value

    control.mkdir()
    rebuild.build(split, control, observe=observe)
    require(produced.keys() == set(rebuild.OUTPUTS), "incomplete BFD production")
    for name in sorted(rebuild.OUTPUTS):
        path = control / name
        value = witness(path)
        # Promotion from rebuild's temporary directory changes ctime only.
        prior = produced[name]
        require(value[:3] == prior[:3] and value[4] == prior[4], f"changed file: {path}")
        saved[path] = value
    inventory(split, saved)
    inventory(control, saved)
    require(rebuild.validate(retail, control) == 0, "control failed")
    inventory(control, saved)
    return saved


@contextmanager
def products(work, inputs=None):
    """Only publish a complete manifest after all validators have returned."""
    dest = work.parent / "after.sha256"
    for path in (dest, work / "edges.tsv"):
        require(not path.exists() and not path.is_symlink(), f"pre-existing evidence: {path}")
    paths = [work / n for n in ("mixed.map", "mixed.elf", "gold.log", "commands.jsonl")]
    require(all(p.is_file() and p.resolve() == p and p.stat().st_nlink == 1 for p in paths),
            "missing or redirected link product")
    saved = snapshot(paths)
    yield saved
    require(work / "edges.tsv" in saved, "missing transfer report")
    tmp = dest.with_suffix(".tmp")
    stamp = create(tmp, manifest(saved).encode())
    if inputs is not None:
        root = work.parent
        folders = (root / "split", root / "control", work)
        recheck({p: v for p, v in inputs.items() if root not in p.parents})
        evidence = inputs | saved | {tmp: stamp}
        for folder in folders:
            inventory(folder, evidence)
        inventory(root, evidence, folders)
        # Detect changes during the slower content checks, including changes
        # to the control while reading the mixed products.
        for folder in folders:
            inventory(folder, evidence, metadata_only=True)
        inventory(root, evidence, folders, metadata_only=True)
    else:
        recheck(saved)
    tmp.rename(dest)


def gold_args(gold, obj, record=None):
    return [gold, "-m", "elf32ltsmip", "-EL", "-z", "max-page-size=4096",
            "--fatal-warnings", "--version-script", "local.ver", "-T", "mixed.ld",
            "-Map=mixed.map", "-o", "mixed.elf", "retained.o", obj] + ([] if record and ("preserved" in record or "owned" in record) else [DATA])


def execute(work, name, args, previous=None, **options):
    if name == "gold":
        for filename in ("mixed.map", "mixed.elf", "gold.log"):
            path = work / filename
            require(not path.exists() and not path.is_symlink(), f"pre-existing link product: {path}")
    log = work / "commands.jsonl"
    if previous is not None:
        prefix, stamp = previous
        require(witness(log) == stamp, f"changed file: {log}")
    else:
        prefix = b""
        require(not log.exists() and not log.is_symlink(), f"pre-existing evidence: {log}")
    run = subprocess.run(args, cwd=work, capture_output=True, **options)
    diagnostic = create(work / (name + ".log"), run.stdout + run.stderr)
    row = (json.dumps({"argv": list(map(str, args)), "exit": run.returncode}) + "\n").encode()
    if previous is not None:
        require(witness(log) == stamp, f"changed file: {log}")
        with log.open("r+b") as stream:
            st = os.fstat(stream.fileno())
            require((st.st_dev, st.st_ino) == stamp[1:3] and stream.read() == prefix, f"changed file: {log}")
            stream.write(row)
        current = witness(log, prefix + row)
        require(current[1:3] == stamp[1:3], f"changed file: {log}")
    else:
        current = create(log, row)
    if run.returncode or run.stderr or run.stdout:
        raise rebuild.LayoutError(f"{name} exit {run.returncode} or diagnostics, see {work}/{name}.log")
    return (prefix + row, current), diagnostic


def experiment(root, gold, check, out, candidate=None):
    gold = gold.absolute()
    dest = out.absolute()
    with authenticated(gold):
        if candidate:
            research = root / "local/phase3b-research"
            require(dest == dest.resolve() and dest.parent.parent.parent == research
                    and dest.parents[1].name.startswith("stage3.stage6."), "expected private stage 6 directory")
            dest.mkdir()
        else:
            new_run(root, dest)
    split, control, work = dest / "split", dest / "control", dest / "mixed"
    work.mkdir()
    tools = root / "tools"
    retail = root / "game" / binary.RETAIL_NAME
    symbols, ledger = tools / "symbol_addrs_all.txt", tools / "matched.tsv"
    source_name, record_hash, checker_hash = (stage6.CASES[candidate] if candidate
                                               else (ownership.SOURCE, RECORD, INPUTS))
    path = tools / ((candidate or "drawof") + ".json")
    evidence = pin(path, record_hash)
    record = json.loads(evidence)
    if candidate:
        stage6.report_path(check)
    row, = (t for t in json.loads(pin(check, CHECK)) if t["source"] == source_name)
    obj = Path(row["object"])
    require(obj.name == record["object"] and obj.resolve() == obj, "checker path")
    require([(f["symbol"], int(f["address"], 16), f["size"], f["status"], f["inline_asm"])
             for f in row["functions"]] == [(n, a, s, "EXACT", False) for n, (a, s) in exports(record).items()],
            "checker results")
    require(obj.is_file(), f"missing required provider: {obj}")
    admitted = snapshot([obj, check, path])
    original = pin(obj, record["object_sha256"])
    checker = dest / "checker.sha256"
    check_stamp = create(checker, checker_inputs(root, obj).encode())
    pin(checker, checker_hash)
    inputs = snapshot([retail, symbols, ledger, path, check.resolve(), obj, gold])
    inputs[checker] = check_stamp
    inputs.update(snapshot(map(Path, rebuild.PINS)))
    inputs.update(control_build(retail, symbols, split, control))
    image = rebuild.reference(retail)
    phase = (control / "text.o").read_bytes()
    derive = stage6.derive if candidate else ownership.derive
    observed = derive(original, image, phase, progress.read_ledger(ledger), binary.load_symbols(symbols), source_name)
    ownership.compare_record(evidence, observed)
    print("Static ownership PASS", obj, observed["object_sha256"])
    layout = [s for s in rebuild.sections(image) if s.loaded]
    code = image[layout[0].offset:layout[0].offset + layout[0].size]
    elf = ELFFile(io.BytesIO(original))
    source = assembly(split, record)
    if "owned" in record:
        body = stage6.word(elf, record["owned"])
    elif candidate:
        body, _ = stage6.relocate(elf, record["preserved"])
    else:
        body = section(elf, ".text")[1].data()
    labels = set(re.findall(r"^(L[0-9A-F]{8}):$", source, re.M))
    generated = {"retained.s": source.encode(), "mask.bin": (split / "mask.bin").read_bytes(),
                 "mixed.ld": script(layout, obj, record).encode(),
                 "local.ver": b"{ local: gcc2_compiled.; __gnu_compiled_c; };\n"}
    assembled = {work / name: create(work / name, data) for name, data in generated.items()}
    inventory(work, assembled)
    commands, diagnostic = execute(
        work, "as", [rebuild.AS, "-EL", "-march=r5900", "-mabi=eabi", "-mgp64", "-mno-fix-r5900",
                     "--fatal-warnings", "-o", "retained.o", "retained.s"])
    assembled[work / "as.log"] = diagnostic
    retained = (work / "retained.o").read_bytes()
    assembled[work / "retained.o"] = witness(work / "retained.o", retained)
    check_retained(retained, code, record, layout, image)
    print("Retained assembly and REL PASS")
    log = work / "commands.jsonl"
    inputs.update(sorted(assembled.items()))
    inventory(control, inputs)
    inventory(work, inputs | {log: commands[1]})
    recheck(inputs)
    before = dest / "before.sha256"
    inputs[before] = create(before, manifest(inputs).encode())
    recheck(admitted)
    pin(obj, record["object_sha256"])
    pin(check, CHECK)
    pin(path, record_hash)
    require(checker_inputs(root, obj).encode() == pin(checker, checker_hash), "checker inputs changed")
    with authenticated(gold) as fd:
        inventory(control, inputs)
        inventory(work, inputs | {log: commands[1]})
        commands, diagnostic = execute(work, "gold", gold_args(gold, obj, record), commands,
                                       executable=f"/proc/self/fd/{fd}", pass_fds=(fd,), env={"LC_ALL": "C"})
    with products(work, inputs) as linked:
        require(linked[log] == commands[1], f"changed file: {log}")
        require(linked[work / "gold.log"] == diagnostic, "changed Gold diagnostics")
        inventory(control, inputs)
        recheck(inputs)
        raw = (work / "mixed.elf").read_bytes()
        sizes = check_map((work / "mixed.map").read_text(), obj, layout, record, reader=inputs[gold][0] == READER)
        nonload = [s for s in rebuild.sections(raw)[1:] if not s.flags & 2]
        require([(s.name, s.size) for s in nonload] == list(sizes.items())
                and all(s.offset >= rebuild.END for s in nonload), "map / raw metadata mismatch")
        print("Map PASS")
        edges = check_provider(raw, code, body, record, labels, image)
        linked[work / "edges.tsv"] = write_edges(work, edges)
        print(f"Provider, neighbors and {len(edges)} transfers PASS")
        check_raw(raw, image, (control / "linked.elf").read_bytes())
        require(checker_inputs(root, obj).encode() == pin(checker, checker_hash), "checker inputs changed")
    print("Stage 6 raw ELF PASS" if candidate else "Stage 3 raw ELF PASS")


def run(root, gold, check, out, candidate=None):
    try:
        experiment(root, gold, check, out, candidate)
    except (ValueError, ELFError, progress.LedgerError, struct.error) as exc:
        raise rebuild.LayoutError(f"stage {6 if candidate else 3}: {exc}") from exc
