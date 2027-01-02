# Matching: what counts, how it is checked, how progress is measured

Read this before you claim, count or record a match, interpret a DIFFER or ERROR, or change
`tools/kl2lib/compare.py` or `tools/kl2lib/progress.py`.

## Status of a function

| Status | Meaning | How you know |
|---|---|---|
| Not decompiled | The symbol map has the function, but no translation unit (TU) in `src/` defines it | the map |
| Reconstructed | Source exists, but its TU does not compile with the project toolchain | `check` prints the compiler error |
| Unverifiable | ERROR: it compiles, but the checker cannot decide (for example, a referenced name is not in the map) | `check` notes |
| Partial match | DIFFER: compiled and compared; the number of differing words is its distance. It is 0 when only the TU's data placement disagrees, and the notes name the section | `check --diff` |
| Inline-asm match | EXACT with `inline_asm=True`; **not counted** | `check` flags it and exits 1; `--record` refuses it |
| Matching | EXACT and recorded in `tools/matched.tsv` | `check SRC --record` |
| Integrated and validated | Matching, committed, and `verify` passes on that commit | `verify` |
| TU match | Every function and every data item of the TU match, and they imply one place per section, code included | not reported by any tool yet; a recorded layout inconsistency rules it out (docs/status.md) |
| Whole-executable match | A linked executable identical to retail (SHA-1) | Assembly baseline verified by `tools/kl2build.py validate` (Phase 3A, docs/toolchain.md) |

Only **Matching** counts toward progress, and progress counts functions, never TUs or the executable. Code is never assumed to match because it exists or compiles.
Changing these definitions is a policy change for the maintainer (see AGENTS.md).

## Metrics

`tools/kl2.py progress` reports two numbers, from the ledger and the retail executable:

- **Functions**: ledger entries / functions that the map places in `.text`, named or `func_XXXXXXXX`.
- **Bytes**: the sum of the spans of matched functions / the sum of all spans. A span runs from a
  function's address to the next mapped function, or to the end of `.text`, so it includes alignment
  padding. Bytes before the first mapped function are outside every span and are reported separately.

The current values are in docs/status.md.

Limits of the denominator:

- It includes the SDK, C and C++ runtimes, and startup code. The working range in docs/status.md
  is an address-based breakdown for planning. All spans still count in the official totals.
- It relies on the map's function boundaries. A missing boundary makes the previous function's span too
  long (docs/status.md lists known map problems).

`progress` refuses to count a ledger entry that does not start a retail function and exits 1. The
numbers mean something only after `verify` passes on the same tree. Upstream's progress site and README
badge come from `tools/cabbiter.py` and are not comparable (see the last section).

## How `check` decides

`check` compiles a TU with the project flags (docs/toolchain.md), reads the object file, finds each
function's retail address, and compares the function word by word:

- **Size.** The candidate must be exactly as long as the retail function. After it, retail may contain
  only zero padding shorter than 8 bytes, the most a function aligned to 8 needs. Words that only one side has count as differing.
- **Plain words** must be identical.
- **Relocated words.** The non-address bits (opcode, registers) must be identical, and the address the
  relocation encodes must resolve to the address retail encodes:
  - `R_MIPS_26` (`jal`, `j`): target = field << 2 | (pc + 4 & 0xF0000000);
  - `R_MIPS_HI16` / `R_MIPS_LO16`: the pair's full address, hi << 16 plus the sign-extended lo. GNU `as`
    may pair a `%hi` with a `%lo` in another function when both use the same literal; the checker then
    uses an equivalent pair inside the function;
  - `R_MIPS_GPREL16` / `R_MIPS_LITERAL`: `$gp` plus the offset; for local symbols the object's `gp0`
    (from `.reginfo`) is part of the addend;
  - `R_MIPS_32` (jump tables, function tables, pointers in data): the word itself.
