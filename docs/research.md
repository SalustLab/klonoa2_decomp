# Research: evidence sources, reference projects and reuse decisions

Read this before you reuse an idea, tool or file from another project. It was researched on 2026-12-03
by reading code, docs and history. No tool from these projects was run. Licenses come from `LICENSE`
files and the GitHub API, not from legal review.

Classes:

1. reusable directly;
2. reusable after adaptation (re-implemented in our own code and words);
3. conceptual reference only;
4. incompatible or not needed now.

## Evidence sources for Klonoa 2

| Source | What it gives | Here | License | Class |
|---|---|---|---|---|
| Demo Disc 2.3 trial build (redump 33890), read with `ccc` | Debug symbols: functions, types, globals, source file names; `src/` names come from it | On the maintainer's machine, in the ignored `game/`. Parsed in Phase 2 with ccc v2.1 into the ignored `local/demo/`; identification, method and results in docs/status.md (Findings, "Phase 2"). Its code layout differs from retail, so its addresses are not retail's, and every change drawn from it was decided on retail bytes | Game data (proprietary) | 3: auxiliary evidence, never committed or distributed |
| Phantasy Reverie Series `Assembly-CSharp.dll` (Steam app 1730680) | Names of functions, globals, enums, constants and struct fields in the port's C#, including some the demo lacks; their order follows the original files | Read in Phase 2B (below) from build 20629963, copies and ILSpy output in the ignored `local/prs/`; `tools/kl2.py prs-align` indexes it | Proprietary | 3: auxiliary evidence, never committed or distributed |
| `entriphy/kl2_lv`, upstream's new repo (HEAD `518fb31`) | splat and ninja setup targeting the demo's `MAIN.ELF` (SHA-1 `a3bb363a7b97f4f0bb4059b0d55dd38ca2a27082`, `$gp` 0x3784F0); function-to-file map (`paruu.yml`) | Read only | None: all rights reserved, and it bundles compiler binaries | 3, until licensed |
| ccc (chaoticgd) | Symbol-table dumper, GCC 2 demangler; upstream CI uses v2.0 | Used in Phase 2 as an external tool, not installed by `setup`: release v2.1, `ccc_v2.1_linux-musl.zip` (SHA-256 `ee974cf09aa8ff01b281f699ee5ffee5d849a378061b2498cb07545c65398ef0`), run in WSL from outside the checkout; `stdump` gave the demo's JSON, symbols, files, sections and headers; `tools/kl2.py demo-align` reads its `stdump json MAIN.ELF -o local/demo/demo.json` output. `tools/kl2lib/compare.py` keeps its own small demangler | MIT | 1 |
| spimdisasm / splat | Disassembly and splitting into an assembly baseline | Not used yet; rabbitizer, by the same author, disassembles in `asm` and `--diff` | MIT | 1 |
| m2c | First-draft decompiler | Not installed by `setup`: install your own copy outside this repository and run it with the `.i` files `check` keeps | GPL-3.0 | 1 (external tool only) |
| ghidra-emotionengine-reloaded | Ghidra support for the EE; the map came from Ghidra (`tools/ghidra/ExportToSymbolAddrs.py`) | Not used now | Apache-2.0 | 1 |
| kl2_pine | Live memory editor over PCSX2's PINE | Not used: runtime checks of fields and behaviour | None | 3 |
| BinarySerializer.Klonoa | File format definitions | Not used: hints for data structures | MIT | 3 |
| klonoa2-tools | `KLDATA` unpacker, model extractor (assets) | Not used | None | 4 |

## Phantasy Reverie Series (Phase 2B)

Read on 2026-12-05. Facts come from the commands named; everything taken from the port is auxiliary
evidence (AGENTS.md), and each change it suggested was decided on retail bytes.

**Build.** Steam app 1730680, `buildid` 20629963 (`steamapps/appmanifest_1730680.acf`). Klonoa 2 is
managed code in a Unity 2020.3.25 Mono build, not IL2CPP: `Klonoa_Data/Managed/Assembly-CSharp.dll`,
7,250,432 bytes, SHA-1 `b9ce3deedec1db1dc36c39ff96e8cd4680c66609` (`tools/kl2lib/prs.py` warns on any
other), plus `Assembly-CSharp-firstpass.dll` (75,776 bytes, SHA-1
`fc201a5c736bde3f97ddcd227eb4d4cf4a8a774d`), which holds no Klonoa 2 code.

