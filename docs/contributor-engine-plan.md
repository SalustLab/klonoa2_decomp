# External contributions to function matching

**Planning baseline · `b7850fb` · 2026-12-19.** We propose starting with one PR for an existing translation unit
(TU). A contributor with their own NTSC-U disc can reproduce the work with `tools/kl2.py`. A reviewer
without the disc can check the patch, ledger structure and tool tests. A maintainer with retail
rechecks every claimed match before integration.

[Maintainer decision](status.md#maintainer-decisions) — Phase 3B is paused at the admitted stage 7
HT pair. Phase 3A with BFD remains the only operational build. Preserve the tests, private artifacts
and qualified input set. `mixed.checker_inputs` includes the source and header trees, map, ledger
and checker files. Future matching PRs can change those inputs. Keep the historical replay separate
and leave its pins alone. No Gold runs or new object admissions are part of this plan.

## Measured baseline

Run from the root on Linux or WSL after [setup](toolchain.md). These measurements use the
[existing definitions](matching.md) and the NTSC-U executable checked by the tools. For the
full suite, all five pinned MIPS binutils files must be available at the paths in `rebuild.PINS`.
The local run used read-only mounts for those files and isolated compiler output directories.

| Command | Result |
|---|---|
| `python3 tools/kl2.py verify` | 1,741 of 1,741 ledger entries verified |
| `python3 tools/kl2.py progress` | 1,741/8,290 functions (21.00%), 330,752/2,285,324 bytes (14.47%) |
| `python3 tools/kl2.py check --all --json` | 188/188 TUs compile, 2,055 results, 1,807 EXACT including 66 inline-asm, 235 DIFFER, 13 ERROR. Exit 1 as expected, no `link:` diagnostics |
| `~/.cache/kl2/venv/bin/python -m pytest -p no:cacheprovider tools/tests -rs` | 596 passed, zero skipped in the configured environment |

### Existing TUs and near misses

Group the JSON by `source`. Divide EXACT results without `inline_asm` by **all** functions in that TU.
Exclude the 12 empty TUs. Of the other 176, 90 have every function EXACT without asm (100 if asm is
included). These are function counts. A full TU match also requires consistent code and data layout.

| Highest incomplete ratios under `src/` | Countable EXACT | Remaining results |
|---|---:|---|
| `harada/hr_pread.c` | 170/174 | `comm_getft_mvp`, `comm_getft_mhp` and `pt_icam_matg` differ by one word each, `pt_sys_rot_mv` by eight |
| `harada/hr_pmes.c` | 33/34 | `hr_pmes_sprite`, 70 words |
| `harada/hr_mapv.c` | 46/48 | `hrMapFileRead` and `hrPtMain` are ERROR pending independent data placement evidence |
| `okanoyo/okprint.c` | 16/17 | `OkFontFlush`, 118 words |
| `harada/hr_obcon3.c` | 15/16 | `hr_ptefc_copy`, one word at a call |
| `okanoyo/okio.c` | 15/16 | `memoryAreaFormat`, four words |

Filter `status == "DIFFER"` before ranking by `differing_words`. The 80 zero-word cases across
10 TUs all have notes. They need layout investigation. Of 63 one-word cases, six use inline asm
and 15 more have notes. Of the remaining 42, only two have `instruction` as their sole `diffs`
value. Inspect the relocation or data diagnostic for the other 40 even when `notes` is empty.

**Proposed first reservations**, in order. Reproduce each with
`python3 tools/kl2.py check SRC -f NAME --diff` and check the full TU before recording.

1. `src/harada/hr_mapdr.c` (50/56). Both instruction cases fit one PR. At `0x00106370`,
   `hrInitAtrVu1mIvMir0` differs at offset `+0x14` (candidate 10, retail 11). At `0x001065D0`,
   `hr_mirpack_sub3` differs at `+0xD0` (8 versus 9). Investigate the meaning of the constants
   and how the expressions were built. A literal substitution alone does not establish intent.
2. `src/harada/hr_obcon3.c`. At `0x001104B0`, `hr_ptefc_copy` calls `0x00305640` in retail at
   `+0x28`. The candidate refers to `0x00304DA8`. Check the callee and argument use before
   changing a call or requesting any shared declaration.
3. `src/harada/hr_pread.c`. Start with `comm_getft_mvp` (`0x001162F0`) and `comm_getft_mhp`
   (`0x00117820`). Both call `0x00304D30` in retail where the candidate targets `0x00304D18`.
   Keep `pt_icam_matg` (`0x001186B8`) with the same owner. Its target differs separately.

### Data ownership blocks

Current counts come from `check --all --json` grouped by file and distance. The last column reports
[earlier, reverted probes](status.md#near-misses). No definitions were moved for this survey.

| TU under `src/` | EXACT | DIFFER with placement notes | Of those, zero words | Historical EXACT change |
|---|---:|---:|---:|---:|
| `hoshino/h_str.c` | 9/51 | 42 | 29 | 9 → 48 (+39) |
| `hoshino/h_cdvd.c` | 4/22 | 18 | 15 | 4 → 18 (+14) |
| `kazuya/bios.c` | 45/55 | 10 | 9 | 45 → 55 (+10) |

The pointer block at `0x003FA830–0x003FA838` affects 60 DIFFER results, 44 at zero words.
The current `h_cdvd.c` count is 15 at zero, compared with 16 in the older note. Retail fixes the
order of the three pointers written by `hCdInit`. The defining TU and first pointer's name remain
open. For `bios.c`, the usual `.data` base `0x00350760` conflicts with `0x0034BFD0` and
`0x00361910`. `kz_Get_Ptr_BgmListInfo` also differs by one word.

**Proposal.** Track two blocked investigations to identify the TUs defining the pointers and the
seven sound tables. Across the three files, 53 of 70 DIFFER results have zero differing words. The old gains
of 53 and 10 came from separate experiments. The number of new ledger entries remains unknown.
Require independent retail evidence for the definitions, names and order before moving data.
Replacing definitions with `extern` can hide a missing provider from a per-function check.

### Coverage beyond the current 188 TUs

`kl2.load_retail()` reads `tools/symbol_addrs_all.txt` against retail `.text`. Subtract the set of
non-null addresses in `check --all --json`, including DIFFER, ERROR and asm. Three ERROR results
lack addresses. The other 2,052 addresses are distinct, leaving **6,238 mapped starts** without
an addressed result (3,918 named, 2,320 `func_XXXXXXXX`). This includes library code and uncertain
boundaries. A missing result alone cannot establish that a source file is missing.

**Inferred groups.** The following filters use local auxiliary evidence in memory. Counts are
nested unless stated otherwise. Each path is a candidate original TU, subject to retail review.

| Filter | Starts | Absent paths |
|---|---:|---:|
| File attribution to a missing path under a current author directory | 1,733 | 172 |
| Exclude 114 order-only pairings and nine name disagreements | **1,610** | **168** |
| Of these, require at least two starts per path | 1,593 | 151 |
| Return to all 1,610 and require equal masked signatures | 893 | 145 |
| Of the 893, keep endpoints of direct retail calls within a group | 176 | 30 |

Maintainers can reproduce the filters with the optional inputs described in [research.md](research.md).

1. Run `demo.correlate(retail, demo.load_demo(...))` in memory. Join paired addresses to the
   source-file function indices. Compare full paths relative to `src/`, restricted to `.c` or
   `.cc` in an existing author directory. Another 291 starts point to existing TUs and 4,214
   fall outside this filter. Do not create duplicate files for either set.
2. Exclude `method=order` and `agree=NO`. The 1,610 retained pairings comprise 1,335 `name`,
   67 `gap-name` and 208 `gap-code`. Masking hides differences in targets and immediates.
   Rebuild `prs.index(prs.scan(...), prs.demo_files(...), current_map)` in memory. Of the 893,
   559 have a unique name across the map, one corresponding method and the same file attribution.
   This reuses demo attribution and supplies no independent proof. Do not add the counts.
3. Scan each retained retail span for non-recursive `jal` to another of the 893 starts assigned
   to that path. Count both endpoints once (170 sites, 137 distinct directed pairs). The calls
   support related work. Ownership still needs evidence of boundaries, order and shared data.

| Arguments to `python3 tools/kl2.py` | Retail observation using public map names |
|---|---|
| `asm 0x001393A0` | `htDelBunsin` calls `htDelBunsinSub` (`0x00139370`) at `0x001393CC`, `0x001393E4` and `0x001393FC` |
| `asm 0x001897F8` | `kzWM_Read_Data` calls `kzWM_Set_Path` (`0x00189738`) at `0x00189810`, `0x0018986C` and `0x00189894` |

**Proposal.** Review one of the 30 groups for a new-TU pilot after the first existing-TU PR.
Publish only reviewed retail addresses, evidence and an approved source path. Keep private inputs,
derived indexes, code, dumps and disassembly out of the queue and PRs. Contributors need neither
auxiliary dataset.

## Proposed contribution workflow

### Reserve one TU

Use one GitHub issue per TU. Search open issues and PRs by path **and retail address** first.
Put the path in the title. Record the base commit, function names and addresses, status and
distance, retail evidence, dependencies, human owner and linked PR in the body.

- A maintainer marks a reviewed task `ready`. A contributor comments to claim it. The first
  reservation confirmed by the maintainer changes it to `claimed` for the whole TU, even for one
  function. A draft PR links back to the issue. Close on integration or return to `ready` on
  withdrawal or explicit release after contacting the owner.
- Mark unresolved dependencies `blocked`. Serialize shared headers, map edits and cross-TU data
  changes separately, then refresh affected baselines. Parallel agents each use their own
  worktree and locally supplied retail executable under a responsible human.
- Keep the queue out of `tools/matched.tsv`. No generator, reservation file or bot is needed.
  For example, the two `hr_mapdr.c` addresses above share one reservation. A second contributor
  can take `hr_obcon3.c` independently.

### Add a TU only when justified

`source_arg` and `all_sources` in [kl2.py](../tools/kl2.py) discover existing `.c` and `.cc`
files recursively. Follow [ab_access.c](../src/abe/ab_access.c) for the minimal shape. Use LF,
`src/<author>/<original>.c` or `.cc`, preserving any known subdirectory. Include the real declarations,
add a header only when needed, and keep evidenced names, types, linkage, data and function order.
Check for case and same-directory stem collisions. [compile_source](../tools/kl2lib/toolchain.py)
uses the stem for the saved object and assembly.

Document why the group belongs together and why an existing TU cannot hold it. Begin with a real
function at an unclaimed map address, preferably with a unique name. Preserve `func_XXXXXXXX` and
`D_XXXXXX` where appropriate. Require at least one newly recorded non-asm EXACT in the pilot.
No speculative stubs, instruction blobs, empty shells or data-only placeholders. A TU with no
functions verifies nothing and exits 1. No checker registration, CMake edit or linker manifest
is needed for this workflow.

### README and CONTRIBUTING

Replace the README's `(todo)` with links to the queue and a short `CONTRIBUTING.md`. Show one
function check and link to live counts in [status.md](status.md). Keep upstream attribution,
badge and SDK/CMake instructions clearly separate from this fork's matching and Phase 3A build.
Keep [AGENTS.md](../AGENTS.md) canonical. Give humans and agents the same short checklist.

1. Read the guide and current blockers. Run `git status` and `git log -5`, get the reservation
   confirmed and work from the current base in a personal fork. Record any pre-existing changes.
2. Use Linux or WSL 2 and your own NTSC-U image per [game/README.md](../game/README.md).
   Run `python3 tools/kl2.py setup` once. Run `verify` and `progress` with the same command prefix.
   Save `check --all --json` privately before and after shared changes, including stderr separately.
3. Read retail with `asm NAME` or `asm 0xADDRESS`. Check callers, types and data. Iterate with
   `check SRC -f NAME --diff`, then `check SRC`. A pin (`-f NAME=0xADDRESS`) cannot prove a name.
   Follow the guide's stop rule (about ten rounds without improvement or three unchanged).
   Record a near miss and resume only with new evidence.
4. Confirm EXACT at the intended address without asm. Run `check SRC -f NAME --record` for a
   single target or `check SRC --record` for a reviewed batch. Inspect the ledger diff even on
   exit 1, which can accompany partial recording. Never hand-add a match.
5. Rerun `verify`, `progress` and `check --all`. Require every previous TU to compile, no lost
   matches, no worse totals and no new link warnings. For shared changes run
   `compare OLD.json NEW.json` and examine each change. It returns 0 even when results change. Review compilation,
   empty TUs, notes and `link:` output separately. Run the full tool suite for tooling changes.
6. Update `docs/status.md` with findings and blockers. Review the diff for plausible source and
   unrelated edits. The responsible human opens a PR from the fork to `main` linking the issue,
   base, path, addresses, retail reasoning, before/after counts, commands, results and limitations.
   Agents prepare the change for human review. The guide still requires permission to commit and
   forbids agent pushes. Do not attach binaries, compiler intermediates or raw reports.

At integration, preserve disjoint ledger rows in address order. Stop on competing addresses or
`(source, symbol)` pairs and re-prove the intended entry. Reconcile concurrent status notes.
The maintainer repeats `verify` and `check --all` locally on the combined tree before merging.

## Proposed public CI

Add a separate `.github/workflows/contributor-checks.yml` for `pull_request` to `main`. Leave
[build.yml](../.github/workflows/build.yml) unchanged. It references SDK, ELF and reporting
secrets, runs upstream CMake and masks its build exit status. Review required-check settings
before rollout. The new job needs only read access to repository contents, no persisted checkout
credentials, secrets, private caches, uploads or publication. Use a disposable Linux x86-64 runner
and a trusted base revision for the file and ledger checks. Do not execute PR code with privileges.

| Check | Proposed behavior and acceptance test |
|---|---|
| Tracked files, before PR code | Read `git ls-files --stage -z` and inspect blobs without following links. Reject symlinks, submodules, `local/`, `sce/`, `game/` except `game/README.md`, and case variants of protected names, disc images, SDK binaries, objects, dumps and archives covered by [.gitignore](../.gitignore). Check signatures for renamed ELF, PE, ISO and archives. Test a renamed binary and a forced ignored file. Allow the clean-room `include/sdk/` tree. Log escaped paths and reasons only. |
| Ledger structure | Use `progress.read_ledger` to enforce the header, four columns, numeric fields and unique addresses and case-sensitive `(source, symbol)` pairs. Require a nonempty ledger, nonempty fields, aligned starts and positive word-aligned sizes, tracked regular TU paths and canonical sorted LF output via `write_ledger` in a temporary directory. Check `type:func` at the address with `binary.load_symbols` and raw name or GCC 2 demangling fallback. Test duplicates, malformed rows, missing paths and mismatched names. Flag removals and replacements for human review. |
| Tool tests | Use Python 3.12, `python3 -m pip install -r tools/requirements.txt` and `python3 -m pytest tools/tests -rs` without `setup`. Check skipped test identities and reasons against the known integration cases. Fail unexpected skips and test failures. Retain the synthetic rebuild and stage 7 tests. |

**Local checks of feasibility.** In WSL, `git archive HEAD` exported to an empty temporary directory,
with an empty `KL2_CACHE`, EE toolchain hidden and the existing Python environment, gave **571 passed,
25 skipped** using the pytest command above with `-p no:cacheprovider`. The skips were 11 cases in
`test_integration.py` and 14 in `test_rebuild.py`. A one-off Python check with `read_ledger`,
`write_ledger`, `load_symbols`, `compare.demangle` and `git ls-files -z src` found 1,741 canonical
rows and no path, alignment or map discrepancies. No workflow or scanner was installed or run on GitHub.

The scan covers the submitted tree. Copied text, disguised assets and earlier commits still require
human review. Public CI cannot prove EXACT, binary sizes, relocation targets or data placement.
Keep retail verification local. The separate opt-in Gold matrices stay outside both PR checks
and the general pytest run.

## Pilot decisions

1. **Authorship.** Allow external contributors to retain authorship and apply the SalustLab-only
   identity rule to maintainer commits. Keep publication under human control and licensing unchanged.
2. **Queue and scope.** Approve issue-based whole-TU reservations, starting with `hr_mapdr.c`.
   Admit a first new TU only after review of its retail evidence and one newly recorded EXACT without asm.
   Data ownership stays blocked separately and need not delay the pilot.
3. **Public checks.** Approve the README and contributor guide plus the separate, initially advisory
   workflow above. Keep the maintainer's local retail gate. Revisit required status after a fork PR trial.