- **Named functions and globals** resolve through the map. The object's name, or its GCC 2 demangled
  form (`srand__6randMTUi` becomes `randMT::srand`), must have one map address, and retail must encode
  it. A function this TU defines resolves to the address `check` found for it (below), so a call to this
  file's `Init` cannot be satisfied by another file's `Init`. A name defined elsewhere that the map
  gives several addresses is ERROR: the linker binds it to one definition, and the map cannot tell which.
  Two functions of one TU that resolve to the same address are both ERROR: one of them is misnamed.
  A global this TU defines and the map places is also checked as the TU's data (below).
- **Statics, literals and anonymous data** defined in the TU are checked by layout, not by name, since
  the map's names for statics are unreliable. A global defined in the TU that the map names more than
  once, or not at all, is checked the same way. Each referenced item must hold retail's bytes from its
  offset to the next referenced offset or symbol, with its own relocations resolved recursively, and
  must land in the retail section of the same name (`.sbss` in `.sbss`, `.lit4` in `.lit4`). The
  linker does not merge literal pools: each object's `.lit4` is one block in retail (docs/toolchain.md),
  so literals are checked like any other data.
- **One place per section.** The linker moves a TU's data sections as blocks, literal pools included,
  so every reference of every function of the TU, including a global the map places, must put each
  section at the same address. Otherwise the functions that disagree are DIFFER.
- **A place must be confirmed.** A non-zero byte or a pointer of an item that matches retail confirms
  its place, and so does the map naming the item there. Where nothing confirms any item of a TU's
  section (they are zero-initialized, or their other bytes differ), the references prove only the
  distances between the items: any zero bytes in retail would fit one item, and retail may read another
  file's globals where the TU puts several statics. Then a function that would otherwise be EXACT is
  ERROR, unless the map confirms the place: it names one of the items there, or, where the TU uses two
  or more items, a map symbol of exactly the section's size starts there (upstream's `HR_PREAD`, 0x3C
  bytes at `hr_pread.c`'s `.sbss`). For a single item such a symbol is the item under another name,
  which decides nothing. The map is evidence here, not authority: it never makes a place that other
  references contradict right.
- **Self-references** (jump tables) must point into this function at its retail address.
- A reference to a section the object does not load (for example a debug section) is **ERROR**.
- Anything the checker cannot verify is **ERROR**, never EXACT. ERROR outranks DIFFER.
- A TU that defines no functions verifies nothing, so `check` exits 1 for it.

**Finding the address.** `check` looks the name up (raw or demangled) among map entries that start a
function. If the name occurs more than once, other functions of the same TU that resolve uniquely give
the TU's base address. Where no function of that section has a unique name (a TU of static functions,
like `src/abe/sample.c` and `src/take/t_sample.c`), the one placement that keeps the most of them at
their distances in the object gives it; the copies' code never decides, and a tie, which includes a
lone function, stays ambiguous. Otherwise it reports ERROR; pin the address with `-f NAME=0xADDRESS`.
`verify` pins every ledger entry to its recorded address.

### Inline asm and hardware helpers

The checker reports byte equality and assembly use separately. A function with
`inline_asm=True` can be EXACT, but `check` exits 1 for it, `--record` refuses it and
`verify` rejects it. A function defined by top-level assembly or an included `.s` file
has no compiler `.ent` outside `#APP` and is always flagged. Two top-level blocks
can be one asm statement with embedded delimiters, so the checker also flags
functions between them. An unmatched `#NO_APP` makes all function boundaries
in the TU untrustworthy and flags every function.

For hardware helpers, a compiler-generated function is exempt only if **every** `#APP` … `#NO_APP` block
meets both rules below. One rejected block flags the entire function.