**Procedure** (outside Git, in `local/prs/`, which `.gitignore` covers):

1. copy the two DLLs from the install's `Managed/` folder into `local/prs/bin/`;
2. decompile with ILSpy's command line, `ilspycmd` 11.0.0.9375 (a .NET global tool):
   `ilspycmd -p -o local/prs/src -r <Managed folder> local/prs/bin/Assembly-CSharp.dll`;
3. `python3 tools/kl2.py prs-align` writes `local/prs/index.tsv`: one row per declaration of the
   `App.Klonoa2*` folders (type, enum value, field, constant, property, method, delegate) with its
   container, type and initializer, the demo file that defines the name (`local/demo/demo.json`, when
   present; static members only, as the demo names functions and globals), its map addresses, and
   `near_file`, the demo file its nearest attributed neighbours share: an inference from order, a lead
   and never an attribution.

The index is derived from proprietary code, so it stays in `local/`. Query it with ordinary tools, for
example `grep -P '	method	OkHTcnt	' local/prs/index.tsv`, or `awk -F'	' '$9 == "" && $10 != ""'`
for map names the demo lacks.

**Shape.** ILSpy keeps metadata order, and the port flattens almost all game code into one `static class
Game` (`App.Klonoa2/Game.cs`, 185,429 lines) with nested classes for structs and some files. Its order follows
the original files: 93.7% of adjacent data members and 91.3% of adjacent methods that the demo attributes
share a file, and 190 of 197 demo files form one contiguous run of methods (measured on the index
with a throwaway script). Fields come before methods, so order relates data to data and code to code.

**What it is good for.** Names for retail-only functions next to attributed ones (`near_file`), struct
field names (the port adds none the demo lacks: 106 padding fields keep their demo names), enum values
and constants, and delegate tables whose slots line up with retail's `.data` handler tables (75 tables,
1,019 slots agree).

**Names taken from it** (maintainer decision, 2026-12-05): a port name enters the map only when retail
confirms the function or datum independently (a delegate-table slot, a retail caller, a complete callee
sequence, or the body), and docs/status.md records it as *port, confirmed*, apart from the demo's
*original* names; order, textual likeness or partial callee agreement leave it a hypothesis. The port's
C# declarations are never taken as the original C functions, signatures or structs.

**Where it diverges** (port_divergent, never evidence of retail):

- container classes the port added: `AbFunc::`, `WorldMapSys::`, `VIKING::`, `BRIDGE_B7::` and similar
  qualifiers in the map came from them; C callers in retail and free definitions in the demo show the
  originals are unqualified;
- function-local statics became fields named `<function>_<variable>` or `__numArray`, names GCC never
  emits;
- PC-only additions such as `OkEXId` and its callers, which retail lacks;
- data order in `kazuya` and `hr_obcdata` that retail addresses contradict;
- tables inlined into code (the `HEADPACK.BIN` tables of the 0x003FA830 block) and no C++ mangling, so
  the port says nothing about TUs or linkage.

## Reference projects inspected

| Repository | Commit | License |
|---|---|---|
| OpenThievius/sly1-decomp | `91de6fc6364ea13b3cbe5d530e8857272d23aada` | AGPL-3.0-or-later |
| OpenThievius/sly2-decomp, sly3-decomp, OpenThievius | `4d65dd8dd5b5`, `ddb6b991a264`, `6cfc040cb0ca` | GPL-3.0-or-later, AGPL-3.0, AGPL-3.0 |
| OpenRAC/OpenRAC | `77eb8339821ed5ad9ee2fabf0d81b83b970126b4` | GPL-3.0-or-later (`sdk/`, `extractor/` MIT) |
| OpenRAC/rac1-decomp | `84bd565ff5d079384f1b673ac8e39ea3e06c68b7` | GPL-3.0 |
| OpenRAC rac2, rac3, rac4, rac5-sm, rac-sac | `b56f1b6171250dda9b28c776bf1f0b6ddf76f057`, `d66fd79203489f73636921ae12aec3fbad935f1d`, `0860662c5e1c57c2e1f776dd84b7257cc734f22a`, `77e9ceb8f04641f5e2f8654b1e74ea678e27b27a`, `685efd29727d03c6a62bc9bf73861f83e62d37f2` | GPL-3.0 |

By their own reports, sly1 went from 0 to 100% matching in about 16 days and rac1 matched every
function in about ten weeks, with AI agents making most of the commits. Their experience shows that
three things matter more than the agents themselves:

