# Toolchain, target executable and environment

Read this before you set up a machine, touch compiler flags or headers, or handle the disc image.
Values marked "measured" were checked on 2026-12-03 unless dated separately below.

## Target executable

| Item | Value |
|---|---|
| Game | Klonoa 2: Lunatea's Veil, NTSC-U (SLUS-20151); volume `KLONOA2US`, NAMCO LIMITED, created 2001-05-29 |
| `SYSTEM.CNF` | `BOOT2 = cdrom0:\SLUS_201.51;1`, `VER = 1.00`, `VMODE = NTSC` |
| Executable | `SLUS_201.51`, 3,208,684 bytes, SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`, MD5 `3dfe8066a57a597429a5e39d8a8eed9a` |
| Disc image used here | 1,302,233,088 bytes, SHA-1 `d46e0e090f33c324c691ccbadc3cc1b16f405b8a` (other dumps of the same disc may differ; only the executable's hash is checked) |
| ELF | MIPS little-endian `ET_EXEC`, entry 0x00100008, one `PT_LOAD` at 0x00100000, stripped (no symbols) |
| `$gp` | 0x003FE070, formed in a0 at 0x00100048 and copied to gp at 0x0010005C |
| Game IOP module | `M/KL2.IRX`, 145,640 bytes, SHA-1 `16441f1ba02d5fbe5bf0a886bdf083adf6ea408f`; its source is `iop/` |

### NTSC-U file map (Phase 3A)

Measured on 2026-12-11 with `readelf -WhlS game/SLUS_201.51`, `od` and
`python3 tools/kl2build.py extract`. The latter writes every section header with sh_name resolved
to `local/phase3a/split/layout.json`, including all 47 overlay names. All offsets, addresses, sizes,
alignments and gaps in the table are hexadecimal. Gaps count zero file bytes before the next stored
region. NOBITS offsets are header values only.

ELF32 little-endian, System V, machine 8, flags `0x20924001` (noreorder, 5900, EABI64, MIPS III).
The 0x34-byte ELF header precedes one 0x20-byte program header at 0x34, then 0xFAC zero bytes.
The RWE `PT_LOAD` has file offset 0x1000, VMA and physical address 0x100000, alignment 0x1000,
file size 0x2FC188 and memory size 0x565A44. Within its file range, VA = offset + 0xFF000.
The memory extent ends at 0x665A44. No section carries symbols or relocations in this stripped ELF.

| Index | Section in file order | VA | Offset | Size | Align | Flags | Gap after |
|---|---|---|---|---|---|---|---|
| 1 | .text | 100000 | 1000 | 22DF14 | 40 | AX | EC |
| 2 | .vutext | 32E000 | 22F000 | 3870 | 100 | AX | 90 |
| 4 | .data | 331900 | 232900 | AA314 | 40 | WA | EC |
| 5 | .vudata | 3DBD00 | 2DCD00 | E700 | 100 | WA | 0 |
| 6 | .rodata | 3EA400 | 2EB400 | BB30 | 10 | A | 50 |
| 7 | .gcc_except_table | 3F5F80 | 2F6F80 | 94 | 4 | WA | 6C |
| 8 | .lit4 | 3F6080 | 2F7080 | 41E0 | 4 | WA+GP | 20 |
| 9 | .sdata | 3FA280 | 2FB280 | 1F08 | 80 | WA+GP | 7C outside LOAD |
| 10 | .sbss | 3FC200 | 2FD200 | 6FC | 10 | WA+GP | NOBITS |
| 11 | .bss | 3FC900 | 2FD204 | 269144 | 8000 | WA | NOBITS |
| 12 | .vubss | 665A44 | 2FD204 | 0 | 1 | WA | NOBITS |
| 3 | .reginfo | 331870 | 2FD204 | 18 | 4 | none | 0 |
| 13 | .DVP.ovlytab | 665A44 | 2FD21C | 234 | 4 | W | 0 |
| 14 | .DVP.ovlystrtab | 665A44 | 2FD450 | 689 | 1 | W | 0 |
| 15–61 | .DVP.overlay.* | 0 | 2FDAD9 | 10A28 total | 1 | WX | 0 |
| 62 | .shstrtab | 0 | 30E501 | 711 | 1 | none | 2 |

The table at 0x30EC14 holds 63 × 0x28 bytes, starting with a null record and ending at EOF.
The shared offsets of NOBITS records consume no bytes. The non-allocated `.reginfo` actually lives
after the segment despite its VA. Its fields include mask 0xB00001FE and GP 0x003FE070
(`readelf -x .reginfo`). GP flags above mean 0x10000000 in addition to WA.

**VU and overlays.** Reading `section13.bin` as 47 little-endian triples (`struct.iter_unpack("<3I", ...)`)
gives a name address in `.DVP.ovlystrtab` (subtract 0x665A44), an address in `.vudata` (36 entries)
or `.vutext` (11), and a value of 0, 0x800, 0x1000 or 0x1800 (26, 16, 4, 1 entries).
All names agree in order with sections 15–61. The table type is 0x7FFFF420, link 14, stride 12.
Each 0x7FFFF421 overlay section consists of one repeated byte, varying by section. None equals
the corresponding range at the second address. Treat their contents and the meaning of the third
field as opaque. The build keeps the two VU regions and these 49 non-allocated sections separate.

**Startup and boundaries.** Inspect `python3 tools/kl2.py asm` with `_start`, `main`, `__main` and
`__do_global_ctors`. Two zero words precede the entry. The startup loop stores zero quadwords from
0x3FC200, comparing the current pointer with 0x665A44 before the delay-slot increment. At 0x100048
it finishes constructing 0x3FE070 in a0 and at 0x10005C copies a0 to gp. Syscalls 0x3C and 0x3D
precede calls to the map's InitThread, FlushCache and main (0x1A2E20), then a jump to Exit.
At 0x1A2E38 main calls __main, which guards a jump to __do_global_ctors with a word at 0x661AD0.
`od -Ax -tx4 -j 0x232918 -N 108 game/SLUS_201.51` shows the count 20 at VA 0x331918 and
pointers at 0x33191C..0x331968. The loop calls them in reverse, starting with reg_frame
(0x1000C8). A zero follows, then a count of 3 at 0x331970 and three pointers ending in dereg_frame.

The map places startup and frame helpers before abGetKlonoa at 0x100130, randMT game code through
GetNormalDistribution at 0x2FD758, then unnamed functions before sceGsResetGraph at 0x2FF760.
Further anchors include sceVu0DivVector (0x304CB0), __ieee754_log (0x307AD8), sceMpegInit
(0x311F98), __divdi3 (0x318AA0), dpadd (0x31AE38), memcpy (0x31FDB0), InitThread (0x328D38)
and memcmp (0x32DE78). These are **inferences about provenance** from
`tools/symbol_addrs_all.txt` and calls. The exact game/library cut and archive membership remain
unknown. All of .text stays in scope for both the build and the existing function denominator.

Other files on the disc include IOP modules in `M/` (`LIBSD`, `MCMAN`, `MCSERV`, `PADMAN`,
`SDRDRV`, `SIFCMD`, `SIO2MAN`, network modules, `IOPRP*.IMG`) and data (`KLDATA.BIN`,
`BGMPACK.BIN`, `PPTPACK.BIN`, `HEADPACK.BIN`, `BGM*.AC3`, `SR.SMV`).

Demo Disc 2.3's Klonoa 2 build (`/KLONOA2/MAIN.ELF`, SHA-1 `a3bb363a7b97f4f0bb4059b0d55dd38ca2a27082`) is
auxiliary evidence only: its identification and how it was read are in docs/status.md (Findings, "Phase
2"). Keep what you extract from it in the ignored `local/`.

## Setup

1. Put your own disc image in `game/` (see game/README.md). Nothing in `game/` is committed.
2. Run `python3 tools/kl2.py setup` (from Windows: `python tools\kl2.py setup`). It:
   - creates a virtualenv with `tools/requirements.txt`;
   - downloads and installs the compiler, then runs a self-test that compiles a known function and checks
     its bytes;
   - prepares the directory the compiler reads sources from (a mirror when the checkout is on a Windows
     drive, see "Environment");
   - extracts the executable to `game/SLUS_201.51`, and refuses a file with another SHA-1.

   Running it again is safe.
3. Run `python3 tools/kl2.py verify`. It should print `verified N of N ledger entries`.

Tests: `~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs` on Linux/WSL runs all of them. Integration
tests need setup and the Phase 3A build tests also need the MIPS binutils below. With both
prerequisites the run must report none skipped (`-rs`
lists any skip with its reason). The unit tests need only the three Python packages, so on
Windows `pip install -r tools/requirements.txt` followed by `python -m pytest tools/tests` runs them;
the integration tests are always skipped there.

## Environment

- **Linux runs the compiler** (32-bit i386 binaries). On Windows, use WSL 2: `tools/kl2.py` re-runs itself
  through `wsl.exe` when started by Windows Python. Measured with Ubuntu 24.04.5 and Python 3.12.3; any
  Python from 3.10.12 or 3.11.4 on works, because those releases have `tarfile` extraction filters. The
  host needs:
  - `libc6:i386`: `sudo dpkg --add-architecture i386 && sudo apt-get install libc6:i386`;
  - `python3-venv`;
  - `rsync`.

  Setup names whichever is missing. Docker is not needed.
- **Windows drives under WSL** (`/mnt/c`, `/mnt/d`) report 64-bit inode numbers. The 1999 binaries call
  32-bit `stat()` on them and fail with `EOVERFLOW`, so `check` mirrors `include/` and `src/` with rsync
  into the cache before compiling. The mirror compares file contents (`--checksum`): rsync's default
  test, size and whole-second time, missed a same-size edit made within the second (measured). A
  checkout on a Linux filesystem is compiled in place.
- **Cache**: `~/.cache/kl2`, or `$KL2_CACHE`, holds downloads, the toolchain, the virtualenv, the mirror
  and the objects. It is keyed by checkout, so Git worktrees do not collide. `check` prints where it keeps
  each TU's compiler output (`.s`, and `.i`/`.ii` for m2c or permuter context). `cc1` preprocesses
  internally, so `-save-temps` keeps no `.i`; `check` writes it with a second, `-E` run of the compiler.
- **No direct internet**: set `HTTPS_PROXY` for the downloads and pip, or work offline (measured on a WSL
  without DNS):
  - copy the three archives below into `~/.cache/kl2/downloads/`; setup checks every archive by SHA-256
    whatever its origin;
  - put wheels for `tools/requirements.txt` (and their dependencies) in a directory, built for the WSL
    Python (Linux x86_64, CPython 3.12 here), and run setup with pip's environment variables:
    `PIP_NO_INDEX=1 PIP_FIND_LINKS=/path/to/wheels python3 tools/kl2.py setup`. `requirements.txt` pins
    versions, not hashes, so check the wheels against the hashes PyPI publishes.
- **Which WSL distribution**: from Windows, `tools/kl2.py` runs `wsl.exe` without `-d`, so it uses the
  default distribution. If that is not the one you set up, run
  `wsl.exe -d Ubuntu-24.04 --cd <repo> -e python3 tools/kl2.py ...` or `wsl --set-default Ubuntu-24.04`.
- **Line endings**: GCC 2.9 rejects a backslash line continuation followed by CRLF ("stray '\' in
  program"). `.gitattributes` therefore checks out `*.c`, `*.cc` and `*.h` with LF on every platform,
  whatever `core.autocrlf` says; the repository already stored them with LF, so no file content changed.
  Before it, a Windows clone with `core.autocrlf=true` got CRLF and 8 TUs failed there (docs/status.md).
  A working tree cloned before 2026-12-04 keeps its CRLF copies until they are checked out again, for
  example `git ls-files -z -- '*.c' '*.cc' '*.h' | xargs -0 rm -f && git checkout -- '*.c' '*.cc' '*.h'`
  on a clean tree. `git ls-files --eol` shows `w/lf` for them when it worked.

## Compiler

| Download (all pinned by SHA-256 in `tools/kl2lib/toolchain.py`) | Use |
|---|---|
| decomp.me `ee-gcc2.9-991111-01.tar.xz` (`ed684fd98f89d36b0121caab311052089103e3b36241fcef4338cc9ea41c75b8`) | `ee-gcc`, `cpp`, `cc1`, `cc1plus` and GNU `as`, version `2.9-ee-991111-01` |
| `newlib-1.8.2.tar.gz` from sourceware | public C library headers, into `ee/include` |
| `gcc-core-2.95.2.tar.gz` from the GNU mirror | `stddef.h`, `stdarg.h`, `varargs.h`, `va-mips.h`, `proto.h`, `stdbool.h` and `iso646.h` from `ginclude` |

The compiler archive has no headers, so setup adds public headers of the same era. Whether the original
build used these exact headers is **unknown**. Headers change code only through what they declare. No C++
standard library headers are installed: the one the sources include, `<cmath>` (`src/nakano/cpad.cc`), is a
clean-room stand-in in `include/sdk/` that includes newlib's `math.h` (below; docs/status.md, Phase 2C).

Flags come from `CMakeLists.txt`, unchanged:

- C: `-O1 -gstabs`;
- C++: `-O2 -gstabs -fno-exceptions`;
- both: `-DSCE` and `-DRETAIL` (CI configures with `-DKL2_RETAIL=ON`).

`-G8` is the compiler default, and the include order matches CMake (`include/sdk`, `include`, `src`).

What is established about the compiler:

- **Measured.** With these flags, the compiler reproduces most functions of the TUs that compile, in C
  and in C++ TUs, without inline asm (counts in docs/status.md). The matches include `$gp`-relative
  data, GCC 2 C++ mangling and software double-precision calls (`dpadd`, `litodp`, ...).
- **Measured.** `long` is 64 bits (EABI64), and a TImode integer (`u_long128` in `include/sdk/eetypes.h`)
  is 128 bits and 16-byte aligned.
- **Measured.** Register allocation can depend on code that combine removes. In the `-da` dumps (`.flow`
  against `.lreg`), global-alloc ranks pseudos by floor_log2(refs) × refs / live length, with refs
  counted after combine but live lengths taken from flow, before it, and local-alloc's
  `update_equiv_regs` doubles the live length of a pseudo whose constant initialization carries a
  REG_EQUAL note. So two source forms that combine turns into the same instructions can get different
  registers. When only the allocation differs, try forms that combine collapses (`hr_clutsp2`,
  docs/status.md, Phase 2C).
- **Measured.** The object code can depend on what precedes a function in its object. In `hrPtMain` the
  compiler emits the same code in every case tried, with two `nop`s before a `bne`, and the assembler
  adds a third depending on its own input before the function, not only on the function's offset: inserting
  `.p2align 2` directives that move no code adds it for 9 of 161 counts, in a pattern that repeats every
  59, and two offsets that are both multiples of 32 give different sizes (audit, 2026-12-04). The exact
  rule is not established. So a placeholder of the wrong size can change a later function of the same TU
  (docs/status.md, Phase 2C).
- **Inference.** It is the game's compiler, or one that generates the same code, for those TUs. It is
  **not proven** for every TU. Reference projects found that Sony's libraries were built with other
  compilers (docs/research.md), and per-file flag differences cannot be ruled out yet.
- **Unknown.** The assembler and linker of the original build, and whether the retail link order follows
  the CMake source list.

The upstream CMake build (`cmake -DCMAKE_TOOLCHAIN_FILE=cmake/ps2_ee.cmake`) still requires
the Sony SDK's compiler, `crt0.s`, `app.cmd` and libraries. The function checker and the assembly
build below are independent of that build. CMake and CI are unchanged.

## Phase 3A assembly build

Run from the root after setup. The compiler tarball has `ee-gcc`, `cc1`, `cc1plus`, `cpp` and
`ee/bin/as` (GNU 2.9-ee-991111), with no linker (`tar tf ~/.cache/kl2/downloads/ee*.tar.xz`).
The assembly build uses one matched pair of external tools for R5900 ELF32 EABI64. The splitter
uses the project's existing Rabbitizer and symbol map plus Python struct for ELF/DVP records.
This single known image needs no additional splitting framework, Docker, SDK or DVP assembler.

Measured on Ubuntu 24.04 amd64 in WSL. Executable pins are in `tools/kl2lib/rebuild.py`.
The additional system package was already installed here. Setup leaves it to the host.

| Input | Version and license | SHA-256 |
|---|---|---|
| Ubuntu `binutils-mips-linux-gnu` amd64 .deb | `2.42-2ubuntu1cross5`, GNU GPL-3.0-or-later, external only | `9a5b99defc57b465b4a3b76e7b35a2ddd2d931dcc349a6c92f76fe8b026c10c7` |
| `/usr/bin/mips-linux-gnu-as` | same package | `f93b44ae7ab70c91f757e1af36f3e23c9ac80f09085fb8b6c6b4c983dd76bf79` |
| `/usr/bin/mips-linux-gnu-ld.bfd` | same package | `736965c24a79202cfe30c9b6740fe539a36f9d7d28c93244e4ffe26872d1aaf5` |
| `rabbitizer.abi3.so` in the setup venv | Rabbitizer 1.16.2, MIT, Linux x86-64 wheel | `a23001669800203009416ecf6561253b14f215c82a36e31e98e3f1cce83dd0c7` |

Package hash from `apt-cache show binutils-mips-linux-gnu`, licenses from the installed
`copyright` and `LICENSE`, installed file hashes from `sha256sum`. On a new Ubuntu noble host,
`sudo apt-get install binutils-mips-linux-gnu=2.42-2ubuntu1cross5` supplies the prerequisite.
The build also checks the installed MIPS libbfd, libopcodes and libctf hashes. A different
distribution, architecture or locally built Python extension needs separate qualification.

```sh
python3 tools/kl2build.py extract
python3 tools/kl2build.py clean
python3 tools/kl2build.py build
python3 tools/kl2build.py validate
python3 tools/kl2build.py diff local/phase3a/build/SLUS_201.51
```

Windows uses `python tools\kl2build.py COMMAND` via the default WSL distribution. Exit 0 means
that command succeeded, 1 a mismatch, layout or build failure, 2 a usage, environment or reference
error. Run validation after a successful build. A failed build can leave the previous outputs intact.

- **extract** checks the retail SHA-1 before parsing. All results live under the ignored
  `local/phase3a/`. In `split/`, `layout.json` describes the section headers, `retail.ld` sets the
  entry, GP and explicit VMAs, `text.s` uses address labels for mapped starts and branch targets,
  and `data.s` includes the seven other stored load sections and reserves NOBITS space.
  Re-extraction checks existing inputs for equality and refuses to overwrite edits. Keep any
  edits separately before regenerating. Treat local assembly and linker scripts as trusted inputs.
- **build** reads only the split and installed tools. GAS uses
  `-EL -march=r5900 -mabi=eabi -mgp64 -mno-fix-r5900 --fatal-warnings`, noreorder, noat and
  nomacro. The 571,329 assembled words include padding nops, 60 generic `c1` and 75 `c2`
  instructions. For the latter, the decoded vsqrt is in a comment because GAS adds bit 21
  (`vsqrt $Q,$vf4x` gives 0x4A2403BD instead of 0x4A0403BD). GAS spells the decoded cvt.w.s
  `trunc.w.s`. Four 0x00FF00FF words at 0x3154A0..0x3154AF are the only opaque .text bytes
  (`mask.bin`, repeated data by inference, rejected as instructions by both decoders).
  This accounts for 2,285,316 assembled bytes plus 16 bytes. The other inputs are 73,584 VU
  bytes and 769,984 bytes of data, including exceptions and literals. ld supplies 836 bytes of
  inter-section padding. `link.map` records placement. The script discards GAS's empty default
  sections and generated ABI/debug records. Future C objects need explicit input rules.
- **Relocations.** `readelf -Wr local/phase3a/build/text.o` shows 29,067 R_MIPS_26 and 12,275
  R_MIPS_GPREL16 (6,700 .sdata, 1,359 .sbss, 4,216 .lit4, counted by `base_*` in text.s).
  Each .lit4 offset is referenced once. There are 646 distinct words and 1,001 copies of
  0x40C90FD8 (`Counter(struct.iter_unpack("<I", ...))` on lit4.bin). Preserve per-object
  literal blocks without merging. The checker locates individual pools such as h_event.c at
  0x3F6C4C. This build keeps the whole ordered pool. Exact object boundaries remain open.
  HI/LO immediates and embedded data pointers retain their linked values.
- **Link and metadata.** GNU ld uses `-m elf32ltsmip -EL -z max-page-size=4096`.
  `build/linked.elf` has a symbol table and the entire original load image. The raw link must
  satisfy the header, segment, section type, flags, address, extent, alignment and stored-offset
  checks before packaging. The .bss VMA is only 0x100 aligned. Forcing the historical 0x8000
  moves it to 0x400000 in this ld. The raw link therefore uses 0x100. The packager serializes
  the historical alignment, NOBITS file offsets and empty .vubss from the measured layout.
  It takes the ELF header from ld, sets only the section table offset, count and name index,
  and preserves every byte from the program header through the end of PT_LOAD. After zero
  padding it appends the non-allocated `sectionNN.bin` blocks (3 and 13–61), reconstructs the
  name table including the unused .symtab and .strtab names, then serializes the 63 headers.
- **validate** checks the raw link against a freshly authenticated reference and compares both
  payloads independently. A covers the load image including padding and the allocated layout.
  B compares the final file, including all other bytes and SHA-1. **diff** checks just the final
  candidate. Reports group differences by region, with byte count and first offset. A relocation
  label identifies the changed operand field. The cause needs investigation. **clean** removes only the five
  known outputs in `build/`. Nothing generated here counts toward `progress`.

For an independent check and repeatability test, run in WSL after extraction.

```sh
set -e
d=local/phase3a
for i in 1 2; do
    python3 tools/kl2build.py clean
    python3 tools/kl2build.py extract
    python3 tools/kl2build.py build
    python3 tools/kl2build.py validate
    sha256sum "$d"/split/* "$d"/build/* > "$d/run$i.sha256"
done
cmp "$d/run1.sha256" "$d/run2.sha256"
cmp -i 4096 -n $((0x2fc188)) "$d/build/linked.elf" game/SLUS_201.51
cmp "$d/build/SLUS_201.51" game/SLUS_201.51
readelf -WhlS "$d/build/SLUS_201.51"
```

## SDK headers

The sources include Sony SDK headers such as `eetypes.h`, `libgraph.h`, `libcdvd.h` and `sifdev.h`. The
SDK is proprietary, so `include/sdk/` holds clean-room stand-ins, and only these:

- **What the game's code needs**, written from how the game uses it and from measured layouts. For
  example, `sceDmaEnv` is an opaque 0x14-byte block because `src/take/object.h` places the following field
  0x14 bytes later.
- **Each item with its evidence**, in a comment.
- **Nothing copied** from SDK headers, samples or manuals, nor from projects whose license does not
  allow it.

Each file starts with a banner that says so. In Phase 1 these stand-ins made 128 more TUs compile
(docs/status.md); extending them under the rules above is ordinary work. Where the evidence comes from:

- **Values**: disassemble the function that uses the name (`tools/kl2.py asm NAME`) and read the immediate
  or the stored word, for example the command words the game writes to `IPU_CMD`. Cite that function.
- **Layouts**: the offsets of the game's loads and stores, and where a game structure puts the next field.
  What nothing reads stays opaque, with its measured size; do not split or name it.
- **Prototypes**: argument count and widths from the library function's prologue (sign or zero extension,
  `andi 0xFFFF`) and from its callers; a variadic function saves all eight argument registers on entry;
  the return type is `int` where the function leaves a result in `$v0` for its caller, and `void` where
  `$v0` holds only a temporary. Parameters are named by position (`a0`, `a1`, ...), unless the game's
  own use shows what they are (`libpad.h`'s `port` and `slot`); a library's own names are not evidence.
- **A choice that changes code** (`int` or `unsigned`, `volatile`): measure both with `check --all --json`,
  compare per function, keep the one that loses no EXACT function, and record it in docs/status.md.

Anyone who owns a legally obtained SDK may use it locally, never committed or distributed: keep it in
`local/` (ignored) or outside the checkout (maintainer decision, docs/status.md). `include/sdk/` stays
clean-room and separate from it. Never put SDK files in the repository.