1. **Header origin.** Put hardware operations in an audited `static inline` helper.
   `HARDWARE_HEADERS` in `tools/kl2lib/compare.py` currently covers direct `.h` files
   and `cmath` in `include/sdk/` under the actual build root. Neither
   `src/abe/ab_vu0.h` nor `include/vu0_macro.h` is admitted. Each additional header
   needs an explicit entry, audit and test. The compiler's STABS file and line
   must identify an asm statement both in the header's inclusion in `.i` or `.ii`
   and on the same physical line in the real header under the build root.
   Local variable and scope records leave this location intact. The checker
   rejects line remapping in the TU or its include chain. Comments and strings
   such as `// #1` and `"#0"` are harmless.
   A header macro expanded in game code has the caller's location, just like
   raw asm in `.c` or `.cc`. Missing or ambiguous evidence gives no exemption.
2. **Hardware instructions only.** Each block must be complete and contain at
   least one instruction. Use one instruction per line. The exact sets are
   `HARDWARE_OPS`, `VECTOR_OPS` and the explicit cases in `_hardware_instruction`.
   They cover VU0 arithmetic and transfers with ordered component masks,
   `lqc2`/`sqc2` with a vector register and `lq`/`sq` with a general-purpose register,
   `qmtc2`/`qmfc2`, `cfc2`/`ctc2`, `sync` (also `.l` and `.p`), `ei` and `di`.
   Labels, statement separators, branches, jumps, calls (including
   `vcallms`), general-purpose arithmetic and ordinary loads/stores are excluded.
   All four quadword transfers require a decimal or hexadecimal literal in
   `-32768..32767` followed by a base register in parentheses. For example,
   `lq $6,0($5)` and `sq $6,16($4)` use GPRs for both operands. Symbols and
   larger offsets can require extra address arithmetic and are rejected.

The maintainer also approved the following complete blocks. `_hardware_block` checks the whole sequence
after the same header checks. No other assembler directives are accepted.

- A single `.set noreorder` on the first line of a VU0 block. The rest must be VU0 operations and
  contain more than just waits or `vnop`. The directive affects scheduling of following instructions.
- The three lines `.set noreorder`, `lq $14, 0(src)`, `sq $14, 0(dst)`, with GPR bases. The
  register, zero offsets and order are fixed.
- A single `mfc0 GPR, $12` to read COP0.Status. The retry loop and bit tests are C.
- The six lines `mfc1 $6, $f0`, `qmtc2 $6, $vf4`, `vsqrt Q, $vf4x`, `vwaitq`, `cfc2 $6, $vi22` and
  `mtc1 $6, $f0`. The two FPU transfers are confined to this exact VU0 square root.
- In `ee_vu0_geometry.h`, the pair `cfc2 $2, $vi16` and `andi $2, $2, 0xC0` reads the accumulated
  clip flags. The separate bounds block is exactly `sqc2 $vf7, 0($4)`, `sqc2 $vf8, 0($5)`, `nop`.
- In `ee_qword.h`, `ee_store_xyz` saves XY, exchanges X and Z and saves Z, preserving W.
  The complete block is `sd R, D($4)`, `pexew R, R`, `sw R, E($4)`. Only the three observed
  `(R, D, E)` tuples `($6, 0, 8)`, `($7, 16, 24)` and `($8, 32, 40)` are accepted.

**Kernel traps.** In `include/sdk/ee_syscall.h` the usual block is a single `syscall`. C binds the
selector and arguments. Only `iWakeupThread` and `iSuspendThread` in `src/sdk/libkernel.c` may use
the pair `addiu $3, $0, -47` then `syscall` in `ee_interrupted_thread_id`. The physical and expanded
statement must agree with `INTERRUPTED_THREAD_READ`. Both forms require the function's only block,
with no operand on the trap.

**MMIO.** Only SDK sources directly under `src/sdk/` may use the fixed port helpers in
`include/sdk/ee_mmio.h`. The checker pins the physical header and its numbered expansion, including
the C base and return expression. Each block is one `ori R, R, imm` with the same `$2` or `$3` for
both operands and the exact hexadecimal low half at that site. C performs the access. The retail
tests cover 29 sites for 23 ports, including GS_BUSDIR at 0x300DD4. Polling reads remain volatile.

