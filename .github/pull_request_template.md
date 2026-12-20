## Scope

- Reservation issue and human owner
- TU path and base commit
- Changes, dependencies and limitations

## Retail evidence

| Function | Retail address | Before (status and distance) | After (status and distance) |
|---|---|---|---|
| | | | |

Explain the retail observations behind the change and any ledger removals or replacements.
For a new TU, justify its path and grouping and identify at least one newly recorded EXACT
without inline asm.

## Local validation

Fill in the exact commands and results. Include counts, exit codes, new warnings and reasons for
any checks you could not run. Public CI cannot verify matches against retail.

| Command | Before | After |
|---|---|---|
| `python3 tools/kl2.py check SRC` | | |
| `python3 tools/kl2.py verify` | | |
| `python3 tools/kl2.py progress` | | |
| `python3 tools/kl2.py check --all` | | |

Include `--record` results, `compare` for shared changes and pytest results for tooling changes
as applicable. Summarize findings and blockers in `docs/status.md`.

Do not attach binaries, SDK files, dumps, disassembly, compiler intermediates or raw reports.
