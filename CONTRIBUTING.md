# Contributing a function match

[AGENTS.md](AGENTS.md) is the canonical guide for humans and AI agents. Read the
[current blockers](docs/status.md#blockers) and [matching rules](docs/matching.md) first.
External contributors keep their authorship. The `SalustLab` identity rule applies only to
maintainer commits. A human reviews and publishes the work. Agents need the maintainer's
permission to commit and must never push.

## 1. Reserve one translation unit (TU)

Search [open issues](https://github.com/SalustLab/klonoa2_decomp/issues) and
[pull requests](https://github.com/SalustLab/klonoa2_decomp/pulls) by path and retail address.
Use one issue per TU, even for a single function. Comment on a `ready` issue and wait for a
maintainer to confirm the first reservation and mark it `claimed`. Link a draft PR to the issue.
Close the issue on integration. It returns to `ready` on withdrawal or explicit release after
contacting the owner. Keep reservations out of `tools/matched.tsv`.

Mark tasks with unresolved dependencies `blocked`. Coordinate headers, map edits and cross-TU data changes
separately, one at a time, then refresh affected baselines. Parallel agents each need an
independent TU, worktree, local retail executable and responsible human.

**New TU?** Get retail evidence reviewed first. Explain why the functions belong together
and cannot go in an existing TU. Start at an unclaimed map address. Use LF and the original
`src/<author>/<name>.c` or `.cc` path, including known subdirectories. Check for case collisions
and duplicate stems in the same directory. Follow [ab_access.c](src/abe/ab_access.c), preserving
evidenced declarations, linkage, data and function order. The PR must record at least one new
EXACT without inline asm. Skip speculative stubs, empty files and data-only placeholders.

## 2. Establish a local baseline

Work from the current `main` in your fork. Run `git status` and `git log -5`, note the base commit
and preserve existing edits. On Linux or WSL 2, follow the [toolchain guide](docs/toolchain.md)
with [your own NTSC-U disc image](game/README.md). Run these commands from the repository root.

```sh
python3 tools/kl2.py setup  # once
python3 tools/kl2.py verify
python3 tools/kl2.py progress
python3 tools/kl2.py check --all
```

For header, map or tool changes, also save `check --all --json` privately before and after,
keeping stderr separate. Use the `python3 tools/kl2.py` prefix for the commands below.

## 3. Reconstruct and record

1. Read `asm NAME` or `asm 0xADDRESS`. Check callers, callees, types and data. Reconstruct
   plausible original C or C++ and try one change at a time with `check SRC -f NAME --diff`.
   Replace `SRC` with the TU path. A pin (`-f NAME=0xADDRESS`) cannot prove a name.
2. Stop after about ten rounds without improvement or three with identical output. Document
   a [near miss](docs/status.md#near-misses) and resume only with new evidence.
3. Run `check SRC`. Confirm EXACT at the intended address without inline asm, then run
   `check SRC -f NAME --record` or `check SRC --record` for a reviewed batch. Inspect the ledger
   diff even on exit 1, which can mean partial recording. Never add matches by hand.

## 4. Validate and submit

- Repeat `verify`, `progress` and `check --all`. The last command currently exits 1. Every previous
  TU must still compile. Resolve any lost matches, worse totals or new `link:` warnings.
  For shared changes, inspect every change from `compare OLD.json NEW.json` even on
  exit 0. Review compilation, empty TUs, notes and stderr separately.
- For tooling changes, run `~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs` with
  [Phase 3A prerequisites](docs/toolchain.md#phase-3a-assembly-build) and require zero skips.
- Update [docs/status.md](docs/status.md) with findings and blockers. Review the diff for
  unrelated edits. The responsible human submits the PR from the fork to `main` with the issue,
  evidence, commands, before/after results and limitations. Keep binaries, SDK files, dumps,
  disassembly, intermediates and raw reports private.

Public CI is advisory and cannot prove EXACT. At integration, reconcile status notes and keep
disjoint ledger rows in address order. Stop and re-prove competing addresses or `(source, symbol)`
pairs. The maintainer reruns `verify` and `check --all` locally against retail on the combined tree.
