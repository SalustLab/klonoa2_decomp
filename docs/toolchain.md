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
| `newlib-1.8.2.tar.gz` from sourceware | public C library headers in `ee/include` and selected libc and libm sources in the cache |
| `gcc-core-2.95.2.tar.gz` from the GNU mirror | `stddef.h`, `stdarg.h`, `varargs.h`, `va-mips.h`, `proto.h`, `stdbool.h` and `iso646.h` from `ginclude`, plus runtime headers and selected libgcc sources in the cache |

The compiler archive has no headers, so setup adds public headers of the same era. Whether the original
build used these exact headers is **unknown**. Headers change code only through what they declare. No C++
standard library headers are installed: the one the sources include, `<cmath>` (`src/nakano/cpad.cc`), is a
clean-room stand-in in `include/sdk/` that includes newlib's `math.h` (below; docs/status.md, Phase 2C).

Game flags still follow `CMakeLists.txt`.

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

### Separately compiled libraries

Use the same compiler, preprocessor, `-DSCE -DRETAIL`, STABS, retail executable and word comparison for
every TU. The checker selects the build profile by source path before both compilation and preprocessing.
`LIBRARY_FLAGS` lists the measured SDK and runtime TUs. Unlisted files use the game defaults.
Only C sources directly in the named runtime directories get their library's private includes and flags.

| Library | Options in addition to the shared defines |
|---|---|
| SDK TUs listed in `LIBRARY_FLAGS` except libvu0 | `-O2 -G0 -gstabs` |
| `src/sdk/libvu0.c` | `-O2 -G0 -gstabs -Wa,-O2` |
| C++ runtime TUs listed there | `-O2 -G0 -gstabs`, exceptions enabled |
| `src/runtime/crt/frames.c` | `-O1 -fno-omit-frame-pointer -fexceptions -gstabs` |
| `src/runtime/softfloat/unpack.c` | `-O2 -G0 -gstabs` |
| `src/runtime/newlib/libc`, `libm` and `ee` | `-O2 -G0 -fno-builtin -gstabs -D_COMPILING_NEWLIB -DMISSING_SYSCALL_NAMES` |
| `src/runtime/libgcc` | `-O2 -G0 -gstabs` |
| `src/runtime/libgcc/eh` | `-O2 -G0 -gstabs -fexceptions` |

**Measurements.** Recompile a complete TU with each profile and compare every function against the same
map. For `-O1`, `-O1 -G0`, `-O2` and `-O2 -G0`, the 30 pad routines gave 0, 0, 25 and 30 unflagged matches.
The first 97 MPEG routines gave 9, 10, 35 and 97. Both `-O2` profiles reproduced all 20 GS functions.
Where small data makes no difference, these trials cannot identify the original `-G` option. For the
40 RTTI and 28 type-info functions together, the game C++ profile gave 19, adding `-G0` gave 55 and
enabling exceptions as well gave 68. No option depends on the result of a comparison.

