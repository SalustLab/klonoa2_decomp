# Toolchain, target executable and environment

Read this before you set up a machine, touch compiler flags or headers, or handle the disc image.
Values marked "measured" were checked on 2026-12-03 with the commands named; everything else is labeled.

## Target executable

| Item | Value |
|---|---|
| Game | Klonoa 2: Lunatea's Veil, NTSC-U (SLUS-20151); volume `KLONOA2US`, NAMCO LIMITED, created 2001-05-29 |
| `SYSTEM.CNF` | `BOOT2 = cdrom0:\SLUS_201.51;1`, `VER = 1.00`, `VMODE = NTSC` |
| Executable | `SLUS_201.51`, 3,208,684 bytes, SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`, MD5 `3dfe8066a57a597429a5e39d8a8eed9a` |
| Disc image used here | 1,302,233,088 bytes, SHA-1 `d46e0e090f33c324c691ccbadc3cc1b16f405b8a` (other dumps of the same disc may differ; only the executable's hash is checked) |
| ELF | MIPS little-endian `ET_EXEC`, entry 0x00100008, one `PT_LOAD` at 0x00100000, stripped (no symbols) |
| `$gp` | 0x003FE070, set by the entry code at 0x00100048 |
| Game IOP module | `M/KL2.IRX`, 145,640 bytes, SHA-1 `16441f1ba02d5fbe5bf0a886bdf083adf6ea408f`; its source is `iop/` |

Sections (measured with pyelftools):

| Section | Address | Size | Notes |
|---|---|---|---|
| `.text` | 0x00100000 | 0x22DF14 | code; 7,962 functions in the map |
| `.vutext` | 0x0032E000 | 0x3870 | VU microcode; its source is `vu/` |
| `.data` | 0x00331900 | 0xAA314 | |
| `.vudata` | 0x003DBD00 | 0xE700 | |
| `.rodata` | 0x003EA400 | 0xBB30 | |
| `.gcc_except_table` | 0x003F5F80 | 0x94 | |
| `.lit4` | 0x003F6080 | 0x41E0 | float literals, one block per object, not merged: 4,216 words, 646 distinct values (2π appears 1,001 times) |
| `.sdata` | 0x003FA280 | 0x1F08 | small data (`$gp`-relative) |
| `.sbss` | 0x003FC200 | 0x6FC | zero-initialized small data |
| `.bss` | 0x003FC900 | 0x269144 | |

There are also `.DVP.ovlytab` and many `.DVP.overlay` sections for VU overlays. Other files on the
disc: IOP modules in `M/` (`LIBSD`, `MCMAN`, `MCSERV`, `PADMAN`, `SDRDRV`, `SIFCMD`, `SIO2MAN`,
network modules, `IOPRP*.IMG`), and data (`KLDATA.BIN`, `BGMPACK.BIN`, `PPTPACK.BIN`,
`HEADPACK.BIN`, `BGM*.AC3`, `SR.SMV`).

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
tests need setup and are skipped without it, so after setup the run must report none skipped (`-rs`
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

The upstream CMake build (`cmake -DCMAKE_TOOLCHAIN_FILE=cmake/ps2_ee.cmake`) uses the Sony SDK's own
compiler (`$SCESDK/ee/gcc/bin/ee-gcc`), `crt0.s`, the linker script `app.cmd` and the libraries
`m cdvd graph dma vu0 dev sdr pad ipu`. These are proprietary and absent here, so the full build cannot
run. That is a blocker for whole-executable matching (docs/status.md). `tools/kl2.py` compiles and
compares TUs without linking, so it needs none of them. The CMake files and CI are left unchanged.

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
