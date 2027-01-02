# Phase 3B investigation and architecture plan

2026-12-12 · NTSC-U `SLUS_201.51` · [ada41f5](https://github.com/SalustLab/klonoa2_decomp/commit/ada41f532cd1532465c3bc7f4bd36406d90706ec) · **Stage 5 passed for the qualified snapshot.**

> **[Gold after cd49](#gold-after-cd49).** Two clean links reproduced retail with 614 inputs. Compiler output accounts for 99.2246% of text, including internal padding, and 98.6034% in function bodies alone. Phase 3A BFD remains the sole operational build.

> **[Gold with function sections](#gold-with-function-sections).** Two independent links reproduced retail with 477 providers and 86.2299% compiled text. Phase 3A BFD remains operational.

> **[Stage 26A](#stage-26a).** Both experimental Gold links reproduced retail with 429 providers (74.2388%).

> **[Stage 25A](#stage-25a).** Both experimental Gold links reproduced retail with 419 providers (71.6937%).

> **[Stage 24A](#stage-24a).** Both experimental Gold links reproduced retail with 418 providers (71.4308%).

> **[Stage 23A](#stage-23a).** Both experimental Gold links reproduced retail with 415 providers (70.6646%).

> **[Stage 21A](#stage-21a).** Experimental Gold reproduced retail twice with 411 providers (69.8972%).

> **[Stage 20A](#stage-20a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 408 providers and 1,591,356 compiled text bytes
> (69.6335%). Phase 3A BFD remains the sole operational build.

> **[Stage 19A](#stage-19a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 405 providers and 1,584,764 compiled text bytes
> (69.3450%). Phase 3A BFD remains the sole operational build.

> **[Stage 18A](#stage-18a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 398 providers and 1,557,312 compiled text bytes
> (68.1438%). Phase 3A BFD remains the sole operational build.

> **[Stage 17A](#stage-17a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 394 providers and 1,510,092 compiled text bytes
> (66.0776%). Phase 3A BFD remains the sole operational build.

> **[Stage 16A](#stage-16a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 386 providers and 1,446,868 compiled text bytes
> (63.3111%). Phase 3A BFD remains the sole operational build.

> **[Stage 15A](#stage-15a) (2026-12-30).** Both experimental Gold links
> reproduced retail with 377 providers and 1,354,504 compiled text bytes
> (59.2695%). Phase 3A BFD remains the sole operational build.

> **[Stage 14A](#stage-14a) (2026-12-30).** Both integrated Gold links
> reproduced retail with 368 providers and 1,292,412 compiled text bytes
> (56.5525%). Phase 3A BFD remains the sole operational build.

> **[Stage 13A](#stage-13a) (2026-12-30).** Both integrated Gold links
> reproduced retail with 361 providers and 1,173,720 compiled text bytes
> (51.3588%). Phase 3A BFD remains the sole operational build.

> **[Stage 12](#stage-12) (2026-12-29).** Both experimental Gold links
> reproduced retail with 351 providers and 1,147,772 compiled text bytes
> (50.2234%). Phase 3A BFD remains the sole operational build.

> **[Stage 10B](#stage-10b) (2026-12-28).** Both 264-object links
> reproduced retail with 722,960 compiled text bytes (31.6348%).
> The ten checkpoints added 62 providers. BFD remains operational.

> **[Stage 10A](#stage-10a) (2026-12-28).** Both 202-object links reproduced
> retail with 460,336 compiled text bytes (20.1431%). Three additions passed
> one-byte trials. The gate requires four distinct new providers.

> **[Stage 9C](#stage-9c) (2026-12-27).** The 189 C objects reproduced
> retail alone and with ten C++ objects. The combined link supplied
> 452,720 bytes of `.text` (19.81%). BFD remains operational.

> **[Stage 9B](#stage-9b) (2026-12-27).** The 51- and 101-input links
> reproduced retail with compiled contributions in all six data sections.
> Ranks 53 and 83 failed admission. BFD remains the operational linker.

> **[Stage 9A](#stage-9a) (2026-12-27).** The 11- and 45-input mixed
> links both reproduced retail without `ht_bcommon.o`. Gold remains experimental.

> **[Stage 8](#stage-8) (2026-12-27).** The current HT pair stopped before
> link on `a52260e`. The expanded `ht_bcommon.o` needs seven text bases.
> The separate [census](#linkability-census) covered all 442 TUs.
> BFD remains the only operational build.

> **Stage 7 (2026-12-19).** [Reader qualified](#stage-7-reader-qualification).
> [Original HT pair admitted, 20/20](#stage-7-pair-admission) with direct GP
> dependency verified. This supersedes the [initial rejection](#stage-7)
> for the new experimental pin only. Stop before adding another provider.
> Phase 3A with BFD remains the only operational build.

> **[Stage 6](#stage-6) (2026-12-18).** Three separate 20/20 admissions
> over 5d76963. The earlier stops record their original scope. BFD remains
> the only operational linker. Combined links remain outside this decision.

> **Stage 5 after STD-3 (2026-12-18).** [Independent audit, 20/20](#stage-5-after-std-3).
> This decision supersedes the two rejections for the working tree over `5434598`
> only. The earlier results and stops below describe their respective snapshots.
> Phase 3A with BFD remains the only operational build. Stop before stage 6.

> **Stage 4 after STD-3 (2026-12-18).** [Real integration passed](#stage-4-integration-after-std-3)
> with both qualified linkers. The earlier stops below record the scope at the time.
> The 18/20 decision stands. No pilot admission. Stop before stages 5 and 6.

> **Stage 3 path validation (2026-12-18).** [STD-3 passed](toolchain.md#stage-3-manifest-paths).
> The producer now checks each serialized name against the single-line receipt rule.
> Both qualified links retained the reference bytes and ordered manifest digests.
> Stage 2 remains the last fully validated stage. The second audit rejection stands.
> No pilot admission or authorization for stages 4–6.

> **Stage 4 reopened (2026-12-18).** [Evidence correction verified](#stage-4-evidence-correction).
> The stage 5 rejection stands. Wait for authorization for a new independent audit.
> No pilot admitted. Earlier stops below record the decisions at the time.

> **Stage 3 reopened (2026-12-18).** [Evidence correction verified](#stage-3-evidence-correction).
> Stop before stage 4. The stage 5 rejection still stands. No pilot admission.

> **Stage 5 decision (2026-12-18).** [Evidence publication failed the audit](#stage-5-independent-audit).
> `drawof.o` remains unadmitted. Phase 3A with BFD remains operational.
> Earlier milestones below record their results at the time. Stop before further work.

> **Stage 4 update (2026-12-18).** [Admission and causal tests passed](#stage-4-negative-admission-and-causality).
> Mixed packages are private test artifacts. Earlier stops below are historical.
> **Stop before stage 5.** The maintainer has not admitted the pilot.

> **Stage 3 update (2026-12-18).** [The direct mixed link passed](#stage-3-experimental-mixed-link).
> Only the explicit stage 3 command uses the corrected Gold. Phase 3A still uses BFD.
> Earlier stops and initial recommendations below record the investigation history.
> **Stop before stage 4.** Pilot admission requires separate authorization.

> **Stage 2 update (2026-12-18).** [Static ownership passed for drawof.o](#stage-2-static-ownership).
> The maintainer accepted the isolated stage 1 result and authorized stage 2 alone.
> This supersedes earlier stage 2 stops. Phase 3A remains the only operational build.
> Stop before Gold adoption, stage 3, a mixed build or a pilot.

> **Stage 1 update (2026-12-18).** [Gold qualified for four isolated links](#gold-qualification-for-one-original-at-a-time).
> This supersedes the stage 1 stop for those experiments only. BFD remains blocked.
> No operational adoption, stage 2 or pilot is authorized.

> **Stage 1 blocked (2026-12-17/18).** [Reader qualification](#stage-1-reader-qualification)
> supersedes the original stage 0 recommendation below. The diagnostic is complete.
> Keep 3A operational and stop before stage 2 or the pilot.

## Executive summary

The following summary records the original 2026-12-12 investigation. See the dated updates above.

**Stop before substituting any range.** Phase 3A reproduced twice. Its pinned GNU ld rejected
**188 of 188** historical checker objects while reading symbols, before placement. Assembling
the compiler's unedited `.s` files with 3A GAS also failed to yield a usable replacement in the
25-object C shortlist. No intact pilot is link-qualified.

**Recommendation.** Authorize a read-only compatibility diagnostic first. Keep `drawof.c` as the
first *layout* candidate. Four nontrivial functions fill exactly 448 bytes, with 15 incoming calls
and no owned data or outgoing relocations. Once the original-object requirement can be met,
use a small ownership record to drive whole-section replacement and explicit linker selectors.
Require a fresh control, positive contribution evidence, a rejection test and a separate
post-link causality test. No mixed game image, admission tool or new test was built here.

**Evidence convention.** *Code* describes this checkout. *Measured* means executed here.
*Historical* covers [status](status.md), [prior research](research.md) and the
[Xenosaga study](research-xenosaga.md#implications-for-phase-3b). *Inference* ranks risks.
*Hypothesis* needs a specified experiment. *Open* marks missing evidence or authorization.
The design and milestones below are proposals. Retail is authoritative for bytes, the map
is supporting evidence, and [function and TU claims](matching.md) remain separate.

## Verified baseline

**Measured.** Clean Windows `main` at the handoff commit, no later commits. WSL Git's apparent
changes vanished with `git diff --ignore-cr-at-eol` and `git -c core.autocrlf=true status`.
No checkout or configuration change. The default distro was PSBBN. Ubuntu 24.04 had the
checker venv and compiler, but lacked the [3A package](toolchain.md#phase-3a-assembly-build).

| Check | This run compared with the historical 3A report |
|---|---|
| Checker | `verify` 1,741/1,741. `progress` 1,741/8,290 (21.00%), 330,752/2,285,324 span bytes (14.47%). Eight initial bytes outside spans. Same. |
| Two `check --all --json` runs | 188/188 compile, 2,055 functions, 1,807 EXACT including 66 inline, 235 DIFFER, 13 ERROR. Expected exit 1, both stderr files empty. `compare` zero changes, JSON identical. Same totals. |
| Host discrepancy | Initially 120 passed, 3 skipped. Extraction succeeded, build failed on missing `/usr/bin/mips-linux-gnu-as`, validation failed on the missing output. No old 3A tree was present. |
| Isolated reproduction | Official Ubuntu `binutils-mips-linux-gnu_2.42-2ubuntu1cross5_amd64.deb` verified against the documented SHA-256. Exposed only the pinned tools/libraries via read-only overlays in a private WSL mount namespace. All five `rebuild.PINS` and Rabbitizer matched. No installation, tool substitution or flag change. **123 passed, zero skipped.** The ordinary host still lacks this package. |
| Control, twice | Empty build directory, then `clean` between runs. A and B passed twice. Identical SHA-256 lists for 62 split files and five outputs. 571,329 words plus 16 opaque bytes. `text.o` has 29,067 R_MIPS_26 and 12,275 R_MIPS_GPREL16. Same. |
| Independent | `readelf -WhlS`, `cmp` and SHA-1 agree. Raw and final load at file 0x1000, VA 0x100000, filesz 0x2FC188, memsz 0x565A44. Stored SHA-1 `e7c47daca9d3adcfcdcf35939958e3257d110109`. Final and retail both 3,208,684 bytes, `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. Raw ELF retains symbols and is 4,130,044 bytes. |

One **historical interpretation changed** despite stable totals. See the negative control below.
The historical upstream CMake/SDK result concerns a separate build.

## Toolchain compatibility and experimental findings

**Code.** [compile_source](../tools/kl2lib/toolchain.py) uses ee-gcc 2.9-ee-991111-01 and its
assembler, C `-O1 -gstabs`, C++ `-O2 -gstabs -fno-exceptions`, default G8, SCE/RETAIL and the
project include order. [read_object](../tools/kl2lib/compare.py) reads symbols individually,
allocated PROGBITS/NOBITS and REL. It collapses undefined and common storage into an absent
section. It checks no local/global ordering. [3A](../tools/kl2lib/rebuild.py)
uses a separate assembler and ld.bfd 2.42. Its script selects `.part.*` and discards regular
`.text .data .bss` plus specific metadata. `diff` alone has no raw link to check.

**Measured on checker outputs.** ELF32 little-endian ET_REL, System V ABI version 0, EM_MIPS
(8, shown as MIPS R3000). Processor flags indicate MIPS III/R5900 EABI64, independent of ELF
class. 169 objects have `0x20924001` (noreorder), 19 `0x20924000`. Retail, raw 3A and 3A
`text.o` use `0x20924001`. The 3A input `.part.text` aligns to 1, the output to 64.

### Blocking result

* Each unchanged object was supplied separately alongside a tiny valid `.part.text` input to
  the actual 3A script and pinned ld. **All 188 exited 1** with `.symtab local symbol at index …`.
  The first offending local was `gcc2_compiled.` every time. This happens even with no functions.
  A direct, single-input link of `drawof.o` with an explicit selector failed identically.
* In all top three, `.symtab.sh_info = 6`, local NOTYPE markers `gcc2_compiled.` and
  `__gnu_compiled_c` occupy 6 and 7, and the first global is 8. Across 188, **96** have a
  contiguous local prefix ending later than declared. **92** also interleave locals after
  nonlocals, e.g. `hr_bgwk.o` global 16 and local 20. Changing a single index could not cover
  that group. Moving symbols would also affect relocation indices. No object was edited.
* **Isolation.** The historical assembler produced a linkable two-instruction fixture. Adding
  one local label preserved all eight code bytes but left a local at `sh_info = 6`. ld rejected it. Modern
  GAS linked both variants. The direct old-as fixture has flags `0x20920001` in both cases,
  so it isolates the symbol issue only. It does not establish mixed EABI compatibility.
* **Inference.** This is an input-format barrier before layout, independent of TU choice or
  the discard policy. Subsequent diagnostics, including old `.mdebug` handling, remain **open**.

### Stage 1 reader qualification

**Blocked on 2026-12-17/18.** On Windows `main` at `ada41f5` with the local stage 0 work,
Ubuntu-24.04 reproduced the [pinned toolchain](toolchain.md#phase-3b-stage-1-reader-check).
The original 188 cache objects matched the stage 0 hashes before and after the probes.
A separate checker run with private temporary mounts over the object and source mirror
caches reproduced every hash. The links used the original paths outside those mounts.

**Measured controls.** Assemble a synthetic eight-byte global FUNC `example` at offset 0
(`jr $31`, `nop`, noreorder) and a separate `jal example`, `nop` caller. Select the caller's
`.text` at 0x200000 and the provider's at 0x200100, discarding generated metadata only.
Hold the assembler, caller, flags and script fixed within each family. Move just the
`ordinary_local:` line from before the global declaration to after the global label.

| Provider and prediction | Exit | Observed evidence |
|---|---:|---|
| Historical as, no extra local, valid boundary | 0 | `sh_info` and first global 6. Map attributes eight bytes to the provider. Section-backed global FUNC at +0, size 8, words 0x03E00008 and 0. R_MIPS_26 at caller +0 becomes 0x0C080040. |
| Add the local before the global, testing an understated boundary | 1 | Local 6, first global 7, `sh_info = 6`. Rejected at 6. |
| Add the local after the global, testing interleaving alone | 1 | First global 6 equals `sh_info`. Rejected at local 7. Same eight bytes in all three inputs. |
| Pinned 3A GAS, same three synthetic sources | 0 each | With the local, index 4 precedes the first global at 9, matching the declared boundary of 9. All three contribute the full 16 bytes including padding, preserve the FUNC and resolve the same call. |
| Remove the provider in each family | 1 each | Undefined `example`. No output. |

The historical fixtures use 0x20920001, the 3A fixtures 0x20924001. These are separate
controls. Neither reassembles a checker TU. An ordinary local is legal in the accepted
control. A correct first-global index alone cannot describe interleaved bindings.

**Measured originals.** The [minimal 3A probe](#evidence-and-reproducible-commands)
repeated over 188 inputs failed 188 times at `gcc2_compiled.` with exit 1. The stage 0
diagnostic matched byte for byte (96 contiguous, including two all-local, 92 interleaved).
Without any script or other input `drawof.o` failed twice at index 6. Separate synthetic
callers requested `DrawObjFunc`, `abGetKlonoa`, `htInitRand` and `hr_bg_onoff`. With their
original providers, ld failed at 6, 6, 6 and 9 respectively. Without each provider the
corresponding name was undefined (all eight exits 1). In `hr_bgwk.o` the first nonlocal
is 11, the first global function is 16 and later locals are 20 and 24. The rejection at
9 precedes both later locals. The synthetic interleaving case isolates that second fault.

**Reader search.** The 45 invocations per representative (`drawof.o`, `hr_bgwk.o`, including
controls and one repeated default-script case) all exited 1. The same modes rejected both
historical local-label fixtures. The table groups commands by the prediction tested.

| Change from the native link | Result |
|---|---|
| Explicit `-b elf32-tradlittlemips`, script `TARGET`, `-b elf32-ntradlittlemips`, `-b elf32-little`, target mismatch options | 88 of 90 runs across the entire search stopped at the original local index. The two exceptions were generic ELF input on `hr_bgwk.o`, with and without `--no-warn-mismatch`, rejected for MIPS relocations. |
| All six advertised emulations with `-EL`, explicit ELF output, traditional format, static/shared/PIE, partial links, emitted relocations | No accepted reader. Partial tests sent output to a sink and never supplied a derived input. Some modes also fail on valid controls. |
| Default or explicit script, input order, group, forced inclusion or demand, GC, symbol retention, discard, stripping and memory options | No original section reached placement. No export, offset, word or call witness was available. |
| Bare LE emulation, warning, mismatch, recovery and section-check switches | The failure persists without `--fatal-warnings`. Even `--noinhibit-exec` gave no product. |
| False positives, synthetic only for raw formats | `--just-symbols` on the valid fixture exits 0 with `LOAD`, ABS `example` at zero, no provider bytes and a call to zero. `-s` loses the export. Generic ELF output loses FUNC type. Raw input leaves `example` undefined. |

**Inference and stop.** The available ELF readers cannot admit these exact inputs under
the current criteria. No conclusion follows about later ABI, debug, relocation or layout
compatibility. Keep original identity and 3A unchanged. A different reader needs a separate
maintainer decision and fresh qualification. Rewriting metadata would break the identity
requirement and could invalidate relocation indices. No stage 2 or pilot work is authorized.

**Reproduction and regressions.** Private `local/phase3b-research/stage1.WarsnB/README.md`
indexes the commands, SHA-256 lists, maps, diagnostics and per-command `acceptance.tsv`.
Use a new directory for repeats. The unchanged suite passed 140 tests with no skips,
`verify` passed 1,741/1,741 and `check --all --json` returned the expected 1 with zero
function changes against stage 0. Existing 3A products passed A/B and independent load
and whole-file comparisons. These checks grant no mixed-build credit.

### Gold qualification for one original at a time

**2026-12-18, stage 1 only.** The authenticated [Gold executable](toolchain.md#isolated-gold-experiment)
qualified experimentally for the four individual original-object links below. The BFD
finding above stands. Neither linker is qualified for the entire corpus. Keep 3A as the
only operational build. Adoption, stage 2 and a pilot each require a maintainer decision.

**What changed the result.** With the same caller, script and flags as BFD, Gold linked
the modern positive control twice. It also emitted code for both defective historical
fixtures and for the original `drawof.o`. Those three default products failed the ELF
check despite exit 0. In each historical fixture `.symtab.sh_info` was 1 with a local at
1. In the original-object link it was 1 with locals at 4 and 5. Reversing inputs,
omitting the script, `-b elf`, `-static`, `-S`, `-x`, `-X` and `--discard-none` left
late locals. `--retain-symbols-file` could omit them. The stronger result below retains
them by naming the existing locals in an anonymous `--version-script`. Gold writes the
local prefix and boundary in the executable. The checker files remain byte-identical.

| Experiment and prediction | Gold 1.16 | BFD 2.42 |
|---|---|---|
| Prior modern base and both legal local placements should bind `example` | 0 each, full 16 bytes, size 8 FUNC | Same |
| Prior legacy base should contribute eight bytes | 0, correct call | Same |
| Legacy prefix and interleaved labels with explicit local scope | 0 each, local 1, boundary 2, size 8 global FUNC at +0 and all eight bytes | 1 each at input index 6 and 7 |
| EABI64 caller with those same two historical providers | 0 each, flags 0x20924001 and same witnesses | 1 each at 6 and 7 |
| Omit `example` or any of the four original providers, retaining any helper sections | 1 for each required name, no product | Same |
| Four original links with explicit scope and required synthetic imports | 0 each, witnesses below | 1 at 6, 6, 6 and 9 before placement |

The legacy-only controls have flags 0x20920001. The EABI64 controls and all four
qualified products are ELF32 little-endian EM_MIPS System V v0 ET_EXEC, flags
0x20924001 (MIPS III, R5900, EABI64, noreorder). One PT_LOAD covers the allocated
bytes at file offset 0x1000, VMA 0x200000. Gold also emits PT_NULL. No unresolved
relocations remain. These are isolated test addresses. No retail layout is claimed.

**Contribution checks.** Each original came directly from its checker path. For each
link the map identifies the input path, section, VMA and extent. The independent check
compared the file and load bytes, every defined named symbol's binding, type, size,
visibility, section and offset, the local partition, and every instruction word against
the input and its REL records. At caller +0 the sole R_MIPS_26 changed 0x0C000000 to
0x0C080040. Decoding the opcode and index with PC+4 gives `jal 0x200100`, the required
provider export, with the delay slot unchanged. The four repeats matched by SHA-256.

| Original and required target | Original .text bytes / output tail padding | Verified provider evidence |
|---|---:|---|
| `drawof.o` / `DrawObjFunc` | 448 / 0 | Four global FUNCs, 112 bytes each at 0, 0x70, 0xE0, 0x150. Every word unchanged. No helper. |
| `ab_access.o` / `abGetKlonoa` | 36 / 12 | Two FUNCs. Two HI16/LO16 pairs resolve section-backed `GameGbl` at 0x206450 plus 0x38C to 0x2067DC. |
| `ht_bcommon.o` / `htInitRand` | 68 / 12 | Two FUNCs. Four GPREL16 fields become 0xC794 for `ht_g_rand` at 0x20A804 and GP 0x20E070. |
| `hr_bgwk.o` / `hr_bg_onoff` | 888 / 8 | Three global and two local FUNCs, five exported objects. All 40 relocations verified, including local GP and LITERAL with input gp0 0x4000. Original .data, .sdata, .rodata and .lit4 bytes preserved. Its multiple retail bases still exclude it as a whole TU. |

The first three output boundaries were 3, the last 5. The extra zeros follow the
input contribution and come from alignment of the helper's empty .text. With the
prior toy script, orphan data in `hr_bgwk.o` crossed the fixed provider address.
Explicit data placement after code removed the backwards moves. The last three
objects still needed imports. Real synthetic data and function sections supplied
only these dependencies. Their addresses and return stubs test relocation, with no
claim about runtime semantics. Keeping .mdebug instead of discarding it preserved its
bytes and passed the same checks. Debugger interpretation remains untested.

**Coverage and limits.** For admission, link each original separately beside the same
tiny anchor with a script retaining ordinary code and data. BFD again rejected 188/188
at the recorded indices (96 contiguous, 92 interleaved). Gold got past that check.
Without an explicit GP two links failed solely on overflow. With GP set near small
data the mutually exclusive groups were as follows.

* 27 exited 0. All 27 had bad output partitions by default. The four-case local list
  fixed 19. Naming the remaining locals in a second list fixed the other eight.
  This screen alone checks no caller or complete relocation set.
* 156 exited 1 with pending imports, 72 also with overflows against undefined names.
  The separate helper experiments above resolve three such cases.
* Five exited 1 with `unsupported symbol section 0xff03` (MIPS SCOMMON) in
  `h_str.o`, `disp.o`, `interfac.o`, `init.o` and `title.o`. Four also lacked imports.
  A historical `.comm probe,4,4` assembled with `-G0` (COM) linked in both. With
  `-G8` (SCOMMON), BFD allocated four bytes and Gold failed even alone without a
  script. Explicit common allocation, sorting, static mode, mismatch suppression,
  debug stripping, ELF input and keeping locals did not help Gold.

**Inference.** Output scoping does not isolate malformed input names during resolution.
Two purely synthetic providers with distinct exports and the same late local failed
with `invalid STB_LOCAL symbol in external symbols` and a multiple definition, even
with explicit scope. Giving the second synthetic local a distinct name passed.
A caller demanding the local itself also failed. Repeated compiler markers therefore
pose a collision risk. No pair of checker objects was linked. Broader compatibility,
retail placement and the separate 3A raw-header contract remain open.

**Evidence.** Private `local/phase3b-research/gold.gWe9w1/` contains the reproduction
notes, `acceptance.tsv` (946 recorded commands), `audit-final.log` and `regression.log`.
The isolated rerun passed 140 tests without skips, verified 1,741/1,741 entries,
reproduced all 188 hashes and showed zero function changes. Existing 3A outputs passed
A/B and both independent comparisons. No new build input or matching credit follows.

### Why the modern assembler is no shortcut

**Measured.** Diagnostic reassembly of unchanged checker `.s` files with the exact 3A command
succeeded for 24/25 shortlisted C objects (`filter2.c` failed on an opcode). Nine retained the
historical text as a byte prefix. None combined that prefix with compatible alignment and an
extent fitting before the next start. Prefix equality alone ignores symbols and relocations.

| Diagnostic only | Observed consequence |
|---|---|
| `drawof` | 448 bytes again, but eight changed words. Each function's two `move` expansions at +0x14/+0x18 changed from `daddu` to `or`. Alignment 16 moves the input to 0x18DE90 behind eight bytes of fill even though the output starts at 0x18DE88. |
| `ab_access` and `ht_bcommon` | 36→48 and 68→80 bytes, alignment 8→16. Each now overruns the next mapped start by eight bytes. Undefined symbol sizes also changed to zero. Modern debug output includes `.stab`, `.rel.stab` and `.pdr` instead of old `.mdebug`. |
| Synthetic caller and providers, modern inputs | ld succeeded. `GameGbl` bound to 0x366450 and the two pairs encoded 0x3667DC. Removing that provider failed with undefined references. A 16-aligned `.sdata` placed `ht_g_rand` at 0x3FA810 despite output VMA 0x3FA804. Encoded displacement `0xC7A0` instead of `0xC794`. |
| Synthetic discard, actual 3A script | `LOAD spare.o` appeared, its 16-byte `.text` was discarded, and the entire toy ELF equalled the no-spare control by `cmp`. With modern `drawof` the load stayed identical while orphan debug records changed the raw file. This reproduces the false-positive mechanism separately from the old-object rejection. |

### Storage and relocation evidence

* **Measured.** All 188 have `.reginfo` and `.mdebug`. Historical `.reginfo` is 24 bytes,
  align 4, non-ALLOC in the three finalists. Signed word at +20 (`gp0`) is 0 in 96 objects,
  0x4000 in 92. Retail's non-ALLOC record ends in 0x003FE070, consistent with entry code and
  `_gp`. Modern 3A inputs instead have allocated `.reginfo` and `.MIPS.abiflags`, discarded by 3A.
* REL addends are in the words. Allocated targets had **7,484** R_MIPS_26 (field × 4 with
  the high nibble of (PC + 4)), **4,928** R_MIPS_32 (word), **2,974/2,997** HI16/LO16 (high shifted plus signed
  low), **2,918/931** GPREL16/LITERAL. Preserve relocation order and symbol identity across
  functions. Do not zip unequal HI/LO counts. For local GP references add `gp0` to the signed
  input field. In `hr_bgwk.o` at +0x148/+0x16C, `0xC000/0xC004` become offsets 0/4.
  Retail GP plus signed `0x8058/0x805C` gives 0x3F60C8 and 0x3F60CC. Both words are `0x40490FD8`.
* Nonempty section counts were 86 `.data`, 63 `.rodata`, 66 `.lit4`, 56 `.sdata`, 28 `.sbss`
  and 34 `.bss`. Twelve TUs also have 21 COMMON and 13 MIPS SCOMMON symbols. Even
  `disp.c` (two recorded EXACT, empty data sections) defines `disp_mask_flag` as SCOMMON,
  size/alignment 4, while the map puts it in stored `.sdata` at 0x3FAF2C. Exclude it.
* In a modern fixture, 9 reserved bytes occupied a 16-byte `.bss` input, then COMMON
  (size 48, align 16) landed at 0x3FC910. Explicit NOBITS `.sbss` kept `p_filesz` at 0x10,
  `p_memsz` at 0x2940. Shorthand `.sbss` produced a warning and PROGBITS, `p_filesz` 0x2210
  with the same memory size. Inspect types and diagnostics even after exit 0.
* **C++ gap.** None of 11 C++ objects emitted `.gcc_except_table`. Retail has 0x94 bytes
  at 0x3F5F80. `randmt.cc` has five recorded methods, eight undefined helpers, 8 bytes of
  `.sdata` and 16 of `.rodata`. `ab_mfifo.cc` emits `.bss` 0x8000 and `.sbss` 12 bytes.
  Require raw mangled names (e.g. `srand__6randMTUi`), linkage, constructors, weak/duplicate
  definitions, runtime providers and exception-table ownership before any C++ claim.
  A demangled map name loses signature information. Keep current flags and policies.

## Pilot candidate qualification

**Measured screen.** Joined every emitted function to `matched.tsv` by source, raw symbol,
address and size, requiring nonempty, all EXACT and no inline assembly. Of 188 TUs, 12 had
no functions. **90** met the function gate and had no `#APP`. **89** implied one aligned
`VA − st_value` fitting the last span. **87** were C. **25** of these had neither non-text
payload nor COMMON/SCOMMON. No TU match or progress is inferred.

**Ranking by inference, conditional on compatibility.** Prefer strong boundaries, meaningful
incoming witnesses and no data. Next minimize dependencies, ambiguous labels and padding,
then prefer a distinct relocation experiment. All six have unique global function names,
8-byte text alignment, no local functions, no owned data or literal pool and one base.
I/T counts internal zero bytes emitted / terminal bytes left to the split. Calls count
external direct J/JAL sites in retail, excluding indirect dispatch.

| Rank | Source under `src/` | Functions · base · emitted bytes · I/T | Calls | Risk and experimental value |
|---|---|---|---:|---|
| 1 | `nakano/drawof.c` | 4 · 0x18DE88 · 448 · 0/0 | 15 | Lowest layout risk. Four distinct callbacks, complete interval, no imports. |
| 2 | `abe/ab_access.c` | 2 · 0x100130 · 36 · 4/4 | 19 | Small HI/LO trial. Needs a proven retained data symbol and both padding decisions. |
| 3 | `hato/ht_bcommon.c` | 2 · 0x1227B0 · 68 · 0/4 | 139 | Strong caller evidence, GP-sensitive external zero and wider caller audit. |
| 4 | `hoshino/kit/kitoutlineprog.c` | 10 · 0x21E768 · 1,620 · 24/4 | 17 | No imports or relocations, six internal gaps, one entry without a direct caller. Good scale check. |
| 5 | `nakano/gimmick/gimsys.c` | 2 · 0x221428 · 116 · 4/4 | 19 | Two R_MIPS_26 calls. `getmem` has a source provider, `memset` only a retained target among these inputs. |
| 6 | `hoshino/kit/packet.c` | 1 · 0x21EDC0 · 148 · 0/4 | 0 | No imports or relocations, weak incoming evidence. More discriminating than an empty stub. |

### Three original objects

**Measured.** Each is `.text` AX with empty `.data/.bss` (align 1), `gp0 = 0` and the two
local markers described above. No unassigned allocatable data or alias required for an export. Non-ALLOC `.mdebug` sizes
in rank order are 0x5D7C, 0x595C and 0x5B18. Each full retail slice occurs once in retail
text. All incoming calls below are `jal` with R_MIPS_26 in 3A `text.o`. No outside direct
branch to an interior label or aligned pointer into these spans in the five stored ordinary
data sections was found. The scan cannot rule out constructed pointers or indirect callers.

| VA · file intervals in hex, exclusive ends | Global FUNC in object order, offset/size in hex · incoming counts | Placement evidence and remaining obligation |
|---|---|---|
| `[18DE88,18E048)` · `[8EE88,8F048)` | `DrawObjFunc` 0/70, `DrMirObjFunc` 70/70, `DrMirEffObjFunc` E0/70, `DrEffObjFunc` 150/70 · 8/1/1/5 | Between `nkPathBlock` and `nkInitEvRt`. Entire unrelocated section equals retail. No UND imports or relocations. Different callback offsets 4/8/12/16 distinguish the loops. Retire four entry labels and eight internal labels. Rebind retained callers to the four exports. |
| `[100130,100154)` · `[1130,1154)` | `abGetKlonoa` 0/C, `abGetMochifuku` 10/14 · 15/4 | After `dereg_frame`. Object owns zero at +C. Preserve `[100154,100158)` before `ObjDraw`. Only differing words are two HI/LO pairs at 0/8 and 10/14. Global UND `GameGbl` size 0x650, addend 0x38C, retail 0x3667DC. `game.o` defines it at `.data+0x10`. Require a section-backed retained label at 0x366450 while `game.c` remains out. |
| `[1227B0,1227F4)` · `[237B0,237F4)` | `htInitRand` 0/18, `htGetRand` 18/2C · 2/137 | After `htB2_EffSub`. Preserve four bytes before `HtDeb2PTblInit`. Only differences are GPREL16 at C/14/18/38, addend 0, global UND `ht_g_rand` size 4. GP − 0x386C = 0x3FA804. `ht_gblpara.o` defines it at `.sdata+0`, has no functions. The zero value alone cannot identify the provider. |

**Control that fails today.** All five `src/harada/hr_bgwk.c` functions are recorded EXACT.
The first three imply 0x102490. Global `hr_bg_workclip` at object +0x188 maps to 0x1027C0
(base 0x102638), local `hr_bg_workclipM` at +0x1D0 to 0x102618 (base 0x102448). Their order
is reversed. Reject the whole TU independently of ld. Also `hrbgbin` at `.data+0xD80`
has 24 zero bytes and no direct item in the checker's referenced-variable set. Equality to
map-named zeros at 0x332A90 cannot prove ownership.

**Historical correction.** The six-entry, two-base `objkazd.c` example predates
[16d10f7](https://github.com/SalustLab/klonoa2_decomp/commit/16d10f71059170f4907b787a91428cc025bb916f),
which added declarations and recorded `ObjIki`. Today **10/10** are recorded EXACT, one
base 0x1A5CA0, `ObjIki` 2,500 bytes in a 2,504-byte span. Still defer it. Eight locals,
two globals, 29 imports, 80 bytes of `.lit4` and a 24-byte table require more proof.
The six R_MIPS_32 `.text` addends (hex 10, 70, A38, C80, C88, CB8) resolve to the six retail
pointers at 0x375C28. No ledger or policy change follows.

## Stage 2 static ownership

**2026-12-18 · PASS for the proposed interval only.** On the working tree over
`ada41f5`, WSL Ubuntu-24.04, the [single JSON record](../tools/drawof.json) agrees
with the authenticated NTSC-U executable and the original checker object. JSON keeps
ordered ELF indices, half-open intervals and unknown targets explicit, with no new
dependency or ledger change. The [validator](../tools/kl2lib/ownership.py) reads the
record only after measuring its evidence. No build consumes it. Historical sections
below describe the original plan and its gates.

### Reading the record

* **Measured input.** `sections` gives index, name, ELF type, numeric flags, byte
  alignment, object file offset, size and proposed disposition. `symbols` gives index,
  raw name, binding, type, section index, value and size. Blank names are literal.
  Visibility is DEFAULT. The ELF32 little-endian MIPS ET_REL has nine sections.
  Only AX section 1 owns payload, file [0x38,0x1f8), section-relative `input`
  [0,0x1c0). Both writable sections have size zero, including memory-only .bss.
  No common storage, import, relocation, orphan or other allocated payload.
  Read gp0 from .reginfo. Debug, strings, symbol metadata and register records
  contribute no game bytes. The null symbol, section symbols and local zero-size
  compiler markers at +0 own no bytes and cannot supply a function. The two late
  locals remain at 6 and 7. No input was repaired.
* **Observed retail.** `va` and `file` locate the only occurrence of the whole input.
  Each body also occurs exactly once, independently searched. The retail .text
  header and PT_LOAD both give file = VA − 0xff000. `neighbors` lists corroborating
  map/ledger names and start/end VAs. `control` lists instruction VA, transfer kind,
  target VA and slot VA. Null means register-dependent. Direct branches are
  PC-relative within the same provider, without relocation or relocation addend.
* **Calls.** Each `incoming` row gives the retail site VA, decoded destination VA,
  proposed object symbol index, 3A relocation offset and in-place byte addend.
  Every row is a JAL with a single R_MIPS_26 against local SECTION symbol 4,
  .part.text (section 7 in 3A text.o). There is no relocation partner. Its
  address plus the field shifted left two equals the retail destination.
  The proposed provider is the corresponding section-backed global FUNC.
  Retail itself is stripped and contains no relocation records.
* **Expected only.** `expected_functions` lists symbol index and start/end VAs.
  The proposed compiled extent is exactly 448 bytes in .text. No explicit fill,
  gap, duplicated owner or tail. Preserve everything outside, including the mask,
  data, NOBITS and non-load records. `linked_extent` stays null. Historical
  authorship of the retail TU and retail binding cannot be recovered from this
  evidence. Static placement grants no participation, TU score or matching credit.

### Evidence for the partition

The checker path for `src/nakano/drawof.c` and its SHA-256 matched the preserved
originals list and fresh isolated compilations. The object SHA-256 is
`dbd98d8ab3f2730f6f1ff553731bc0b020d5596391594fce8b8beabced13e747`.
The SHA-256 of its .text and the retail slice is
`1910f095f3325a0d0329faa65a03456d03f1a661de310af25bbf0ab65cb90a84`.
Each unique retail start minus st_value independently yields 0x18de88,
aligned to eight bytes. All intervals below are half-open and hexadecimal.

| Index and name | Input | Retail VA | Retail file | Direct callers (sites) | Callback field |
|---|---|---|---|---:|---|
| 8 DrawObjFunc | 0–70 | 18de88–18def8 | 8ee88–8eef8 | 8 | +4 |
| 9 DrMirObjFunc | 70–e0 | 18def8–18df68 | 8eef8–8ef68 | 1 | +8 |
| 10 DrMirEffObjFunc | e0–150 | 18df68–18dfd8 | 8ef68–8efd8 | 1 | +c |
| 11 DrEffObjFunc | 150–1c0 | 18dfd8–18e048 | 8efd8–8f048 | 5 | +10 |

**Edges.** Three JAL sites (0x190708, 0x190828, 0x1a6cb4) target
`nkPathBlock` at 0x18de80. Its tail jump to 0x3289f8 and argument-setting
delay slot end at the first prologue. A JAL at 0x1678d0 targets `nkInitEvRt`
at 0x18e048, immediately after the last return slot at 0x18e044. Its own
return and slot finish at 0x18e0d0. The map, verified ledger, checker results
(8 and 136 bytes), 3A labels and decoded words agree. No alias or separate
entry in the four bodies appears in those sources.

**Inside.** All 112 words decode. Relative to each entry, +0x30 and +0x3c
branch to +0x4c, +0x44 calls through r3 loaded at +0x2c, +0x50 branches
back to +0x28 on the likely path and +0x68 returns through ra. The five
slots increment the index, do nothing twice, multiply on the taken path
and restore the stack. The other nop at +0x24 sits between multiply and
use. All three zero words per body are instructions inside the FUNC extent.
Four entries plus eight internal targets account for the twelve 3A labels.
The record has 20 transfers and their slots, including four indirect calls.
The different callback loads agree with the four OBJWORK fields. No outgoing
direct reference, external symbol resolution or GP dependency is required.

**Search limits.** Scan every R5900 word of retail .text except the known
16-byte mask for direct jumps and PC-relative branches. Independently check
all 29,067 J/JAL sites against 3A REL offsets, providers and addends. The
15 incoming sites have unchanged delay words, all at entry targets. No
outside branch reaches an interior label. No aligned little-endian 32-bit
word anywhere in the file points into the interval. The private second
pass also slid the window by single bytes. All 118 unaligned hits straddle
instructions, 117 starting inside an ld and one inside a blez followed by
a nop. These are byte coincidences by inference. A separate screen for LUI
followed within 16 instructions by same-register-base ADDI(U), DADDI(U),
ORI or memory operands found no candidate. These scans cannot exclude
longer or computed sequences, encoded or relative tables, dynamically
loaded pointers or indirect callers. Callback targets depend on runtime
data. Their call sites have owners and require no static provider.

### Validation and stop

Run from the repository root with existing 3A products. Use the original
checker path and digest from an independent trusted inventory. Verify the
checker report, tool pins and freshness separately. The CLI neither compiles
nor opens paths from the JSON record.

```sh
p=~/.cache/kl2/venv/bin/python
r=local/phase3b-research/stage2.Kqd4CX
read -r digest obj < <(grep '/src/nakano/drawof.o$' "$r/originals.sha256")
PYTHONPATH=tools "$p" -B -m kl2lib.ownership "$obj" "$digest"
"$p" -B -m pytest -p no:cacheprovider tools/tests/test_ownership.py
```

The [synthetic suite](../tools/tests/test_ownership.py) passed 68 tests.
Failures reproduced first, including a surplus relocation on a non-jump,
an explicit map size reaching into the next function and malformed 3A
sections. The real negative control `hr_bgwk.o` failed the shared base test
before section admission. Three functions imply 0x102490, hr_bg_workclip
0x102638 and hr_bg_workclipM 0x102448. No second record was made.

Private `local/phase3b-research/stage2.Kqd4CX/README.md` indexes both
measurements, independent scans, readelf reports and preservation checks.
The previous Gold audit and 946-row results were authenticated and reused.
No linker qualification was rerun. Before and after, existing 3A A/B and
independent comparisons passed. Tests rose from 140 to 208 with zero skips.
Verify passed 1,741/1,741. Progress stayed 1,741/8,290 and 330,752/2,285,324
span bytes. All 188 object hashes reproduced. Both check reports equal the
stage 1 JSON byte for byte, including 2,055 functions, 1,807 EXACT (66 inline),
235 DIFFER and 13 ERROR, exit 1 with empty stderr.

**Stop here.** Gold remains experimental for the four isolated stage 1 cases.
Local-name collisions and SCOMMON remain unresolved. Operational adoption,
stage 3, mixed placement and the pilot need explicit maintainer authorization.

## Stage 3 experimental mixed link

**2026-12-18 · Technical gate passed. Stop before stage 4.** The maintainer authorized
the qualified MIPS Gold correction for this command only. Two clean builds and
two direct invocations of `stage3` passed on the working tree over `ada41f5`.
Both used the intact [stage 2 object](#stage-2-static-ownership). Pilot admission,
causality, additional TUs and packaging the mixed output remain outside this gate.

**Original failure.** The [Ubuntu Gold](#gold-qualification-for-one-original-at-a-time)
returned 0 without diagnostics, and the contribution checks passed. The original
`stage3` returned 1 at `e_phnum=2, expected 1`. The fresh baseline reproduced
the earlier 4,129,820-byte raw file, including the extra all-zero PT_NULL at 0x54.
The [2006 proposal](https://sourceware.org/legacy-ml/binutils/2006-10/msg00174.html)
reserved space for a prelinker to add a LOAD without displacing read-only `.dynamic`.
The [2012 Gold discussion](https://ecos.sourceware.org/ml/binutils/2012-01/msg00268.html)
confirms that intent. The [2014 backend patch](https://ecos.sourceware.org/ml/binutils/2014-06/msg00045.html)
applies a broader condition. The reason for extending it to static output is unknown.

**Correction.** In the 2.42 orig archive, `gold/gold.cc:606–609` classifies the link
after reading its inputs. Without dynamic input or position-independent output,
even an implicit link is static. In `Target_mips::do_finalize_sections` the
[patch](../tools/gold-mips.patch) changes the automatic reservation guard to
`!relocatable && !parameters->doing_static_link()`. Layout and serialization stay
unchanged. A PHDRS script alone cannot cancel the backend reservation.
The guard applies to all static MIPS links. It preserves explicit script requests.

### Reproduce on the qualified checkout

Follow [Stage 3 Gold](toolchain.md#stage-3-gold) for the clean builds and approved
input requirements. Below, `work` holds those builds. This WSL Ubuntu-24.04 host
uses the existing private, read-only overlay because its standard paths lack the
pinned 3A tools. On a host with the pins installed, run the commands directly.
Keep the original checker cache visible for `stage3`. The isolated regression
mounts cover only checker runs. Use a new run directory every time.

```bash
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
r=local/phase3b-research
report="$r/stage3.cWKeEw/pre/check.json"
d=$(mktemp -d "$r/stage3.XXXXXX")
for build in a other; do
  KL2_TEST_GOLD="$work/$build/ld.gold" KL2_TEST_STOCK_GOLD="$PWD/$r/gold.gWe9w1/usr/bin/mips-linux-gnu-ld.gold" \
    unshare --mount --propagation private bash "$r/private.sh" \
    ~/.cache/kl2/venv/bin/python -m pytest -p no:cacheprovider -q tools/tests/gold_matrix.py
done
for build in a other; do
  unshare --mount --propagation private bash "$r/private.sh" \
    python3 tools/kl2build.py stage3 --gold "$work/$build/ld.gold" --check "$report" --out "$d/$build"
  readelf -WhlS "$d/$build/mixed/mixed.elf"
  cmp -i 52 -n $((0x2fd188-52)) "$d/$build/mixed/mixed.elf" game/SLUS_201.51
  cmp "$d/$build/control/SLUS_201.51" game/SLUS_201.51
done
for file in mixed.elf mixed.map edges.tsv; do
  cmp "$d/a/mixed/$file" "$d/other/mixed/$file"
done
```

**Isolation and identity.** [stage3](../tools/kl2build.py) alone imports
[mixed.py](../tools/kl2lib/mixed.py). Each invocation requires a new run directory.
It verifies the explicit linker path before creating outputs and reopens and
authenticates the executable immediately before invoking that descriptor through
`/proc/self/fd`. The post-link manifest check covers its path too.
It authenticates the unchanged record, the exact checker JSON and its
original object. The JSON and saved compiler output contain paths. The input
digest covers sources, headers, checker code and flags, ledger, map, compiler
tree and saved .i/.s. This intentionally binds the experiment to the reproduced
snapshot. A moved checkout or new inputs require fresh evidence. No recompilation
at the original path. The isolated checker runs reproduced all 188 object hashes.
The tool generates a fresh split and standard BFD control with the unchanged 3A
APIs, requires A and B, and repeats the stage 2 derivation against that text.o.
Omitting the command leaves the operational build independent of Gold.

**Placement.** One derived GAS file has two input sections. This keeps surviving
labels local across both cuts. The 12 removed labels are four entries and eight
branch destinations. The 15 retained JAL operands now name external functions.
Gold gets only retained.o, the original checker path and the fresh control's
data.o. Exact selectors, size and address assertions, one scripted RWE PT_LOAD
and the existing GP and alignments determine placement. The anonymous version
script scopes just the two compiler markers. Ten empty defaults appear in the
discard list. Generated ABI records, attributes, .reginfo and .mdebug are excluded.
The checker object's gp0 is zero. No fallback, monolithic input, new code fill,
mixed packaging or editing of a linked file.

| Map input in output .text | VA interval | Bytes (hex) |
|---|---|---:|
| retained.o(.pre) | [100000,18de88) | 8de88 |
| drawof.o(.text), index 1, align 8 | [18de88,18e048) | 1c0 |
| retained.o(.post) | [18e048,32df14) | 19fecc |

The intact object and .text SHA-256 values equal the two stage 2 hashes above.
The interval at file [8ee88,8f048) also equals retail. The two named locals are
at output indices 38259 and 38260, sh_info 38261. The four GLOBAL DEFAULT FUNC
definitions in section 1 are 112 bytes each. In input order 8–11 their output
indices are 38273, 38270, 38269 and 38272, at the four stage 2 addresses.
Every incoming R_MIPS_26 has a zero addend against the corresponding undefined
global in retained.o. Decoding the linked JALs gives those definitions with the
same 8/1/1/5 counts, six calls from the prefix and nine from the suffix.

| Preserved path | J | JAL | PC-relative branches |
|---|---:|---:|---:|
| Prefix to suffix | 229 | 4,063 | 0 |
| Suffix to prefix | 37 | 567 | 0 |

Both an assembly scan and independent instruction decoding found **zero**
cross-cut PC-relative branches here. A separate synthetic link checks R_MIPS_PC16
in both directions. All 29,067 R_MIPS_26 and 12,275 GPREL16 sites survived at
the same VAs, with no remaining REL or RELA in the executable. All 4,896
crossings, 15 calls and 20 internal transfers (12 branches, four jalr and four
returns) and slots were checked individually. Both neighbors, the mask at
0x3154a0, HI/LO values, all stored gaps and VU sections agree. The [stage 2
search limits](#evidence-for-the-partition) on computed pointers and indirect
destinations still apply.

### Raw comparison and stop

| Observed | Retail | 3A raw control | Gold raw |
|---|---|---|---|
| ELF32 LE MIPS ET_EXEC, flags, entry | 0x20924001, 0x100008 | same | same |
| Program headers | LOAD | LOAD | LOAD |
| LOAD offset / VA / filesz / memsz | 1000 / 100000 / 2fc188 / 565a44 | same | same |
| Stored SHA-1 | e7c47daca9d3adcfcdcf35939958e3257d110109 | same | same |
| Nonempty allocated sections | 10 | 10, raw .bss align 0x100 | identical to 3A raw |
| Section table offset / count / string index | 30ec14 / 63 / 62 | 3f02cc / 14 / 13 | 3f01c4 / 15 / 14 |
| File bytes | 3,208,684 | 4,130,044 | 4,129,820 |

**Direct raw gate.** The [original check_link](../tools/kl2lib/rebuild.py)
and [check_raw](../tools/kl2lib/mixed.py) pass without changes. The full range
[0x34,0x2fd188) equals retail, including leading padding. EHDR size and PHDR
offset are 0x34, PHDR size 0x20, SHDR size 0x28. VA and PA are 0x100000.
The sole LOAD is RWE, aligned to 0x1000. Across the entire mixed file the only
change from the unmodified Gold is byte 0x2c (2 to 1). The zeros at
[0x54,0x74) are now padding. The linker writes the final header directly.

**Other differences.** Compared with BFD, header bytes 0x20–21, 0x30 and 0x32
describe the different non-load tables. Gold adds a 28-byte version note,
omits BFD's FILE and ten SECTION symbols, removes 12 labels and gains two
markers and four functions. Strings, indices and table sizes change. Both raw
links reserve .sbss and .bss without payload. As in 3A, historical NOBITS
offsets, .bss alignment 0x8000, empty .vubss and non-load records belong to
retail serialization. All 50 non-load blocks including 47 overlays were preserved
in the fresh split and verified in the packaged control. No mixed final file exists.
Historical unpatched Gold raw SHA-256 was `1e4ebb1fe829a34fec84485c09e16bed90d620eea5393a2fafcd54f60a799814`.

**Tests before the Gold integration.** [85 synthetic cases](../tools/tests/test_mixed.py)
exercise cuts, providers, map and ELF disagreement, metadata, isolation, identities,
diagnostics and the extra descriptor. A private synthetic discard produced an
identical full ELF with and without the spare. The map check rejected it. Omitting
the synthetic required provider failed at link time. Full tests went from 208 to
293, zero skips. Verify 1,741/1,741, progress 1,741/8,290 and 330,752/2,285,324.
Both checker reports match stage 2 byte for byte, 188 compiled, 2,055 compared,
1,807 EXACT including 66 inline, 235 DIFFER, 13 ERROR. Existing products and caches
were preserved. Private `local/phase3b-research/stage3.DnuiU4/README.md` indexes
the two runs, exact commands, independent checks, matrices and hashes.

**Measurements with the corrected pin.** Both CLI runs exited 0. Each fresh
BFD control passed A and B. Independent GNU readelf, byte comparisons, struct
fields and a separate word decoder confirmed placement and transfers. Both
splits, controls, mixed products and crossing reports matched the authenticated
experimental repeats. The command logs differ only in the verified Gold path.

| Repeated file | SHA-256 |
|---|---|
| mixed.elf | `65c3120b02645eaef7e20188ebdde61de6932e592b138f12383cc91523f58a6c` |
| mixed.map | `44ffeaf971c4c33f8910b0b45fdd9a9f7a296c481e1d85303e7cfc1ba121e490` |
| edges.tsv | `2d25097c91272307b2a023935f737427b9721aab9479b6c14e4e83d31dbb5c5f` |

**Synthetic regression.** The three-way comparison ran 33 links, all with
exit 0 and empty diagnostics. The original Ubuntu and unmodified rebuilt Gold
produced byte-identical ELFs and maps in every row. The corrected results also
matched the experimental references. The [opt-in tests](../tools/tests/gold_matrix.py)
ran against both clean builds, 12 passes each including cache reuse and refusal
of the stock executable.

| Synthetic case | Ubuntu / rebuilt / corrected e_phnum | Observation |
|---|---|---|
| Static with PHDRS | 2 / 2 / 1 | One RWE LOAD |
| Explicit `-static` | 2 / 2 / 1 | Same as main |
| Script requests PT_NULL | 3 / 3 / 2 | One requested spare |
| No PHDRS | 3 / 3 / 2 | Both LOADs retained, first extent 0x94 to 0x74 |
| MIPS ABI metadata | 4 / 4 / 3 | REGINFO and ABIFLAGS preserved |
| `--gc-sections` | 2 / 2 / 1 | Text retained |
| `--relax` | 2 / 2 / 1 | Text retained |
| Relocatable | 0 / 0 / 0 | Identical ET_REL |
| Dynamic executable | 9 / 9 / 9 | Identical, including NEEDED and spare |
| Shared library | 8 / 8 / 8 | Identical, including SONAME and spare |
| PIE | 9 / 9 / 9 | Identical, including spare |

In the synthetic static cases a symbol records SIZEOF_HEADERS. It falls by
0x20. Only the implicit map changes, with the table extent falling from 0x60
to 0x40. Other static consumers may depend on the spare or on header size.
Coverage excludes general big-endian, N32/N64, SGI, NaCl, compressed modes,
unusual FILEHDR scripts and actual prelinker or runtime behavior.

**Evidence and boundary.** Private `local/phase3b-research/stage3.cWKeEw/README.md`
indexes the integrated runs and controls. The historical blocker remains in
`stage3.DnuiU4/` and the experimental qualification in `fix.Pm8drj/`.
Stage 3 establishes positive contribution and the direct raw contract only.
The pilot remained unaccepted at that gate.

## Stage 4 negative admission and causality

**2026-12-18 · Technical tests passed for the qualified snapshot. Stop before stage 5.**
The [test driver](../tools/tests/stage4.py) is separate from the build CLI. See
[the private run procedure](toolchain.md#stage-4-private-tests). The authenticated
stage 3 execution above supplies the positive raw reference and an independently
assembled BFD control. No pilot admission, new game product or matching credit.

### Normal admission

The test invokes the real `stage3` command five times in new directories. The first
reads the original checker cache. The next two see empty private cache mounts with
only the approved .i and .s restored from the clean replay, plus the candidate if
present. These three runs share the same 491 checker inputs. The object has its own pin.
The test makes the object tree read-only before each negative invocation.

| Input at the exact report path | Exit | Observed |
|---|---:|---|
| Original | 0 | BFD A/B, ownership, retained REL, map, provider and raw identity pass |
| Recompiled mutant | 1 | `drawof.o: SHA-256 mismatch` |
| Absent | 1 | `missing required provider` |

Both failures require the specific stderr line, empty stdout and an empty mixed
directory with no split, control, linker products or success manifest. The command
cannot choose another object. It now checks the provider's identity and contents
again, checks generated scripts and retained input, refuses existing outputs and
rechecks files through validation. An interruption at map validation used to leave
`after.sha256`. The command now publishes it by rename only after raw validation,
including the transfer report. A nonzero exit always invalidates the attempt.
File hashes and device, inode and time checks detect substitutions during the
measured windows. These checks assume a trusted local workspace and kernel.

**Two more CLI controls.** Keep the approved object and present the checker
report with one extra newline. Its JSON meaning is unchanged but its SHA-256
fails. Separately keep the approved report and present the mutant .i with
the clean .s. Only the .i row changes in the 491-input manifest. The manifest
pin fails. Both exit 1 before the BFD build with the exact failed path in
stderr. The driver records each validated artifact and checks the complete set
and file identities before publishing `complete.sha256`. Missing, replaced or
unexpected evidence fails the test even after successful byte comparisons.

**Link dependency.** Separately omit just the object argument with the provider
absent from the private namespace. Gold exits 1 and produces no ELF. The diagnostic
map shows .text shrinking from 0x22df14 to 0x22dd54 and .post starting at 0x18de88.
All four address assertions fail. Ten undefined call sites appear in stderr.
Gold 2.42 increments a per-symbol counter before testing `>= 5` in
`gold/errors.cc:183` and `gold/errors.h:123`. The diagnostics thus cover 4/1/1/4
sites. The unchanged retained object has all 8/1/1/5 references. The test checks
the exact diagnostic sequence, including size and address errors.

### Source to packed byte

The first `DrawObjFunc` loop increments `$s0` in the delay slot at 0x18debc.
The signed comparison at +0x4c controls the back edge at 0x18ded8. Changing only
the first `i < 128` to `i < 127` removes index 127. The clean compile reproduced
the entire 25,163-byte object, preprocessed source and assembly. The private
mutant changed that one immediate in the assembly and one byte in the object.
Absolute paths stayed fixed. Both objects have identical ELF32 LE MIPS ET_REL
headers, flags 0x20924001, nine section headers, .text alignment 8, twelve
symbols including both late locals, empty .data and .bss, zero relocations,
identical .reginfo, .mdebug, strings and padding.

| Observation | Offset | Control | Mutant |
|---|---|---|---|
| .text in drawof.o | +0x4c, object file 0x84 | 0x2a020080 | 0x2a02007f |
| Raw Gold, VA 0x18ded4 | file 0x8eed4 | `80 00 02 2a` | `7f 00 02 2a` |
| Private package | file 0x8eed4 | `80 00 02 2a` | `7f 00 02 2a` |

The test checks the entire object delta before invoking Gold. Only the test
replays the fixed Gold arguments with that measured candidate in a fresh
private mount. It copies the successful retained.o, data.o, mixed.ld and
local.ver and authenticates Gold again. Both maps and both `edges.tsv` files
equal the stage 3 hashes above, with the same paths. Input manifests identify
the distinct objects. The single 448-byte .text contribution, four GLOBAL
DEFAULT FUNCs, neighboring bytes, compiler locals, discarded inputs, fills,
15 calls, 4,896 crossings, 20 internal transfers and all delay slots agree.
Separate `readelf` and `struct` readers checked the maps, symbols, 29,067
R_MIPS_26 and 12,275 GPREL16 sites and all 529,879 plain retained words.

Both 4,129,820-byte raw files pass `rebuild.check_link` and have the same ten
nonempty allocated headers as BFD. The single byte above is the **entire**
raw delta, including non-load metadata in the comparison. The unmodified
`mixed.check_raw` rejects the mutant's stored bytes. The test uses the fresh
split and `rebuild.package`, checks every byte of [0x34,0x2fd188) against its
own raw file and compares the full 3,208,684-byte results with `rebuild.compare`.

| Product | A | B | File SHA-1 |
|---|---|---|---|
| BFD control | PASS | PASS | `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745` |
| Positive mixed | PASS | PASS | `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745` |
| Mutant mixed | FAIL | FAIL | `2e574e765fd68eff28d21d01980350ff70898264` |

Both raw and packaged identity diagnostics identify exactly one code byte at
0x8eed4. The mutant stored LOAD SHA-1 is `70c0b712f1672398f9a2f7a4f2ccd523ce97b288`.

| Mutant | SHA-256 |
|---|---|
| drawof.o | `805df6079adc20726f5110e69131819d09f0979263e684b83c3d14785c4e0f56` |
| Object .text | `be97241da224a2cd17ed016405553ec70fc7d9c7bc37c5cc56f1dd7a2de2520d` |
| Raw | `b72716c24f115c26fd85bfa4fb17a4f7349c17d5d8f53f136d866758a6065ccc` |
| Packaged | `14557d5f60e282f848e095eabb877cf641c5e5cc9449120196ad167c3cbcddb6` |

[Fast tests](../tools/tests/test_stage4.py) exercise stale reports and manifests,
provider replacement, interrupted validation, old or swapped products, assembly
substitution, false negative verdicts, layout and byte preservation. Existing
ownership and mixed fixtures cover aliases, duplicates, discarded contributors
and wrong placement. Private `local/phase3b-research/stage4.cFMpDb/README.md`
indexes commands, independent readers, failed attempts and preservation checks.
These results cover the named snapshot and direct references only. Historical
authorship, computed targets and runtime behavior remain open.

## Architecture alternatives and recommendation

**Inference.** All options below face the same original-object blocker. Costs are relative.
External precedents are historical observations from [Sly and rac1](research.md) and
[Xenosaga](research-xenosaga.md), with no external project code or tooling imported.

| Design | Participation proof / false-positive risk | 3A fit / reversal | Cost / diagnosis | Hundreds of TUs / C++ / upkeep / dependencies |
|---|---|---|---|---|
| Whole intervals cut by hand, C among assembly as in Sly/rac1 | Weak alone, stale assembly can survive a correct hash | Good if separate, undo each cut | Low initially, difficult to attribute gaps | Manual cuts drift, poor multi-section support, high upkeep, current tools |
| Explicit per-object/section ownership driving whole cuts | Strong with independent observed contributors and causality, low residual risk | Separate derived split, remove one record to return to control in a new run | Medium, localizes provider and extent errors | Sorted intervals scale, supports future C++ evidence, one schema, current Python and ld |
| Native linker script only, selectors, KEEP and ASSERT | Size and presence checks, weak on provenance, equal aliases and leftover bytes | Needs separate script and real cuts, easily reverted | Low to medium, good overlaps, poor silent discards | Handwritten rules drift, fragile C++ names and COMMON, existing ld |
| Full Xenosaga-style inventories, carve pipeline and multiple build/report paths | Strong if mandatory and cross-checked, derived-object and stale-report risks | Parallel control possible, more generated state to unwind | High, detailed diagnostics across many stages | Scales campaigns and complex data, C++ still needs ABI proof, high upkeep and new infrastructure |

**Choose the second design with the first's granularity and the third's mechanics.** A single
reviewed record suffices. Generate exact file/section selectors and address/size assertions,
retain the existing PHDR and output sections. No scheduler, general splitter, port framework,
object patcher or second reporting system. Revisit automation only after a second real case.

```mermaid
flowchart LR
    S[Authenticated 3A split] --> C[Unchanged 3A control]
    S --> R[Derived retained ranges]
    O[Checked original object] --> G{Compatibility and ownership}
    M[Reviewed record] --> G
    G -->|pass| R
    G -->|fail| X[Stop]
    R --> L[Explicit mixed link and map]
    G -->|pass original object| L
    L --> P[Contributions and raw load]
    P --> F[Package and verify full file]
    C --> V[Independent comparison]
    F --> V
```

For `drawof` derive a prefix and suffix from the trusted split, omitting exactly the four
bodies and their internal labels. Place prefix, original `.text` and suffix in the single
output `.text`. Replace incoming address-label references with the raw external names
in the derived assembly. Keep unrelated targets and GP bases intact. Check every edge
across both cuts, including branches between retained pieces that previously resolved
within one assembly section. Reject a new range overflow, unresolved interior label,
unexpected fill or changed instruction. Never link the original monolithic text alongside it.

## Code and data ownership model

**Pilot minimum.** One reviewed, versioned record outside `matched.tsv`. Identify revision,
target hash, TU path and expected object identity. For each contribution record input section
index/name, type, flags, alignment and half-open input offsets, output section, expected
half-open VA and file intervals (null file interval for NOBITS), generated extent, explicit
padding owner/value and evidence for both edges. Distinguish expected, measured input and
observed link extents. Keep symbol index, raw name, binding, type, offset, size, expected VA,
inbound/outbound site, relocation type, in-place addend, partner, provider and target.
Record supporting retail observations separately from map hints and unresolved assumptions.

Partition each output into **compiled**, **preserved** or **explicit fill** exactly once.
Track original authorship independently as evidenced or unknown. Unknown bytes remain
preserved. Unknown ownership inside a proposed contribution blocks it. Empty sections and
metadata get explicit dispositions. An alias consumes no bytes and must resolve to a real
section-backed definition. Only documented constants such as `_gp` may be absolute.

| Section | First pilot | Deferred admission evidence |
|---|---|---|
| `.text` | Only the full `drawof.o(.text)` interval above. Preserve all other assembly and the 16-byte mask at 0x3154A0. | Check every function, local target, delay slot, alignment gap and tail. Preserve any unowned tail. |
| `.data` | Preserve stored bytes. | Whole initialized block including unused items, table entries, pointer relocations and boundaries. |
| `.rodata` | Preserve. | Prove strings, jump tables, constants and alignment independently of equal values. |
| `.lit4` | Preserve ordered pool. | Show one contiguous block and all GP references, including duplicates. No pooling by value. |
| `.sdata` | Preserve storage and `base_sdata`. | Check stored zeros, GP reach, actual input alignment and non-duplicated providers. |
| `.sbss` | Preserve memory-only reservation. | Require NOBITS, GP offsets, zero-fill extent and separate treatment of SCOMMON. |
| `.bss` | Preserve 0x3FC900, raw alignment 0x100, serialized 0x8000. | Prove every local and COMMON allocation, alignment and memory end. No file payload. |
| `.gcc_except_table` | Preserve the whole retail section. | Require independent runtime references, ownership and order. Absence from a TU grants no ownership. |
| `.reginfo` | Read each input's gp0 before explicit metadata discard. Preserve retail non-load record. | Validate ABI and register metadata separately from a future synthesis policy. |

Keep `.vutext`, `.vudata`, empty `.vubss`, DVP overlays/tables, opaque blocks and non-load
serialization unchanged. No IOP or VU source integration. Defer multi-object scheduling,
unresolved 0x3FA830–0x3FA838 and `bios.c` data, shared literals and C++.

## Integrity guarantees and failure modes

**Positive participation requires all of the following in the same run.** First rebuild and validate the unchanged 3A control.

| Failure to exclude | Mandatory witness |
|---|---|
| Stale input, map, report or previous success | Fresh private run directory, ordered commands, exit codes and hashes of revision/dirty inputs, sources, headers, preprocessed TU, compiler components, flags, tools, maps, ledger, split, record, scripts, exact objects, map, raw and final products. Recheck before accepting. Missing, changed or interrupted evidence fails. |
| Discarded object or original assembly still present | Hash the exact checked input passed to ld. Check actual contributing map rows and discarded list against the approved cuts. Verify no original provider covers the cut. Independently read raw section-backed FUNC definitions and compare all four bodies. A `LOAD` line earns nothing. |
| Duplicate data, orphan sections, padding hiding gaps, misplaced NOBITS | Inventory every section and symbol including common, empty, unused and debug inputs. Allow only named metadata dispositions. Reconcile the complete file and memory partitions, bytes, flags, extent, alignment and explicit fills against raw headers and map. Reject unplanned storage anywhere. |
| Absolute substitute, wrong binding or relocation | Match input symbol indices, binding, provider section and raw output symbols. Decode relocated words against retail and intended definitions in both directions. Check all 15 calls, internal branches, embedded pointers and retained HI/LO values even without relocations. Reject unresolved identity even at an equal VA. |
| Final-only check or packaging masking errors | Validate raw layout, segment and all stored load bytes against authenticated retail. Require byte preservation from the program header through file 0x2FD188 exclusive during packaging. Then require whole-file equality, SHA-1 and independent checks. Failure at either level is terminal. |

**Negative 1 — admission.** Normal mode must refuse a changed candidate and, separately,
a missing required provider. Fail closed without a mixed success, cached result or assembly
retry. The observed synthetic undefined reference is diagnostic evidence only.

**Negative 2 — causality after linking.** In an isolated experiment change only the first
`DrawObjFunc` loop bound from 128 to 127 in a private source copy. **Hypothesis** based on
the observed `slti` at +0x4C, expect `0x2A020080 → 0x2A02007F` at VA 0x18DED4, file 0x8EED4.
First confirm the newly compiled object has the same layout and precisely that code delta.
If it differs elsewhere, stop and qualify another mutation. Use a test-only invocation of
the same linker and packager, same selectors, order and placement rules, with the mutant
in the same role. Keep normal admission strict. Require an actual raw link and packaged
product, identical contributions apart from the mutant identity, exactly the predicted
one-byte delta in the raw load and full mixed file, A/B failures and byte-identical control.
Account separately for raw non-load debug differences. A pre-link rejection proves no causality.

## Testing strategy

Original test plan. See the dated results above and the existing [tests](../tools/tests/) where indicated.

| Layer | Reuse | New evidence required |
|---|---|---|
| Public synthetic, no game | `test_compare.py` handcrafted objects, `test_binary.py`, `test_progress.py` | Small ELF fixtures for both symbol-order failures, valid locals, GP0/addends, malformed indices and REL pairs. Interval overlaps, orphans, unused data, COMMON, NOBITS, tail and fill faults. |
| Linker fixtures without retail | Existing pinned commands | Accepted contributor versus discard with identical output, duplicate input, wrong alias or provider, shifted section, bad GP and absent provider. Separate pinned-tool requirements from pure Python. |
| Private integration | `test_integration.py` real checker and wrong-field mutation, `test_rebuild.py` extraction, raw, metadata and packaging faults | Original-object hash through link, ownership audit, negative 1 and negative 2 in independent runs. Reject `hr_bgwk` even before ld. |
| Provenance and clean reproduction | 3A clean builds, split/output hash lists | Invalidate each artifact, header and report in turn. Interrupt after link. Build twice from fresh inputs, compare deterministic artifacts and record path-dependent debug differences separately. |
| Independent acceptance | `verify`, `progress`, `check --all --json`, `compare`, full pytest | Second reader checks map contributions, `readelf -WhlSsr`, raw and full `cmp` and SHA-1 on both paths. Compare individual statuses, addresses, differing words, asm, sizes, notes and stderr. No regressions, skips or integration credit. |

## Stage 5 independent audit

**2026-12-18. Rejected. No pilot admitted.** The review covered the NTSC-U
working tree over `ada41f5` and the original [stage 2 object](#stage-2-static-ownership).
The initial stock Gold run failed the single-header contract. The two qualified
Gold executables each emitted one `PT_LOAD` directly. The independent reader,
`readelf` and `cmp` confirmed the raw layout and bytes through file 0x2fd188
(exclusive). Two fresh BFD-only builds also passed with both Gold builds and
the checker object directory hidden.

Across both runs the original object supplied all 448 bytes at
[0x18de88, 0x18e048). All four 112-byte functions, 15 incoming calls, 4,896
cross-cut transfers, 20 transfers within the pilot and 41,342 retained
relocations agreed. The four normal refusals preceded linking. Omitting the
provider failed in Gold. A clean recompile matched the original object.
Changing the first loop bound changed only file byte 0x84 in the object
and 0x8eed4 in both raw and packed images. BFD and positive mixed packages
passed A/B. Both mutants failed A/B. These results cover static evidence only.

**Blocking finding.** The [five additional fault tests](toolchain.md#stage-5-evidence-failure)
demonstrated false success with missing or substituted evidence. A control
package failing both validation levels could appear in a verified success
manifest. This violates the stage 4 requirement to reject any missing witness.
Admission criteria 16 (implementation integrity) and 20 (concordant evidence)
failed. The other 18 passed for the specified reproductions. The measured
link and causal results stand. The success manifests cannot establish admission.

## Stage 3 evidence correction

**2026-12-18. Stage 3 passed on the working tree over `ada41f5`.** Stage 2
was the last unaffected gate at rejection. Reopening covered stage 3 only.
The audited tool selected surviving control files after validation and
opened the growing command log in append/create mode. Those choices let
lost evidence disappear or replacement bytes become the reference.
The [new checks](toolchain.md#reopened-stage-3-evidence) bind the expected
outputs to production and retain the transcript independently in memory.

| Single fault after A/B | Synthetic CLI before | Synthetic and direct CLI after |
|---|---|---|
| Remove BFD package | 0, published | 1, missing evidence |
| Replace BFD package | 0, published | 1, changed file |
| Remove BFD map | 0, published | 1, missing evidence |
| Remove GAS record | 0, published | 1, missing evidence |

Each corrected run stopped before `before.sha256` and `after.sha256`.
The real substitution used an authenticated copy of the earlier mutant.
Independent `diff` failed A and B at the sole changed byte, 0x8eed4.
SIGTERM immediately before publication left only the temporary success
manifest. Both interrupted and successful directories rejected reuse with
exit 2. The 26 new synthetic cases also cover promotion, redirection,
same-size changes, log edits and substitutions during final checks.

Both qualified Gold paths reproduced the earlier raw, map and edge hashes.
Separate readers confirmed all [raw and contribution measurements](#raw-comparison-and-stop),
including the 448 bytes, four functions, 15 calls, 4,896 crossings, 20
internal transfers and 41,342 relocations. Against the corresponding
audited direct run, 79 of 81 files matched. Only the two absolute-path
manifests changed. All corresponding digests matched. Across Gold paths
the command log also differs by linker path, changing its output digest.
A fresh 3A build with both Gold paths and the checker objects hidden passed.

These are checks in a trusted workspace. Process completion and the first
file observation are separate, as are the last checks and publication.
Transient or privileged interference remains possible. Standalone raw
validation still does not establish every non-load byte, including changes
to the version note or appended bytes. No such drift occurred here.

Private `local/phase3b-research/stage3.reopen.KMmMuHAH/README.md` indexes
the regression, independent comparisons, review, commands and raw logs.

## Stage 4 evidence correction

**2026-12-18. Verified on the NTSC-U working tree over `ada41f5`.** The
[stage 5 rejection](#stage-5-independent-audit) identified two consumer defects.
SPEC-1 let the surviving tree define the required set and trusted the transcript
digest without checking the two commands. SPEC-2 first inventoried archived
compiler files after both compilations. A substituted source could become the
reference while its mirror and object still described the original.

The [revised driver](toolchain.md#reopened-stage-4-evidence) checks the delivery
against independent build results, known inputs and the exact ordered manifests.
Stage 3 was unchanged. In each real trial it exited 0 with 81 files and verified
491/86/5-entry manifests **before** the intervention. For the first four cases
the observer updated the corresponding manifest to agree with the damaged
delivery, reproducing what the former consumer saw. Only the fifth case changed
a file after the clean compiler returned. The original TU, clean mirror and
checker object stayed intact.

| Single fault | Old exit / completion entries | New exit / failed check |
|---|---|---|
| Lost BFD package | 0 / 125 | 1 / required file |
| Causal package in its place | 0 / 126 | 1 / independent BFD identity |
| Lost BFD map | 0 / 125 | 1 / required file |
| Gold row alone | 0 / 126 | 1 / expected GAS then Gold |
| Archived clean source replaced by mutant | 0 / 126 | 1 / clean source identity |

None published `complete.sha256` after correction. A stale command digest
already failed on the old driver. Removing GAS and updating its digest
demonstrated the missing semantic check. The final synthetic suite for stage 4
gave 44 failures and 57 passes against the original driver, then 101 passes.
Review also exposed an unverified retained object tail, extra mirror inputs,
a truncated omission map and missing evidence reported as environment errors.
Additional real probes rejected a partial map and late losses of the control
map and clean .i with exit 1. SIGTERM at promotion left only the temporary
manifest. Both interrupted and complete roots refused reuse.

Both qualified Gold executables repeated the [raw results](#raw-comparison-and-stop)
and [causal measurements](#source-to-packed-byte). Each stage 4 run returned 0
and published 126 entries. The four admission refusals and direct omission
returned 1 for their original reasons. The causal link succeeded. Raw identity
and packaged A/B rejected the sole 0x80 to 0x7f delta at 0x8eed4, as required
for stage 4 to pass. Independent readers, readelf, cmp and SHA checks confirmed
the headers, ten allocated sections, symbol partition, 448-byte contribution,
15 calls, 4,896 crossings, 20 internal transfers and 41,342 relocation sites.
Two fresh BFD-only builds passed without access to Gold or checker objects.

All 2,055 checker rows matched individually. Full pytest passed 379 before and
434 after, plus 12 per Gold each time, zero skips. The private evidence index
is `local/phase3b-research/stage4.reopen.B3XZfvIc/README.md`.
These checks assume trusted tools, filesystem and process. There is no atomic
snapshot across processes. The [raw metadata limitation](#stage-3-evidence-correction)
and the bounds on indirect references remain. Stage 5 was not repeated.

## Stage 4 integration after STD-3

**2026-12-18, working tree over `5434598`.** The unchanged stage 4 driver
consumed a fresh stage 3 delivery from each qualified Gold build. Against
each corresponding post-STD-3 direct link, 79 of 81 files matched byte for
byte. Only the two absolute-path manifests differed. All 491, 86 and 5
ordered digests matched. Against each earlier corrected stage 4 run, 111 of
127 files matched. The remaining differences came from paths in logs and
manifests and the resulting completion digests.

Each clean build reproduced the 25,163-byte object. The four admission
checks and direct omission failed as expected. Changing the first bound
from 128 to 127 changed only byte 0x84 in the object and 0x8eed4 in the
raw and packaged images. The positive packages passed A and B. Each causal
package failed both. Both drivers exited 0 with 126 verified entries.
See [commands and controls](toolchain.md#stage-4-after-std-3).

The prior audit remains at 18/20. A new independent assessment of criteria
16 and 20 requires separate authorization. STD-4, SPEC-3 and SPEC-4 remain
outside this recheck. Phase 3A remains the operational build.

## Stage 5 after STD-3

**2026-12-18. PASS on the working tree over `5434598`.** The scope is the
original checker object for `src/nakano/drawof.c` and the two qualified Gold
executables. The review used the existing admission order from the two
private audits to apply the [integrity rules](#integrity-guarantees-and-failure-modes)
and [test strategy](#testing-strategy). See the [reproduction](toolchain.md#stage-5-after-std-3).
All twenty checks passed. No operational substitution, matching credit or
authorization for a further object follows.

| # | Check | Independent observation |
|---:|---|---|
| 1 | Input provenance | Both Gold inodes, pins, authenticated retail, checker JSON, original object and 491 inputs agreed. |
| 2 | Preservation | All 188 original objects and all 564 saved compiler files including those objects reproduced. |
| 3 | Independent Phase 3A twice | Both empty builds passed A/B with Gold and checker objects hidden. All 67 files matched. |
| 4 | Mixed twice | One direct link and one fresh private driver per Gold passed. |
| 5 | Determinism | Maps, reports and binaries agreed. Only recorded paths and dependent digests varied. |
| 6 | Exclusive provider | Exactly 448 bytes at [0x18de88, 0x18e048), with the old assembly removed. |
| 7 | Definitions | Four section-backed GLOBAL DEFAULT FUNCs of 112 bytes each. |
| 8 | Edges and relocations | 15 entry calls, 4,896 crossings, 20 internal transfers, slots, neighbors and 41,342 REL sites agreed. |
| 9 | Raw contract | One RWE LOAD, ten nonempty allocated sections and identical bytes from 0x34 to 0x2fd188 exclusive. |
| 10 | Link integrity | Exact input order, original provider and verified Gold. No fallback or raw repair. |
| 11 | Admission refusals | Changed or absent provider, stale JSON and stale .i each stopped before linking for the expected reason. |
| 12 | Dependency | Gold failed without the provider. The diagnostic map lost exactly 448 bytes. No ELF. |
| 13 | Causality | Changing the first bound from 128 to 127 changed only byte 0x84 in the object and 0x8eed4 in both images. |
| 14 | Packaging | Each package preserved the full required range of its own link. |
| 15 | A/B | BFD and positive packages passed both levels. Each mutant failed both. |
| 16 | Implementation integrity | The producer refused both ambiguous names with each Gold. Control, transcript and archive faults stopped publication. |
| 17 | Suites | Before and after, 448 passes plus 12 per Gold, zero skips. |
| 18 | Functions | All fields of 2,055 records agreed, including the comparison to the previous integration. |
| 19 | Metrics and prior state | Ledger 1,741/1,741, progress and previous cache and build contents unchanged. |
| 20 | Concordant evidence | Ordered 491/86/5 and 126 rows matched their intended files in each view, including the report path at row five. |

The earlier failures of 16 and 20 no longer reproduce. Late loss can still
report an environment error while withholding success. Standalone raw
validation can miss non-load changes that the full receipt rejects. Inputs
must remain stable across observations. The [static search limits](#evidence-for-the-partition)
remain in force. No runtime, broader linker or multi-object claim.

## Incremental milestones and acceptance criteria

**Historical stop after stage 4, superseded by the decision above.**
Stop before stage 5. A fresh independent audit of both paths, rejection
evidence, causality and regressions requires explicit authorization.
The previous stage 5 rejection stands. No object has been admitted.
No matching credit changed. Stage 6 remains unauthorized.
Preserve the checker, ledger and 3A control throughout. Cost is engineering complexity. Each row depends on the previous gate.

| Stage / cost | Objective, prerequisite and likely files | Invariant, test and acceptance | Stop and reverse |
|---|---|---|---|
| 0 · low | **Initial increment.** With current pins, add a read-only symbol/ABI diagnostic in a small `tools/kl2lib/` module and `tools/tests/`. | Synthetic good/bad symbol layouts first. Report hash, flags, `sh_info`, first nonlocal and offending indices. Reproduce the pinned rejection on all three without writing objects. | Stop on drift or disagreement. Remove diagnostic change independently. No mixed build or manifest. |
| 1 · high uncertainty | After maintainer decision, qualify an original-object reader path on isolated fixtures. Likely `tools/tests/`, `docs/toolchain.md`. | Require the very same checked object, correct section, exports, offsets, unchanged words and working caller. Exercise missing provider and local-label repro. | **BFD blocked. Ubuntu Gold qualified for four isolated links.** If this needs a policy or tool change, stop for explicit review. Keep only 3A operational. |
| 2 · medium | After compatibility, review one `drawof` record and validate it in `tools/kl2lib/` and `tools/tests/`. | Derive intervals, symbols and references independently. Reject multi-base, data, alias and padding faults. Accept only complete coverage. | Any unknown owner or edge blocks the cut. Withdraw the record. |
| 3 · medium | With an approved record, derive separate inputs and an opt-in link in `tools/kl2build.py` and `tools/kl2lib/`. | Keep 3A paths intact. Require contributor and raw ELF checks from the first link, synthetic discard and missing-object failures. No acceptance yet. | Stop on changed neighbors, warnings, old provider or layout drift. Disable mixed invocation, retain evidence. |
| 4 · medium | On a real link, complete the evidence and two independent negatives in `tools/kl2lib/` and `tools/tests/`. | Require the positive witnesses, rejection and post-link mutant delta above. Test stale reports and packaging faults. | Any missing witness fails the run. Quarantine outputs, resume from the last proven stage. |
| 5 · medium | Independently reproduce, review and record in `docs/status.md` and `docs/toolchain.md` only after proof. | Both paths twice, A/B, external map/image checks and per-function regression matrix. Accept one object only on agreement. | Withhold the claim on any difference. Return to control and reopen the failed stage. |
| 6 · high | After pilot acceptance, extend the record and `tools/tests/` to `ab_access`, GP references and then one data owner. | First prove retained imports, then exact stored and memory-only replacement. Test unreferenced zeros and repeated literals. | Defer any disputed section or C++ requirement. Remove only the new record and keep the proven pilot. |

## Stage 6

2026-12-18 · NTSC-U · private experiments over 5d76963. The initial checkout
matched the independently verified stage 5 archive. See
[reproduction](toolchain.md#stage-6) and the local matrices in
`local/phase3b-research/stage3.stage6.zJ8eOXP9/`.

### Preserved imports

Measure each input before cutting anything. The two C objects have 8-byte
text alignment, two global FUNCs at indices 8 and 10, and one global UND
at index 9. The two compiler markers at indices 6 and 7 still follow the
declared local boundary. Keep the marker-only version script. The two
links below each use just one original checker object and one GAS object.
The latter supplies both retained text pieces and every preserved block.
Splitting a stored block around a typed label changes no bytes. Check its
type, flags, storage, alignment, symbol table and output contribution.
The label must survive as the unique section-backed OBJECT. In an adverse
link an absolute symbol gave identical loaded bytes for each import. The
ownership check rejected both.

| Measured | ab_access | ht_bcommon |
|---|---|---|
| Compiled VA and file, half-open | [100130,100154) · [1130,1154) | [1227B0,1227F4) · [237B0,237F4) |
| Entries and calls | abGetKlonoa +0/12 bytes, 15 · abGetMochifuku +10/20 bytes, 4 | htInitRand +0/24 bytes, 2 · htGetRand +18/44 bytes, 137 |
| Padding | Object +C..+10 zero, retained 100154..100158 zero | No internal gap, retained 1227F4..1227F8 zero |
| Neighbor bounds | dereg_frame 100100..100130, ObjDraw 100158..100164 | htB2_EffSub 122778..1227B0, HtDeb2PTblInit 1227F8..122800 |
| Transfers including delay slots | 30 total, 9 crossings, 2 returns | 1,638 total, 1,495 crossings, 1 branch, 3 returns |
| Remaining assembly fields and plain words | 41,342 and 529,982 | 41,338 and 529,978 |
| Raw ELF bytes | 4,130,044 | 4,130,016 |

Addresses and offsets are hexadecimal. Only full relocated placements were
required to be unique. The first getter also occurs elsewhere. A destructor
pointer corroborates dereg_frame. ObjDraw ends with a tail jump and slot.
Both GP neighbors lack ledger entries. A return, slot and retained NOP precede
htInitRand. The next function is an eight-byte return stub. The branch to
1227C0 explains the early return at 1227B8 and both stores in return slots.
All three removed labels were internal to the cut or rebound at calls.

**HI16 and LO16.** GameFuncTbl's unique three-pointer sequence at 366440,
the original game.o OBJECT at .data+10, the next obj_id boundary and both
retail loads support GameGbl at 366450, size 650. The retained .data offset
is 34B50. No claim about the size of obj_id or admission of game.o follows.
Resolve REL in input order by symbol index. A signed LW low completes pending
LUI highs, including carry. Pairs +0/+8 and +10/+14 use addend 38C and
reach 3667DC, including the first return slot. The old synthetic base was
206450. The klonoa to kazd experiment changed only object byte 40 (8C to 90)
and image byte 1138 (DC to E0), also reflected in that slot.

**GPREL16.** The entry sequence at 100034, 100048 and 10005C builds
GP 3FE070. All four original fields +C/+14/+18/+38 name ht_g_rand with
zero addends. Global references exclude input gp0. Both the measured gp0
and the admitted value are zero. A local addend would include gp0. Check
signed 16-bit reach, aligned word extent, opcode and base register. Each
retail field C794 means -386C and reaches 3FA804. Each former Phase 3A
relocation referenced base_sdata+584. The synthetic 20E070/20A804 pair
has the same displacement. Those constants cannot identify retail storage.
The first causal mask 7FFE let GCC eliminate the low-bit computation and
failed before link. Mask 7FFD kept the layout. Only object byte 54 and
image byte 237CC changed FF to FD.

The aligned-word scan found no candidate code pointer. At file offset
209094, 001227C2 is SRL a0,s2,31 in __ieee754_log10 and an unaligned
target. Only that exact coincidence is allowed. The 24 unaligned getter
hits and a bounded search of 42,153 candidate HI/LO constructions provide
additional static checks. No general conclusion about dynamic targets,
runtime behavior or original source boundaries follows.

### First data owner

**Selection.** ht_gblpara.o contributes exactly one aligned, initialized
32-bit object and no functions. Among 188 symbol tables only ht_bcommon.o
imports ht_g_rand and only ht_gblpara.o defines it. The preceding GP trial
established four independent uses between words at 3FA800 and 3FA808 with
126 and 79 GP accesses respectively. Neither a stored zero nor a map label
would distinguish the 954 zero words in .sdata. No pointer or bounded
HI/LO construction into this word was found.

**Apparent conflict.** Anchoring h_cdvd.o at cD would put FileData on
3FA804. Its actual four local .sdata+0 references, with gp0 4000, decode
to 3FA830. Its 41 references to +4 and 13 to +8 reach 3FA808 and 3FA80C.
The current h_cdvd.o cannot supply that block at a single base. Keep it out
and leave the disputed 3FA830..3FA838 symbols unresolved.

**Measured link.** Keep all text. Redirect only the four GP accesses from
base_sdata+584 to ht_g_rand with addend zero. Inspect all 41,342 assembly
relocations and 529,991 other words. Keep both zero-size compiler markers
at 100000. The sole nonempty input is section 6, .sdata, PROGBITS,
flags 10000003, alignment 4, symbol 9 at +0, file [5900,5904).
The output .sdata at 3FA280 has alignment 128. Preserved prefix 584,
compiled [3FA804,3FA808) at file [2FB804,2FB808), preserved suffix 1980.
No fill. Removing the owner shortens .sdata by four bytes and breaks all
four references. Changing only the initializer to one changes only the
first byte of those intervals. The positive raw file has 4,130,040 bytes.

**Limits.** The input has no reservation to replace. The complete .sbss
and .bss remain NOBITS from retained.o, 1,788 and 2,527,556 bytes, with
the intervening gap and memory end 665A44 preserved. The unchanged .lit4
pool contains 204 repeated values. A separate synthetic replacement on
both Gold paths kept an eight-byte reservation with filesz 8 and memsz 48.
Gold even accepted a wrong PROGBITS input behind a NOBITS prefix with the
same load and output type. Checking the input type exposed the error.
This test grants no retail NOBITS ownership.

### Decision and remaining limits

The three single-object experiments passed 20/20 each, in order. Each real
omission failed without producing an ELF. Both paths produced the predicted
single-byte raw and packaged deltas and rejected every mutant on A and B.
The external ELF32 reader, independently assembled reference, GNU tools,
ordered receipts and unchanged checker results agree. The only absolute
address provider is the established GP constant. Existing references to
unclaimed bytes keep their original section bases.

This decision assumes stable private inputs. A late I/O loss can still be
classified as an environment failure. The standalone raw check covers the
load contract. Require the full receiver's independent whole-file digests
for admission, including non-load metadata. Keep the approved pilot
available separately. No combined link, operational build change, new
matching credit, emulator or hardware result follows.

**Review follow-up.** Require the exact preceding provider input row even
when the output and input sections share a name. Authenticate Gold before
inventorying its path. Reject a misaligned LW or an LW whose base has no
pending LUI. Reject a record with the padding owners swapped even when
the bytes agree. The final stale-report test also preserves file size and
JSON validity to exercise the digest check. The final suite passed 550
tests and two separate 12-test Gold matrices with no skips.

## Stage 7

**2026-12-18, NTSC-U, working tree over `dd3802c`. First revision rejected the pair.**
The [reproduction](toolchain.md#stage-7) uses the two original historical
objects in one invocation. The private evidence directory is
`local/phase3b-research/stage3.stage6.stage7.iWwWSFz4/`. The stage 6 prefix
lets its unchanged drivers run alongside the pair.

### Combining ownership

The single-provider path chooses either a code cut with a retained label or
a data cut with retained callers. Its checker receipt, script, expected map,
compiler-marker dictionary and causal test also describe one provider.
`tools/tests/stage7.py` keeps those paths and their replay pins intact.
It authenticates both checker rows, re-derives both records against the same
BFD control and joins the import to the definition. Each index is local to
its own object. The stage 6 retained owner describes the earlier experiment.
Only the stage 6 data record supplies storage in this one.

Remove [0x1227B0, 0x1227F4) and [0x3FA804, 0x3FA808) together. Keep the
terminal NOP and the empty data TU text selector at 0x100000. The two
function sizes are 24 and 44. The data TU has one four-byte PROGBITS
allocation at input offset 0x5900, aligned to four. The 128-aligned output
`.sdata` needs a 0x584 prefix and a 0x1980 suffix. The independent reader
checked both pieces, all other retained blocks, 1,788 and 2,527,556 bytes
of NOBITS, 41,338 REL sites, 529,978 other words and 2 + 137 calls.
`retained.o` has no `ht_g_rand` symbol. Its full hash matches a separate
cut and assembly. No other original checker object enters this link.

Among 188 original symbol tables the only import is symbol 9 in
`ht_bcommon.o`. The only definition is symbol 9, GLOBAL DEFAULT OBJECT in
section 6 of `ht_gblpara.o`. The startup sequence gives GP 0x3FE070.
The four REL entries at +0xC, +0x14, +0x18 and +0x38 have zero addends.
Retail has SW, SW, LW and SW with field 0xC794. Signed displacement
-0x386C reaches 0x3FA804 in each case. These are input and retail facts.
The first revision produced no linked ELF to verify final resolution.

### Reproduction and cause

Gold returned 1 without an ELF even with just the two original objects.
Each contains `gcc2_compiled.` and `__gnu_compiled_c` as zero-size local
symbols in section 1. The code object declares `sh_info` 6 with first
nonlocal 8. The data object declares 7 with first nonlocal 9. Both names
therefore enter external resolution twice. In the qualified Binutils 2.42
source, `gold/object.cc` reads the boundary from the header.
`Symbol_table::add_from_relobj` in `gold/symtab.cc` calls `add_from_object`
before `force_local`. An existing name/version pair goes to `resolve`.
`symbol_to_bits` in `gold/resolve.cc` diagnoses STB_LOCAL there. Output
scoping cannot give the input names separate identities.

Reversing the order, grouping and removing the version script reproduced
the collision. Discarding the empty text section removed the multiple
definition diagnostics but left all four binding errors. In the synthetic
two-by-two matrix, changing only the declared local boundaries reproduced
the failure exactly when both were understated. The other three cases kept
two copies of each local and produced the expected GP load. No historical
input was edited. This isolates the blocker in the qualified reader.

### Admission matrix

The stage 5 order applies. Each positive witness needs both providers in
one ELF. Each omission and intervention keeps the other provider fixed.
A blocked row lacks required evidence even where an earlier check passed.

| # | Requirement | Result | Private evidence |
|---:|---|---|---|
| 1 | Provenance of both inputs | PASS | `before/status`, `direct-reference.log`, two 491-row receipts per attempt. |
| 2 | Preservation | PASS | `final-originals.tsv` covers all 188 objects and 376 other compiler files. |
| 3 | Two independent Phase 3A builds | PASS | `bfd-before.log`, `bfd-after.log`, `final-retained.log`. A/B and 67 files agree. |
| 4 | Direct pair on both Gold paths | FAIL | `final-one/mixed/gold.log` and `final-two/mixed/gold.log`. Exit 1 on both. |
| 5 | Deterministic products | BLOCKED | `checked.tsv` and the repeated diagnostic maps agree. No positive ELF. |
| 6 | Exclusive contribution | BLOCKED | `retained.tsv` proves both cuts. A failed link map cannot prove participation. |
| 7 | Output definitions | BLOCKED | No final FUNCs, OBJECT or local partition to inspect. |
| 8 | Transfers, slots and four resolved GP fields | BLOCKED | `data-neighbors.tsv` and `retained.tsv` establish inputs only. |
| 9 | Complete raw contract | BLOCKED | No program headers, allocations or non-load metadata from a successful pair. |
| 10 | Link integrity | PASS | `mixed/commands.jsonl` records GAS then pinned Gold, retained input and both originals, no fallback. |
| 11 | Pre-link refusals | PASS | `probe-last1.log` and `probe-last2.log` cover each absent or changed object, each stale .i, stale JSON and a multiline name. |
| 12 | Separate real omissions | PASS | `controls-*/no-code` loses 0x44 bytes and both functions. `no-data` loses four bytes and fails at all four original sites. |
| 13 | Two causal deltas | BLOCKED | `predictions.md`, `last*/ht_*-causal`. Both compiler deltas verified. Both links failed. |
| 14 | Packaging preserves each link | BLOCKED | No eligible raw input. |
| 15 | A/B for positive and mutants | BLOCKED | Control passes cannot establish pair identity. |
| 16 | Implementation integrity | BLOCKED | Duplicate and ABS controls rejected. Missing final products prevent the output fault tests. |
| 17 | Suites | PASS | `pre`, `postfinal`, `final-synthetic-*.log`. 550 to 578, 12 + 4 per Gold at close, zero skips. |
| 18 | All function results | PASS | `final-functions.jsonl`. 2,055 identical records. |
| 19 | Ledger, metrics and prior state | PASS | `regression.log`, `before`, `after`. 1,741 entries and 330,752 span bytes unchanged. |
| 20 | Concordant complete evidence | BLOCKED | `audit-receipts.log` verifies 4,284 ordered input rows across four attempts. No post-link or completion receipt. |

The extra dependency check requires both the four-site agreement and
a unique section-backed target in the linked image. It remains blocked.
In `adverse-*/abs` a script supplied the same zeros and an absolute symbol
without the owner. Gold linked identical bytes from 0x34 to 0x2FD188
exclusive. The definition check rejected that result. No package followed.

The source interventions changed only object byte 0x54 (FF to FD) or
0x5900 (00 to 01). File offsets 0x237CC and 0x2FB804 respectively remain
predictions for the pair. The individual stage 6 runs verified them only
for their respective single-provider images.

**Decision.** Nine passed, one failed and ten blocked. Keep original-object
identity. A separately authorized reader qualification should preserve
distinct local symbols, reject genuine global duplicates and cover the
older interleaved-local and header controls. Requalify the individual
links and this pair before adding another input. Then consider `drawof.o`
first because it has no outgoing relocations. Follow separately with
`ab_access.o` to isolate its HI/LO pairs, retained GameGbl and padding.
No further integration or toolchain change was attempted.

### Stage 7 reader qualification

**2026-12-19, NTSC-U, working tree over `dd3802c`. Reader qualified.**
The maintainer authorized reopening the reader and, conditional on its
qualification, this pair. The original diagnosis and matrix above describe
the first revision. See [tool pins and replay](toolchain.md#stage-7-reader-and-pair-reproduction).
Private paths below use `local/phase3b-research/`. The first attempt's
`stage3.stage6.stage7.iWwWSFz4/evidence.jsonl` matched the supplied SHA-256
`681689811f10996546a61d0f67265dd733e53213f9afabc838b1f5735eb6ef51`
and its exact inventory of 3,670 entries before reuse.

`stage3.stage6.reader.wSsrGRig/` contains the initial state, reruns on both
older paths, failing tests, review controls and superseded trial builds' logs.
`stage3.stage6.reader.JPMIVSUc/` contains the qualified results below.
Minimal links (with and without local.ver, also reversed) and the full pair
failed on both earlier binaries. Four bad binding diagnostics and both
multiple definitions recurred. A fresh scan found the boundaries above and
96 contiguous undercounts plus 92 interleaved tables among 188 originals.

In Binutils 2.42, `gold/object.cc` uses sh_info to split the input buffer,
allocate local values and assign external slots. `gold/symtab.cc` indexes
the external tail by name before version-script localization.
`gold/resolve.cc` therefore sees a local on the external path. The first
occurrence alone can escape a collision yet yield a wrongly partitioned
output. `gold/reloc.cc` and the MIPS backend also use the numeric boundary
to select local values or external symbols. The later local and output
passes reread symbols. Changing resolution alone would leave inconsistent
slot ownership.

| Alternative | Assessment |
|---|---|
| Advance to the first nonlocal | Covers 96 tables. Fails on locals after globals in 92. |
| Version script or late resolver filter | Too late for identity. Cannot repair local-value slots and references. |
| Rewrite checker objects or replace markers | Violates original identity or scope and invalidates provenance. |
| Carry sparse identities through every generic pass | Possible in principle. Changes the relocation, local-value and output machinery for other targets. |
| One private input view before object setup | Chosen. Every later reader sees one consistent dense partition. Costs a file copy and index map for a short boundary. |

The second patch runs only for offset-zero little-endian MIPS ELF32 ET_REL.
It checks the declared prefix, null entry, strings, table structure, section
references and relocation indices. For a short boundary the reader rejects
overlapping ranges, unsupported symbol consumers and extended symbol indices.
It copies complete entries into a stable local/nonlocal partition, preserving
symbol zero. A bijection maps each old index to its private slot. Every
linked REL and RELA section, including debug sections, gets the corresponding
symbol index. Offsets, types, addends, section order, payload and file bytes
stay intact. The owned view survives cache eviction. Well-partitioned
tables use the existing representation. No marker or title-specific rule
enters the linker. The original program-header patch remains first.

The old executable failed 14 of 16 initial behavioral cases. Both correct
boundary controls passed. Review rejected a prototype that missed truncated
relocation fields and rejected an unnamed section with an empty string table.
The final suite checks different local values and sections, literal target
words in both directions, section symbols, weak selection, undefined symbols,
genuine duplicates, REL/RELA, debug and malformed inputs. Each new path
passed 40 reader, 12 ABI/layout and four boundary tests. Additional controls
passed 30 cases per path, including debug payload, omission and SCOMMON.
The old control ran 26 with its expected failures.

#### Individual qualification

`coverage.tsv` compares 752 rows by input and mode. The same GP script
and no version script give the following mutually exclusive results.
Both new builds agree. The old and new return codes agree in every mode.

| Outcome with GP | First revision | Reader |
|---|---:|---:|
| Correct output local partition | 0 | 27 |
| Linked with invalid partition | 27 | 0 |
| Imports only | 84 | 84 |
| Imports and overflow | 72 | 72 |
| Imports and SCOMMON | 1 | 1 |
| Imports, SCOMMON and overflow | 3 | 3 |
| SCOMMON and overflow | 1 | 1 |
| Other layout or unclassified failures | 0 | 0 |

The 27 successes cover 22 contiguous and five interleaved tables. With the
existing local.ver the old split was 19 correct and eight invalid. The
extended script gave 27 correct on the old tool, identical in full to
the new plain outputs. All comparable allocated bytes agree. Without
the GP layout, two additional inputs fail solely on overflow on both
revisions. The 161 failures with GP include 160 with unresolved imports
and five with SCOMMON, four of them overlapping. No general admission,
import fix or SCOMMON support follows from this comparison.

Each of the four previous admissions passed all 20 criteria individually on
both new paths. The old controls also passed separately. `meta.log` and
`verified-singles.log` compare the entire output, including all symbol rows,
edges, negative and causal results. No raw byte or symbol moved. The only
map change removed the two external marker rows. Version-specific pins keep
both controls reproducible. Command paths, linker and map digests and the
receipts that include them change accordingly. The ordered inventory stays
at 126 files for drawof and 124 for each other admission.

| Object | Unchanged raw SHA-256 | Reader map SHA-256 |
|---|---|---|
| drawof | `65c3120b02645eaef7e20188ebdde61de6932e592b138f12383cc91523f58a6c` | `f2ac6bc50dea13ac92217c4270e132246e1a501a671383914092d899b8825345` |
| ab_access | `ac4a65a7ac5893dc6cf87e0f051321bb41814e81f034162022d6212240bb6e99` | `08a5a84651703d948face831793990315af9f63aae3e0d63bf38fa4a9b0deea8` |
| ht_bcommon | `3bf8563f703c291efb54db06f9cd78a15b387b927320ca5176ac54726e6ac981` | `8b25a78d9c21962e3a5f1ebf25edf4feb21797291aef3caa5c798c194ef12d65` |
| ht_gblpara | `1d1b9eac58274a4eb259d8da27dd0456f70d4eb9c27419b5b178108c9f84e55c` | `5e57d8a3fb9363ffbe128a5985fbd0947c4ca9c7f800dbc359439f542ab69b8e` |

Qualification covers the tested standalone inputs and pinned environment.
Archive members, other classes or endianness, compressed debug relocations,
extended numbering, arbitrary index-bearing formats, hostile ELF files and
other toolchains remain outside the claim. Keep BFD operational.

### Stage 7 pair admission

The second decision concerns only the HT pair. The earlier two claims and
their cuts are unchanged. `stage7.py` checks both checker records, derives
ownership anew and verifies the direct raw result. `stage7_run.py` separately
rebuilds ordered membership and command expectations, checks 73 control
inputs against a relative digest, packages and validates the image, then
runs the adverse and causal trials. Source, header and compiler receipts
are rechecked against archived clean intermediates after private builds.
Only a full inventory can promote `complete.tmp` to `complete.sha256`.

| # | Gate | Result | Evidence in the qualified directory |
|---:|---|---|---|
| 1 | Provenance | PASS | Both 491-row receipts, authenticated report, two original object pins and independent record derivation. |
| 2 | Preservation | PASS | 188 original triples and the source and compiler sets agree. Private mounts only. |
| 3 | Phase 3A | PASS | Separate empty BFD builds before and after. A/B and all 67 files agree. |
| 4 | Direct link | PASS | `positive-*` and `admit-*` on both paths. Both originals follow retained.o. |
| 5 | Determinism | PASS | Four direct results and the independent `pair-ref` agree on raw, map, assembly, script and retained object. |
| 6 | Exclusive contribution | PASS | Only ht_bcommon owns 0x44 text bytes. Only ht_gblpara supplies four initialized bytes. No retained data symbol. |
| 7 | Definitions | PASS | Two FUNCs, one section-backed OBJECT, four distinct local markers. All 38,287 symbols checked. |
| 8 | Transfers and GP | PASS | 2 + 137 calls, 1,638 selected transfers and slots, four direct GP accesses. `retained-final.tsv` and `mixed/edges.tsv`. |
| 9 | Entire ELF | PASS | One RWE LOAD, ten allocations, NOBITS, padding, all 15 section headers, note, strings and symbol rows. `pair-audit.log`. |
| 10 | Link integrity | PASS | Authenticated descriptor, ordered argv, zero diagnostics, original paths. No fallback or output edit. |
| 11 | Admission refusals | PASS | Each missing, changed or stale provider rejected before link. Stale report and multiline path also rejected. |
| 12 | Actual omissions | PASS | No code loses 68 bytes and both FUNCs. No data loses four bytes and leaves all four sites unresolved. Other owner stays present. |
| 13 | Causality | PASS | Predictions predate the trials. Both private mutations change exactly one byte at each level. |
| 14 | Packaging | PASS | Full comparisons of the raw and packed positives and mutants. Only the predictable differences survive. |
| 15 | A/B | PASS | Positive passes both. Each mutant fails both in the expected section and at the expected offset. |
| 16 | Integrity controls | PASS | Duplicate providers, overlap and byte-identical ABS substitute refused. Edited ELF metadata, forged receipts and interrupted completion rejected. |
| 17 | Suites | PASS | 578 to 596 general tests. Both previous paths pass 12 + 4 each. Both new paths pass 12 + 4 + 40 each. Zero skips. |
| 18 | Function records | PASS | Full JSON byte equality and all 2,055 records with every field. `functions.jsonl`. |
| 19 | Earlier state | PASS | 1,741/1,741 ledger, 330,752 span bytes, unchanged inputs, caches and earlier evidence. |
| 20 | Complete evidence | PASS | 89 ordered pre-link rows, five post-link rows, 199 final files per path. Independent membership and digest checks. |

#### Direct dependency and integrity

The independent cut reproduced `retained.o` above. It retains 29,067 jump
and 12,271 GP relocations, 529,978 other words and the terminal NOP. The
four omitted GP instructions come from the code object. Symbol 9 there
imports the only definition, symbol 9 in section 6 of the data object.
Output symbol 38,280 is a four-byte GLOBAL OBJECT in section 8 at
0x3FA804. With GP 0x3FE070 the zero-addend fields at 0x1227BC, 0x1227C4,
0x1227C8 and 0x1227E8 become 0xC794. The decoded words are AF84C794,
AF82C794, 8F82C794 and AF82C794. The two call destinations are 0x1227B0
and 0x1227C8. No other retained instruction or data byte changed.

The ELF reader in the private verification uses the Python standard library
and no project parser. It checks every retained label and all globals.
Entries 38,268 and 38,269 are the code markers at 0x1227B0. Entries 38,270
and 38,271 are the data TU markers at its empty text base 0x100000. Each
pair is `gcc2_compiled.` then `__gnu_compiled_c`, local NOTYPE, size zero,
section 1. The local boundary is 38,272. No relocation section survives.
The Gold note, string tables, section table, 836 zero gap bytes, 256-byte
BSS alignment and 0x665A44 memory end agree with the independent reference.

| Product | SHA-256 |
|---|---|
| Raw, 4,130,048 bytes | `998397533123d54de89e7a5911b9b6845da506794f2245849a993953bbffe03c` |
| Map | `cae38cb0e2dd589c4ecd92cc55de2936b383e90c32b59052162966e425b249fa` |
| Edges | `d6840eebec49b0d2e862b7e9b7a7a886556465e2e9060a66c49d73d843ca69bb` |
| Package, 3,208,684 bytes | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |
| First complete receipt | `57a7e19dad11231f86ff9ccc6e4cbf3c4c5618ac3181dbb98b5369e1308f1845` |
| Second complete receipt | `7753af26b5f4db5b51062faa0daef2f8a122eff3cd676b010ff8e1e5f4684069` |

The receipts include absolute paths. Both positives reproduce every retail
byte, SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. Each trial uses
a fresh view with the other original supplier fixed. `qualification` and
each `predictions.json` record the expected changes before compilation.

| Private change | Object | Raw and packed | Packed SHA-1 |
|---|---|---|---|
| Mask 0x7FFF to 0x7FFD | 0x54 FF to FD | 0x237CC FF to FD | `63c27fae15cbd3701c20cef63c5d31b3ea451104` |
| Initializer 0 to 1 | 0x5900 00 to 01 | 0x2FB804 00 to 01 | `06b631526b8d95e56b61a228edd2fcd99a27dc17` |

Each ABS control reproduces bytes [0x34, 0x2FD188) yet fails the ownership
test. No rejected control is packaged. `fault-pair-final-*.log` covers
truncation, reordering, extra rows, changed paths, forged output receipts,
header, note, local value, strings, sh_info, trailing data, late loss,
modification, replacement, extra files and interruption. No such trial
produces a completion receipt. Verify the external inventory before reuse.
These checks assume a trusted host and private workspace throughout the run.

**Decision.** The pair passes 20/20 and the cross-object dependency check.
No further integration is authorized. For a later, separately approved
extension, add drawof first to isolate its caller changes without outgoing
relocations. Reprove all existing contributions and omissions. Consider
ab_access separately afterward to isolate both HI/LO pairs, retained
GameGbl and padding. Neither extension was attempted.

## Stage 8

2026-12-27 · NTSC-U · `a52260e65d8cb180a568749723a76f409bce5a40`.
**Stopped before the HT link.** The [stage 7 result](#stage-7-pair-admission)
applies to the original two-function object. The current checker emits
one indivisible `.text` for 110 functions in `ht_bcommon.o`. The other
three objects differ from their historical samples only in `.mdebug`.
The operational build still uses BFD.

### Revalidation

Two clean Phase 3A runs reproduced all 67 files and passed A and B.
The package has 3,208,684 bytes and SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.
The existing split was left in place after `extract` refused to replace
`text.s`. Both builds used fresh private mounts. An independent ELF32
reader compared the previous `text.o` (`4ca14678…`) and the new one
(`368f805d…`). The map adds 350 local address labels. The `.part.text`
bytes and 41,342 ordered REL tuples agree after resolving indices to names.
Both cached reader builds authenticated as `ef820544…` and passed the
12 ABI, four boundary and 40 reader tests each.

`kl2.py verify` proved all 6,255 entries and `progress` reported
1,600,088 of 2,285,324 mapped bytes (70.02%). Before and after,
`check --all --json` yielded identical reports, SHA-256
`c54162f07b667020375ca4ab608d4d4d8dd43c29097bc9071e10ae93ddea82e1`.
All 1,326 compiler intermediates agreed across the two private caches.
`check --all` reported 6,285 EXACT (30 flagged), 143 DIFFER, five ERROR
and no link conflicts. `python -m pytest tools/tests -rs` passed 753
tests with zero skips.

The original stage 7 driver refused the current checker report before
linking. Its size changed from 784,521 to 1,773,621 bytes. The stage 8
preflight separately pins this report, the BFD input, all four checker
objects and the corresponding checker input receipts. It compares each
object with a private sample authenticated by the historical record,
then repeats the whole-object derivation against retail, ledger and map.
The historical records, checks and linker pins are unchanged.

| Object | SHA-256 prefix, historical → current | Measured change |
|---|---|---|
| `ht_bcommon` | `425a4a52` → `b96a17ad` | Payload. 68 → 28,180 text bytes, 4 → 509 text REL, 11 → 206 symbols. |
| `ht_gblpara` | `1ecc7f78` → `61254bad` | 4,087 debug bytes. The four-byte word at 0x3FA804 and four GP sites agree. |
| `drawof` | `dbd98d8a` → `d86a1e8b` | 4,088 debug bytes. 448 text bytes, 15 incoming calls, no outgoing REL. |
| `ab_access` | `c419baa2` → `af3f0806` | 4,088 debug bytes. 36 text bytes, 19 calls, two HI/LO pairs to GameGbl at 0x366450 plus 0x38C. |

For the three debug-only changes, every byte outside the original
`.mdebug` extent agrees. Only `object_sha256` and `phase3a_sha256` changed
in the derived records. The four internal zero bytes in `ab_access` remain
compiled and its four terminal zero bytes remain outside the input.

`git log dd3802c..a52260e -- src/hato/ht_bcommon.c` identifies `e6de429`
and `3ce40fc`. The first 68 bytes still agree and the four GPREL16 fields
at +0xC, +0x14, +0x18 and +0x38 still name `ht_g_rand` with zero addends.
Its import index moved from 9 to 11. The object now has 86 imports, gp0
0x4000, 96 bytes of `.rodata` with 24 REL entries and 128 bytes of `.lit4`.

All 110 functions are individually EXACT and recorded. Subtracting
`st_value` from each retail address requires seven text bases. At the
old base 0x1227B0, `htDrawEff3DSpriteTex3` at +0x608 would occupy
0x122DB8 instead of 0x122F80. Retail starts `htDrawNowScr2Eff` there.
The input word 0x03E00008 differs from retail 0x27BDFFD0 with no REL
at that offset. A new digest cannot repair this placement.

| Gate | Stage 8.1 with drawof | Stage 8.2 with ab_access |
|---|---|---|
| Required current HT pair | Blocked on seven bases | Blocked before stage 8.1 |
| Exclusive cuts, omissions, causal changes, repeated links, ELF and package | Not run | Not run |

No mixed product or receipt was generated. The old object served only
as comparison evidence. In separate private views the preflight rejected
a missing provider, another original in its place and a stale preprocessor
input. The independent audit used Python's standard library and `readelf`.

### Linkability census

Two sweeps of ten subsystem partitions each tested all 442 checker objects
with the authenticated reader, `tiny.o` and the existing GP script. No
version script or extra definitions were supplied. The two `objects.json`
reports agree byte for byte, SHA-256
`384e49b814d63480466a2c2533220f541fa75aa67e2fd89d06d0bfe3add14339`.

| Exclusive standalone outcome | C | C++ | Total |
|---|---:|---:|---:|
| Linked with valid symbol partition and markers, no residual REL or RELA | 16 | 3 | 19 |
| Imports only | 152 | 38 | 190 |
| Imports and GP overflow | 149 | 76 | 225 |
| SCOMMON and imports | 0 | 1 | 1 |
| SCOMMON, imports and GP overflow | 6 | 1 | 7 |
| Total | 323 | 119 | 442 |

All 423 failures produced no ELF. All 4,110 overflows involved undefined
symbols (4,058) or SCOMMON (52). Of the 423 inputs with unresolved
references, 50 used only direct J/JAL, two used function addresses
without data imports, 27 used only data and 344 used both functions and data.

Of 388 nonempty TUs with every function recorded EXACT without inline asm,
147 require several bases, including 52 with inverted order. The remaining
241 (221 C, 20 C++) have one aligned base and disjoint text ranges. Only
12 of these linked standalone. Removing two eligible pilots and three
SCOMMON inputs leaves 236 for review. No reserved path qualified.

| Review tier | TUs | Functions | Function bytes | .text bytes | Linked |
|---|---:|---:|---:|---:|---:|
| C text without relocations | 6 | 16 | 1,788 | 1,812 | 6 |
| C text with local or retained references | 36 | 170 | 29,024 | 29,308 | 1 |
| C with its own data | 175 | 1,957 | 538,596 | 542,316 | 2 |
| C++ | 19 | 157 | 47,468 | 47,760 | 2 |

The first 100 rows cover 578 functions and 120,672 emitted bytes.
The ranking confers no ownership. The first row, `kitoutlineprog.c`,
matches a unique 1,620-byte text block at 0x21E768. Seventeen external
JALs reach nine of its ten entries. Its 24 internal padding bytes and
four trailing retail bytes are separate ranges.

### Stage 8 reproduction

On the qualified WSL host, use the [pinned tools](toolchain.md#stage-7-reader-and-pair-reproduction)
and private cache mounts. The paths under `local/phase3b-research/` below
are private. `stage8/env` binds the saved checker cache to its original
absolute paths. The preflight emits the three derived records and the
full rejection, then exits 1. No linker runs in this check.

```bash
export PATH="$HOME/.cache/kl2/venv/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
d=$PWD/local/phase3b-research
s=$d/stage8
g=/root/kl2-reader.9HYIvcdT/final/one
python3 tools/kl2build.py prepare-gold --reader --out "$g"
unshare --mount --propagation private bash "$d/private.sh" bash "$s/env" \
    python3 tools/tests/stage8.py --check "$s/check.json" --samples "$d/samples" \
    --phase "$s/phase3a/build/text.o"
python3 "$d/stage8-audit/audit.py"
python3 "$s/crosscheck.py"
(cd "$d/stage8-census" && sha256sum --strict -c inventory.sha256)
```

`stage8-census/README.md` gives the two-run commands. `objects.json` holds
every command, diagnostic and ELF result. `imports.tsv` lists the relocation
sites. `ranking.tsv`, `top50.tsv` and `top100.tsv` include the next checks.
`stage8-audit/functions.tsv` lists each HT offset, retail VA and required base.

## Stage 9A

2026-12-27 · NTSC-U · working tree over `698033e`, the GitHub integration
tree for PR #99 (same tree as `1ad7df2`). Both waves passed on the
[qualified reader](toolchain.md#stage-7-reader-and-pair-reproduction).
Neither link includes `ht_bcommon.o`. Its [stage 8](#stage-8) placement
conflict remains. Phase 3A still uses BFD independently.

### Batch ownership

[The private driver](../tools/tests/stage9a.py) pins the Stage 8 checker JSON,
intermediate index, common source and compiler inputs, census ranking and
fresh BFD `text.o`. [Batch derivation](../tools/kl2lib/batch.py) joins the
checker, ELF functions, ledger and map, including local functions. It checks
the complete objects against retail and orders the intervals by VA.
The only non-text owner is the [stage 6 word](#first-data-owner)
`ht_g_rand` at 0x3FA804. Its four GP accesses are in retained code.

Each link uses one GAS object and the original checker objects. Retained
sections cover the exact complement of the cuts, including terminal
alignment. The script names every contributor, checks sizes and global
addresses and fixes GP at 0x3FE070. [Validation](../tools/kl2lib/batch_validate.py)
checks the retained instructions and RELs, storage, map rows, ELF tables
and symbol identities. There is no version script or absolute import.
Only `_gp` is absolute. Both clean runs of each wave had empty GAS and
Gold diagnostic files.

9A.1 selected `drawof`, `ab_access`, `ht_gblpara`, all six Tier 1 inputs
(`kitoutlineprog`, `h_debug`, `okdcsr`, `packet`, `test` and `t_vu0work`),
`hlzdeco` and `gimsys`. After the pilot passed, 9A.2 took ranks 1–42
and the same three earlier providers. All 45 entered one link.

| Measurement per link | 9A.1 | 9A.2 |
|---|---:|---:|
| Original TUs / excluded | 11 / 0 | 45 / 0 |
| Functions / local functions | 33 / 8 | 192 / 43 |
| Function bytes / internal alignment | 5,328 / 40 | 31,292 / 312 |
| Compiled `.text` / `.sdata` bytes | 5,368 / 4 | 31,604 / 4 |
| Terminal bytes left in retained code | 24 | 92 |
| Input ranges including empty seed `.text` | 33 | 93 |
| Retained J/JAL redirects / GP redirects | 76 / 4 | 250 / 4 |
| Direct transfers between selected TUs | 0 | 2 |
| Original RELs, local / external R_MIPS_26 | 24 / 2 | 153 / 205 |
| Original HI16 / LO16 / GPREL16 | 2 / 2 / 0 | 114 / 107 / 151 |
| Retained RELs / other retained words | 41,316 / 528,675 | 40,833 / 522,599 |
| Retained definitions for imports | 3 | 130 |
| Compiler markers / output `sh_info` | 22 / 38,525 | 90 / 38,103 |
| Output symbols / raw bytes | 38,566 / 4,137,248 | 38,395 / 4,133,376 |
| Real omissions rejected / attempted | 11 / 11 | 45 / 45 |
| Predicted one-byte changes confirmed / attempted | 6 / 6 | 7 / 7 |

In 9A.2, `hr_nak` calls `DrawObjFunc` and `DrEffObjFunc` in `drawof` at
sites 0x10DCB4 and 0x10DCE8. The remaining 130 names have one retained
definition each in `.text` (100), `.sdata` (16), `.data` (13) or `.sbss` (1).
`ppsys`, `cmndat` and `gamdat` have zero-size labels because the consumer
and map extents disagree or the map gives no size. Their addresses and
the referenced fields were verified. The scan of stored non-code load
sections found 32 aligned pointers to local entries in `clr_event` and
four to a global entry in `td_edjob`. This establishes static targets only.

An independent Python standard-library reader and `readelf -WhlSsrn`
checked both attempts per wave. The reader reconstructed the manifests,
map contributions, relocation results, 77,098 transfers and slots, four
GP accesses and ordered receipts. Each ELF has one RWE PT_LOAD, ten
allocated sections, no residual REL/RELA and unchanged NOBITS extents
(1,788 and 2,527,556 bytes). All four packages match every byte of
`game/SLUS_201.51`, 3,208,684 bytes, SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

### Determinism and interventions

| Product | 9A.1 A and B SHA-256 | 9A.2 A and B SHA-256 |
|---|---|---|
| `manifest.json` | `4dd524d4ad14c4f78cbb428156250704e0aefcba793e56f7c1b13109c3705b86` | `de6cdc66bf483f4b5a5d6101d350ed9560dd36a190383a6039fcb3fc0c06dbd2` |
| `mixed.elf` | `cedcae305e1d6be51f59515d3a36a78948934e2184ec19e7c8597ce76b19dd91` | `0ddea1bf8d895c13d757f25b90945c6871dfa4ac39dc272ac4f4c16b1ca55ce5` |
| `mixed.map` | `016eb9c08c0cb51c53ba5ee04b0d2f119438dfe082e09ab84a6d822207294ebc` | `0cb8d8aa7c7d801281a3513a24458d691f44e1f1b07295c7c3fee38492f5cacc` |
| `edges.tsv` | `8b92785ab2ddf18d97a339cf34b3b9c03a762c1959afd037c40e42166eaf2305` | `2ea9acf0bbc587a9fb925ea296011b038733610cc98e89ed4d66dcbb2763ca67` |
| `SLUS_201.51` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

Each omission removed one input from the Gold command with all selectors
and assertions intact. None produced an ELF or package. Each private
source intervention first reproduced the unmodified checker triple,
then recompiled a copy in isolation. Exactly one byte changed in that
object, one in the entire raw ELF and one at the same offset in the
package. The map stayed identical. Each mutant failed both retail checks.

| Provider and profile | Raw and packed offset | Old → new, hex |
|---|---|---|
| `drawof`, no REL, direct callers | 0x8EED4 | 80 → 7F |
| `packet`, no direct caller | 0x11FE44 | 00 → 01 |
| `ab_access`, HI16/LO16 to retained `GameGbl` | 0x1138 | DC → E0 |
| `ht_gblpara`, owned `.sdata` | 0x2FB804 | 00 → 01 |
| `hlzdeco`, local call delay slot | 0x99A4C | 10 → 0F |
| `gimsys`, external call delay slot | 0x12244C | 80 → 7F |
| `st10gim`, retained GPREL16 symbol index (9A.2 only) | 0x1275B0 | C8 → C4 |

### Stage 9A reproduction

Use the Stage 8 paths on the qualified WSL Ubuntu 24.04 host. The private
`qualification/README.md` gives the source changes and isolated compiler
commands. Its launcher remounts the saved cache read-only. `wave.sh` runs
`python3 tools/tests/stage9a.py --wave N --check REPORT --gold READER --out DIR`
twice in fresh directories and runs the omission and causality controls.
The measured suffix was `-final`. Use a new suffix for every replay.

```bash
set -eu
d=$PWD/local/phase3b-research
z=$d/stage9a
q=$z/qualification
export KL2_TEST_GOLD=/root/kl2-reader.9HYIvcdT/final/one/ld.gold
bash "$q/launch.sh" python3 -m pytest -q tools/tests/test_batch*.py tools/tests/stage9a_gold.py
suffix=-repeat$(date +%s)
for n in 1 2; do
    tag=9a$n$suffix
    bash "$q/wave.sh" "$n" "$suffix"
    bash "$q/launch.sh" python3 -I "$z/audit/audit.py" "$tag" "$z/audit/$tag-all"
    (cd "$z/audit/$tag-all" && sha256sum --strict --quiet -c inventory.sha256)
done
unshare --mount --propagation private bash "$d/private.sh" bash "$z/regression.sh" "check$suffix"
```

Read `9a{1,2}-final/{a,b}/manifest.json` and `before.sha256` alongside
`mixed/commands.jsonl` and `after.sha256`. The control results are in
`9a{1,2}-final/controls/results.json` and the independent ELF tables and
counts in `audit/9a{1,2}-final-all/`. The initial pilot recorded the base
instead of the effective HI16 target in its manifest. The final runs
include the paired low addend and compare the input snapshot with the
authenticated pins. All earlier private trials are separate.

`regression.sh` ran `verify` (6,255 of 6,255), `check --all` (442 of 442
compiled, 6,285 EXACT including 30 flagged, 143 DIFFER, five ERROR and
zero link conflicts), `compare` (zero changes) and the full suite (813
passed, zero skipped). The pre- and post-run JSON matched the Stage 8
digest, as did the index of all 1,326 intermediates. The four BFD commands
`extract`, `clean`, `build` and `validate` ran in a fresh private mount.
All 67 file hashes matched the Stage 8 control. With retail and the checker
cache hidden, 60 batch tests and one opt-in GAS/Gold test passed.

## Stage 9B

2026-12-27 · NTSC-U · working tree over `1aa45f7` (PR #100).
[Stage 9B](../tools/tests/stage9b.py) used the Stage 8 originals and the
[qualified reader](toolchain.md#stage-7-reader-and-pair-reproduction)
`ef820544a56d157e93a00107a4bc31bda11b578aba125b29c2067b64497a9265`.
Both waves reproduced the 3,208,684-byte retail image twice. SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. GAS and Gold produced
no diagnostics. BFD remains the operational linker.

### Ownership and admission

The driver and [batch engine](../tools/kl2lib/batch.py) authenticate the checker
objects, join each function to its ledger entry and check the entire
contribution of each input section. Local GP references add the signed
input field and input GP to the symbol value. The linker GP is 0x3FE070.
Each literal word and each local reservation start has a code reference.
A table without a code reference needs a mapped base and a unique run of
fully relocated retail bytes. Data RELs use the original symbol indices.
A local switch target may be an instruction inside a function of the
same input. An aligned retained word pointing inside a compiled function
still blocks that owner.

Explicit selectors and size and address assertions cover the split.
The [validator](../tools/kl2lib/batch_validate.py) checks each retained
fragment, relocation, symbol and Gold map row. The first large trial
stopped before link because GAS `.word` raised the alignment of two
retained fragments from 1 to 4. The synthetic GAS test reproduces this.
`.4byte` preserved alignment 1 and all three pointer relocations.
The raw ELF has ten allocated sections and one RWE PT_LOAD with file size
0x2FC188 and memory size 0x565A44. Both reservations remain SHT_NOBITS,
1,788 bytes of `.sbss` and 2,527,556 bytes of `.bss`, with a four-byte
gap. Raw `.bss` alignment is 256. Memory ends at 0x665A44.

Each wave required the original 45 TUs and the six pilots below.
The separate 45-object replay matched all five [9A.2 hashes](#determinism-and-interventions).
Its 730 RELs and 195 import identities remained intact in both waves.
The larger wave resolved `OkZSe` and `OktModelInit` to compiled providers.
Consumers disagreed on the extent of `tekidata`, so its retained size
changed from 224 to zero at the same address.

| Per clean run | 9B.1 | 9B.2 |
|---|---:|---:|
| Candidates / admitted / excluded | 51 / 51 / 0 | 103 / 101 / 2 |
| Functions / local functions | 226 / 49 | 580 / 78 |
| Function bytes / internal padding | 34,868 / 368 | 119,916 / 952 |
| Compiled `.text` | 35,236 | 120,868 |
| Compiled `.rodata` | 132 | 2,236 |
| Compiled `.data` | 16 | 192 |
| Compiled `.lit4` | 16 | 488 |
| Compiled `.sdata` including `ht_g_rand` | 18 | 18 |
| Compiled `.sbss` | 8 | 44 |
| Compiled `.bss` | 48 | 1,184 |
| Input ranges including empty seed text | 116 | 298 |
| Original RELs / R_MIPS_32 / R_MIPS_LITERAL | 842 / 37 / 4 | 3,445 / 267 / 122 |
| TUs with input GP 0x4000 | 2 | 19 |
| Inter-TU J/JAL / retained J/JAL redirects | 2 / 652 | 126 / 1,134 |
| Retained GP / HI / LO / pointer redirects | 4 / 0 / 0 / 0 | 4 / 5 / 7 / 3 |
| Retained definitions / retained RELs | 143 / 40,774 | 466 / 39,234 |
| Output symbols / `sh_info` | 38,371 / 38,038 | 37,289 / 36,301 |
| Real omissions rejected without ELF or package | 51 / 51 | 101 / 101 |
| Predicted single-byte changes confirmed | 6 / 6 | 6 / 6 |

In 9B.2, 260 original R_MIPS_32 sites were local, six named retained
definitions and one linked `ab_func.o` to `abSampleFuncTbl` in `sample.o`.
The retained pointers at 0x375BA0, 0x375BB0 and 0x3BA098 now name
`HFuncTbl`, `abFuncTbl` and `tkViewerFuncTbl`. Five retained LUIs supply
seven low fields for `klspd`, `klposb` and `klposb+4`. The static scan
follows direct branches, delay slots and common register copies. It
rejects ambiguous paths. It cannot establish indirect execution paths
or runtime behaviour.

### Two exclusions from ranks 43–100

- **53, `src/take/t_func.c`.** The HI/LO pair at 0x2169C0/0x2169C4
  anchors `.data` at 0x3BA090. Two local R_MIPS_32 entries at +0x10
  and +0x14 require 0x2169A0 and 0x2169B8. Retail there contains
  0x395E10 and 0xFFFFFFFF. The required pair occurs only at 0x3BA0B0,
  implying a second base of 0x3BA0A0.
- **83, `src/abe/firetest.c`.** The retained word at 0x3BB31C is
  0x00101010, inside `FiretestMain` at +0x48. Its meaning remains
  unknown. The 9A interior-reference check rejected the cut.

All other ranks through 100 entered the same link with the three earlier
providers. Both excluded objects remained in the authenticated input
inventory. The linked graph and the retained references were derived
again after exclusion.

### Interventions and reproducibility

The private source copies reproduced the original checker triples before
mutation. Each recompilation altered one object byte. The following
deltas were the only differences in the entire raw ELF and package in
both waves. All six maps stayed unchanged. For NOBITS the intervention
changed code accessing the reservation.

| Rank | Pilot | Section and VA | Raw and packaged offset | Old → new, hex |
|---:|---|---|---|---|
| 43 | `tmddraw` | `.lit4` 3F7930 | 2F8931 | C0 → E0 |
| 44 | `nkgf` | `.sbss` 3FC49C | A67E8 | 2C → 30 |
| 45 | `okise` | `.rodata` 3EDD60 | 2EED8C | F0 → C4 |
| 48 | `ht_snd` | `.data` 338118 | 239118 | C8 → C0 |
| 49 | `h_util` | `.sdata` 3FACD0 | 2FBCD4 | 2D → 2B |
| 52 | `h_wkmng` | `.bss` 517800 | 71C9A | 60 → 65 |

| Product | 9B.1 A and B SHA-256 | 9B.2 A and B SHA-256 |
|---|---|---|
| `manifest.json` | `6684ee04fbef86b5af6e7c1a76c0ed48378a922f0f3d0fd018f0f712ef9af89e` | `eed4889bb2651090a16ae102e5ee9a8230d1e870b619cde41e2deefef1f8d82a` |
| `mixed.elf` | `c341d96f7df461cee4e4a136a0597c05e8243b5b89740a05758a623653456f56` | `de7e6a61938aa63e1e2bc842432ac50a76e04b5f750502c265908c1c2b715515` |
| `mixed.map` | `3338f261ab2df11fb3c9e664ff85486c512118d14793f4225a74f9ec1ba76bf1` | `f4b8911961d556fde3cd356937c3f877782352a26f78ea2dbffa6b687776b03d` |
| `edges.tsv` | `8e005f00a0079eb52099056e3e7cd1d9ce14ed021f2e2e9501e3be8f432946c2` | `f7ff66cafbe031d84cd0a158c3784af40691cec647285d48d09dea3181e8b6ce` |
| `SLUS_201.51` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

Use the qualified WSL Ubuntu 24.04 host and the private Stage 8 cache.
The ranking is `stage8-census/top100.tsv`, SHA-256
`05900e88822d8a8f69fafc16766311ace05c23c9ee70e57cbd839b55f4fc9882`.
The launcher runs `python3 tools/tests/stage9b.py --wave N --check REPORT --gold READER --out DIR`
twice with read-only inputs, one fresh BFD control per attempt.
It then runs every omission and all six interventions. The independent
standard-library reader and GNU `readelf` must pass on both attempts
before the next wave. Use a new suffix for every replay.

```bash
set -eu
export PATH="$HOME/.cache/kl2/venv/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
d=$PWD/local/phase3b-research
z=$d/stage9b
suffix=-repeat$(date +%s)
bash "$z/replay.sh" "$suffix"
unshare --mount --propagation private bash "$d/private.sh" bash "$z/regression.sh" "regression$suffix"
od -Ax -tx4 -j $((0x3ba090-0xff000)) -N 48 game/SLUS_201.51
od -Ax -tx4 -j $((0x3bb31c-0xff000)) -N 4 game/SLUS_201.51
```

The measured suffix was `-reviewed`. In each `9b{1,2}-reviewed`
directory, see `{a,b}/manifest.json`, the ordered receipts, and
`controls/{products,baseline,results}.json`. The independent reports
are in `audit/9b{1,2}-reviewed-all/audit.json` alongside the readelf
outputs and SHA-256 inventories. The private `qualification/README.md`
lists each source intervention and compiler replay command.
`regression-final` contains the final checker and BFD comparisons.
The private regression ran `verify` (6,255/6,255), `check --all`
(442/442 compiled, 6,285 EXACT including 30 flagged, 143 DIFFER,
five ERROR, zero link conflicts) and `compare` (zero changes).
The checker JSON and 1,326 intermediate hashes matched Stage 8.
All 864 tests passed without skips. The separate `extra.sh` run with
retail and the object cache hidden passed 113 batch tests including
the two opt-in GAS/Gold tests. Phase 3A `extract`, `clean`, `build`
and `validate` reproduced all 67 BFD control files.

## Stage 9C

2026-12-27 to 2026-12-28 · NTSC-U · working tree over `67e6c0e` (PR #101).
The [private driver](../tools/tests/stage9c.py) linked 189 C objects,
then the same 189 with ten C++ objects. Both runs of each wave produced
the 3,208,684-byte retail file, SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.
Each attempt used a fresh BFD control, one retained GAS object, the original
checker objects and a single [authenticated Gold reader](toolchain.md#stage-7-reader-and-pair-reproduction)
link. The GAS and Gold diagnostic files were empty. Phase 3A still uses BFD.

### Selection and symbol identity

The Stage 8 `ranking.tsv` SHA-256 is
`d696d463ffd7d2bb6e4244078c8d1e19dbcdf8657b501a4001bf4c4f02eefeb8`.
[Stage 9B.2](#stage-9b) supplied 101 mandatory providers. Ranks 53 and 83
remained outside both cohorts. Wave one admitted 88 of ranks 101–217.
The second wave repeated the C qualification before considering ranks
218–236. Only the new C++ inputs could be removed at that point.

In [the batch engine](../tools/kl2lib/batch.py), an aligned word in
compiled data matching an owned code or data address needs a matching
R_MIPS_32. A missing relocation identifies the TU containing the word.
[Qualification](../tools/tests/stage9b.py) removes an optional owner and
derives the graph again. A required owner still stops the run. The same
rule for optional inputs applies to imports outside the load image and
undefined names that overlap the consumer's own data.

The two local markers at text offset zero were `gcc2_compiled.` and
`__gnu_compiled_c` or `__gnu_compiled_cplusplus`. The [validator](../tools/kl2lib/batch_validate.py)
checked the full symbol identities and raw Gold map spellings. Of the 76
C++ function names, 51 occurred verbatim in the retail map. The other
25 had a unique raw ledger key and one function at the verified address.
The same split was 66 and five for the 71 C++ imports. The link used
the original signature in each case. Only after the raw lookup did the
engine check the readable label and any ledger entry at that address.
It rejected the 81 keywords from the Gold 2.42 script lexer. The only
accepted `$` forms were length-checked static members and vtable names.

`ab_xsi.cc` called
`Init__11CBasicModeliUlUl` in `ab_ptmodel.cc` seven times.
The output kept `_11CObjShabonA$modelData` at 0x3FBFDC and
`_11CTexManager$m_instance` at 0x3BE7A8.

The accepted C++ ranks were 218, 219, 220, 222, 224, 229, 231, 232,
233 and 235. `taka_mem.cc` supplied ordinary text constructors
`__12TakaMemBlock` and `__14TakaMemManager` at 0x2DE340 and 0x2DE448.
None of the 19 inputs had a `.ctors` section or a weak symbol. Neither
TU importing vtables passed the complete relocation check.

### Measurements

| Per clean link | 9C.1 | 9C.2 |
|---|---:|---:|
| New candidates / admitted / excluded | 117 / 88 / 29 | 19 / 10 / 9 |
| C / C++ TUs | 189 / 0 | 189 / 10 |
| Functions / local functions | 1,562 / 457 | 1,638 / 457 |
| Function bytes / internal padding | 432,024 / 2,824 | 449,784 / 2,936 |
| Compiled `.text` / share of 2,285,332 retail bytes | 434,848 / 19.0278% | 452,720 / 19.8098% |
| Compiled `.rodata` | 11,106 | 11,182 |
| Compiled `.data` | 35,144 | 35,144 |
| Compiled `.lit4` | 3,692 | 3,736 |
| Compiled `.sdata` including `ht_g_rand` | 1,818 | 1,882 |
| Compiled `.sbss` | 244 | 244 |
| Compiled `.bss` | 4,552 | 4,552 |
| Input ranges / retained redirects | 817 / 1,566 | 853 / 1,671 |
| Original RELs / R_MIPS_32 / R_MIPS_LITERAL | 17,167 / 3,223 / 923 | 17,410 / 3,237 / 934 |
| Input GP 0x4000 / ranked TUs with no incoming calls | 96 / 34 | 99 / 37 |
| Inter-TU J/JAL / retained J/JAL redirects | 700 / 1,353 | 711 / 1,458 |
| Output symbols / `sh_info` / compiler markers | 33,839 / 31,435 / 378 | 33,723 / 31,216 / 398 |
| Omissions rejected without ELF or package | 189 / 189 | 199 / 199 |
| One-byte interventions confirmed | 4 / 4 | 3 / 3 |

The denominator is the entire retail `.text` from `readelf -WS`.
Compiled text includes internal alignment. Terminal alignment stays
in the retained input. The checker counts mapped spans separately.

Both waves preserved the 101 original objects, 3,445 RELs and 965 import
identities. In 9C.1, 74 of those imports changed provider and 64 changed
extent. In 9C.2, all 17,167 C RELs and 3,336 C import identities remained
intact. Three calls from `okisub.c` now bind to `abSetShabonA` and
`abDeleteShabonA` in `ab_shabon_a.cc`.

A separate Python standard-library reader and GNU `readelf -WhlSsrn`
checked both attempts in each wave, including symbol partition, map
contributions, relocations, control transfers, receipts and products.
Each raw ELF had one RWE PT_LOAD (file size 0x2FC188, memory size
0x565A44), ten allocated sections and no residual REL or RELA.
`.sbss` and `.bss` remained SHT_NOBITS with a four-byte gap. Raw
`.bss` alignment was 256 and memory ended at 0x665A44.

In each wave, 110 aligned words in retained `.vudata` fell in the
`BGMvision` range and were reproduced through R_MIPS_32. Their runtime
meaning remains unknown. The checks establish byte identity and static
references only.

### Exclusions from ranks 101–236

Addresses are hexadecimal. A stored interior match gives the address
of the word and its value. The scan does not establish that the word
is a runtime pointer.

| Rank | Input under `src/` | Blocking evidence |
|---:|---|---|
| 103 | `vtusr/ao/vu1dump.c` | 22BDC0 targets 3FBE28 without a unique bounded export. |
| 114 | `nakano/dma.c` | No base for the 32-byte `.data` table `nk_dma_mode_name`. |
| 115 | `kazuya/mcard_kl2.c` | Undefined `mcard_read_kl2_s_mode` at 3FADDC lies inside its own `.sdata`. |
| 117 | `nakano/gimmick/tatto.c` | No REL for import `GameGbl`. |
| 118 | `okanoyo/okimot.c` | Stored interior match 3581B8 → 1D0028. |
| 128 | `okanoyo/okzwk04.c` | Stored interior match 3E9FCC → 200CC8. |
| 132 | `take/hotaru.c` | Stored interior match 3DC93C → 207390. |
| 137 | `take/kurosuke.c` | Stored interior match 3E9934 → 209490. |
| 152 | `vtusr/kit/kitwavemain.c` | `D_331878` falls in non-allocated `.reginfo`. |
| 156 | `okanoyo/okzfk01.c` | Stored interior match 358154 → 1F002C. |
| 164 | `take/t_menu.c` | No base for 47 bytes of `.sdata`. |
| 177 | `okanoyo/okzwk02.c` | Stored interior match 3584F8 → 200048. |
| 178 | `take/ndhit.c` | Stored interior match 3E9DF4 → 20ECC8. |
| 184 | `nakano/gimmick/gim_test2.c` | Ambiguous HI/LO path at 31BB48. |
| 186 | `hoshino/h_gamesnd.c` | Ambiguous HI/LO path at 16DB58. |
| 187 | `harada/hr_anmvp.c` | Ambiguous HI/LO path at 101984. |
| 192 | `harada/hr_pread.c` | No code anchors for `p64d`, `p96b`, `p96d`, `p128c` in `.sbss`. |
| 197 | `take/kabe.c` | 36E960 targets 647079 without a unique bounded export. |
| 199 | `nakano/camera.c` | Zero-size `cmnor0701` in empty `.data`. |
| 202 | `harada/hr_pall.c` | Ambiguous HI/LO path at 10B210. |
| 203 | `take/view.c` | First difference outside REL fields at 3BAD42, object 20, retail 00. |
| 205 | `harada/hr_prm.c` | No `.sbss` base for `hrpt_vcntid`. |
| 209 | `kazuya/td_mhjob.c` | Import `ORIGIN` is a Gold keyword. Local `sel_group.31` has size zero at `.data`+50. |
| 210 | `take/object.c` | Stored interior match 358708 → 210028. |
| 212 | `harada/hr_mapv.c` | Stored interior match 3DB088 → 109200. |
| 214 | `okanoyo/okprint.c` | SHN_COMMON `testfont`. |
| 215 | `hoshino/h_menu.c` | SHN_COMMON `hG`, `RpcArg`, `hPacketArea`. |
| 216 | `nakano/main.c` | SHN_COMMON `PsfxWorkBuff`, `p1_packet_buff`, `p1_ot_buff`. |
| 217 | `hoshino/h_event.c` | SHN_COMMON `pEvObj`, `EvObj`, `EvTbl`, `EvMng`, `EvRestart`. |
| 221 | `taka/tk_2ebad0.cc` | Stored interior match 3F3BA0 → 2EBB44. |
| 223 | `taka/tk_loadplate.cc` | Nine `_vt$` imports and `D_3C0620` have no REL. |
| 225 | `nakano/nkpad.cc` | No raw map entry or REL for import `_12CPressButton$default_pressure`. |
| 226 | `abe/ab_kazedama_c.cc` | No REL for `texinfo`, `texdeb` or `_11CTexManager$m_instance`. |
| 227 | `taka/tk_effectman.cc` | No REL for `_vt$8CPartMan`, `_vt$8CLineMan` or `_vt$5CLine`. |
| 228 | `abe/ab_util.cc` | Unreferenced `.sdata` at 3FC08C contains four zero bytes. |
| 230 | `abe/ab_sys.cc` | No REL for `texinfo`, `texdeb` or `_11CTexManager$m_instance`. |
| 234 | `abe/ab_lensflaer.cc` | 2915BC targets 3FC6D4 without a unique bounded export. |
| 236 | `nakano/cpad.cc` | No raw map entry for export `_12CPressButton$default_pressure`. `pad` has 896 bytes in the input and 776 in the map. |

### Interventions and repeatability

For each omission the Gold command dropped only one object. Every
omission failed without an ELF or package, including all ten C++ TUs.
The private compiler runs first reproduced the original assembly,
preprocessed input and object. Each source intervention changed one
object byte, one raw ELF byte and one package byte. Each Gold map
remained identical. Both retail comparisons rejected each mutant.
The initial C++ control selection included excluded rank 230. The
membership check stopped it before the omissions. The controls then
used rank 229 with the same two clean links.

| Rank | Intervention | Raw ELF and package offset | Byte, hex |
|---:|---|---|---|
| 189 | `h_game.c`, first BGMAREA ID in 28,172 bytes of `.data` | 0x23B690 | FF → FE |
| 113 | `hr_pmes.c`, R_MIPS_32 switch entry in `.rodata` | 0x2EBB88 | 54 → 80 |
| 204 | `gscreen.c`, `.lit4` with R_MIPS_LITERAL and GP 0x4000 | 0x2F8095 | 80 → A0 |
| 133 | `klopipe.c`, store through `klpJyuVec` in `.bss` | 0xA0AAC | 08 → 0C |
| 218 | `taka_mem.cc`, comparison in `AllocBlock__12TakaMemBlocki` | 0x1DF378 | 41 → 40 |
| 233 | `randmt.cc`, `mag01[0]` in `.sdata` | 0x2FD178 | 00 → 01 |
| 229 | `ab_flaer_a.cc`, `.lit4` in a caller of `abGetKlonoa` and `Instance__15PtEffectManager` | 0x2FABC8 | 83 → 84 |

| Product | 9C.1 A and B SHA-256 | 9C.2 A and B SHA-256 |
|---|---|---|
| `manifest.json` | `b301ead825a94035a9cdabf0e943874827366cbf914d22f51601b65fa5ad811a` | `8180f7ad334d7b637a821940d6a5e40819c873c3a7405c341046493ca6746cfd` |
| `mixed.elf` | `f9c6816a779d786c6af449c068759aa2dcdf2d97c884f605a835e70267b98d2e` | `74919cb07a76f5e248092a138a35de826a7c222cd75cfe5f5d1ce0f5df56577d` |
| `mixed.map` | `eb384bcf6b6f0d7d5d5c64c51833e0ef1bf5f6fd81855c452c9b29ac2d6e72f4` | `36fbf4de0397eabce20339738594bc8e01ffc0087d9ee9f3a8e5b0e40072ff48` |
| `edges.tsv` | `05ab9ad37802143362f039edb2d6fcca24b54e71e7a7222f760e5564a965a823` | `3c7c90a7b0a534bfffc2d2c68fb9bed0b2701c7ffbfc36697ae2dfa54edbef38` |
| `SLUS_201.51` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

### Stage 9C reproduction

Use the qualified WSL Ubuntu 24.04 checkout and the Stage 8 read-only
input view. The private `qualification/README.md` gives the compiler
commands for the seven source copies. `replay.sh` runs the synthetic
tests with game and cache hidden, then calls `qualification/wave.sh`
and `audit/run.sh` in order for each wave. Each positive attempt calls
`python3 tools/tests/stage9c.py --wave N --check REPORT --gold READER --out DIR`.
Use a new suffix. The first runs used `-measured` and the final runs `-final`.

```bash
set -eu
export PATH="$HOME/.cache/kl2/venv/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
d=$PWD/local/phase3b-research
z=$d/stage9c
suffix=-repeat$(date +%s)
bash "$z/replay.sh" "$suffix"
for script in qualification/reasons.py qualification/reasons-cpp.py audit/excluded.py audit/report.py; do
    bash "$d/stage9a/qualification/launch.sh" python3 "$z/$script"
done
unshare --mount --propagation private bash "$d/private.sh" bash "$z/regression.sh" "regression$suffix"
bash "$z/audit/ci.sh" "candidate$suffix"
```

The first audit after the lexer change stopped on the rank 209 diagnostic.
`readelf -Ws` confirmed `ORIGIN` at symbol 91 and `sel_group.31` at 116.
`audit/diagnostic.py` predicted both new manifest hashes from the first
pair by changing only that diagnostic. The final links matched those
predictions and the original hashes for the other four products per wave.

`9c1-final.sha256` and `9c2-final.sha256` list both final attempts.
In `9c{1,2}-final` see `{a,b}/manifest.json`, the ordered input and
product receipts, `mixed/commands.jsonl` and `controls/results.json`.
`audit/9c{1,2}-final-all/audit.json` records the independent results
with per-object `readelf` outputs and an inventory in the same directory.
`audit/report.py` inspects the final pair. `regression-reviewed` contains
the checker and operational BFD comparisons.

`verify` proved 6,255 of 6,255 entries. `check --all` compiled all
442 TUs and reported 6,285 EXACT (30 flagged), 143 DIFFER, five ERROR
and zero link conflicts. `compare` reported zero changes. The checker
JSON and all 1,326 intermediate hashes matched Stage 8. All 917 general
tests passed with zero skips. The isolated batch run passed 167 tests,
including the three opt-in GAS/Gold tests. Phase 3A `extract`, `clean`,
`build` and `validate` reproduced all 67 BFD control files.

`python3 tools/ci_checks.py --all` checked 843 files and 6,255 ledger
entries in an isolated index containing the eight changed or new files.

## Stage 10A

2026-12-28 · NTSC-U · working tree over `6d8d9a1` (PR #102).
**The 202-object mixed link reproduced retail. The four-provider
causality gate remains unmet.** Only three new objects qualified.
Both clean runs used the [pinned reader](toolchain.md#stage-7-reader-and-pair-reproduction)
once each, with empty GAS and Gold logs. The 3,208,684-byte package
matched SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.
BFD remains the operational linker.

### Retail layout

The private `triage.py` joined Stage 8 `objects.tsv`, the baseline
checker report, ledger and retail map. Excluding reserved paths, COMMON
and SCOMMON left 49 inverted TUs and 92 other multiple-base TUs.
Of the latter, 43 had two bases. For each pair of consecutive functions
in retail order the check rounded the first end up to eight bytes,
verified the alignment bytes were zero and counted intervening map
entries. Bucket B allowed one gap of at most 128 bytes or one or two
missing functions in total. Every B row had one or two missing functions.
All 83 gaps in B contained non-zero bytes. For example, `okzwk01.c`
lacks the eight bytes at 0x1FEF98 mapped as `Okdebb`.

| Bucket | Inverted / other | C / C++ | Functions | Function bytes | Original `.text` bytes |
|---|---:|---:|---:|---:|---:|
| A, contiguous | 6 / 0 | 3 / 3 | 103 | 20,144 | 20,288 |
| B, one or two missing | 6 / 58 | 28 / 36 | 924 | 204,628 | 206,284 |
| C, three or more missing | 37 / 34 | 19 / 52 | 2,212 | 557,944 | 562,168 |

Only the six A sources changed. Each `kl2.py check SRC` retained its
full set of recorded EXACT functions with `inline_asm=False`. Every
function in each new object gave the same aligned base after subtracting
its ELF offset from the retail address. Each non-empty data section also
had a single aligned placement. None needed reverting.

| Source under `src/` | Functions | Old bases | New base | New `.text` bytes | Link |
|---|---:|---:|---:|---:|---|
| `harada/hr_bgwk.c` | 5 | 3 | 0x102490 | 884 | Admitted |
| `hato/ht_tat2.c` | 67 | 9 | 0x15FEA0 | 7,548 | Stored interior references |
| `okanoyo/okggun00.c` | 13 | 3 | 0x1CB1D8 | 4,332 | Admitted |
| `abe/ab_camera_effect.cc` | 4 | 3 | 0x24C358 | 3,248 | Four imports without REL |
| `taka/tk_2e4bc0.cc` | 7 | 2 | 0x2E44C0 | 2,400 | Admitted |
| `taka/tk_pp2601.cc` | 7 | 3 | 0x2F4320 | 1,868 | Nine imports without REL |

In `tk_2e4bc0.cc` the three earlier functions end at 0x2E4BC0 after
alignment. Four forward declarations with C linkage let their
caller precede the definitions. The reordered object owns 180 bytes
of `.rodata` at 0x3F2010, including 42 relocated interior code targets.

For `ht_tat2.c`, 47 aligned words outside the compiled contributions
matched interior code addresses. The first was 0x355814 → 0x160008.
Their runtime meaning is unknown. In `ab_camera_effect.cc` no REL used
`texinfo`, `_11CTexManager$m_instance`, `texdeb` or `SysGbl`.
In `tk_pp2601.cc` no REL used eight `_vt$` symbols or `D_3C0620`.
All three objects stayed out of both links.

### Admission and controls

The [driver](../tools/tests/stage10a.py) pins the new report, all 1,326
intermediates, the common checker inputs, the census and the Stage 9C.2
manifest. Exactly six compiler triples changed. The 199 mandatory paths,
object hashes, 17,410 original RELs and 3,407 import identities survived.
Three imports changed provider. `hr_mapdr.c` now resolves `hrbgbuff` and
`hrcntdrawbg` to `hr_bgwk.c`. `okzmain.c` resolves `G_Gun00` to
`okggun00.c` with a size of 524 bytes, previously zero.

| Per clean run | 9C.2 | 10A |
|---|---:|---:|
| C / C++ TUs | 189 / 10 | 191 / 11 |
| Functions / local functions | 1,638 / 457 | 1,663 / 467 |
| Function bytes / internal alignment | 449,784 / 2,936 | 457,372 / 2,964 |
| Compiled `.text` / share of 2,285,332 retail bytes | 452,720 / 19.8098% | 460,336 / 20.1431% |
| Compiled `.rodata` | 11,182 | 11,379 |
| Compiled `.data` | 35,144 | 38,660 |
| Compiled `.lit4` | 3,736 | 3,816 |
| Compiled `.sdata` | 1,882 | 1,894 |
| Compiled `.sbss` / `.bss` | 244 / 4,552 | 244 / 4,552 |
| Input ranges / retained redirects | 853 / 1,671 | 874 / 1,708 |
| Original RELs / inter-TU J or JAL | 17,410 / 711 | 17,609 / 719 |

An independent Python standard-library reader and `readelf -WhlSsrn`
verified both raw ELFs. Each had one RWE PT_LOAD (0x2FC188 file bytes,
0x565A44 memory bytes), ten allocated sections and zero residual
relocations. Both `.sbss` and `.bss` were SHT_NOBITS, with a four-byte
gap, 256-byte `.bss` alignment and memory ending at 0x665A44. The symbol
table had 33,630 entries, `sh_info` 31,102 and 404 compiler markers.

Each of the three omissions removed only that object from the Gold
command. All failed without ELF or package. Isolated recompilation
reproduced each original compiler triple before a private source edit.
Each edit changed one object byte and one byte in both the raw ELF and
package. The map stayed identical. Both retail comparisons rejected
each mutant. These trials cover all four profiles in three distinct
new TUs, one short of the required four.

| New provider | Intervention | Raw and package offset | Byte, hex |
|---|---|---:|---|
| `hr_bgwk.c` | `.rodata` label passed to `getBuff` | 0x2EB427 | 66 → 46 |
| `okggun00.c` | Delay slot of the call to `OkSeOnReq` in another TU | 0xCC8D8 | 11 → 12 |
| `tk_2e4bc0.cc` | Texture width field in `func_002E44E0` | 0x1E557D | 28 → 24 |

| Product | A and B SHA-256 |
|---|---|
| `manifest.json` | `9de3124cc1c1eb5d969d6bfe2f655fc8b6b8954408473b27784d0a0e049d09d2` |
| `mixed.elf` | `261be02d0a9652eb64dc7152b28c373da33753c924b229a2cf66d71756d15ea3` |
| `mixed.map` | `339d87026ea37bd49e66e2f40365cc140f8b2ada706430ad3e9efb599bdea5b4` |
| `edges.tsv` | `921ab4b179b0453fc0694af46c08789505d4a729b8cb08d0bacfae66a5b30e68` |
| `SLUS_201.51` | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

### Stage 10A reproduction

Run from the qualified WSL Ubuntu 24.04 checkout. The private launcher
mounts the saved `snapshot` read-only. `link.sh` calls
`python3 tools/tests/stage10a.py --wave 1 --check REPORT --gold READER --out DIR`
once per attempt. Its PASS covers the positive link. The separate
controls and full audit enforce the distinct-provider threshold.
Use a fresh tag and the saved private source pairs.

```bash
set -eu
export PATH="$HOME/.cache/kl2/venv/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
d=$PWD/local/phase3b-research
z=$d/stage10a
tag=repeat-$(date +%s)
p() { unshare --mount --propagation private bash "$d/private.sh" "$@"; }
bash "$d/stage9a/qualification/launch.sh" /usr/bin/python3 -IB "$z/audit/preflight.py"
bash "$z/launch.sh" python3 "$z/inspector.py"
bash "$z/link.sh" "$tag"
bash "$z/audit/run.sh" "$tag" "$tag-links" links
p bash "$z/regression.sh" "regression-$tag"
export KL2_TEST_GOLD=/root/kl2-reader.9HYIvcdT/final/one/ld.gold
p bash "$z/extra.sh"
bash "$z/ci.sh" "ci-$tag"
# The measured controls exit 1 and the full audit exits 2.
rc=0
bash "$z/qualification/run.sh" "$tag" || rc=$?
echo "controls exit $rc"
bash "$z/audit/run.sh" "$tag" "$tag-controls" all
```

The original tag was `final`. The private evidence includes `triage.tsv`,
`snapshot/check.json`, `snapshot/intermediates.sha256`, `final/products.sha256`,
`final/controls/results.json` and `audit/final-controls/audit.json`.
`verify` proved 6,255 of 6,255 entries. `check --all` compiled 442 of
442 TUs with 6,285 EXACT (30 flagged), 143 DIFFER, five ERROR and
zero link conflicts. `compare` found zero changed function results.
The general run passed 929 tests with zero skips. With retail and
compiler outputs hidden, 179 batch and GAS/Gold tests passed. Phase 3A
`extract`, `clean`, `build` and `validate` reproduced all 67 BFD files.
`python3 tools/ci_checks.py --all` checked 845 files and 6,255 ledger
entries in an isolated index including the eleven changed or new files.

## Stage 10B

All checkpoints use the NTSC-U retail image and the pinned Stage 7 Gold
reader in private mounts. BFD remains the operational linker. Replay with
the [driver](../tools/tests/stage10b.py) **at that checkpoint**. It pins
the previous manifest, the reservation list and the complete checker
snapshot. It requires every prior object, in its original path and with
its original digest. Only new candidates can drop out during qualification.
The private directory is `local/phase3b-research/stage10b`.

### 10B.1 — Undefined declarations

Over `305be90`, all eight candidates had global NOTYPE declarations with
value zero and no relocation naming their symbol index. There were 34
such declarations. The checked REL headers cover text, data and read-only
data. Each referenced UND must still bind and pass relocation replay.
The retained input defines only imports with real consumers. Gold keeps
one UND per otherwise unresolved name in the non-allocated symbol table.
The validator checks the exact name, binding, size, value and multiplicity.
The earlier drivers keep their previous import policy.

Six C++ objects qualified, `ab_camera_effect`, `ab_kazedama_c`, `nkpad`,
`tk_effectman`, `tk_loadplate` and `tk_pp2601`. Of their 30 unused
declarations, four names remained undefined, `_12CPressButton$default_pressure`,
`_vt$8CPartMan`, `_vt$8CLineMan` and `_vt$5CLine`. No REL uses any of
these names. A retained word at 0x335C88 contains 0x2D0000 inside
`ab_sys.cc`. A reference at 0x226D84 targets 0x64F700 in `tatto.c`
without a bounded global export. Both objects remained outside the link.

The two links preserved the 202 previous providers, 17,609 RELs and
3,453 import identities. Each linked 191 C and 17 C++ TUs, 1,721 functions,
486,044 text bytes (21.2680%) and 18,162 original RELs. The additional
data comprised 152 bytes of `.rodata` and four of `.lit4`.
The independent standard-library ELF audit and `readelf -WhlSsrn`
confirmed one RWE load, ten allocated sections, both NOBITS extents,
256-byte BSS alignment, memory end 0x665A44, 33,082 symbols,
`sh_info` 30,443, 416 compiler markers and no output relocations.

All six single-input omissions failed without an ELF. Private source
changes to the count in `tk_pp2601` and the loop in `ab_camera_effect`
each changed one object byte, one raw byte and one packaged byte at the
predicted offsets (output 0x1F5A54 C0 → C1 and 0x14D374 01 → 02).
Both maps stayed identical and both retail comparisons rejected each mutant.

| Product in `w1` | SHA-256 in both clean runs |
|---|---|
| Manifest | `69ab0d89c631e5ec114dfd249e9a3f8f39fcf3bcaff9c774d471b2fa64f54aa0` |
| ELF | `31285b73e4d5625e986531e09274fa488429c440294de3a8ca578e87ea8ad7a9` |
| Map | `f14dd2505e18caddafe60794001d07ac81397b89283b90eb3f7cbd24426678bb` |
| Edges | `f43e20a4326207cd3cd735b3e1bb8c2c5631c9d70d910681a0d1cc4f1b7f2076` |
| Package | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

`bash "$z/link.sh" TAG` with `z=$PWD/local/phase3b-research/stage10b`
runs the driver twice in fresh directories. Check the five products,
`audit/report.json`, `controls/results.json` and `reg1/`. GAS and Gold
were silent. Both packages matched retail SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

### 10B.2 — Stored words

The second link admits `ab_sys`, `firetest`, `ht_tat2`, `okimot`,
`okzfk01`, `okzwk04`, `tk_2ebad0`, `hotaru`, `kurosuke` and `ndhit`.
The manifest records 179 retained words, their values and the evidence
used by [the recognisers](../tools/kl2lib/scalars.py). All four bytes
must belong to the same owner. A compiled table still needs an exact
R_MIPS_32 at the field, including the 105 switch entries in `okimot`
and five in `hotaru`. Retained entry pointers still generate references.
Interior matches require a real function extent and the pinned retail
image. Padding and unclassified words fail qualification.

* The compiled string renderer addresses five arrays of 354 pointers
  and the font table. Its bounded glyph dimensions and terminated
  halfword strings account for 152 words. Of 47 hits in `ht_tat2`,
  45 are dimensions, starting with 8 by 22 at 0x355814. One is a string
  pair. The last at 0x3658B4 is a pair of `POINT_INFO.clr_ev` indices
  read by the indexed LH at 0x17A9CC.
* Twenty words are inside VU microprogram uploads. The overlay directory,
  section bounds and preceding VIF MPG destination and length agree.
  Three more belong to the CFA instructions in registered CIEs.
* The word at 0x3F3BA0 is inside the unique 66-limb expansion of 2/pi.
  For 0x3BB31C the relocated image source and all three lengths in
  the GIF image, DMA REF and VIF DIRECT sequence agree on 128 quadwords.
  At 0x335C88 the counted puppet descriptor leads to a 0x307 command.
  The route test loads its distance at +8 and compares it to the route
  counter with SLTU.

Three candidates stayed out. The additional GIM and selector data of
`okzwk02` lack a complete proof. The word at 0x3DB088 in `hr_mapv`
belongs to a frame descriptor outside the CIE rule. Its local target
0x3FC200 also lacks a bounded export. `object` reaches an ambiguous
HI/LO use at 0x16DB88.

Over `11acc58` the gain was 125 functions, 42,364 text bytes, 544 data
bytes, 1,188 read-only bytes and 688 bytes of literals. Both runs linked
218 TUs (199 C, 19 C++), 1,846 functions, 528,408 text bytes (23.1217%)
and 19,628 RELs. Five products agreed. The independent audit found 436
markers, 32,664 symbols, `sh_info` 29,936 and no residual relocations.
All ten omissions failed. Six one-byte changes in the new providers
covered the seven classes above. Each preserved the map and failed both
retail comparisons. The checker repeated 6,255 verified entries and an
identical report. The suite passed 946 tests without skips. CI passed
and Phase 3A reproduced all 67 files.

### 10B.3 — Allocation and retained callers

The pinned reader groups COMMON before every scripted input in `.bss`.
Six script variants gave that ordering. A synthetic 8,192-byte common at
the start of a 256-aligned NOBITS section linked at the predicted address.
The C policy accepts only one such global object with a measured consumer,
a power-of-two alignment, an exclusive map extent and matching allocation
preamble, pool row and output symbol. It cannot displace a prior cut.
SCOMMON remains forbidden. No real common qualified.

| TU | Obstacle |
| --- | --- |
| `okprint` | The only pool starts at 0x3FC900. The map puts `testfont` at 0x6421F0. |
| `h_menu` | Three commons plus ordinary BSS. No mapped `hPacketArea`. |
| `main` | The map gives one byte for each buffer. The 0x200000-byte `PsfxWorkBuff` overlaps `p1_packet_buff`. |
| `h_event` | Five commons plus ordinary BSS. `EvRestart` is 0x2800 bytes in the object and 16 in the map. |

The retained scan still enumerates indirect paths. For a disputed use,
the pinned checker object must reproduce the containing ledger function
as EXACT without flagged assembly. The [pair check](../tools/kl2lib/hilo_proof.py)
requires the same external symbol and replays each field with its actual
REL partner. Any partner outside the caller needs another verified function
in that object. This resolves the saved-register uses at 0x101984 in
`hr_anmvp` and the branch join at 0x10B210 in `hr_pall`. GAS placed the LO
at 0x111A14 before the first HI in relocation order and did the same at
0x11AF98. Both the early use and the LO paired by GAS have independent
evidence for the identical symbol and addend. The retained validator also
checks the actual register paths, field values and REL section boundaries.

In `hBgmGetLoopSize`, the unrelocated LUI/ORI arm at 0x16DB58 jumps
directly to a signed division by 448 and a return shift by eight. It
computes a size. The recognised tail admits `h_gamesnd`. The remaining
callers at 0x31BB48 (`gim_test2`) and 0x218774 (`object`) lack that proof.

Four other input sections now have independent anchors.

* `dma` has eight R_MIPS_32 pointers at 0x366420. The entire string
  pool and the relocated table each occur once.
* `hr_pread` uses both ends of a mapped 60-byte private block. All 15
  local slots are four bytes apart and four have no direct code use.
* `td_mhjob` has a referenced, zero-size local array label at data+0x50.
  Its bytes pass full replay. The script quotes the proven data import
  `ORIGIN` in the assertion expression and preserves the raw symbol.
* `ab_util` defines `MfifoOn` at 0x3FC08C. The complete four-byte object
  agrees with the map and the preceding core's compiled consumer.

`t_menu` has a unique string pool but the first menu field at 0x3BA0F0
fails replay. `t_func` implies bases 0x3BA090 and 0x3BA0A0. `view` still
differs at 0x3BAD42. No anchor places `hrpt_vcntid` in `hr_prm`. The raw
C++ name in `cpad` is absent and the two `pad` sizes disagree. The
references in `vu1dump`, `kabe`, `ab_lensflaer` and `tatto` still lack
bounded global targets.

Over `a6a01dc`, 81 witnessed pairs (80 RELs and one literal pair)
helped admit seven TUs with 268 functions and 34,024 text bytes. The
other gains were 33,784 bytes of data, 186 read-only bytes, 84 literal
bytes, 725 small-data bytes and 92 small BSS bytes. Both clean runs
linked 205 C and 20 C++ objects, 2,114 functions and 562,432 text bytes
(24.6105%). All five products agreed. The independent ELF checks found
32,459 symbols, `sh_info` 29,439, 450 markers and zero residual RELs.
All seven omissions and seven private one-byte trials passed. Verification
proved 6,255 entries, comparison found no changed function, 966 tests
passed without skips, CI passed and all 67 BFD files matched.

### 10B.4 — Bucket B, batch 1

The nine gap repairs at `7a04ad2` all qualify. Six identical values
0x1F3F54 at 0x3547D0, 0x354CB8, 0x3551C0, 0x355270, 0x355350 and
0x3BC4F8 fall inside `okzjg00`. Each light initialiser loads a 4 by 4
array with LBU and divides each converted component by 255. The first
array is retained. The remaining five are 16-byte local objects owned
by `obj_mmd`, `obj_std`, `obj_vov`, `obj_wmp` and `smpl_myu`. Each
owner supplies both REL fields for the base, the entire loop and a
byte-exact array free of relocations. All other unrelocated compiled
table hits still fail. Four interventions cover named and address-based
labels with internal and external linkage.

Over the preceding link, `ht_mist`, `okafl00`, `okajp00`, `okawk00`,
`okgbs10`, `okgbs16`, `okzjg00`, `okzwk00`, `okzwk01` added 116 functions and
37,900 text bytes. Both clean links reproduced retail with 234 inputs (214 C
and 20 C++), 2,230 functions and 600,332 text bytes (26.2689%).

The five products matched. The independent audit counted 23,622 original
relocations, 468 compiler markers, 31,899 symbols and `sh_info` 28,801. There
were no output relocations. The 9 omissions and 4 one-byte controls passed.
The checker proved 6,264 entries with no regressions. All 968 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.5 — Bucket B, batch 2

The first link stopped short of `okzwk06` because the retained word at
0x36E9BC equals 0x202020, inside a compiled function. The selection in
`_nkLightInit` at 0x1A1DCC loads a 40-byte preset at 0x36E998. Follow
the path for vision 0x0400 past the other presets, with s5 preserved
across the trigonometric calls. At 0x1A2020, s2 points at offset 36.
Four unsigned byte loads feed floating-point division by 255. Only
this ambient field has the new witness. The mapped preset name alone
does not establish identity. The name and the source order disagree.

The controls changed the effect id, route counter, laser status,
period, sound queue capacity, RNG seed and sound request. Each
changed one byte in the object and one in each linked image.

Over the preceding link, `ab_energyforge_a`, `ab_laser1208`, `ht_item`,
`okzfx00`, `okzwk06`, `tk_moviesound`, `tk_tkeffect`, `wm_sys` added 127
functions and 18,604 text bytes. Both clean links reproduced retail with 242
inputs (218 C and 24 C++), 2,357 functions and 618,936 text bytes (27.0830%).

The five products matched. The independent audit counted 24,162 original
relocations, 484 compiler markers, 31,680 symbols and `sh_info` 28,444. There
were no output relocations. The 8 omissions and 7 one-byte controls passed.
The checker proved 6,276 entries with no regressions. All 969 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.6 — Bucket B, batch 3

The 242 previous providers stayed in place. In `okgjmp00` the 24
internal destinations beginning at 0x3ED9D0 have their own R_MIPS_32
relocations. No scalar exception applies. Seven additional unreferenced
C++ declarations survive without definitions or output relocations.
The controls changed the pool timer, particle alpha, Sparc status, boss
flare count, jump pitch, fixed model type and ring transfer destination.

Over the preceding link, `ab_fixedmodel`, `ab_gate`, `ab_hahen_a`,
`ab_itemptcl_b`, `ab_shougrd_a`, `ab_sparc_a`, `ht_boss06`, `okgjmp00` added
242 functions and 44,072 text bytes. Both clean links reproduced retail with
250 inputs (220 C and 30 C++), 2,599 functions and 663,008 text bytes
(29.0115%).

The five products matched. The independent audit counted 25,093 original
relocations, 500 compiler markers, 31,320 symbols and `sh_info` 27,938. There
were no output relocations. The 8 omissions and 7 one-byte controls passed.
The checker proved 6,290 entries with no regressions. All 969 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.7 — Bucket B, batch 4

The five TUs from `0ec70c2` passed. The plate contributes 108 bytes
of read-only data with 26 internal relocations. The switch contributes
eight bytes of initialised data. The two C++ inputs and the VU packet
input have no additional data sections. The probes changed the plate
texture, effect index, repeat count, screen corner and particle colour.
Changing the vertex tag instead had affected both inlined copies.

Over the preceding link, `engsys`, `kitfirevu`, `td_sys`, `tk_flame`,
`tk_smoke` added 92 functions and 21,748 text bytes. Both clean links
reproduced retail with 255 inputs (223 C and 32 C++), 2,691 functions and
684,756 text bytes (29.9631%).

The five products matched. The independent audit counted 25,837 original
relocations, 510 compiler markers, 31,115 symbols and `sh_info` 27,603. There
were no output relocations. The 5 omissions and 5 one-byte controls passed.
The checker proved 6,296 entries with no regressions. All 969 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.8 — Bucket B, batch 5

The movie jump table at 0x3F2F00 has eight entries. Each points inside
the movie code and has its own R_MIPS_32 in the same object. The route
table occupies 512 bytes at 0x641D08. Two more words at 0x3FC4A8 occupy
small BSS. The source probes changed the decoder block limit, the warp
effect number and the frame page.

Over the preceding link, `rtconn`, `tk_mpeg`, `tk_tone` added 54 functions
and 12,476 text bytes. Both clean links reproduced retail with 258 inputs
(224 C and 34 C++), 2,745 functions and 697,232 text bytes (30.5090%).

The five products matched. The independent audit counted 26,096 original
relocations, 516 compiler markers, 30,964 symbols and `sh_info` 27,382. There
were no output relocations. The 3 omissions and 3 one-byte controls passed.
The checker proved 6,299 entries with no regressions. All 969 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.9 — Bucket B, batch 6

The last ten rows of the 64-TU list yielded five complete providers.
Two private arrays in tornado account for 26,784 bytes of NOBITS.
AlphaClear accesses the two shared packet variables via GP in retained
code. The checker verified all 6,306 ledger entries after four data map
additions. The comparison added seven clean matches and left every
previous result intact.

A separate retry of tk_startplate yielded 20 local matches. Its direct
call to the base drawing method has a matching slot in both virtual
tables, but no object defines the raw C++ target. The global check caught
that missing definition. The checkpoint excludes the retry and keeps
the existing C++ binding rules.

Over the preceding link, `ab_flaer`, `ab_sonic_a`, `objklo2`, `tk_bezier`,
`tornado` added 41 functions and 24,392 text bytes. Both clean links
reproduced retail with 263 inputs (226 C and 37 C++), 2,786 functions and
721,624 text bytes (31.5763%).

The five products matched. The independent audit counted 26,659 original
relocations, 526 compiler markers, 30,685 symbols and `sh_info` 27,062. There
were no output relocations. The 5 omissions and 5 one-byte controls passed.
The checker proved 6,306 entries with no regressions. All 969 tests passed
without skips. CI passed and BFD matched 67/67 files.

### 10B.10 — Retained literals and private storage

The two remaining hits on the private arrays in `kabe.c` have independent
compiler evidence. Neither address is a symbol or an aligned pointer.
The checker snapshot is unchanged from 10B.9.

| Stored word | Apparent destination | Evidence |
|---|---|---|
| 0x0036E960 | 0x00647079 | The HI/LO at 0x001A1D90 selects a local 40-byte preset. Its listing emits six words and 16 bytes. The first four channels at +24 feed the three-row LBU and division loop. |
| 0x003FA4B8 | 0x00646C57 | The HI/LO at 0x0010A574 selects a terminated three-letter string. The listing emits ASCII. The next four instructions copy the bytes with LWL/LWR and SWL/SWR. |

The two retained sections match their entire unique input images and
contain no relocations. The validator replays both proofs before the
link. It requires an exact caller, a pinned listing, matching local REL
addends and intact retained bytes. The preset path includes the low-byte
switch and the delay slots of the subsequent vision tests. A repeated
literal, a relocation at the site or an overlapping map entry invalidates
the proof. A real exported target still needs a redirect.

Over 10B.9, `kabe` added four functions, 1,336 text bytes, 672 data bytes,
40 bytes of rodata, eight bytes of lit4 and 8,192 bytes of NOBITS. Omitting
it failed all five size assertions. Changing the packet field at 0x00207CAC
changed only 0x108CAC in the raw ELF and package, from 0D to 0E.

| Product in `w10ok` | SHA-256 in both clean runs |
|---|---|
| Manifest | `827aef7ca40215b74ee80622d9bc8af67bd8e5ff4f74cddf5da98430cd92207b` |
| ELF | `60a58148a1904089443ec634a9313dba3d915f2ef338995f714c9cb2d6e06a41` |
| Map | `e9dc563e0727af5eb532ab6a44e900bd63551e7cd5b95eb773a62b3fe394204c` |
| Edges | `0e254077b79140463f9946e73a4650f3db541a2540ccc28ebb77487100b73ca3` |
| Package | `5d92198f00dbdec73bf9b57ddf8b847d72cbe6ecc83a59c028c73826ca224a05` |

The two clean links reproduced retail with 264 providers (227 C and 37
C++), 2,790 functions and 722,960 text bytes (31.6348%). The independent
audit verified one RWE load, ten sections, two NOBITS ranges, 256-byte
BSS alignment and an end address of 0x00665A44. The inputs supplied 26,731
relocations. None remained. The ELF had 30,681 symbols, 528 compiler
markers and `sh_info` 27,058.

The campaign covered 64 Bucket B rows in six batches. All 38 completed
TUs entered the link. The other 26 have outstanding code, data or
integration issues. Across the ten checkpoints all 62 additions passed
real omission tests and 47 one-byte trials passed. The ledger gained
51 functions and 28,584 mapped bytes. The final checker verified 6,306
entries and reported no regressions or link conflicts. All 1,008 tests
passed without skips, CI passed and BFD reproduced 67/67 files.

## Stage 11

Each private checkpoint uses the [Stage 11 driver](../tools/tests/stage11.py)
at its own commit. The driver pins the previous manifest, checker report,
complete intermediate index and common inputs. Each previous provider
must keep its path and hash. Only additions can be excluded.

Both runs make one clean Gold reader link with empty GAS and Gold logs.
The five products match across runs and the package matches retail SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. The independent standard-library
reader and `readelf -WhlSsrn` check one RWE PT_LOAD, ten allocated sections,
NOBITS for both BSS sections, 256-byte BSS alignment, end 0x665A44, symbol
partition, compiler markers and zero output relocations. Each omission
drops just one object. Each source intervention changes one byte in
the object, raw ELF and package, preserves the map and fails both retail
comparisons. Phase 3A still uses BFD.

From the qualified checkout set `z=$PWD/local/phase3b-research/stage11`
and `export SNAP=snap1final` for the first checkpoint. Use the matching
snapshot for later waves. Run `bash "$z/link.sh" TAG` in a fresh directory
name, then `bash "$z/launch.sh" /usr/bin/python3 -IB "$z/audit.py" TAG`.
The private run directories preserve the paired hashes, audit reports,
omission diagnostics, source interventions and validation logs.

### 11.1 — 8 additions

Three words in the earlier file selector object at 0x361308, 0x36131C
and 0x361330 equal 0x130000 inside `ht_b7bit`. In `kzTD_Job_Fil_Message`
the relocated base at 0x17D914 and the multiply by ten index the
320-byte table. Two signed byte loads supply page and plate. The
branch at 0x17D97C selects one of two signed halfwords. The
[message field check](../tools/kl2lib/message_fields.py) recognises
only the aligned pair of bytes and first halfword of that record,
with no data relocation and both base relocations in the same object.
The link also needs the global definition of `htBMyuDelete` for the
call at 0x128F18.

`ht_b2sub`, `ht_b7bit`, `ht_bmyu`, `ht_boss03`, `ht_boss08`, `ht_jora`,
`ht_tat`, `ht_zako` added 444 functions and 75,416 text bytes. Both runs
reproduced retail with 272 TUs, 798,376 of 2,285,332 text bytes (34.9348%).

The audit counted 28,935 input relocations, 544 compiler markers, 30,076
symbols and `sh_info` 26,363. All 8 omissions failed without an ELF. The 8
one-byte trials passed. The checker verified 6,359 ledger entries, 1,010
tests passed without skips and BFD reproduced 67/67 files.

Private run `w1final`, manifest SHA-256
`2731dfb2d025589511b04cbd792a797adc13f3674ea7217fff6fb48c9e9e3eef`.

### 11.2 — 4 additions

All 178 functions of `ht_boss02.c` agree and the object has one
placement. The retained word at 0x3621CC looks like an interior
reference to 0x140094. Seven candidates fall in form and ground
records. The eighth, at 0x3FB730, could encode a pair of shorts
(148, 20), but no retail access proved that interpretation. The
link keeps this TU in the original slices.

`ab_file`, `ht_boss00`, `ht_boss04`, `ht_boss07` added 340 functions and
66,336 text bytes. Both runs reproduced retail with 276 TUs, 864,712 of
2,285,332 text bytes (37.8375%).

`ht_boss02` stayed out. The first failed check reported `stored interior
reference at 0x3621cc to 0x140094`.

The audit counted 30,702 input relocations, 552 compiler markers, 29,446
symbols and `sh_info` 25,660. All 4 omissions failed without an ELF. The 4
one-byte trials passed. The checker verified 6,409 ledger entries, 1,010
tests passed without skips and BFD reproduced 67/67 files.

Private run `w2`, manifest SHA-256
`4323f628a0ea4d9c3b5936bd50a91552e200dd820f2e387558a744a2445d381c`.

### 11.3 — 4 additions

This is the first mixed link with the two acceleration RTTI accessors.
The four data symbols refer to retained storage. Their definitions follow
the field stores in the retail runtime. Both Abe managers use explicit
specialisations to keep the particle pool operations between the update
and draw functions. The BG71 jump table covers seven keys with six
destinations.

`ab_elvil_c`, `ab_tsumuji_a`, `ht_bg71`, `tk_accel` added 70 functions and
21,912 text bytes. Both runs reproduced retail with 280 TUs, 886,624 of
2,285,332 text bytes (38.7963%).

The audit counted 31,093 input relocations, 560 compiler markers, 29,263
symbols and `sh_info` 25,400. All 4 omissions failed without an ELF. The 4
one-byte trials passed. The checker verified 6,423 ledger entries, 1,010
tests passed without skips and BFD reproduced 67/67 files.

Private run `w3`, manifest SHA-256
`2e7f9a7fe6d1ffc6ce67c4839949c509ce0f520b6b1580c1cd7497b16f7e98d9`.

### 11.4 — 1 addition

The retail dispatch at 0x1CAA80 reads twelve callbacks from 0x376198.
With the sine loop in place, all four recovered callbacks use the same
literal pool as the rest of the object. The 48 bytes of dispatch data
and the 76 bytes of .lit4 now come from the compiler.

`okggum00` added 14 functions and 5,340 text bytes. Both runs reproduced
retail with 281 TUs, 891,964 of 2,285,332 text bytes (39.0300%).

The audit counted 31,241 input relocations, 562 compiler markers, 29,188
symbols and `sh_info` 25,315. The omission failed without an ELF. The
one-byte trial passed. The checker verified 6,428 ledger entries, 1,010 tests
passed without skips and BFD reproduced 67/67 files.

Private run `w4`, manifest SHA-256
`5df1a3cea02d4eb34f3b4e7a795ccba2f54539e9eadbcc4451798e6b03eea4b8`.

### 11.5 — 1 addition

Shibuki A has two definitions with the same readable label. Each raw
signature occurs once in the ledger and the single text base fixes its
address before the label is checked. The provider accepts that evidence
only for placed C++ functions. Imports still need a unique mapping.
Tests cover both overloads, the wrong address, an alias and an import.

`ab_shibuki_a` added 39 functions and 11,628 text bytes. Both runs reproduced
retail with 282 TUs, 903,592 of 2,285,332 text bytes (39.5388%).

The audit counted 31,387 input relocations, 564 compiler markers, 29,042
symbols and `sh_info` 25,128. The omission failed without an ELF. The
one-byte trial passed. The checker verified 6,439 ledger entries, 1,011 tests
passed without skips and BFD reproduced 67/67 files.

Private run `w5`, manifest SHA-256
`fe5d7b8abb64d9cbbdd290daa988d438ed5c4b319660e19d5c6c04c0dc44a370`.

### 11.6 — 4 additions

Fire B, Rain A and Smoke A each supply their own particle functions.
The Zako distance, collision and pose routines complete `okzbios`.
The Smoke A conversion uses a separate VU0 header to preserve the
previous object hashes.

`ab_fire_b`, `ab_rain_a`, `ab_smoke`, `okzbios` added 162 functions and
50,376 text bytes. Both runs reproduced retail with 286 TUs, 953,968 of
2,285,332 text bytes (41.7431%).

The audit counted 32,410 input relocations, 572 compiler markers, 28,283
symbols and `sh_info` 24,236. All 4 omissions failed without an ELF. The 4
one-byte trials passed. The checker verified 6,473 ledger entries, 1,011
tests passed without skips and BFD reproduced 67/67 files.

Private run `w6`, manifest SHA-256
`2e03c42e1b9407d82406b48cc492c100d4294cda6dc202242a64901542029616`.

### 11.7 — 2 additions

Bubble A and Aura A each provide their own work-list code. Aura A
places 32 bytes of literals at 0x3F96A0 and its four-byte manager
pointer at 0x3FBE60.

`ab_aura_a`, `ab_bubble_a` added 79 functions and 24,560 text bytes. Both
runs reproduced retail with 288 TUs, 978,528 of 2,285,332 text bytes
(42.8178%).

The audit counted 32,717 input relocations, 576 compiler markers, 27,982
symbols and `sh_info` 23,856. Both omissions failed without an ELF. Both
one-byte trials passed. The checker verified 6,503 ledger entries, 1,011
tests passed without skips and BFD reproduced 67/67 files.

Private run `w7`, manifest SHA-256
`170ab53542028c690ffdcfb4188cb00740b0221c34877da11cb5019bdf8c41fb`.

### 11.8 — 1 addition

The packed message proof now follows the instruction path from the
function entry. An early return, a jump over the loads, a clobbered
row register or a transfer in a delay slot invalidates the witness.
Replaying the first seven manifests still identifies all 16 aligned
fields in the retail array. The compiler tests also check that the
same VU0 operations from the absolute value and conversion headers
are flagged when moved into the game source.

`ab_eb_mono_a` added 30 functions and 13,044 text bytes. Both runs reproduced
retail with 289 TUs, 991,572 of 2,285,332 text bytes (43.3885%).

The audit counted 32,896 input relocations, 578 compiler markers, 27,858
symbols and `sh_info` 23,699. The omission failed without an ELF. The
one-byte trial passed. The checker verified 6,512 ledger entries, 1,012 tests
passed without skips and BFD reproduced 67/67 files.

Private run `w8`, manifest SHA-256
`a84361ef83003ae545136a6ed81ce6a38366325d12a6fcd6a32e5b5bc794eba2`.

### 11.9 — 1 addition

The word at 0x3F4B30 ends a format literal. Its bytes spell `8x)`
followed by NUL, which reads as 0x297838 inside a compiled function.
The retained caller materialises the literal address 0x3F4AF8 around
a call to a wrapper. The wrapper passes it and the original value
to `sprintf`. The proof requires these instructions, a bounded printable
string with one conversion and no owned or mapped data overlapping it.
The retained Pool A method uses its address name. No C++ import rule
changed.

`ab_objfunc` added 249 functions and 35,796 text bytes. Both runs reproduced
retail with 290 TUs, 1,027,368 of 2,285,332 text bytes (44.9549%).

The audit counted 33,410 input relocations, 580 compiler markers, 27,280
symbols and `sh_info` 22,758. The omission failed without an ELF. The
one-byte trial passed. The checker verified 6,568 ledger entries, 1,013 tests
passed without skips and BFD reproduced 67/67 files.

Private run `w9`, manifest SHA-256
`385c8012d742266d702f97dd20820f5656a5e6c4e7c3a8338516598c73276c0c`.

### 11.10 — 7 additions

The Stage 8 census had 49 incompletely recorded sources. Of these,
22 have one to three clean DIFFER results after the reservation, COMMON,
assembly and error checks. This checkpoint covered the first eight.

In `nkInitTatto` the upper half at 0x226EEC addresses `actModel` at
0x64F700. Tracking the register across the call at 0x226F44 and the
copy to s0 also suggests 0x650054 at 0x226F54, inside the MFIFO buffer.
The retained scan cannot prove this is the returned pointer. The MFIFO
unit is exact but its BSS is still retained.

`hr_anmdt`, `h_movie`, `mfunc`, `nkfunc`, `objfunc`, `objnfunc`, `readfile`
added 17 functions and 1,948 text bytes. Both runs reproduced retail with 297
TUs, 1,029,316 of 2,285,332 text bytes (45.0401%).

`ab_mfifo` stayed out. The first failed check reported `ambiguous HI/LO path
at 0x226eec`.

The audit counted 33,533 input relocations, 594 compiler markers, 27,275
symbols and `sh_info` 22,721. All 7 omissions failed without an ELF. The 7
one-byte trials passed. The checker verified 6,576 ledger entries, 1,013
tests passed without skips and BFD reproduced 67/67 files.

Private run `w10`, manifest SHA-256
`e31e973e5b604ad1a7d8b0293083410ce5aa9e9c078b9f8aed6d5b34d5be9363`.

### 11.11 — 6 additions

The two Harada lookups agree on 90 scene IDs. The audio table fills the
720 bytes before the scene pairs, including the trailing zero records.
The isolated audio unit cannot identify its unreferenced small data.
The full core includes `hGameMain`, whose load at 0x1680C8 identifies
the four-byte `hrpt_sbgm` object at 0x3FA704.

`ab_objtest`, `hr_pbgm`, `hr_pflag`, `gmiss`, `okinit`, `berny` added 41
functions and 11,880 text bytes. Both runs reproduced retail with 303 TUs,
1,041,196 of 2,285,332 text bytes (45.5599%).

The audit counted 33,970 input relocations, 606 compiler markers, 27,093
symbols and `sh_info` 22,513. All 6 omissions failed without an ELF. The 6
one-byte trials passed. The checker verified 6,585 ledger entries, 1,013
tests passed without skips and BFD reproduced 67/67 files.

Private run `w11`, manifest SHA-256
`66bf60f782e8093e36644ce9a866bc080429b2c1a71f3f1c53c4fe67de1c2963`.

### 11.12 — 1 addition

The menu stores two string pointers in small data. Its two `.rel.sdata`
entries use the same aligned, unique R_MIPS_32 checks as the other
pointer sections. The resulting words at 0x3FA734 and 0x3FA738 must
resolve to the strings at 0x3EB030 and 0x3EB040. The message table
proof now follows a conditional branch only when it tests a call
result or a global load. A branch on a known table address can skip
the loads. The stricter proof retained all 16 fields in each earlier
Stage 11 manifest.

Two fully matched sources lack link proofs. In `game`, the first two
small BSS timers at 0x3FC460 and 0x3FC464 have no references. The
reference to the following buffer cannot establish either timer.
In `hr_obcon2`, the command word at 0x335C88 equals 0x2D0000, inside
`AbSys::Update`. The 0x307 handler passes the command to
`hr_strt_check`, which compares its unsigned distance at offset 8.
The link would need to prove the path from the scene table through
the object state to that comparison. The control runner rejected the
initial trial list containing this excluded object. The final list
covers only the admitted menu.

`hrmenu` added 2 functions and 1,712 text bytes. Both runs reproduced retail
with 304 TUs, 1,042,908 of 2,285,332 text bytes (45.6349%).

The audit counted 34,109 input relocations, 608 compiler markers, 27,063
symbols and `sh_info` 22,483. The omission failed without an ELF. The
one-byte trial passed. The checker verified 6,593 ledger entries, 1,013 tests
passed without skips and BFD reproduced 67/67 files.

Private run `w12`, manifest SHA-256
`5e86de2428501e3b4f8d2b460728093635aff0b94c5d32b937d03e08a8b10d7b`.

## Risks, limitations and open maintainer decisions

| Decision | Options and recommendation |
|---|---|
| Object identity | Keep original checker bytes. The private input view is qualified only for the documented scope. A different linker or input set needs its own checks. |
| Further integration | The stage 8 preflight blocked the current HT pair. Both dependent links remain untested. |
| Record and review | Manual script, small tracked record or campaign database. **One reviewed record** with evidence references, local run hashes and independent map review by the maintainer or delegate. Reapprove on changed inputs. Keep private bytes out of Git. |
| Environment | Use a host with the documented pins or reproduce the isolated package view. **Require verified pins either way.** No implicit download, installation, default-distro change or CI claim. |

Open limits include historical compiler identity beyond the measured set, stripped retail
bindings, unknown original TU boundaries and indirect references. All mixed packages remain private experiments.
Runtime behavior, emulator, hardware and external project results remain unverified.

## Evidence and reproducible commands

Run from the root on Linux/WSL with the [documented pins](toolchain.md). For this machine
use `wsl.exe -d Ubuntu-24.04 --cd F:\Projects\klonoa2_decomp`. Local evidence is ignored
and private. For a repeat, use a fresh subdirectory under the research directory. `clean` applies only to the five
normal generated outputs. The recorded first build started empty. The private README gives the isolated invocation.

```bash
set -eu
mkdir -p local/phase3b-research
d=$(mktemp -d local/phase3b-research/repeat.XXXXXX)
py=~/.cache/kl2/venv/bin/python
python3 tools/kl2.py verify
python3 tools/kl2.py progress
python3 tools/kl2.py check --all --json > "$d/check.json" 2> "$d/check.err" || test "$?" = 1
"$py" -m pytest tools/tests -rs
b=local/phase3a/build
for i in 1 2; do
    python3 tools/kl2build.py extract
    python3 tools/kl2build.py clean
    python3 tools/kl2build.py build
    python3 tools/kl2build.py validate
    sha256sum local/phase3a/split/* "$b"/* > "$d/$i.sha256"
    cmp -i 4096 -n $((0x2fc188)) "$b/linked.elf" game/SLUS_201.51
    cmp "$b/SLUS_201.51" game/SLUS_201.51
    for f in game/SLUS_201.51 "$b/linked.elf" "$b/SLUS_201.51"; do
        readelf -WhlS "$f"
        head -c $((0x2fd188)) "$f" | tail -c +4097 | sha1sum
        sha1sum "$f"
    done
done
cmp "$d/1.sha256" "$d/2.sha256"
python3 tools/kl2.py check --all --json > "$d/recheck.json" 2> "$d/recheck.err" || test "$?" = 1
python3 tools/kl2.py compare "$d/check.json" "$d/recheck.json"
cmp "$d/check.json" "$d/recheck.json"
wc -c "$d/"*.err
```

Minimal reproduction after the checker, independent of the private analysis scripts.
Expect the final command to fail at local index 6. The tiny assembly is synthetic.

```bash
o=$("$py" -c 'import json,sys; print(next(r["object"] for r in json.load(open(sys.argv[1])) if r["source"]=="src/nakano/drawof.c"))' "$d/check.json")
readelf -WhSsr -x .reginfo "$o"
printf '%s\n' '.section .part.text,"ax"' '.globl L00100008' '.space 8' 'L00100008:' '.space 8' > "$d/tiny.s"
/usr/bin/mips-linux-gnu-as -EL -march=r5900 -mabi=eabi -mgp64 -mno-fix-r5900 --fatal-warnings -o "$d/tiny.o" "$d/tiny.s"
/usr/bin/mips-linux-gnu-ld.bfd -m elf32ltsmip -EL -z max-page-size=4096 --fatal-warnings \
    -T local/phase3a/split/retail.ld -Map="$d/tiny.map" -o "$d/tiny.elf" "$d/tiny.o" "$o"
```

Private `local/phase3b-research/README.md` indexes the environment and exact reruns.
`baseline.log` and `*.readelf` cover 3A. `inventory.py`, `objects.json` and `summary.tsv`
cover all TUs. `detail.py`, `extra.py` and `samples/` capture actual objects, callers
and addends. `sweep.py` produces `bfd.tsv` and `modern.tsv`. `probes.sh`, `variants.sh`
and `ascompare.sh` retain diagnostic maps and ELF reports in `bench/`. See `one-label.log` for the single-line control. None is a build dependency.

## Stage 12

Each checkpoint uses the [private driver](../tools/tests/stage12.py)
at its own commit. It pins both the preceding manifest and the complete
new checker inputs. An object whose digest changes must appear in the
explicit change set, keep its path and qualify again. Only unchanged
providers supply prior evidence for data imports. Reservations apply to
both sets. The default rule for earlier checkpoints still rejects changes.

The 25 checkpoints completed 105 omissions and 105 causal trials,
including requalification of changed objects. Gold gained 47 providers
over 11.12. All 25 BFD runs reproduced the retail executable. The two
boundary batches changed only `text.s`, `text.o` and `linked.elf` in the
67-file BFD inventory. Each new inventory was reproduced independently
before use. The original reference remains unchanged. The final two
runs of Gold and the BFD package each have SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

### 12.1 — 27 additions and 18 replacements

Replaying 11.12 with its original source and object snapshot reproduced
the 304-provider manifest in both runs. The integrated checkout retains
283 identical objects. Of the other 21, all except `ab_kazedama_c`,
`ab_object` and `ab_util` qualified again, including `taka_mem` and
`tk_moviesound`. The three exceptions each imply two text bases. Of 29
rows marked PASS in the candidate list, `klohit2` lacks an unflagged ledger
entry for `sbHeroKabeCheck` and `vtwavemain` lacks a unique HI/LO proof at
0x22A954. The other 27 joined the link.

Both Gold reader runs matched retail and each other. The independent ELF
audit found 328 providers, 34,780 input relocations, 656 compiler markers
and 1,057,548 linked text bytes (46.2755%). All 45 omissions failed without
an ELF. Each private source intervention first reproduced the checker
triple and then changed only the predicted word in both ELF and package.
39 changed one byte, six changed multiple bytes within one word, including
the empty functions. All maps were stable and both comparisons rejected
each mutant. BFD reproduced 67/67 files and 1,014 tests passed without skips.

Private run `stage12/w1`, snapshot `baseline`, manifest SHA-256
`ec610567bf1f96a614a0f48c9817511c3f584845e0b69bca9463d0180b4c54f5`.

### 12.2 — 4 additions and 2 replacements

All eleven 8-byte copies of `abRotTransPers` encode 080B6666 00000000.
Only their common target at 0x2D9998 contains the 160-byte projection
body. Both maps now give the tails address names. The 58 Taka type
initialisers load their descriptor, pass a length-prefixed name and,
for single inheritance, call the matching base initialiser. Stores at
0x31DB98 and 0x31DBB8 establish 12 and 8 bytes respectively. The full
map gained 54 descriptors and 58 NUL-terminated names. The Taka RTTI
header follows these stores. The call at 0x2FB798 supplies four row
pointers and an index to CWave. All three isolated comparisons against
the previous input set preserved the 6,854 matches and all other results.

Eight detached worktrees supplied ten new ledger entries (768 mapped
bytes). The four new providers are Blur, Flash, MoveGim and Screen.
The two replacements are Bezier and TkEffect. PartMan and PP1306
still imply multiple text bases. All six source trials changed a single
byte of a type name.

The independent audit counted 332 providers and 1,066,052 text bytes (46.6476%).
Both Gold runs matched retail. All 6 omissions and 6 source trials passed.
The checker verified 6,864 functions and 1,014 tests passed without skips.

Private run `stage12/w2`, snapshot `snap2`, manifest SHA-256
`83ddea4e23b2e2295cf2b2e50739626bfd2030dec39e813a596795e519bd4c13`.

### 12.3 — 0 additions and 2 replacements

Each tail jumps to 0x2D9998 with a nop delay slot. The callee loads
the matrix through a1 and the source through a2 and stores the result
through a0. Bubble A and Flaer gained their final jumps. The other six
objects still have gaps or an unmatched body. Moving the outer product
in Tool after packet setup restores its order but leaves earlier gaps.
Both interventions changed one byte. BFD reproduced 67/67 files.

The independent audit counted 332 providers and 1,066,076 text bytes (46.6486%).
Both Gold runs matched retail. All 2 omissions and 2 source trials passed.
The checker verified 6,872 functions and 1,014 tests passed without skips.

Private run `stage12/w3`, snapshot `snap3`, manifest SHA-256
`f731eaa509e503e394ea626158595eea4ce1a0fe6188e8216d3512e2c5dd4e9b`.

### 12.4 — 1 additions and 1 replacements

At 0x2967A4 the packet send returns and restores the stack. After a
padding word, 0x2967B0 starts the same pointer setup as 0x249AB8.
Separating those routines and recovering the 0x2967D0 projection tail
closed Object. The other 36 splits likewise follow returns or tail
jumps with their delay slots. No conditional branch crosses a split.
The full map now has 8,674 functions.

Pool clears, loads and stores the word at gp-0x20B4 (0x2A2368,
0x2A2DF8 and 0x2A2E14). Jetimo loads gp-0x2128 at 0x2800D4 and
0x2800F0. The Laser setup and both draws form 0x64F800 from 0x65
and -0x800 at 0x28E7C8, 0x28EA6C and 0x29012C. The map records the
address without assuming the full size of that object.

The Phase 3A splitter gained exactly 37 labels. Relative to 12.3,
only text.s, text.o and the unpackaged linked.elf changed. Two fresh
BFD runs reproduced all 67 files and the original retail SHA-1.
The Stage 12 driver pins the resulting control object from 12.4.
Earlier drivers retain the prior hash. Both source trials changed
one byte in the linked image.

The independent audit counted 333 providers and 1,073,096 text bytes (46.9558%).
Both Gold runs matched retail. All 2 omissions and 2 source trials passed.
The checker verified 6,884 functions and 1,014 tests passed without skips.

Private run `stage12/w4`, snapshot `snap4`, manifest SHA-256
`bd8128c5df500df2c7c653e6b5476a7e48eb8850ba29d7c7a9608ad4f6f44526`.

### 12.5 — 0 additions and 3 replacements

The first TakaEff, 2DE630 and PP2700 trials placed RTTI strings at
incompatible offsets relative to their switch tables. Radio emitted
the additional name `10RadioState`. References to the independently
mapped names restored every previous result. The map supplies only
the addresses. The retained assembly still supplies those strings.
Flame, PP2601 and LoadPlate each expanded their linked range. All three
one-byte controls passed and BFD repeated all 67 post-split outputs.

The independent audit counted 333 providers and 1,073,492 text bytes (46.9731%).
Both Gold runs matched retail. All 3 omissions and 3 source trials passed.
The checker verified 6,906 functions and 1,014 tests passed without skips.

Private run `stage12/w5`, snapshot `snap5`, manifest SHA-256
`77cb9f9989f4b1231eac6f2afbd9263666888cb3b93a85d69c02f0dd668b6201`.

### 12.6 — 0 additions and 4 replacements

The first global checks exposed C++ linkage on sceVu0UnitMatrix
in PP0105 and Ssmk. Both now include the existing libvu0 declarations
with C linkage, as Radio does. The final check emitted no diagnostics.
All four expanded providers passed single-byte string controls.
BFD reproduced the 67 pinned outputs.

The independent audit counted 333 providers and 1,074,112 text bytes (47.0003%).
Both Gold runs matched retail. All 4 omissions and 4 source trials passed.
The checker verified 6,930 functions and 1,014 tests passed without skips.

Private run `stage12/w6`, snapshot `snap6`, manifest SHA-256
`1b12949577d6a5d67a8f0403d8189ff47e1bc1c6c871f35a1618d474fcfe4f88`.

### 12.7 — 3 additions and 0 replacements

Radio's update uses a particle array at +0x810 and passes the vector
at +0x2040. A local view of the fields avoids introducing a second
polymorphic class and its spurious name. Two direct array casts
changed the update loop. The field view and original names gave
one text base and one string placement. The seven units added 27
exact functions. Single-byte controls passed on all three admissions.

Of twelve further single-base inputs, LensFlaer and Mcard passed.
KitWaveMain referenced .reginfo. Obcon2, Okzwk02, Boss02 and MapV
had stored values without complete relocation evidence. Object,
Tatto, MFIFO, Vu1Dump and GimTest2 had ambiguous address formation
or targets. The manifest retains each first failure. BFD matched
all 67 files.

The independent audit counted 336 providers and 1,079,864 text bytes (47.2520%).
Both Gold runs matched retail. All 3 omissions and 3 source trials passed.
The checker verified 6,957 functions and 1,014 tests passed without skips.

Private run `stage12/w7`, snapshot `snap7`, manifest SHA-256
`351d6e600865866e3cf539850cd4ea8d2f13c6e2fdfedb406c3c1c7d2010aef9`.

### 12.8 — 2 additions and 3 replacements

The isolated table check matched the entire 12.7 result set. The
twenty hr_init_obcon loads at 0x10E710 through 0x10EB94 select the
arrays in hr_obcon2.c. Each count, command pointer, scene and flag
agreed with retail. The first entry at 0x335B08 is hr_psw_0100.
The earlier sizes omitted the count word. The front C recovery
supplied the scene data and external declarations in hr_obcon.c.

The rows at 0x350A20 and 0x3760C8 select the menu or sample pairs
at 0x3547B0, 0x3553F0 and 0x395020. The slot at 0x375BB8 actually
points at attack data, as mfunc.c already records. No htFuncTbl
alias was added. The 16 halfword writes in 0x22C028 identify the
32-byte palette at 0x3BC2A0. At 0x22AA74 the end address 0x3EA3D0
and 0x3E9C00 determine the particle transfer size. Three vtInitFire
attempts still lacked the nop at +0x1F4 before the second epilogue.
The affected branch and shifted words remain private in r8b/d/f.

All five linked changes passed individual omission and source trials.
The two dispatch controls changed two bytes each, the particle control
four, and the remaining two controls one each.

The independent audit counted 338 providers and 1,086,080 text bytes (47.5239%).
Both Gold runs matched retail. All 5 omissions and 5 source trials passed.
The checker verified 6,965 functions and 1,014 tests passed without skips.

Private run `stage12/w8`, snapshot `snap8`, manifest SHA-256
`411a4087ae85f706a87fe9e9cdadd38e4d1a0d2ebc6c3346e73ed9bfd5ed596f`.

### 12.9 — 1 addition and 0 replacements

The isolated SDK addition changed no results. The four matrices
load into vf16 through vf31 at 0x111F70. At 0x111FB8 the vertex
blend ends with three VU cycles and the output store. Both C
operations passed the STABS origin check. The camera object passed
its omission and one-byte source control. BFD matched all 67 files.

The separate C++ xyz blend at 0x2898FC and 0x289928 preserved w
but the compiler reported the closing line of its multiline block.
The closest private draft differed at 15 words. OkfGetDis ends
with the first half of the constant load for oktest in its return
delay slot. The TakiB wrapper matched alone but lacked its C++
method provider in the full check. None of these drafts was admitted.

The independent audit counted 339 providers and 1,090,748 text bytes (47.7282%).
Both Gold runs matched retail. The omission and source trial both passed.
The checker verified 6,971 functions and 1,014 tests passed without skips.

Private run `stage12/w9`, snapshot `snap9`, manifest SHA-256
`bf2e368192a1777a29b85934a075e89de4285a542fff99a5420258189d95b229`.

### 12.10 — 1 addition and 2 replacements

For each of 51 newly separated helpers the preceding return or
tail transfer has a complete delay slot. No local branch crosses
the cut. The isolated snapshot retained all 6,971 ledger entries
and the entire 12.9 result set. The Abe switch initialisers also
establish nine descriptors and their nine length-prefixed names,
including the parent at 0x3FC8B8. These additions use the full map.

The only changes to Phase 3A assembly were those 51 labels. The
updated text object and linked ELF carry the extra symbols. Two
independent builds agreed on all 67 files and the retail image.
The driver pins the new text object starting at 12.10. Earlier
controls remain under their original digests.

The eight detached trials recovered 30 packet, projection, sound
and deallocation functions. All three linked changes passed source
and omission trials. The five other units retain internal gaps.

The independent audit counted 340 providers and 1,098,608 text bytes (48.0721%).
Both Gold runs matched retail. All 3 omissions and 3 source trials passed.
The checker verified 7,001 functions and 1,014 tests passed without skips.

Private run `stage12/w10`, snapshot `snap10`, manifest SHA-256
`dad3359b4902fa13369061d37402776fbd4ef390b9bdd9fd04a039bf32658656`.

### 12.11 — 1 addition and 0 replacements

Retail repeats the particle-storage reset and reservation loops.
The slot increments and allocation sizes distinguish the layouts.
ElvilD has the same vector construction as its ElvilC counterpart.
The two KiryuA elements match the construction in the 0x40-byte
PoolA monitor. The tool object passed its omission and one-byte
source control. All 67 BFD outputs agreed with the post-split build.

HamonA reached eight differing words in the creator at 0x270530.
The halfword assignments, packet callback and scale stores still
schedule differently. This draft remains private.

The independent audit counted 341 providers and 1,105,600 text bytes (48.3781%).
Both Gold runs matched retail. The omission and source trial both passed.
The checker verified 7,022 functions and 1,014 tests passed without skips.

Private run `stage12/w11`, snapshot `snap11`, manifest SHA-256
`56d62cb127fb63bb2718629a5bc195bd397c57d2e0c00ae59b43c730c2c220a9`.

### 12.12 — 0 additions and 0 replacements

The retail copies use different increments for AuraC, BosshitA,
BuppyB, BuppyStoneA, HanabiB, HoushiA and KazeA. The Init unit
has two 0x30-byte variants and one 0x40-byte variant. Each matched
from source, including construction of the two Houshi elements.
No provider changed, so there were no new omissions or source
mutations. Both Gold images matched and BFD reproduced all 67 files.

The independent audit counted 341 providers and 1,105,600 text bytes (48.3781%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,042 functions and 1,014 tests passed without skips.

Private run `stage12/w12`, snapshot `snap12`, manifest SHA-256
`ced0d69b895a0f2e6f0cb1f084826af87252435efd8cfe845640cdef6116a040`.

### 12.13 — 2 additions and 3 replacements

The six words at 0x3BCF80 pair the same member-pointer prefix
with the three recovered container handlers. The return at
0x2CFB58 uses gp minus 0x1880, identifying 0x3FC7F0 without
assuming the size of that object. Both labels passed an isolated
comparison before use. Four leading float arguments to the Houshi
effect reproduce all three event call schedules. The menu's
function table was identified in the earlier C table batch.

All five omissions and single-byte controls passed. The dispatch
control changes the initial state in one handler. BFD reproduced
all 67 files.

The independent audit counted 343 providers and 1,108,064 text bytes (48.4859%).
Both Gold runs matched retail. All 5 omissions and 5 source trials passed.
The checker verified 7,090 functions and 1,014 tests passed without skips.

Private run `stage12/w13`, snapshot `snap13`, manifest SHA-256
`72a08d60fe52de752e6d840cd5e0c7af5db4a399dcb0dd9d2fbaada561b2af3a`.

### 12.14 — 0 additions and 1 replacement

The hit lookup selects a column using the XZ grid and then a Y
cell. The adjacent diagnostic at 0x102F10 still differs in address
calculation. The Houshi definition and all four calls agree with
five leading floats before the count and colour. The ShibukiC
emitter computes the three random offsets before writing scratchpad
memory. The cursor copy preserves the sequence of stack stores.

The two Hato functions reproduce the target rotation and Myu
deletion loop. The gate update and empty constructor match in
ab_effect.cc. The closest screen flush draft differs by 15 words.
Two BossMan functions matched instructions but their literal and
read-only bases conflict with the rest of the unit. Both drafts
remain private. BFD reproduced 67 of 67 files.

The independent audit counted 343 providers and 1,108,064 text bytes (48.4859%).
Both Gold runs matched retail. The omission and source trial both passed.
The checker verified 7,096 functions and 1,014 tests passed without skips.

Private run `stage12/w14`, snapshot `snap14`, manifest SHA-256
`120fc942f60820e63dcc68b08ba627c5ea58cb9865c182e5e00dd6e8656cbf81`.

### 12.15 — 6 additions and 0 replacements

Explicit specialisations place the ElvilA and ShibukiC particle
helpers in retail order. ShibukiC also puts creation, initialisation
and emission before drawing. The camera table at 0x366348 holds
six 32-byte records including the terminal flag 128. The viewer
table at 0x3BAD40 begins with 0, 10 and 20. All 48 floats agree.

MainFuncTbl at 0x3BA090 includes Tornado and Title before the
dispatcher. The three menu records at 0x3BA0B8 precede the two
callbacks at 0x3BA0E8. Their six pointers select the short strings
at 0x3FBD48 through 0x3FBD70. All six omissions and six one-byte
controls passed. BFD reproduced all 67 outputs.

The independent audit counted 349 providers and 1,144,056 text bytes (50.0608%).
Both Gold runs matched retail. All 6 omissions and 6 source trials passed.
The checker verified 7,096 functions and 1,014 tests passed without skips.

Private run `stage12/w15`, snapshot `snap15`, manifest SHA-256
`c77dc758595d122d25e61647eea6a7b66efb1b8d354cc383c30b210b68c73b24`.

### 12.16 — 0 additions and 0 replacements

The shared declaration passed its own full comparison before use.
The loops at 0x242418 and 0x248820 reset the count at +0x28,
traverse the list from +0x18 and pass the command at +0x30.
The stride of each first step and both calls to Next agree with
the existing draw types. Three Houshi callbacks, the Ougu pool
helpers and seven more callbacks matched. Gold A and B matched
retail. No admissions or replacements needed controls. BFD
reproduced all 67 outputs.

The independent audit counted 349 providers and 1,144,056 text bytes (50.0608%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,108 functions and 1,014 tests passed without skips.

Private run `stage12/w16`, snapshot `snap16`, manifest SHA-256
`4265aac1fc58a59335bb48e11380c51f35650c8db638b10997cce29c8e2a2985`.

### 12.17 — 0 additions and 0 replacements

The SDK declarations passed a separate comparison with unchanged
function results. The ray projection at 0x1AFB70 uses vftoi4.xyz
followed by vftoi0.zw. The state and matrix loads at 0x214520,
0x214558 and 0x214570 use vf7 through vf31. The four-matrix load
reuses the envelope helper. The checker still rejected the eleven
older flagged functions in those files at record time.

The clip mask at 0x101858 moved into the return delay slot. The
random seed at 0x1B4DD8 used v0 in place of a2. The particle draw
at 0x2F1880 kept two constants in saved FP registers, with 196
different words in the last three checks. Removing the existing
fixed register from __cos reversed the two exports at 0x20ABF0
and 0x20ABF4. These trials stayed private. BFD reproduced all
67 files and both experimental images matched retail.

The independent audit counted 349 providers and 1,144,056 text bytes (50.0608%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,112 functions and 1,014 tests passed without skips.

Private run `stage12/w17`, snapshot `snap17`, manifest SHA-256
`111944ef748b9aeba7efa699d4f37e114ec9aa034e1dd8d1e7ce0a0ca62ca643`.

### 12.18 — 0 additions and 4 replacements

The accessors at 0x2DE2C0, 0x2DE2C8, 0x2DE2D8 and 0x2DE2E0
confirm the UID, type and work fields. The header comparison
preserved all existing results. In the private smoke B trial the
0.1 argument forced a call with a saved return address instead
of a tail jump at 0x2C87E8. The first cosine helper restored
export order but produced a redundant scalar transfer. Both
trials stayed out of the ledger.

The independent audit counted 349 providers and 1,144,056 text bytes (50.0608%).
Both Gold runs matched retail. All 4 omissions and 4 source trials passed.
The checker verified 7,122 functions and 1,014 tests passed without skips.

Private run `stage12/w18`, snapshot `snap18`, manifest SHA-256
`dd2c6c6d2810b208641236e0c7ebb76e20934c7db4f3ad6a9ec09d1f9376d2c9`.

### 12.19 — 0 additions and 7 replacements

The 104-byte __cos at 0x20AB98 still matches. A tied operand
gave the right bytes but the compiler attributed the final VU0
transfer to the caller. After a separate header comparison, the
SDK helper consumes the FP value and releases the a2 temporary.
STABS now attributes that transfer to the helper. No flag was
added. The existing LinerInterPolateMatrixBuff flag still blocks
that function at record time.

The seven jumps at 0x23DD68, 0x252480, 0x25AC88, 0x26F890,
0x27F228, 0x2ACBE0 and 0x2AEE70 target 0x2D9998 and have
empty delay slots. All seven placements stayed single-base.

The independent audit counted 349 providers and 1,144,140 text bytes (50.0645%).
Both Gold runs matched retail. All 7 omissions and 7 source trials passed.
The checker verified 7,129 functions and 1,014 tests passed without skips.

Private run `stage12/w19`, snapshot `snap19`, manifest SHA-256
`baed4f59900926fb660bf6ef9fe36e85ed91e000935d8207977522feb24d62c0`.

### 12.20 — 0 additions and 5 replacements

The eight rotation wrappers target 0x2D9998. BossHit A also
calls sceVu0OuterProduct at 0x304B78. All nine have a single jump
and an empty delay slot. The Shibuki A and C, Shougrd A, Sonic A
and Tsumuji A ranges now include these calls. Aura C, BossHit A
and BuppyStone A still need intervening functions or ordering
work. BFD repeated all 67 files.

The independent audit counted 349 providers and 1,144,200 text bytes (50.0671%).
Both Gold runs matched retail. All 5 omissions and 5 source trials passed.
The checker verified 7,138 functions and 1,014 tests passed without skips.

Private run `stage12/w20`, snapshot `snap20`, manifest SHA-256
`cb72a1fcd13ebfb5efb8cd9f9385b4221dd2c2e5b4afb9ceee9c0196681ac0da`.

### 12.21 — 0 additions and 0 replacements

The Kaze reserve loop at 0x285508 needs a separate boolean
before the first list test. The compiler can then reuse the first
iterator slot and keep the 0x60-byte stack frame. All 208 bytes
match. Three Itemptcl zoom expressions assigned the 0.75 and 0.25
constants to opposite registers. The initialiser stayed private.

Eight calls now reach 0x2D9998. None of the eight translation
units passed the whole-object checks. BFD repeated all 67 files.

The independent audit counted 349 providers and 1,144,200 text bytes (50.0671%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,147 functions and 1,014 tests passed without skips.

Private run `stage12/w21`, snapshot `snap21`, manifest SHA-256
`9805d61792a62680dbc5c0b1f9b4f853f1a02afbfe0edfab006b4254cb699e30`.

### 12.22 — 0 additions and 0 replacements

Shibuki B uses the same cursor lifetime as Kaze. Creation, both
setters and the 0xE0-stride search now match. The object flag
is at +0xB0. The shadow copy at 0x2B4368 stopped after three
identical results with a store and address calculation reversed.
Pool A already has an outer product at 0x2A6898. Ownership of
the second copy at 0x2A7A88 remains open.

The first detached Reflection results were exact individually.
The provisional link lost 1,352 bytes. The repeated gates without
those two changes preserved all 349 inputs and the BFD baseline.

The independent audit counted 349 providers and 1,144,200 text bytes (50.0671%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,156 functions and 1,014 tests passed without skips.

Private run `stage12/w22`, snapshot `snap22`, manifest SHA-256
`4703588be32d7909cb0ed6fb91d58f0474997da9acc7297a114fc4f649670bd8`.

### 12.23 — 1 addition and 0 replacements

The command at 0x335C80 has a 32-bit relocation from the
counted scene descriptor. Its +8 distance equals a code address.
The compiler objects now have to prove the scene pair, factory
case, object setter and callback dispatch before the route proof
can classify this word in compiled data. At 0x3FA518 the two
signed flag IDs occupy one word. The GP-relative reference, array
extent, call count, signed load and two-byte stride prove their
use. A private run with only the first proof stopped at this pair.
The two synthetic tests also reject missing relocations, altered
reads, counts, bounds and conflicting pointer fields.

The Bachi loop exits after the fourth copy. The plate waits when
its delay is zero and line allocation returns a second GetLine
result. Hamon stopped at six different words on three repeats.
The barrier alpha and Elmes setup still conflict with the
surrounding literal placements. Those drafts stayed private.

The independent audit counted 350 providers and 1,147,300 text bytes (50.2028%).
Both Gold runs matched retail. The omission and source trial both passed.
The checker verified 7,159 functions and 1,016 tests passed without skips.

Private run `stage12/w23`, snapshot `snap23`, manifest SHA-256
`6facf9fa72a0ca5e753ab9e092708ee66974abe1f151e7983504b03dad32bed4`.

### 12.24 — 1 addition and 0 replacements

The demo names ab_vu0.cc for both 0x2D9998 and 0x2D9A38. In retail
the matrix product and perspective divide also occur at 0x2D9AD0.
The stores distinguish fixed, floating and dual output. All three
use the original map identities. EE-word operands preserve the
constant order. EE g++ attributes a multiline asm statement to its
closing line, so each SDK statement occupies one physical line.
The paired load keeps both operands live. The first byte-equal draft
was flagged and rejected. The final checker sees no flags on these
functions. Full snapshots projection24, reserve24, stabs24 and pair24
preserved all 7,159 previous ledger results.

Buppy B and Shizuku A use the same storage search as Kaze A. Both
new emission paths match but the two objects still span gaps. The
Pool A setter requires the missing C++ InitByPosiNormal at 0x2A2500.
The Shibuki B thunk target at 0x2B8620 is ambiguous. In Rikristone
the colour literal conflicts by four bytes with another placement
and the scratchpad pass differs by 26 words. These drafts stayed private.

The independent audit counted 351 providers and 1,147,772 text bytes (50.2234%).
Both Gold runs matched retail. The omission and source trial both passed.
The checker verified 7,164 functions and 1,016 tests passed without skips.

Private run `stage12/w24`, snapshot `snap24`, manifest SHA-256
`c5ff964d42f03cff536a0200923c660e7db12ca6eb3fc57e9d109856d7693342`.

### 12.25 — 0 additions and 0 replacements

The retail loop at 0x24AEB0 stops when the search fails. Its
lifetime adjustment uses the original random count. Elvil D instead
decrements life only after a successful spawn at 0x25B900. Hanabi A
sums the update results at 0x273920. The Shibuki B traversals at
0x2B8F48 and 0x2B9060 use a local packet. The latter copies the
position at +0x50 before passing it to the Shibuki A routine.
Kaze A reused the shared reservation loop without changing its bytes.

All five inputs failed the single-base check. The rejected BossLight
draft at 0x243C48 still differs by nine words. Its literal base at
0x3F973C conflicts with 0x3F9718 in the existing initialiser and
update. Recover the nine intervening float literals from the packet
and setup code before retrying. No padding or substitute data was added.

The independent audit counted 351 providers and 1,147,772 text bytes (50.2234%).
Both Gold runs matched retail. No new provider needed an omission or source trial.
The checker verified 7,169 functions and 1,016 tests passed without skips.

Private run `stage12/w25`, snapshot `snap25`, manifest SHA-256
`ab9b9e86c06f8ac95696e11fbcaf9223cc9793d8ad6747a30ddcc513cf7b7768`.

## Stage 13A

Three waves retained all 351 providers from 12.25 and added ten.
The integrated replay requalified seven objects that changed since
12.25. Both runs used the same 361 providers as the standalone 13A
link. None of the 14 reserved TUs entered either link.

The 360 text providers contributed 1,173,720 of 2,285,332 bytes of
`.text` (51.3588%), up 25,948 bytes. `ht_gblpara.c` supplied data only.
The two manifests, ELFs, maps, edge lists and packages were identical.
Both packages matched retail byte for byte. Gold remains experimental.
Phase 3A BFD reproduced all 67 reference files and remains the only
operational build.

Private integrated manifest SHA-256
`7052b33ac6b47d9ed0cd80b559bc7e1070b5fc1997976f3870b079bad1603b63`.

## Stage 14A

Five waves retained all 361 Stage 13 providers and added seven.
`ab_shizuku_a.cc`, `kitfirecpu.c` and `hr_main.c` passed together.
Correcting the shadow symbol in both maps closed the gap in `ht_bcommon.c`.
The remaining waves qualified `ht_boss02.c`, `ab_mfifo.cc` and `take/object.c`
with checks for retained data, address formation across calls and scalar
values. The standalone link reached 1,289,712 of 2,285,332 text bytes
(56.4343%) across 368 providers.

The integrated replay requalified five changed objects. Only `okmmis00.c`
changed size. Stage 14C added a 2,696-byte function and four bytes of
internal padding, taking its text from 340 to 3,040 bytes. Summing the
367 text providers gives 1,292,412 bytes (56.5525%). The four bytes of
`.sdata` from `ht_gblpara.c` stay outside this sum.

Both runs used the same 368 providers and excluded all 14 reserved TUs.
Their manifests, ELFs, maps, edge lists and packages were identical.
Both packages matched `SLUS_201.51` byte for byte. Gold remains experimental.
Phase 3A BFD reproduced all 67 reference files and remains the only
operational build.

Private integrated manifest SHA-256
`4224bdac699ddeef21cd20fcacb46d268ba5990f81f70cf2307893b0b18e4703`.

## Stage 15A

Nine providers joined the experimental Gold link on the Stage 14 baseline
(`ae22fbf`): `ab_aura_c`, `ab_buppy_b`, `ab_core_a`, `ab_effect`, `ab_laser_a`,
`cpad`, `tatto`, `tk_mirror` and `vu1dump`. The provider count rose from 368
to 377. Compiled `.text` grew from 1,292,412 to 1,354,504 bytes (+62,092),
or 59.2695% of 2,285,332 bytes. All 14 reserved TUs stayed out.

Both links reproduced retail. Omitting each new provider in turn exposed
the expected missing contributions (9/9). Each one-byte control changed
only the predicted output byte (9/9). All 1,054 tests passed without
skips and `verify` confirmed all 7,255 ledger entries. Phase 3A BFD
remains operational with all 67 files matching retail.

## Stage 16A

Starting from `92847fa`, both experimental Gold `--reader` links retained all
377 Stage 15A providers and excluded all 14 reserved TUs. Nine whole objects
brought 246 already verified functions into the link, adding 92,364 bytes.
The Gold maps show 385 non-empty `.text` contributions totalling 1,446,868
of 2,285,332 bytes (63.3111%). `ht_gblpara.c` still supplies only four bytes
of `.sdata`.

| New provider | Text base | Functions | Input `.text` bytes |
|---|---:|---:|---:|
| `src/abe/ab_bosshit_a.cc` | 0x00240BB8 | 27 | 10,584 |
| `src/abe/ab_buppystone_a.cc` | 0x0024A180 | 19 | 8,664 |
| `src/abe/ab_kiryu_a.cc` | 0x0028B3F8 | 26 | 10,600 |
| `src/abe/ab_elvil_d.cc` | 0x0025AC90 | 18 | 8,200 |
| `src/abe/ab_kaze_a.cc` | 0x002841B8 | 23 | 10,448 |
| `src/abe/ab_hanabi_a.cc` | 0x00272720 | 21 | 10,088 |
| `src/okanoyo/okbman.c` | 0x001BBAD0 | 34 | 9,908 |
| `src/abe/ab_bosslight_a.cc` | 0x00243518 | 22 | 4,368 |
| `src/abe/ab_pool_a.cc` | 0x002A1FE0 | 56 | 19,504 |

The first eight cover 72,864 mapped bytes. Their objects supply 72,860
bytes because the four bytes at 0x001BE184 after `okbman.c` stay in
`retained.o`. The intermediate link reached 385 providers and 1,427,364
compiled text bytes (62.4576%).

In Pool A, subtracting each ELF function offset from its ledger address
initially gave 11 bases. Explicit instantiation still left `Next` and
`CopyToSPAD` at the end of the object. Local specialisations placed them
at 0x002A53D8 and 0x002A5848, on either side of `func_002A5728`.
The monitor loop at 0x002A35E0 inlines the position update, while both
`Init` overloads call and then tail-call `Update` at 0x002A68A0. Sharing
the inline step with that method preserved both forms. All 56 functions
remained unflagged EXACT and now imply the same base, 0x002A1FE0.

Four earlier objects needed requalification after Stage 15B/C.
`ab_hahen_a.cc`, `ab_hanabicnt_a.cc`, `ab_smoke.cc` and `ab_sparc_a.cc`
kept their allocated bytes and relocations. Both runs produced identical
manifests, ELFs, maps, edge lists and packages. Both packages matched
`SLUS_201.51` byte for byte. Each of the nine additions and four requalified
objects passed an omission and a one-byte control. Phase 3A BFD reproduced
all 67 reference files and remains the only operational build.

Private manifest SHA-256
`61bccdb291ce5ec6a8a7f7384a241c7fb94c93c4d6f768f48fe96d0b06f107ff`.

## Stage 17A

Starting from `20659ea`, the experimental Gold `--reader` link retained all
386 Stage 16A providers. The first five objects below brought the total to
391 providers and 1,497,784 compiled text bytes (65.5390%). Three more
passed the same checks during the sweep. The final maps show 393 non-empty
`.text` inputs contributing **1,510,092 of 2,285,332 bytes (66.0776%)**.
The 394th provider, `ht_gblpara.c`, supplies four bytes of `.sdata` only.

| New provider | Text base | Functions | Input `.text` bytes | Trailing bytes in `retained.o` |
|---|---:|---:|---:|---:|
| `src/abe/ab_smoke_b.cc` | 0x002C5B68 | 41 | 12,728 | 0 |
| `src/abe/ab_houshi_a.cc` | 0x00276110 | 34 | 10,888 | 0 |
| `src/abe/ab_ougu_a.cc` | 0x0029F730 | 31 | 10,376 | 0 |
| `src/taka/taka_eff.cc` | 0x002DBBF8 | 64 | 10,028 | 4 |
| `src/abe/ab_kazedama_c.cc` | 0x002896B0 | 22 | 6,896 | 0 |
| `src/abe/ab_switch_a.cc` | 0x002CC5A0 | 34 | 12,180 | 4 |
| `src/nakano/gimmick/rtdoor1.c` | 0x002244B8 | 1 | 64 | 0 |
| `src/take/tk_objfunc.c` | 0x002198D8 | 2 | 64 | 0 |
| **Total** | | **229** | **63,224** | **8** |

The first five inputs supply 50,916 of their 50,920 mapped bytes. The
three further inputs add 12,308 bytes. Both maps place the four zero
bytes at 0x002DE324 and the four at 0x002CF534 in `retained.o`. The eight
TUs already had all 229 functions in the ledger.

The sweep used `python3 tools/kl2.py check --all --json` and the function
offsets in each input ELF. It excluded all 14 reserved paths and
`tk_partman.cc`. Of 56 other TUs with only unflagged EXACT results,
40 had gaps beyond alignment in retail address order. Each of the 65
gaps begins at a mapped function and contains non-zero retail bytes.
Reordering definitions alone cannot fill them. Of the 16 single-base
objects, three passed and 13 remained outside the link.

| Blocked inputs | First obstacle |
|---|---|
| `hr_prm.c`, `taka_ot.cc` | No proven base for the private `.sbss` word or the `.rodata` pool respectively. |
| `h_event.c`, `h_menu.c`, `nakano/main.c` | Unsupported COMMON pools or an unproven extent for `PsfxWorkBuff`. |
| `h_sound.c`, `nakano/init.c`, `okprint.c` | The mapped COMMON addresses disagree with Gold's pool at 0x003FC900. |
| `kazuya/disp.c`, `td_job.c` | SCOMMON for `disp_mask_flag` and `after_puppet_dst`. |
| `kitwavemain.c` | `D_331878` falls in the non-allocated `.reginfo` section. |
| `nakano/game.c`, `gim_test2.c` | The retained HI/LO checks first fail at 0x0012A258 and 0x0031BB48 respectively. |

Against the Stage 16A manifest, 328 object hashes matched. All 58
requalified objects had different `.mdebug` records. Four had shorter
debug sections and six had renumbered local symbols in `.strtab`.
All 386 kept their allocated bytes, placements, 44,207 relocations and
8,394 import targets. The final link includes 5,962 compiled functions.
The existing sources and structural checks sufficed.

At each checkpoint the two independent runs produced identical manifests,
ELFs, maps, edge lists and packages. Each package matched
`SLUS_201.51` byte for byte. No reserved provider entered either checkpoint.
Omitting each new or requalified object in turn failed the link as expected.
Each one-byte source change affected only the predicted byte in the linked
ELF and package. Both controls passed for 63 of 63 objects at the first
checkpoint and 66 of 66 at the second. Phase 3A BFD reproduced all 67
reference files and remains the only operational build.

Private manifest SHA-256 digests

- 391 providers `650b5021ee08e14d57e1662241d5888dd74e2e4384d53ad3fb51681a3ee29dcb`
- 394 providers `462399d6d5f1d4e488290ade2b0815305034af02e2aa1cd0ef69530d0f932721`

## Stage 18A

Starting from `7567d23`, the experimental Gold `--reader` link retained all
394 Stage 17A providers and admitted the four whole objects closed in 17B.
Both maps show **1,557,312 of 2,285,332 text bytes (68.1438%)** from 397
non-empty `.text` inputs. The 398th provider, `ht_gblpara.c`, supplies four
bytes of `.sdata`. All 89 functions in the new objects were already verified,
bringing the link to 6,051 functions without changing the ledger.

| New provider | Text base | Functions | Mapped bytes | Input `.text` bytes | Relocations |
|---|---:|---:|---:|---:|---:|
| `src/vtusr/kit/kitfiremain.c` | 0x0022F328 | 26 | 17,408 | 17,404 | 484 |
| `src/abe/ab_exp00.cc` | 0x0025E448 | 22 | 10,832 | 10,832 | 121 |
| `src/abe/ab_expcnt_a.cc` | 0x00263A70 | 10 | 7,992 | 7,992 | 222 |
| `src/abe/ab_itemptcl_a.cc` | 0x0027AEF0 | 31 | 10,992 | 10,992 | 164 |
| **Total** | | **89** | **47,224** | **47,220** | **991** |

Both maps and the retained input place the four trailing zero bytes at
0x00233724 in `retained.o`. The 394 earlier objects kept their SHA-256
digests, placements, 45,398 relocations and 8,604 import targets. The new
providers now supply 38 imports previously resolved by `retained.o`.

### Retained GIM pixels

The initial scan rejected 0x00233344 inside `func_00233020`. Two retained
words have that value, at 0x003D1F08 and 0x003D1F90. Retail disassembly
(`kl2.py asm 0x002FB280`) shows `CWave::Draw` passing the GIM header at
0x003D0C60 to the compiled uploader at 0x002E44E0. Its relocated switch
selects four bits per pixel for format 20. The 128 × 128 image therefore
occupies 512 quadwords from 0x003D0C80 up to the palette header at
0x003D2C80. The 16-colour palette ends where `sinTable` begins.

[`scalars.gim_pixels`](../tools/kl2lib/scalars.py) checks the retained
argument, the compiled dispatch and transfer, and both image boundaries.
Only the pixel payload qualifies. [Synthetic controls](../tools/tests/test_batch_stage18a.py)
reject altered calls, clobbered registers, missing relocations, invalid
headers and overlapping ownership. The original checks still reject
unproven interior references and references into padding.

### Three single-base probes

Each probe added one candidate to the 398-provider graph. None passed.

| Input | Evidence for keeping it out |
|---|---|
| `src/nakano/game.c` | 22 indirect HI/LO pairs across ten functions lack proof. The first reuses the high half from 0x0012A258 at 0x0012A290 across three calls in `htDrawSphere`. |
| `src/nakano/gimmick/gim_test2.c` | 12 indirect pairs remain unproven. The first starts at 0x0031BB48 and crosses `__eh_alloc`. Four others involve `_vfprintf_r`. |
| `src/taka/taka_ot.cc` | The ten-byte `.rodata` string `8TakaPrim` including its terminator has no occurrence in retail. No relocation or mapped export anchors it. |

Two clean compiler caches and two pinned reader builds produced identical
manifests, maps, edge lists, ELFs and packages. Both packages matched
`SLUS_201.51` byte for byte with 0/14 reserved TUs. No earlier object
required requalification. Each of the four omissions failed with the
expected missing exports. Each one-byte source change affected only the
predicted byte in both the linked ELF and the package. Phase 3A BFD
reproduced all 67 files from `7567d23` and remains the only operational build.

Private manifest SHA-256 for 398 providers
`6b08a096c64558bf0466615dcf6e5bb97d8963f6edd29f27b1cc128efabf4103`

## Stage 19A

At `cf9db63`, seven whole objects added 94 verified functions and 27,452
bytes to the experimental Gold `--reader` link. Both maps attribute
**1,584,764 of 2,285,332 text bytes (69.3450%)** to 404 non-empty inputs.
The 405th provider, `ht_gblpara.c`, supplies only small data. The link now
includes 6,145 functions. The ledger is unchanged.

| New provider | Text base | Functions | Mapped bytes | Input `.text` bytes | Relocations |
|---|---:|---:|---:|---:|---:|
| `src/abe/ab_rikristone.cc` | 0x002AFA00 | 29 | 11,480 | 11,480 | 138 |
| `src/abe/ab_hanabitama_a.cc` | 0x00275198 | 15 | 3,960 | 3,960 | 53 |
| `src/abe/ab_kazedama.cc` | 0x00287968 | 22 | 2,712 | 2,712 | 70 |
| `src/nakano/sinit.c` | 0x001B44C8 | 7 | 2,440 | 2,440 | 182 |
| `src/taka/tk_pp2700.cc` | 0x002F4B10 | 8 | 2,440 | 2,436 | 53 |
| `src/taka/tk_pp1306.cc` | 0x002F3A10 | 8 | 2,320 | 2,316 | 51 |
| `src/take/sfxdraw.c` | 0x00214790 | 5 | 2,112 | 2,108 | 84 |
| **Total** | | **94** | **27,464** | **27,452** | **631** |

Both maps leave four zero bytes each at 0x002F5494, 0x002F431C and
0x00214FCC in `retained.o`. The compiled total includes 180 bytes of
internal padding.

### Retained loads of a private Kazedama pointer

Retail `lw` instructions at 0x00286F5C and 0x002870C4 read 0x003FC698
through GP. The second word of the Kazedama `.sbss` input has a local
label and no export. The object's section relocations identify a load
at 0x002880F8 and a store at 0x00288228 to that same word. The preceding
store at 0x00288224 writes the neighbouring word at 0x003FC694.

[`batch.private_gp_load`](../tools/kl2lib/batch.py) requires one aligned,
bounded local word with an unambiguous map entry. The owner's relocated
`lw` and `sw` must independently resolve to that address in retail.
[Retained validation](../tools/kl2lib/batch_validate.py) repeats the proof
and checks the undefined `base_sbss` symbol, GP relocation and exact
addend. [Synthetic tests](../tools/tests/test_batch_stage19a.py) cover
missing or conflicting evidence and altered operands.

All 398 earlier providers kept their placements, 46,389 relocations and
8,712 import targets. New providers took over 18 imports from `retained.o`.
389 objects kept their hashes. Nine required requalification. Only
`.mdebug` changed in `tk_effectman.cc` and `tk_mirror.cc`. Local symbol
suffixes also changed in `.strtab` for `okmmis00.c`, `okzbios.c`,
`ab_hahen_a.cc`, `ab_hanabicnt_a.cc`, `ab_itemptcl_a.cc`, `ab_smoke.cc`
and `ab_sparc_a.cc`.

Two separate compiler caches and pinned reader builds produced identical
manifests, maps, edge lists, ELFs and packages. Both packages matched
retail byte for byte with 0/14 reserved TUs. Omitting each of the 16 new
or requalified objects broke the link as expected. Each one-byte source
change altered only the predicted byte in the linked ELF and package.
Phase 3A BFD reproduced all 67 reference files and remains the only
operational build.

Private manifest SHA-256 for 405 providers
`cbb23331ae97a97cb9ec3556edb1791f0fa6f7b5272f4db6ee71691283c1673c`

## Stage 20A

Starting from `0d8820f`, two independent experimental Gold `--reader`
links reproduced retail with **408 providers**. Both maps attribute
**1,591,356 of 2,285,332 text bytes (69.6335%)** to 407 non-empty text
inputs. The three additions supply 35 verified functions and 6,592 bytes.

| New provider | Text base | Functions | Input `.text` bytes | Relocations |
|---|---:|---:|---:|---:|
| `src/abe/ab_shibuki_b.cc` | 0x002B88D0 | 24 | 3,256 | 50 |
| `src/kazuya/sinit.c` | 0x0017B7C8 | 3 | 1,880 | 174 |
| `src/taka/tk_wsmk.cc` | 0x002FCF68 | 8 | 1,456 | 42 |

The pinned Stage 8 census still reserves `src/harada/hr_obcon4.c`.
The [membership check](../tools/tests/stage10b.py) rejected the four-way
set before qualification. Both links exclude all 14 reserved TUs. The
972 text bytes and four trailing bytes of this TU remain in `retained.o`.

### Compiled RTTI name

The final word of `6CWline` at 0x003FC174 reads as 0x00656E69, inside
the private `mfifo_base` allocation. Retail loads 0x003FC170 into
`a1` at 0x002FD4E4 and in the delay slot of the call to `__rtti_si`
at 0x002FD4F0. [The proof](../tools/kl2lib/batch.py) checks the
length-prefixed name, its unique map entry and the retail instruction
sequence. The same object must own the complete unrelocated `.sdata`
string and supply both address relocations and the call relocation.
[Tests](../tools/tests/test_batch_stage20a.py) reject missing or
conflicting evidence.

The Stage 19A manifest comparison preserved all 405 placements, 47,020
relocations and 8,937 import targets. Seven imports changed owner.
Of the 405 earlier objects, 356 retained their hashes and 49 required
requalification. All 52 new or requalified inputs passed omission and
single-byte controls. The two independent caches and reader builds
produced identical manifests, maps, edge lists, ELFs and packages.
Phase 3A BFD reproduced all 67 files and remains the only operational build.

Private manifest SHA-256 for 408 providers
`22e7d20507c125e9dccfebf8f3337efb25fa175430ebc98d839e2d6f6d4ddf55`

## Stage 21A

Starting at `186ed88`, the pinned Stage 8 census rejected the five-way
selection in both runs. It reserves `kazuya/bios.c`, `hoshino/h_str.c`,
`kazuya/obj_klo.c` and `okanoyo/okzroute.c`. The maintainer authorised
continuation below 70% with all 14 exclusions intact.

Two independent Gold reader links admitted `src/kazuya/menu.c` at
0x001773F0. Both maps attribute 732 text bytes to it, leaving four bytes
of the mapped span outside the input. Its eight data bytes also disappeared
on omission. Changing 12 to 13 in the initialisation call in a private
mirror changed one predicted byte in both outputs. All 408 previous
objects kept their digests. Both packages matched retail byte for byte.
The 409 providers supply 1,592,088 of 2,285,332 text bytes (69.6655%).
Phase 3A BFD remains the sole operational build.

### Constructor placement

The unflagged EXACT scan found 28 eligible multi-base objects after
excluding the reserved set and the exhausted `tk_partman.cc`. For each,
the original ELF offsets matched consecutive function sizes rounded up
to eight bytes. Replaying those sizes in increasing retail address order
still left 2–8 bases in 26 objects. Even the smallest hole, eight bytes
at 0x0024D328 in `ab_container.cc`, exceeds alignment padding.

Moving three standalone constructors to their retail positions closed
both contiguous layouts. The derived effects keep inline definitions.
The checker confirmed 6/6 functions in `tk_warp.cc` (constructor +0x440)
and 29/29 in `tk_line.cc` (+0xDA8 and +0xEE8). Their Gold inputs supply
1,276 and 4,020 text bytes respectively. Both links reproduced retail
with 411 providers. All three additions and the requalified
`tk_effectman.cc` passed omission and predicted one-byte controls.
The earlier 408 inputs retained their placements and 47,286 relocations.

### Retained references and data placement

The following checks used the two fresh checker snapshots, the 411-input
graph and the pinned reader. No family supplied a complete new proof.

* `batch.hilo` and `hilo_proof.Callers` left 22 unresolved paths into
  `game.c` and 12 into `gim_test2.c`. At 0x0012A258 the same upper
  reaches 0x00366900 directly and again at 0x0012A290 across three calls.
  The checker supplies no exact caller for that pair. Other uppers such
  as 0x0022383C also reach addresses outside the claimed object.
  At 0x0031BB48 a direct low yields 0x003F5150. The apparent accesses to
  0x003F0000 and 0x003F0001 follow a call and a copy of its return register.
  Treating all calls as preserving or killing the upper would lose evidence.
* `readelf -sWr` shows a four-byte private `.sbss` slot for `hrpt_vcntid`
  in `hr_prm.c` without a relocation. The retail image contains no
  `8TakaPrim` string to anchor the `taka_ot.cc` pool.
* A synthetic link with `*(.bss) *(COMMON)` put 0x500 common bytes at
  0x003FC900 before 0x40 ordinary bytes. The mixed map starts with a
  retained 0x160-byte range there. The mapped starts for `SndPacket`,
  `ObjWorkBuff` and `testfont` are 0x00417300, 0x00366BB0 and 0x006421F0.
  The objects for `h_event.c` and `h_menu.c` mix five and three commons
  with 0x50 and 0x20 bytes of ordinary BSS respectively. The mapped
  `EvRestart` extent is 16 bytes against 10,240 in the object. In
  Nakano's `main.c`, the two-MiB `PsfxWorkBuff` lacks a matching extent
  and would cover the mapped start of `p1_packet_buff`.
* `disp.c`, `td_job.c`, `interfac.c` and Nakano's `init.c` emit SCOMMON.
  The census also reserves `interfac.c`. In contrast, `kitwavemain.c`
  has HI16/LO16 at +0x628/+0x62C for `D_331878` in non-allocated
  `.reginfo`. No ownership or checker rule changed.

## Stage 23A

The experimental Gold reader linked 1,614,920 of 2,285,332 bytes of
`.text` from compiled objects (70.6646%). The increase over Stage 21A
was 17,536 bytes. Phase 3A BFD remains the only operational build.

### Provider changes

| New provider | EXACT functions | Text bytes |
|---|---:|---:|
| `src/abe/ab_jetimo_a.cc` | 15 | 7,352 |
| `src/take/effsub.c` | 4 | 608 |
| `src/okanoyo/okmenu.c` | 2 | 696 |
| `src/taka/tk_2f6688.cc` | 5 | 732 |

All 411 providers from Stage 21A retained their function placements and
47,427 relocation sites, kinds and targets. Comparing object SHA-256
digests identified 68 changed inputs. Nine grew by 8,148 bytes in total.

| Requalified provider | Previous bytes | Current bytes |
|---|---:|---:|
| `ab_buppystone_a.cc` | 8,664 | 10,352 |
| `ab_objfunc.cc` | 35,880 | 36,688 |
| `ab_reflection.cc` | 1,352 | 2,952 |
| `gpdoor0.c` | 300 | 532 |
| `rtdoor1.c` | 64 | 544 |
| `s2bridge.c` | 304 | 896 |
| `tk_accel.cc` | 1,280 | 2,368 |
| `tk_line.cc` | 4,020 | 5,044 |
| `vu1dump.c` | 716 | 1,352 |

The current compiled spans of all three gimmick objects were requalified.
Two HI/LO pairs in `gpdoor0.c` and `s2bridge.c` now refer to local data at
the same targets. The 14 Stage 8 reservations and `ab_particle_model.cc`
remain excluded.

### Reflection and scalar evidence

`kl2.py check src/abe/ab_reflection.cc --record` closed the gap between
0x002AF3C0 and 0x002AF9F0. The base pass advances the packet before the
vertex index. Clearing W through the floating view places the zero store
after the second texture load. The reflected pass walks the four points
with a pointer. All six functions matched with a 0xE0 frame in the packet
builder. The two existing tail jumps now share the same text base.

Two words resembled interior addresses in the newly compiled Jetimo code.
The following checks require the original instructions and compiled
relocations. They cannot authorise a function entry or text padding.

* At 0x00334FB8, `hr_mapexpl_set` selects a 48-byte record. The callback
  passes its pointer through the work item to `hr_route_clip`. The count
  and relocated array agree with the full object size. `hr_route_clipM`
  advances by 16 and compares the signed upper limit at offset 8. The
  first record of `rt0704tow` has upper limit 0x00280000.
* At 0x003FAEC8, all three GP-relative uses pass the same four-byte
  object as argument three of `kz_Set_Box_VGrad`. The callee loads two
  halfwords, 340 and 40, and applies them separately to the coordinates.

### Validation

Two independent checker caches produced identical reports and intermediate
digests. `kl2.py compare` against the integrated Stage 22B snapshot found
only the new unflagged EXACT function. `kl2.py verify` proved 7,606/7,606.
Two pinned readers produced identical manifests, maps, raw links and
packages. Each package matched retail byte for byte (SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`). Removing each of the 72
new or changed inputs prevented linking. Each independently recompiled
one-byte mutation produced exactly the predicted byte change and failed
both retail comparisons. Independent BFD builds agreed on 67/67 files.

## Stage 24A

Two independent experimental Gold readers reproduced the retail package
with 418 providers. Compiled objects now supply 1,632,432 of 2,285,332
text bytes (71.4308%). Phase 3A BFD remains the sole operational build.

### Three additions

| Provider | EXACT | Function bytes | Internal padding | Compiled .text | REL sites |
|---|---:|---:|---:|---:|---:|
| `src/okanoyo/okprint.c` | 17 | 2,116 | 16 | 2,132 | 58 |
| `src/vtusr/kit/kitwavemain.c` | 6 | 2,784 | 8 | 2,792 | 106 |
| `src/taka/tk_partman.cc` | 42 | 12,540 | 48 | 12,588 | 182 |
| Total | 65 | 17,440 | 72 | 17,512 | 346 |

* The original COMMON pool would place `testfont` at 0x003FC900. An
  explicit BSS declaration produces a single 8,192-byte NOBITS input
  at 0x006421F0. The map and the original HI16/LO16 fields agree.
* In the 96-byte function at 0x00234768, the pairs at +0x628/+0x62C
  and +0x630/+0x634 in the object supply the limit and start of a DMA
  range. Subtracting 0x00330720 from 0x00331878 and shifting right four
  gives 0x115 quadwords, ending exactly at 0x00331870. The reader
  represents the limit as a zero-size absolute symbol. The validator
  checks both pairs, the full routine through the return slot and the
  non-allocated 24-byte MIPS register record. No metadata bytes enter
  the load image.
* Placing the standalone constructors at 0x002F2DA8 and 0x002F2F40
  yielded one base at 0x002EFF00. The implementation repeats the class
  declarations so the shared header can keep its inline definitions
  for derived particles. A test checks both declarations and bodies
  against the header. This arrangement was tested with the pinned EE
  compiler only. All four tail jumps and all 42 matches survived.

### Remaining candidates

The single-provider trials used the 415-provider graph at `e8adebd`.
Each trial kept the complete compiler object. None of the following
eleven units qualified.

| Unit | Evidence and stopping point |
|---|---|
| `harada/hr_prm.c` | The private four-byte `hrpt_vcntid` has no .sbss REL or mapped name. Multiple free words have no GP use, including 0x003FC30C and 0x003FC314. No unique owner follows from their neighbours. |
| `nakano/init.c` | The reader rejects five SCOMMON definitions before layout. The DMA pointers are in .sdata at 0x003FB900, 0x003FB904, 0x003FB908, 0x003FB914 and 0x003FB918. The 30,720-byte COMMON `ObjWorkBuff` is in .data at 0x00366BB0. |
| `kazuya/td_job.c` | The reader rejects SCOMMON `after_puppet_dst` (0xff03). It has no mapped address or owner relocation. |
| `kazuya/disp.c` | The same reader error affects `disp_mask_flag`. GP accesses resolve to .sdata at 0x003FAF2C, where `td_job.c` defines the initialised word. `klwcnt` is untouched. |
| `hoshino/h_sound.c` | Explicit BSS placement put `SndPacket` and `SndTempBuff` in order at 0x00417300 and 0x00417700 in a private trial. The latter has no owner REL. Even with exact external consumers, the compiled word at 0x00334FD4 resembles 0x00500000 inside the buffer and has no pointer REL. |
| `hoshino/h_menu.c` | Three commons and 0x20 ordinary BSS bytes. `hPacketArea` lacks a mapped extent. Explicit BSS placement put `MenuCont` at offset 0 and `hG` at +0x10. That base (0x0040E9C0) overlaps the last 16 bytes of `tblMax`. |
| `hoshino/h_event.c` | Five commons plus 0x50 BSS bytes. `EvRestart` at 0x0040C180 spans 16 mapped bytes and 10,240 object bytes. |
| `nakano/main.c` | The 2 MiB `PsfxWorkBuff` at 0x00519500 would overlap `p1_packet_buff` at 0x00619500. Both mapped sizes are one byte. |
| `nakano/game.c` | 18 unresolved indirect pairs, first at 0x0019A86C in `DrawSfxKlonoa`. The upper at 0x0022383C also reaches apparent targets outside the object. |
| `nakano/gimmick/gim_test2.c` | Three unresolved pairs remain. They start at 0x0031BB4C, 0x00323440 and 0x00323558. The first reaches a backward load at 0x0031BB30 via a saved register. |
| `taka/taka_ot.cc` | The ten-byte NUL-terminated `8TakaPrim` pool has zero occurrences in the executable. Discarding this allocated section would leave part of the input unaccounted for. |

### Call evidence and validation

The exact caller object for `htDrawSphere` proves the reference from
0x0012A258 to 0x0012A290 across three calls. Reading this evidence
does not nominate its reserved TU. The two scans now stop propagation
of an incoming v0 only after a direct call demonstrably overwrites it
before use. The measured prefixes cover `cvt` and the stack-only
`__eh_alloc` wrapper calling `malloc`. The delay slot executes first.
Alternate entries and saved copies retain their candidates. This
eliminated nine of twelve apparent paths into the private GIM strings.

Both fresh checker caches reproduced the same reports and intermediate
hashes. All 415 earlier objects retained their digests and all 47,787
relocation sites, kinds and targets. The graph now has 48,133 sites.
None of the 14 reservations or `ab_particle_model.cc` entered the link.
Each omission failed. Each recompiled source mutation changed just
the predicted byte and failed both retail comparisons. Both Gold
packages and both BFD builds matched SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. BFD agreed on 67/67 files.

`kl2.py verify` passed 7,606/7,606. Comparing `check --all --json`
with the integrated Stage 23A snapshot found zero changed results,
new flags or link diagnostics. Both CI checks passed. The private WSL
test run passed 1,124 tests, including 41 new cases, with zero skips.

## Stage 25A

The two experimental Gold links reproduced the NTSC-U package with 419
providers and 1,638,440 of 2,285,332 text bytes (71.6937%). Phase 3A BFD
remains the sole operational build.

### Provider changes

The Stage 24A manifest already included two of the three newly completed
units. The object for `h_movie.cc` grew from 276 to 804 text bytes and
`randmt_2db760.cc` grew from 312 to 1,176. Only `ab_smoke_tk.cc` entered
the graph for the first time. Its 11 functions occupy 564 bytes with
20 bytes of internal padding.

| Group | Units | Additional .text | Additional REL sites |
|---|---:|---:|---:|
| Smoke TK | 1 | 584 | 16 |
| Movie and RandMT | 2 | 1,392 | 58 |
| Bosshit A, Kiryu A, Shibuki A, Shizuku A | 4 | 2,400 | 32 |
| Shibuki C and Tsumuji A | 2 | 1,024 | 16 |
| Smoke and aoVU1pkt | 2 | 408 | 5 |
| Switch A | 1 | 200 | 28 |
| Renumbered local symbols | 5 | 0 | 0 |
| Total | 17 | 6,008 | 155 |

The 6,008 bytes comprise 5,916 function bytes and 92 bytes of padding.
Five further object digests changed in `ab_hahen_a.cc`, `ab_itemptcl_a.cc`,
`ab_sparc_a.cc`, `okmmis00.c` and `okzbios.c`. Only the contents of
`.mdebug` and `.strtab` changed. All five went through the same controls
as the expanded objects.

### Counted constructor

The thirteenth word of the 20-entry `__sn_cpp_structors` array at
0x0033191C is at 0x0033194C. It points to the 196-byte initialiser at
0x002CF538. Retail stores the list in `.data`. The input object supplies
no `.ctors` section. The reader still rejects an extra allocated section.

The assisted C++ path checks the counted table, a unique slot, the
static member behind the raw name and the complete final function
through its return slot. Its 28 relocations place eight vtables and
the storage for six individual handlers and two arrays. The loops
install pointers at offset four in three EnergyForge and eight
SoundEvect elements of stride 12. The object owns 176 bytes of `.data`
at 0x003BE660 and 40 bytes of `.sdata` at 0x003FC028.

The eight 24-byte vtables start at 0x003F16E0 through 0x003F1788.
Each RTTI routine passes the corresponding qualified name to
`__rtti_si`. All 24 method entries resolve to the compiled
`ab_switch_events.cc` object. Its original relocations also establish
the type strings and calls. The slot and vtables remain in retained
storage. Only verified symbols reach Gold with these spellings.
The general identifier grammar and the matching checker are unchanged.

### Validation

Against integrated main `441dfdc`, both fresh caches agreed on 493
checker rows and 1,479 intermediate hashes. All 418 earlier providers
and all 48,133 previous relocation sites, kinds and targets survived.
There are now 48,288 sites. The graph excludes all 14 reserved units
and `ab_particle_model.cc`. The additional BFD label at 0x0012EB78
changed the control object digest. The section bytes and all 41,342
decoded text relocations agreed with the previous control.

Both Gold runs agreed byte for byte on manifests, maps, edges, raw
links, scripts, retained assembly, retained objects and packages.
Removing each of the 17 inputs in turn broke the link. Recompiling
each isolated one-byte source edit changed just the predicted byte in
both the raw link and the package. Both retail comparisons rejected
each mutation. The independent BFD runs agreed on 67/67 files.
Both readers and both BFD builds reproduced retail SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

`kl2.py verify` passed 7,652/7,652. The full checker comparison against
integrated main found zero changes, new flags or link diagnostics.
Both CI modes passed. Private WSL pytest passed 1,157 tests with zero skips.

## Stage 26A

The maintainer released the 14 Stage 8 holdouts for experimental Gold
admission from Stage 26A onwards. Each still needs full proof and
controls. The Stage 8 census and the Stage 10B replay retain the original
reservation. Phase 3A BFD remains the sole operational build.

### Admissions

Both fresh caches reproduced the Stage 25A cohort on integrated main
`e324835`. All 419 input objects and all 48,288 prior relocation sites,
kinds and targets survived. Nine released units and the newly complete
`ab_container.cc` added 58,164 bytes and 2,335 relocations. This brings
the experimental link to 429 providers, 1,696,604 of 2,285,332 text
bytes (74.2388%) and 50,623 relocations.

| Incremental input | Functions | .text bytes | REL sites |
|---|---:|---:|---:|
| `abe/ab_container.cc` | 14 | 1,124 | 9 |
| `harada/hr_obcon4.c` | 6 | 972 | 48 |
| `kazuya/obj_klo.c` | 9 | 2,092 | 113 |
| `okanoyo/okzroute.c` | 15 | 2,560 | 64 |
| `nakano/mapview.c` | 7 | 3,924 | 248 |
| `kazuya/wm_job.c` | 12 | 1,700 | 177 |
| `harada/hr_vpa.c` | 46 | 5,032 | 173 |
| `hoshino/h_str.c` | 52 | 8,624 | 509 |
| `kazuya/bios.c` | 55 | 11,952 | 435 |
| `hato/ht_bdraw.c` | 26 | 20,184 | 559 |
| Total | 242 | 58,164 | 2,335 |

The 242 functions were already in the ledger. Their 57,768 bytes and
396 internal alignment bytes include 1,104 function bytes and 20
alignment bytes in `ab_container.cc`.

### Two proofs for bios.c

At 0x0036EA04 the bytes 12, 22, 23, 0 read as 0x0017160C, inside
`kz_Set_TileFT4UV`. They form the second RGBA row at offset 28 in
the retained 40-byte light preset at 0x0036E9E8. The pinned listing
and local object identify six words and 16 bytes. The HI16/LO16 pair
at 0x001A1CFC in `_nkLightInit` selects the record. The existing
preset proof follows the saved base to the loop that reads three rows
of four unsigned bytes and divides each by 255. The new check requires
a unique mapped record and a strict function interior. Neither a
function entry nor text padding qualifies.

At 0x00180F34 in `kzTD_Job_Wmp_Main`, the LUI feeds the load of
`gamdat + 112` in the call slot at 0x00180F3C. The six instructions
of `kzWM_Get_PointInfo` at 0x0018A1D0 start by overwriting v0 and
return `Points[point]`. The accesses at 0x00181028 and 0x00181030
use that result. The scanner preserves the actual HI16/LO16 pair and
stops the incoming v0 only after the slot. It keeps possible uses
through a saved copy or an alternate entry into the slot.

### Five excluded candidates

| Input | First barrier |
|---|---|
| `hoshino/h_cdvd.c` | Gold starts COMMON at 0x003FC900. The 8,192-byte `cb_stack` belongs at 0x00338670. |
| `kazuya/interfac.c` | Four SCOMMON definitions, starting with `klworks_flag`. The others are `dl_status`, `ret_gameread` and `klwcnt`. |
| `nakano/gimmick/hpobj.c` | Three functions imply 0x00222170 and `nkObjPhInit` implies 0x002222F8. |
| `okanoyo/okzklo.c` | Sixteen functions imply 0x001F4BE0 and the final three imply 0x001F4C10. |
| `take/sfxbios.c` | `GimLoad` differs by nine words and lacks a ledger entry. |

The eight-byte partial suffix keeps `abe/ab_particle_model.cc` outside
Gold. The definition and uses of `klwcnt` are unchanged.

### Validation

Two independent `prepare-gold --reader` builds reproduced the pinned
reader using GCC 13.3.0-6ubuntu2~24.04.1 in private WSL namespaces.
The host revision 24.04.2 produced a different digest and was rejected.
All ten incremental links matched retail. The final runs agreed byte for
byte on the manifest, map, edges, raw ELF, script, retained assembly,
retained object and package. Each omission broke the link. Each isolated
one-byte source mutation changed only the predicted byte in the object,
raw ELF and package, and failed both retail comparisons.

The two Phase 3A builds agreed on 67/67 files. All four positive
packages reproduced SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

`kl2.py verify` passed 7,655/7,655. The full checker comparison with
integrated main found zero changes. Both CI modes passed. Private WSL
pytest passed 1,166 tests with zero skips, including the historical
Stage 10B tests and the Stage 26A selection and proof tests.

## Stage 27A

On integrated main `4380abe`, the experimental Gold reader linked
429 providers and 50,660 relocations. They supply 1,699,700 of 2,285,332
text bytes (74.3743%). Reaching 75% would require another 14,299 bytes.
Phase 3A BFD remains the only operational build.

### Requalification

| Input | Functions | Previous text | Current text | Previous REL | Current REL |
|---|---:|---:|---:|---:|---:|
| `src/abe/ab_shougrd_a.cc` | 17 | 2,456 | 5,552 | 50 | 87 |

Stage 26A already owned the suffix starting at 0x002C0440. The new
3,096-byte draw at 0x002BF828 extends that provider backwards. The
28 internal padding bytes are unchanged. The object also supplies
20 bytes of .lit4 at 0x003F9FB0 and eight bytes of .sdata at 0x003FC000.
The HI16 and LO16 at 0x002C092C and 0x002C0934 now resolve through
.text instead of the imported `func_002BF828`, with the same target.

Comparing both manifests with Stage 26A preserved all 429 providers,
previous function placements and 50,623 relocation sites, kinds and
targets. Of the other 428 objects, 354 kept their digests, 68 changed
only in .mdebug and six changed in .mdebug and .strtab. All 75 changed
objects went through full controls. No additional TU qualified.

### Retained selector positions

`batch.stored_entries` first stopped at 0x003649C0. In 27 selectors
the little-endian pair (280, 44) reads as 0x002C0118, inside the new
draw. The proof in `ui_fields.selector_origins` follows the HI16/LO16
relocations in `kzTD_Draw_Selector` to `Selectors` and checks every
pointer back to its 48-byte record. It requires dispatch through the
callback at offset 44 with the same record as the first argument.
Only rows pointing to `kzTD_Draw_Mark_Std` qualify. At 0x00186D9C
and 0x00186DAC the callback reads the two unsigned halfwords, adds
the respective offsets and stores the pair on the stack for the
relocated call to `kzGIM_Draw`. Neither the coordinate values nor
the candidate function select the rows. The existing strict interior
check still rejects text padding.

### Census and stopping points

The private `probe.py` and `recheck.py` ran `ownership.text_base` and
`batch.provider` on the 64 other TUs, then tested each successful
provider with the 429 inputs. Four objects had empty text, 17 lacked
ledger entries, 29 implied conflicting bases and 14 had one base.

`ab_jigen_a.cc` has 11 EXACT functions. Comparing `readelf -sW` with
the ledger shows a change in order. The first seven functions imply
0x00280EE8. Retail places the 76-byte static initialiser at 0x002840B8,
before the three functions at 0x00284108, 0x002841A8 and 0x002841B0.
The object puts those three at offsets 0x31D0, 0x3270 and 0x3278,
then the initialiser at 0x3280. They imply 0x00280F38 and 0x00280E38
respectively. This accounts for the split without a missing function.
A single intact .text section cannot reproduce that order.

| Stage 8 remainder | Measured barrier |
|---|---|
| `hoshino/h_cdvd.c` | The 8,192-byte COMMON `cb_stack` maps to stored .data at 0x00338670. The reader starts COMMON in .bss at 0x003FC900. |
| `kazuya/interfac.c` | Four SCOMMON definitions remain, including `klworks_flag`, `dl_status`, `ret_gameread` and `klwcnt`. The definition in `disp.c` is unchanged. |
| `nakano/gimmick/hpobj.c` | Three functions imply 0x00222170. `nkObjPhInit` implies 0x002222F8. |
| `okanoyo/okzklo.c` | Sixteen functions imply 0x001F4BE0 and the final three imply 0x001F4C10. |
| `take/sfxbios.c` | `GimLoad` still differs by nine words and lacks a ledger entry. |

Among the remaining single-base objects, `h_event.c`, `h_menu.c`,
`h_sound.c`, `init.c` and `main.c` lack a proven COMMON layout.
`disp.c` and `td_job.c` contain SCOMMON. No unique base places
`hrpt_vcntid` in `hr_prm.c` or the `8TakaPrim` pool in `taka_ot.cc`.
The retained HI/LO scan found 18 unproven indirect pairs into
`game.c`, starting at 0x0019A86C. For `gim_test2.c`, the upper at
0x0031BB4C reaches a backward load at 0x0031BB30 in the scan.
Two more paths start at 0x00323440 and 0x00323558 in `_vfprintf_r`.
The eight-byte partial suffix in `ab_particle_model.cc` stays excluded.

### Controls

Two clean WSL caches agreed on the complete checker report and 1,479
intermediates. Two private `prepare-gold --reader` builds with GCC
13.3.0-6ubuntu2~24.04.1 reproduced the pinned reader. The positive
runs agreed byte for byte on the manifest, map, edges, raw ELF,
linker script, retained assembly, retained object and package.
Both Gold packages and both independent Phase 3A BFD builds reproduced
retail SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. BFD agreed
on 67/67 files.

All 75 omissions broke the link. For each isolated one-byte source
change, recompilation changed only the predicted object byte and
relinking changed only the predicted byte in the raw ELF and package.
Both retail comparisons rejected every mutation. For Shougrd the
texture width shift changed from 26 to 27. Byte BA became FA at
object offset 0x6A4 and file offset 0x1C0E94 in both outputs.

`kl2.py verify` passed 7,658/7,658. Comparing `check --all --json`
with integrated `post-stage27b-main.json` found zero changes, new flags
or link diagnostics. Both CI modes passed. Private WSL pytest passed
1,167 tests with zero skips, including Stage 10B and the new selector
proof test. The private census, per-object controls and receipts are
under `local/stage27a/` in the Stage 27A worktree.

## Stage 28A — Jigen and 75% experimental Gold coverage

The starting point was integrated main `d3795d6` after Stages 27A and
28B-Sniper, with `local/integration/post-stage28b-main.json` as the
checker baseline. Each candidate passed `batch.provider` and the
incoming-reference checks individually against the 429 prior providers.

| New provider | Single text base | EXACT functions | .text bytes | REL |
| --- | ---: | ---: | ---: | ---: |
| `src/abe/ab_jigen_a.cc` | 0x00280EE8 | 11 | 13,008 | 114 |
| `src/nakano/gimmick/gim_test2.c` | 0x00220EE0 | 5 | 1,160 | 61 |
| `src/nakano/game.c` | 0x0018FB08 | 7 | 2,996 | 303 |

The first two together reproduced retail with 431 providers, 50,835
relocations and 1,713,868 bytes (74.9943%). That left 131 bytes to
reach 1,713,999. With Game, Gold covers **1,716,864 / 2,285,332 bytes
(75.1254%)** with 432 providers, 51,138 relocations and 2,596 retained
references. The count excludes the four bytes of the data-only
`ht_gblpara.c` provider. All 429 previous objects kept their hashes,
placements and 50,660 relocation records. None needed requalification.
`ab_particle_model.cc` remains outside Gold. Phase 3A still uses BFD.

### Jigen initialisation order

With `ee-gcc 2.9-ee-991111-01 -O2 -gstabs -fno-exceptions`, the
compiler put the dynamic initialiser after the three C-linkage wrappers.
The admitted Abe objects provided no example of this wrapper order
after a generated initialiser. Switch A has its counted entry at the
end. Unused inline definitions disappeared in the compiler trials.
Forcing emission with interface and implementation pragmas still put
the wrappers first.

Jigen now defines the existing `_GLOBAL_$I$abJigenDraw` entry explicitly
between `abInitJigen` and the wrappers. The retained SN constructor
table has one registration at 0x0033192C. This relies on the NTSC-U
startup table. Automatic registration by another C++ runtime has not
been established. The two private vectors occupy 0x0064F7E0 and
0x0064F7F0 in .bss. The proof checks the first global function key,
storage, all six relocations and all 76 bytes of the initialiser,
including the final store in the return delay slot.

The entry now starts at offset 0x31D0 (0x002840B8). The wrappers at
0x00284108, 0x002841A8 and 0x002841B0 follow at offsets 0x3220, 0x32C0
and 0x32C8. All 11 functions remain EXACT with `inline_asm=False`.
Repeated local names such as `ObjInit` require the defining source,
ledger address, single-base placement and unique map entry there.
Global definitions and imports retain their uniqueness checks. The
ledger and symbol maps are unchanged.

### Retained code and data

For `gim_test2.c`, the apparent back edge from 0x0031BB4C to the load
at 0x0031BB30 required a normal return from the call at 0x0031BBA0.
The unwinder overwrites its saved return address with a local trampoline
which jumps through `a0`. The recogniser checks the frame, control flow,
replacement, restore and stack adjustment. It preserves fallthrough
when a branch can enter the call's delay slot independently. The two
uppers at 0x00323440 and 0x00323558 in `_vfprintf_r` cannot supply the
low at 0x003236C4. The callees define `v0` from an argument before its
return value is copied. The scan also found 15 packed glyph words
overlapping the private string range as apparent pointers. Both passes
require the existing renderer evidence for the terminated 16-bit codes
and a compiled HI/LO pair anchoring the private .rodata contribution.

Game needed evidence for 18 indirect pairs and eight more pairs at
shared lows. For retained callers without an exact ledger body, the
proof walks predecessors back to identical upper definitions, including
loop edges and annulled slots. It rejects unknown entries, stored code
pointers into the path and register clobbers. Crossing a direct call
relies on the EE saved-register ABI and checks the callee's use of the
register, including its stack save and restore when overwritten. The
path from 0x002D3E08 to 0x002D3EB4 uses `s3` across a loop.

Each of the 26 witnesses also requires a uniquely mapped global .data
object of matching size and an adjacent relocation pair in an independent
provider for the same symbol and field. The `GameGbl` evidence comes from
`ab_menu.c`, `gscreen.c`, `hr_mirr.c` and `hr_vpa.c`. Two other apparent
paths use a stale `v0` across a callee that sign-extends its arguments
and defines the result before reading it. These checks use instructions
and relocation evidence independently of caller names or addresses.
Neither C source changed.

### Controls

Two private WSL `prepare-gold --reader` builds with GCC
`13.3.0-6ubuntu2~24.04.1` reproduced the pinned reader. Clean caches
agreed on the checker report and 1,479 intermediates. The eight Gold
products matched byte for byte, including manifest SHA-256
`fe1a487a8782fc61f5ffb1aa02e7d61d0debcfa32dc5a118350c9e7c62ace8a3`.
Both Gold links passed the load and allocated-section comparisons.
Both Gold packages and both independent Phase 3A BFD builds reproduced
retail SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. BFD agreed
on 67/67 files.

Omitting each new object independently broke the link. Each isolated
source mutation changed exactly the predicted byte in the object and
in both linked outputs. Both retail checks rejected each mutation.

| Object | Source value | Object offset | Raw ELF and package offset |
| --- | --- | ---: | ---: |
| `ab_jigen_a.o` | `m_texid` 4 to 5 | 0x2FB4 | 0x184E64 |
| `gim_test2.o` | `objw->stat1` 13 to 12 | 0x4A4 | 0x12234C |
| `game.o` | `SysGbl.n_objw` 128 to 129 | 0x164 | 0x090C34 |

`kl2.py verify` passed 7,658/7,658. Comparing `check --all --json`
against `post-stage28b-main.json` found zero changed function results,
new flags or link diagnostics. Only the order of the Jigen records
changed. Both CI modes passed. Private WSL pytest passed 1,182 tests
with zero skips. Private receipts are under `local/stage28a/` in the
Stage 28A worktree, including `summary.json`, `gold/controls/` and
`final/`.

## Gold with function sections

The Stage 28A mixed link on main owned 1,716,864 bytes of retail
`.text`. Starting with `742a5b6`, two independent experimental links
reproduced retail with **1,970,640 of 2,285,332 bytes (86.2299%)**.
The gain is 253,776 bytes or 11.1046 percentage points. Both runs
used the existing pinned Gold reader. Phase 3A BFD, the checker,
the ledger rules and the two distinct progress denominators are unchanged.

| Contribution | Inputs | Linked functions | Function bytes | Internal padding | Compiled .text | REL |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Requalified Stage 28A cohort including the longer Smoke | 432 | 6,628 | 1,714,440 | 12,144 | 1,726,584 | 51,258 |
| Additional complete objects | 8 | 207 | 38,084 | 412 | 38,496 | 3,120 |
| Native function sections | 37 | 751 | 205,560 | 0 | 205,560 | 6,638 |
| Total | 477 | 7,586 | 1,958,084 | 12,556 | 1,970,640 | 61,016 |

The 440 complete objects include the data-only `ht_gblpara.c`, which
contributes zero text bytes. Excluding all padding still gives **85.6805%**
of the entire text section. The 314,692 other bytes come from retained
code. The ledger's byte count includes each mapped function's whole span.
The Gold count uses actual input sections in the final link map.

### Qualifying a batch

The old single-base requirement could leave thousands of exact bytes
out because of one missing function or an assembly routine in the same TU.
`tools/tests/gold_sections.py` keeps the complete-object path and compiles
the selected TUs a second time with `-ffunction-sections`. The ordinary
object must independently reproduce every selected unflagged ledger
body. The preprocessed sources must agree. The second object must have
one zero-offset function per named text section with the same size and
alignment, and an empty `.text`. Gold receives compiler outputs directly.
Every surviving instruction, relocation, data interval and symbol is
checked again in the combined graph. A jump table may use a new section
base only if every original target within its function remains identical.

All 493 TUs go through the checker. The first pass established 472
providers. Five more used declarations or consumers established by the
first pass. No earlier manifest supplies placement evidence. The driver
checks the admitted source set, prints failures and ranks unlinked
ledger bodies by source. A changed cohort needs inspection before
refreshing its membership digest. The previous whole-object drivers
keep their own membership and entry points.

- The eight additional whole objects are `h_cdvd`, `h_event`, `h_sound`,
  `disp`, `interfac`, `td_job`, `okio` and `sfxbios`. The Smoke extension
  adds 9,716 function bytes and four internal alignment bytes. All 6,627
  previous functions and 51,138 REL sites, types and destinations remain.
  Of the previous inputs 359 have the same hash, 67 differ only in
  `.mdebug`, and five also renumber local names in `.strtab`. Smoke now
  refers to its added body through `.text` at two existing sites.
- The map accounts for 27 discarded functions and one unused four-byte
  private `.sbss` reservation in `hr_prm.c`. The instruction at 0x001BE31C
  makes the entry of `oktest` a delay slot. Its 40 bytes stay retained.
  The previously reserved eight-byte suffix in `ab_particle_model.cc`
  stays out. Empty marker sections and gaps contribute zero.
- Six inputs need references to discarded functions. A second assembly
  with a separate `.weak` directive file changes only the bindings and
  corresponding REL symbol indices. The compiler listings and all
  allocated section bytes agree. Strong retained definitions satisfy
  33 direct jumps or calls, two HI/LO pairs and one stored callback.
  The latter five fields in `popuka.c` require the independently verified
  addresses of the flagged `DrawObj` and `SupGhost` bodies. Neither counts.
  A private pool requires every word to be anchored. For 66 loads in
  retained functions the compiler and retail agree on the sequence of
  GP offsets and destination registers, including repetitions.
- For `taka_ot.cc` and `tk_ssmk.cc` the only read-only bytes are an
  unreferenced GCC type name. A separate `-fno-rtti` build is accepted
  only when every function qualifies and the comparison with the default
  sectioned build loses just the unused type information. Its code,
  relocations and remaining data agree. The checker always uses its
  standard flags.

### Placement evidence

- The object layouts and retail references place `cb_stack` at 0x00338670,
  `klworks_flag`, `dl_status` and `ret_gameread` at 0x003FAD80/84/88,
  and `klwcnt` at 0x003FADCC. All 12 references to `klwcnt` come from
  `disp.c`. The definition of `disp_mask_flag` in `td_job.c` already owns
  0x003FAF2C. Only the header declaration of `after_puppet_dst` remains.
  There is no retail reference to place the former tentative definition.
  The demo location is insufficient evidence. The two title pad pointers
  are private to `TitleDraw` at 0x003FC4D4 and 0x003FC4D8.
- Tentative globals in `h_event.c` and `h_sound.c` resolve to retained
  definitions. They add no compiled storage. The 0x2800-byte `EvRestart`
  extent at 0x0040C180 ends exactly at the independently anchored
  `tblMax` input at 0x0040E980. Consumers of each 176-byte `cvpm`, `cvbg`
  and `cvpo` export independently establish the contiguous zero block
  in `h_vpm2.c` at 0x00331A30.
- The eight consecutive 40-byte light records start at 0x0036E920.
  `_nkLightInit`'s HI/LO pairs put `nkLgt0200_00` at 0x0036E948 and
  `nkLgt0400_00` at 0x0036E998. GP stores and loads at 0x002D021C,
  0x002D186C and 0x002D188C place the four-byte `D_3FC060` pointer.
  The combined graph also checks the consumers of packed light colours,
  message fields, font codes, draw coordinates and point event numbers.
  A value that resembles a pointer requires structural evidence before
  it can remain a literal.

### Reproducing the checkpoint

Run from the repository root on Linux or WSL with the setup compiler,
the pinned Phase 3A tools and `GOLD` set to the absolute path of the
qualified `prepare-gold --reader` executable. Keep the compiler cache
private and stable between the two steps. The input receipt includes
the actual paths of its objects, assembly and preprocessor outputs.
Use new directories for each replay.

```sh
export PYTHONPATH=tools
py="$HOME/.cache/kl2/venv/bin/python"
work=$(mktemp -d)
mkdir -p local/phase3b-research/stagesections
out=$(mktemp -d local/phase3b-research/stagesections/run.XXXXXXXX)
"$py" tools/tests/gold_sections.py prepare --snapshot "$work/inputs" > "$work/prepare.log"
pin=$(awk '/^Snapshot SHA-256 / {print $3}' "$work/prepare.log")
"$py" tools/tests/gold_sections.py link --snapshot "$work/inputs" --pin "$pin" --gold "$GOLD" --out "$out/a"
cmp game/SLUS_201.51 "$out/a/mixed/SLUS_201.51"
```

Two isolated caches exposed at the same paths agreed on the checker
report, 1,479 standard intermediates and 133 additional inputs.
All eight Gold products and 67 BFD files agreed byte for byte. The
manifest SHA-256 is `1b4a38728a471f52ad79e4bf759fbe88aefb9e560ccc856f28957837b505e433`.
Both raw links passed the allocated-byte comparison. All four packages
reproduced the original 3,208,684 bytes with SHA-1
`8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

Each of the 46 independent omissions prevented a link. For every new
or extended provider a one-byte source change produced just the predicted
byte in the object, raw link and package. Both retail comparisons rejected
each mutation. Two further interventions inside `OkReLoad_tim` and
`GimLoad` changed file offsets 0xD3F3C and 0x1143D8 respectively. Removing
any of the six bindings or either RTTI variant also blocked qualification.

Both CI modes, `verify` and 1,239 tests passed with zero skips. The
private evidence in this checkout is under `local/gold85/final/` and
`local/gold85/gates-final/`. The two maps and manifests are under
`local/phase3b-research/stagesections/final/`. The local WSL shortcut
`bash local/gold85/replay.sh` runs the two builds with fresh caches and
compares the products. The last paired run took 28.6 seconds to compile
and 34.1 seconds to link, excluding investigation and negative controls.

### Where the remaining bytes are

Only 12,980 ledger body bytes remain outside the link. A second
comparable gain needs new matches. Enemy Wave A still includes the
unmapped `main2__Fv` test routine. In Klmot, all 41 switch targets
in the shared read-only section land four bytes beyond their retail
destinations. The incoming graph cannot accept the table.

Intersecting the retained input ranges with the ledger and symbol map
accounts for all 314,692 bytes. The 75 unlinked bodies above, 2,436
bytes after ledger bodies and eight unmapped bytes leave 299,268 bytes
in 1,069 unmatched spans. Of these, 139 spans cover 108,880 bytes before
`sceGsResetGraph` and 930 cover 190,388 bytes from there to the end of
`.text`. These are address ranges including alignment. The boundary
alone does not identify the source of a function.

The private `opportunities.tsv` ranks 91 contiguous gaps. In the earlier
range the three `DrawSfxKlonoa` variants total 13,448 mapped bytes across
two gaps and share a scheduling problem after `c.lt.s`. The ten entries
from `CPacketStrip::DrawNormal` through `CBasicModel_MakePacket` span
6,232 bytes. See the [near misses](status.md#near-misses) before
retrying either group. None of these estimates contributes to coverage.

## Gold after cd49

On `03eabf5` (PR #140), two clean links of the integrated tree reproduced the
3,208,684-byte NTSC-U executable. **Gold remains experimental.** Phase 3A BFD
is the sole operational build. The linked image still uses retained ranges.

| Checkpoint | Inputs | Functions | Bodies | Bodies / text | Internal padding | Compiled text | Share of text | Relocations |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| PR #139 | 477 | 7,586 | 1,958,084 | 85.6805% | 12,556 | 1,970,640 | 86.2299% | 61,016 |
| After `cd49` | 614 | 8,683 | 2,253,416 | 98.6034% | 14,196 | 2,267,612 | 99.2246% | 70,506 |
| Gain | 137 | 1,097 | 295,332 | 12.9229 pp | 1,640 | 296,972 | 12.9947 pp | 9,490 |

Both percentages divide by the 2,285,332 stored `.text` bytes. Count a function
once, by its ledger source, address, symbol and emitted size. Count internal
alignment only inside compiler contributions in the final map. The separate
progress measure still covers 2,270,572 of 2,285,324 mapped bytes. It credits
each verified span up to the next entry, with the first eight bytes unmapped.

| Source | Objects | Functions | Body bytes | Internal padding | Text bytes | REL sites |
|---|---:|---:|---:|---:|---:|---:|
| Game | 491 | 7,773 | 2,076,592 | 13,604 | 2,090,196 | 63,636 |
| Reconstructed SDK including 120 kernel entries | 22 | 601 | 84,592 | 252 | 84,844 | 3,905 |
| Reconstructed runtime and startup | 5 | 107 | 9,956 | 204 | 10,160 | 605 |
| Newlib including 13 EE adaptations | 80 | 129 | 63,524 | 92 | 63,616 | 2,050 |
| libgcc | 16 | 73 | 18,752 | 44 | 18,796 | 310 |

One game object, `ht_gblpara.c`, contributes a four-byte `.sdata` word only.
The mixed `runtime/libgcc/eh/context.c` counts once under libgcc. Its 13 GNU
routines stay there. Following [the original census](status.md#original-cd49-results-before-pr-139),
the 11 EE unwind functions from 0x00319638 contribute 2,740 body bytes,
16 alignment bytes and 47 relocations to runtime. For that object the code
site, or the referenced function for frame records, determines attribution.

### How the inputs qualify

The driver first builds all 626 TUs with the ordinary checker options. It
selects 579 of those objects directly. The 35 further inputs use the same
options plus one recorded variant. It requires byte-identical preprocessing,
scans the compiler listing for inline assembly and rejects any flagged
function in the selected set. No compiler listing is edited.

- 32 objects use `-ffunction-sections`. Only independently verified bodies
  may enter. Discarded bodies supply no linked bytes. `sfxcalc.c` and `taro_movie.c` also require assembler
  `.weak` bindings derived from live references into retained code.
  The two listings must agree. `unchanged()` restricts differences to the
  binding and corresponding relocation symbol indices.
- Two whole objects use `-fno-rtti`. `check_no_rtti()` requires the removed
  type metadata to be unused and the code, remaining data, symbols and
  relocations to agree.
- One whole object uses `-fdata-sections`. The compiler emits 17 separate
  eight-byte local descriptors. The proof rejoins them in order, checks
  the complete symbol inventory and restricts code differences to the
  descriptor addends in 17 HI and 68 LO relocations. Final bytes and
  the resolved references must all agree with retail.

`gold_sections.py` pins both membership and the complete function and
relocation inventory independently of cache paths. Replaying PR #139's
archived objects against its manifest preserved all 477 sources and 7,586
bodies. All 61,016 old relocations retain their source, site, type and resolved
target. In 858 of them the operand spelling changed, for example from a
function section to `.text` or from `func_0031EFB8` to `calloc`.

`batch` and its validators check ownership, discarded inputs, retained
definitions, allocated bytes and symbol tables. New structural checks include
the following.

- Only already qualified peers may establish later placement. The proofs
  distinguish local pools, string pairs, vector and palette data, GP-relative
  words and references to the linker GP. Each tentative allocation needs
  independent bounds. An unused COMMON request may also lose to a strong
  retained definition if two independent consumers prove the target.
  Such a request adds no storage. SCOMMON still fails qualification.
- The 29 additional caller proofs split into 13 section pairs, 14 guarded
  callbacks and two pairs spanning table callbacks. The latter follow
  the table writers, caller indices and preserved registers, including
  branch and call delay slots. A matching low half alone is insufficient.
- Constructor proofs check the key, bounded loop behaviour and permitted
  stores. For legacy C++ exception data, the retail registration vector
  identifies the frame series. The proof decodes the records, checks
  prologue effects and handlers, and accounts for references across the
  boundary between retained and compiled data.

### Retail placement and code stability

Five source files changed. All 626 ordinary checker reports agree with
the integrated tree. Three ordinary objects differ. Six bytes in their
pre-link text changed, all in relocation addends. The six final instructions
agree with retail in both links.

| File | Independent evidence |
|---|---|
| `abe/ab_util.cc` | The GP store at 0x002D8558 addresses `rndnum` at 0x003FC068. Its halfword value 13, the private word at +4, the two pointers at +16 and the four mapped words from +24 through +36 place a 40-byte small-data block. The GP-relative addend now accounts for the local section and GP0. |
| `hoshino/h_menu.c` | Two pointers to unique strings and the mode words 1 and 0 place `MenuCont` at 0x00348990 immediately before `hMenuFuncTbl`. The five LO16 addends for `MenuGbl` lose the former 16-byte displacement. All still address 0x00416FE0, directly after the retained 32,768-byte `hPacketArea`. |
| `nakano/init.c` | The five DMA pointers already have definitions in `main.c` at 0x003FB900, 0x003FB904, 0x003FB908, 0x003FB914 and 0x003FB918. `game.c` supplies `ObjWorkBuff` at 0x00366BB0. Removing the duplicate tentative declarations changes no text. |
| `take/motip.c` | The existing four-float table switches to `.data`. `.previous` returns to the caller's actual input section even with split functions. The ordinary object is identical. The flagged routines stay outside the link. |
| `runtime/cxx/rtti.cc` | The seven consecutive 16-byte vtables from 0x003F5428 through 0x003F5497 belong to one read-only pool. Keeping that pool together when splitting writable data leaves the ordinary object identical. |

The definitions in `nakano/main.c` are unchanged. The linker resolves
`PsfxWorkBuff`, `p1_packet_buff` and `p1_ot_buff` to strong retained labels
at 0x00519500, 0x00619500 and 0x00639500. In particular, the tentative
size of the first buffer would overlap the second by 1 MiB. Each label
has two or more independent HI/LO consumers. The declaring object makes
no reference and claims no extent.

### Controls after cd49

For a fresh build, follow [the two-step procedure](#reproducing-the-checkpoint)
above with the integrated tree and the cached library sources from
[the toolchain guide](toolchain.md#separately-compiled-libraries).
Build each reader in a separate empty location using
`python3 tools/kl2build.py prepare-gold --reader --archive "$archive" --out "$dir"`.
Use a fresh name for `--out` on each run. The receipt records real
paths. To compare full products, expose independent caches, readers and
output directories at the same paths in separate private mount namespaces.

Both WSL reader builds used GCC and G++ `13.3.0-6ubuntu2~24.04.1`. All 61
Gold object files, `config.h`, `ld-new` and `ld.gold` agreed. The reader
SHA-256 is `ef820544a56d157e93a00107a4bc31bda11b578aba125b29c2067b64497a9265`.
The Phase 3A `text.o` pin changed with the integrated map. Removing only
address labels from the two generated listings leaves identical text.
There are 38 extra labels and two removed labels. All 2,285,332 bytes
and 41,342 normalised relocation records agree with PR #139.

- The independent builds agreed byte for byte on 1,878 checker intermediates,
  111 auxiliary inputs and all 82 files in each result tree. These include
  the 67 Phase 3A files and Gold's manifest, map, edges, raw ELF, linker
  script, retained assembly, retained object and package. The manifest SHA-256
  is `696c460f35b790b37f5eed08293db143607acda149673e628e9628df1ff905a3`.
- The raw links reproduced the allocated bytes and headers with no linker
  diagnostics. Both Gold and both BFD packages reproduced the complete file
  with SHA-1 `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. The plan has 3,580
  input ranges, 170 redirects and 1,473 stored pointers.
- Removing any of the 35 compiler variants or either binding independently
  prevented qualification. Each of the 137 new and 70 previous inputs
  selected for controls also blocked the link when omitted. Those 70 cover
  every prior input whose allocated sections, symbols or relocation records
  changed, including the two consumers of the revised `vtFireGlobal` extent.
- For each of the 207 cases, rebuild a clean twin and change one byte in
  a private copy of its source or an included file. Predict the linked offset
  and value before relinking. Require an identical map and exactly that
  difference in both the raw ELF and package. The allocated comparison
  and whole-file comparison rejected every mutant. 205 changes reached
  `.text`, one reached `.sdata` and one reached `.data`.

For the null pointer in `ab_243510.cc` the ordinary compiler rejects an
integer 1 without a cast. A cast on both sides of this private control
gave identical clean assembly and object bytes to the original, then
`0` to `1` changed only file offset 0x2FCE74. A second, negative-only run
used `-fpermissive` on both uncast sources. It reproduced both listings,
both objects and both linked results byte for byte. No permissive object
entered the build.

One libgcc mutation changed the callee of a jump. Four intermediate
objects also differed in non-allocated metadata. Mutating five GNU
product expansions invalidated their checker fingerprints as expected.
These were ordinary negative controls only. Every auxiliary compilation
retained the disjointness check for flagged functions.

`verify` passed all 8,694 entries. Comparing the complete check with
`local/integration/post-cd49-main.json` found zero changed results, new
flags or link diagnostics. Exit status 1 still records 14 flagged EXACT,
one DIFFER and two ERROR results. Both CI modes and 1,731 tests passed
with no skips in a private WSL namespace.

### Remaining text after cd49

| Reason | Startup | Game range | Library range | Total bytes |
|---|---:|---:|---:|---:|
| 73 unmatched spans (2, 22 and 49) | 184 | 2,808 | 11,760 | 14,752 |
| After verified bodies | 0 | 1,636 | 956 | 2,592 |
| Verified bodies outside the link | 112 | 0 | 256 | 368 |
| Before the first mapped function | 8 | 0 | 0 | 8 |
| **Retained** | **304** | **4,444** | **12,972** | **17,720** |

The range boundaries are 0x00100130 and 0x002FF760. Each of the 682
retained text pieces was intersected with the symbol map and ledger.
The remaining 11 verified bodies occupy eight objects.

| Object under `src/runtime/` | Bytes | Remaining obstacle |
|---|---:|---|
| `crt/frames.c` | 104 | `reg_frame` and `dereg_frame` emit a frame series without a matching registered entry. The pointer edits also changed several instruction bytes. |
| `crt/exit.c` | 8 | Changing the zero argument replaces the delay-slot move with a different instruction. |
| `cxx/delete.cc` | 120 | Negating the null test also changes the call argument in the delay slot. |
| `libgcc/pure.c` | 8 | Tail jump to `__terminate` with an empty delay slot. |
| `newlib/libc/calloc.c` | 44 | Changes to the forwarded operands disturb multiple instruction bytes. |
| `newlib/libc/errno.c` | 12 | The first field lies at offset zero. The wrapper loads the reentrancy pointer directly. |
| `newlib/libc/malloc.c` | 56 | Address changes affect the pointer loads or relocations in the two wrappers. |
| `newlib/libc/mlock.c` | 16 | Both empty lock routines contain only the return and delay slot. |

The last seven pass individual placement. None has a qualifying one-byte
source control yet. Four other TUs emit zero text. `cvar.c` and `okmain.c`
lack a complete data placement. `camedit.c` and `nakano/motip.c` have no
allocated payload. Across all 8,694 ledger entries the body sizes total
2,253,784 bytes (98.6195%). Further growth beyond that body total requires
new verified code.

The ignored `local/gold95/` directory holds reader logs, the build receipts,
`independent.json`, `profile-drops.json`, `controls/complete-links-results.json`,
`final-audit/` and `gates-final/`. The private `replay.sh` checks the two
readers and rebuilds both sets of products in fresh caches. The original
link directories are `local/phase3b-research/stagesections/linkA/final/`
and `linkB/final/` under the same parent. The private reports include the
per-byte residual ranges, old-to-new comparison and control predictions.