The 31 VU0 routines gave 12 matches with `-O2 -G0` and 31 with the extra assembler option.
At 0x304E08, for instance, the assembler moves the `sqc2` into the return delay slot. The VU0 vector
helpers keep scalar transfers in C via register constraints. The VU0 context helpers use literal VI
and VF indices observed at 0x3025FC..0x302810. The trap in `ee_syscall.h` uses v1 for the selector,
v0 for a result and a0..t0 for up to five arguments. Compare the retail calls and the signed values
at 0x327A80..0x32830F with the public PS2SDK [kernel API](https://ps2dev.github.io/ps2sdk/kernel_8h.html)
and [selector list](https://ps2dev.github.io/ps2sdk/syscallnr_8h.html). Those references supplied ABI
evidence only. The implementation is independent.

The GCC makefile builds the exception library with `-fexceptions`. The frame registration TU needs
a frame pointer as well. With just `-O1`, the two functions measured 20 and 12 bytes. With exceptions
enabled they reached 40 and 32. Preserving the frame pointer reproduced 56 and 48 bytes including
the save and restore of fp. `_exit` belongs to the startup code and keeps the default C options.

### Public runtime inputs

The maintainer approved reusing two specific public releases. The Git tree contains include wrappers,
selectors, target configuration and three scoped edits. The upstream source files, their notices
and the distribution terms stay outside Git. Run `python3 tools/kl2.py setup` to populate the cache, including on an existing install
whose downloaded archives are missing. These are the same SHA-256 pins used for the compiler headers.

| Archive | SHA-256 | Notices in the corresponding cache directory |
|---|---|---|
| `newlib-1.8.2.tar.gz` | `e52667ed78595dd1919f4a303f8b658b1d57b926e085e8021851b279143cf3ef` | `COPYING.NEWLIB`, `COPYING`, `COPYING.LIB` and per-file notices |
| `gcc-core-2.95.2.tar.gz` | `65e68d39ba3f2a6b23431ee361b62fe0103b35c3ccaa818d174ace80dfc587b1` | `COPYING`, `COPYING.LIB` and per-file notices |

At first use in each process, `runtime_sources` verifies both archives under `downloads/` in the tool
cache. It reads ordinary files with the expected release prefix and approved paths from the verified
bytes. It recreates missing files under `sources/newlib-1.8.2/` and `sources/gcc-2.95.2/` and rejects
modified files, links and unexpected includes. The check itself runs offline. The newlib build uses the
GCC archive's `glimits.h` and `config/float-i64.h` as `limits.h` and `float.h`. Its include path stays
separate from the game headers. The libgcc wrappers select original `libgcc2.c` and `fp-bit.c` units
through their own compile-time switches. The frame reader uses the EE register count in `tconfig.h`.

The allocator wrappers share `MALLOC_ALIGNMENT=16` and `SIZE_T_SMALLER_THAN_LONG`. For the three
EE differences, `EE_NEWLIB_EDITS` requires each original line exactly once. A missing or repeated
line stops the build. The cache holds the modified copies and `COPYING.NEWLIB` separately in
`sources/ee-newlib-1.8.2/`. Only the wrappers in `src/runtime/newlib/ee/` search that directory.

| Source in newlib | Difference measured against retail |
|---|---|
| `libc/stdio/vfprintf.c` | Move the stream initialisation check into the public wrapper before reading `fp->_data` at 0x322D50. |
| `libc/stdio/findfp.c` | Omit the write to `_bf._size` in `std` at 0x31F0B8. |
| `libm/common/s_rint.c` | The temporary `w` is an ordinary double at 0x30D408. |

`tools/tests/test_runtime_libraries.py` checks the SHA-256 of all three original and prepared files
and the 13 routines they produce. `src/runtime/libgcc/eh/context.c` includes the original
single-context dispatch code and a separate reconstruction in `unwind.h` sharing the private
context pointer. Four other division and remainder wrappers, plus multiplication, expand the
verified `umul_ppmm` macro. Its narrow provenance checks are in the [matching guide](matching.md#inline-asm-and-hardware-helpers).

The measurements concern the selected routines in this executable. They establish neither the origin of
every linked object nor the identity of an entire SDK release. Report the public-source matches separately
from the game, reconstructed SDK routines and independently reconstructed runtime code.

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

### Phase 3B stage 1 reader check

**Blocked, 2026-12-17/18.** The pinned 2.42 `ld.bfd` rejected all 188 unchanged
checker objects while adding symbols. For example, run the following inside the
verified tool environment from the repository root, using the checker-reported
path to `drawof.o` as `o` and a fresh private evidence directory as `d`.

```sh
sha256sum "$o"
~/.cache/kl2/venv/bin/python tools/kl2lib/elf_symbols.py "$o"  # expected exit 1
/usr/bin/mips-linux-gnu-ld.bfd -m elf32ltsmip -EL -z max-page-size=4096 --fatal-warnings -o "$d/direct.elf" "$o"
echo "ld exit=$?"
sha256sum "$o"
```

Both hashes were `dbd98d8ab3f2730f6f1ff553731bc0b020d5596391594fce8b8beabced13e747`.
The read-only diagnostic found locals 6 and 7 at or above `sh_info = 6`. The first
nonlocal was 8. ld exited 1 with `.symtab local symbol at index 6 (>= sh_info of 6)`.
No output followed. Successful ELF inspection carries no evidence of linked bytes.

The compiler archive has no linker. The verified Ubuntu archive also lists `ld.gold`,
but the executable pins select only `ld.bfd` and the package's `ld` points to it.
Gold was neither extracted nor run for this check. Using another reader would require
separate approval and validation. See the [stage 1 experiments](phase3b-plan.md#stage-1-reader-qualification)
for the controls, input formats, failure modes and limits. Phase 3A commands and pins stand.

### Isolated Gold experiment

**2026-12-18.** The separately authorized [stage 1 investigation](phase3b-plan.md#gold-qualification-for-one-original-at-a-time)
qualified four individual test links. The Ubuntu Gold remains a historical control.
Use only the authenticated Ubuntu amd64 archive in the table above. The member
`./usr/bin/mips-linux-gnu-ld.gold` is GNU gold 1.16 (Ubuntu Binutils 2.42), ELF64
x86-64, SHA-256 `d78fe0a14376e9f38e31f7e8554045f19a1496d42211938468670d503107bcaf`.
The extracted file matched the streamed member by `cmp`. Its host dependencies
resolved locally (`libz.so.1`, `libzstd.so.1`, `libjansson.so.4`, `libgcc_s.so.1`,
`libc.so.6`, `ld-linux-x86-64.so.2`). No installation or PATH change.

`-V` lists big and little MIPS ELF32/64, including `elf32-tradlittlemips` and
`elf32ltsmip`, plus a repeated NaCl entry. Only the test products establish
R5900 EABI64 here. Gold accepts the same emulation, endian, page size, warning,
map and script switches used in the BFD probes. Its explicit input option is
`-b elf`. BFD requires a specific target there. Neither needs it for these links.

For a private repeat on the same checkout, use a fresh directory and the verified
executable path. Below, `e` names the private evidence directory, `d` a fresh output
directory, `g` the authenticated Gold path and `o` the unchanged checker path for
`drawof.o`. The other cases and negative controls are indexed in the private README.

```sh
s=local/phase3b-research/stage1.WarsnB
sha256sum "$g" "$o"
"$g" -m elf32ltsmip -EL -z max-page-size=4096 --fatal-warnings \
    --version-script "$e/local.ver" -T "$e/demo.ld" -Map="$d/draw.map" \
    -o "$d/draw.elf" "$s/links/drawof-caller.o" "$o"
readelf -WhlSsrA -x .call -x .provider "$d/draw.elf"
sha256sum "$o"
```

The anonymous version script names only existing local bindings for these cases.
It controls the output symbol table. Without it the original link returned 0 with
two locals past the declared boundary. Explicit scope preserved both at indices
1 and 2 with boundary 3. The required map, symbol, machine word and call checks
are in the plan. Duplicate late local names and SCOMMON remain separate risks.

### Stage 3 Gold

The [mixed link](phase3b-plan.md#stage-3-experimental-mixed-link) and its private tests use this build.
The checker and all five Phase 3A commands keep their existing dependencies and pins.
`prepare-gold` builds an external tool. `stage3` requires an explicit `--gold` and never
builds, downloads, searches PATH or substitutes another linker.

#### Inputs and identity

[gold.py](../tools/kl2lib/gold.py) pins the approved experiment independently of the
build and cache. All three binaries report Gold 1.16. Version text cannot identify them.

| Input or tool | SHA-256 |
|---|---|
| [Ubuntu Binutils 2.42 orig archive](https://archive.ubuntu.com/ubuntu/pool/main/b/binutils/binutils_2.42.orig.tar.xz), 27,567,160 bytes | `f6e4d41fd5fc778b06b7891457b3620da5ecea1006c6a4a41ae998109f85a800` |
| [MIPS patch](../tools/gold-mips.patch), LF | `d95f645beb207f95d704a03b559d1b25616937bb59477c738a485abc91a3caf9` |
| Ubuntu cross package Gold, historical control | `d78fe0a14376e9f38e31f7e8554045f19a1496d42211938468670d503107bcaf` |
| Unmodified source build, historical control | `76bcf5047adb83cd8e9059c8d0d9136a6e7e41a0dca67eff8f458b3e42d9eac2` |
| **Stage 3 executable**, 15,131,408 bytes | `123bc33a797754dc72894f3f974176f994d1ccefae8fc2d3e45cc9a03b9370cf` |

Git keeps the patch and `tools/drawof.json` at LF even with Windows autocrlf.
Both hashes cover the exact bytes, including line endings.

The source hash also appears in the [Ubuntu source record](https://launchpad.net/ubuntu/+archive/primary/+sourcefiles/binutils/2.42-2ubuntu1/binutils_2.42-2ubuntu1.dsc).
Use the original archive without packaging patches. The selected binary has GNU Build ID
`adba3f5944926be7ebe6823776b04ef0bc5e4bd9`. SHA-256 of the entire file is authoritative.

#### Reproduce the linker

Start in the repository root in WSL Ubuntu-24.04 (from PowerShell run
`wsl.exe -d Ubuntu-24.04 --cd F:\Projects\klonoa2_decomp`). Keep the existing setup venv.
The measured amd64 host ran Ubuntu 24.04.5, Python 3.12.3, GCC/G++ 13.3.0
(`13.3.0-6ubuntu2~24.04.1`), GNU Make 4.3, patch 2.7.6, native ld/ar/readelf 2.42,
libc6 `2.39-0ubuntu8.9`, libstdc++6 `14.2.0-4ubuntu2~24.04.1` and zlib1g-dev
`1:1.3.dfsg-3.1ubuntu2.2`. Use the standard Ubuntu build tools, dpkg-query, system
zlib headers and libraries, Python xz support, HTTPS CA certificates for online use
and a private executable Linux filesystem supporting hard links and `/proc/self/fd`.
The build uses 16 jobs (19 GiB RAM available here). No installation step.

```bash
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
work=$(mktemp -d "$HOME/kl2-gold.XXXXXXXX")
python3 tools/kl2build.py prepare-gold --out "$work/a" >"$work/a.log" 2>&1
python3 tools/kl2build.py prepare-gold --out "$work/other" >"$work/b.log" 2>&1
cmp "$work/a/ld.gold" "$work/other/ld.gold"
sha256sum "$work"/{a,other}/ld.gold
readelf -n "$work"/{a,other}/ld.gold | grep 'Build ID'
python3 tools/kl2build.py prepare-gold --out "$work/a"
```

For offline builds add `--archive /absolute/path/to/binutils_2.42.orig.tar.xz`.
The output directory must be new or contain the pinned executable. Use an existing
trusted parent outside the checkout, without spaces, symlinks or shell metacharacters.
An existing directory is checked for reuse only. Its source, objects and logs are
never reused. The archive option applies only to fresh builds. Keep failed directories
for diagnosis and choose a new path. A pin mismatch requires investigation.

The builder authenticates the patch and the exact bytes to extract before unpacking.
It selects 2,112 regular files with Python's data filter, including the Gold and
libiberty testsuite Makefile templates. It checks `gold/mips.cc` before and after
`patch --batch --forward --fuzz=0 -p1`. It runs the following commands in a fresh
`obj` directory, with private HOME and TMPDIR, `LC_ALL=C` and `PATH=/usr/bin:/bin`.

```bash
export CFLAGS='-O1 -g0' CXXFLAGS='-O0 -g0'
../binutils-2.42/configure --target=mips-linux-gnu --enable-gold --disable-ld \
  --disable-gas --disable-binutils --disable-gprof --disable-gprofng --disable-sim \
  --disable-gdb --disable-nls --disable-werror --without-zstd --with-system-zlib \
  --enable-64-bit-bfd
make -j16 MAKEINFO=true all-gold
```

The log records versions, arguments, Build ID, dynamic dependencies and supported
targets. Only an authenticated `obj/gold/ld-new` gets the `ld.gold` hard link.
Two clean builds (HTTPS and local archive, different paths and times) matched the
qualified executable byte for byte. All 61 Gold objects and `config.h` matched too.
Keep this recipe and the trusted host libraries together. Other compilers, target
sets or library versions can yield a different binary.

#### Synthetic verification and positive run

The optional [matrix](../tools/tests/gold_matrix.py) needs pinned 3A GAS and the
historical Ubuntu Gold for the refusal test. It uses synthetic assembly only.
With the pinned package available at its standard paths, continue in the same shell.
Set `KL2_TEST_STOCK_GOLD` to the authenticated Ubuntu executable if extracted elsewhere.

```bash
KL2_TEST_GOLD="$work/a/ld.gold" ~/.cache/kl2/venv/bin/python -m pytest -q tools/tests/gold_matrix.py
```

For a positive run, use the approved, already saved `check --all --json` report
(SHA-256 `6b444d1f7cfffadad51b7ab9cbe048657b85254d57507fac9ce71b392f12b780`).
The exact object path, saved compiler output and 491 checker inputs bind this step
to the qualified checkout and cache. Never overwrite the originals to regenerate
evidence. On the measurement host, the following report is an example input.
Any copy with the same digest works. For a fresh checkout obtain separate input
qualification before using the pilot. The linker build has no such dependency.

```bash
r=local/phase3b-research
report="$r/stage3.cWKeEw/pre/check.json"
d=$(mktemp -d "$r/stage3.XXXXXX")
python3 tools/kl2build.py stage3 --gold "$work/a/ld.gold" --check "$report" --out "$d/run"
readelf -WhlS "$d/run/mixed/mixed.elf"
cmp -i 52 -n $((0x2fd188-52)) "$d/run/mixed/mixed.elf" game/SLUS_201.51
cmp "$d/run/control/SLUS_201.51" game/SLUS_201.51
sha256sum "$d/run/mixed/"{mixed.elf,mixed.map,edges.tsv}
```

The measurement host used a private read-only mount of the existing package
for GAS, BFD and its libraries. See the [stage 3 commands](phase3b-plan.md#reproduce-on-the-qualified-checkout).
Exit 2 covers usage and unavailable or unauthenticated tools. A failed build command
or raw contract violation returns 1. Both successful stages return 0.
The `stage3` command stops at the raw mixed file and packages only its BFD control.

#### Attribution and redistribution

The separate MIPS patch (2026-12-18) changes the automatic spare header condition
in GNU Gold. `gold/mips.cc` credits Sasa Stankovic and Aleksandar Simeonov,
copyright 2011–2024 Free Software Foundation, Inc., with work adapted from BFD.
Treat the patch and modified Gold as [GPL-3.0-or-later](https://spdx.org/licenses/GPL-3.0-or-later.html),
without warranty. See the archive's `COPYING3`, especially sections 1, 2 and 4–6.
For redistribution preserve copyright, license and warranty notices, identify the
change and date, provide the license text and retain the applicable GPL terms.
Conveying binaries also requires a compliant route to complete Corresponding Source,
including the modifications and scripts controlling compilation and installation.
A hash or upstream URL alone is insufficient. Review distribution separately.
This local procedure grants no new license over the project, SDK or game.
Keep external sources, binaries and generated files out of Git.

### Stage 4 private tests

Run only on the qualified checkout described above. The [negative and causal
tests](phase3b-plan.md#stage-4-negative-admission-and-causality) use the existing
WSL Ubuntu-24.04 Python 3.12 environment, approved compiler, checker cache and
Gold. The host must already support private mount namespaces and tmpfs mounts.
The local `private.sh` exposes the verified 3A package read-only. It is specific
to this machine. No tool installation or new cache is needed.

From PowerShell open `wsl.exe -d Ubuntu-24.04 --cd F:\Projects\klonoa2_decomp`.
Run from the repository root in that shell.

```bash
set -euo pipefail
unset KL2_CACHE
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
r=local/phase3b-research
v=$HOME/.cache/kl2/venv/bin/python
g=/root/kl2-gold.L3r97fNQ/final/one/ld.gold
report="$r/stage4.cFMpDb/pre/check.json"
"$v" -m pytest -q -p no:cacheprovider tools/tests/test_stage4.py
PYTHONPATH=tools unshare --mount --propagation private bash "$r/private.sh" \
  "$v" -u tools/tests/stage4.py --gold "$g" --check "$report"
```

The driver creates `local/phase3b-research/stage3.stage4.*/` to satisfy the
normal stage 3 directory check. Never publish that tree. The positive run reads
the real object. Each private compiler run gets fresh tmpfs mounts over obj and
mirror, retaining the absolute paths used by STABS. Both use the same
`toolchain.compile_source` flags, headers and tools. Each admission and Gold
replay gets a fresh cache view, with obj remounted read-only. Process exit
discards these views. The driver accepts only `--gold` and `--check`, without
an alternate object, placement policy or pin. It has no build CLI entry.

[Stage 5 found false positives](#stage-5-evidence-failure). Treat exit 0 and
`complete.sha256` as a record of the driver's checks only. These cover the two provider refusals,
both stale evidence rejections, the Gold failure without the provider, a successful causal link
and the predicted A/B results. Each expected rejection is recorded with exit
1. The driver returns 1 for a failed assertion and 2 for usage or environment
errors. Keep failed directories for diagnosis. Never consume partial outputs
as approvals. Check `sha256sum -c --quiet PATH/complete.sha256` from the root.
Individual input manifests refer to the views visible at execution time.
For the mutant, compare the provider digest with `mutant/drawof.o` inside that
run. Outside the namespace the same absolute cache path again names the original.

### Stage 5 evidence failure

**2026-12-18. Admission rejected.** On the qualified working tree the ordinary
runs reproduced [the link and causal result](phase3b-plan.md#stage-5-independent-audit).
In five separate private runs, one external change to a newly generated witness
per run escaped detection. All five published `after.sha256` and `complete.sha256`.
Both processes returned 0. Every listed digest still verified.

| Window and single fault | Observed success with invalid evidence |
|---|---|
| After `mixed/retained.s` appeared, before `before.sha256`, set aside `control/SLUS_201.51` | Package absent. Input and completion lists fell from 86 and 126 entries to 85 and 125. |
| Same window, substitute the archived causal package for that BFD package | Both lists included the replacement. Repeating `kl2build.py diff` returned 1, A FAIL and B FAIL at file 0x8eed4. |
| Same window, set aside `control/link.map` | BFD map absent from both lists. |
| Set aside `mixed/commands.jsonl` after the assembler entry | Gold recreated the file with only its own command. |
| During the second compilation, substitute the private mutant source for archived `clean/drawof.c` | Both archived sources matched each other while the two archived objects differed. |

In the audited `tools/kl2lib/mixed.py`, `experiment` validated the control before enumerating
the files to hash. Its later checks used that inventory. The command log was
excluded while still growing. In the audited `tools/tests/stage4.py`, `experiment` accepted the
surviving positive tree and recorded the archived sources only after `compile_pair`.
`publish` checks for changes since those snapshots. It cannot recover an earlier
loss or prove that the listed bytes were the ones checked or compiled.

Keep these fault runs quarantined. The stage 5 decision stands.

### Reopened stage 3 evidence

**2026-12-18.** The [stage 3 commands](#synthetic-verification-and-positive-run)
and tool pins are unchanged. `rebuild.extract` supplies the generated split
contents. For stage 3 only, an observer in `rebuild.build` records the two
GAS objects, both BFD outputs and the package as they are produced. Both
linker files receive identity stamps before either is hashed. Promotion
must preserve SHA-256, device, inode and mtime. Rename can change ctime,
so subsequent checks use its post-rename value. The temporary package
requires exclusive creation. Operational 3A still uses BFD without Gold.

The new run checks exact directory membership and regular, unredirected,
single-link files. It checks the control before and after A/B validation
and through the mixed link. GAS creates `commands.jsonl` exclusively.
Gold can only extend the same file with its intact GAS record. The process
arguments and exit status determine each expected row. The final checks
cover content, membership and identities again before renaming `after.tmp`.

Read `checker.sha256` as 491 logical inputs. Resolve `cc/` under the qualified
compiler and `drawof.i` and `drawof.s` next to the checker object. Verify the
86 absolute paths in `before.sha256` inside the pinned tool view. The five
`after.sha256` paths remain the map, raw ELF, Gold diagnostics, command log
and transfer report in that order. Require exit 0 and a fresh directory.
A partial directory, including one with a temporary manifest, cannot be reused.

Run `~/.cache/kl2/venv/bin/python -m pytest -p no:cacheprovider tools/tests/test_mixed.py -k stage3_evidence`
in the qualified WSL environment. See the [results and limits](phase3b-plan.md#stage-3-evidence-correction).
The stage 4 archive checks were a separate follow-up.

### Reopened stage 4 evidence

**2026-12-18.** Use the same [private test commands](#stage-4-private-tests).
The driver needs space for a temporary split, BFD control and retained GAS
assembly. It builds this independent reference **before** invoking the
unchanged stage 3 CLI. These files never replace missing outputs. No pin,
linker, build CLI or operational Phase 3A input changed.

* Reconstruct the canonical 491-entry checker list and the 86 ordered input
  and five ordered output rows. Derive paths from the qualified checkout,
  reference and fixed command arguments. Check the 62 split files, five BFD
  products and six retained inputs against the reference. Compare the raw,
  map and edge pins, empty diagnostics and exact GAS and Gold records.
  An omitted, duplicate or unexpected entry fails even with consistent
  hashes elsewhere. The 81 original files precede private packaging.
* Bind each mirror file to its intended input, including the one loop edit.
  Recheck the mirror after compilation. Archive the expected source and the
  measured .i, .s and .o with exclusive creation and identity checks. The
  414-entry source lists name the private mirrors. The .i is a separate
  preprocessing pass, as in the checker. Compare all compiler outputs with
  their clean references or exact predicted deltas.
* Keep the witnessed digests and identities of transcripts, selected inputs,
  links, packages and reports. Check the failed omission map against the
  predicted changes to the pinned positive map. Verify directory membership,
  file contents and the temporary manifest, then check membership and file
  identities again before promotion. Only exit 0 with all 126 entries is
  a successful test. Interruption or a validation failure invalidates the run.
  Actual environment errors remain exit 2.

On this snapshot the two runs agreed on 110 of 127 files including the
completion manifest in the count. Only paths in logs and manifests and
dependent hashes differed. Coherent substitutions of deterministic inputs
are checked against a separate invocation of the same trusted tools. This
cannot detect a common tool failure or guarantee that another process did
not interfere between observations. See [results and the stage 5 stop](phase3b-plan.md#stage-4-evidence-correction).

### Stage 5 independent recheck

**2026-12-18. Rejected again. No pilot admitted.** On the working tree over
`ada41f5`, two fresh BFD-only runs and direct and private links with each
qualified Gold reproduced the [raw and causal results](phase3b-plan.md#stage-5-independent-audit).
The original 448-byte contribution, four 112-byte functions, 15 calls, 4,896
crossings, 20 internal transfers and 41,342 relocation sites all agreed.
The [five historical failures](#stage-5-evidence-failure) now stop correctly.
The consumer also rejected damaged deliveries with updated manifests and
the post-compile source substitution. Both interrupted roots refused reuse.

**New blocking finding.** In a fresh Linux directory use two byte-identical
copies of the approved report. Name the first `check.json` and append a literal
LF and `#extra` to that name for the second. Pass the second to the normal
`stage3 --check` option with the qualified linker and a fresh output.
[The producer](../tools/kl2lib/mixed.py) writes resolved paths verbatim.
With either Gold it returned 0 and promoted `after.sha256`. Input row five
split across two lines. GNU `sha256sum --strict -c` verified 86 files even
when the actual report was set aside. It failed with only the actual report
present. A plain embedded LF also broke verification with both builds.
[Stage 4](../tools/tests/stage4.py) refused the multiline path at receipt.
No timing assumption or tool change was needed for the producer failure.

Criteria 16 and 20 failed under the [evidence rules](phase3b-plan.md#integrity-guarantees-and-failure-modes).
Revisit single-line path identity for every stage 3 manifest path and verify
the producer and consumer agree. Stage 2 is the last unaffected gate.
Phase 3A with BFD remains operational. No further stage is authorized.

Two other late losses stopped with exit 2 and no final marker. Changes to
private copies of a checker intermediate or header after their last observation
could still leave a published digest list stale. Keep the documented stable
workspace assumption. Standalone raw validation still accepts changes outside
the load such as an altered version note or appended bytes. The full stage 4
pin rejected both. Neither occurred in the ordinary runs.

The private report, commands, comparison by function and verified inventory
are under `local/phase3b-research/stage5.reaudit.53ZdoBuL/`. See `README.md`,
`comment.sh`, `name.sh`, `faults.tsv`, `functions.jsonl` and `evidence.sha256`.
Keep this area and its associated trials out of Git.

### Stage 3 manifest paths

**2026-12-18, STD-3.** A newline followed by `#extra` could turn the rest of
a report name into a comment and leave a different, valid filename on disk
in the first row. A successful strict digest check alone cannot prove identity.
The producer now requires `name.splitlines() == [name]` for every logical
checker key and every input and product path before writing its manifest.
This preserves spaces, tabs, Unicode and the two-space delimiter. A line
boundary raises `invalid manifest path` with an escaped name. Publication of
`after.sha256` still requires all inventory and transcript checks.

From the checkout in WSL, run the synthetic producer and receipt checks with
`~/.cache/kl2/venv/bin/python -m pytest -p no:cacheprovider tools/tests/test_mixed.py tools/tests/test_stage4.py -k "stage3_manifest or stage3_evidence or newline"`.
The receipt test reconstructs a legacy malformed delivery after a valid run.
It independently requires the receiver to reject the multiline path and leave
no completion marker. The real stage 4 driver was outside this recheck.

Private evidence under `local/phase3b-research/stage3.std3.IIe45B2u/` compares
`5434598` with the working tree. Both Gold builds rejected LF and LF followed
by a comment with exit 1. All four positive links matched the reference ELF,
map, transfers and 491/86/5 ordered digests. Independent BFD builds passed
A and B with Gold and the checker object cache hidden. The stable-input
assumption and earlier admission decision remain in force.

### Stage 4 after STD-3

**2026-12-18.** On Ubuntu-24.04 the [private driver](#stage-4-private-tests)
ran once per qualified Gold with the working-tree producer over `5434598`.
Each private namespace started with an empty tmpfs mirror and a tmpfs copy
of the 564 verified compiler files, including 188 objects. Both mounts were
read-only at driver entry. The driver created fresh layers for compilation
and provider selection. Each 414-row mirror list matched the intended sources.
The 67 files from each separate BFD build with Gold and checker objects
hidden matched operational Phase 3A and the corresponding split and control.

The [comparison](phase3b-plan.md#stage-4-integration-after-std-3) checked
the ordered rows and their targets, raw ELF, map, transfer report and
packages against the earlier runs. The positive load retained SHA-1
`e7c47daca9d3adcfcdcf35939958e3257d110109`. Both final manifests verified
with GNU SHA-256. The prior stage 5 rejection still applies.

From the qualified checkout in WSL, the local commands below check both
deliveries or repeat the tests in new directories. The private report
explains the pinned tool overlay needed for the input manifests.

```bash
d=local/phase3b-research/stage4.std3.y2x0sgMz
for i in 1 2; do sha256sum --strict -c --quiet "$(cat "$d/root$i")/complete.sha256"; done
bash "$d/repeat.sh"  # fresh runs only
```

### Stage 5 after STD-3

**2026-12-18.** The [independent decision](phase3b-plan.md#stage-5-after-std-3)
covers the uncommitted producer and tests over `5434598` in Ubuntu-24.04.
Two independent Gold executables with the approved SHA-256 each ran a direct
link and a full private driver with a new checker report. Two standalone
BFD builds used fresh bind mounts, with empty obj and mirror mounts and
the qualified Gold tree hidden. The original Phase 3A tree stayed in place.

Each driver started with a separate read-only tmpfs copy of all 564 compiler
files and an empty read-only mirror. The two runs used 36 distinct tmpfs
devices including their internal layers. An external reader reconstructed
the ordered lists and resolved the temporary paths against the corresponding
archives. GNU readelf, cmp, SHA checks and a separate ELF32 reader confirmed
the raw layout, symbols, relocation fields, edges and one-byte difference.
All positive packages equalled retail. Each causal package failed A and B
at 0x8eed4. The two report names containing LF, with and without a comment,
failed before Gold on both paths. Eleven additional single faults on the
first Gold path stopped the relevant publication. A fresh receipt rejected
both a changed version note and an appended tail even though the standalone
raw checks accepted those changes.

Private evidence is under `local/phase3b-research/stage5.std3.v1QE9RYG/`.
From the qualified checkout in WSL, use the delivered digest as `DIGEST`.
The first command checks the complete inventory including sibling roots.
The second creates fresh test directories and leaves the originals intact.

```bash
d=local/phase3b-research/stage5.std3.v1QE9RYG
bash "$d/verify.sh" "$DIGEST"
bash "$d/replay.sh"
```

The previous stops above are historical. Keep external inputs stable during
the run. No test establishes an atomic filesystem snapshot. Phase 3A remains
operational. Stage 6 was authorized separately.

### Stage 6

2026-12-18 · [Three separate one-object checks](phase3b-plan.md#stage-6)
over 5d76963. Phase 3A remains the operational build. No new compiler or
linker is required. Use the same Ubuntu-24.04 private mount setup and both
qualified Gold paths. Each Gold SHA-256 must be
`123bc33a797754dc72894f3f974176f994d1ccefae8fc2d3e45cc9a03b9370cf`.
Stable inputs, the pinned compiler cache path and the exact full checker
JSON are required. Never run a compiler replay over the live cache.

The local launcher creates a separate mount namespace for every job.
It verifies the original objects, installs read-only copies at the same
absolute paths and starts the compiler trials with empty private layers.
The raw command takes one candidate, `--gold`, `--check` and a new `--out`.
The acceptance driver adds receiver checks, two compiler runs, four
pre-link refusals, a real omission and a real causal link. Only the driver
can produce `complete.sha256`. Use the authenticated local replay below
from the repository root. Supply the separately recorded archive digest.

```bash
d=local/phase3b-research/stage3.stage6.zJ8eOXP9
bash "$d/verify.sh" "$DIGEST" && bash "$d/replay.sh"
```

The replay targets a fresh sibling. It runs ab_access, ht_bcommon and
ht_gblpara individually, in that order. Each object has a versioned record
under tools/. The raw receiver requires all 491 checker rows, 86 pre-link
rows and five outputs. Each completion has 124 rows. The omission and
mutation use retained.o without a separate data.o. See the private
README.md for the independent reader, controls and follow-up comparisons.

Both Gold paths reproduced the following complete SHA-256 values.

| Object | Raw ELF | Gold map | Edge table |
|---|---|---|---|
| ab_access | ac4a65a7ac5893dc6cf87e0f051321bb41814e81f034162022d6212240bb6e99 | 03a7cbc31b37ffb7c58089153bb473b16174ce99e4c1bd483bd9c416f1746fad | 988f21ef0fe1f9fb7481bfb2b2376bff6ed3a1847cbe68ea8ab0f06d1e7255f6 |
| ht_bcommon | 3bf8563f703c291efb54db06f9cd78a15b387b927320ca5176ac54726e6ac981 | 4c39b1f002c1629673c555c747ae8a17f5b3d9d77a7b06fa8f8070b9a6ab5f10 | 10a43855cbd620d028e7594b882700ed2243658fa3662e68828650d05145d21c |
| ht_gblpara | 1d1b9eac58274a4eb259d8da27dd0456f70d4eb9c27419b5b178108c9f84e55c | ee874d688c27ba019bdf36d102917dc1e5877448a42b32687b726a62342f1f96 | 03a3168b22f23dbb4145da0f8f6a6f194c22aba88a6c43f0a2e7a89c0f61800b |

### Stage 7

The first [HT pair](phase3b-plan.md#stage-7) attempt was a blocked diagnostic over
`dd3802c`. It uses the stage 6 pins, original paths and private mounts.
The raw driver still reproduces that failure and rechecks its inputs on
return from Gold. The [reader revision](#stage-7-reader-and-pair-reproduction)
adds separate positive and admission paths.

Run from the qualified Ubuntu-24.04 repository root with the same private
launcher as stage 6. Use a new directory for every reproduction. Verify
the archive first. The command below uses the local stage 6 manifest
digest measured at the start of this run. It checks consistency with
that snapshot. Independent provenance requires a trusted earlier copy.
`pre` mounts empty temporary caches and checks both full compilations
against the 564 originals. Each `direct-*` job mounts read-only copies.

```bash
set -eu
p=$PWD/local/phase3b-research
d=$p/stage3.stage6.zJ8eOXP9
bash "$d/verify.sh" 56150274af73e485569009b19924deda5f563cacf7fbbf7efdf116c2c764189b
t=$(mktemp -d "$p/stage3.stage7.XXXXXXXX")
cp "$d/launch" "$d/inside" "$d/test.sh" "$t/"
bash "$t/launch" pre
for n in one different-path-two; do
    KL2_TEST_GOLD="/root/kl2-gold.L3r97fNQ/final/$n/ld.gold" \
        bash "$t/test.sh" "matrix-$n" tools/tests/stage7_gold.py
    rc=0
    bash "$t/launch" "direct-$n" "$n" tools/tests/stage7.py --out "$t/$n" || rc=$?
    test "$rc" = 1
    test ! -e "$t/$n/mixed/mixed.elf"
    test ! -e "$t/$n/after.sha256"
    log="$t/$n/mixed/gold.log"
    test "$(tail -n 1 "$t/direct-$n.trace")" = "stage 7 blocked: gold exit 1 or diagnostics, see $log"
    test "$(wc -l < "$log")" = 8
    test "$(grep -Fc 'invalid STB_LOCAL symbol in external symbols' "$log")" = 4
    for marker in gcc2_compiled. __gnu_compiled_c; do
        test "$(grep -Fc "multiple definition of '$marker'" "$log")" = 1
    done
done
```

The synthetic suite needs no private game data when run separately with
the pinned linker and the project test environment. It varies only
`.symtab.sh_info` in generated fixtures. Three combinations link.
The fourth reproduces four binding errors and two multiple definitions.

For the real pair, inspect `mixed/commands.jsonl`, `mixed/gold.log` and
`mixed/mixed.map` together. The two original objects follow `retained.o`.
The duplicate names are `gcc2_compiled.` and `__gnu_compiled_c`.
`ht_bcommon.sha256` and `ht_gblpara.sha256` each cover 491 ordered rows.
`before.sha256` has 89 rows including both records, objects and receipts.
The separately assembled `retained.o` has SHA-256
`e3792c05c6178e521bf70378958d685e0a7f6690cafc072964933c1229ac324b`.
The map from the failed link has SHA-256
`0feaf03fcaf9b4fb1ad4fa6413643d3e77db2d549c9c929e3397d30ac2fbe429`.
The first revision produced no positive pair digest.

### Stage 7 reader and pair reproduction

The 2026-12-19 authorization covered a separate experimental Gold revision
and the original HT pair. Keep the preceding failure as a negative control.
The [reader decision and pair gates](phase3b-plan.md#stage-7-reader-qualification)
apply to NTSC-U on the tested WSL Ubuntu-24.04 host only.

| Input or output | SHA-256 |
|---|---|
| Ubuntu Binutils 2.42 orig archive | `f6e4d41fd5fc778b06b7891457b3620da5ecea1006c6a4a41ae998109f85a800` |
| First patch, unchanged `tools/gold-mips.patch` | `d95f645beb207f95d704a03b559d1b25616937bb59477c738a485abc91a3caf9` |
| First revision, both controls | `123bc33a797754dc72894f3f974176f994d1ccefae8fc2d3e45cc9a03b9370cf` |
| Second patch, `tools/gold-reader.patch` | `e2ba88f8e4c0506b1375507f7c1565206a7c417570c0054b5527aeadfacdb90a` |
| Final `gold/mips.cc` | `d55ad2a1f60b62bae7f0c2afa5494d5c67f63df7c27571feef4e8ed7c307c94e` |
| Final `gold/fileread.h` | `b7c504126967968a63ba957bab4d4e5b84bf8c23bafbc397b0a326491da8cdbd` |
| Reader revision, both clean builds | `ef820544a56d157e93a00107a4bc31bda11b578aba125b29c2067b64497a9265` |

Two independent measurements in `alpha` and `beta-two` preceded the pin.
Two fresh CLI builds in `/root/kl2-reader.9HYIvcdT/final/{one,different-path-two}`
reproduced the same patched tree, config.h, Gold object files and binary.
The previous revision has the same config.h. Sixteen compiled units changed,
including MIPS and users of File_read. Full build logs record patch order
(zero fuzz), configure flags, GCC/G++ 13.3.0, ld 2.42, Make 4.3,
CFLAGS `-O1 -g0`, CXXFLAGS `-O0 -g0` and `make -j16 MAKEINFO=true all-gold`.
The CLI verifies archive, patches, source states and executable independently.
Do not derive a trusted digest from a first local build. Reuse accepts only
the selected revision. The full pair driver requires the reader and runs
the authenticated open descriptor.

Use the existing pinned host packages, historical compiler, original object
cache and private launchers from this machine. The first directory contains
the baseline and superseded prototype. The second holds the final runs.
Check the external inventory digest from the handoff before copying anything.
The private mount wrapper isolates the checker cache and mirror and uses the
original paths. Do not run the real drivers in the host mount namespace.

```bash
set -eu
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$PWD/tools:$PWD/tools/tests"
p=$PWD/local/phase3b-research
base=$p/stage3.stage6.reader.wSsrGRig
saved=$p/stage3.stage6.reader.JPMIVSUc
echo "19ab7f439c845ee7cdefe312203caf9a28468795d7dfac999c0da9df5029d592  $base/seal.py" | sha256sum -c -
python3 "$base/seal.py" verify "${READER_INVENTORY_SHA256:?supply independent receipt}"
export t=$(mktemp -d "$p/stage3.stage6.reader.XXXXXXXX")
cp "$saved"/{launch,inside,test.sh,singles} "$t/"
w=$(mktemp -d /root/kl2-reader.XXXXXXXX)
mkdir "$w/final"
echo "$w" > "$t/build.root"
archive=/root/kl2-gold.L3r97fNQ/final/binutils_2.42.orig.tar.xz
v=/root/.cache/kl2/venv/bin/python
bash "$t/launch" pre
bash "$t/launch" bfd-before
export KL2_TEST_STOCK_GOLD="$p/gold.gWe9w1/usr/bin/mips-linux-gnu-ld.gold"
for n in one different-path-two; do
    "$v" tools/kl2build.py prepare-gold --reader --archive "$archive" --out "$w/final/$n" > "$t/build-$n.log" 2>&1
    export KL2_TEST_GOLD="$w/final/$n/ld.gold"
    bash "$t/test.sh" "abi-$n" tools/tests/gold_matrix.py
    bash "$t/test.sh" "synthetic-$n" tools/tests/stage7_gold.py
    bash "$t/test.sh" "reader-$n" tools/tests/gold_reader.py
done
unset KL2_TEST_GOLD
cmp "$w/final/one/ld.gold" "$w/final/different-path-two/ld.gold"
bash "$t/singles" before > "$t/singles-before.log"
bash "$t/singles" new > "$t/singles-new.log"
```

For the 188-object comparison copy `symbols.json`, `screen.py`,
`compare-screen.py`, `legacy.py`, `single-check.py`, `reader.py`, `gp.py`
and `data.py` from `$saved` into the new directory. Each scan checks the
original digests and uses the earlier private non-retail scripts and fixtures.

```bash
"$v" "$t/screen.py" /root/kl2-gold.L3r97fNQ/final/one/ld.gold old-screen
for n in one different-path-two; do
    "$v" "$t/screen.py" "$w/final/$n/ld.gold" "screen-$n"
done
"$v" "$t/compare-screen.py"
"$v" "$t/legacy.py"
"$v" "$t/single-check.py" before new
```

After reviewing those checks, run the two-provider experiment only.
The raw driver authenticates both records. The full driver repeats the link,
reconstructs the receipts, archives the predictions, compiles private copies
and runs the controls before publishing the final local inventory.

```bash
for n in one different-path-two; do
    bash "$t/launch" "direct-pair-$n" "$n" tools/tests/stage7.py --out "$t/positive-$n"
    bash "$t/launch" "direct-pair-admit-$n" "$n" tools/tests/stage7_run.py --out "$t/admit-$n"
    sha256sum -c --strict --quiet "$t/admit-$n/complete.sha256"
done
bash "$t/launch" bfd-after
bash "$t/launch" post
```

Every job and output directory must be fresh. Recheck exact membership and
order as well as digests. The private `faults.py` and `faults.sh` exercise
the receiver and publication on copies. Copy both into `$t` and run
`bash "$t/faults.sh" admit`. To repeat the independent ELF reading, also
copy `reference.py`, `read-retained.py` and `check-pair.py`. Run
`bash "$t/launch" direct-pair-reference one "$t/reference.py" gp`,
then `"$v" "$t/read-retained.py"` and `"$v" "$t/check-pair.py"`.

To revert tool selection, omit `--reader` with a fresh build directory or
select the preserved first revision explicitly. Its stage 7 failure above
must recur. Keep earlier binaries and evidence separate. BFD remains the
only operational linker. No retail, compiler or cache restoration is needed.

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
