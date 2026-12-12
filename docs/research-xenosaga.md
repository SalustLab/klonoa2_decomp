# Xenosaga matching decompilations and Project Zohar

Research note, 2026-12-11. Klonoa 2 base [`ddb5c48`](https://github.com/SalustLab/klonoa2_decomp/commit/ddb5c48df8ef406afbe40cc93228290d312eb06f).
Phase 3B is pending. Recommendations below are for the maintainer to evaluate.

## Executive summary

**Require evidence of substitution.** A build can reproduce the entire retail file while silently
discarding the new object and keeping the old assembly. Our Phase 3A script would be a particularly
bad place to assume that adding an object to the command line proves anything. It selects
`.part.*` and discards ordinary `.text`, `.data` and `.bss` inputs. Keep the assembly build as a
control, account for the whole object in the link map, and make a deliberate source fault reach
the mixed output before accepting a positive result.

Xenosaga offers evidence for that approach. It has two main-image builds, explicit ownership of
data ranges, checks on actual linker contributions and a separate reporting pipeline. There are
also good reasons to keep our own checks. Episode III's CI passed with an exact whole-file image
and a **different allocated-section byte comparison on its alternative ELF**. All three published
100% figures refer to selected functions. Assembly inside C, excluded libraries and preserved
file regions are compatible with those figures.

The most useful process change would be to bind a review to the precise candidate and base it
examined. A queue can enforce reservations, but cannot establish that a reviewer independently
checked the evidence. A single TU, a short record and a fresh integration check should suffice for
the first object.

## Scope and methodology

The four snapshots below were inspected read-only. All dates are in 2026. The research date is
São Paulo local time. Git and Actions timestamps below use UTC. The Zohar tip is already dated
December 12 UTC. No external code was run. No game, SDK, executable, release package or asset was
obtained. Only source, configuration, public discussions, Git metadata, CI logs and the three
JSON progress reports were read. No upstream implementation or documentation was imported.

| Label | Meaning here |
|---|---|
| Code | A path, condition or relationship observed in the pinned source or configuration. This says what the code checks. |
| Reported | A developer statement, project measurement or result produced on the project's runner. |
| Recounted | An independent calculation or comparison on published data in this investigation. No independent compilation is implied. |
| Inference | An engineering conclusion drawn from named observations. |
| Hypothesis | A concrete possibility with a missing test or witness. |
| Unavailable | Evidence absent from the public snapshot or inaccessible in this investigation. |

Unless marked otherwise, descriptions of code below are static observations. Historical intent and
performance claims are reported. Proposed transfers are inferences. File links pin the snapshots.
Discussion, release and run links identify public records that can change or expire.

Local preparation used `git status --short --branch`, `git log -5`, `git rev-parse HEAD`, the
six project documents, and inspection of the CLI, compiler path, object reader, comparison,
ledger, rebuild and tests. The clean checkout at `4eb701f` advanced by one authorized fast-forward
to `ddb5c48`. Phase 3A results below are from [status](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/docs/status.md#L670-L701) and
[toolchain](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/docs/toolchain.md). They were not rerun.

## Repositories, commits and licenses

| Ref | Repository and README | Inspected commit | License found | Contributor logins | PRs / issues |
|---|---|---|---|---:|---:|
| I | [OpokXeno/xsg-i-decomp](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/README.md) | `5c0dc1cc877a11e797464171b2ce85fbcf2f174d` | None identified | 6 | 72 / 5 |
| II | [OpokXeno/xsg-ii-decomp](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/README.md) | `21e2528bf6760adc8f5d8758574dd5cb5555b365` | None identified | 5 | 30 / 0 |
| III | [OpokXeno/xsg-iii-decomp](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/README.md) | `fe75d7773452fd98b2fc33e472b08d970c2f7a03` | None identified | 5 | 25 / 0 |
| Z | [OpokXeno/project-zohar](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/README.md) | `71f78e2e27ef9a10a53ca9a973032be17c48897a` | [MIT](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/LICENSE), separate notices | 3 | 15 / 3 |

Recounted from GitHub's repository, recursive tree, contributors and history APIs. PR and issue
totals are separate, all states, as observed. The default-branch histories give seven distinct
logins across I–III and eight including Z. Z's three include `claude`. Accounts can represent aliases
or automation. They do not identify the staff size. No root or nested `AGENTS.md` or `CLAUDE.md`
was found in these trees, despite references to an agent guide inside I. See Z's
[contributing guide](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/CONTRIBUTING.md) and the episode READMEs for public instructions.

**Reuse boundary.** Each decompilation separately lacks a recognizable license file and a GitHub
license designation. The maintainer discusses credit and reference use in I
[#74](https://github.com/OpokXeno/xsg-i-decomp/issues/74), [#75](https://github.com/OpokXeno/xsg-i-decomp/issues/75) and [#77](https://github.com/OpokXeno/xsg-i-decomp/issues/77). These replies do not establish
a common license covering every contributor, tool, episode or game right. Keep all three as
references. Independently design any equivalent checks. Do not vendor their scripts, declarations,
maps, prose or compiler modifications. The MIT notice belongs to Z's covered software. Preserve
its copyright and permission notice if reusing a covered substantial portion. Do not infer rights
over the three inputs from the port. This is a repository policy assessment, not legal review.

* Class 1 candidates already assessed in [our research index](research.md) include external
  Rabbitizer, splat/spimdisasm and external-only m2c. I's [requirements](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/requirements.txt)
  pin disassembly packages by version. The READMEs credit m2c, decomp-permuter and PCSX2.
  A credit does not imply a build dependency. No new dependency is needed here.
* Treat objdiff as a possible external diagnostic only after separate license and version review.
  The [report tool pin](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/report-tools.json) establishes identity. It grants no rights.
  Keep toolchain binaries and original images local. SDK/library scaffolds confer no redistribution
  permission. Our inherited code remains unlicensed under the existing maintainer decision.
* Z's independent utility code could be considered under MIT after checking file provenance.
  Its [notice inventory](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/licenses/README.md) distinguishes SDL, wgpu-native, fonts and shared
  LGPL FFmpeg libraries, among others. See [FFmpeg source information](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/licenses/ffmpeg/SOURCE.txt).
  A future distributor would need to check each actual package. No Z component is proposed for
  inclusion here.

## Development history

| History evidence | What it establishes |
|---|---|
| I [initial tree](https://github.com/OpokXeno/xsg-i-decomp/commit/f0d452aeda94b2c1e8fdb4709f1b99ee7c431abb), Sep 7, repository created Sep 14 | Imported history predates repository creation. [PR 1](https://github.com/OpokXeno/xsg-i-decomp/pull/1) describes public-clone fixes and a batch reduced from 26 candidates to 11 after overlapping work landed. |
| I [queue file appears](https://github.com/OpokXeno/xsg-i-decomp/commit/62dcb46b3e9ef11c25e552a38ab02552ad192925), Oct 24, [last-function claim](https://github.com/OpokXeno/xsg-i-decomp/commit/0d931dacb828fa6ea869d38b7777c6181548e044), Nov 6 | The public path history does not date the private queue's first use. Documentation and corrections followed the completion claim. |
| II [initial tree](https://github.com/OpokXeno/xsg-ii-decomp/commit/d562f59772e0925d8af38820236a8229978a6a2d) and [transfer from I](https://github.com/OpokXeno/xsg-ii-decomp/commit/79060d095531ecd45951775d626d4b8b997fc8de), Nov 5 | II overlapped I. [PR 30](https://github.com/OpokXeno/xsg-ii-decomp/pull/30) closed a package on Nov 19. The history then includes a data-report correction. |
| III [initial tree](https://github.com/OpokXeno/xsg-iii-decomp/commit/fc49dc6cac0e7f927786af3eb4832517a622496a) and [transfer claim](https://github.com/OpokXeno/xsg-iii-decomp/commit/6a0d32bf419b3504580f9979b44fad7a35430908), Nov 20 | About 1,100 functions reportedly transferred from II. [Dec 6 changes](https://github.com/OpokXeno/xsg-iii-decomp/commit/1652178d1c7b9d3c7da19536e949bc480b980f97) addressing fuzzy matches touched manifests and symbols. [PR 25](https://github.com/OpokXeno/xsg-iii-decomp/pull/25) and data cleanup precede the Dec 7 tip. |
| Z [first retained commit](https://github.com/OpokXeno/project-zohar/commit/e43cc573814a8a01b89fb3a321fbcedba4a20cae), Nov 10, repository created Nov 16 | The port developed alongside later episodes. The [first public release](https://github.com/OpokXeno/project-zohar/releases/tag/0.1.0) was published Dec 11. |

The maintainer's [I announcement](https://www.reddit.com/r/Xenosaga/comments/1xpcw1r/xenosaga_episode_i_is_10000_decompile/)
described waiting for all three. The [II/III account](https://www.reddit.com/r/Xenosaga/comments/1yer0u8/xenosaga_episodes_ii_iii_have_been_100_decompiled/)
reports an earlier private start, a growing team and better organization after I. The retained Z
history alone does not establish a start before I finished. The
[release post](https://www.reddit.com/r/Xenosaga/comments/1yim8rv/project_zohar_unofficial_pc_port_of_the_xenosaga/)
credits testers and reports playthroughs. Exact private start dates and workload are unavailable.

**Was I the origin?** Strong evidence for an inherited toolkit, weaker evidence for original
authorship of every component. Recounting recursive Git trees, 31 files under `tools/` have the
same path and blob ID in I and II, 29 in I and III, 32 in II and III. The seven data-carve tests
are one identical file in all three. The II and III queue files share a blob, I's differs.
The II and III path histories introduce the queue at their initial commits. III even carries an
[I-trained boundary model](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/tu-limits-model.json) keyed to I's main image.
Cross-episode reuse is explicit in [II's notes](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/documentation/architecture/from-episode-i.md),
[III's notes](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/documentation/architecture/from-episode-ii.md) and
[III's transfer planner](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/x2_port.py#L148-L302). This does not show that every
inherited tool ran. The disassembler and historical compiler collections predate the projects.

**Division of work.** OpokXeno integrated changes and published milestones. Public examples include
JessiGodsibb on [I battle commands](https://github.com/OpokXeno/xsg-i-decomp/pull/72) and [III headers](https://github.com/OpokXeno/xsg-iii-decomp/pull/22), mpetereit on
[II battle packages](https://github.com/OpokXeno/xsg-ii-decomp/pull/30), derwetterfrosch on [I card code](https://github.com/OpokXeno/xsg-i-decomp/pull/64), TreeThugga on
[I casino review changes](https://github.com/OpokXeno/xsg-i-decomp/commit/b59d75e1a4a92cb85d09db1cc635a25ed154d17e) and ZakyPew on
[I OV11](https://github.com/OpokXeno/xsg-i-decomp/pull/18). These examples establish contributions, not exclusive roles. Reused source,
early parallel starts, object-sized batches and fast local comparison plausibly explain some of
the pace. No public time accounting separates human work, model work, search and review.

## Matching methodology

### What 100% means

The README numbers agree with independently summing the in-scope records and with the
`matched_functions` and `total_functions` fields of the published objdiff reports. The underlying
matches remain **reported**. The following table gives all counted targets in order.

| Episode | Main | Overlays in order | IOP | Functions | Complete report units | Matched code / data bytes in report |
|---|---:|---|---|---:|---:|---:|
| I, SLUS_204.69 | 3,671 | 01, 02, 10, 11, 12 = 1,081 + 110 + 361 + 139 + 1,788 | SSD 442 + RSSD 53 | 7,645 / 7,645 | 375 / 375 | 2,085,560 / 6,896,094 |
| II, SLUS_208.92 | 3,776 | 01, 02 = 1,259 + 22 | none | 5,057 / 5,057 | 282 / 282 | 1,307,340 / 7,125,856 |
| III, SLUS_213.89 | 5,599 | 01, 02, 04 = 21 + 1,366 + 307 | none | 7,293 / 7,293 | 423 / 424 | 1,820,832 / 5,994,328 |

Both byte measures equal their own report totals. III's only incomplete unit, `ov04/unsplit`,
has `complete=false`, three section records and no positive byte or function totals in the JSON.
It does not account for a missing function. I's 7,150 EE functions and 495 IOP functions have
different verification paths. II and III have empty IOP scopes despite inherited IOP tools.
No tags or releases were listed for I–III at inspection.

| Public scope records | In-scope main TU rows | Out-of-scope main function rows | TU keys in data-carves |
|---|---:|---|---:|
| I [main](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/objects/main.objects.json), [overlays](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/objects/overlays.compile.json), [IOP](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/objects/iop.json), [data](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/objects/data-carves.json) | 190, four empty asm rows | 965 = 501 SDK + 201 runtime + 153 asm + 110 embedded game | 304 |
| II [main](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/objects/main.objects.json), [overlays](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/objects/overlays.compile.json), [IOP](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/objects/iop.json), [data](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/objects/data-carves.json) | 210 | 3,832 = 750 SDK + 203 runtime + 2,879 middleware | 212 |
| III [main](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/objects/main.objects.json), [overlays](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/objects/overlays.compile.json), [IOP](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/objects/iop.json), [data](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/objects/data-carves.json) | 305 | 4,315 = 769 SDK + 209 runtime + 3,316 middleware + 21 public library | 342 |

These are **row counts**, not a new denominator. Embedded copies can be accounted for under the
overlay itself. A carve key is neither a complete TU nor a byte count. For example, I has 186
main C rows with functions, 162 overlay TU rows and 25 IOP source groups. The resulting 373
become 375 objdiff units with the two extra entries `iop_ssd/unattributed-data` and
`iop_rssd/unattributed-data` in the JSON. The [IOP reporting path](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/objdiff_project.py#L1068-L1080)
also handles unattributed module data.

### Four different questions

1. **Is there source?** [Scope selection](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/coverage_report.py#L414-L471) uses in-scope
   objects, main function entries and symbols in overlay text intervals. The
   [source parser](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/coverage_report.py#L477-L582) distinguishes plain C, C with assembly
   and accepted assembly. It rejects conditional claims. Generated `INCLUDE_ASM` preserves
   missing code. A source definition alone says nothing about the object actually linked.
2. **Did the compiler emit it?** [TU audit](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu_audit.py#L8575-L8630) tests the assembly
   region, file, label and directives, with specific allowed assembly classes. There is a real
   [inline assembly sort](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/src/main/nml_model_set.c#L2382-L2394) and a
   [return-address operation](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/src/main/Undulate.c#L1065). The [assembly gate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/accepted_asm_gate.py)
   checks the origin of included assembly. In I's published JSON, `main/nml_model_set` has
   170/170 matched functions including `AlphaGroupSort` (112 bytes), and `main/Undulate` has
   13/13 including `UnduCheck` (752 bytes). Both individual entries show 100% fuzzy similarity.
   The published total therefore includes functions with inline assembly.
3. **Does it match at link time?** In strict mode [verify_report](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L307-L446)
   requires current images, original and emitted symbols, binding, VA, size and linked bytes.
   Accepted standalone asm earns no C credit there. Its [completion test](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L193-L248)
   follows derived inputs, data and BSS. Reporting mode can retain differences. The published
   workflow does **not** run this entire audit. II and III still carry a mandatory IOP-report
   branch in [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/tools/tu/verify_report.py#L446-L451) and [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/verify_report.py#L446-L451).
4. **What was published?** [objdiff project generation](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/objdiff_project.py#L110-L149)
   constructs comparison objects. It renames scaffold symbols, handles zero-size objects,
   reconciles labels, data words, GP relocation forms and padding. A [main candidate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/objdiff_project.py#L944-L956)
   starts complete if it has compiled source without scaffold macros. The
   [second pass](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/objdiff_complete.py#L21-L42) clears completeness if measured code
   or data falls short. This is useful normalization for comparison copies. It does not prove
   raw object identity or count only C free of inline assembly. Never use it to edit a candidate.

### Comparison with our evidence rules

| Question | Xenosaga | Klonoa 2 at the inspected commit |
|---|---|---|
| Function evidence | Linked images, object reporting, separate source and audit categories | [check](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/compare.py#L375-L517) resolves relocation targets and checks the other bits, size, padding and referenced data. Unknowns are ERROR. |
| What counts | Selected game scope and I's audio modules | [record](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/progress.py#L57-L82) requires EXACT, map identity, unique ownership and no inline asm. [verify](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2.py#L260-L294) recompiles and pins each ledger address and size. |
| Denominator | In-scope symbols and measured object data | All mapped functions in retail `.text`, libraries included. Spans include padding. Eight leading bytes lie outside them. [progress](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/progress.py#L82-L95) does not re-prove the ledger. |
| TU evidence | Original symbol information where available, inferred boundaries elsewhere, explicit storage and link checks | [Policy](matching.md) requires every function and datum and one base per section including code. No TU score. The stripped reference lacks original binding and relocations. |
| File identity | Flat output at original offsets, SHA-256, separate ELF diagnostics | A checks raw load and layout, B checks actual final bytes and SHA-1. No credit for preservation. |

Reported Klonoa baseline from the Phase 3A record: 188/188 TUs compile, 1,807 EXACT including
66 inline, 235 DIFFER and 13 ERROR. The ledger holds 1,741/8,290 functions and spans
330,752/2,285,324 bytes. No comparison of completion rates across these denominators is valid.

## Build and integration architecture

### Follow the inputs to the verdict

```mermaid
flowchart TD
  A[Local originals and public hashes] --> B[Split and generate skeletons]
  C[Tracked object contracts and data ranges] --> B
  B --> D[Main control using only skeletons]
  B --> E[Retained assembly and data]
  F[Recovered TU and headers] --> G[Compiler and assembler]
  G --> H[Check emitted code and data ownership]
  H --> I[Mixed link with explicit input order]
  E --> I
  I --> J[Map and symbol checks]
  I --> K[ROM link flattened at file offsets]
  D --> L[Control comparison]
  K --> M[Image comparison and SHA-256 gate]
  J --> N[Main unit checks]
  L --> N
  N --> M
  I --> O[Separate ELF-style link and diagnostic comparison]
  M --> P[CI generates objdiff report twice]
```

This is a responsibility diagram of I. The root gate depends on the unit checks. The diagnostic
ELF comparison is built but its booleans are outside the flat-image verdict. Data campaign checks
are separate from an ordinary build. IOP compilation is a separate CI step.

1. [Configure](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/configure.py#L277-L302) stages the original and
   [tracked inputs](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/tracked_inputs.py#L140-L195), runs splat, adjusts dialect and splits,
   stages headers and feeds the effective carve registry to Ninja generation. The public
   `main.objects.json` becomes `tu-manifest.json`. A similarly named file can mislead. All
   305 in-scope rows in III's [main.compile.json](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/objects/main.compile.json) say
   `mode=asm`, while its main object manifest says `c`. The
   [generator](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/ninja_main.py#L238-L262) uses the latter manifest. Neither legacy
   mode counts nor old acceptance fields are a current numerator.
2. [Main selection](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_main.py#L470-L551) walks the ordered text contributions.
   The normal path selects C where declared. The control substitutes the expected assembly
   and original unsplit data. A transition back to assembly can pin the next start. Declared
   [tail alignment](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/tail_align.py) accounts for padding. An address pin can conceal a
   short contribution, so independently check its extent and any fill.
3. [Symbol filtering](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/undef_filter.py#L25-L53) removes generated absolute definitions
   when a linked object supplies the name. The [link commands](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_main.py#L884-L949)
   use explicit scripts, aliases, maps and unresolved-symbol rejection. An alias that resolves
   at the expected address still needs evidence of the correct definition and binding.
4. [ROM-style placement](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_main.py#L637-L674) sets GP, virtual addresses and file
   positions, retains header and other local blobs, reserves zero-fill and embeds OV02.
   `objcopy -O binary` extracts the whole-file image. [Overlay generation](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_ovl.py#L609-L665)
   also uses [link_elf](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/link_elf.py#L35-L104) to derive an ELF-style script from
   object order, PHDRs, load addresses, alignment and NOBITS. Main has its own ELF generator.
   I and [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/tools/configure.py#L362-L374) link OV02 into main. [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/configure.py#L363-L375)
   embeds OV01. Both consumers must be rebuilt. Klonoa's DVP sections are a different mechanism.
5. [mapcheck](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/mapcheck.py#L297-L362) compares expected and observed pieces,
   rejects missing, displaced and oversized inputs and checks fill. It also detects
   [unexpected C storage](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/mapcheck.py#L764-L823), wrong symbols, misbound aliases
   and [ambiguous NOBITS owners](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/mapcheck.py#L935-L1010). The main build expressly
   requests map and provenance targets. The [overlay defaults](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_ovl.py#L778-L788)
   do not establish identical coverage of these main-only checks.
6. [unit_status](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/unit_status.py#L54-L83) requires the flat comparison. Its control,
   map and accepted-assembly reports are **optional in this aggregator**. A present false flag
   fails, but missing or unreadable optional JSON can be skipped. Do not evaluate it in
   isolation. [Root orchestration](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/configure.py#L384-L467) re-enters each unit and passes
   the image list to [elf_gate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/elf_gate.py#L496-L541). A manual subset cannot certify
   the complete set. [Public hashes](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/elf_gate.py#L194-L220) suffice for identity.
   The private TU manifest enriches attribution of [different ranges](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/elf_gate.py#L370-L422).
   A plausible data owner in a diff is a lead.

### Data ownership is the difficult part

A reference to an item, the definition of that item and the input providing its bytes can all
belong to different files. A function's float, string or jump table may be emitted implicitly.
Adding its object while retaining the original table can shift another TU, discard the new data
or leave pointers attached to an old copy. Zero-initialized storage is more dangerous because
no change to the file payload need expose a wrong allocation.

| I component | What the implementation does | Constraint worth keeping |
|---|---|---|
| [tu_manifest](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu_manifest.py#L137-L196), [validation](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu_manifest.py#L443-L474) | Groups functions with original/debug evidence and checks coverage and assignment. Reads private attempt files and imports the absent `tools.verify_project`. | Separate a provisional reconstruction from the small set of objects cleared for linking. This is not the public manifest generator to depend on. |
| [data_recover](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_recover.py#L645-L780) | Compares typed declarations, array shapes and extents before proposing definitions. Treats uninitialized storage separately. | A plausible type or correctly sized array is a candidate. Require an independent location and content witness. |
| [data_carve](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_carve.py#L221-L301), [split planning](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_carve.py#L3459-L3503) | Separates reserved range, generated extent, generating functions, owned symbols and references left on assembly. Multiple runs can interrupt one input section. | Keep the distinction even for a single run. In II `control_entry`, `.sdata` reserves [0x69B900, 0x69B948) but generated bytes end at 0x69B944, a four-byte difference to explain. |
| [Relocation attribution](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_carve.py#L3359-L3457), [object splitting](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_carve.py#L3627-L3675) | Handles 32-bit, paired HI/LO, GP-relative and literal references. Splits sections, rebases symbols and redirects section-relative relocations. Anchor search can ignore relocated words and trailing zeros. | Search is provisional. Require a full link and independent checks. Defer rewriting objects, which expands the trusted code base and conflicts with our ban on editing compiler output. |
| [data_gate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_gate.py#L1003-L1210) | Correlates allocation packet, compiler storage outside assembly blocks, alignment, object and linked symbol identity. [Placement checks](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_gate.py#L99-L208) include source and input hashes. | File equality cannot distinguish two equal zero regions. Check allocation and origin separately. |
| [data_integrate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_integrate.py#L665-L761) | Snapshots a batch, publishes candidates into the integration tree, compiles, allocates, regenerates headers, rebuilds, then invokes image and data gates. Saves phase and acceptance in a progress file. | A write can precede acceptance. Recovery requires rechecking inputs and a safe return to the control. A saved stage alone is insufficient. |

In II [PR 30](https://github.com/OpokXeno/xsg-ii-decomp/pull/30), splitting a TU at 0x00A9BC08 moved jump tables and BSS while leaving
a data table behind. The pinned overlay manifest now has `data_record_get` ending there and
[`think_dispatch`](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/src/ov01/think_dispatch.c#L88-L99) starting there. III instead
[merged TUs](https://github.com/OpokXeno/xsg-iii-decomp/pull/25). The recovered function is now in
[mainMenu.c](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/src/main/mainMenu.c#L2224-L2232). These are useful counterexamples to treating
an inferred file boundary or old review filename as authoritative.

**Inference for Klonoa.** Prefer one intact object with a single contiguous contribution per
nonempty section, or defer it. Record the input section and offset, retail interval, alignment,
symbols, references, observed provider, padding and evidence for each. Distinguish stored bytes
from memory-only ranges. An object with unassigned output, a synthetic absolute substitute for
its definition, or two proposed bases has failed admission even when all affected bytes are zero.
For repeated values use position and references. Phase 3A reports 1,001 copies of one float
word in `.lit4`. Value equality cannot locate its owner.

## Toolchain qualification

| Episode | Main in-scope flags recounted from object contracts | Pinned game cc1 variant and SHA-256 prefix | Patch records |
|---|---|---|---:|
| [I](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/toolchain-identity.json) | 146 × O2/G8, 43 × O2/G0, 1 × O2/G8 with sibling-call optimization disabled | fsv12 `58a63b84ed43` | 29 |
| [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/toolchain-identity.json) | O2 with G8/G0 in 100/95 rows, O0 with G8/G0 in 11/4 | fsv16 `25944d5c023a` | 35 |
| [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/toolchain-identity.json) | 305 × O2/G4 | fsv18 `f34429986ff9` | 38 |

Counts use `contract.flags` and the length of the game compiler's patch array. The common profile
name hides three distinct executables. Each identity file describes the base archive and members,
local variant, changes and intermediate hashes. This establishes a recipe, not historical identity.
I's README summarizes the earlier assembler. The identity file's `assembler_selection` specifies
the swap-corrected variant with `-g` and two exceptions. II and III still carry I's scope figures
in that field. Consult each actual object contract and the
[option decoder](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/toolchain.py#L58-L86). The SDK scaffold has a separate older profile.
The [overlay wrapper](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/cc_tu.sh#L37-L56) saves preprocessing and assembly, emits header
dependencies and treats assembler messages as failures.

* [toolchain_probe](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/toolchain_probe.py#L42-L88) records stack adjustment, branch, GP,
  64-bit accesses, floating point and coprocessor features. [compiler_calibrate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/compiler_calibrate.py#L28-L47)
  tries O0 through O3 crossed with G0/G8 on proposed source forms.
  [Exact text](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/compiler_calibrate.py#L115-L135) needs both the symbol body and section,
  without extra code. Its expected `config/calibration.json` is absent. The original experiment
  and rejected variants cannot be reconstructed from those scripts alone.
* [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/tools/tu/x2_calibrate.py#L145-L156) and [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/x3_calibrate.py#L227-L251)
  use homologs and compare only bits outside relocation masks over the candidate length.
  This helps discriminate contracts. It cannot verify the target address or exclude a shorter
  prefix by itself. [III's corpus tools](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/x3_compiler_evidence.py#L68-L153) compare
  helper calls, strings and code idioms. Similarity does not identify the original compiler.
* [II's inference code](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/tools/tu/map_infer.py) learns on I. The [O0 matches](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/symbols/x1-o0-homologs.json)
  are recorded as boundary evidence. III [tests caller sensitivity](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/tu_compile_evidence.py#L114-L176)
  by hiding earlier definitions or introducing experimental stand-ins after validating the
  control. It records [joins and cuts](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/tu-compile-evidence.json) alongside
  [data-order and sharing evidence](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/tu_limits.py#L87-L151). This is a method
  for ranking disputed boundaries. A failed experiment or a guess about a prototype must not
  change a map, authorize stubs or overrule the original file policy.
* [Path resolution](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/toolchain.py#L123-L142) permits local settings. The
  [hash check](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/toolchain.py#L198-L224) allows a named mismatch through
  `XENO_TOOLCHAIN_ALLOW`. The README motivates it for source builds. The condition itself is
  membership by tool ID. No evidence here shows a particular CI run used that exception.
  The CI shell uses `setarch linux32 -L` for legacy allocation sensitivity. That is a control
  to investigate only if a comparable host-dependent discrepancy is measured here.

**A historical exception in practice.** In [I PR 1](https://github.com/OpokXeno/xsg-i-decomp/pull/1)
the contributor reports explicitly allowing local assembler and linker builds while retaining
compiler pins. All six images reportedly passed even though a missing historical fsv3 path
blocked private TU auditing and the old ledger disagreed. A [maintainer review comment](https://github.com/OpokXeno/xsg-i-decomp/pull/1#discussion_r4155521094)
also challenged casts to volatile that lacked a hardware or semantic reason. These are separate
checks on reproducibility, acceptance history and plausible source.

**Keep the Klonoa contract.** [Our toolchain](toolchain.md) pins unmodified ee-gcc
`2.9-ee-991111-01`, C `-O1 -gstabs`, C++ `-O2 -gstabs -fno-exceptions`, default G8,
clean-room headers and LF sources. The checksum-based WSL mirror addresses stale edits and old
filesystem calls. Phase 3A separately pins modern MIPS GNU as/ld and libraries. The historical
assembler producing the candidate and the modern linker consuming it form a new combination
to qualify. Check ELF class, endian, machine flags, GP and gp0, relocations, section alignment,
warnings and final map on that combination. Keep a failing case with its command, tool hashes,
preprocessed source and assembly locally. Do not change flags, patch code generation or select
a profile because it makes one function pass. The original linker and all-TU compiler identity
remain unknown.

## AI-assisted development workflow

The four projects disclose assistance. Commit trailers identify Claude on some changes.
[I PR 72](https://github.com/OpokXeno/xsg-i-decomp/pull/72) describes an author model, independent model panels, factual review fixes
and rechecking after the original PR closed. [II PR 24](https://github.com/OpokXeno/xsg-ii-decomp/pull/24) records cross-model review,
manual configuration because generator inputs were absent and a disputed argument order.
[III PR 22](https://github.com/OpokXeno/xsg-iii-decomp/pull/22) consolidates declarations without claiming new functions. A
[permuter result](https://github.com/OpokXeno/xsg-iii-decomp/commit/f111ab09844b3b40d76302a4e918c411d59c536c) records a source-order
lead. A Z [worktree-agent merge](https://github.com/OpokXeno/project-zohar/commit/0773d0c851adde2aff8db156fdd50e201a9a5f94)
supports isolated parallel work on that port. A branch name alone cannot identify the executor.

### What the queue can enforce

```mermaid
flowchart LR
  P[Pending] -->|Dependencies done and resources free| C[Claimed]
  C -->|Renew| C
  C -->|Release or expiry| P
  C -->|Submit artifact and retain locks| S[Submitted]
  S -->|Rework with reason| P
  S -->|Review binds report to submission| R[Submitted with ready mark]
  R -->|Withdraw| S
  R -->|Integration checks publication and report hash| D[Done]
```

This shows the reviewed publication path. There are alternative closure paths.

| Mechanism in I | Evidence and limit |
|---|---|
| [Local SQLite claims](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L914-L975) | The writer [starts a transaction](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L1763-L1776), expires old claims, filters unfinished dependencies and held resource names, orders by priority and age, issues a token and holds locks. Undeclared shared inputs remain invisible. |
| [Expiry and submission](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L1336-L1397) | A heartbeat extends a live lease. Reclaim can rotate a lost token. Submission replaces it with a submission ID and keeps locks without an expiry. Review backlog can therefore stop the queue. Expiry does not recover unsaved work. |
| [Review](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L1411-L1486) and [integration](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L1515-L1589) | A ready mark binds a verdict and report to a submission. Integration closure checks a live separate task, the baseline lock, a different owner from the author, actual publication status and matching report hash. Distinct strings do not authenticate different people or independent reasoning. |
| [Other outcomes](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py#L1592-L1742) | Reviewed self-acceptance is refused. Rework returns work to pending. There is also explicit direct acceptance with authorization evidence and an exception for acceptance without publication. Do not infer every completed item received the illustrated review. |
| [Patch merging](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu_edit.py#L2868-L2932) and [file reservations](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_recover.py#L121-L148) | Three-way comparison separates function blocks, prelude and intervening text, detects scope and ordering conflicts and supports limited waivers. Data writes check a live owner and literal file locks. This is application-level coordination, not filesystem isolation. |

**Actual use versus capability.** I's [audit code](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu_audit.py#L6898-L6921) embeds dated
October review assignments and hashes tied to a local database. Its [ignore rules](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/.gitignore#L83-L103)
describe private worker/preflight tools. The [public header inputs](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/header_inputs/README.md)
are deliberately narrower. II and III describe private Trello coordination. The
[duplicate declarations after worker merges](https://github.com/OpokXeno/xsg-ii-decomp/commit/f82068169026264b513b88f3cf51e4d5c3ad84fd)
are concrete evidence of integration cost. Queue database, reviewer artifacts, scheduler,
private instructions, attempt logs, detailed spend and simultaneous worker counts were unavailable.
The path history shows introduction of `workqueue.py`, not an event history. There is no basis
for attributing the measured coverage to that queue, or estimating output per human or model.

**Transfer to Codex, Claude Code or another worker.** Keep [AGENTS.md](../AGENTS.md) as the one
contract. Use one executor per original TU, shared-header changes in sequence and a single
integrator. When there is authorized parallel work, reserve the TU **and** common headers, data
ranges and generated inputs it touches. Keep worktrees and caches independent as already required.
A reviewer should reconstruct the expected range from retail and inspect plausible source, raw
relocations and the map before seeing a proposed waiver. The integrator should recheck the combined
tree and reject an obsolete verdict. A second model's agreement is not evidence of a match.

For an interrupted attempt keep only base revision, candidate digest, owner, TU, dependencies,
command, best differing words and diagnostic, failed hypothesis, next discriminating test and
review disposition. Follow our existing stop rule of about ten unproductive rounds or three
unchanged outputs. Resume on new evidence and revalidate the base. Keep proprietary artifacts
local. Use the existing near-miss record until collisions or waiting time justify more tooling.
The 2,092-line queue plus the 6,047-line editor and private integration dependencies are a
substantial maintenance cost even before model calls and repeated builds.

## Testing and verification

| Layer | Observed protection | Blind spot or useful counter-test |
|---|---|---|
| Public code tests | [I's seven tests](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/test_data_carve.py#L45-L136), also in [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/tools/tu/test_data_carve.py) and [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/test_data_carve.py), cover leading and middle assembly-only literals, shared literals, whole candidates, published runs, unreferenced items and a missing sidecar. | Narrow test file. No evidence in the report workflows that it ran. Add tests for ambiguous ownership and missing evidence to our future pilot. |
| No-game checks | [Header checks](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/header_harvest.py) and synthetic tests are separable from original inputs. | The three progress workflows use private self-hosted runners and original inputs. They do not provide a clean public fork-PR build. Keep our synthetic tests distinct from local integration. |
| Freshness | [Input snapshot](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L35-L62) covers HEAD, tracked and relevant untracked inputs. [Finish](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L307-L381) checks modification times and hashes. [Reload](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L501-L509) checks mode, inputs and artifact hashes. | A timestamp alone does not bind an object to current headers. These checks are useful designs even where CI calls another path. Refuse a stale object, map, manifest or report after a failed build. |
| Whole images | [Flat comparison](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/compare.py#L48-L76) uses actual bytes. [elf_gate](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/elf_gate.py#L237-L258) also hashes the original. [I's targets](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/targets.json), [II's](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/targets.json) and [III's](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/targets.json) distinguish extracted files from external disc authentication. | Image identity is conditional on the reference. Local equality cannot identify the historical source, a unique compiler or a zero-sized owner. |
| Klonoa 2 | [Synthetic objects](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/tests/test_compare.py), [real source mutations](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/tests/test_integration.py), [ledger tests](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/tests/test_progress.py) and [Phase 3A planted faults](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/tests/test_rebuild.py) already cover wrong fields, constants, malformed identity, stale claims, assembly, data, layout, relocations, metadata and padding. | Historical WSL record gives 123 passed, including 16 rebuild cases. No current test can establish participation of a C object in a link that takes none. A new test should fail even if a discarded candidate leaves all retail bytes intact. |

### CI results and an important negative observation

| Workflow at snapshot | Runner evidence | Published JSON artifact ID |
|---|---|---|
| [I](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/.github/workflows/report.yml) | [Run 45600756388](https://github.com/OpokXeno/xsg-i-decomp/actions/runs/45600756388/job/139158732891), six EE images plus a separate IOP result, 495 functions from 25 sources, both IRX hashes agree | `15015198007` |
| [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/.github/workflows/report.yml) | [Run 45603305520](https://github.com/OpokXeno/xsg-ii-decomp/actions/runs/45603305520/job/139167553349), three EE images | `15016102358` |
| [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/.github/workflows/report.yml) | [Run 47731887095](https://github.com/OpokXeno/xsg-iii-decomp/actions/runs/47731887095/job/146342931683), four EE images | `16021219178` |

Recounted from the job logs, all 13 distinct EE image hashes agree with the corresponding
[I](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/originals.json), [II](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/originals.json) and [III](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/config/originals.json)
originals. Each main also has a control comparison. The alternate ELF comparisons report
`whole_file_identical=false` throughout. In III at 01:54:05 UTC on Dec 7, the
`COMPARE build/main.elf` step also reports `allocated_sections_bytes_identical=false`
and `allocated_section_fields_identical=false`. The flat main hash starts `bec09b76fd56`
and matches retail. The [ELF comparator](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/compare.py#L98-L137) summarizes sections
present by name and returns success after writing the report. [unit_status](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/unit_status.py#L54-L83)
reads the flat result. This explains the green run. The failing section and cause were not
available in the published progress JSON. It would be wrong to infer a mismatch in the flat file
or equality in that ELF. Our raw-link check must remain mandatory.

The [earlier I run](https://github.com/OpokXeno/xsg-i-decomp/actions/runs/42548868187) failed at report generation. A failed report
job alone is also insufficient to diagnose a byte mismatch. Keep build, comparison and report
failures distinct. Independent review is evidenced in PR narratives. A separate public audit
that regenerated all three results without maintainer infrastructure was not identified.

## Project Zohar architecture

[Z's project account](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/docs/about.md) describes native adaptation of recovered logic.
[Root CMake](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/CMakeLists.txt#L127-L141) and [game targets](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/CMakeLists.txt) build local
episode trees with shared support, converter and save libraries. These targets do not require
checking out and running the three EE matching builds. The inspected sources do not establish
a reproducible one-to-one import from the three matching tips.

| Boundary | Implementation evidence | What it proves or leaves open |
|---|---|---|
| Host and game | [Module interface](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/base/include/zohar/zgame.h), [I](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x1/port/x1_module.c), [II](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x2/port/x2_module.c), [III](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x3/port/x3_module.c) | Per-game entry points, disc descriptions and services behind a common contract. The host owns platform facilities. Shared conventions allow reuse without treating episodes as interchangeable binaries. |
| Console assumptions | [Offset allocator](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/base/runtime/zmem.cpp), [platform](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/base/infra/platform/zp.cpp), [floating-point options](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/CMakeLists.txt#L38-L69) | 32-bit references in managed memory, native platform services and compiler controls for numeric behavior. Pointer width is still a real risk. [Issue 17](https://github.com/OpokXeno/project-zohar/issues/17) reports an E.S. battle crash. The [tip](https://github.com/OpokXeno/project-zohar/commit/71f78e2e27ef9a10a53ca9a973032be17c48897a) addresses a 64-bit pointer offset. No retest is claimed. |
| Private data | [Conversion dispatch](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/app/convert/conversion.cpp#L15-L164), [I converter](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x1/convert/x1_convert.cpp#L225-L293), [disc tests](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tests/test_disc_packs.cpp) | Identify compatible discs, build local packs, verify entries and create rendering representations. Disc compatibility by structure is appropriate to that goal. It would be too permissive for our single reference hash. |
| Defaults and defects | [Settings](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/base/infra/cfg/zsettings.cpp), [I options](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x1/port/x1_options.c#L10-L28), [III policy](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/docs/x3/options-and-defects.md), registers for [I](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x1/ORIGINAL_DEFECTS.txt), [II](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x2/ORIGINAL_DEFECTS.txt) and [III](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x3/ORIGINAL_DEFECTS.txt) | Visible quirks can be retained with optional fixes, while unsafe host accesses are bounded. The card palette fix defaults off. [Runtime IDs](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/games/x1/include/x1_original_defect.h) and a [register checker](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/ci/check_defect_register.py#L62-L115) detect missing documentation links. A consistent ID does not prove original behavior. |
| Replay | [Input service](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/base/services/input/zi.cpp#L1028-L1069), [suite runner](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/suite/x1_suite.py#L286-L305), [comparison](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/suite/x1_suite.py#L410-L474) | Recorded pad states and frame anchors drive repeatable runs. Reference pictures can use a frame window, while baselines target a specified frame. Separate absent references from passes. |
| Regression | [Determinism](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/suite/step_determinism.py#L510-L582), [runner tests](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tests/test_suite_runner.py), [PR 12](https://github.com/OpokXeno/project-zohar/pull/12) | Compare picture keys and hashes and final state across runs, optionally compare logic frames and memory across rates. The PR documents false warnings from confusing rendered turns with logic frames. Repeatability cannot establish PS2 equivalence. |

[CTest registration](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tests/CMakeLists.txt#L292-L329) includes defect and distribution checks.
[Source and archive scanning](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/ci/legal_scan.py) is a useful safeguard, with no guarantee
of exhaustive detection. The [release workflow](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/.github/workflows/ci.yml#L146-L216) explicitly
disables test builds. Packaging success does not show CTest or game replay success. No tracked
`.zrec` campaign was identified. No private reference captures or end-to-end run logs were verified.

At inspection, [0.1.0](https://github.com/OpokXeno/project-zohar/releases/tag/0.1.0) offered Windows and Linux x86-64 and macOS arm64
and x86-64 archives with SHA-256 information. The tag points to
[`a17e463`](https://github.com/OpokXeno/project-zohar/commit/a17e463220db61a1044ca7e68a5a4d68c6dfebd7). Earlier 0.0.x and CI test
tags existed. The inspected commit mentions 0.1.1. A matching release and CI result for that tip
were not observed at collection time. These observations are time-bound.

## Comparison with previous references

This comparison uses the snapshots already documented in [research.md](research.md).
Earlier research was not repeated.

| Earlier reference | Recurring or divergent practice | Decision for Klonoa 2 |
|---|---|---|
| Sly 1–3, rac1 | Tool-enforced checks, pinned inputs and C among assembly recur. Xenosaga adds explicit data ranges and a control link. | Revisit the old deferral of whole-image validation now that 3A exists. Keep stricter relocation and raw-link checks. |
| OpenThievius and OpenRAC | Separate port and matching efforts. Z packages its own adapted episode sources and shared services. | Preserve console evidence in matching. A port can consume that knowledge later. |
| Other Ratchet & Clank projects | Toolchain discrimination, small agent contracts and tracking failed attempts help. rac2's ledger growth and compiler exceptions are warnings. | Preserve stop conditions. Reject per-function compiler exceptions and giant agent histories. |
| Nebula and Petari | Behavioral regression, fault planting and evidence-based findings recur in Z. The prior known-failure rule would catch a new failure hidden by a gain. | Compare individual results alongside totals. Keep replays for a future separate project. |
| Demo, PRS, entriphy/kl2_lv | Alternate builds and shared-source homologs can identify candidate boundaries. Different layouts and unlicensed inputs limit transfer. | Rank hypotheses only. Preserve the distinction between original names, retail-confirmed port names and guesses. |

## Applicability to Klonoa 2 and recommendations by priority

Classes follow [the index](research.md). **1** directly usable, **2** adapt or independently
implement, **3** conceptual only, **4** incompatible or unnecessary now. Cost is engineering
complexity for this project, not a time estimate. Low denotes a review or use of existing tools,
medium a bounded check with fixtures, high a new subsystem or uncertain reconstruction.
Each row refers to the mechanism and evidence above.

| When | Problem and evidence | Klonoa action and benefit | Cost and main risk | Class |
|---|---|---|---|---:|
| P0 before 3B | An unchanged file can hide a discarded input. I [control](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/ninja_main.py#L929-L949) and [map](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/mapcheck.py#L764-L823) | Require control and mixed links plus a map witness for every selected input. Detect an inert object under the current discard rules. | Medium. A link map alone may list unused inputs. | 2 |
| P0 | Equal data or references can point to the wrong owner. II [ranges](https://github.com/OpokXeno/xsg-ii-decomp/blob/21e2528bf6760adc8f5d8758574dd5cb5555b365/config/objects/data-carves.json) | Decide ownership, generated extent, padding, alignment and NOBITS for one intact object before cutting the split. Avoid duplicate storage. | Medium. Stripped symbols can make a candidate undecidable. | 2 |
| P0 | A green final hash can coexist with a failed ELF check. III [comparison](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/compare.py#L98-L137) | Keep mandatory A and B and a complete list of required reports. Prevent a packaging-only success. | Low. Confusing a final-only diff with validate. | 3 |
| P0 | Variant and host drift. I [identity](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/config/toolchain-identity.json) | Require a compatibility check of the existing compiler-produced object with Phase 3A ld. Preserve existing pins and warnings. | Medium. A new ABI diagnostic may block the pilot. | 2 |
| P0 | Ambiguous rights and missing private tools. I [ignore rules](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/.gitignore) | Derive a minimal public description independently. Keep generated fragments, binaries and private evidence local. | Low. A private dependency would prevent reproduction. | 3 |
| P1 during 3B | Misbound labels and fallback definitions. I [filter](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/undef_filter.py) | Verify real definitions, retained callers and resolved addresses in both directions. Catch an alias that masks a missing export. | Medium. C++ linkage and local labels require independent identity. | 2 |
| P1 | A stale success survives an interrupted build. I [evidence](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/verify_report.py#L501-L509) | Bind current inputs, object, map and outputs. Use existing hash and ELF inspection tools as an independent cross-check. | Medium. Missed headers invalidate the claim. | 2 |
| P1 | Lost or shared literals. I [negative cases](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/test_data_carve.py#L70-L136) | Add synthetic ownership faults and private source mutations. Recheck adjacent ranges and all functions. | Medium. Repeated constants can produce false confidence. | 2 |
| P1 | Similarity can conceal a lost match. [Existing comparison](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2.py#L370-L387) and Nebula | Use existing `compare`, `verify`, `progress`, `cmp` and `readelf`. Detect regressions hidden by aggregate totals. | Low. Keep advisory link output separately. | 1 |
| P2 campaigns | Conflicting reviews and shared files. II [worker collision](https://github.com/OpokXeno/xsg-ii-decomp/commit/f82068169026264b513b88f3cf51e4d5c3ad84fd) | Start with TU reservations, dependency list, review digest and one integrator. Automate only measured contention. | Low initially. A stale reservation needs an owner and expiry. | 2 |
| P2 | Disputed TU boundaries. III [sensitivity experiments](https://github.com/OpokXeno/xsg-iii-decomp/blob/fe75d7773452fd98b2fc33e472b08d970c2f7a03/tools/tu/tu_compile_evidence.py#L114-L176) | Compare controlled variants privately to prioritize retail investigation. Reduce blind edits. | High. Correlation is not permission to split a TU. | 3 |
| P2 | Public contributors lack private inputs. I [workflow](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/.github/workflows/report.yml) and Z [tests](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tests/CMakeLists.txt) | Consider a synthetic-only public job and separately attested local results. Avoid exposing private inputs to untrusted changes. | Medium. Users can mistake partial CI for matching. | 2 |
| P3 future port research | Host drift and original defects. Z [register](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/ci/check_defect_register.py) and [replays](https://github.com/OpokXeno/project-zohar/blob/71f78e2e27ef9a10a53ca9a973032be17c48897a/tools/suite/x1_suite.py) | Retain evidence of original behavior now. Consider IDs, input replays and separate platform services only in a separate port effort. | High. Deterministic errors can look correct. | 3 |
| P4 avoid | I [object surgery](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/tu/data_carve.py#L3627-L3675), exceptions and patched compilers | Reject post-processing candidate objects, changing flags for individual matches, masking final comparisons or counting asm. Preserve the original proof. | High integrity risk. | 4 |
| P4 avoid | I [queue](https://github.com/OpokXeno/xsg-i-decomp/blob/5c0dc1cc877a11e797464171b2ce85fbcf2f174d/tools/workqueue.py), embedded overlays and large generated inventories | No scheduler, vendor-specific reviewer stack, secondary image framework or full campaign database for one object. | High upkeep and no demonstrated pilot benefit. | 4 |

## Risks and limitations

* The counts reproduce published bookkeeping. They are conditional on inferred boundaries, scoped
  symbols and comparison-object transformations. They cannot prove original authorship, complete
  pure C coverage, historical compiler identity or behavior on hardware.
* Missing private tools, benchmark inputs, acceptance records and campaign data prevent a full
  replay of development. A public build route can exist alongside a non-reproducible private audit.
  No independent build, decompilation, runtime or license audit was performed.
* Static inspection targeted build and reporting paths, representative sources, selected tests,
  PRs, history and documentation. It was not a line-by-line audit of every source or dependency.
  Git dates can predate visibility. Issue counts, tags and hosted artifacts can change.

## Open questions

* What caused III's alternate main ELF difference? A section report and the two link maps would
  distinguish an allocation error from differences confined to that representation.
* What fraction of the published functions survives our exact inline-assembly exclusion?
  Neither the badge nor the aggregate report supplies that classification.
* How often did the queue run, how many private submissions were rejected and what did review
  cost? Only event records with identities, durations and failed attempts could answer.
* Which retail TU defines the three pointers at 0x003FA830 through 0x003FA838 and the disputed
  `bios.c` tables? Xenosaga cannot resolve these. Preserve existing [open decisions](status.md).
* Can the first intact Klonoa object satisfy the mixed ABI, alignment and symbol constraints
  without rewriting the object or weakening either validation level?

## Evidence and references

The source links above identify the relevant implementation at each pin. To repeat the **documentary**
checks with GitHub access, substitute the full repository and SHA from the first table.

1. Inspect `gh api repos/OWNER/REPO/git/trees/SHA?recursive=1` and check `truncated`. Match
   tools by both path and blob SHA. Read pinned files from GitHub's raw text endpoint.
   Inspect `gh api --paginate 'repos/OWNER/REPO/commits?sha=SHA&per_page=100'`, path history
   for `tools/workqueue.py`, contributors, PRs, issues, workflow runs, tags and releases.
2. Group `main.objects.json` rows by `in_scope`, category and mode. Count entries in each
   functions array. Sum in-scope overlay `functions` by unit and add `iop.json` unit counts
   once. Count unique TU keys in `data-carves.json`. Compare with README rows.
3. Check the run's head SHA and inspect job logs, separating `whole-file` from `elf` and IRX
   results. Read only `report.json` from the listed Actions artifacts in memory. Compare
   `measures`, categories and unit completeness. The reports can expire or require login.
   These steps check published evidence without executing a project build.
4. Local documentation checks cover the tracked diff, new file, links, pinned identities and
   `git diff --check`. No setup, pytest, extraction, rebuild, matching, ledger verification
   or gameplay check was performed for this documentation change.

## Implications for Phase 3B

### Existing guarantees

[Phase 3A](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/rebuild.py#L150-L218) authenticates retail, splits locally and refuses
to overwrite changed inputs. The [builder and packager](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/rebuild.py#L220-L279)
consume the split without a reference ELF argument. The [validator](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/kl2lib/rebuild.py#L336-L365)
authenticates retail again. A checks the raw layout and stored load bytes independently of the final
candidate. B demands the complete 3,208,684-byte file and SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. Keep both, including the measured raw `.bss`
alignment of 0x100 versus the serialized 0x8000. The reported load starts at file offset 0x1000,
VA 0x100000, with 0x2FC188 stored bytes and 0x565A44 bytes of memory.

No source TU participates. The 41,342 reported text relocations cover jumps and GP-relative
uses. HI/LO immediates and embedded data pointers can still contain linked values. The 16 opaque
text bytes, VU ranges, DVP overlays and non-allocated metadata must remain intact. IOP and VU source
integration are outside this task.

### Decisions before implementation

1. **Pilot and admission.** Prefer one small intact C TU with all functions recorded, unique names,
   no inline asm, one text base and independently attributable sections. Decide whether to require
   no owned data for the first trial. Document every nonempty input including data no function reads.
   Reject ambiguity and choose another candidate if necessary.
2. **Evidence format.** Agree on a minimal public description of paths, ranges, bindings,
   alignment, references and the reason for each boundary. Decide where to keep the local map,
   object and per-run digests. State which missing evidence blocks acceptance. Do not extend
   `matched.tsv` to carry integration state.
3. **Authority and fallback.** Decide who approves the interval and reviews the observed linker
   inputs independently. Keep Phase 3A runnable unchanged as a control. Fail the mixed attempt
   on a missing object, incompatible flags, orphan, duplicate, unproved alias or stale result.
   Do not silently retry with assembly.

**Worked hypothesis, not a selected pilot.** [ab_access.c](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/src/abe/ab_access.c) has two
accessors using `GameGbl`. The [ledger](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/matched.tsv#L1-L4) records 12 bytes at
0x00100130 and 20 at 0x00100140. The [next mapped start](https://github.com/SalustLab/klonoa2_decomp/blob/ddb5c48df8ef406afbe40cc93228290d312eb06f/tools/symbol_addrs_all.txt#L6-L8)
is 0x00100158. The spans are 16 and 24 bytes, so 32 body bytes leave two four-byte intervals
to classify. Inspect the real object to distinguish internal alignment and terminal fill, check
the `GameGbl` reference against retail and rule out extra emitted storage. The 40-byte span
is not proof that the object owns all 40. No object was compiled for this hypothesis.

**Negative control.** `objkazd.c` keeps six valid entries but implies bases 0x001A5CA0 and
0x001A5C60 across `ObjIki`. It must fail whole-TU admission with the ledger untouched.
`hrPtMain` also warns that earlier assembler input can affect a later instruction. Do not
reassemble a hand-edited fragment to make a later function fit.

### Suggested acceptance criteria for the maintainer

| Future check | Expected evidence | Reject even if the final hash matches when… |
|---|---|---|
| Establish control | A clean 3A build passes A and B. Freeze source, headers, map, flags, tools and split identity. | A previous run supplies an output or a required report is missing. |
| Prove the object | The same unmodified object checked for the TU is linked, with its hash, section table, symbol bindings, sizes and relocation inventory recorded. | A required contribution is missing, a discard is unexplained, an absolute alias substitutes for a definition, or an unreferenced datum has no owner. |
| Prove placement | Link map and independent ELF inspection show each half-open range once, expected section order, padding and NOBITS extents, GP 0x003FE070 and correct cross-boundary references. | A retained jump lands at the wrong definition, two owners overlap or an alignment gap hides missing content. |
| Reject bad input | In a disposable local copy, change an emitted source value. Normal object admission must reject it. Independently remove the required provider and expect failure. | Either fault is accepted or silently falls back to the control. |
| Prove causality | In a separate isolated link test, use the same placement rules with the deliberately changed object. Require a difference at the predicted location in the raw load and the mixed file. Confirm the control is unchanged. | The candidate had no effect, an old object supplied the bytes, or the only evidence is rejection before linking. |
| Validate both products | `kl2build.py validate`, independent raw-load and full-file `cmp`, `readelf` and SHA-1 agree. Repeat from clean inputs and compare hashes for deterministic outputs. | Only `diff` passed, only the packaged file matches, or the second run reuses unverified artifacts. |
| Preserve matching | Same-tree `verify`, `progress`, `check --all --json`, per-function `compare`, separate link diagnostics and applicable tests with no unexpected skips. | Any EXACT regresses, a DIFFER worsens, new ambiguity appears or integration alone earns progress. |

These criteria are proposals. They leave the maintainer's function, TU, SDK, naming and metric
decisions intact. No Phase 3B work or native port is authorized by this note.