- a strict, tool-enforced definition of a match;
- reproducible, pinned inputs;
- short agent instructions backed by tools.

None of the decompilation repositories uses Claude Code hooks or skills. rac1 and rac4 have one worker
subagent definition, and rac2 had to delete a 1.5 GB system of agent-written ledgers.

## Xenosaga and Project Zohar

Read on 2026-12-11. See [the dedicated investigation](research-xenosaga.md) for evidence,
limitations and Phase 3B considerations.

| Repository | Commit | License found |
|---|---|---|
| [OpokXeno/xsg-i-decomp](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/README.md) | `5c0dc1cc877a11e797464171b2ce85fbcf2f174d` | None identified |
| [OpokXeno/xsg-ii-decomp](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/README.md) | `21e2528bf6760adc8f5d8758574dd5cb5555b365` | None identified |
| [OpokXeno/xsg-iii-decomp](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/README.md) | `fe75d7773452fd98b2fc33e472b08d970c2f7a03` | None identified |
| [OpokXeno/project-zohar](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/README.md) | `71f78e2e27ef9a10a53ca9a973032be17c48897a` | MIT, separate third-party notices |

The three 100% reports cover selected functions. For Phase 3B, consider a control build,
explicit code and data ownership and an independent check of actual linker inputs (class 2).
Keep both Phase 3A validation levels and the existing ledger rules. Zohar's behavioral tests
are a future reference only (class 3). No external code was run or imported.

## keepvaibin/nebula (Nebula v2)

Read on 2026-12-03 at commit `24b90c700f591da38f7d39ebd2c3ce7a4a1bc172`, sampling the plan documents,
the gate file list, one replay, the CI job names and the licenses; no tool was run. Nebula is a native
PC port of Super Mario Galaxy built on a fork of the Petari matching decompilation, with infrastructure
written with help from Claude agents.

- **Licenses**: GPL-3.0-only (`LICENSE`, `THIRD-PARTY-NOTICES.md`); its Petari fork is CC0-1.0
  (`native/petari/LICENSE`). Copying anything from Nebula would bring GPL-3.0 into this unlicensed
  repository, so only ideas are reusable.
- **Relation to Petari**: Nebula builds its Petari fork (upstream commit 86ae7a3) with clang for the PC,
  not with the original compiler (`native/petari/README.md`). It validates behaviour, not bytes: it keeps
  no matching proof of its own.

| Technique (where) | Kind | For Klonoa 2 |
|---|---|---|
| Findings ledger with IDs; a finding is a lead with evidence and can be closed as "not a fault" with proof (`docs/plan/ledger.tsv`, `docs/plan/00-READ-FIRST.md`) | process | Later; docs/status.md does this informally now |
| Known-failures baseline that may only shrink: a new failure, or a listed one that starts passing, fails the gate (`tools/gate/known-failures.tsv`, `docs/plan/04-GATE-AND-MAIN.md`) | applies to matching | Later, with CI: a file form of the rule that `check --all` totals never get worse |
| Planted faults: when a check's rules change, a deliberate fault must still be refused (`docs/plan/native/TOOL-MEND-PLANTS.md`) | applies to matching | Already done as tests (`tools/tests/test_integration.py`); the idea confirms the approach |
| Strictness log: a dated, justified line whenever a check is made to see less (`docs/plan/strictness-log.tsv`, `tools/gate/strictness.py`) | applies to matching | Later; it fits the rule that loosening the checker is a policy change |
| Plan as ordered steps, each with its checks (`docs/plan/native/steps.tsv`, `step-checks.tsv`) | process | Later, for campaigns over many TUs |
| Repository audit in CI for game content and credentials (`.github/workflows/check.yml`) | process | Later, with CI (the "proprietary file detector" already deferred above) |
| Replays: per-step hashes of live game state, compared across renderers and devices (`tests/replays/*.tsv`) | native-port validation | Not applicable: byte identity with retail is a stronger proof; relevant only to a port |
| Gate levels, unit tests, fuzzing, hostile inputs, coverage (`docs/plan/04-GATE-AND-MAIN.md`, `native/tests/`, `tools/fuzz/`) | native-port validation | Not applicable to matching work |
| Agent roles defined in plan documents, with per-agent prompts, no `AGENTS.md` or `.claude/` (`docs/plan/PROMPT-AGENT-*.txt`, `docs/plan/native/AGENT.md`) | process | Partly: "tools, not agents, move main" fits; "never ask the owner" conflicts with AGENTS.md's rule to stop and ask |