**CD/DVD publication.** The sole block in each of the ten `CD_PUBLICATION_SITES` in
`src/sdk/libcdvd.c` is empty. The pinned `ee_cd_publish.h` helper uses
`__asm__ volatile("" : : "m"(*id) : "memory");` to order stores before the semaphore load.
The checker requires `cdPublishBeforeSignal(&id)` immediately followed by `SignalSema(id)` in
both the source and the expansion. `cdvd_exit` uses `cb_semid`, `sceCdBreak` uses
`_sceCd_scmd_semid` and the other eight use `ncmd_semid`. A wrong memory operand can leave every
retail word unchanged, so byte comparison alone cannot establish this dependency.

**VU0 matrix transpose.** Only the two wrappers in `src/sdk/libvu0.c` may use the following MMI
blocks in `ee_transpose_columns`. The checker pins lines 300..358 of `include/sdk/ee_vu0_vectors.h`
and the matching expansion in the `.i` file. It checks each wrapper's constant selector and the
ordered STABS lines. Each row is one complete block. `sceVu0TransposeMatrix` uses all eight rows
from 0x304C08. `sceVu0InversMatrix` uses only the first seven from 0x304C60, with separate VU0
blocks for the translation. C emits the integer loads and stores. No game code gains an MMI exemption.

| Header line | Instruction |
|---|---|
| 330 | `pextlw $12, $9, $8` |
| 331 | `pextuw $13, $9, $8` |
| 332 | `pextlw $14, $11, $10` |
| 333 | `pextuw $15, $11, $10` |
| 334 | `pcpyld $8, $14, $12` |
| 335 | `pcpyud $9, $12, $14` |
| 336 | `pcpyld $10, $15, $13` |
| 352 | `pcpyud $11, $13, $15` |

**Public GNU runtime.** The only non-header exception is the single native `umul_ppmm` expansion in
the approved GCC 2.95.2 integer wrappers. It is separate from the hardware instruction sets. The
wrapper path, physical source and `L_` selector must agree. `runtime_sources` verifies the release,
including `gcc/longlong.h` and `gcc/libgcc2.c`. `GNU_PRODUCTS` identifies the full preprocessed input by
SHA-256 after replacing the actual build root and cache prefixes with `<build>/` and `<cache>/`.
The file STABS record identifying `libgcc2.c` precedes `.ent` in these objects. The line record must
locate the product at line 300 or 631, as appropriate, with the measured pair of registers.
Exactly one `multu` is admitted as the sole assembly block. A product in a game or SDK file remains
flagged. The real-compiler tests alter operands, markers, selectors, paths and preprocessed input
independently and exercise all five wrappers.

These checks affect only the flag. All retail, address and ledger checks still apply. The compiler and
assembler tests cover the accepted sequences, wrong operands, extra instructions and missing header evidence.

### Correcting retail boundaries

For a missing entry, establish the preceding exit and its delay slot, any zero padding, the separate entry
and an unflagged EXACT match on both sides. A false cut needs continuous flow, no evidence of an independent
entry and an unflagged EXACT match across the entire span. Keep the maps consistent and test the corrected
spans against the retail ELF. Record the old and new function totals. Splitting or joining adjacent spans
leaves the mapped byte denominator unchanged.

## The ledger

`tools/matched.tsv` lists what `check --record` proved: address, symbol, source and size. It counts only
while `verify`, which re-proves every line, passes on the same tree.

- Lines are added only by `check SRC --record`. It refuses, and exits 1, for a function flagged
  for inline asm, for an address where the map does not give the function's name (a pin can make
  code EXACT at another function's identical bytes), and for an address another source already holds.
  A function of the same source that moved or was renamed keeps a single line.
- The ledger never lists one address, or one function of one source, twice. `verify` also fails a line
  whose address the map no longer gives that name.
