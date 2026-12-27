# Klonoa 2: Lunatea's Veil decompilation: agent guide

This is the canonical guide for every agent and human contributor; `CLAUDE.md` only imports it. Keep it
short and move details into the documents under "Read when".

## Goal

Rewrite the game in C and C++ that the original compiler turns into byte-identical machine code, function
by function, for the NTSC-U retail executable `SLUS_201.51`. Preserve behaviour, side effects, ABI,
alignment, data layout, calling conventions, compiler quirks and original bugs. Do not modernize, port or
prettify. Current numbers, blockers and open decisions are in docs/status.md.

## Read when

| Before you... | Read |
|---|---|
| set up a machine, touch flags or headers, or handle the disc image | docs/toolchain.md |
| claim, count or record a match, read a DIFFER or ERROR, or change the checker | docs/matching.md |
| choose work, or record a finding, near miss or blocker | docs/status.md |
| reuse an idea, tool or file from another project | docs/research.md |

## Evidence hierarchy

1. **The retail executable** `game/SLUS_201.51` (SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`) is the
   only definitive reference. A function is decompiled when `tools/kl2.py check` says EXACT, not before.
2. **Measurements** on it with the pinned compiler: tool output you ran and can quote.
3. **Auxiliary evidence**, never proof of a match:
   - the symbol map `tools/symbol_addrs_all.txt` (it has known errors);
   - Demo Disc 2.3 debug symbols;
   - data recovered from Phantasy Reverie Series' `Assembly-CSharp.dll`;
   - the existing code in `src/`;
   - other decompilation projects.
4. **Inferences and hypotheses**, labeled as such.

Existing code is not matching code until the checker says so. In notes, commits and reports, keep facts,
inferences, hypotheses and unknowns apart, and give the command behind each fact.

## Repository map

| Path | Content |
|---|---|
| `src/<author>/*.c`, `*.cc` | Game code. One translation unit (TU) per original source file; names come from the demo's debug symbols |
| `include/*.h`, `src/**/*.h` | Shared types, structs and globals (`types.h`, `gbl.h`, `objwork.h`, ...) |
| `include/sdk/` | Clean-room stand-ins for Sony SDK headers (policy: docs/toolchain.md) |
| `iop/`, `vu/` | IOP module and VU microcode sources; the tools do not cover them yet |
| `tools/kl2.py`, `tools/kl2lib/` | Setup, compile, compare, ledger and progress. Their tests are in `tools/tests/` |
| `tools/matched.tsv` | Ledger of EXACT functions. Only `check --record` adds to it; `verify` re-proves it (rules in docs/matching.md) |
| `tools/symbol_addrs_all.txt` | Map of the known functions (named, or `func_XXXXXXXX`) and data; some boundaries are still missing. `symbol_addrs.txt` holds the named ones and a few `func_XXXXXXXX` |
| `CMakeLists.txt`, `cmake/`, `.github/`, `tools/cabbiter.py` | Upstream's full build and progress reporter. They need the proprietary SDK; leave them unchanged |
| `game/` | Your disc image and the extracted executable. Ignored by Git except `game/README.md`; nothing else from it is ever committed |

## Commands

Run them from the repository root. From Windows, `python tools\kl2.py ...` re-runs itself inside WSL.
Exit status: 0 success, 1 something not proven (a mismatch, a compile failure, flagged asm, a TU without
functions) or a failed verification, 2 a usage or environment error.

```sh
python3 tools/kl2.py setup                      # once: compiler, virtualenv, executable from game/*.iso
python3 tools/kl2.py asm hEvObjMukiChange       # retail disassembly (name or 0xADDRESS), calls annotated
python3 tools/kl2.py check src/abe/ab_access.c  # compile one TU, compare its functions: EXACT/DIFFER/ERROR
python3 tools/kl2.py check SRC -f NAME --diff   # one function, candidate and retail side by side
python3 tools/kl2.py check SRC --record         # add the TU's EXACT functions to tools/matched.tsv
python3 tools/kl2.py check --all                # every TU: summary and the closest non-matching functions
python3 tools/kl2.py compare OLD.json NEW.json  # per function, what changed between two `check --all --json`
python3 tools/kl2.py verify                     # regression gate: re-prove every ledger entry
python3 tools/kl2.py progress                   # matched functions and bytes, with their denominators
python3 tools/kl2.py demo-align                 # pair Demo Disc 2.3 functions with retail's (needs local/demo/)
python3 tools/kl2.py prs-align                  # index the PC port's ILSpy output (needs local/prs/; docs/research.md)
~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs   # tool tests (Linux/WSL); after setup, none skipped
```

`check --json` gives the same results to scripts. `check` prints where it keeps the compiler output
(`.s`, and `.i`/`.ii` to use as context for m2c or a permuter).

## Workflow

Follow every step for every matching task. If a step cannot run, say so in your report.

1. **Inspect** `git status` and `git log -5`. Never discard uncommitted work you did not create.
2. **Read** docs/status.md, plus docs/matching.md or docs/toolchain.md for the area you touch.
3. **Confirm the baseline**: `verify` passes. Note the `progress` numbers.
4. **Choose a coherent batch**: functions of one TU or one subsystem (see "Choosing work").
5. **Investigate**: the retail disassembly (`asm`), callers and callees, the data the function touches,
   the types in the headers, and what already matched neighbours show about the compiler.
6. **Reconstruct** plausible original source: the types, control flow and expressions a programmer of
   the time would have written, in the function's original TU and position.
7. **Compile and compare** with `check SRC -f NAME --diff`.
8. **Iterate** on the differences you observe, one hypothesis per change. Stop by the rules below.
9. **Validate**: EXACT, `inline_asm=False`, at the expected address.
10. **Check for regressions**: `verify` passes, and the totals `check --all` prints are no worse than the
    "Now" column of docs/status.md. It exits 1 while any function is not EXACT, has flagged asm or does not
    compile, so read the totals, not the exit status, and check that its link report names nothing you
    added. For a change to headers, the map or the tools, keep `check --all --json` from before and after
    and list what changed with `compare`. Headers are shared.
11. **Audit** your diff: no artificial matching (see "Integrity"), no unrelated edits, plausible code.
12. **Record**: run `check SRC --record`, then add findings, near misses and blockers to docs/status.md.
13. **Prepare integration**: one coherent change per TU or batch, with a commit subject like
    `<subsystem>: <what>` (for example `take: Decompile view.c`). Commit only when the maintainer
    asks, and never push.

**Done** means the function is EXACT with `inline_asm=False`, recorded, and `verify` passes on the same tree.
A task is done when every function it claims is done, the `check --all` totals did not get worse, the
tool tests pass if tools changed, and docs/status.md records what changed.

### Method

- Decode what a DIFFER or ERROR note points at before you edit. A wrong literal, the order of data
  definitions or a missing map name is often the whole difference.
- Treat m2c output as a draft and rewrite it. Use the `.i` file `check` keeps as its context. m2c is
  optional, and `setup` does not install it (docs/research.md).
- When registers or scheduling differ, try in turn: the exact types (signedness, width), the declaration
  order, temporaries, and the loop and condition forms. One change at a time.
- Never make the code less plausible just to move bytes. If only an implausible form matches, record it
  as a near miss and ask.

### Choosing work

Prefer, in this order:

1. work that unblocks many functions: a header, type or map entry that stops TUs from compiling or
   references from resolving;
2. near misses in TUs that already compile (`check --all` lists the closest ones);
3. whole TUs of one subsystem.

Within that, weigh the evidence available, how easy the result is to validate, and the dependencies
between functions. Do not farm trivial functions to raise the numbers.

Work of the first kind follows the same steps, but its result is TUs that compile or references that
resolve, not new EXACT functions. Validate it with `check --all` (more TUs compile, totals no worse) and
`verify`, and record in docs/status.md what it unblocked. Every declaration (docs/toolchain.md, "SDK
headers") and every map change needs evidence: retail bytes, such as a caller's `jal` target, or a layout
that matched functions prove.

### Stopping, escalating, resuming

- **Stop** after about 10 compile-and-compare rounds that do not reduce the differing words or the
  notes, or 3 rounds whose output does not change. Then add a near-miss line to docs/status.md (what you tried, your best
  hypothesis) and move on.
- **Resume** a near miss only with new evidence: a type, a header or map fix, a compiler finding, or a
  matched sibling.
- **Stop and ask a human** before:
  - needing proprietary files;
  - changing what counts as a match, a metric or a checker rule;
  - any license, SDK-header or inline-asm policy;
  - committing, pushing or publishing;
  - acting when evidence contradicts this guide.

## Integrity

- No artificial matching:
  - no instruction blobs or inline asm in place of game code. Only audited hardware helpers are
    exempt. Every `#APP` block needs a compiler `.ent` outside asm, matching header and line evidence
    in STABS and `.i`/`.ii` (currently `include/sdk/`), and only allowlisted hardware operations.
    Use `static inline` helpers. Raw game asm, macros expanded there, labels, control flow and general
    CPU operations stay flagged. Audited SDK helpers may use `lq`/`sq` with a GPR, a signed 16-bit
    literal displacement and a GPR base. See docs/matching.md and the Pool A proof in docs/status.md.
  - no code paths that exist only for the checker, and no edits to compiler output;
  - no special cases in the tools, and no exclusions to raise percentages.
- A changed status rule, denominator or tolerance is a policy change. It needs a maintainer decision
  and a test.
- Keep matching separate from refactors, renames across files, portability work and "improvements".
- Preserve history, authorship and the original file layout, and stay compatible with upstream
  (`entriphy/kl2_lv_decomp`).

## Code conventions

- Match the surrounding style:
  - 4-space indentation and braces on the same line;
  - the `s32`/`u32`/`f32` types from `include/types.h`;
  - the original names from the debug symbols.
- Unknown functions are `func_XXXXXXXX` and unknown data `D_XXXXXX`, by retail address. Rename them
  only with evidence.
- Define data in its original order and with its original values. The checker compares the data the
  functions reference, and all functions of a TU must agree on where that data sits.

## Compiler facts (measured; details and evidence in docs/toolchain.md)

- `ee-gcc 2.9-ee-991111-01` (decomp.me build), with `-O1 -gstabs` for C and `-O2 -gstabs -fno-exceptions`
  for C++, reproduces every ledger function exactly, in C and in C++ TUs (counts in docs/status.md).
  That it built every TU is not proven.
- `long` is 64 bits. `-G8` places data of up to 8 bytes in `.sdata`/`.sbss`, addressed through `$gp`
  (0x003FE070 in retail).
- Literal values and data order are part of the match: `3.14f` is not `M_PIf`.
- Double-precision arithmetic compiles to calls (`dpadd`, `litodp`, ...), as in retail.

## Parallel work

- One agent per TU. A TU is the unit of compilation and of data layout, so two agents never edit the
  same `src/` file.
- Shared headers change additively and one agent at a time, followed by `check --all` and `verify`.
  Never reorder or retype a shared struct field without that check.
- Give each agent its own Git worktree, and copy `game/SLUS_201.51` into it (ignored files are not
  shared between worktrees). Tool caches are keyed by checkout, so worktrees do not collide.
- The integrator merges the worktrees. Resolve a `tools/matched.tsv` conflict by keeping the lines of
  both sides, sorted by address, then run `verify` and `check --all`.
- Parallelize only independent TUs. If integration costs more than it saves, work sequentially.
- No agent-specific skills, subagents or hooks exist; the tools enforce the rules. Add a worker
  definition only when a parallel campaign needs one, and have it point here rather than copy rules.

## Legal

- Never commit or publish disc images, executables, extracted assets, SDK files or compiler binaries.
  `game/` is ignored except its README; the tools download only public archives into `~/.cache/kl2`,
  pinned by hash.
- `include/sdk/` holds clean-room declarations derived from the game's own use. Adding them, each with
  its evidence (docs/toolchain.md), is ordinary work. A legally obtained SDK may be used locally, in
  `local/` or outside the checkout, and never committed. Never copy text from SDK headers or from
  projects whose license forbids it. The repository has no license, and none is added to upstream's
  code without its author's authorization; read docs/research.md before reusing outside code.
- Demo Disc 2.3 symbols and Phantasy Reverie Series binaries may be investigated locally (`local/`);
  never commit them or distribute their content.