Nothing from Nebula was imported: no code, dependency or architecture. A native port is not a goal of
this repository.

## What was taken, and why

| Solution (where seen) | Class | Phase 0 decision |
|---|---|---|
| Checker that resolves relocations instead of masking them, with size and padding guards (sly1 `tools/check.py`, rac1 `try_func.py`) | 2 | Re-implemented: `tools/kl2lib/compare.py`, plus a layout check for statics that this map needs |
| Whole-executable SHA-1 as the final gate, with C placed between assembly (sly1 `c_layout.py`, rac1) | 2 | Deferred: needs an assembly baseline or the SDK (docs/status.md, Blockers) |
| Pinned compiler download, `ee-gcc2.9-991111-01` with the same SHA-256 that rac1 uses, plus a self-test (sly2 `setup.sh`, sly1 `toolchain.py`) | 2 | Done: `tools/kl2lib/toolchain.py` |
| Hash-identified extraction that never overwrites, the game folder ignored, no disassembly committed (sly1 `setup.py`, `proprietary.py`) | 2 | Done: `setup`, `.gitignore`. The repository scanner is deferred |
| Status taxonomy: inline asm not counted, near misses kept apart (sly1, rac1) | 2 | Done: docs/matching.md |
| Compiler qualification on discriminating functions, not leaf functions (OpenRAC `TOOLCHAINS.md`, rac3) | 2 | Next task. sly1 reports that only the `-01` build emits `nop; nop; div.s`, which can be checked against retail |
| CI that needs neither compiler nor game: a committed report, `--check`, ratchets (sly1, rac1) | 2 | Deferred: nothing is pushed yet; the unit tests are ready for it |
| AGENTS.md as the contract, CLAUDE.md as an import, "report what you ran" (sly1, rac2, rac3) | 2 | Done, in our own words |
| A separate agent playbook: tools, pick, write until EXACT, a "when to stop" ladder (declarations, permuter, register-allocation tracing), "what usually moves the bytes" that agents extend (sly1 `docs/AGENT_WORKFLOW.md`, 38 KB) | 2 | Short form: AGENTS.md "Workflow" and "Method", with findings in docs/status.md. A playbook grows from what this compiler is measured to do; its tools wait for the first near misses |
| Lead and worker isolation, worktrees, claims, run budgets (sly1, rac1, sly2) | 2 | Rules in AGENTS.md; tooling deferred until a parallel campaign needs it |
| Near-miss memory, a walls table with "unlock" conditions (sly1 `nonmatching/`, rac2) | 2 | Minimal: near-miss lines in docs/status.md |
| Register and scheduling tooling, decomp-permuter (MIT) and its patches | 1 or 3 | Not needed yet; `check` keeps the `.i` files a permuter needs |
| Policy of no Sony SDK headers or source (OpenRAC `docs/policy/SOURCING.md`) | 3 | Clean-room `include/sdk/`; the final policy is the maintainer's (docs/toolchain.md) |
| Patched compilers with per-function switches, and owner-ruled fakematches (rac2) | 4 | Rejected: it changes what "match" means |
| PAL/second-version pairing, PC ports, ByteMatch registration | 4 | Not needed: single target |

`tools/cabbiter.py`, upstream's matcher, was reviewed and not extended. docs/matching.md lists why it can
report false matches.

## Licensing rules for reuse

- This repository has no license, as upstream has none. Copying GPL or AGPL code or documentation into it
  would create a work that cannot be distributed without licensing it under those terms. That is the
  maintainer's decision, not an agent's.
- Ideas, algorithms, file formats, measured compiler facts and hash values can be re-implemented in our
  own code and words. Phase 0 did only that: no code or text was copied from these projects.
- Permissive tools (MIT, Apache-2.0, Unlicense) can be used as pinned external dependencies. GPL tools
  such as m2c can be run but not vendored.
- Compilers (the decomp.me release), the Sony SDK and game files carry no license for redistribution.
  They are downloaded or provided locally and never committed.

## Not checked

- No reference-project tool was run.
- The OpenRAC repositories were read at their own HEADs, while OpenRAC pins older commits.
- Some large files (sly1 compiler notes, rac2 ledgers) were sampled, not read in full.
- Whether the original build's assembler or linker differ from the decomp.me package's is open.