- When a line stops holding (a stricter checker, a map fix, a rewritten TU), remove it in a change that
  says why, and note the function in docs/status.md.
- After a merge conflict, keep the lines of both sides, sorted by address, then run `verify`.

## Known limits of the checker

- It does not link. Link order and alignment between TUs are not verified; only a whole-executable build
  could. `check --all` adds an advisory report of what a link would reject across the compiled TUs: a
  global defined in two files, a mangled name nothing defines, a name used that only a static defines.
  It changes no function's status, and `check --all --json` prints it to stderr, as `link:` lines.
  Several sources EXACT at one address are listed too; `--record` keeps the line recorded first.
- Whether a symbol is static or global is not compared with retail.
- **Code layout.** EXACT is decided per function, at its own retail address. The order and sizes of a
  TU's functions are proven only by linking, so EXACT functions of one TU can imply different code
  bases. In `src/nakano/objkazd.c` the candidate `ObjIki` is 0x40 bytes longer than retail's, so the
  ledger entries before it place the TU's `.text` at 0x001A5CA0 and those after it at 0x001A5C60.
  The maintainer decided that EXACT stays per function; such a TU is not a TU match (docs/status.md).
- **C++ names.** The map spells C++ functions without parameter types (`randMT::srand`), and a free C++
  function like a C function. An object name with the wrong parameter types, or a C++ function that
  should be `extern "C"`, still resolves to the right address; only linking, or the demo's debug symbols, would catch it.
  Mangled names are verified once that evidence exists, never guessed (docs/status.md).
- Data is compared only where a function references it. Unreferenced data in a TU is not checked.
- A map symbol that covers a TU's section exactly confirms its place, as above. Such a symbol could, in
  principle, be one global of another file with that exact size; nothing in the map tells them apart.
  Since 2026-12-04 it confirms 107 ledger entries (`hr_pread.c`, `hr_preak.c`, `hr_pream.c`;
  docs/status.md).
- Confirmation can be circular: a pointer that matches confirms its item's place, and the place is what
  made the pointer match. Items that only a DIFFER sibling uses still count toward a section's
  confirmation.
- A callee the map gives several addresses makes its callers ERROR even when retail calls the right
  copy. The fix is in the map: tell the copies apart, with evidence (docs/status.md lists the cases).
- When a TU's references place a section at two addresses, every function that uses that section is
  DIFFER, including those whose references fit the real place. Fix the TU's data layout first.
- It trusts the map for names and function boundaries (see "Metrics"). The boundaries are incomplete:
  starts after a tail call are not all in the map yet (docs/status.md).

## Tests

`tools/tests/test_compare.py` builds objects and retail images by hand, so every case states exactly
what both sides contain. Its assembly fixtures test the header and opcode rules.
`tools/tests/test_integration.py` compiles real TUs. It checks hardware helper provenance in C and C++
and catches two deliberate regressions in private copies, a field swapped for its neighbour (which a
checker that masks relocations would accept) and a changed constant. It also checks the exit status of
`check` (matches, mismatches, flagged asm, a TU without functions, bad input) and that `verify` fails on
a ledger line that does not hold. `tools/tests/test_cli.py` checks that a source path cannot leave `src/` and what `compare` lists, and `tools/tests/test_binary.py`
that an executable other than the retail revision is refused. `tools/tests/test_progress.py` covers the
ledger rules above. A change to the checker needs a test that fails without it. Run the tests as shown in
docs/toolchain.md; on Linux/WSL after `setup`, none may be skipped.

## Why not `tools/cabbiter.py`

Upstream's CI reporter can call a non-matching function a match:

- it compares only as many instructions as the candidate has;
- it skips relocated instructions and jumps whose operands differ;
- it reads only the first relocation section of the object;
- it keys duplicate names by the last one;
- it always exits 0.

It is kept unchanged for upstream's CI, but `tools/kl2.py check` is this repository's reference.
