# Status, findings and blockers

The project's memory between sessions. Update it whenever you record matches, find something others
need, hit a blocker or give up on a function. Keep it short:

- one line per item;
- delete or rewrite what stops being true;
- say how each fact was established.

## Baseline and current numbers

### Now (game, linked libraries and experimental Gold)

| Measure | Current |
|---|---|
| Compiling TUs | 626 of 626 |
| Compared functions | 8,711 |
| EXACT | 8,708, including 14 flagged for inline assembly |
| DIFFER / ERROR | 1 / 2 |
| Verified ledger | 8,694 of 8,694 in 621 TUs (487 C, 134 C++) |
| Functions | 8,694 of 8,767 (99.17%) |
| Mapped bytes | 2,270,572 of 2,285,324 (99.35%) |
| Estimated game range | 7,773 of 7,795 functions, 2,091,832 of 2,094,640 bytes (99.87%) |
| [Experimental Gold](phase3b-plan.md#gold-after-cd49) | 614 inputs, 2,267,612 of 2,285,332 text bytes (99.2246%), 70,506 relocations |
| Gold function bodies alone | 8,683 functions, 2,253,416 of 2,285,332 text bytes (98.6034%) |
| Whole executable | Phase 3A BFD. Gold remains experimental. |

### Experimental Gold on the integrated tree

PR #139 on `b756f65` linked 477 inputs, 7,586 functions and 1,970,640 bytes (86.2299%).
The new link on the 626 TUs after PR #140 (`03eabf5`) keeps those functions and all 61,016
previous relocation sites and targets. The ledger still measures individual functions against
retail. Its mapped spans exclude the eight bytes before the first function.

| Source | Inputs | Functions | Body bytes | Internal padding | Text bytes | Relocations |
|---|---:|---:|---:|---:|---:|---:|
| Game | 491 | 7,773 | 2,076,592 | 13,604 | 2,090,196 | 63,636 |
| Reconstructed SDK and kernel | 22 | 601 | 84,592 | 252 | 84,844 | 3,905 |
| Runtime and startup | 5 | 107 | 9,956 | 204 | 10,160 | 605 |
| Newlib including EE adaptations | 80 | 129 | 63,524 | 92 | 63,616 | 2,050 |
| libgcc | 16 | 73 | 18,752 | 44 | 18,796 | 310 |
| **Total** | **614** | **8,683** | **2,253,416** | **14,196** | **2,267,612** | **70,506** |

Count `context.c` once under libgcc and its 11 reconstructed EE unwind functions under runtime.
One game object supplies only four data bytes. All verified game and SDK functions participate.

- Of the 17,720 bytes in retained text, 14,752 belong to 73 unmatched spans, 2,592 follow
  verified bodies, 368 belong to 11 verified functions and eight precede the first function.
- The frame registration pair lacks a matching registered frame series. Seven other objects
  pass placement but lack an isolated one-byte source control. The [link plan](phase3b-plan.md#remaining-text-after-cd49)
  lists each exclusion and the failed controls. Four game TUs outside the link emit no text.
- Two clean Gold links and both 67-file BFD builds reproduced retail. Each of 207 independent
  omissions blocked the link. Each source mutation changed the predicted byte alone in both
  the raw link and the package. See the [controls](phase3b-plan.md#controls-after-cd49).
- `verify` passed 8,694/8,694. Comparing `check --all --json` with `post-cd49-main.json`
  found zero changed results, new flags or link diagnostics. The known exceptions below
  still give exit status 1. Both CI modes and 1,731 tests passed with zero skips.

### Integrating `cd49` after PR #139

Starting from the 7,661 entries on `b756f65`, `check --record` on 191 TUs reproduced the
`cd49` ledger byte for byte. `verify` confirmed every entry. `progress` gained 1,033 functions
and 284,516 mapped bytes. The two matches already in PR #139 use that revision's bodies.
`OkLoad_tim` now calls `calloc` by name. The only change to an existing ledger row is the
emitted size of `oktest` (see below).

`check --all --json` and `compare` against `post-gold86-main.json` found 1,033 gains, all
unflagged EXACT. Of these, 1,015 were absent, nine were DIFFER and nine were flagged EXACT.
No results regressed and no new flags or link diagnostics appeared. The full check still
exits 1 for the flagged matches, `GetInterPolateAxis` (DIFFER) and two unmapped functions (ERROR).

### Original `cd49` results before PR #139

Against `742a5b6` (7,659/8,730 functions, 1,984,328/2,285,324 mapped bytes), `verify` retained all
previous entries and `progress` gained 1,035 functions and 286,244 mapped bytes. The map gained
38 entries, moved one and removed one false cut. The byte denominator and the eight uncovered
bytes before the first function are unchanged. See [toolchain](toolchain.md#separately-compiled-libraries)
for the measured profiles, library provenance and cache requirements.

| New verified entries | Functions | Emitted bytes | Mapped bytes |
|---|---:|---:|---:|
| Game | 114 | 107,256 | 107,504 |
| Other reconstructed SDK | 481 | 82,672 | 83,608 |
| EE kernel entry points | 120 | 1,920 | 1,920 |
| Reconstructed runtime and startup | 111 | 10,188 | 10,408 |
| External newlib | 122 | 56,132 | 56,372 |
| EE adaptations of newlib | 13 | 7,520 | 7,544 |
| Other external libgcc | 69 | 12,420 | 12,544 |
| External libgcc with GNU product macro | 5 | 6,340 | 6,344 |
| **Total** | **1,035** | **284,448** | **286,244** |

`python3 tools/kl2.py check --all --json` and `compare` against the base snapshot found 1,035 changed
results, all unflagged EXACT. No compile failures or new link diagnostics appeared. The command still
exits 1 because of the cases below. Both CI modes and 1,475 pytest cases passed with zero skips.

### Game code and compiler findings

- The game estimate uses `[0x100130, 0x2FF760)`, from `abGetKlonoa` up to `sceGsResetGraph`.
  Startup precedes this interval. The SDK and linked runtimes follow it. It is an address breakdown,
  independent of `progress`. The baseline covered 7,659 functions and 1,984,328 bytes in this range.
- With `check src/nakano/klmot.c --diff`, the three Klonoa draw routines cover 13,448 bytes.
  The shared VU0 helpers keep the assembler mode through compiler-generated delay slots. Switching
  off the initial `.set noreorder` at the measured sites changed 24 functions in 18 TUs (27,088 bytes).
  The allowed forms and negative cases are in [matching](matching.md#inline-asm-and-hardware-helpers).
- `check src/harada/h_vpm2.c src/take/motsys.c src/take/sfxcalc.c --diff` covers 232 more mapped
  bytes (152 for `hm_vpclip`, 56 for `CopyRotMatrix` and 24 for `GetRegister`). At 0x101854..58
  `hm_vpclip` reads the clip flags into v0 and masks them before the return. A C mask moved
  into the delay slot. Binding v0 in the read helper kept the header line in STABS.
  `CopyRotMatrix` loads three full columns before writing any XYZ components. GCC rejects a direct
  conversion from TI to DI. At 0x214778..0x214780 the VU bounds stores precede a single `nop`.
- The calls at 0x2239AC and 0x228E2C
  identify separate Pendulum and Viking balloon tests at 0x223810 and 0x228C70. Their literal groups
  start at 0x3F92E0 and 0x3F9478. The VU square roots at 0x223080 and 0x228D28 transfer through a2.
  In `RayCrsObj` f0 is overwritten after the transfer, but the transfer is present in retail.
- `asm OkfGetDis` ends in a return at 0x1BE31C. Its delay slot coincides with the first word of
  `oktest` at 0x1BE320. The latter's ledger size is now 36 plus four alignment bytes, previously 40
  emitted bytes. The two mapped spans and their retail bytes are unchanged.
  `OkReLoad_tim` has a 64 KiB buffer (4,096 quadwords). `OkObjPolyHitB` keeps the initial maximum distance separate.
- `check src/abe/ab_shadow.cc --diff` recovers 6,728 mapped bytes. Passing the start vertex by const
  reference to `ShadowStrip::Begin` resolved 0x2B4538. A typed colour union and chained clears
  resolved `ab_particle_model.cc` at 0x2A7048. At 0x2D24C8, moving the vertex view into its accessor
  changed the GCC `.gcse` table from 277 to 281 buckets and removed the final five differences.
- The `Strip(0)` call in `ab_ptmodel.cc` preserves the demo's loop in the scheduler's input.
  Five packet routines retain their demo `s32` result type. Calls at 0x26C148, 0x26C508 and 0x2D3EB8
  discard v0. Returning a value or changing the signature can alter the generated code.
  At 0x2CC128 the beam scale uses f3, leaving f2 for the slope loaded at +0xF8.
- At 0x2D8570 the grid angle table starts at 0x65C2D0. The flag read at 0x2D86AC guards its
  initialisation at 0x2D8734. The spiral draw at 0x2CAF30 depends on XYOFFSET. At 0x292200..0x292CB8
  a const quadword pointer preserves the original source while the lightning effect overwrites the copy.
- The call at 0x2DE048 and the vptr write at 0x2E0328 identify the barrier constructor and its table
  at 0x3F1D60. The wave texture starts at 0x3D0C60, after the sine table. Its palette begins at
  0x3D2C80 and the combined data ends at 0x3D2CD0. The pole copy at 0x2FC6D8 uses register 14 before the call at 0x2FC6E0.
- At 0x278C80 the model setup initialises eighteen entries. At 0x243514 the anime singleton uses
  0x3FBE74. The call to the initialiser is at 0x2791A0. The constructor array at 0x33191C points to 0x2553E0, then 0x256070.
  The Taki B callback is 0x2D4248.
  The energy effect installs its two callbacks at 0x25E428 and 0x25E438.

### Retail boundaries, library evidence and remaining work

- `tools/tests/test_runtime_libraries.py` lists the corrected entries, last transfers and zero padding
  in each block. It compares the map and the real object on both sides of each split. The memory card
  boundary moved from 0x310F0C to 0x310F08. The cut at 0x3292D0 interrupted a data dependency in
  `sceTtyHandler`. Five branches from the first half enter the second. The callback is 0x329248
  (0x329620/28). No independent direct entry, pointer or HI/LO materialisation for 0x3292D0 was found.
- At 0x32A4A4 the SIF handler setter returns with a store in its delay slot. The separate function at
  0x32A4B0 selects a table by command sign and clears only the handler. `__muldi3` returns at
  0x31A448. Three pointers at 0x3F1CA4, 0x3F1CAC and 0x3F1CB4 identify the separate `__pure_virtual`
  tail jump to `__terminate` at 0x31A450. The split adds eight bytes of code to the latter alone.
- The SJLJ dispatcher and C++ handlers also have independent PC and size pairs in the retail frame
  records at 0x3DA238..0x3DAB80. The default handler at 0x3DA214 points to 0x319190. At 0x3DA218
  the initial context getter is 0x3192A8. `eh_context_static` clears 16 bytes at 0x661AD8, checks
  0x661AE8 and installs 0x661AF0. `__main` tests 0x661AD0. The frame list head is 0x661B20.
- The frame table at 0x331900 has five addresses followed by zero. Entries 0x331968 and 0x33197C
  call `reg_frame` and `dereg_frame`. The registration object at 0x3FCA48 occupies 24 bytes.
  `check src/runtime/libgcc/eh/context.c` reproduced the 13 public SJLJ routines and 11 separately
  reconstructed EE unwind functions from 0x319638. The latter count under reconstructed runtime.
  With the stock GNU DWARF path, `throw_helper`, `__throw` and `__rethrow` yielded 920, 364 and 376
  bytes. Retail needs 816, 476 and 484. Both callers read the returned frame cursor before their next
  call. It can point to a local frame, a lifetime assumption specific to the observed EE build.
- `check src/runtime/cxx/*.cc --diff` reproduced all 94 functions. The empty exception specification
  on the deallocator generated calls to `__check_eh_spec` and `terminate` at 0x31DAC0 and 0x31DAE8.
  The throw sites identify the four vtables at 0x3F5150, 0x3F5168, 0x3F52D8 and 0x3F52F0, each with
  three adjustment/callback pairs. The derived destructors are at 0x31BD58, 0x31E020 and 0x31E0B8.
- `check src/runtime/newlib/libc/mallocr.c --diff` needs 16-byte alignment (0x31F63C) and newlib's
  narrow `size_t` subtraction (0x31F78C). The 256 relocated pointers of `__malloc_av_` agree with
  0x3DB760. `_impure_ptr` is the word immediately before it. The power-of-ten arrays at 0x3F59E0,
  0x3F5AA8 and 0x3F5AD0 occupy 200, 40 and 40 bytes. The call at 0x322EC8 resolves `_mbtowc_r`.
- `check src/runtime/newlib/ee/*.c` covers 13 functions and 7,544 mapped bytes. The three source
  adaptations are listed in [toolchain](toolchain.md#public-runtime-inputs). External libgcc contributes
  five integer routines with one original `umul_ppmm` expansion each. See the [asm rules](matching.md#inline-asm-and-hardware-helpers).
- `check src/sdk/syscalls.c` covers 120 of 137 contiguous kernel entries at 0x327A80..0x32830F.
  Each loads a signed selector, issues one trap and returns. The other 17 lack a settled interface.
  Their names are in `test_kernel_wrappers_have_an_evidenced_interface_and_one_trap`.
- `check src/sdk/libkernel.c` covers 59 entries. The interrupted thread query in `iWakeupThread`
  and `iSuspendThread` sets v1 to -47 immediately before the trap at 0x328E20 and 0x328F38.
  These two calls are separate from the 137 kernel entry points above.
- `asm VSync` shows the final acknowledgement of INTC_STAT bit 2 in the return slot at 0x32835C.
  The signed displacement is -0x1000 from 0x10010000 in `$at`. `VSync2` calls `SetVSyncFlag`
  at 0x32836C, waits for the volatile status bit or kernel flag, then reads the saved result at sp+8.
- `check src/sdk/sifcmd.c src/sdk/iopreset.c` covers 15 and 4 routines. `sceSifInitCmd` stores
  the incoming DMA address at 0x32A1F4 and enables interrupts at 0x32A2A0 and 0x32A3F0. The command
  handler at 0x32A70C reads the command into v1 after the void interrupt call at 0x32A704.
  `sceSifRebootIop` counts the ten-byte `"rom0:UDNL "` prefix and one terminator against the 80-byte
  limit at 0x32D1C4. It calls `sceSifResetIop` at 0x32D254.
- `test_mmio_operands_and_gif_reset_callers` checks 29 address pairs for 23 fixed ports in six SDK
  TUs. All nine calls to `sceDevGifReset` precede VIF1 reset without consuming v0. In
  `sceGsExecStoreImage`, `ee_gs_busdir` completes 0x12001040 at 0x300DD4. C clears the port in
  the delay slot of `GsPutIMR` at 0x300DE4. All 23 functions in `libgraph.c` now match.
- `check src/sdk/libcdvd.c` covers 48 functions. The call at 0x30FCC8 targets `cdvd_exit`, whose
  tail jump to `DeleteSema` releases its frame at 0x30E4D4. The MSF conversion starts separately
  at 0x30E4D8 and allocates its own frame at 0x30E4EC. `sceCdInit` uses the client at 0x65F8C8
  and mode at 0x65F990. The RPC and cache calls establish the eight-byte TOC reply at 0x65E4C0,
  0x90-byte edges, 0x18-byte read and 0x314-byte chain requests, 12-byte TOC request, 0x810-byte
  TOC buffer ending at 0x65F450 and four-byte seek argument there.
- `test_cd_publication_before_signalling` checks ten final state stores and ID loads in the delay
  slots of `SignalSema`. In `cdvd_exit`, substituting `&sceCdCbfunc_num` for `&cb_semid` in the
  barrier alone preserved all 48 byte matches. The checker now verifies the ID at each call site
  in both C and preprocessed input. See [matching](matching.md#inline-asm-and-hardware-helpers).
- `check src/sdk/kprintf.c` reproduces all six routines. The common sign extension in `ftoi` at
  0x329864..0x32986C leaves `dsra32` in the return slot. DSRLV at 0x32983C relies on the EE shift
  count, including when the C expression yields -1. `printfloat` passes the result at 0x329A54.
  `sceTtyWrite` at 0x3293E0 counts incoming characters separately from the 256 outgoing bytes
  because an LF can require two bytes. It waits for the completion handler before returning.
- `check src/runtime/softfloat/unpack.c` reproduces both float and double. The zero exponent paths
  at 0x31BFAC and 0x31AB80 store class 2 regardless of the fraction. The public GCC path differs.
- `check src/sdk/libvu0.c src/sdk/devvu.c` reproduced 35 and 27 functions. The former uses assembler
  scheduling for VU stores in return slots. The ABI at 0x302860 and 0x3028A0 passes or returns a
  quadword union by value. The VIF1 FIFO loop at 0x3036F8 needs `volatile u128 *` on the access.
- `asm sceVu0RotTransPers` places `vftoi4` in the branch slot at 0x30562C. `sceVpu0Reset` uses
  the two VIF quadwords at 0x3D9660 and writes the second to the FIFO in the return slot at 0x305838.
- `asm sceVu0TransposeMatrix` and `asm sceVu0InversMatrix` show eight interleaves at 0x304C08..24
  and the same first seven at 0x304C60..78. `ee_transpose_columns` forms four rows for the transpose
  and three for the rigid inverse. VU0 computes the inverse translation. C supplies the integer
  loads and stores. The two functions emit 68 and 108 bytes and cover 72 and 112 mapped bytes.
- `check src/sdk/libmc.c src/sdk/libpad.c --diff` covers 24 and 30 functions. The memory card
  client masks file attributes before copying the record. Pad open receives the IOP buffer at +0x14.
  The GS diagnostics at 0x3F2F20 and 0x3F3420 are selected by the HI/LO pairs at 0x2FFB28/2C and
  0x3018B8/BC. The IPU palette and quantiser occupy 112 bytes from 0x3D9690.
- SIF binds, request sizes and reply loads constrain the CD/DVD buffers from 0x65E4C0 to 0x65FA83.
  For sound, 0x30DC08 and 0x30DCB4 store two callbacks at 0x3D9710 and 0x3D9740. 0x30DE8C..A4
  specifies a 0x1000-byte stack at 0x65D300. The RPC reads at 0x30DF60 and 0x30E01C establish only
  eight bytes at 0x65E400. Heap binding at 0x32C4DC and reset DMA at 0x32D064 establish 0x665100
  and 0x665540. The linker symbol `_gp` at 0x3FE070 owns no storage (0x100034/48, 0x328D7C/88).
- Motion compensation at 0x313750..0x314557 reads the DMA tags and scratch buffer through
  0x3D9804 and 0x3D9808. The eight luma and eight chroma callbacks start at 0x3DA108 and 0x3DA128.
  Moving the two scaled coordinates to local variables resolved `_motionComp0`. Using a local
  picture type for the comparison in `_getAllRefs` changed scheduling and register allocation.
- MPEG field counts at 0x3DA1B8 use the low four bits and a stride of four (0x318230..60).
  The 0x314558 span still includes multiple routines. The jump at 0x3146DC and the table at
  0x3DA108 suggest another entry at 0x3146E8. Its MMI body is unproved, so the map stays unchanged.
- `GetInterPolateAxis` still emits 1,204 bytes against 1,176 with raw assembly.
  Handwritten loops use signed `addi`, branches or microprogram calls. Empty returns at 0x1388E8,
  0x219918 and 0x219920 have no proven interfaces. The demo at 0x2173C8 has a 0x130 frame against 0x110 at 0x263730.
- `_fstat_r` has 12 zero bytes after the return sequence, beyond the padding limit.
- No new mixed-link claim follows from the function ledger. The existing unmapped `main2` and
  `CTexManager::Initialize` remain outside it. The executable, compiler, public archives, private
  objects, trial sources and `check --all --json` snapshots stay outside Git.

### Gold with function sections

- Starting at `742a5b6`, two clean `tools/tests/gold_sections.py` runs
  reproduced retail. All 432 Stage 28A providers requalified. Smoke added
  9,720 bytes, eight more whole objects added 38,496 and 37 objects with
  separate function sections added 205,560. [Method, controls and replay](phase3b-plan.md#gold-with-function-sections).
- `check src/okanoyo/okio.c -f OkReLoad_tim --diff` gave unflagged EXACT
  at 0x001D2E98 (724 bytes, four bytes of padding). As in `OkLoad_tim`,
  the final CLUT bit is zero-based. Explicit 16-bit wrapping of the base
  pointer lets GCC reuse the 0x10000 constant for the table above the
  buffer. A plain update and casts left the three words at +0x1D8.
  The expression is an inference from the signed halfword and compiler dumps.
- `check src/take/sfxbios.c -f GimLoad --diff` went from nine words to
  unflagged EXACT at 0x00213298 (1,000 bytes). The nested CLUT coordinates
  and final base calculation follow `OkLoad_gim`. This reconstruction is
  inferred. The demo agrees on 25 variable locations, four block boundaries
  and 11 relative line addresses. GCC eliminates the unused result here.
- `check --record` added only those two rows. `verify` passed 7,661/7,661.
  `compare` on the two `check --all --json` reports found only the two
  improvements. The declaration and map changes alone changed no results.
  There are no new flags or link diagnostics. The full check still exits 1.
  Both CI modes and all 1,239 WSL tests passed with zero skips.
- The Gold report ranks unlinked ledger bodies by source. Only 12,980
  such bytes remain. The largest are Enemy Wave A (5,152), Klmot (2,356),
  Shadow (1,620) and Take's Motip (1,556). More substantial gains require
  new verified functions. Keep `ab_particle_model.cc`'s partial suffix
  and the entry that shares a delay slot in `okcam.c` retained.

### Stage 29B-Smoke

- `check src/abe/ab_smoke.cc -f func_002C0DD8 --diff` confirmed
  unflagged EXACT at 0x002C0DD8 (9,716 bytes plus four bytes of
  padding). `--record` added only this function. The in-place VU0
  matrix product alone passed `verify` (7,658/7,658) and changed
  none of the 7,694 results against `post-stage28b-main.json` on
  `d3795d6`.
- With `ee-gcc 2.9-ee-991111-01 -O2 -gstabs -fno-exceptions -da`,
  the initial draft and four trials differed by 9, 7, 7, 202 and
  0 words. Only s1 and s2 produced identical text. Loading both
  coordinates by value in s3 moved the Y load ahead of the X test.
  Binding them by const reference in s4 kept the Y load at +0x124
  after the branch at +0x118. Dumps are in `local/stage29b-smoke/`.
- The `.gcse` table stayed at 971 buckets. Count plus one moved
  from bucket 917 to 362 and the GIF index from 384 to 592, just
  before the rotation pointer at 596. Their PRE pseudos 2301, 2312
  and 2313 survived `.lreg`. In `.greg` they spilled at sp+0xF8,
  +0x108 and +0x10C respectively. MFIFO stayed at sp+0x100.
- `verify` passed 7,659/7,659. `check --all --json` and `compare`
  found only the new match, with no regressions, new flags or link
  diagnostics. Read-only Gold screening passed for all 31 functions
  in Smoke (`ownership.text_base` 0x2C0DD8, `batch.provider` OK).
  No Gold link or admission ran.
  Both CI modes passed. Private WSL pytest passed 1,167 tests
  with zero skips.

### Stage 28B-Sniper

Full-TU checks with `ee-gcc 2.9-ee-991111-01 -da` on `4380abe` left
two unflagged near misses with no checker notes. Each stopped at ten
cumulative trials without improvement. No text occurred three times,
including the initial outputs. Drafts and dumps are private under
`local/stage28b-sniper/`. The ledger and SDK are unchanged.

- Smoke A (`func_002C0DD8`, 9,716 bytes plus four padding bytes) went
  from 26 to 9 differing words in s5. Testing W as a boolean at all
  eight corners changed the `.gcse` expression table from 943 to 971
  buckets. The MFIFO index now spills at sp+0x100. Three PRE values
  survive `.lreg` and rotate slots in `.greg`. The GIF index (1887),
  rotation pointer (1895) and count plus one (1899) use sp+0xF8,
  +0x108 and +0x10C respectively. Retail uses +0x108, +0x10C and
  +0xF8. The in-place matrix helper passed isolated verification and
  comparison with zero changes and was removed after the trials.
- Shadow (`func_002B4538`, 4,660 bytes plus four padding bytes) went
  from 420 to 323 differing words in h11 and h12. An aligned origin
  passed by value recovered the copy from sp+0x60 to sp+0x70. Reusing
  the centre pointer for the clamp removed the extra sp+0x90 base.
  The frame is 0x210 instead of 0x240. At UIDs 1024 and 1044, `.gcse`
  replaces row pseudo 377 with 361. Both remain live across the cap
  projection. The first two projection calls are four bytes late at
  +0x578 and +0x784. The fan call matches at +0x95C.
- `verify` passed 7,658/7,658. `check --all --json` and `compare`
  against `post-stage27b-main.json` found no changes across 7,694
  functions, no new flags and no link diagnostics. Both CI modes
  passed and private WSL pytest passed 1,166 tests with zero skips.
  Read-only `ownership.text_base` and `batch.provider` gave the same
  results before and after. Smoke passed at 0x2C33D0. Both rejected
  Shadow for incompatible bases (0x2B3848, 0x2B4058, 0x2B51C0 and
  0x2B5350). No Gold link or admission ran.

### Stage 27B-Sniper 1

- Shougrd A (0x2BF828, 3,096 bytes) is unflagged EXACT. Keeping
  the clamp environment and initial cursor in caller scope let the
  colour reuse the Y rotation at sp+0x90, with UV state at sp+0xA0.
  In the previous inline draw, RGB stores used the matrix as their
  base from .rtl onwards. The separate W reads at +0x80C and +0x858
  and T before S restored the projection sequence.
- Smoke A (0x2C0DD8, 9,716 bytes plus four bytes of padding) stopped
  on the third identical text output. At +0x20A4 the camera product
  lost its line note by .lreg. An isolated in-place helper restored
  STABS without changing text. The 26 differences are seven spills
  assigned in .greg, including the MFIFO byte index at sp+0x10C
  instead of sp+0x100. The frame and matrix addresses match. Moving
  the GIF counter changed PRE order but moved the zero store from
  +0x1B8C. Both draft and helper stayed private.
- Against 3208db7, `kl2.py compare` found only the Shougrd addition.
  `verify` passed 7,658/7,658. Mapped coverage is 1,974,608 bytes
  (86.40%). Both CI modes and 1,166 private WSL tests passed with
  zero skips, new flags or link diagnostics. Read-only text base
  and provider checks passed for Shougrd at 0x2BF828 and the existing
  Smoke functions at 0x2C33D0. No Gold link or admission ran.

### Stage 27B-Sniper 2

No ledger change from 3208db7. Full-TU checks with `-da` reproduced
three private drafts. The stopping counts include the initial output
when testing for three identical diffs.

- Taki A, 0x2D24C8, 14 words. In `.cse` and `.lreg`, UIDs 659 and 661
  both write pseudo 409. Reload reuses sp+0x48 at +0x290 and +0x448.
  At +0x708, `.gcse` turns work+0x80 into a copy of s1. Identical
  outputs at a0, a3 and a6.
- Taki B, 0x2D3110, 61 words. The constant and test matrix have
  19 references over 412 instructions and 4 over 232 respectively.
  The Z store memory output folded to sp+0x50, leaving the rotation
  pointer at seven references. The isolated header check changed no
  results. Identical outputs at b0, b1 and b2. The 0x2D4248 wrapper
  needs the missing definition and stays private.
- Camera grid, 0x2D8570, 109 words at 4,888 bytes. PRE numbers the
  four spilled addresses in hash order. Direct indexing restores the
  +0xECC load. Using the array reference for the opposite endpoint
  gives 106 words at 4,896 bytes and displaces the call at +0x12C0.
  Moving GridAngle out of the function removes its unmapped constructor.
  Stopped at u11 after ten cumulative misses.
- `verify` passed 7,657/7,657 and `compare` reported zero changes.
  No new flags or link diagnostics. Read-only `ownership.text_base`
  and `batch.provider` rejected all three TUs for incompatible bases.
  No Gold link or admission ran.

### Stage 26B matching

Two unflagged EXACT additions cover 14,592 mapped bytes. Against
integrated 52b67de, `kl2.py compare` changes only these two results.
`verify` passed 7,657/7,657. No new flags or link diagnostics.

- Jigen (0x280EE8, 10,800 bytes). In the old draft, `-da` showed
  one line note for both VU subtractions by local allocation. Reload
  then inserted the move at +0xC20. The audited in-place subtraction
  keeps both endpoint uses and a separate STABS line. Three isolated
  SDK trials each passed verify and changed no full-check result.
  Naming the X rotation rows before the scratchpad pointers restored
  +0x290. Writing the scale diagonal in XYZ and ZYX order left a
  shared Y store in `.jump2` and fixed +0x184.
- Taki A (0x2D0F80, 3,788 bytes plus four bytes of padding).
  Taking the colour address after the four stack stores kept it
  in s3 across both calls. Initialising alpha after the visibility
  check restored the order of LH and SW at +0x58 and +0x64.
- The two remaining Taki A drafts stayed private. See
  [Near misses](#near-misses) for the stops at 0x2D24C8 and 0x2D00C8.
- Both CI modes passed. Private WSL pytest passed 1,166 with zero
  skips. Read-only ownership and provider checks rejected both TUs
  for incompatible text bases. No Gold link or admission ran.

### Stage 25B matching

Bounded decomp-permuter searches on 13 functions in eight TUs produced
52,056 trials. The compiler accepted 51,062 and rejected 994.
No target reached unflagged EXACT. Distances
below are differing words from full-TU checks against SLUS_201.51.

- Lightning A stayed at three. The 80-byte draft .lit4 matches retail
  at 0x3F9D90. 0x2923D0, 0x2925C8 and 0x292CB8 require the 0x292200
  draft, which still loads 8, -7, 176 instead of 176, 8, -7.
- OkReLoad_tim fell from three to two by reading CLUT width before
  height. LHU and the frame LUI remain reversed at +0x1D8/1E0.
- In `taka_spr.cc`, the fade still masks at +0x54. The draft `.lit4` pool
  lacks eight bytes. Retail loads at 0x2E2774 and 0x2E2894
  in 0x2E25A8 read +pi/-pi at 0x3FA1F4 and 0x3FA1F8. Those eight bytes
  separate Bachi2 and Barrier even with 0.31415927f at 0x3FA214.
- Exp01 stayed at two for 0x2632C8. At 0x263408, clearing Y before X
  fixed the colour registers but displaced three stack accesses.
  The combined drafts place 28 bytes at 0x3F98C0 and make
  abSetBoardEffectA EXACT only in that context.
- OkZWalkSetRot3 stayed at two. Loading Z after storing Y still
  changes the branch at +0x4C. Wpole retained three and nine around
  rand, plus conflicting .rodata bases for 0x2FC620.
- CBasicModel_MakePacket retained the LH/ADDIU reversal. DrawNormal
  and 0x2AB7B0 kept 12 prologue differences each. Matrix reservation
  via CShadowTable::Next and basis aliases left abSetShadow2 at ten
  and abSetShadow at 13.
- verify passed 7,655/7,655. Full comparison against integrated
  e324835 found zero changes and no link diagnostics. Both CI
  checks passed. Private WSL pytest passed 1,157 with zero skips.

### Stage 24B matching

Distances below count differing words from local compiler trials. Each
wave ran `kl2.py verify`, `check --all --json` and `compare` against both
23B wave 12 (dc40b8d) and the previous wave. No new flags, regressions
or link diagnostics. The mixed link above still refers to Stage 23A.

- Wave 1. Two additions (72 mapped bytes). Retail calls 0x24D328
  and Smoke B separately at 0x278CF8 and 0x278D18. The empty return
  fills the eight bytes between the container loop and its thunk.
  The pointer at 0x331924 selects the two colour stores at 0x25DC88.
  The pinned compiler emitted an EXACT 60-byte initializer there.
  Its main2-derived name identifies this object only. It does not
  establish the original spelling or a retail main2.
  Isolated map checks changed only the constructor. Two independent
  Phase 3A BFD builds agreed on 67/67 files and the retail SHA-1.
- abAreaInit compiled EXACT (1,420 bytes) but link_problems reported
  missing Initialize__9CObjAnime. The sole clear at 0x243510 is
  between Bosshit and Bosslight. Keep the caller out pending ownership.
  Finishing Y before loading Z in OkZWalkSetRot3 fixed +0x74 but moved
  X into the branch delay slot (eight differences three times).
  Typed renderer tables recovered vtInitFire except for the +0x1F4
  alignment NOP (eight differences in three identical epilogues).

- Wave 2. No additions. At 0x2D24C8 the independent cross-product
  row restored 21 differences at 2,832 bytes. Reusing the row lost
  four bytes. At 0x2D0F80 extending the colour temporary gave 17
  differences against 12. Earlier model publication at 0x2D00C8
  gave 33 against 24. The mask registers still disagree.

- Wave 3. No additions. The 10,800-byte Jigen draft still has 18
  differences and a flag. The move at +0xC20 interrupts two VU
  subtractions without a new STABS line. Both isolated SDK variants
  passed verify and full comparison alone. In-place subtraction
  recovered the line but reduced the frame to 0x170 and split ITOF4
  blocks instead. No header or caller retained.

- Wave 4. No additions. Moving Shougrd colour before the matrix
  retained 87 differences. Keeping the matrix across particles gave
  471. A separate Sparc projection restored the 0x100 frame and
  1,840 bytes but raised the distance from 260 to 445. The history
  point and packet still have different lifetimes.

- Wave 5. No additions. Named RGB channels put speed at +0xD4
  but exchanged v1/t2 (four differences three times). The zero
  offset still displaced a1/a2 at 0x263408. Material offset before
  palette base restored every board word, still .lit4 0x3F98C8
  versus 0x3F98C0. No call or pointer explained the unused 0x110
  frame at 0x263730. A prefix trial at 0x2615A0 covered camrev,
  translation and three projections only. The setup at 0x261BBC
  addresses CTexManager, texdeb and texinfo. Packet passes remain.

- Wave 6. No additions. In the four-function sprite subset the fade
  literal aligned Barrier with the tail at 0x3FA1E0, but Bachi2
  still needs 0x3FA1D8. Three fade forms lost the second 128 load.
  Paired endpoints gave 350/286/246 at 0x2E0EF8/1480/25A8.
  No Barrier constructor landed to trigger 0x2E02F0.
  Three Wpole masks missed the SRA in the rand slot and two following
  words. Loading radius before rand retained nine differences and
  conflicting .rodata at 0x2FC620.

- Wave 7. One addition (72 bytes). Reserving the next matrix in
  CShadowTable::Next before ee_copy_matrix restored ADDU before SW
  at 0x2B4368. The two setters kept 13 and ten differences across
  three identical results each. Extra projected corners at 0x2B4538
  recovered the 0x240 frame but added copies (867 differences).
  Initialising GridAngle in Y/Z/W/X order recovered +0x1C4 and
  +0x1D0 at 0x2D8570 (111 to 109). Four spills still rotate.

- Wave 8. No additions. In Smoke a named screen matrix retained
  26 differences and the asm flag. Passing position separately
  cleared the flag but gave 1,498. Hahen colour access kept five,
  moving conversion storage outside the loop gave eight. Three
  initialisers retained nine (s2/s3). Hamon status and position
  stayed six apart three times. Sharing only Z with the scale
  matrix reduced 0x26F898 to 607 with a 0x2F0 frame, still 16 bytes
  larger than retail.

- Wave 9. No additions. The three-pass 0x2CAF30 draft uses GameGbl.d_vsm,
  four point rows and the +0x74, +0x78 and +0x7C stack slots. It fell from
  732 to 687 words at 3,904 bytes. The cursor still spills at +0xC0 instead
  of +0x90. Publishing once per ring reached +0xB0 but cost nine words.
  Direct Z and 0.8f times the length held 0x2CC128 at 32. Swapping locals
  took Taki B OnDrEff from 61 to 71. The 0x2D4248 wrapper matches the words
  but needs the missing OnDrEff definition in the object.

- Wave 10. No additions. Lightning A still rotates the 176, 8 and -7
  loads. Removing 0x292200 leaves 0x2923D0, 0x2925C8 and 0x292CB8
  with conflicting .lit4 bases. OkReLoad_tim retains the LUI after
  both dimension loads. Ptmodel 0x2AC5D8 still swaps LH and ADDIU.
  Counted traversal reduced DrawNormal at 0x2AB388 from 16 to 12.
  The other wrappers gave 12, 16 and 64. The isolated vf2 to vf1
  ITOF12 helper passed a full comparison and removed the strip flag,
  but the 768-byte draft still differed in 189 words. Particle model
  matrix placement gave 50 against 49, and reversing point indices
  reduced 0x2A7048 to 429 with a 0x180 frame instead of 0x190.
  Calls and data still associate 0x26DEB8..0x26E090 with the Flare
  group, 0x268190 with Fire B and 0x272520 with Hanabi A. No evidence
  supports moving them into Gate, File or Hamon B.

Stage 24B gained three unflagged EXACT functions, 140 code bytes
and 144 mapped bytes. All 7,655 ledger entries passed. Both CI runs
and 1,083 private WSL tests passed with zero skips. Read-only Stage
26A screening passed for ab_container. Enemywave A still lacks a
main2__Fv ledger entry. Shadow has incompatible text bases. No Gold
link or admission ran.

The trial guard counted consecutive identical outputs. Of 144 serial
targeted trials across 44 addresses, one exceeded a cumulative count
of three identical results. At 0x2CAF30 trials 2, 5 and 6 matched
each other. Trial 7 was worse and was discarded. No trial followed
three consecutive identical results or ten rounds without improvement.

### Stage 23B matching

Each wave runs `kl2.py verify`, `check --all --json` and `compare` against both
the preceding wave and post-stage23a-main.json (e8adebd). Only unflagged
EXACT gains are recorded. Distances refer to differing words in local trials.
The mixed link above is unchanged from 23A.

- Wave 1 added DecodeVpo2 (72 bytes). Saving the base with post-increment
  after reading the count, then skipping three words, recovered SW a2 at
  +0xC and kept the four-word stride used by DecodeVpo2Tag.
- OkChkKloHit still folds the result to MOVZ in three flag and pointer
  forms. Caching CLUT depth in OkReLoad_tim changed register allocation
  (20 differences). The three-word frame-address schedule remains best.
- GimLoad loads an unsigned halfword then sign extends it when forced to
  reread cbp. Retail uses LH. In 0x2FC620 moving timing past rand still
  leaves a NOP at +0xC4 and two vtables complicate RTTI placement.
- Lightning A 0x292200 needs the three ADDIUs for 176, 8 and -7 in that
  order. Sharing the width gave 16 differences three times. 0x2923D0,
  0x2925C8 and 0x292CB8 still depend on its 0.8f at 0x3F9D98.
  One queued replay ran past the three identical results. It was discarded.

- Wave 2 added no matches. Hoisting Hahen A colour fixes +0x164..184
  but keeps it live across rotations (218 differences against five).
  The initializer still swaps s2/s3 in nine words. Hamon A 0x270530
  reached six (status and position). Delaying Z until after construction
  brought 0x26F898 to 616 with a 0x300 frame instead of 0x2E0.
- At 0x2CC128 the 0x2CABD0 basis gives 76 and a named forward vector
  gives 34 against 32. Kazedama B colour arrays still hoist the call
  address. MimizuDraw folds the shift into MOVN across three widths.

- Wave 3 added no Shadow matches. Selecting the destination after up[0]
  reduced abSetShadow from 14 to 13. Separate locals lost the height
  reload in abSetShadow2 (best ten). 0x2B4368 reversed ADDU and SW
  three times. Byte offsets and a fan at top + 2 gave 452 at 0x2B4538,
  still above 420 with a 0x220 frame instead of 0x240.

- Wave 4 added two PtEff accessors (32 mapped bytes). ADDIU from
  gp at 0x2AAF90 and 0x2AAFA0 proves 0x3FC730 and 0x3FC728 respectively.
  No sizes inferred. The map alone reproduced wave 3 JSON byte for byte.
- Ptmodel 0x2AC5D8 retains the LH/ADDIU reversal at +0x280/284.
  The model wrappers still need their strip callees (12/12/14/22 best).
  All five strips use VITOF12 vf1,vf2 rather than vf5,vf8. A private
  DrawNormal test gave 768 of 776 bytes, flagged and 189 words away.

- Wave 5 added 0x2D1FC0 (1,288 mapped bytes). Naming the X coordinate
  isolated a single LW at +0x2B8. Reading the unsigned halfword matches
  retail LHU. The model setup at 0x2D00C8 reached 24 with TEX0 before
  IDs. Its masks and last stores still differ.
- Taki A 0x2D0F80 retains 12 at +0xB20..BEC. Reusing the CLAMP read
  and byte offsets cut 0x2D24C8 from 87 to 21. Taki B 0x2D3110 retains 61 (s0/s1). Its
  0x2D4248 wrapper matches alone but still lacks an OnDrEff definition.

- Wave 6 added no matches. A palette byte offset recovered every word of
  abSetBoardEffectA, but without both predecessors .lit4 starts at
  0x3F98C8 instead of 0x3F98C0. They retain two (+0xD4/DC) and four
  (a1/a2/t0) differences. No evidence for the unused 0x110 frame at
  0x263730. Retail-only triage at 0x2615A0 found a 0x140 frame and
  scratch at 0x70002220. The texture references remain unresolved.
- Separate basis vectors gave 49 differences three times at 0x2A6C10.
  Packet CData and an independent side counter brought 0x2A7048 to
  431. Its 0x180 frame lacks the 0x190 frame's SQ/LQ spill at sp+0xA0.

- Wave 7 added no matches. A four-component zero constructor resolved
  the static guard and .bss conflict in 0x2D8570 (111 differences).
  Y and W now swap at +0x1C4/+0x1D0. Jigen recovered all stack offsets
  at 10,800 bytes but three 18-word trials failed STABS attribution on
  VU subtraction. Rotation at +0x184 and scratch reuse at +0x290 remain.
  The unflagged best is still 43.

- Wave 8 added four Smoke A tails (208 mapped bytes). The 160/32-byte
  spans at 0x2C5A98 and 0x2C5B38 duplicate the methods
  at 0x23DCA8/0x23DD48. Local names distinguish the copies. The map
  alone reproduced wave 7 JSON byte for byte.
- Smoke A 0x2C0DD8 still has 26 stack offsets and missing STABS evidence.
  Passing position restores the line but grows the code to 9,732 bytes.
  Shougrd A reached 87 at retail size and Sparc A reached 260 at 1,836
  bytes. The projected buffers still have different lifetimes.
  One queued Shougrd trial also ran past the three-result stop and was discarded.

- Wave 9 added 17 functions (4,008 mapped bytes). The six particle
  initialisers use u64 TEX0 to recover the second load. Kiryu A,
  Shibuki A and Shizuku A use textures 79, 25 and 53. The other three
  use 16. The two calls at 0x278DB0/B8 and the model store at 0x2409A8
  distinguish Bosshit A particle and object initialisation.
- Smoke TK is a provisional filename for the complete 0x2C8D20..0x2C8F68
  group between Smoke B's last wrapper and Sonic A. The type 70 callback
  triple at 0x3BCF54/5C/64 corrects the OnInit spelling. The effect
  table call at 0x255608 passes position, direction and two counters.
  All 11 functions match. The two name fixes alone reproduced wave 8 JSON.
- abAreaInit now has zero word differences and one unresolved name at
  +0x78 (0x24D328 inside ab_container.cc). The isolated clear at
  0x243510 writes 0x3FBE74. TU ownership remains unclear, so no
  Anime definition was added. The Enemywave constructor at 0x25DC88
  is selected by 0x331924 but named for main2 in the current object.
- Kazedama 0x286A88 reached 412 with colour before radius, still
  flagged. Retail analysis only for 0x2CAF30. The three projections
  save t9 at sp+0x90. The index from sp+0x7C selects an eight-byte
  entry at 0x3F1660 and the pointer at sp+0x78 supplies four colour
  words at 0x2CBB80. The two passes need distinct cursor lifetimes.

- Wave 10 added no matches. Inlining the distance expression restored
  both fptodp calls at 0x2E1FD0. With 0x2E2248, the Barrier constructor
  and 0x2E3180 all four have zero word differences, but the clean subset
  places .lit4 at 0x3FA1D8/E0/E4. Fade still emits ANDI at +0x54.
  The three sprite draws gave 311/307/231. The 0x2E02F0 constructor
  cannot call an undefined Barrier constructor.
- CWave still jumps from 0x2FB338 into the delay slot at 0x2FB3D4.
  No Startplate retest was triggered. The table entries at 0x3F2BA4
  and 0x3F2E2C place 0x2FC410 and 0x2FCE90 with Wpole and Wsmk.
  Inlining the Wpole age update left three differences at rand. Wsmk
  was outside this track.

- Wave 11 added 15 functions (2,264 mapped bytes). The return and stack
  restore at 0x12EB6C, padding at 0x12EB74 and separate JR/NOP at
  0x12EB78 split the old 120-byte Hato span into 112 and eight bytes.
  The denominator is now 8,730 functions over the same 2,285,324 bytes.
  Both the split alone and four SDK helpers before their callers
  reproduced wave 10 JSON byte for byte.
- All six movie functions match with the chained FBP assignment. Three
  RandMT routines and two AO routines use the audited VU operations.
  The demo testJL locals at 0x19E828 explain the vector frame in
  0x1BE188. Retail initialises only W before the transform.
- OkfGetDis emits 44 bytes against 40. The JR at 0x1BE31C shares a
  slot with oktest. CamCCD and CamAngFollow still need the fptodp
  schedule. Splitting height before the XZ root gave 51/67 differences
  for GetMichiRotXY2/21. OkZWalkSetRot3 is down to two at +0x74/78
  (store Y versus load Z). kzOWM_Get_Rot_OnMove gave 35 with a filled
  slot at +0xF0. vtInitFire gave eight with a missing NOP at +0x1F4.
- The 36-byte kitVu0InnerProduct result failed STABS attribution three
  times. No helper retained for it. The two title projections use
  VCALLMS and 0x2340E0 uses an ADDI loop outside the helper rules.

- Wave 12 added six functions (424 mapped bytes). The constructor list
  at 0x33194C selects 0x2CF538. Eight 24-byte vtables from 0x3F16E0
  point to the matching RTTI routines in ab_switch_events.cc. The
  Switch A constructor initialises three EnergyForge and eight
  SoundEvect objects. The final map alone reproduced wave 11 JSON.
- ADDIU from gp at 0x27AE00 gives 0x3FC658. The five new matches at
  0x27AE00 and 0x27AE20..0x27AEEF follow the ab_init.cc tail recorded
  below. The existing 0x27AE10 match in ab_tex.cc is unchanged.
- Reusing the squared distance sum cut nkKuLightObj to five differences
  (f0/f1 at +0x78..88). A volatile length in RayCrsObj keeps the transfer
  at +0x84 but spills at +0x88 and grows the frame from 0x110 to 0x120
  (43 differences). The COP1 branches at 0x222F68 and 0x226E18 still
  block nkGetGimDist and nkDrawActTatto.
- The store at 0x2286DC places 0x228268 with Train. The Flare C type 64
  group at 0x26DEB8, Fire B call to 0x268190 at 0x268C3C, Hanabi A
  pointer at 0x3FBF24 written by 0x272520 and read by 0x273F30, and
  0x30-byte slot operations at 0x2D43E0/0x2D4488 before ab_tool
  all point outside the listed owners. No unrelated TUs changed.

Across 12 waves the ledger gained 46 unflagged EXACT functions, 8,176
code bytes and 8,296 mapped bytes. The only changed baseline function
was DecodeVpo2. The other 45 results are new. All previous ledger
entries survived, the same 28 results carry flags and there were no
link diagnostics. Verification passed for 7,652 entries. Both CI checks
passed and pytest passed 1,083 tests with no skips. Two independent
Phase 3A BFD builds agreed on 67/67 files and the retail SHA-1.

Read-only screening found a single text base for 14 of 18 changed TUs.
ab_init, ab_pteff, ab_taki_a and okcam still imply multiple bases.
Thirteen passed batch.provider. The Switch A constructor has a reserved
symbol name. No Gold link or admission was attempted. Per-wave receipts
and the screening table are in local/stage23b/report.md.

### Earlier stages

**23A** matched the 1,584-byte reflection packet builder at 0x002AF3C0.
The whole TU now passes `kl2.py check` (6/6). Against 0d5a6eb this was
the only new EXACT result, with no new flags or link diagnostics.
Both experimental Gold links matched retail. The four additions and
68 requalified objects passed all 72 omissions and all 72 one-byte
controls. All 411 prior providers remain, with 0/14 reserved and
`ab_particle_model.cc` still outside the link. Independent Phase 3A
builds agreed on 67/67 files.

**21A** added Kazuya’s `menu.c`, `tk_warp.cc` and `tk_line.cc` (+6,028 text bytes).
Both Gold links matched retail with 408/408 previous providers and 0/14 reserved TUs.
All three additions and `tk_effectman.cc` passed both controls. The checker
reported no function changes against the integrated Stage 20 baseline.
The retained HI/LO, private data and COMMON checks yielded no further admissions.
See [placement evidence](phase3b-plan.md#retained-references-and-data-placement).

**20A** added `ab_shibuki_b.cc`, Kazuya’s `sinit.c` and `tk_wsmk.cc`
(6,592 text bytes). The [RTTI proof](phase3b-plan.md#compiled-rtti-name)
identifies a compiled class name whose final word resembles a pointer.
The Stage 8 census still reserves `hr_obcon4.c`. Both Gold links
reproduced retail with all 405 previous providers and 0/14 reserved TUs.
All three additions and 49 requalified objects passed both omission
and one-byte controls.

Phase 3A BFD reproduced 67/67 files. Against `0d8820f`, `kl2.py compare`
found all 7,478 function results unchanged with no new inline assembly
flags or link diagnostics. `verify` confirmed all 7,356 ledger entries.
CI checks and all 1,057 WSL tests passed without skips.

### Stage 22B matching

Starting at e69e95d, each wave runs `kl2.py verify`, `check --all --json`
and `compare` against post-stage21ab-main.json. Gains use mapped spans.
Only unflagged EXACT improvements, with no new
link diagnostics. Stop counts below include previous attempts where noted.

- Wave 1 gained 576 bytes in hr_anmVPA_draw_M1 (0x11E750, 22 words
  to zero). Moving the second block advance to each path increased
  blk references from 30 to 36 against 32 for anm (GCC -da, .greg).
  DecodeVpo2 still needs SW a2 rather than a0 at +0xC. Its absence
  from the ledger blocks text_base despite no internal address gaps.
- OkChkKloHit (0x1F51A0) produced MOVZ at +0x18 for both return
  orders and a switch. OkReLoad_tim retained three words at +0x1D8
  (frame address after both LHU). GimLoad retained nine as CSE kept
  cbp live across the CLUT branch instead of reloading it at +0x380.
- Retail hm_vpclip masks vi16 before JR. The helper cannot contain
  ANDI and C fills the return slot. The COP1 branches at 0x228D4C
  and 0x222F68 have filled slots, unlike all 447 immediate compare
  and branch pairs in the baseline ledger. Viking ObjMain (7) also
  needs the preceding hit routine's three literals at 0x3F9478.
- Lightning A needs 0.8f at 0x3F9D98 for three dependent bodies.
  Changing the lifetime of the two endpoints retained the three-word
  best at 0x292200. Interleaving width stores changed the float
  registers and gave six differences.
- Shadow (14/10) lost the height reload when the matrix reference
  was split from the count increment. The copy at 0x2B4368 repeated
  the same ADDU/SW reversal in three forms (two words).
- Wpole 0x2FC620 improved from 21 to 9 (+0xC4..+0xE4) with a timing
  pointer and two quadword copies. The split constant across the rand
  call and a 0x50-byte RTTI placement conflict remain.
- Kazedama B retained 43. The colour forms from the matched sibling
  at 0x24AFD8 gave 45, hoisting sp+32 from +0x1EC to +0x180.

- Wave 2 added 20 functions (6,840 mapped bytes) and used three isolated checks (draw names and MenuGbl, Stone A
  initialiser name, then VU1 helpers). Each verified 7,552 entries
  and changed zero function results from wave 1. All starts stayed
  in place. The six Objfunc and three Reflection starts already
  exist in symbol_addrs_all.txt, despite older Demo alignment spans.
- Demo okmenu.c and stores at 0x1D880C..18 identify MenuGbl at
  0x6421E0. The pointer pair at 0x395020 selects the two menu functions.
  At 0x22BCD0..D8 the destination address forms between VLQI and SQC2.
  Separate SDK helpers recover this order and the switch strings place
  the later packet diagnostics at 0x3F0A10, 0x3F0A30 and 0x3F0A68.
- Retail stores at 0x221638, 0x2242FC and 0x224944 disambiguate
  draw callbacks 0x2214A0, 0x224168 and 0x2244F8. The dispatch pairs
  at 0x3BC3E0, 0x3BC4D0 and 0x3BC4D8 confirm ownership. Separate
  model pointer scopes fixed S2Bridge (29 to zero). All three draws,
  0x1F9800 and nkObjPolyHit retain filled COP1 slots (0x221530,
  0x224204, 0x224728, 0x1F99E0 and 0x223258).
- Demo hpobj.c and the GetHitBlocks sibling identify the inverse
  transform, grid and scan in GetHitBlocks2. Local block indices
  retain three zero-divisor checks before retail resets the bounds.
  RayCrsObj drops the unused length transfer at +0x84 (51, three
  identical). In nkKuLightObj reusing distance for the light range
  moved the six register differences from attenuation to the sum.
- 0x249B34 writes the model pointer used at 0x24AFB8, D_3FBE84.
  Demo globals put Stone A's table between Buppy B and Stone A's
  selected model. Three 0xB0-byte models use textures 47..49.
  A u64 TEX0 field recovered three loads (404 to 7), then assigning
  TEX0 before the texture ID matched CParticleBuppyStoneA::Initialize.
- The 0x3BCCC8 Jetimo callbacks and Demo OnMain identify Objfunc's
  0x29F408. Setting alpha before size after both vectors resolved
  the last two words. Reflection's two tail jumps matched. Stage 23A
  subsequently closed the projection gap.
  CamCCD and CamAngFollow retain fptodp delay slot conflicts.
- Demo 0x24FCA0 places MimizuDraw in ab_kazedama_b.cc. RGB
  temporaries helped (174 to 166), but MOVN folds the needed shift.

- Wave 3 added nine functions (3,808 mapped bytes) and corrected two missing boundaries inside 0x2F6710..0x2F6968.
  Retail returns at 0x2F678C and 0x2F6874 precede new argument
  moves and stack frames at 0x2F6798 and 0x2F6880. The 600-byte
  span becomes 136 + 232 + 232. Functions 8,727 to 8,729 (+2),
  bytes unchanged at 2,285,324. The map alone verified 7,572/7,572
  with zero compare changes from wave 2.
- The provisional name tk_2f6688.cc covers the complete scratchpad
  manager between Smoke and Ssmk. Line and Partman callers agree
  on 16 pointers and five fields. Wave calls the allocator five times.
  The stores at 0x2F66B8/C8 and reads confined to both DMA routines
  identify 0x3FC150 and 0x3FC14C. The second routine waits on fromSPR
  but still clears toSPR control bits. All five functions match.
- The two Veil routines now match (0x2DF1A8, 0x2DF428). TEX0 before
  UVs, an indexed age reference and the point arrays at 0x3C0450
  and 0x3C0470 restore the loop registers and .data order.
  The proposed ctor rename at 0x2E02F0 broke CreateEff at 0x2DDFC8
  (7,571/7,572). The object also needs an undefined __11TakaBarrier
  despite the RTTI proof of the derived vtable at 0x3F1D60. Both
  trial map edits and the draft were dropped. The restored maps verified
  7,572 entries with zero changes from wave 2.
- The sprite .lit4 sequence spans 24 loads from 0x3FA1C8.
  0x2E32D0 still needs ADDIU instead of ANDI at +0x54 (best one,
  three repeated trials at eight). Its missing 0.31415927f leaves
  a pool conflict even when 0x2E2248, the Barrier constructor and
  0x2E3180 have zero word differences. Closing angles and shared
  trig temporaries improved 0x2E0EF8 and 0x2E25A8 to 311 and 231.
  0x2E1480 retained 301 and 0x2E1FD0 still lacks a second fptodp.
- The acceleration loop at 0x2E4E98..B4 needs two full quadword
  inputs and one output per VU addition to preserve the scale loads.
  Both SDK trials verified 7,572 entries and changed zero previous
  results. Only the helper with explicit memory operands was kept.
- CLine at 0x2ECA88 now matches. A projected point pair and testing
  the clipping result against one recovered ADDIU at +0x16C. This
  expands the Stage 21A provider backwards and needs requalification.
  Wave's branch at 0x2FB338 targets the delay slot of 0x2FB3D0.
  Earlier drafts insert a NOP there. No startplate retest was triggered.

- Wave 4 added two functions (424 mapped bytes).
- Demo ab_ptmodel.cc covers five strip routines and five model
  wrappers. Signed counts at +0x20, first strip at +0x22 and
  packed vertex stride 22 reproduce the strip walk. Separate pairs
  of scratchpad stores and a reloaded count took 0x2AC5D8 from nine
  to two different words. LH and ADDIU at +0x280/+0x284 remain
  reversed after three identical results. No callee rename was made.
  0x2AB388, 0x2AB7B0, 0x2ABBD8 and 0x2AC068 retain bests of
  12/12/14/22. The cached 48-byte packet copy, projection spills
  and conversion stores remain unresolved in the strip bodies.
- At 0x2D3110, 54 of 61 differences track s0/s1 in the matrix setup
  and reused constant. Packing two corners restored the initial
  spill order but added reloads and eight bytes. The 12-byte wrapper
  at 0x2D4248 alone was EXACT. A check across all 489 objects found
  no definition of OnDrEff__9CObjTakiBP7OBJWORK so it was dropped.
- With the wave 2 Stone A name, abAreaInit has zero word differences
  but three map notes (0x24D328 and two Bosshit calls) and six
  undefined members (Kiryu A, Shibuki A/C, Shizuku A, Tsumuji A and
  Anime). The two Bosshit labels still refer to different addresses.
- CParticleTakiA setup now matches. The signed byte bound, guarded
  do loop and quadword copy before Func give the right .lit4 order.
  The two closer Stage 14B drafts for 0x2D0F80 and 0x2D1FC0 put
  their bests at 12 and six (DMA and UV). At 0x2D24C8, 87 remain
  with a 2,832-byte body and different row and CLAMP registers.
- The name ab_particle_model.cc is provisional. Hamon B deallocation
  closes Pool A in the Demo and retail. Pool A and PtEff have their
  own outer product copies at 0x2A6898 and 0x2AB078. The intervening
  lightning packet builders use the same call and local copy pattern
  as both Demo MakePacketB instances (0x2133E8 and 0x256188).
  Calls at 0x2A6E50/94, 0x2A73AC and 0x2A7900 go to 0x243508.
  Only the trailing copy at 0x2A7A88 matches. It is not a complete TU.
  The basis row copies left 49 words at 0x2A6C10 (s1/s2) and the
  five literals in 0x2A7048 follow both literals in 0x2A6C10.
  They exactly fill the 28 bytes at 0x3F9E1C..38 between unique
  Pool A and PtEff pools. MakePacketB has 435 words and one note
  left with a 0x180 frame instead of 0x190.
- The Exp01 board update and allocation bests remain 2/4/1 with
  a stack address and s4 reversed in abSetBoardEffectA. The
  Board Effect B callback at 0x263730 has a
  0x110 frame instead of the Demo's 0x130. The draw at 0x2615A0
  retains 532 words and two notes (texture manager and texinfo)
  after the matrix, two clipping loops and GIF UVs.
- Shougrd A sets dreff to 0x2BF828. Direct packet access before the
  double buffer, a scoped Y rotation with separate source and target,
  and the saved angle improved 644 to 319 words. Projection now
  aligns at +0x804. Colour and texture coordinates reused sp+0x20
  and sp+0x30 instead of sp+0x90 and sp+0xA0 in three attempts.
- Hahen A draw 0x26E4A8 improved to five words at +0x164..184
  (matrix and colour addresses). Its initializer still swaps s2/s3
  in nine words.
- The Sparc A callback at 0x2C9C98 improved 301 to 287 with
  direct setup and a cursor based on work->data. A separate trail
  at +0x10 and a packet constructor matched through +0x168, but
  the buffer index at sp+0x44 reloaded before the loop.
- At 0x286A88 the Kazedama dispatcher and mirror registration
  identify the owner. The 0x2F0 frame and 3,808-byte size match.
  There are 413 word differences plus a missing STABS line for
  consecutive matrix calls. After three identical 705-word results
  a paired extra compile had already run before hash comparison.
  No changes to this TU or the checker were retained.
- Hamon A 0x26F898 improved from 705 to 636 unflagged with Z
  before the vector constructors. The 0x2F0 frame should be 0x2E0
  and projection starts at +0x5FC instead of +0x61C.

- Wave 5 added 22 functions (13,136 mapped bytes). The three
  ht_bdraw spheres now match. Normalising each UV, scaling it and
  multiplying by Q increased the pack lifetime from 337 to 352
  in the compiler dumps, restoring s2/s3 and the tag shift.
- Jetimo A matches after modelling the command colour at +16.
  LQ/SQ at 0x2805C8/CC copy from 0x70000190 to 0x70000040.
  The typed helper keeps the source address in the right loop.
  Separating the flip flag and using Aura C's TW/TH fields resolved
  the last two words. The SDK change alone verified 7,583 entries
  and changed no results. So did the preceding model map change.
- Retail resolves the old 0x2CAAE8..0x2CC5A0 ownership question.
  The filenames ab_2caae8.cc and ab_2cbfd0.cc are provisional.
  Sparc A ends in its own projection wrapper at 0x2CAAE0. The next
  rendering unit uses one model, D_3BE530, at 0x2CAAF8 and 0x2CAEE8.
  The 19-qword transfer at 0x2CAFC4..D0 and the constructor entry
  at 0x331948 identify 16 vertices, two colours and two heights.
  Its packet, projection and outer product copies end at 0x2CBFD0
  in the same order as Laser A. Separating the three basis vectors
  and naming the forward pointer after the cross product recovered
  the matrix at 0x2CABD0 (207 to zero).
- Draw 0x2CAF30 is still open. The DMA waits at +0x78 and +0x46C
  bracket packet setup. The matrix at 0x366A00 feeds three
  projection passes (+0x594, +0x784, +0x914) with 16 points per
  ring. The 0x6C00/0x7900 to 0x9400/0x8700 bounds, spilled cursor
  at sp+0x70 and indexed alpha pair at 0x3F1660 need joint recovery.
  This body received block analysis only.
- The second unit has a different outer product copy (0x2CC598
  versus 0x2CBFC8), a separate .lit4 run from 0x3FA064, type 63
  allocation and callback, and shared action entries in 0x3BCEA8
  and 0x3BCEF0. Type 66 calls 0x2CBFD0 with the same 0x40-byte prefix.
  Spread precedes cycle in both functions. This fixed 12 words at
  0x2CC420. Adjusted declarations and arguments preserved all 60
  matches in ab_file, ab_pteff and ab_laser1208. Length is at +0x2C,
  width at +0x30. Type 66 passes zero spread to the retail reciprocal.
  The draw at 0x2CC128 retains 32 differences (third axis, colour
  and width/length loads).
- Shadow retained the historic 420-word best. The 4,660-byte test
  with row references left 508 and a 0x220 frame instead of 0x240.
  The main differences are in the ring and fan after the DMA setup.
- Camera grid 0x2D8570 improved from 305 and six notes to 112 and
  one at the correct size. Using the camera pointer for translation
  and subtraction aligned all 22 calls. The strip reference and
  packet constructor keep the early address and GIF setup. Two
  stores at +0x1C8 and +0x1CC still reverse the static guard and
  disturb .bss placement. The 109-word variant runs eight bytes long.

- Wave 6 added no ledger entries. In a private abJigenDraw
  experiment, typed VU subtraction and scoped TEX0 TW/TH fields
  reduced the unflagged difference from 242 to 101 words. Using
  byte offsets for projected rows, writing packet flags through
  CGifPacket::CData and deriving the fan start from top + 1
  brought it to 43 at 10,800 bytes. Rotation scheduling at +0x184
  and the spill order at sp+0x6C..78 remain. Three variants gave
  the same best output. No experimental helper was integrated.
- Demo ObjDraw at 0x294800 is in ab_smoke.cc. The retail abSetSmokeA
  store at 0x2C39B8 selects 0x2C0DD8. Calls at 0x2C1A08, 0x2C2CA8
  and 0x2C3138 use the Smoke A iterator. Both paths check up to two boxes
  before rotation and projection. GIF batches up to ten visible particles.
  The MFIFO back edge at 0x2C1EB4 reuses the current particle.
  With the current initializer, local and parameter forms of camrev
  reproduced the same 26 stack offsets in all three trials. The second
  matrix product also lacks a STABS line. The draft was removed.
- In klmot.c the three retail branches at 0x19A388, 0x19B894 and
  0x19C564 follow C.LT.S immediately and put ADDIU v0,zero,1 in
  the delay slot. The compiler switches to noreorder too late.
  The existing projection directive remains outside the allowlist.
  All three were excluded at triage (928/2/2, already flagged).

#### Stage 23A screening

`ownership.text_base` and `batch.provider` test the compiled span.
A pass does not imply full original TU coverage or admission.

| Wave | Zero-gap compiled span | Single text base | Provider screen | Scope |
|---|---|---|---|---|
| 1 | None | — | — | |
| 2 | okmenu.c | 0x1D87E8 | Pass | New TU |
| 2 | gpdoor0.c | 0x221618 | Pass | Draw missing before base |
| 2 | rtdoor1.c | 0x2242D8 | Pass | Draw missing before base |
| 2 | s2bridge.c | 0x2248B8 | Pass | Draw missing before base |
| 2 | vu1dump.c | 0x22B9D0 | Pass | Extended |
| 2 | ab_buppystone_a.cc | 0x249AE8 | Pass | Extended |
| 2 | ab_objfunc.cc | 0x2967E0 | Pass | Extended |
| 3 | tk_accel.cc | 0x2E4E20 | Pass | Extended |
| 3 | tk_line.cc | 0x2ECA88 | Pass | Extended |
| 3 | tk_2f6688.cc | 0x2F6688 | Pass | New provisional TU |
| 4 | ab_particle_model.cc | 0x2A7A88 | Pass | Provisional name, 8-byte suffix only |
| 5 | ht_bdraw.c | 0x129CA8 | Pass | All 23 functions |
| 5 | ab_jetimo_a.cc | 0x27F230 | Pass | All 15 functions |
| 6 | None | — | — | |

hpobj.c, ab_reflection.cc, tk_2de630.cc, ab_taki_a.cc, ab_2caae8.cc and
ab_2cbfd0.cc still have multiple bases. The three caller-only changes
added no matches. ab_file and ab_laser1208 passed again, ab_pteff
still has multiple bases. No Gold link
or admission was performed.

### Stage 21B matching sweep

No function boundaries changed. Gains use mapped spans including padding.
The baseline is 186ed88. Each wave uses verify, check --all --json and
compare against post-stage20ab-main.json.

- Wave 1 added 22 functions (3,880 mapped bytes, 3,840 code bytes).
  Two isolated map checks each verified 7,496 entries with no changes.
  Retail 0x205E9C and 0x205F4C use gp-0x2398 for D_3FBCD8. The 25
  records at thing_00395cd8 have stride 12 and frame offset 8.
  hCdInit (0x16630C) stores FileData at gp-0x3840, where hCdGetSize
  reads it, separate from cD/cQ. Adding the alias for kldataSectors
  and importing FileData closes all 18 outstanding h_cdvd functions.
  nkMapFileRead uses "Map" at 0x3FB9D8. DecodeVpo2Tag advances four
  words per tag. GetMem advances on the occupied block before breaking.
- CTexManager::Initialize has no separate mapped body. The call at
  0x278BC0 is inside abGimInit. Lightning's three dependent matches
  need the 0.8f pool entry from 0x292200. Life order variants repeated
  16 differences, previous best 3 (constant order). OkReLoad_tim remains
  at 3 (frame LUI after two LHU, nine prior variants). hm_vpclip is
  flagged, its ANDI cannot be in a hardware helper and C schedules it
  in the return slot. GimLoad still reuses cbp at +0x380 (9 differences).
  DecodeVpo2 reached one store register difference at +0xC. M1 retains
  22 differences from anm/blk allocation. No partial drafts retained.


| Wave | New zero-gap TU | Single text base | Stage 22A provider screen |
|---|---|---:|---|
| 1 | h_cdvd.c | 0x165A20 | Blocked by SHN_COMMON cb_stack |
| 1 | mapview.c | 0x1A3AB8 | Pass |
| 1 | effsub.c | 0x205E38 | Pass |
| 2 | wm_job.c | 0x189090 | Pass |

- Wave 2 added 32 functions and 4,392 mapped bytes. Demo corr.tsv
  places the player helpers in okzklo.c and the map jobs in wm_job.c.
  The retail dispatch table at 0x365690 confirms the latter. Retail
  0x1F51F0 stores OkGetKlomcn at gp-0x1BA8 (D_3FC4C8). The route
  animation pointer at gp-0x1C2C (D_3FC444) is written at 0x18932C
  and read at 0x189368. Both map checks verified 7,519 entries before
  recording either new TU. ChkHpObj follows the raycrs.c strip walk
  with ee_itof4 and the supplied matrix. nkGetGimDist retained 31
  differences with either comparison order and 65 with a conditional.
- OkChkKloHit repeated MOVZ instead of BNEL at +0x18 three times.
  CamCCD and CamAngFollow belong to okcam.c per corr.tsv. The prior
  scalar attempts (14/20) and VU versions (295/174) lack new evidence
  for the fptodp schedule. The sprite fade at 0x2E32D0 repeated 8
  differences (historical best 1). Without it the pool at 0x3FA1FC
  conflicts with 0x3FA200. Earlier sprite gaps retain 342, 301, 270,
  40 and a placement failure. No isolated additions survived.
- The Viking COP1 branch at 0x228D4C has a filled slot. ObjMain (7)
  needs the preceding literals. Other stopped trials had no new evidence
  to reopen them. Wpole (21) needs LUI in the rand slot, Kazedama B
  (43) hoists the colour address and Taki B (61) differs in spills
  and s0/s1 allocation.

- Wave 3 added the 192-byte shadow initialiser at 0x2B5770. The two
  16-point rows, three colours and two 128-entry tables of four rows
  account for the constructor loops. Both maps now use the compiler
  name _GLOBAL_$I$abInitializeShadow at the same address. The isolated
  map check verified 7,550 entries with zero changes from wave 2.
  The draw-count increment and basis addresses leave abSetShadow and
  abSetShadow2 at 14 and 10 with the result in the caller. 0x2B4368
  swaps ADDU/SW (2). 0x2B4538 passed screening but the 4,664-byte DMA
  path through 0x70000440 and three projections remains unreconstructed.
- Exp01 repeated 2, 4 and 1 differences at 0x2632C8, 0x263408 and
  0x263528 (velocity and RGB stores, 96/64 registers, reversed SP/S4).
  No evidence identifies the 0x110 local at 0x263730. ee_rotation_z
  covers 0x261A20, but the 5,224-byte packet routine remains open.

- Hato sphere screening found ordinary sqrtf expansion and conversions.
  Demo RSYM assigns pp to s3 and rr to s2. The previous textured body
  reverses those registers (17 words). Rechecking the other two without
  it gave 3 and 6 differences, including conflicting .rodata bases
  0x3EB0F0 and 0x3EB100.
- Taki A still has no new evidence for the indexed byte extension at
  0x2D0348 (32), projection and DMA order at 0x2D0F80 (946), UV
  allocation at 0x2D1FC0 (93) or row loops at 0x2D24C8 (697).
  The Taka manager at 0x2DF1A8 needs texdeb in fp (53). Age accessors
  at 0x2DF428 gave 65 differences after ten trials. The call at
  0x2E0324 requires the missing barrier constructor and vtable.
  CWave::Draw still needs a branch target inside the delay slot at
  0x2FB3D4 (227 and four notes). No startplate retest was triggered.

- Wave 4 added no functions. The COP1 comparisons at 0x19A384 and
  0x19B890 in the two Klonoa paths need immediate branches. Permitted
  helpers insert a NOP. Both pre-existing flags remain. Jetimo retains
  264 differences (stack load at +0x880, TEX0 masks and colour address).
  The utility strip at 0x2D8570 retains 305 and six .bss conflicts
  after the static guard. Jigen still has 32 calls. The best unflagged
  draft aligned 29 with 242 differences in projection and texture
  lifetimes. No new evidence superseded the three identical outputs
  in each of those prior searches. No stopped draft was reinstated.
- Across four checkpoints the ledger gained 55 functions and 8,464
  mapped bytes. All changed results are unflagged EXACT. The single-base
  and provider checks above are Stage 22A screening only. No Gold link
  or admission was performed.

### Stage 20B sweep

Stage 20B started at 0d8820f. Below 0x002FF760 the ledger covers 7,496 of
7,797 functions (96.14%) and 1,913,648 of 2,094,936 mapped bytes (91.35%).
The integrated comparison adds 140 unflagged EXACT results and 19,120
mapped bytes. No previous match regressed. The existing 23 flagged EXACT
and five flagged DIFFER results remain outside the ledger.

Before integration with 20A, both CI modes passed and all 1,056 tests passed without skips in Ubuntu-24.04.
The full check reported no link diagnostics.

#### Stage 21A screening

The following ledger intervals have no internal gaps and passed both
ownership.text_base and batch.provider on the integrated objects.
Text excludes terminal padding. No Gold link or admission was attempted.

| Source | Base | Functions | Text bytes | Mapped bytes |
|---|---:|---:|---:|---:|
| src/kazuya/bios.c | 0x170D88 | 55 | 11,952 | 11,952 |
| src/hoshino/h_str.c | 0x16D978 | 52 | 8,624 | 8,624 |
| src/kazuya/menu.c | 0x1773F0 | 2 | 732 | 736 |
| src/kazuya/obj_klo.c | 0x1776D0 | 9 | 2,092 | 2,096 |
| src/okanoyo/okzroute.c | 0x1F8E00 | 15 | 2,560 | 2,560 |
| Total | | 133 | 25,960 | 25,968 |

The route interval ends at 0x1F9800. The following 648 bytes remain
unmatched. interfac.c has one base at 0x174DA0 (52 functions, 2,976 mapped
bytes), but batch.provider rejects SCOMMON for klworks_flag.

**20B, wave 1.** Retail asm, check --diff and check --record added 18 functions
and 3,256 mapped bytes. The maintainer approved external sound tables in bios.c.
The three SeInfo records and SoundEffects begin at 0x34C258 and 0x34C2B8.
BgmLists is at 0x361C08. Their defining objects remain unknown. Restoring
read_anime_rots in slot 20 of the VPA dispatch table removed the conflicting
.data placement. The new VU0 helpers cover 0x129E50..0x129F08. The isolated
header comparison left every baseline result unchanged.

- hr_anmVPA_draw_M1 still differs in 22 words (s3/s4) after three identical
  builds. hm_vpclip differs in four words at the tail (ANDI in the return
  delay slot). The three Hato sphere routines still need matching register
  allocation and shared constants.
- 0x24D328 is an empty return with uncertain ownership. LinerInterPolateMatrixBuff
  mixes CPU loop control with VU operations. GetInterPolateAxis uses PEXTLW,
  PCPYUD and PROT3W. Neither sequence qualifies as a hardware helper.
- 0x270530 differed in eight words (status and position registers), 0x2D0348
  in 41 (UV loop), 0x2632C8 in two (colour and velocity store order) and
  0x263408 in four (colour registers). The 0x110 frame at 0x263730 lacks
  evidence for the local object. Larger particle and shadow packet bodies
  received instruction triage only. The 0x2B4368 copy still schedules SW
  before ADDU. A signed fade temporary at 0x2E32D0 differed in eight words.

**20B, wave 2.** Added 122 functions and 15,864 mapped bytes. Demo file
records identify interfac.c, menu.c, obj_klo.c, okzroute.c and hpobj.c.
With maintainer approval, h_str.c now uses the existing extern declarations
for KlTable, BgmTable and PptTable. h_cdvd.c is unchanged. Initialising PptData and pD places
Ac3Data at 0x34BD50. The fade uses 1.0f - 0.85f as measured at 0x3F6CD4.

- Retail tail jump 0x16EA90 ends hPptReset. The independent store through
  sD+0x880 matches the demo hPptSetVol at retail 0x16EA98. After the byte
  store in the return delay slot at 0x1753B0, the independent stage reader
  at 0x1753B8 returns a byte from gamdat+0x31+stage. Both new boundaries
  were approved. Function counts rise by two with unchanged byte denominators.
- At 0x1F8E88 the first instruction sets a3 for the load at 0x1F8E8C.
  Both adjacent functions now match. kzMenuInit clears four words at
  0x518130..0x51813C (0x177414..0x177420).
- The route tail at 0x1F9800 differs in 44 words (extra NOP at +0x1E0).
  nkGetGimDist differs in 31 (extra NOP before BC1F at +0x120).
  RayCrsObj differs in 51 (unused length loses MTC1 at +0x84).

**20B, wave 3.** No new ledger entries. The demo goes directly from
ab_sparc_a.cc to ab_switch_a.cc at 0x2A2F90. Retail type 63 at 0x2CC420
and its callback at 0x2CC580 do not establish the owner of the 20 starts
at 0x2CAAE8..0x2CC598. No new source file was inferred.

- ab_ptmodel.cc strip loops at 0x2AB388, 0x2AB7B0 and 0x2ABBD8 differed
  in 12, 12 and 14 words (initial pointer scheduling). 0x2AC068 differed
  in 59 (register allocation and packet tag). Three identical loop results
  ended the probe. The isolated declaration experiment changed no results
  and was removed. The other six starts received instruction triage only.
- klmot.c projection branches at 0x19A388 and 0x19B894 require ordering
  the previous C probes could not reproduce. The directive .set noreorder
  is outside the helper rules. Both existing flagged bodies remain unchanged.

### Stages 19A and 19B

**19A** admitted all seven whole objects closed for Gold in 18B.
The two independent links reproduced retail with 0/14 reserved TUs.
All 398 previous providers kept their placements and relocation targets.
Nine required requalification after debug or local name changes. All 16
new or requalified objects passed omission and one-byte controls.

The [Kazedama proof](phase3b-plan.md#retained-loads-of-a-private-kazedama-pointer)
checks two retained GP loads against the compiled load and store of the
same private word. The seven objects added 27,452 text bytes. Both maps
leave 12 bytes of trailing alignment in `retained.o`.

Phase 3A BFD reproduced all 67 files. `kl2.py verify` confirmed all 7,338
ledger entries. Against the `cf9db63` snapshot, `kl2.py compare` found all
7,464 results unchanged. The full check reported no link diagnostics.
Both CI checks and all 1,056 WSL tests passed without skips.

### Stage 19B sweep

Against `cf9db63`, `kl2.py verify` and `progress` confirm 18 new functions
in nine TUs from 32 gaps in 15 TUs. The gain is 7,236 function bytes and
28 alignment bytes. Before `sceGsResetGraph` (0x002FF760), coverage is
7,356 of 7,795 functions (94.37%) and 1,894,528 of 2,094,936 mapped bytes
(90.43%). `check --all --json` and `compare` show 14 additions, three
DIFFER and one ERROR becoming unflagged EXACT. No link diagnostics or
new flags. The gallery array grew to 19 pointers based on the stores
through 0x0017BBBC. Ten existing `bios.c` data placement diagnostics
shifted by eight bytes with no change in differing word counts.

**Stage 20A candidates** passed `ownership.text_base` and `batch.provider`.
Each row covers the whole TU. No Gold link or admission ran.

| TU | Text base | New matches | Functions | Mapped bytes | Object `.text` |
|---|---|---:|---:|---:|---:|
| `abe/ab_shibuki_b.cc` | 0x002B88D0 | 4 | 24 | 3,256 | 3,256 |
| `kazuya/sinit.c` | 0x0017B7C8 | 1 | 3 | 1,880 | 1,880 |
| `taka/tk_wsmk.cc` | 0x002FCF68 | 1 | 8 | 1,456 | 1,456 |
| `harada/hr_obcon4.c` | 0x00110790 | 2 | 6 | 976 | 972 |
| **Total** | | **8** | **41** | **7,568** | **7,564** |

- `tk_warp.cc` closed both gaps (6 functions, 1,280 bytes). Both layout
  checks rejected three bases. GCC emits `CWarpMan` at +0x4B0 instead of
  +0x440. Reversing the inlines put a tail wrapper first three times.
- The single-vector t6 helper covers 0x002F9C34 and 0x002FD188. Its
  explicit operands let GCC keep unrelated values live. Reformatting
  the older t6 helper flagged four ledger entries and was discarded.
  Water smoke groups the emitter with three vectors and uses C linkage
  for `sceVu0ScaleVector`. Its RTTI string follows two retail vtables.
- Shibuki B uses A's iterator layout. Jumps at 0x002B93A0/A8 target the
  overloads at 0x002B8620/28, now named by their verified object symbols.
  Each retained shared change passed isolated verification, full check
  and comparison before callers were integrated.
- Enemy Wave computes the texture byte offset before adding `modelData`.
  That resolved three register differences and restored two literals
  for `CObjEcWaveA::OnMain`. The 60-byte colour initializer at 0x0025DC88
  matched an isolated pin using the demo's `_GLOBAL_$I$Initialize__11CObjEbWaveA`.
  Moving the upstream test changed the generated symbol and removed an
  existing ERROR from comparison. Both test-related errors remain in tree.
- `hr_0100_tree` uses 0xCB0000 at 0x00335D60. The save callback takes a
  float in f12. `ReadFile` uses a file-local aligned buffer at 0x006487D0,
  and the SFX warning at 0x003EF960 uses Shift-JIS. `ObjGimViking` calls
  the table at 0x003BC598. The standalone `CWpoleMan` matches at 0x002FCA08.

**Remaining gaps.** Retail disassembly and the baseline ledger show 446
adjacent COP1 compare/branch pairs with an empty delay slot and none with
a filled slot among verified functions. The assembler inserts a nop for
the following six cases. Forcing the schedule would require disallowed
CPU controls. No matching rounds were spent on them.

| TU | Function address and branch offset |
|---|---|
| `tk_ssmk.cc` | 0x002F6A00 +0x128, 0x002F6FA8 +0x100 |
| `bigrock.c` | 0x0021F340 +0xF8 |
| `gussys.c` | 0x00221D50 +0xA4 |
| `pendulum.c` | 0x00223810 +0xC0 |
| `viking.c` | 0x00228C70 +0xDC |

- `func_00223998` has zero differing words but an ambiguous `nkBalloonHit`
  call and conflicting `.lit4` bases (0x003F92D8/E4). Both Pendulum and
  Viking need three preceding angle literals from their blocked callbacks.
- `GetMem` fell from 40 to 36 differing words by advancing the index
  on break. Three identical 196-byte results still rotated the inner loop.
  The original body remains. `func_002FC620` still has a best of 21.
  Retail splits a float load across the `rand` delay slot at +0xC4.
- Taki B and Jetimo stopped at 61 and 264 differing words respectively.
  See Near misses for the remaining instructions and dependent callback.

### Stages 18A and 18B

**18A** retained all 394 Stage 17A objects with identical hashes. The
four TUs closed in 17B added 47,220 compiled text bytes. Both Gold maps
leave the four trailing zero bytes of `kitfiremain.c` in `retained.o`.
The [GIM pixel proof](phase3b-plan.md#retained-gim-pixels) accounts for
two words that resemble a reference into `func_00233020`.

Both independent Gold links matched retail with 0/14 reserved TUs. All
four additions passed omission and one-byte controls. Phase 3A BFD
reproduced all 67 reference files. Against `7567d23`, `kl2.py compare`
found all 7,451 results unchanged. The full check reported no link
diagnostics. All 1,055 tests passed without skips.

**18B** checked 28 gaps across 13 TUs at `7567d23`. The 15 new matches
closed all mapped function gaps in eight TUs and added 12,432 bytes
to the ledger, including 28 bytes of alignment. In the game range before
`sceGsResetGraph` (0x002FF760), the ledger covers 7,338 of 7,795 functions
(94.14%) and 1,887,264 of 2,094,936 mapped bytes (90.09%).

`kl2.py compare` found 13 new bodies, `SfxPacketMakeLight` down from 46
differing words to zero and `nkStageInit1` clear of its asm flag. All 15
are unflagged EXACT. The other 7,449 results stayed identical, with no
link diagnostics. Each shared header passed a separate `verify`, full
check and comparison before integration. Both CI checks passed and WSL
pytest passed all 1,054 tests without skips.

The SDK seed helper leaves `mfc1` to GCC and transfers the value to VU0.
The three-operand XYZ add preserves the first vector's W in PP1306 and
PP2700. The Rikri Stone RGBA transfer at 0x002B07F0 writes only to a
DMA packet. It declares no output to C memory and must not be used for
copies the CPU reads back.

The seven **Stage 19A Gold admissions** passed `ownership.text_base` and
`batch.provider` in 18B. The last two columns cover each complete TU.

| TU | Text base | New matches | Verified functions | Mapped bytes | Object `.text` |
|---|---:|---:|---:|---:|---:|
| `ab_rikristone.cc` | 0x002AFA00 | 4 | 29 | 11,480 | 11,480 |
| `ab_hanabitama_a.cc` | 0x00275198 | 2 | 15 | 3,960 | 3,960 |
| `ab_kazedama.cc` | 0x00287968 | 2 | 22 | 2,712 | 2,712 |
| `sinit.c` | 0x001B44C8 | 1 | 7 | 2,440 | 2,440 |
| `tk_pp2700.cc` | 0x002F4B10 | 1 | 8 | 2,440 | 2,436 |
| `tk_pp1306.cc` | 0x002F3A10 | 1 | 8 | 2,320 | 2,316 |
| `sfxdraw.c` | 0x00214790 | 1 | 5 | 2,112 | 2,108 |
| **Total** | | **12** | **94** | **27,464** | **27,452** |

The objects contain 27,272 function bytes and 180 bytes of internal
padding. Three spans end in four more bytes each. Specialising the
Rikri Stone scratchpad copy in place and restoring the retail order of
the two DMA routines in `sfxdraw.c` resolved their base conflicts.
Stage 18B stopped at preflight. Stage 19A linked all seven objects.

`tk_line.cc` accounts for the other three matches and 1,232 mapped
bytes. Both checks rejected this layout (29 functions, 4,024
mapped bytes, 4,020 text bytes). GCC emits the standalone `CLineMan`
and `CLine` constructors at +0xF40 and +0xF90 instead of +0xDA8 and
+0xEE8, leaving five bases. Reversing the inline order moved the tail
wrappers to the front.

### Stages 17A and 17B

**17A** retained all 386 providers from 16A. The five TUs closed in 16B
added 50,916 compiled text bytes. The sweep added `ab_switch_a.cc`,
`rtdoor1.c` and `tk_objfunc.c` for another 12,308 bytes. All 229 functions
were already verified. The ledger and all 7,439 checker results stayed
unchanged against `20659ea`.

Both experimental Gold links matched retail with 0/14 reserved TUs.
All eight additions and 58 requalified objects passed both omission and
one-byte controls. Phase 3A BFD reproduced all 67 reference files.
The [Stage 17A plan](phase3b-plan.md#stage-17a) lists the contributions,
retained padding and remaining single-base blockers.

**17B** added 12 unflagged EXACT results against `20659ea` (`kl2.py compare`).
Nine target functions added 8,704 mapped bytes. Three direct callees of
`abAreaInit` in the same batch added 2,192 more. The total gain of 10,896
bytes includes 16 bytes of alignment. All 7,439 earlier results were
unchanged. The full check reported zero link diagnostics. Both CI checks
passed and WSL pytest passed all 1,054 tests without skips.

Four TUs passed the Stage 17B preflight without gaps. For each object,
`ownership.text_base` and `batch.provider` agreed on a single base and
checked the ledger, layout, padding, data and relocations.

| TU | Text base | Verified functions | Mapped bytes | Object `.text` |
|---|---:|---:|---:|---:|
| `kitfiremain.c` | 0x0022F328 | 26 | 17,408 | 17,404 |
| `ab_exp00.cc` | 0x0025E448 | 22 | 10,832 | 10,832 |
| `ab_expcnt_a.cc` | 0x00263A70 | 10 | 7,992 | 7,992 |
| `ab_itemptcl_a.cc` | 0x0027AEF0 | 31 | 10,992 | 10,992 |
| **Total** | | **89** | **47,224** | **47,220** |

The last four bytes of the `kitfiremain.c` span are retail zero padding.
The Exp00 and Item initialisers extend their original spans by 856 and
1,280 bytes respectively. Stage 18A admitted all four objects.

### Stages 16A and 16B

**16A** retained all 377 providers. The eight TUs closed in 15B/C supplied
72,860 compiled text bytes. Four trailing alignment bytes in the mapped
span of `okbman.c` remain in `retained.o`. Reordering Pool A and specialising
two templates put all 56 unflagged EXACT functions at one text base
(0x002A1FE0), adding 19,504 bytes. Against `92847fa`, `kl2.py compare`
found no changes across 7,422 functions. The full check reported no link
diagnostics or new inline assembly flags.

Both Gold reader links matched retail with 0/14 reserved TUs. All nine new
providers and four requalified providers passed both omission and one-byte
controls. Phase 3A BFD reproduced all 67 reference files. `verify` confirmed
all 7,293 ledger entries and all 1,054 tests passed without skips.

**16B** Against `92847fa`, `compare` found 17 new unflagged EXACT results and one
DIFFER that became unflagged EXACT (`TestHitPoly`). These 18 entries add
8,488 mapped bytes, including 48 bytes of alignment. All other results
were unchanged. `check --all --json` reported no link diagnostics or new
assembly flags. CI passed with and without the base ledger. All 1,054
tests passed without skips.

The five single-base candidates from 16B cover 50,920 mapped bytes.
The last four bytes of the `taka_eff.cc` span are retail zero padding.
`tk_partman.cc` has all 42 matches but five implied bases. The standalone
constructors at 0x002F2DA8 and 0x002F2F40 follow the wrappers in the object.
With `-Winline`, the EE compiler reports that sibling calls prevent inlining.
Of the four wrappers ending in tail jumps, only 0x002F2FA8 has a call
from this TU. The other three lack a local use to defer emission.

### Stages 15A, 15B and 15C

**15A** added nine providers (368 to 377) and 62,092 bytes of compiled
`.text` (1,292,412 to 1,354,504). Both experimental Gold links matched
retail with 0/14 reserved TUs. All nine omission and nine one-byte
controls passed. Pytest passed 1,054/1,054 without skips. The operational
Phase 3A BFD build matched all 67 files.

**15B** added 21 matches and 14,600 mapped bytes. **15C** added 17
matches and 13,792 mapped bytes. Against Stage 15A (`c9fbe28`), all 38
changes were unflagged EXACT improvements. Neither run reported link
diagnostics. No new inline assembly flags appeared.

### Stage 14

Against Stage 13 (`e001704`), `compare` found exactly 28 new unflagged EXACT
results and no regressions or new flags. The full checker reported no link
diagnostics. All 1,046 tests passed without skips. BFD reproduced all 67 files.

- **14A** corrected both maps at 0x00129700 and matched `htCallabDrawShadow`
  (56 bytes). Seven more providers brought Gold to 1,289,712 text bytes
  (56.4343%) before integration. Both integrated runs reproduced retail
  and excluded all 14 reserved TUs.
- **14B** added VU0 helpers and matched `abScreenFlush` and `func_0028E038`
  (+2,160 mapped bytes).
- **14C** added 25 matches across ten TUs (+22,848 mapped bytes). The
  final missile handler extended an existing Gold provider, `okmmis00.c`,
  by 2,700 text bytes including alignment.

Stage 13A added ten Gold providers. Both integrated links reproduced
retail and excluded all 14 reserved TUs. Stage 13B added six matches
and 4,496 mapped bytes, including two VU0 helpers used by Title and
KitFireCPU. Stage 13C added ten matches and 15,152 mapped bytes in
Laser A and Pool A. Against Front D (`9cabcd0`), the only changes were
16 new unflagged EXACT results. The checker reported no link diagnostics.
All 1,031 tests passed without skips.

Stage 12 added 315 verified functions and 28,576 mapped bytes to
`2fb81d5`. The full comparison found 304 new functions, six DIFFER
results that became EXACT and five exact functions cleared of assembly
flags. No link diagnostics or new flags appeared. Two map batches
separated 88 starts without changing the byte denominator.

The [25 checkpoints](phase3b-plan.md#stage-12) document every admission
and near miss. The first link retained 301 of the previous 304 providers.
Object returned in 12.4. No later checkpoint lost a provider. The final
link gained 104,864 text bytes over Stage 11.12. Both runs matched retail
and all 1,016 tests passed without skips.

**Open blockers after Stages 19A and 19B**

- The [three single-base probes](phase3b-plan.md#three-single-base-probes)
  left 22 unproven HI/LO pairs in the graph for `game.c` and 12 for
  `gim_test2.c`. The ten-byte `.rodata` string in `taka_ot.cc` is absent
  from retail.
- Thirteen gaps remain in five Stage 18B TUs. Lightning A needs
  0x00292200 to place three siblings' `.lit4` references.
  Kazedama B still hoists the colour address out of the loop.
  Instruction triage ruled out eight targets in `route.c`, `popuka.c`
  and `okgmain.c` before iteration. Retail fills the delay slot after
  adjacent COP1 compares and branches. All 445 such pairs in the
  baseline ledger have a nop there. The earlier controls required
  `.set noreorder`, outside the helper policy. See [Near misses](#near-misses).
- Eleven of the 20 Stage 17B targets remain open in eight TUs. Nine need instructions
  or scheduling controls outside the hardware helper policy in the forms
  tested. `OkReLoad_tim` is three words away. The `abAreaInit` draft still
  has three map notes and seven undefined C++ calls. See [Near misses](#near-misses).
- Stage 26B matched `abJigenDraw`. `ab_util.cc` still lacks 4,888
  bytes at 0x002D8570. See [Near misses](#near-misses) for the stops.
- `raycrs.c` has a single base, but the 104-byte `StTriFloat` still uses
  flagged assembly. `tk_2de630.cc` lacks 1,040 bytes across three gaps.
  `tk_startplate.cc` needs a definition of `Draw__5CWave` at 0x002FB280.
- Gold rejects SCOMMON (`0xff03`) before layout in `td_job.c`.
  The COMMON buffers in `h_sound.c` appear in reverse retail order.
  The four-byte `.sbss` in `hr_prm.c` still needs a retail address
  for `hrpt_vcntid`. No relocation or map entry supplies one.

**Integration history**

Front B and B2 contributed 153 verified functions beyond Stage 11 and
Front C contributed 108. After removing 100 duplicates, `verify` confirmed
261 additions (+64,320 mapped bytes). Against the Stage 11.12 merge,
`compare` found 249 new functions, 11 DIFFER results that became EXACT
and one EXACT result that no longer uses flagged assembly. All 261 are
unflagged. The full check reported no link diagnostics after the Hato and
Kazuya dispatch tables received distinct local names.

Review of PR #106 found that `nkKuLightObj` and `sbHeroKabeCheck` relied
on explicit floating-point register assignments. Removing them changed
six and 21 words respectively. Both sources retain their Stage 11 versions.
The ledger excludes both functions. `sbHeroKabeCheck` still matches through
flagged assembly, and `nkKuLightObj` remains unrecovered.

At integration, 27 of the 29 candidate rows marked PASS joined the
12.1 link. The exceptions were `klohit2.c` and `vtwavemain.c`.
`sample.c` qualified in 12.13. COMMON in `h_sound.c` and SCOMMON in
`td_job.c` remain unresolved. The map now distinguishes the eleven
projection tails from the shared implementation in `ab_vu0.cc`.

### Checker history

Measured with `tools/kl2.py check --all`, `verify` and `progress`, all with the current checker: the
baseline and Phase 0 on 2026-12-03, Phase 1 on 2026-12-04. "Baseline" is upstream's code at commit
`2c4735c`. "Phase 0" adds the pilot (`hEvObjMukiChange`, see Findings); it differs from the baseline only
in `src/hoshino/h_event.c`, and upstream's version of that file was checked in a private copy of the tree.
"Phase 1" adds the clean-room SDK headers in `include/sdk/` (Findings) and the ledger entries they made
provable; no file in `src/` or `tools/` other than `tools/matched.tsv` changed in it. "Phase 2",
measured on 2026-12-04 at commit `80dae9d`, adds the line-ending policy, map corrections drawn from the
Demo Disc 2.3 debug symbols and checked on retail, five source fixes, and the ledger entries they made
provable (Findings, "Phase 2"); no tool changed in it. "Phase 2C", measured on 2026-12-04 at
commit `e5e700f`: the last three TUs compile, one checker rule (statics resolved by layout), map names
recovered from the demo and checked on retail, source and data-layout fixes, `hr_mapv.c`'s three
placeholders decompiled, and the ledger entries they made provable (Findings, "Phase 2C"). "Audit" is
the independent audit of Phases 0 to 2C, measured on 2026-12-04 at commit `0370e8e`: stricter ledger and
checker rules, 75 function starts added to the map, one map name removed, SDK linkage and naming fixes,
and one source fix (Findings, "Independent audit"). "Now (closing)" applies the maintainer's decisions on the
audit, measured on 2026-12-04 at commit `435cbc3`: a stricter data-placement rule and the six ledger
entries it no longer proves, 248 function starts added to the map, 28 position-only names unnamed, the
13 handler tables unsized, `cpad.cc`'s `const`, neutral SDK parameter names and `tools/kl2.py compare`
(Findings, "Closing the audit"). "Phase 2B", measured on 2026-12-05 and committed as `efb58cb` to
`d3277b3`: the Phantasy Reverie Series investigation, `tools/kl2.py prs-align`, clean-room `libvu0`
prototypes, missing declarations, four source fixes, 21 map renames, and the ledger entries they made
provable (Findings, "Phase 2B"). "Audit 2B", measured on 2026-12-05 on the tree over `d3277b3`: the
independent audit of Phase 2B and the maintainer's decisions on it (Findings, "Audit of Phase 2B").

**Contributor engine, step 3** (2026-12-20, working tree over `9fe1d0c`). Six isolated TUs added
17 entries through `check SRC --record` (+4,720 bytes of mapped spans). Comparing the two
`check --all --json` reports with `tools/kl2.py compare` found 15 DIFFER → EXACT, two new EXACT and
one smaller DIFFER. The other 2,039 function results and 12 empty TUs were unchanged. Both runs
exited 1 with empty stderr. The 66 inline-asm EXACT remain uncounted. See Findings and Near misses.

**Contributor engine, Wave 4** (2026-12-20, working tree over `5305230`). Five TUs added
104 non-asm entries via `check SRC --record` (+16,832 mapped bytes). `compare` on the two
`check --all --json` reports found two DIFFER → EXACT and 102 new EXACT. All 2,055 other
results and the 12 empty TUs were unchanged. Both checks exited 1 with empty stderr.
The isolated header and map comparisons changed zero results. No function boundary moved.
In WSL with pinned binutils, `python3 -m pytest tools/tests -rs` passed 648 tests with zero
skips. `python3 tools/ci_checks.py` checked 530 paths and 1,862 rows in a temporary index.

**Contributor engine, Wave 5** (2026-12-20, base `c9955a5`). Seven TUs, four new.
`check SRC --record` added 152 non-asm matches (+41,504 mapped bytes).
`compare` on `check --all --json` found two DIFFER → EXACT and 150 new EXACT.
The other 2,157 results and 12 empty TUs were unchanged. Both runs exited 1 with
empty stderr. The isolated map and header comparisons changed no results.
All 8,290 starts are unchanged. One formerly named start now uses its address.
`python3 tools/ci_checks.py` checked 534 tracked files and 2,014 rows.
`python3 -m pytest tools/tests -rs` passed 648 tests with no skips under WSL with pinned binutils.

**Contributor engine, Wave 6** (2026-12-20, base `6a818c0`). Six TUs, five new.
`check SRC --record` added 204 non-asm matches (+59,776 mapped bytes).
`compare` on the two `check --all --json` reports found one DIFFER → EXACT and
203 new EXACT. All other 2,308 results and 12 empty TUs were unchanged. Both checks
exited 1 with empty stderr. Each isolated map and header comparison changed zero
results. No function boundary moved. `python3 tools/ci_checks.py` checked 539 files
and 2,218 rows. `python3 -m pytest tools/tests -rs` passed 648 tests with no skips
under WSL with pinned binutils.

**Contributor engine, Wave 7** (2026-12-21, base `b6aefa1`). Six new C TUs added
313 non-asm EXACT entries through `check SRC --record` (+70,960 mapped bytes).
`verify` proved all 2,531 entries. `compare` on the two `check --all --json` reports
found only the 313 additions. All 2,512 previous results and 12 empty TUs were
unchanged. Both checks exited 1 with empty stderr. Each of seven isolated header
and map checks preserved every baseline result. Four new starts split existing
unrecorded spans. The byte denominator stayed fixed. In WSL with pinned binutils,
`python3 -m pytest tools/tests -rs` passed 648 tests with no skips.
`python3 tools/ci_checks.py` checked 545 tracked files and 2,531 ledger rows.

**Contributor engine, Wave 8** (2026-12-21, base `9ede778`). Four new and three
existing C TUs added 331 EXACT functions without inline asm through `check SRC --record`.
`verify` proved all 2,862 entries. `compare` on the two `check --all --json` reports
showed only the additions. All 2,825 previous results were unchanged. Two empty TUs
now contain matches. Both checks exited 1 with empty stderr and a clean link report.
Each of 11 serial map edits reproduced the baseline JSON and passed `verify`.
No header or function boundary changed. In WSL, `python3 tools/ci_checks.py` checked
561 files and 2,862 ledger rows using a temporary index. With pinned binutils,
`~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs` passed 658 tests with no skips.

**Contributor engine, Wave 9** (2026-12-21, base `3b0967d`). Three new and four
existing C TUs added 388 non-asm EXACT functions (+102,168 mapped bytes) through
`check SRC --record`. `verify` proved all 3,250 entries. Comparing the two
`check --all --json` reports gave 385 additions and three DIFFER to EXACT
changes in `okzdraw.c` (`OkGetLight`, `OkSetShadow`, `OkDrawGeneralN2T`). The other 3,153 results stayed identical, including 66 inline-asm
EXACT. Both checks exited 1 with empty stderr and no link problems. Each of
12 serial map edits and two header edits reproduced the baseline JSON and passed
`verify`. Five new starts split unrecorded spans. The byte denominator stayed fixed.
In WSL, `python3 tools/ci_checks.py` checked 564 files and 3,250 ledger rows.
With pinned binutils, `~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs`
passed 658 tests without skips.

**Contributor engine, Wave 10** (2026-12-22, base `4015455`). Seventeen new
C TUs and the existing `okbman.c` added 347 non-asm EXACT functions
(+103,216 mapped bytes) through `check SRC --record`. `verify` proved all
3,597 entries. Comparing the two `check --all --json` reports showed only
these additions. All 3,541 earlier results stayed identical, including 66
inline-asm EXACT. Eight TUs still define no functions. Both checks exited
1 with empty stderr and no link problems. Each of 27 serial map checks
(including a tentative name and its reversal) and three header checks
reproduced the baseline JSON and passed `verify`. Four starts split
unrecorded spans. The byte denominator stayed fixed. In WSL,
`python3 tools/ci_checks.py` checked 583 files and 3,597 ledger rows.
With pinned binutils, `~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs`
passed 658 tests without skips.

**Contributor engine, Wave 11** (2026-12-22, base `1de2d33`). The 21 new
Okanoyo C TUs added 158 non-asm EXACT functions (+58,312 mapped bytes)
through `check SRC --record`. `verify` proved all 3,755 entries. Comparing the
two `check --all --json` reports showed only the additions. All 3,888
earlier results stayed identical, including 66 inline-asm EXACT. Eight
TUs still define no functions. Both checks exited 1 with empty stderr
and no link problems. Each of 10 serial header and map checks reproduced
the baseline JSON and passed `verify`. One new start split an unrecorded
span. In WSL, `python3 tools/ci_checks.py` checked 608 files and
3,755 ledger rows. With pinned binutils, the project venv's
`python -m pytest tools/tests -rs` passed 658 tests without skips.

**Contributor engine, Wave 12** (2026-12-23, base `1dcee3e`). Six Zone C TUs
added 58 non-asm EXACT entries via `check SRC --record` (+29,728 mapped bytes).
`verify` proved 3,813 entries. Comparing the two `check --all --json` reports
found 54 additions and four DIFFER to EXACT changes. All 4,042 other function
results and eight empty TUs stayed identical. Both checks exited 1 with empty
stderr and no link diagnostics. Each of four serial header and map checks
reproduced the base JSON and passed `verify`. One new start split an unrecorded
span. In WSL, `python3 tools/ci_checks.py` checked 611 files and 3,813 rows
in a temporary index. The project venv's `python -m pytest tools/tests -rs`
with pinned binutils passed 658 tests without skips.

**Contributor engine, Wave 13** (2026-12-23, base `d499e5f`). In 20 TUs,
`check SRC --record` added 85 non-asm EXACT functions (+26,072 mapped bytes).
`verify` proved 3,898 entries. Comparing the two `check --all --json` reports
found 82 additions and three DIFFER to EXACT changes. The other 4,097 results
and eight empty TUs stayed identical. Both runs exited 1 with empty stderr
and no link diagnostics. All 14 serial map and header checks passed `verify`.
Against the base, six changed no results and eight showed only the improvement
to `CTexManager::Instance`. Three starts split two unrecorded spans. In WSL,
`python3 tools/ci_checks.py` checked 631 paths and 3,898 rows in a temporary
index. The project venv's `python -m pytest tools/tests -rs` with pinned
binutils passed 658 tests with no skips.

**Contributor engine, Wave 14** (2026-12-23, base `7abced6`). Ten Abe C++ TUs
added 46 non-asm EXACT entries via `check SRC --record` (+5,416 mapped bytes,
5,324 instruction bytes). Three providers below 0x00240000 account for 200 mapped
bytes. Ten serial map/header comparisons against the base changed no results.
Each passed `verify`. On the integrated tree, `verify` proved all 3,944 rows.
`compare` on `check --all --json` found only the 46 additions. All 4,182 old
results and eight empty TUs stayed unchanged, with no link diagnostics.
WSL pytest passed 658 tests with no skips using the pinned binutils in a private
mount namespace. CI checked 639 paths and 3,944 rows in a temporary index.

**Contributor engine, Wave 15** (2026-12-23, base `8972f54`). The retail
checker proved 19 new non-asm functions in 19 Abe C++ TUs, 14,344 instruction
bytes and 14,376 mapped bytes. The baseline JSON contains 278 TUs, one fewer
than the historical Wave 14 column. The integrated JSON contains 295, including
17 new files. All 4,228 previous results and eight empty TUs stayed unchanged.
The link report was empty. Each serial header and map comparison changed zero
results and passed `verify`. WSL pytest passed 658 tests without skips using
the pinned binutils in a private mount namespace.

**Contributor engine, Wave 16** (2026-12-23, base `4a7b27d`). In 26 Abe C++ TUs
(six new), `check SRC --record` added 57 non-asm EXACT entries, 10,148 instruction
bytes and 10,224 mapped bytes. `verify` proved all 4,020 rows. The two
`check --all --json` runs exited 1 with empty link reports. `compare` found only
the 57 additions. All 4,247 previous results and eight empty TUs stayed unchanged.
Each serial header/map comparison preserved the baseline. Both maps gained names
at 42 existing starts and six data addresses. No boundary moved. WSL pytest
with pinned binutils in a private mount namespace passed 658 tests without skips.

**Contributor engine, Wave 17** (2026-12-23, base `215f3ae`). Seven C++ TUs
(five new) added 45 non-asm EXACT entries via `check SRC --record`, 3,992
instruction bytes and 4,088 mapped bytes. `verify` proved all 4,065 rows.
Both `check --all --json` runs exited 1 with empty link reports. `compare`
found 44 additions and TkInit DIFFER to EXACT. The other 4,303 results and
eight empty TUs stayed unchanged. Serial map and header checks preserved
the baseline. The new Kiryu callback splits an unmatched span. WSL pytest
passed 658 tests without skips with pinned binutils in a private mount namespace.

**Contributor engine, Wave 18** (2026-12-23, base `61e403d`). Twenty Taka C++ TUs
(17 new) added 187 non-asm EXACT entries via `check SRC --record`, 28,820
instruction bytes and 29,008 mapped bytes. `verify` proved all 4,252 rows.
Both `check --all --json` runs exited 1 with empty link reports. `compare`
found 186 additions and TkMainLoop DIFFER to EXACT. The other 4,347 results
and eight empty TUs stayed unchanged. Nine serial map and header comparisons
preserved every baseline result. The 113 new starts split unmatched spans.
WSL pytest passed 658 tests without skips with pinned binutils.

**Contributor engine, Wave 19** (2026-12-23, base `63cb10b`). Fourteen Taka
C++ TUs (six new) added 62 non-asm EXACT functions via `check SRC --record`,
9,792 instruction bytes and 9,928 mapped bytes. `verify` proved all 4,314 rows.
Both `check --all --json` runs exited 1 with empty link reports. `compare`
showed only the 62 additions. All 4,534 previous results and eight empty TUs
were unchanged. Serial map and header checks preserved the baseline. Eighteen
splits and two false starts removed give a net increase of 16 functions.
WSL pytest passed 658 tests without skips with pinned binutils.

**Contributor engine, Wave 20** (2026-12-23, base `ba4e873`). The 25 Taka
C++ TUs with gains include seven new files. `check SRC --record` added 116
non-asm EXACT functions, 29,536 instruction bytes and 29,752 mapped bytes.
`verify` proved all 4,430 rows. Both `check --all --json` runs exited 1 with
empty link reports. Of 4,596 previous results, only TkAddEffect changed
(10 differing words to EXACT). All 115 additions are EXACT. Eight TUs
remain empty. The maps gained 43 function starts. WSL pytest passed 658
tests without skips with pinned binutils.

**Contributor engine, Wave 21** (2026-12-26, base `29e8eb5`). Two new TUs
added 16 non-asm EXACT functions via `check SRC --record`, 3,208 instruction
bytes and 3,224 mapped bytes. `verify` proved 4,446 entries. Comparing
`check --all --json` reports showed only the 16 additions, with no link
conflicts. WSL pytest passed all 658 tests without skips.

**Contributor engine, Wave 22** (2026-12-26, base `c889a85`). Three TUs
added 91 non-asm EXACT functions via `check SRC --record`, 8,128 instruction
bytes and 8,392 mapped bytes. `verify` proved all 4,537 entries. The full
JSON comparison showed 90 additions and AcxDecodeMotion moving from 22
differing words to EXACT. No link conflicts. All 658 WSL tests passed.

**Contributor engine, Wave 23** (2026-12-26, base `6daa841`). Three TUs
added 50 non-asm EXACT functions via `check SRC --record`, 5,760 instruction
bytes and 5,824 mapped bytes. `verify` proved all 4,587 rows. Full JSON
comparison found only 50 new EXACT results and no link conflicts. WSL
pytest passed 658 tests with no skips.

**Contributor engine, Wave 24** (2026-12-26, base `f59102a`). Two TUs
added 23 non-asm EXACT functions via `check SRC --record`, 1,644 instruction
bytes and 1,696 mapped bytes. `verify` proved 4,610 entries. The full
JSON comparison found only 23 new EXACT results and no link conflicts.
All 658 WSL tests passed without skips.

**Contributor engine, Wave 25** (2026-12-26, base `dd1ed44`). Three TUs
added seven non-asm EXACT functions via `check SRC --record`, 11,588
instruction bytes and 11,608 mapped bytes. `verify` proved 4,617 entries.
The full JSON comparison showed four ERROR and three DIFFER becoming
EXACT, with no other changes or link conflicts. All 658 WSL tests passed
without skips.

**Contributor engine, Wave 26** (2026-12-26, base `fba24d9`). Two TUs
added seven non-asm EXACT functions via `check SRC --record`, 12,228
instruction bytes and 12,240 mapped bytes. `verify` proved 4,624 entries.
The full JSON comparison showed three additions and four DIFFER becoming
EXACT, with no other changes or link conflicts. WSL pytest passed 658 tests
without skips.

**Contributor engine, Wave 27** (2026-12-26, base `aa90ef3`). Three TUs
added 90 non-asm EXACT functions via `check SRC --record`, 12,568
instruction bytes and 12,664 mapped bytes. `verify` proved 4,714 entries.
The full comparison showed just the 90 additions and no link conflicts.
Seventeen boundaries raised the function denominator to 8,501. WSL
pytest passed 658 tests without skips.

**Contributor engine, Wave 28** (2026-12-26, base `d44be57`). Three TUs
added 33 non-asm EXACT functions via `check SRC --record`, 7,020 instruction
bytes and 7,096 mapped bytes. `verify` proved 4,747 entries. Full comparison
showed only 33 additions and no link conflicts. All 658 WSL tests passed
without skips.

**Contributor engine, Wave 29** (2026-12-26, base `42f34f2`). Four TUs
added 11 non-asm EXACT functions, 11,096 instruction bytes and 11,120
mapped bytes. All 4,758 ledger entries verified. The comparison showed
only those 11 gains and the link report was clean. All 658 tests passed
without skips.

**Contributor engine, Wave 30** (2026-12-26, base `d69774a`). Eight Abe
TUs added 112 non-asm EXACT functions, 8,708 instruction bytes and 8,896
mapped bytes. Ten boundaries divide existing spans. The map changes
and the shared header extraction each preserved all previous results
in separate full comparisons. The final comparison showed only the 112
gains. All 4,870 ledger entries verified and the link report was clean.
All 658 tests passed without skips.

**Contributor engine, Wave 31** (2026-12-26, base `f652ae2`). Five TUs
added 30 non-asm EXACT functions, 12,376 instruction bytes and 12,432
mapped bytes. Splitting the span at 0x001CEE88 adds one function to the
denominator. The isolated maps preserved all previous results. All 4,900
entries verified, with only the 30 gains and a clean link report.
All 658 tests passed without skips.

**Contributor engine, Wave 32** (2026-12-26, base `8d3c718`). Five TUs
added 41 non-asm EXACT functions, 12,096 instruction bytes and 12,176
mapped bytes. The isolated map comparison was unchanged. All 4,941
ledger entries verified. The full comparison showed only the 41 gains
and no link problems. All 658 tests passed without skips.

**Contributor engine, Wave 33** (2026-12-26, base `c57a3db`). Seven TUs
added 84 non-asm EXACT functions, 14,484 instruction bytes and 14,656
mapped bytes. Eight new boundaries divide existing spans. All 5,025
entries verified, covering 1,146,312 mapped bytes (50.16%). Four
separate checks of map, header and linkage changes preserved every
prior result. The final comparison showed only the 84 gains and
the link report was clean. All 658 tests passed without skips.

**Contributor engine, Wave 34** (2026-12-26, base `16c7aac`). Eight Abe TUs
added 85 non-asm EXACT functions, 7,136 instruction bytes and 7,288 mapped
bytes. Fifteen boundaries split existing spans. All 5,110 entries verified
at 1,153,600 mapped bytes (50.48%). Three isolated map and header comparisons
preserved all prior results. The final comparison gained 84 new results and
resolved abGimInit. The link report was empty. All 658 tests passed without skips.

**Contributor engine, Wave 35** (2026-12-27, base `102483c`). Ten TUs added
22 ledger entries through `check SRC --record` (+19,912 instruction bytes,
+19,976 mapped bytes). `verify` proved 5,132/5,132. Comparing both
`check --all --json` reports gave 16 EXACT flag changes, two DIFFER to EXACT
and four new EXACT. The remaining 5,350 results were identical. Both checks
exited 1 with empty stderr and no link conflicts. The checker, maps and
boundaries stayed unchanged. WSL pytest passed 722 tests without skips
with the pinned MIPS binutils. Public CI checks passed on 745 tracked files
and 5,132 ledger rows. See Findings and Near misses.

**Contributor engine, Wave 36** (2026-12-27, base `9a099de`). Six TUs added
22 entries through `check SRC --record` (+17,512 instruction bytes and +17,560
mapped bytes). `verify` proved 5,154/5,154. Comparing both `check --all --json`
reports gave 13 additions, four DIFFER to EXACT and five EXACT flag changes.
The remaining 5,363 results stayed identical. Both runs exited 1 with empty
stderr and no link conflicts. WSL pytest passed 722 tests without skips with
pinned binutils. Public checks passed on 745 tracked files and 5,154 rows.
No map, checker, build or boundary changes. See Findings and Near misses.

**Contributor engine, Wave 37** (2026-12-27, base `005d75a`). Six TUs added
14 entries through `check SRC --record` (+2,472 instruction bytes and +2,496
mapped bytes). `verify` proved 5,168/5,168. Comparing both `check --all --json`
reports gave 13 additions and one DIFFER to EXACT. The remaining 5,384
results stayed identical. Both checks exited 1 with empty stderr and no
link conflicts. WSL pytest passed 722 tests without skips with pinned
binutils. Public checks passed on 745 tracked files and 5,168 rows.
No map, checker, build or boundary changes. See Findings and Near misses.

**Contributor engine, Wave 38** (2026-12-27, base `23a6e54`). Three TUs added
15 entries through `check SRC --record` (+3,516 instruction bytes and +3,544
mapped bytes). `verify` proved 5,183/5,183. Comparing the two `check --all --json`
reports gave 14 additions and one EXACT flag change. The remaining 5,397
results stayed identical. Both checks exited 1 with empty stderr and no
link conflicts in the final comparison. WSL pytest passed 722 tests without
skips with pinned binutils. Public checks passed on 746 files and 5,183 rows.
The map gained one data symbol. No boundary, build or checker changes.

**Contributor engine, Wave 39** (2026-12-27, base `9776cbf`). Across 6 TUs,
`check SRC --record` added 23 entries (+5,684 instruction bytes, +5,736 mapped).
`verify` proved 5,206/5,206. Of 5,432 results, only these 23 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 748 files and 5,206 rows.

**Contributor engine, Wave 40** (2026-12-27, base `bd4c5da`). Across 5 TUs,
`check SRC --record` added 19 entries (+4,644 instruction bytes, +4,680 mapped).
`verify` proved 5,225/5,225. Of 5,451 results, only these 19 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 748 files and 5,225 rows.

**Contributor engine, Wave 41** (2026-12-27, base `b013eb9`). Across 3 TUs,
`check SRC --record` added 11 entries (+1,524 instruction bytes, +1,544 mapped).
`verify` proved 5,236/5,236. Of 5,462 results, only these 11 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 748 files and 5,236 rows.

**Contributor engine, Wave 42** (2026-12-27, base `5f7884b`). Across 5 TUs,
`check SRC --record` added 8 entries (+2,048 instruction bytes, +2,064 mapped).
`verify` proved 5,244/5,244. Of 5,470 results, only these 8 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 750 files and 5,244 rows.

**Contributor engine, Wave 43** (2026-12-27, base `5190cbd`). Across 4 TUs,
`check SRC --record` added 9 entries (+2,720 instruction bytes, +2,736 mapped).
`verify` proved 5,253/5,253. Of 5,479 results, only these 9 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 751 files and 5,253 rows.

**Contributor engine, Wave 44** (2026-12-27, base `7d01d22`). Across 5 TUs,
`check SRC --record` added 19 entries (+6,044 instruction bytes, +6,080 mapped).
`verify` proved 5,272/5,272. Of 5,498 results, only these 19 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 752 files and 5,272 rows.

**Contributor engine, Wave 45** (2026-12-27, base `b46b8e6`). Across 3 TUs,
`check SRC --record` added 30 entries (+4,192 instruction bytes, +4,248 mapped).
`verify` proved 5,302/5,302. Of 5,528 results, only these 30 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 752 files and 5,302 rows.

**Contributor engine, Wave 46** (2026-12-27, base `54f2432`). Across 4 TUs,
`check SRC --record` added 19 entries (+5,336 instruction bytes, +5,384 mapped).
`verify` proved 5,321/5,321. Of 5,547 results, only these 19 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 753 files and 5,321 rows.

**Contributor engine, Wave 47** (2026-12-27, base `f9d2bf0`). Across 5 TUs,
`check SRC --record` added 27 entries (+7,272 instruction bytes, +7,312 mapped).
`verify` proved 5,348/5,348. Of 5,574 results, only these 27 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 753 files and 5,348 rows.

**Contributor engine, Wave 48** (2026-12-27, base `f76fab8`). Across 3 TUs,
`check SRC --record` added 23 entries (+2,256 instruction bytes, +2,296 mapped).
`verify` proved 5,371/5,371. Of 5,597 results, only these 23 changed in
`compare` on the two `check --all --json` reports. No link warnings or
regressions. WSL pytest passed 739 tests with zero skips. `ci_checks.py`
checked 753 files and 5,371 rows.

**Contributor engine, Wave 49** (2026-12-27, base `a7eddf1`). Across 8 TUs,
`check SRC --record` added 12 entries (+9,740 instruction bytes, +9,760 mapped).
`verify` proved 5,383/5,383. Only the 12 gains changed in `compare` on both full JSON
reports. No link warnings or regressions. WSL pytest passed 739 tests with zero
skips. `ci_checks.py` checked 753 files and 5,383 rows.

**Contributor engine, Wave 50** (2026-12-27, base `177a3a5`). Across 7 TUs,
`check SRC --record` added 35 entries (+14,052 instruction bytes, +14,112 mapped).
`verify` proved 5,418/5,418. Only the 35 gains changed in `compare` on both full JSON
reports. No link warnings or regressions. WSL pytest passed 739 tests with zero
skips. `ci_checks.py` checked 753 files and 5,418 rows.

**Contributor engine, Wave 51** (2026-12-27, base `0d7359d`). Across 8 TUs,
`check SRC --record` added 22 entries (+5,368 instruction bytes, +5,408 mapped).
`verify` proved 5,440/5,440. Only the 22 gains changed in `compare` on both full JSON
reports. No link warnings or regressions. WSL pytest passed 739 tests with zero
skips. `ci_checks.py` checked 753 files and 5,440 rows.

**Contributor engine, Wave 52** (2026-12-27, base `343ffc3`). Across 4 TUs,
`check SRC --record` added 24 entries (+3,788 instruction bytes, +3,824 mapped).
`verify` proved 5,464/5,464. Only the 24 gains changed in `compare` on both full JSON
reports. No link warnings or regressions. WSL pytest passed 739 tests with zero
skips. `ci_checks.py` checked 754 files and 5,464 rows.

**Contributor engine, Wave 53** (2026-12-27, base `b48af61`). Seven TUs added
20 entries through `check SRC --record` (+5,460 instruction bytes, +5,496 mapped).
`verify` proved 5,484/5,484. Full JSON `compare` found no regression or link warning.
The 26 changes include five new DIFFER functions needed for literal placement and
one previously flagged function now EXACT but still flagged. WSL pytest passed
739 tests with no skips. `ci_checks.py` checked 754 paths and 5,484 entries.

**Contributor engine, Wave 54** (2026-12-27, base `b5ac03a`). Across 8 TUs,
`check SRC --record` added 50 entries (+8,896 instruction bytes, +9,008 mapped).
`verify` proved 5,534/5,534. Full `check --all --json` and `compare` showed only
these 50 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 757 files and 5,534 entries.

**Contributor engine, Wave 55** (2026-12-27, base `b6a195d`). Across 8 TUs,
`check SRC --record` added 59 entries (+11,640 instruction bytes, +11,736 mapped).
`verify` proved 5,593/5,593. Full `check --all --json` and `compare` showed only
these 59 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 758 files and 5,593 entries.

**Contributor engine, Wave 56** (2026-12-27, base `7fc2387`). Across 8 TUs,
`check SRC --record` added 39 entries (+10,600 instruction bytes, +10,688 mapped).
`verify` proved 5,632/5,632. Full `check --all --json` and `compare` showed only
these 39 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 762 files and 5,632 entries.

**Contributor engine, Wave 57** (2026-12-27, base `2278a7d`). Across 8 TUs,
`check SRC --record` added 19 entries (+6,108 instruction bytes, +6,128 mapped).
`verify` proved 5,651/5,651. Full `check --all --json` and `compare` showed only
these 19 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 765 files and 5,651 entries.

**Contributor engine, Wave 58** (2026-12-27, base `8d9e460`). Across 8 TUs,
`check SRC --record` added 21 entries (+6,888 instruction bytes, +6,920 mapped).
`verify` proved 5,672/5,672. Full `check --all --json` and `compare` showed only
these 21 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 770 files and 5,672 entries.

**Contributor engine, Wave 59** (2026-12-27, base `aff0a2b`). Across 8 TUs,
`check SRC --record` added 65 entries (+12,404 instruction bytes, +12,544 mapped).
`verify` proved 5,737/5,737. Full `check --all --json` and `compare` showed only
these 65 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 776 files and 5,737 entries.

**Contributor engine, Wave 60** (2026-12-27, base `11bcc4b`). Across 8 TUs,
`check SRC --record` added 79 entries (+12,416 instruction bytes, +12,608 mapped).
`verify` proved 5,816/5,816. Full `check --all --json` and `compare` showed only
these 79 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 780 files and 5,816 entries.

**Contributor engine, Wave 61** (2026-12-27, base `4d8db8d`). Across 8 TUs,
`check SRC --record` added 60 entries (+10,956 instruction bytes, +11,064 mapped).
`verify` proved 5,876/5,876. Full `check --all --json` and `compare` showed only
these 60 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 783 files and 5,876 entries.

**Contributor engine, Wave 62** (2026-12-27, base `faf8a6b`). Across 8 TUs,
`check SRC --record` added 39 entries (+4,824 instruction bytes, +4,880 mapped).
`verify` proved 5,915/5,915. Full `check --all --json` and `compare` showed only
these 39 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 790 files and 5,915 entries.

**Contributor engine, Wave 63** (2026-12-27, base `98bcf16`). Across 8 TUs,
`check SRC --record` added 32 entries (+5,984 instruction bytes, +6,064 mapped).
`verify` proved 5,947/5,947. Full `check --all --json` and `compare` showed only
these 32 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 796 files and 5,947 entries.

**Contributor engine, Wave 64** (2026-12-27, base `2d5bde8`). Across 8 TUs,
`check SRC --record` added 23 entries (+4,488 instruction bytes, +4,560 mapped).
`verify` proved 5,970/5,970. Full `check --all --json` and `compare` showed only
these 23 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 800 files and 5,970 entries.

**Contributor engine, Wave 65** (2026-12-27, base `e3020f1`). Across 8 TUs,
`check SRC --record` added 39 entries (+5,108 instruction bytes, +5,184 mapped).
`verify` proved 6,009/6,009. Full `check --all --json` and `compare` showed only
these 39 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 805 files and 6,009 entries.

**Contributor engine, Wave 66** (2026-12-27, base `a2db8d8`). Across 8 TUs,
`check SRC --record` added 25 entries (+3,200 instruction bytes, +3,248 mapped).
`verify` proved 6,034/6,034. Full `check --all --json` and `compare` showed only
these 25 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 810 files and 6,034 entries.

**Contributor engine, Wave 67** (2026-12-27, base `2e1cfa9`). Across 6 TUs,
`check SRC --record` added 81 entries (+10,484 instruction bytes, +10,672 mapped).
`verify` proved 6,115/6,115. Full `check --all --json` and `compare` showed only
these 81 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 813 files and 6,115 entries.

**Contributor engine, Wave 68** (2026-12-27, base `6dfc3ef`). Across 7 TUs,
`check SRC --record` added 20 entries (+1,268 instruction bytes, +1,320 mapped).
`verify` proved 6,135/6,135. Full `check --all --json` and `compare` showed only
these 20 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 819 files and 6,135 entries.

**Contributor engine, Wave 69** (2026-12-27, base `294368c`). Across 5 TUs,
`check SRC --record` added 11 entries (+1,712 instruction bytes, +1,752 mapped).
`verify` proved 6,146/6,146. Full `check --all --json` and `compare` showed only
these 11 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 822 files and 6,146 entries.

**Contributor engine, Wave 70** (2026-12-27, base `3d8bd81`). Across 5 TUs,
`check SRC --record` added 26 entries (+4,212 instruction bytes, +4,272 mapped).
`verify` proved 6,172/6,172. Full `check --all --json` and `compare` showed only
these 26 gains. No regressions or link warnings. WSL pytest passed 739 tests
with zero skips. `ci_checks.py` checked 825 files and 6,172 entries.

**Contributor engine, Wave 71** (2026-12-27, base `2662cc0`). The 7 draws added
25,568 mapped bytes (25,540 emitted) through `check SRC --record`.
`verify` proved 6,179/6,179. Comparing the two full JSON reports showed only
7 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 826 files and 6,179 entries.

**Contributor engine, Wave 72** (2026-12-27, base `88af876`). The 7 draws added
24,864 mapped bytes (24,836 emitted) through `check SRC --record`.
`verify` proved 6,186/6,186. Comparing the two full JSON reports showed only
7 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 826 files and 6,186 entries.

**Contributor engine, Wave 73** (2026-12-27, base `cc2f272`). The 7 draws added
24,864 mapped bytes (24,840 emitted) through `check SRC --record`.
`verify` proved 6,193/6,193. Comparing the two full JSON reports showed only
7 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 826 files and 6,193 entries.

**Contributor engine, Wave 74** (2026-12-27, base `bfe3abb`). The 7 draws added
25,440 mapped bytes (25,412 emitted) through `check SRC --record`.
`verify` proved 6,200/6,200. Comparing the two full JSON reports showed only
7 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 827 files and 6,200 entries.

**Contributor engine, Wave 75** (2026-12-27, base `6775b05`). The 6 draws added
33,120 mapped bytes (33,120 emitted) through `check SRC --record`.
`verify` proved 6,206/6,206. Comparing the two full JSON reports showed only
6 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 830 files and 6,206 entries.

**Contributor engine, Wave 76** (2026-12-27, base `5aaf0e2`). Six draws and two Fire B functions added
34,600 mapped bytes (34,596 emitted) through `check SRC --record`.
`verify` proved 6,214/6,214. Comparing the two full JSON reports showed only
8 new EXACT results without flagged asm. Link diagnostics were empty.
WSL pytest passed 739 tests with no skips. `ci_checks.py` checked 830 files and 6,214 entries.

**Contributor engine, Wave 77** (2026-12-27, base `5600f18`). The 20 ledger additions account for
17,616 mapped bytes (17,584 emitted) through `check SRC --record`. `verify` proved 6,234/6,234.
The full JSON comparison found 20 gains without flagged asm and no regressions.
Link diagnostics were empty. WSL pytest passed 739 tests with no skips.
`ci_checks.py` checked 830 files and 6,234 entries.

**Contributor engine, Wave 78** (2026-12-27, base `c1a7d54`). The 21 ledger additions account for
13,512 mapped bytes (13,464 emitted) through `check SRC --record`. `verify` proved 6,255/6,255.
The full JSON comparison found 21 gains without flagged asm and no regressions.
Link diagnostics were empty. WSL pytest passed 739 tests with no skips.
`ci_checks.py` checked 830 files and 6,255 entries.

**Stage 10B, Bucket B, batch 1** (over `37ffecd`). Nine internal gaps
were empty functions in retail, each a return and a NOP. The new definitions
in `ht_mist`, `okafl00`, `okajp00`, `okawk00`, `okgbs10`, `okgbs16`,
`okzjg00`, `okzwk00` and `okzwk01` add 72 bytes. The demo supports
`Okdebb(OBJWORK *, ZM_WORK *)`. The parameters of `func_001C36F0` and
the linkage of `func_001C7740` are inferred from related code.
The label `CParticleSmokeB::Initialize?` at 0x24D328 in `ab_container`
has no confirmed counterpart. The caller also calls 0x2C5B68 separately.
`check --record` and `verify` proved 6,264 entries (72.53%), covering
1,600,160 bytes (70.02%). All 442 TUs compiled with 6,294 EXACT, 30 of
those flagged, 143 DIFFER and five ERROR. The full comparison found
nine additions, no regressions and no link conflicts. The historical
table below runs through Contributor Wave 78.

**Stage 10B, Bucket B, batch 2** (over `36b7ea5`). Twelve new functions
in eight files cover 472 mapped bytes (456 emitted). Six empty handlers
in `ht_item`, `okzfx00` and `okzwk06` account for 48 bytes. Six previous
near misses now match. The laser clamp assigns a temporary on both arms.
The blink calculation narrows the selected halfword before doubling it.
The neighbour route returns the valid signed byte first. A reference to
the movie request preserves the two reads and the post-increment, with
the argument types inferred from its fields. The two frame helpers use
the 32-bit draw page and an unsigned long, as in `ab_camera_effect`.
The vertex operation at 0x22CBF8 requires VF28/VF29 transfers for which
the current SDK helpers have no equivalent. `SetSmokeE` still differs
at the same three loads. Verification passed for 6,276 entries (72.66%)
and 1,600,632 bytes (70.04%). All 442 TUs compiled. Of 6,306 EXACT, 30
remain flagged. There were 143 DIFFER, five ERROR, no link conflicts
and no regressions.

**Stage 10B, Bucket B, batch 3** (over `f9bc22e`). Fourteen new entries
in eight TUs add 2,888 mapped bytes (2,856 emitted). All 6,290 entries
verified, with 6,320 EXACT including the same 30 flagged functions,
143 DIFFER and five ERROR. All 442 TUs compiled.

- The Shizuku cursor and `ParticleStorage` reproduce both pool operations
  in Gate, Hahen, Shougrd and Sparc. The latter has a four-point tail
  at stride 0x90. The constructor loop at 0x2CA968 and the demo's
  `CMimizu<4>` support an empty point constructor.
- The two jump states have the same start-up locals in the port as the
  rider state. The 16 bytes below their saves are consistent with that
  sibling's position vector at sp+0 in the demo (0x1A8FF8). The boss
  set-up at 0x14F6D0 shares the route initialisation with SuperJumpInit,
  which has a local position vector in the demo (0x150E88). The former
  passes work+0x850 instead. The unused vector types are inferences.
  Reordering the 147 definitions gives a single base at 0x14BE20.
- A signed index and a local DMA count recover the item rings at
  0x27EE08. Both flare calls now use the scale and two integer colours
  in the order supported by the other callers. The two fixed models
  use the creation result to test allocation, with the type as a
  template parameter. Hahen and the fixed models now follow retail order.

**Stage 10B, Bucket B, batch 4** (over `1f5af81`). Six entries in five
TUs cover 3,664 mapped bytes (3,660 emitted). The two switch arms in
`engsys` preserve a random draw. Only the first UNPACK read in
`kitfirevu` needs a volatile qualifier. Smoke passes the point by value
and indexes the vector by reference. The plate uses four vertices and
local macros for the UV and texture setup.

Flame uses two direct screen corners at sp+0x40 and sp+0x50. The draw
at 0x2F1880 uses these slots, a projection matrix at sp+0 and the same
callee at 0x2F1B98. This sibling supports the inferred unused matrix
at 0x2EC100. The loop at 0x2EC118 constructs two points.

The final span of `ab_hamon_b` includes two jumps outside the recovered
initialiser. The stage table in `sinit` needs a nineteenth pointer.
Verification passed for 6,296 entries (72.90%) and 1,607,184 bytes
(70.33%). All 442 TUs compiled with 6,326 EXACT including 30 flagged,
143 DIFFER, five ERROR, no regressions and no link conflicts.

**Stage 10B, Bucket B, batch 5** (over `be06e8c`). Three functions
cover 4,304 mapped bytes (4,300 emitted). For the tone effect the
pointer at +0x0C targets the DMA tag and +0x10 holds the GIF tag
address. The accesses at 0x2F8F74..0x2F8FA4 support the local packet view.

The movie renderer uses the image transfer in `tk_2e4bc0` and the
packet terminator in `taka_spr`. The decoder occupies the original 0x48
bytes with width and height at movie offsets 0x10 and 0x14. The route
manager branches to the epilogue at 0x1B3F74 without setting a result
for state 30. The tail jump at 0x1908AC belongs to the void GameFlow,
and the call at 0x1B4854 discards the result. Returning 0 or 30 explicitly
changed 45 words.

The water spray helper at 0x2FCFB8 matches 1,088 bytes. Its second qword
copy lacks independent line evidence, so the TU stays out of the ledger.
The best `abKazdSet` candidate then had six differences and no asm flag.
Stage 18B resolved them by reusing the basis buffer for the trail colours.

All 6,299 entries verified (72.93%) with 1,611,488 mapped bytes (70.51%).
All 442 TUs compiled with 6,329 EXACT, including 30 flagged, 143 DIFFER
and five ERROR. There were no regressions or link conflicts.

**Stage 10B, Bucket B, batch 6** (over `9000e73`). Seven new functions
  in five TUs passed the checker without flagged asm. All 41 functions
  in these TUs share their respective text bases. The seven additions
  account for 17,184 mapped bytes.
  - KloSlideBehind (0x001AB570) uses the matrix and vector layout from
    the demo counterpart at 0x001908A8. KloSlideSide and nkKloKsslwt
    supply the projection and square root idioms. The remake helped
    identify fields. The water effects and 60-frame timers follow retail.
  - In DrawTornado, pairs at 0x0021A79C and 0x0021AD8C locate XYZ at
    0x00648BF0. Pairs at 0x0021A70C and 0x0021AE68 locate UV at
    0x0064C040. The next rings are 0x90 bytes apart. Each block spans
    three strides of 0x1170 up to the next array or D_64F490. Only
    two layers are drawn. The 94-vector and two-colour capacities are
    inferred from offsets in the 0x3C70 frame. The stores at 0x0021AA70
    and 0x0021AA78 recur at 0x0021B328 and 0x0021B330 in AlphaClear.
    They identify the shared packet index and pointer at gp-0x2354 and
    gp-0x2350. All four map entries use address labels.
  - SonicWork now has the same type at allocation and rendering. The
    packet wrapper keeps both matrices live until DMA synchronisation.
    The flare uses the depth captured before projection. Its loads at
    0x0026CE9C and 0x0026CEA8 can read unset UVs when texturing is off.
    The Bezier emitter takes a value and a colour reference. Retail
    writes four colour bytes and copies eight at 0x002E5B40..5BB4 and
    0x002E5C90..5D04, leaving Q unspecified.
  - The other five rows in this batch remain incomplete. Rechecking
    tk_startplate with tk_tone's packet layout closed both local gaps
    but left Draw__5CWave undefined in the whole-project check. Only
    0x002F77B8 still needs that definition at Stage 16B.

| Measure | Baseline | Phase 0 | Phase 1 | Phase 2 | Phase 2C | Audit | Closing | Phase 2B | Audit 2B | Step 3 | Wave 4 | Wave 5 | Wave 6 | Wave 7 | Wave 8 | Wave 9 | Wave 10 | Wave 11 | Wave 12 | Wave 13 | Wave 14 | Wave 15 | Wave 16 | Wave 17 | Wave 18 | Wave 19 | Wave 20 | Wave 21 | Wave 22 | Wave 23 | Wave 24 | Wave 25 | Wave 26 | Wave 27 | Wave 28 | Wave 29 | Wave 30 | Wave 31 | Wave 32 | Wave 33 | Wave 34 | Wave 35 | Wave 36 | Wave 37 | Wave 38 | Wave 39 | Wave 40 | Wave 41 | Wave 42 | Wave 43 | Wave 44 | Wave 45 | Wave 46 | Wave 47 | Wave 48 | Wave 49 | Wave 50 | Wave 51 | Wave 52 | Wave 53 | Wave 54 | Wave 55 | Wave 56 | Wave 57 | Wave 58 | Wave 59 | Wave 60 | Wave 61 | Wave 62 | Wave 63 | Wave 64 | Wave 65 | Wave 66 | Wave 67 | Wave 68 | Wave 69 | Wave 70 | Wave 71 | Wave 72 | Wave 73 | Wave 74 | Wave 75 | Wave 76 | Wave 77 | Wave 78 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| TUs that compile with `tools/kl2.py` (`src/**/*.c`, `*.cc`) | 49 of 188 | 49 of 188 | 177 of 188 | 185 of 188 | 188 of 188 | 188 of 188 | 188 of 188 | 188 of 188 | 188 of 188 | 189 of 189 | 191 of 191 | 195 of 195 | 200 of 200 | 206 of 206 | 210 of 210 | 213 of 213 | 230 of 230 | 251 of 251 | 254 of 254 | 271 of 271 | 279 of 279 | 295 of 295 | 301 of 301 | 306 of 306 | 323 of 323 | 329 of 329 | 336 of 336 | 338 of 338 | 339 of 339 | 340 of 340 | 341 of 341 | 341 of 341 | 342 of 342 | 344 of 344 | 344 of 344 | 345 of 345 | 345 of 345 | 349 of 349 | 351 of 351 | 356 of 356 | 362 of 362 | 362 of 362 | 362 of 362 | 362 of 362 | 363 of 363 | 364 of 364 | 364 of 364 | 364 of 364 | 365 of 365 | 365 of 365 | 366 of 366 | 366 of 366 | 367 of 367 | 367 of 367 | 367 of 367 | 367 of 367 | 367 of 367 | 367 of 367 | 368 of 368 | 368 of 368 | 371 of 371 | 372 of 372 | 376 of 376 | 379 of 379 | 384 of 384 | 390 of 390 | 394 of 394 | 397 of 397 | 404 of 404 | 410 of 410 | 414 of 414 | 419 of 419 | 424 of 424 | 427 of 427 | 433 of 433 | 436 of 436 | 439 of 439 | 439 of 439 | 439 of 439 | 439 of 439 | 440 of 440 | 442 of 442 | 442 of 442 | 442 of 442 | 442 of 442 |
| Functions compared in those TUs | 230 | 230 | 1,854 | 2,036 | 2,055 | 2,055 | 2,055 | 2,055 | 2,055 | 2,057 | 2,159 | 2,309 | 2,512 | 2,825 | 3,156 | 3,541 | 3,888 | 4,046 | 4,100 | 4,182 | 4,228 | 4,247 | 4,304 | 4,348 | 4,534 | 4,596 | 4,711 | 4,727 | 4,817 | 4,867 | 4,890 | 4,890 | 4,893 | 4,983 | 5,016 | 5,017 | 5,129 | 5,159 | 5,200 | 5,284 | 5,368 | 5,372 | 5,385 | 5,398 | 5,412 | 5,432 | 5,451 | 5,462 | 5,470 | 5,479 | 5,498 | 5,528 | 5,547 | 5,574 | 5,597 | 5,597 | 5,618 | 5,635 | 5,659 | 5,670 | 5,720 | 5,779 | 5,818 | 5,837 | 5,858 | 5,923 | 6,002 | 6,062 | 6,101 | 6,133 | 6,156 | 6,195 | 6,220 | 6,301 | 6,321 | 6,332 | 6,357 | 6,364 | 6,371 | 6,378 | 6,385 | 6,391 | 6,399 | 6,412 | 6,433 |
| EXACT (of which only through inline asm, not counted) | 184 (8) | 185 (8) | 1,370 (47) | 1,625 (52) | 1,693 (52) | 1,693 (52) | 1,686 (51) | 1,805 (66) | 1,807 (66) | 1,824 (66) | 1,928 (66) | 2,080 (66) | 2,284 (66) | 2,597 (66) | 2,928 (66) | 3,316 (66) | 3,663 (66) | 3,821 (66) | 3,879 (66) | 3,964 (66) | 4,010 (66) | 4,029 (66) | 4,086 (66) | 4,131 (66) | 4,318 (66) | 4,380 (66) | 4,496 (66) | 4,512 (66) | 4,603 (66) | 4,653 (66) | 4,676 (66) | 4,683 (66) | 4,690 (66) | 4,780 (66) | 4,813 (66) | 4,824 (66) | 4,936 (66) | 4,966 (66) | 5,007 (66) | 5,091 (66) | 5,176 (66) | 5,182 (50) | 5,199 (45) | 5,213 (45) | 5,227 (44) | 5,247 (41) | 5,266 (41) | 5,277 (41) | 5,285 (41) | 5,294 (41) | 5,313 (41) | 5,343 (41) | 5,362 (41) | 5,389 (41) | 5,412 (41) | 5,424 (41) | 5,459 (41) | 5,481 (41) | 5,505 (41) | 5,520 (36) | 5,570 (36) | 5,629 (36) | 5,668 (36) | 5,687 (36) | 5,708 (36) | 5,773 (36) | 5,852 (36) | 5,912 (36) | 5,951 (36) | 5,983 (36) | 6,006 (36) | 6,045 (36) | 6,070 (36) | 6,151 (36) | 6,171 (36) | 6,182 (36) | 6,208 (36) | 6,215 (36) | 6,222 (36) | 6,229 (36) | 6,236 (36) | 6,242 (36) | 6,250 (36) | 6,264 (30) | 6,285 (30) |
| DIFFER / ERROR | 27 / 19 | 26 / 19 | 300 / 184 | 375 / 36 | 355 / 7 | 355 / 7 | 355 / 14 | 236 / 14 | 235 / 13 | 220 / 13 | 218 / 13 | 216 / 13 | 215 / 13 | 215 / 13 | 215 / 13 | 212 / 13 | 212 / 13 | 212 / 13 | 208 / 13 | 205 / 13 | 205 / 13 | 205 / 13 | 205 / 13 | 204 / 13 | 203 / 13 | 203 / 13 | 202 / 13 | 202 / 13 | 201 / 13 | 201 / 13 | 201 / 13 | 198 / 9 | 194 / 9 | 194 / 9 | 194 / 9 | 184 / 9 | 184 / 9 | 184 / 9 | 184 / 9 | 184 / 9 | 183 / 9 | 181 / 9 | 177 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 176 / 9 | 164 / 9 | 151 / 8 | 148 / 6 | 148 / 6 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 145 / 5 | 144 / 5 | 144 / 5 | 144 / 5 | 144 / 5 | 144 / 5 | 144 / 5 | 144 / 5 | 143 / 5 | 143 / 5 |
| Ledger `tools/matched.tsv`, re-proved by `verify` | none upstream (176 provable) | 177 of 177, in 30 TUs (28 C, 2 C++) | 1,322 of 1,322, in 143 TUs (140 C, 3 C++) | 1,576 of 1,576, in 155 TUs (152 C, 3 C++) | 1,641 of 1,641, in 159 TUs (155 C, 4 C++) | same | 1,635 of 1,635, in 159 TUs (155 C, 4 C++) | 1,739 of 1,739, in 161 TUs (156 C, 5 C++) | 1,741 of 1,741, in 162 TUs (156 C, 6 C++) | 1,758 of 1,758, in 163 TUs (157 C, 6 C++) | 1,862 of 1,862, in 165 TUs (159 C, 6 C++) | 2,014 of 2,014, in 169 TUs (163 C, 6 C++) | 2,218 of 2,218, in 174 TUs (168 C, 6 C++) | 2,531 of 2,531, in 180 TUs (174 C, 6 C++) | 2,862 of 2,862, in 186 TUs (180 C, 6 C++) | 3,250 of 3,250, in 190 TUs (184 C, 6 C++) | 3,597 of 3,597, in 208 TUs (202 C, 6 C++) | 3,755 of 3,755, in 229 TUs (223 C, 6 C++) | 3,813 of 3,813, in 232 TUs (226 C, 6 C++) | 3,898 of 3,898, in 251 TUs (238 C, 13 C++) | 3,944 of 3,944, in 259 TUs (238 C, 21 C++) | 3,963 of 3,963, in 276 TUs (238 C, 38 C++) | 4,020 of 4,020, in 282 TUs (238 C, 44 C++) | 4,065 of 4,065, in 288 TUs (238 C, 50 C++) | 4,252 of 4,252, in 305 TUs (238 C, 67 C++) | 4,314 of 4,314, in 311 TUs (238 C, 73 C++) | 4,430 of 4,430, in 318 TUs (238 C, 80 C++) | 4,446 of 4,446, in 320 TUs (239 C, 81 C++) | 4,537 of 4,537, in 321 TUs (239 C, 82 C++) | 4,587 of 4,587, in 322 TUs (239 C, 83 C++) | 4,610 of 4,610, in 323 TUs (239 C, 84 C++) | 4,617 of 4,617, in 324 TUs (240 C, 84 C++) | 4,624 of 4,624, in 325 TUs (240 C, 85 C++) | 4,714 of 4,714, in 327 TUs (242 C, 85 C++) | 4,747 of 4,747, in 327 TUs (242 C, 85 C++) | 4,758 of 4,758, in 329 TUs (244 C, 85 C++) | 4,870 of 4,870, in 329 TUs (244 C, 85 C++) | 4,900 of 4,900, in 333 TUs (248 C, 85 C++) | 4,941 of 4,941, in 335 TUs (250 C, 85 C++) | 5,025 of 5,025, in 340 TUs (252 C, 88 C++) | 5,110 of 5,110, in 346 TUs (252 C, 94 C++) | 5,132 of 5,132, in 346 TUs (252 C, 94 C++) | 5,154 of 5,154, in 346 TUs (252 C, 94 C++) | 5,168 of 5,168, in 347 TUs (252 C, 95 C++) | 5,183 of 5,183, in 348 TUs (252 C, 96 C++) | 5,206 of 5,206, in 349 TUs (252 C, 97 C++) | 5,225 of 5,225, in 349 TUs (252 C, 97 C++) | 5,236 of 5,236, in 349 TUs (252 C, 97 C++) | 5,244 of 5,244, in 350 TUs (252 C, 98 C++) | 5,253 of 5,253, in 350 TUs (252 C, 98 C++) | 5,272 of 5,272, in 351 TUs (252 C, 99 C++) | 5,302 of 5,302, in 351 TUs (252 C, 99 C++) | 5,321 of 5,321, in 352 TUs (252 C, 100 C++) | 5,348 of 5,348, in 352 TUs (252 C, 100 C++) | 5,371 of 5,371, in 352 TUs (252 C, 100 C++) | 5,383 of 5,383, in 353 TUs (253 C, 100 C++) | 5,418 of 5,418, in 353 TUs (253 C, 100 C++) | 5,440 of 5,440, in 353 TUs (253 C, 100 C++) | 5,464 of 5,464, in 354 TUs (253 C, 101 C++) | 5,484 of 5,484, in 355 TUs (254 C, 101 C++) | 5,534 of 5,534, in 358 TUs (255 C, 103 C++) | 5,593 of 5,593, in 361 TUs (258 C, 103 C++) | 5,632 of 5,632, in 365 TUs (262 C, 103 C++) | 5,651 of 5,651, in 368 TUs (265 C, 103 C++) | 5,672 of 5,672, in 373 TUs (270 C, 103 C++) | 5,737 of 5,737, in 379 TUs (276 C, 103 C++) | 5,816 of 5,816, in 383 TUs (280 C, 103 C++) | 5,876 of 5,876, in 386 TUs (283 C, 103 C++) | 5,915 of 5,915, in 393 TUs (289 C, 104 C++) | 5,947 of 5,947, in 399 TUs (294 C, 105 C++) | 5,970 of 5,970, in 403 TUs (296 C, 107 C++) | 6,009 of 6,009, in 409 TUs (297 C, 112 C++) | 6,034 of 6,034, in 414 TUs (300 C, 114 C++) | 6,115 of 6,115, in 417 TUs (303 C, 114 C++) | 6,135 of 6,135, in 423 TUs (308 C, 115 C++) | 6,146 of 6,146, in 426 TUs (311 C, 115 C++) | 6,172 of 6,172, in 429 TUs (313 C, 116 C++) | 6,179 of 6,179, in 429 TUs (313 C, 116 C++) | 6,186 of 6,186, in 429 TUs (313 C, 116 C++) | 6,193 of 6,193, in 429 TUs (313 C, 116 C++) | 6,200 of 6,200, in 430 TUs (313 C, 117 C++) | 6,206 of 6,206, in 432 TUs (313 C, 119 C++) | 6,214 of 6,214, in 432 TUs (313 C, 119 C++) | 6,234 of 6,234, in 433 TUs (314 C, 119 C++) | 6,255 of 6,255, in 433 TUs (314 C, 119 C++) |
| Progress, functions (of 7,962; 8,037 after the audit, 8,285 from the closing, 8,290 from Audit 2B through Wave 6, 8,294 in Waves 7 and 8, 8,299 in Wave 9, 8,303 in Wave 10, 8,304 in Wave 11, 8,305 in Wave 12, 8,308 in Waves 13 to 16, 8,309 in Wave 17, 8,422 in Wave 18, 8,438 in Wave 19, 8,481 in Wave 20, 8,482 in Waves 21 and 22, 8,483 in Wave 23, 8,484 in Waves 24 to 26, 8,501 in Waves 27 to 29, 8,511 in Wave 30, 8,512 in Waves 31 and 32, 8,520 in Wave 33, 8,535 in Waves 34 to 40, 8,536 in Waves 41 and 42, 8,537 in Wave 43, 8,539 in Wave 44, 8,541 in Wave 45, 8,543 in Wave 46, 8,548 in Wave 47, 8,552 in Waves 48 and 49, 8,553 in Wave 50, 8,557 in Wave 51, 8,558 in Wave 52, 8,560 in Wave 53, 8,568 in Wave 54, 8,571 in Wave 55, 8,578 in Wave 57, 8,580 in Wave 59, 8,586 in Wave 60, 8,588 in Wave 62, 8,592 in Wave 63, 8,597 in Wave 64, 8,605 in Wave 65, 8,610 in Wave 66, 8,614 in Wave 68, 8,616 in Waves 69 and 70, 8,620 in Waves 71 to 74, 8,637 now; `func_XXXXXXXX`: 2,145 until Phase 1, 2,288 in Phase 2, 2,055 in Phase 2C, 2,131 after the audit, 2,407 at the closing, 2,405 in Phase 2B, 2,336 in Wave 4, 2,337 in Wave 5, 2,338 in Wave 7, 2,336 in Wave 8, 2,337 in Wave 9, 2,340 in Wave 10, 2,342 in Waves 11 and 12, 2,336 in Wave 13, 2,333 in Waves 14 and 15, 2,291 in Wave 17, 2,404 in Wave 18, 2,416 in Wave 19, 2,436 in Wave 20, 2,435 in Waves 21 and 22, 2,436 in Wave 23, 2,437 in Waves 24 to 26, 2,454 in Wave 27, 2,450 in Waves 28 and 29, 2,458 in Wave 30, 2,459 in Waves 31 and 32, 2,467 in Wave 33, 2,482 in Waves 34 to 39, 2,479 in Wave 40, 2,485 in Waves 41 and 42, 2,486 in Wave 43, 2,488 in Wave 44, 2,490 in Wave 45, 2,492 in Wave 46, 2,497 in Wave 47, 2,501 in Waves 48 and 49, 2,502 in Wave 50, 2,506 in Wave 51, 2,507 in Wave 52, 2,508 in Wave 53, 2,518 in Wave 54, 2,522 in Wave 55, 2,529 in Wave 56, 2,531 in Wave 57, 2,533 in Wave 58, 2,534 in Wave 59, 2,540 in Wave 60, 2,543 in Wave 62, 2,551 in Wave 63, 2,557 in Wave 64, 2,567 in Wave 65, 2,572 in Wave 66, 2,576 in Wave 68, 2,580 in Waves 69 and 70, 2,584 in Waves 71 to 74, 2,601 in Waves 75 and 76, 2,602 now) | 176 (2.21%) | 177 (2.22%) | 1,322 (16.60%) | 1,576 (19.79%) | 1,641 (20.61%) | 1,641 (20.42%) | 1,635 (19.73%) | 1,739 (20.99%) | 1,741 (21.00%) | 1,758 (21.21%) | 1,862 (22.46%) | 2,014 (24.29%) | 2,218 (26.76%) | 2,531 (30.52%) | 2,862 (34.51%) | 3,250 (39.16%) | 3,597 (43.32%) | 3,755 (45.22%) | 3,813 (45.91%) | 3,898 (46.92%) | 3,944 (47.47%) | 3,963 (47.70%) | 4,020 (48.39%) | 4,065 (48.92%) | 4,252 (50.49%) | 4,314 (51.13%) | 4,430 (52.23%) | 4,446 (52.42%) | 4,537 (53.49%) | 4,587 (54.07%) | 4,610 (54.34%) | 4,617 (54.42%) | 4,624 (54.50%) | 4,714 (55.45%) | 4,747 (55.84%) | 4,758 (55.97%) | 4,870 (57.22%) | 4,900 (57.57%) | 4,941 (58.05%) | 5,025 (58.98%) | 5,110 (59.87%) | 5,132 (60.13%) | 5,154 (60.39%) | 5,168 (60.55%) | 5,183 (60.73%) | 5,206 (61.00%) | 5,225 (61.22%) | 5,236 (61.34%) | 5,244 (61.43%) | 5,253 (61.53%) | 5,272 (61.74%) | 5,302 (62.08%) | 5,321 (62.28%) | 5,348 (62.56%) | 5,371 (62.80%) | 5,383 (62.94%) | 5,418 (63.35%) | 5,440 (63.57%) | 5,464 (63.85%) | 5,484 (64.07%) | 5,534 (64.59%) | 5,593 (65.25%) | 5,632 (65.66%) | 5,651 (65.88%) | 5,672 (66.11%) | 5,737 (66.86%) | 5,816 (67.74%) | 5,876 (68.42%) | 5,915 (68.88%) | 5,947 (69.22%) | 5,970 (69.44%) | 6,009 (69.83%) | 6,034 (70.08%) | 6,115 (70.99%) | 6,135 (71.22%) | 6,146 (71.33%) | 6,172 (71.63%) | 6,179 (71.68%) | 6,186 (71.76%) | 6,193 (71.84%) | 6,200 (71.93%) | 6,206 (71.85%) | 6,214 (71.95%) | 6,234 (72.18%) | 6,255 (72.42%) |
| Progress, bytes (of 2,285,324; 8 more precede the first mapped function) | 30,024 (1.31%) | 30,440 (1.33%) | 203,208 (8.89%) | 262,440 (11.48%) | 284,176 (12.43%) | 284,176 (12.43%) | 276,000 (12.08%) | 330,648 (14.47%) | 330,752 (14.47%) | 335,472 (14.68%) | 352,304 (15.42%) | 393,808 (17.23%) | 453,584 (19.85%) | 524,544 (22.95%) | 602,000 (26.34%) | 704,168 (30.81%) | 807,384 (35.33%) | 865,696 (37.88%) | 895,424 (39.18%) | 921,496 (40.32%) | 926,912 (40.56%) | 941,288 (41.19%) | 951,512 (41.64%) | 955,600 (41.81%) | 984,608 (43.08%) | 994,536 (43.52%) | 1,024,288 (44.82%) | 1,027,512 (44.96%) | 1,035,904 (45.33%) | 1,041,728 (45.58%) | 1,043,424 (45.66%) | 1,055,032 (46.17%) | 1,067,272 (46.70%) | 1,079,936 (47.26%) | 1,087,032 (47.57%) | 1,098,152 (48.05%) | 1,107,048 (48.44%) | 1,119,480 (48.99%) | 1,131,656 (49.52%) | 1,146,312 (50.16%) | 1,153,600 (50.48%) | 1,173,576 (51.35%) | 1,191,136 (52.12%) | 1,193,632 (52.23%) | 1,197,176 (52.39%) | 1,202,912 (52.64%) | 1,207,592 (52.84%) | 1,209,136 (52.91%) | 1,211,200 (53.00%) | 1,213,936 (53.12%) | 1,220,016 (53.38%) | 1,224,264 (53.57%) | 1,229,648 (53.81%) | 1,236,960 (54.13%) | 1,239,256 (54.23%) | 1,249,016 (54.65%) | 1,263,128 (55.27%) | 1,268,536 (55.51%) | 1,272,360 (55.68%) | 1,277,856 (55.92%) | 1,286,864 (56.31%) | 1,298,600 (56.82%) | 1,309,288 (57.29%) | 1,315,416 (57.56%) | 1,322,336 (57.86%) | 1,334,880 (58.41%) | 1,347,488 (58.96%) | 1,358,552 (59.45%) | 1,363,432 (59.66%) | 1,369,496 (59.93%) | 1,374,056 (60.13%) | 1,379,240 (60.35%) | 1,382,488 (60.49%) | 1,393,160 (60.96%) | 1,394,480 (61.02%) | 1,396,232 (61.10%) | 1,400,504 (61.28%) | 1,426,072 (62.40%) | 1,450,936 (63.49%) | 1,475,800 (64.58%) | 1,501,240 (65.69%) | 1,534,360 (67.14%) | 1,568,960 (68.65%) | 1,586,576 (69.42%) | 1,600,088 (70.02%) |
| Whole-executable build | upstream's CMake stops while configuring: `cmake/ps2_ee.cmake:6`, "SCESDK needs to be defined." (exit 1). It needs the proprietary SDK (see Blockers) | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same | same |

Phase 2B against the closing, per function (`tools/kl2.py compare` on `check --all --json` at `94207fa`,
kept in `local/baseline/`, and on the final tree): 139 results changed, none for the worse: no EXACT
function was lost and no DIFFER function differs in more words. EXACT without inline asm went from
1,635 to 1,739 (+104) at 1,739 addresses, equal to the ledger. Inline-asm EXACT went from 51 to 66 (15
new) and stays uncounted; in the 34 TUs recorded, `--record` refused 24 inline-asm EXACT functions, 14 of
them already EXACT before Phase 2B. Between batches, two correct declarations made a
function worse until the next one: `nkSetReStartParam` (4 to 16 words with only `OkReStartKloYposition`
declared; its 4 words had been an alignment coincidence, EXACT once all of `init.h`'s getters were), and
`InterPolateMatrix`, which lost EXACT when `motip.h` declared `AxisInterPolate`; that declaration was
reverted, as the source records that the original file called it undeclared. The denominators lost 2
`func_XXXXXXXX` to names (3 named, 1 unnamed); no boundary moved. The link report is empty.

The audit of Phase 2B against Phase 2B, per function (`compare` on `check --all --json` at `d3277b3` and
on the final tree; both reports and the audit's scripts are kept in the ignored `local/audit2b/`): 6
results changed, none for the worse. `func_00103508` became `hrStageDecode` (EXACT, same address and
size), `hMovInit` went from ERROR to EXACT once `h_movie.cc` called its global `mV` as the map does, and
`hSndFadeInAll` from 12 words (size) to EXACT once the map had the starts at 0x0016CFB0 and 0x0016CFD0
(their evidence is below, not this result). `func_002DA2B0` became `hMovRunTest`, still a placeholder
(DIFFER, 52 words). Against `94207fa`, 145 results changed and none got worse. The ledger changed in
three lines, all through `check --record`: the renamed `hrStageDecode` (its line replaced in place) and
the new `hSndFadeInAll` and `hMovInit`. The function denominator grew by the 5 starts (8,285 to 8,290);
the byte denominator did not change, as a new start only splits a span. The link report is empty.

The closing against the audit, per function (`tools/kl2.py compare` on `check --all --json` at `de90378`
and `435cbc3`): 11 results changed. Six ledger functions went from EXACT to ERROR under the placement rule
(`hrMapFileRead`, `hrPtMain`, `nkGsDrawFF`, `nkGsInitFF`, `nkDrawHitModel`, `nkSetMatrix`) and left the
ledger; `SfxDrawOutLine`, EXACT only through inline asm and never counted, is ERROR too; and two `cpad.cc`
functions changed only their mangled names. EXACT without inline asm is 1,635 at 1,635 addresses, equal
to the ledger; the link report is empty before and after. The function denominator grew by the 248 starts;
the byte denominator did not change, and the matched bytes fell by the six entries' spans.

The audit against Phase 2C, per function (`check --all --json` at `55017db` and at the audit's last
commit, compared by script): no function changed status, address or differing words. EXACT without
inline asm is 1,641 at 1,641 addresses, equal to the ledger, and no ledger entry was a false positive.
The function denominator grew by the 75 starts added to the map; the matched bytes did not change, as no
added start falls inside a ledger function's span.

Phase 2C against Phase 2, per function (`check --all --json` after each batch and at both ends, compared
by script, matching functions by file and address, or by file and name where Phase 2 had no address): no
function got worse, and 54 improved: 26 from ERROR to EXACT, 25 from DIFFER to EXACT and 3 from ERROR to
DIFFER. `func_00104508` (DIFFER) and `hMov_002da2b0` (ERROR) among them are now `hrAreaInit` (EXACT) and
`func_002DA2B0` (DIFFER); the second pair was matched by hand, as its name changed and Phase 2 gave it no
address. The TUs that compile now add 18 EXACT and 2 DIFFER (`h_init.c` 4 EXACT, `cpad.cc` 14 EXACT and
2 DIFFER; `ab_util.cc` defines no function of its own), and the copy of `kitInitEffectBufAll` in
`kitoutlinefunc.c` is gone. EXACT without inline asm is 1,641 at 1,641 addresses, equal to the ledger.
The denominators did not change: no function boundary moved.

Phase 2 against Phase 1, per function (`check --all --json` on both trees, compared by script): no function
got worse, except that `DrawClipZone` went from DIFFER (2 words) to ERROR with 0 differing words (Findings,
"Phase 2, `pDma`"). EXACT without inline asm is 1,573; the ledger holds 1,576 because `kitInitEffectBufAll` is one
address in two TUs (below) and the two pairs of static `SampleInit` and `SampleMain` are recorded with
pins (`-f NAME=0xADDR`) while `check --all` reports them ERROR for their repeated names (Findings). The
denominators did not change: the map renames moved names, not boundaries.

Phase 1 against Phase 0, per function (`check --all --json` on both trees, compared by script): no function
got worse; `kitPacketKickPath3` went from DIFFER (42 words) to EXACT; the 128 TUs that compile now add
1,624 functions: 1,145 EXACT, 39 EXACT only through inline asm, 275 DIFFER, 165 ERROR. Two of those EXACT,
`kitInitAlphaPlane` and `nkGsInitFF`, came from the header audits' `SCE_GS_ZNOUSE` fix (Findings). EXACT
without inline asm is 1,323 but the ledger holds 1,322, because one address is EXACT in two TUs
(`kitInitEffectBufAll`, Findings).

The checker as first written in Phase 0 called 196 functions EXACT on the same code, and the ledger held
188 of them. The rules added after the first audit (Findings) showed 11 of those unproven; they were
removed from the ledger and appear in the lists below. The rules added after the second audit changed no
function's status (`check --all` before and after).

Phase 3A (2026-12-11, working tree over `4eb701f`) retains every function result in the Audit 2B column.
The separate assembly build reaches both A and B (Findings). The CMake row describes upstream only.
At that point tool tests totaled 123, all passed on WSL with no skips, including 16 in `test_rebuild.py`.

Tool tests through audit 2B: 107 (1 for `prs-align`'s demo attribution, audit 2B; 3 for `prs-align`, Phase 2B; 103 at the closing; 86 at Phase 2C; 5 for `demo-align`'s alignment, added after Phase 2; 3 for the layout
rule of Phase 2C; 14 from the audit; 3 from the closing). All pass on WSL after `setup`, none skipped (107
passed, 2026-12-05); on Windows (last run at the closing, with 103 tests), 92 pass and the 11 integration tests are skipped (run from a sandbox that denies
pytest's default temporary directory, it needs `--basetemp`). The 78th, added in
the final Phase 0 audit, checks that an executable with another SHA-1 is refused; that check guarded every
measurement but had no test.

## TUs that do not compile

None since Phase 2C (Findings, "Phase 2C, the last three TUs"). Before Phase 1, 139 TUs failed, nearly all
on missing SDK headers and names; `include/sdk/` now declares them (Findings). In Phase 1, 8 more failed
only in Windows working trees with CRLF line endings; `.gitattributes` fixed that in Phase 2 (Findings).

## Functions that compile but do not match

Historical triage from `check --all`. `w` is differing words. These are inherited, not attempted, except where
noted. Re-check with `tools/kl2.py check SRC -f NAME --diff`.

The lists below cover the 49 TUs that compiled before Phase 1. After Phase 2C, 362 functions
(355 DIFFER, 7 ERROR, 2026-12-04) still needed individual triage. By their first kind of note
(`check --all --json`, script count):

- DIFFER in no code word: 117, in 18 TUs, most in `src/hoshino/h_str.c` (29), `src/hoshino/h_cdvd.c`
  (15), `src/nakano/camera.c` (12), `src/nakano/raycrs.c` (10), `src/kazuya/bios.c` (9) and
  `src/harada/hr_pall.c` (8). Their notes say where they place a section: fix the file's data layout
  first (Near misses has the cases studied in Phases 2 and 2C).
- DIFFER in code words, size included: 238.
- ERROR, not a retail function: `main2` and `_GLOBAL_$I$main2` are upstream's test code in
  `src/abe/ab_enemywave_a.cc` (`CFVector yeet(...)`), with no retail counterpart; the demo's file of that
  name holds 5,048 bytes of other code, not decompiled yet. `CTexManager::Initialize` has no copy in
  retail: it is inlined into `abGimInit` (Near misses).
- ERROR, a static nothing confirms (the only reference to an all-zero place, and the map does not name it
  there): `hMovInit` (`mD`; the map calls 0x003FC0C8 `mV`), `func_00205E38` (`D_395CD8`; the map's
  `thing_00395cd8` is a placeholder too), `ReadFile` (`sim_fname.21`) and `DrawClipZone` (`TmpIVector.18`).
  For the last two, see Open decisions.

Phase 1 counted 128 ERROR functions for ambiguous names, 51 for missing names and 23 referencing `pDma`;
Phase 2 resolved all of the first and third groups and 29 of the second (Findings, "Phase 2"). Phase 2C
resolved the rest of the second group that names a retail item, and the repeated static names (Findings,
"Phase 2C"); the 3 left are the functions without a retail copy above.

- **Placeholders** (an empty body where retail has code): `abGimInit` 54w, `abJigenDraw` 2700w
  (`src/abe/ab_init.cc`, `ab_jigen_a.cc`).
- **Data layout differs** (fix the file's data first; the code itself may already match). Functions
  listed without a word count differ in no word: their notes say where they place the section.
  - `MainFunc` 1w: the source table has 2 of retail's 8 entries.
  - `ObjNFunc` 1w, `okvagnameN` 1w: the content of a referenced table or string differs.
- **Code differs**: `abStageInitA` 1w, `Ashi_HitSubUp` 67w; size differences in `Ashi_HitSub` and
  `TenjoHit` (`src/nakano/klohit0.c`). `kitPacketKickPath3` matched in Phase 1 (Findings).
- **Once ERROR for a callee the map gave several addresses, now resolved** (Phase 2 thunk renames):
  `ObjDelete`, `ObjModori`, `SetKazd` and `GetJetMatrix` are EXACT and in the ledger again;
  `TkGetLpMAtrix` 4w, `ObjIki` 531w and `axis2mat` 108w now show only their code differences, and so do
  the inline-asm functions `HeroKabeCheck2` 148w, `HeroKabeCheck3` 123w, `InvRotMatrixZYX` 26w,
  `InvRotMatrixYXZ` 26w and `InvRotMatrixZXY` 25w.
- **ERROR, because a name is not in the map**: none left that names a retail item (Phase 2C). For a new
  one, find the retail address (for example from a caller's `jal`, or a table that points at it) and add
  it to the map with that evidence. A pin (`-f NAME=0xADDR`) places only a function the checked TU
  defines, so it cannot clear the ERROR of a caller in another TU.
- **Flagged inline asm** (never counted):
  - DIFFER: `HeroKabeCheck`, `sbHeroKabeCheck`, `GetInterPolateAxis`, `__cos` 1w, and the five
    listed above;
  - EXACT but not counted: `_atan2`, `_sin`, `_cos`, `_sqrt` (`src/nakano/k_math.c`),
    `LinerInterPolateMatrixBuff`, `LinerInterPolateMatrix`, `InterPolateMatrixLightTmp2`, `__sin`
    (`src/take/motip.c`).

## Findings

- **Stage 17B**. Retail `asm`, `check SRC --diff` and the full JSON comparisons
  established the following.
  - The 80 bytes at 0x001BE2F8 equal the demo interval at 0x0019E9E8.
    The `lui` at 0x001BE320 starts the 10.0f constant for `oktest` and fills
    the return delay slot of `OkfGetDis`. Both maps now start `oktest` there.
  - In `func_002305B8`, keeping the centre alpha separate from the minimum
    preserves the index through all four cases. At 0x002327E0 and 0x00232804,
    `kitCalcInnerVal` reads both vectors before transferring `vf5.x` through
    `v0`. Reserving that register during the loads in `ee_inner_product_xyz`
    leaves both address operands available. The compiler emits the COP1 moves.
  - `OkLoad_tim` shuffles the palette in four runs of eight entries per
    iteration. The inclusive last bit gives the number of 128-bit transfers
    per row. Retail calls the two-argument allocator at 0x001D2870.
  - The `abAreaInit` calls at 0x00278CCC, 0x00278D30 and 0x00278DD0 identify the gate,
    Exp00 and Item initialisers. The gate resets 64 slots. Exp00 and Smoke B
    differ only in the model store at +0x7C across 214 words. Both initialise
    textures 20 and 19. Item uses 17 and 0 with in-place TEX0 fields.
  - The unresolved call at 0x00278F3C targets 0x00249AE8. Its model store
    at 0x00249B34 and the read at 0x0024AFC0 both use 0x003FBE84 in
    BuppyStone A. The map still says Buppy B. See the Wave 15 finding.
  - Exp00 loads NREG before REGS at 0x0025F510. Item reads the alpha through
    `CIVector::a` and samples the three offsets before using the scratchpad.
    Specialising `Next` and `CopyToSPAD` places both TUs in retail order.
  - The load and store at 0x00263AF4 and 0x00263AFC establish the four-byte
    `smoke_count` at `gp - 0x21AC` (0x003FBEC4). `AbExpcntA::ObjMain`
    continues to the flares after releasing the work on frame 16. The flare
    setup ends at 0x00265990, before the status reset and the call to `freemem`.

- **Stage 16B**. Retail `asm` and `check SRC --diff` without address
  overrides established these layouts and instruction sequences.
  - `TestHitPoly` reads three converted coordinates and two grid fields at
    0x001B1DB4..0x001B1DC4. Grouping the inferred lower bounds first keeps
    those five loads after the compiler eliminates the comparisons.
  - `abAreaInit` calls 0x0029F730 and 0x002A0408 at 0x00278F24 and
    0x00278F2C. The latter returns immediately. The demo's static method
    and the port's call order support `CObjOuguA::Initialize` in both maps.
    Smoke B uses the low TCC bit of `1 >> i` for texture IDs 20 and 19.
    At 0x002C8C48, `gp - 0x18B8` proves the address `D_3FC7B8` only.
  - Houshi A's `lq` and `sq` at 0x0027694C..0x00276950 touch two aligned
    quadwords. Explicit input and output operands let `rndnum` stay in a
    register across the copy. Masking ADC to one bit restores the order
    of the two adds at 0x00276E54 and 0x00276E58.
  - At 0x00289868 the scalar scratchpad view stays separate from the
    two VU0 blends. STABS attributes both to `ee_vu0_blend.h` line 66.
    Five GP references at 0x00289A8C, 0x00289ADC, 0x00289AFC, 0x00289B10
    and 0x00289B2C place `KazedamaC::instance` at 0x003FBF88. Its four
    bytes precede `D_3FBF8C` in the object's `.sdata`.
  - The ring texture setup at 0x002DC940 follows HitBit. Explicit
    `CreateEff` specialisations put the factories in retail order.
    The ten definitions now have global binding. ELF inspection confirmed
    the targets of all 32 internal transfers and 123 jump-table entries.
  - Five element and smoke routines in `tk_2de630.cc` add 3,064 mapped
    bytes. At 0x002DFF44..0x002DFF64 VU0 normalises XYZ and clears W.
    The barrier strip at 0x002E3340 in `taka_spr.cc` uses 32 vertex pairs
    and a closing pair, sharing sine and cosine locals across both paths.
    Its caller and the strip agree on `.lit4` at 0x003FA218.

- **Stage 11.12**. The last three complete sources account for
  eight more functions. The menu keeps the retail date and time
  pointers at 0x3FA734 and 0x3FA738. Its print paths retain the tests
  for the blinking fields. The scene controller restores 20 command
  tables, including 9 PT96A and 18 PT64A records. The map repeats
  `hr_psw_0102` at 0x335B08 and 0x335B28. The pointers to 0x335AF8
  and 0x335B18 distinguish scenes 0100 and 0102. The area change
  passes the height last. `nkGoPlayDemo` writes `playdemo_flag` at
  0x3667EC and `nkLoadBun` starts at zero in small data.

- **Stage 11.11**. Six sources moved from nine DIFFER results to
  complete matches. The Berny fire speed uses the double precision
  expression from `DrawBerny`. Abe's test object uses single precision
  and two callbacks. The profile menu converts the high byte from
  packed decimal. The splash call needs the float arguments consumed
  at 0x2B91E0. Harada's 90 scene pairs at 0x336BB0 follow the 90
  eight-byte audio records at 0x3368E0. The loop at 0x113830 limits
  the scene index. The audio lookups shift it by three bits.

- **Stage 11.10**. Eight former DIFFER results are now EXACT.
  Nakano's two object dispatch arrays start at 0x375C00 and 0x375C58.
  Eight entries in the latter point to functions whose HI/LO pairs
  address secondary tables. Those tables now have data names at
  0x3BC330, 0x3BC338, 0x3BC350, 0x3BC3E0, 0x3BC3E8, 0x3BC4D8,
  0x3BC590 and 0x3BC598. The old map sizes are unchanged. The shared
  header still declares the unused ten-entry array as `ObjJTbl`.
  The map assigns that name to Abe and `nakanoObjJTbl` to Nakano.
  `kzMain` loads its five pairs from 0x350A20 at 0x174D38/3C.
  `kzFuncTbl` at 0x350A48 contains the two callbacks. Slot 5 of
  `NameFuncTbl` points to attack data in retail. Calling through
  that slot would be unsafe. The three empty pairs in `nkFuncs`
  still carry -1. `read_file128` advances in quadwords.
  The VPM table at 0x331C40 stores the work callback first.
  `abMfifoSend` saves D2_TADR at gp-0x1984 (0x294C44). The movie
  state includes the last word at +0x20 read by `hMovSync` and
  written by `hMovRun`. Only steps 0, 1 and 2 initialise the return
  value in `hMovRunTest`, as in retail.

- **Stage 11.9**. All 249 functions in `ab_objfunc.cc` now share
  0x2967E0. The 56 additions cover the particle iterators and update
  loops. Subtraction returns a fresh cursor. The two Jetimo loops keep
  the command pointer at +0x30 and use its zoom at +0x24. As in retail,
  the Taki A calls pass a second argument that the callee ignores.
  The map now uses `func_002A2A78` for the retained Pool A method.
  Both calls (0x29D958 and 0x29DAF8) name this exact address. The demo
  identifies the method as `CParticlePoolA::Func(CCommand *)`.

- **Stage 11.8**. EB Mono A selects one of six billboards. Each
  follows the same vertex visibility test as Aura A. The call at
  0x250DD0 releases the work through 0x252350. On even frames the
  retail code still reads its position pointer at 0x250EE0.
  The reconstruction preserves that possible use after free.

- **Stage 11.7**. Bubble A constructs the matrix in the object and
  increments its active count after advancing the particle iterator.
  In Aura A, each setter initialises six 0x40-byte parameter records.
  Only 0x23C1D8 writes the offset channels after clearing the array.
  The deleting destructor checks the low bit of its flag word before
  freeing the particle work.

- **Stage 11.6**. Fire B reserves slots by following each list node's
  work pointer. Smoke A uses the same slot storage with a 0x60-byte
  stride and converts the camera displacement with `vftoi0.xyzw`
  at 0x2C3418. Rain A reloads its scratchpad cursor after clearing W
  and rewinds the packet when a projected point fails the range check.
  The three layer colour constants live across the factory loop.
  `OkZakoPoseCheck` shares the route distance between cases 4 and 9.
  The definition narrows two word arguments to signed bytes after
  local initialisation. Several callers already declare them as `s8`.

- **Stage 11.5**. All 39 functions in `ab_shibuki_a.cc` share the text
  base 0x2B5B58. The manager tests the absolute displacement against
  three limits, allocates objects on entry and releases them on exit.
  A separate VU0 helper implements the four-component absolute value
  at 0x2B6FD0. Retail calls 0x2B8628 from 0x2B86E4 and jumps via
  0x2B8620 to 0x2B8558. The two wrapper signatures are inferred from
  the particle list and its underlying work list. Their raw names,
  placements and jump targets distinguish the repeated map label.

- **Stage 11.4**. The four route and speed callbacks in `okggum00.c`
  now share one text base and one placement for each data section.
  The remaining loop at 0x1CA590 calls `sinf` once per sample and leaves
  the return value unassigned. Demo debug records name it `approxSin`.
  Its argument and local register assignments agree with the new STABS
  for `val`, `mult`, `max`, `test` and `i`. The absolute error formula is
  inferred. Retail retains no observable use of the result.

- **Stage 11.3**. `kl2.py check` closed the internal gaps of
  `ht_bg71`, `tk_accel`, `ab_tsumuji_a` and `ab_elvil_c`. The two
  particle managers copy the initial cursor before the search and use
  a separate end test after advancing a node. Explicit specialisations
  keep pool methods in retail order. Elvil C constructs two arrays
  of 2 and 17 vectors in a 0x170-byte slot. Its speed calculation
  keeps the lower bound in a local before the three random draws.
  BG71 skips the return assignment on allocation failure. Its callers
  ignore the result. The two unused matrices in `htDrawVpoObj` are
  inferred from `htDrawVpoBit`.
  - The vtable words at 0x3F20DC and 0x3F2114 name RTTI accessors
    0x2E56B8 and 0x2E5708. Loads at 0x2E56C4 and 0x2E5714 locate
    0x665748 and 0x665758. Their base arguments agree with loads at
    0x2F2E0C and 0x2F2F64 (0x665838 and 0x3FC8E0). The retail stores in
    `__rtti_si` cover offsets 0, 4 and 8. Those in `__rtti_user`
    cover 0 and 4. These establish the four data entries. The source
    models the ABI accessors explicitly.

- **Stage 11.2**. `kl2.py check` and the object layout checks close
  `ht_boss00`, `ht_boss02`, `ht_boss07`, `ab_file` and `ht_boss04`.
  The 50 additions include two cursor searches and two tail jumps
  to `freemem` in the file loader. The searches over 0x30-byte slots agree
  with `func_002BCCD0`. Retail stores zero in four channels of ten
  targets at 0x139048..6C. The unused vector in `htBoss02CalcColDown`
  is inferred from the two adjacent bone loops. `htDrawEffBoss07King`
  and `htDrawEffKingAttackBeam` share a 0x90 frame and three vector
  offsets. The matrix is inferred. The second vector in `htAttackIceMain`
  is inferred from the nut attack routines, including both vectors
  in retail `htAttackNutJumpInit` where the demo had just one.

- **Stage 11.1**. The files `ht_boss03`, `ht_bmyu`, `ht_boss08`,
  `ht_b7bit`, `ht_zako`, `ht_tat`, `ht_jora` and `ht_b2sub` gained 53
  return-only functions (424 bytes). Each gap contains `jr $ra` and
  `nop` (`kl2.py asm`). The demo and port suggest an integer result for
  `htSearchCon`, but retail leaves v0 unset at 0x1221F0. Boss 07 calls
  `htB7BitSetDel` at 0x131DA8. All eight objects have one aligned
  text base and one placement per non-empty data section. Comparing
  the two full checks found only the 53 new unflagged EXACT results.
  The demo made `htBMyuDelete` static. Retail calls it at 0x128F18
  from `func_00128F08`, outside the object. Exporting the definition
  at 0x133080 resolves that call without changing the function bytes.

- **Contributor engine, Wave 78** (2026-12-27). Retail disassembly and full comparison.
  - The Shizuku reset at 0x002BF490 and the three 0x30-byte slot variants at 0x00266620, 0x002667A8 and 0x002BCC28 keep the end load inside the loop when the cursor copy constructor uses assignment. The two searches at 0x002BCCD0 and 0x002BF530 copy the start pointer, advance the free cursor only on extension and mark the returned slot. The isolated particle storage header check preserved every result and verified 6,234 entries.
  - The call from 0x002BC85C to 0x002BF490 supplies the missing dependency for Shizuku Init and Instance. The registry now covers abEffectLoad, the two accessors and six pool and list functions in ab_file.cc. The assignment of those six anonymous copies to this file follows the neighbouring effect loader and the ripple draw at 0x00266A30. Their names remain address labels.
  - The Itemptcl B renderer at 0x0027E148 takes the scale from the indexed work slot. Adding the byte offset to the model base before skipping the first quadword restores the two address calculations. The same expression matches the Aura A and C packet builders at 0x0023AD58 and 0x0023E718.
  - OkLoad_gim and the existing OkGet_tim_wh agree on the full 268 bytes of .rodata at 0x003EDC48. The format table in between is read at 0x001D27C0 and 0x001D2EEC. InitNageFukurami uses the same XZ square root in f12 as KloSlideSide.
  - ab_file.cc uses partial class declarations. Retail only establishes the accessed fields and calls, including the Pool A colour at +0x80 and the XSI data pointer at +0. A common class definition across translation units remains open. The loaders assume valid game assets.

- **Contributor engine, Wave 77** (2026-12-27). Retail disassembly and full comparison.
  - The XZ length in KloSlideSide (0x1AB07C) starts in f12, while GetMichiRotXY4 (0x1E1E94) uses f13. Accumulating the two components from the vector in that register keeps the first load ahead of the second. GCC emits the COP1 transfers around the VU square root. The result of the final KloSlideSide calculation returns to f1, as in the pair at 0x1E3DD8 and 0x1E40B0. All three inverse matrix rotations pass their component lengths in f13.
  - In DrawD2, DrawD2M and DrawD the slot index advances on every iteration. Only a drawn model advances the 0x90-byte work pointer. This recovered the following literal layout. At 0x1E65D0 a pinned 680-byte match ends at the separate OkZWalkSetRot (0x1E6878). The former tentative name was dropped in both maps. The two isolated VU header comparisons and the isolated map comparison preserved all results and verified 6,214 entries each.
  - OkDrawHrVpo2 calls RotMatrixX at +0x148 and consumes the distance as a float. ItemDrawInitCoreT reads a fifth argument for types 293 and 294. I_Sub00 supplies t0 at 0x1D54F0 and 0x1D5558 but only prepares a0 through a3 at 0x1D57E0. Which types reach the last call is unproven.

- **Contributor engine, Wave 76** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - Comparing the twelve retail bodies word for word leaves only the loads at +0xF38 and +0xF40 varying between copies. These last six draws bring the family to 66,240 verified bytes. The function spans exclude the independent freemem jumps.
  - Fire B needs the two preceding literals in its own .lit4. Loads at 0x2686AC and 0x268B70 use 0x3F9B98 and 0x3F9B9C. The emitter initialiser (0x2685F8) and its active update (0x268B20) now supply them before the ripple pair at 0x3F9BA0 and 0x3F9BA4. The initialiser builds three axes, allocates five blocks of seven slots and sets the bounds. The update interpolates the height and reserves a slot when the timer expires.
  - EE GCC scheduled the sentinel store ahead of the two cursor loads at +0xB0 in the update when the pointers had unrelated types. Using raw pointers for the allocation and list links restored their order. The typed end iterator kept the capacity store after the list read at +0x228 in the initialiser. Both functions and all 25 other Fire B bodies passed together.

- **Contributor engine, Wave 75** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - The ripple family shares a 5,520-byte body. Retail uses two cross products and basis rows centred on the near-vertical vector with 0.9999f and 0.001f at 0x3F9FA8 and 0x3F9FAC. The inline matrix builder recovers the two frame-relative arguments at +0xF4C and +0xF9C while the later row copy still reads sp+0xE8.
  - In addition to the two Shizuku starts mapped in Wave 71, 17 return-adjacent jumps to freemem with nop delay slots now have independent starts. Each follows jr ra and the 0x1D0 frame restore, or a preceding jump pair. No jump is credited. The isolated comparison changed no results.
  - The twelve retail sites occur in the same order as the demo instantiations of CObjwork<CParticleHamonB>::CopyToSPAD. This places 0x266A30 in ab_file.cc and 0x295098 in ab_object.cc between ab_mfifo and ab_objfunc. Retail calls from Hamon B and Pool A reach the first copy in ab_effect.cc.

- **Contributor engine, Wave 74** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - Kazedama C and Rain A terminate with two registers (0x41, primitive 0x249). Rikri Stone uses four (0x4441, primitive 0x243). The other sprite variant uses three (0x412, primitive 0x256). The GIF tags and model cursor writes match retail in each case.
  - The inferred Kazedama C TU follows the constructor at 0x289A88. It sets object number 0x47 and installs 0x28B0C0, whose work pointer goes to 0x28A118. The PRS object table assigns number 71 to Kazedama C. The 0x40-byte slot is inferred from the retail iterator.

- **Contributor engine, Wave 73** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - Elvil A passes its lightning parameters directly to 0x2A6C10 with the matrix at 0x70000190. Elvil C and D call particle packet builders instead. Elvil D copies 19 qwords for both command and model. The two returns before the separate freemem jumps mapped in Wave 71 now delimit Elvil C and Pool A.

- **Contributor engine, Wave 72** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - Aura A and C use the same 0x16E0 packet stride and 0x230 pool block. Bosshit A retains the packet stride but advances by 0x700 per block. Eb Mono A copies 67 model qwords and uses 0x680-byte packets. The command size and both scratchpad bank addresses follow the retail DMA setup in each draw.

- **Contributor engine, Wave 71** (2026-12-27). Retail `asm`, `check --diff` and full comparison.
  - The Itemptcl A and Fire B pilots reached zero differing words in rounds 22 and 13 respectively. In the earlier drafts EE GCC hoisted the 0x70000010 source across the loop (s4 in Itemptcl A, s3 in Fire B). The 0x70000080 matrix occupied s3 in Itemptcl A. The index spilled to sp+0xC8. Forming the next-qword address at the copy (0x27CE78–0x27CE88), taking the initial count separately and rereading the signed bound at the back edge restored the index in s3. A boolean depth test recovered the final movz. No change to VU arithmetic was needed.
  - A separate first node and a bank index computed after the lookahead move the prefetch shift from +0xA24 to +0xA58. Passing the iterator by reference restores the two temporary slots at sp+0x30 and sp+0x20. The DMA block pointer and sprite output cursor are volatile. The sprite cursor is published between the packet end and GIF tags.
  - At 0x2BDE7C–0x2BDE98 three lq/sq pairs copy the basis rows through a2. A matrix destination lets the compiler interleave the scalar loads. The ripple pilot reached EXACT locally in round 40 when an inlined BuildMatrix made the cross products address the middle vector at sp+0x70. Its ledger entry is deferred to the ripple batch.
  - Sixteen model slots follow from the gp-relative test and DMA source reload in the two families. Retail returns before independent jumps to freemem at 0x25ABC0, 0x2A6728, 0x2BE440 and 0x2BE448. These four new starts are uncredited. Isolated full comparisons and verification for the SDK and map changes left all previous results intact.

Pre-Wave 71 pilot notes, retained for the compiler investigation. The results above supersede these distances.

- `func_0027CA40` | 0x0027CA40 | 110 | 40 new rounds, round 30 emitted 3,692 bytes followed in retail by a padding nop. Reversing the packet failure test aligned the epilogue | at +0x418 the index spills to sp+0xC8 as s3 takes 0x70000080. 66 differences through +0x874 and 44 at +0x9D8..+0xAF4, including prefetch shift +0xA24 vs +0xA58 and Begin slots sp+0x40/0x30 vs 0x30/0x20 | 2026-12-27
- `func_002BCEB0` | 0x002BCEB0 | 630 | 40 new rounds, round 36 emitted 5,496 bytes. Direct alpha writes restored the 0x1D0 frame and t9 spill at sp+0x110 | scale pointer at sp+0xE0 instead of +0xDC at +0x378, counter in s5 instead of s3 at +0x430. Body 24 bytes short before two 8-byte freemem tails at 0x002BE440 and 0x002BE448 | 2026-12-27
- `func_00269200` | 0x00269200 | 295 | 26 new rounds, round 16 emitted 3,544 bytes with the 0x180 frame and call at +0x99C | at +0x418 the index spills to sp+0xC8 as s3 holds 0x70000010. Retail uses s3 for the index. Prefetch shifts at +0xA24 instead of +0xA58 and jr is four bytes early | 2026-12-27

- **Contributor engine, Wave 70** (2026-12-27). Retail `asm` and `check --diff`.
  - The demo identifies ab_flaer_a.cc. The two retail constructors at 0x26DB38 and 0x26DCD0 install 0x26DE98 and 0x26DE88. Both call 0x26DA78 and the release path at 0x26D9E8 calls 0x26DE48. All 18 functions through 0x26DEA7 matched together.
  - The Pp1306 emitter writes two floats at 0x2F3E54 and 0x2F3E58. The update loads the same gp-relative addresses at 0x2F41A8 and 0x2F408C. Both labels passed isolated verification and comparison before the source was integrated.
  - The demo's three OkDrawHrVpo matrices and the retail offsets of mx, rot and saved registers support the inferred stack locals in OkDrawHrVpo3. Four additional item and substitute draws depended on two non-matching bodies for literal placement. They are omitted to preserve the previous DIFFER total.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies.

- **Contributor engine, Wave 69** (2026-12-27). Retail `asm` and `check --diff`.
  - The demo places CSonicModel::MakePacket, CGifPacket::SendFromSPAD and Init after the Jetimo allocator at 0x248AC8. The retail 24-point loop and packet at 0x280AF0 and 0x280E20 match that sequence. The return at 0x280EB4 and the separate jump at 0x280EE0 delimit the initialiser at 0x280EC0. The rotation jump is uncredited.
  - The dispatch table at 0x3BC4B0 contains 0x221C00 and 0x221D50, immediately after three area lists. ObjGusSystem indexes the table at 0x2220E0 and SetGusSystem selects job 21. The address labels distinguish two common local names. Both map changes passed isolated comparison and verification.
  - The BuppyStone selector at 0x24AFB8 multiplies its signed index by 0xB0, updates the selected model pointer and jumps to 0x24B498.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies. Stage 34 sets both movie addresses in areas 2, 3 and 6, but only the first in area 4.

- **Contributor engine, Wave 68** (2026-12-27). Retail `asm` and `check --diff`.
  - The gate plane test calls 0x2CF4F0 with the address 0x3BE710 in a0 at 0x26E1B8. Its switch ID, value and mask match the fields initialised in ab_effecttable.cc. This identifies the singleton as CSwitchManager. The gate pool at 0x3BC7A0 advances in steps of 0x40.
  - The BuppyStone model initialiser at 0x249B34 stores the base at gp−0x21EC. At 0x24AFC0 the selector loads that pointer and at 0x24AFD0 stores the selected model at gp−0x21E8. The two data labels and the singleton rename passed the full comparison in isolation.
  - CLine::Draw calls 0x2EDDD8 and 0x2EDE00 at 0x2ECAF4 and 0x2ECB00. The setter and the neighbouring packet submission follow the layout used by the particle manager at 0x2F2FB0.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies.

- **Contributor engine, Wave 67** (2026-12-27). Retail `asm` and `check --diff`.
  - The table at 0x34C2C8 contains exactly the 32 handlers from 0x173C70 to 0x174C68, in address order. The dispatcher at 0x174CD0 indexes that table after testing for a negative event number. The handlers use SetCS and SetPK at 0x173C50 and 0x173C38. The inferred clr_event.c file keeps the existing game data and sound tables in place. No save was loaded or written.
  - The background dispatch tables at 0x337218 and 0x337228 and the call from ht_boss08 to htBG71Scroll identify the BG71 group. The filename and structure field names are inferred.
  - The Hamon B manager loads its instance from gp−0x2158 and stores it at 0x2A6974. The map uses the C++ name. The returns before 0x2A69C0 and 0x2A6C08 separate the draw and release jumps. The packet sender after the Kaze work callbacks returns before 0x286A60. Its initialiser ends before the jump at 0x286A80. Assignment to Kaze follows the order of the packet helpers at the ends of neighbouring Abe files.
  - RikriStone includes the table walk at 0x2B08D8 and packet pair at 0x2B2610 and 0x2B26B0. The temporary line projection and XYZ blend helpers did not yield a match and were removed. The map, VU changes and removal each passed an isolated comparison and verification.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies.

- **Contributor engine, Wave 66** (2026-12-27). Retail `asm` and `check --diff`.
  - AbSys reads the two pad pointers at 0x3FBEA0 and 0x3FBEA4. The map now uses their C++ linkage names. The 336 iterations at 0x2B08D8 step by 16 from 0x3BCFE0 to the next object at 0x3BE4E0. Stores at 0x2FC54C and loads at 0x2FC47C share gp−0x17BC. The vtables at 0x3F2A38, 0x3F2B60 and 0x3F2B98 identify the warp and pole handlers.
  - The returns and tail jumps after the packet senders separate 0x255488, 0x2554A8, 0x2554B0, 0x2B26B0 and 0x2B26D0. Two jumps to 0x2D9998 remain outside the ledger because abRotTransPers has multiple map addresses. Map and temporary VU header changes were checked separately. The header was restored before integration.
  - The demo's Jetimo and Hamon routines and calls to 0x27F4D4 and 0x2708E0 identify the effect group. The switch events filename is inferred from the sound and weather triggers before AbSys and their distinct literal placement.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies.

- **Contributor engine, Wave 65** (2026-12-27). Retail `asm` and `check --diff`.
  - The Enemy Wave packet builder matches the Sonic body. The two packet routines at 0x25E018 and 0x25E0B8 use address labels to disambiguate other CGifPacket copies. The initializer at 0x25DC88 stores the effect colours, but the upstream test main2 does not establish the original global name. Both pre-existing unmapped symbols remain unrecorded.
  - Hamon writes two model pointers at gp−0x2160 and gp−0x215C. The return at 0x270714 precedes the clear at 0x270720. The Sparc returns at 0x2CA850, 0x2CA938 and 0x2CAAB4 precede an empty initialiser, a clear and a packet initialiser. At 0x2CAAE0 the tail jump targets abRotTransPers. The tool packet pair ends with jumps at 0x2D6058 and 0x2D6060 after the initialiser at 0x2D6038.
  - Retail 0x2D8558, the demo's abRandomize, synchronises rndnum and passes 0x3BF2A0 and SysGbl.irqc to 0x2DB928. The second random table has blocks at +0x10, +0x3F0 and +0x7D0. The provisional filename distinguishes it from the matching randmt.cc copy at 0x2FD518. The original directory is uncertain.
  - Shibuki C includes initialisation and pool work outside the deferred draw family. GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies. Stage 13 uses the pair at 0x226740 and 0x226758.

- **Contributor engine, Wave 64** (2026-12-27). Retail `asm` and `check --diff`.
  - The type 66 object and abUpdateLaser1208 in the particle code identify the update group. The call at 0x28DE60 and the following laser draw lead into the separate rendering group. The tail jumps at 0x28EA10 and 0x28EA20 pass negative width to abDrawLaserA3. The file names are inferred. The packet send returns at 0x291434, followed by the initialiser at 0x291440 and two independent tail jumps at 0x291460 and 0x291468.
  - Sonic uses the packet builder at 0x2C98A0. The return at 0x2C9C64 precedes an initialiser at 0x2C9C70 and a tail jump at 0x2C9C90. BossHit uses a volatile scratchpad write and packet cursor read. Hahen uses the existing vector setup. Taka smoke passes the emitter by value and reuses ee_accum_xyz.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies. This group covers stages 11 and 12.

- **Contributor engine, Wave 63** (2026-12-27). Retail `asm` and `check --diff`.
  - The BigRock initialiser stores 0x21EE60 as its draw callback at 0x21F014..18. Engine system uses the two slots at 0x3BC348 and meter state at gp−0x2278 (0x21FF14 and 0x21FF3C). The three tables starting at 0x3BC4B8 identify KuLight, Pendulum and RtDoor. Names distinguish otherwise ambiguous local draw, init and main symbols.
  - abSetBossLightA creates type 69 and installs 0x244608, which jumps to 0x243F40. The shared 0x30-byte particle stride and calls at 0x243C48..4430 tie the group together. The return and stack restore at 0x244288..8C precede a separate conditional deletion request at 0x244290. The file name is inferred.
  - Tsumuji returns at 0x2D8524 before a packet initialiser at 0x2D8530. A tail jump at 0x2D8550 and its delay slot precede the store to rndnum at 0x2D8558. The Taka routine at 0x2E44E0 calls the four following packet methods. Two comparisons immediately precede it.

- **Contributor engine, Wave 62** (2026-12-27). Retail `asm` and `check --diff`.
  - GimStageInit dispatches on the high byte through the table at 0x3EFEC0. GimAreaInit dispatches to the second function of each pair. Names after the demo's st07gim are inferred from these jumps. The retail table targets were checked separately from the function bodies. This group covers stages 7 to 10, including six, six and nine entries at 0x3F0120, 0x3F0140 and 0x3F0160.
  - The three adjacent two-word tables at 0x3BC4B8, C0 and C8 point to the init and main pairs for KuLight, Pendulum and RtDoor. The first data label previously duplicated the KuLight function and covered only the first pointer.
  - The Hato sound declarations and the demo identify the group starting at 0x15DD60. Tat2 separates the smoke selection index. HitTestDraw through I_Swit01 form the second item switch group. Energy Forge is named provisionally after CObjEnergyForgeA::Init and its callbacks before Exp00.
  - 0x25E1B0 restores the object argument before the tail jump to 0x2D30F0. The Taki B definition now accepts that unused argument without changing its code.

- **Contributor engine, Wave 61** (2026-12-27). Retail `asm` and `check --diff`.
  - ObjPtBossTbl at 0x338100 points to 0x15DC00. The bc1f at 0x15DBE8 lands at the return of htPtBoss24 at 0x15DBF4, not a second htPtBoss21. The adjacent restart routines share ht_g_boss. The boost states use (7,34) and 0x3373E8. Retail requests 0x100 yet writes through +0x11C. The allocator contract has not been established.
  - The display path reads the black colour at gp−0x2A18 before FD_WHITE. Effects accessed by okimain share item flags and use the two dispatch tables at 0x3EE220 and 0x3EE280. The new file names follow these groups. vu1dump matches the memory and microcode printers before the literal gap.
  - The Exp00 draw return at 0x260DAC precedes the callback at 0x260DB8 assigned by 0x25FBC4..E0. Another return at 0x260E64 precedes the packet initialiser at 0x260E70 and tail jump at 0x260E90. Kiryu includes both VU draws at 0x28BC68 and 0x28C0C8.

- **Contributor engine, Wave 60** (2026-12-27). Retail `asm` and `check --diff`.
  - The CPU and VU fire paths use neighbouring gp blocks (0x3FC4E4..F0 and 0x3FC4F4..510). Retail 0x22C3A8 and 0x233750 initialise them. The switch table at 0x3F0A90 sits beside the diagnostic at 0x3F0AB0. After the return at 0x233FCC and its delay slot and padding, 0x233FD8 starts a separate loop matching 0x22CBC0. The vf1 matrix load, transform and packet stores use three audited VU0 helpers.
  - The wm_main to calc3d group has contiguous camera, point and route routines. The C build matches the retail schedule. Eight WorldMapSys labels use their C names at the same addresses. Title data uses the same icon descriptors as mcard_kl2, a 0x720 slot stride and a 0x1C0 word loop. The preceding ending job uses the counter at 0x3FC3EC, T0_COUNT and movie callbacks. File names are inferred.
  - Elvil C and Ougu A end in the packet send and initialisation pair. Returns at 0x25AC5C and 0x2A1F7C precede the initialisers at 0x25AC68 and 0x2A1F88. The tail jumps at 0x25AC88, 0x2A1FA8 and 0x2A1FB0 have separate delay slots. The new boundaries leave the byte denominator unchanged.
  - For okzfl01 the signed comparison at 0x1F2238..40 separates all IDs above 19. The independent test for 23 follows the switch.

- **Contributor engine, Wave 59** (2026-12-27). Retail `asm` and `check --diff`.
  - The contiguous KL2-specific wrappers between disp and generic mcard, called by the title code, suggest mcard_kl2.c. The checksum reads 0x1C98 bytes at +16. Retail 0x1763D0 indexes four 256-byte names at 0x350320, pointers at +0x400 and sizes at +0x410. 0x176150 verifies against 0x350AD0. The gp references identify retry and mode words, the slash and icon index, and the three consecutive path buffers start at 0x517830. 0x17D188 calls calc_sum from the title unit. Offline matching only.
  - The two Hato attack groups use tags (7,9) and (7,42), tables at 0x3382C8 and 0x337FC8 and separate draw callbacks. File names are inferred. The beam draw frame has a 64-byte gap between the colour and saved registers, consistent with the matrix used in the adjacent htSetKingAttackBeam3. Its original type is uncertain.
  - vtExecFire uses four 16-entry palettes from 0x3BB130 and the packet at 0x3BB270. GimStageInit, GimAreaInit and the demo-backed gim_test2 tie ObjFuncTbl to 0x3BC3D8 and the draw assignment at 0x220F40. The call at 0x220E50 selects the ObjInit that calls SearchOBJWORK.
  - Mono includes the Z-X-Z rotations at 0x24F3A0. The radio effect reuses ee_accum_xyz and calls the C vector library.

- **Contributor engine, Wave 58** (2026-12-27). Retail `asm` and `check --diff`.
  - ObjOFunc sends cases 0x2009, 0x200B and 0x200C to the door, Base20 and Base14 handlers. The door handler calls both key accessors. The table at 0x00376148 and draw handler at 0x001C6AC8 tie five routines to okgbs12. The next table at 0x00376158 and draw handler at 0x001C7008 identify okgbs13, consistent with demo order.
  - The four instructions at 0x002F4A00 update XYZ in place and preserve W. The new ee_accum_xyz operation allows all three remaining PP2601 routines to match. Switch returns at 0x002CEF5C before the packet initialiser at 0x002CEF68 and the jump to abRotTransPers at 0x002CEF88.
  - The Smoke initialiser stores through gp-0x18CC and gp-0x18C8 at 0x002C3A20 and 0x002C3A24. Its constructor at 0x002C5968 writes four 16-byte vectors from 0x0065C290 to 0x0065C2CF. Each separate header and map check retained every prior result.

- **Contributor engine, Wave 57** (2026-12-27). Retail `asm` and `check --diff`.
  - The wind parameters at 0x00376588 have seven entries. The Ise dispatcher uses 33 targets. The camera pose check narrows both arguments to signed bytes after initialising the result. The declarations in both callers now agree with the definition and both caller bodies still match.
  - OkSetv0Speed is called twice by the missile code in okmmis01. The local effect vector in M_Msil01 and the square root in getMoveTime account for the other missile gains. The route and Houshi changes match nkRtconnKloMode and the update at 0x00276640.
  - Retail jumps from 0x002460F0 to 0x002460E8 and then to 0x00246020. Both maps now distinguish the two previously identical thunk labels. The isolated comparison was unchanged. Only the destructor and its two entry points are included for Bubble A.

- **Contributor engine, Wave 56** (2026-12-27). Retail `asm` and `check --diff`.
  - The camera walk advances 0x80 bytes after the pose. The common enemy state block spans 0x00204378 to 0x00204BB7. htUgoYukaChg at 0x001590F0 stores bun0 at +0x14 for states 7 and 8 in the htBoss_GimmTbl dispatch. The demo and pinned matches at 0x00228AE0 and 0x00228B30 identify the two Viking callbacks. Both maps qualify their otherwise ambiguous names.
  - The fixed model dispatcher at 0x0026C968 calls OnDrEff at 0x0026C078. Its declaration adds no fields. The call at 0x0026C508 identifies CBasicModel_MakePacket at 0x002AC5D8. Both maps use the C spelling for the external function. Returns and delay slots at 0x0026C754, 0x0026C944 and 0x0026CA14 separate the small handlers at 0x0026C760, 0x0026C950 and 0x0026CA20.
  - The pool packet sender returns at 0x002A685C. The initialiser at 0x002A6868 ends before three consecutive tail jumps at 0x002A6888, 0x002A6890 and 0x002A6898. The Taki update uses two retail arrays at 0x003FC050 and 0x003F18E0. Lightning resets twelve slots in blocks of three and copies both matrices for the draw callback. Header and map comparisons in isolation left the prior results unchanged.

- **Contributor engine, Wave 55** (2026-12-27). Retail `asm` and `check --diff`.
  - The platform table at tekidata + 0x74 uses a 0x28 stride. Its eight functions cover 0x001C2548 through 0x001C2EE7. The gun rotation at 0x001CB1D8 follows the demo's OkGgunSetRot, including the sound at frame 30. ItemDrawTestMain calls 0x001DD0B0 at 0x001CF940, so the uncertain ItemDrawTestCoreV? label now uses that address.
  - Exp01 copies the layers at gp-0x21B4 and gp-0x21B0 to scratchpad.
  - The rain callback at 0x002AED98 follows the return and padding at 0x002AED8C. It tail-calls 0x002ADF28 with objw->work. The packet sender returns at 0x002AEE44, followed by the initialiser at 0x002AEE50 and a jump to abRotTransPers at 0x002AEE70. The Jetimo caller sets stat1 to 43 and the handlers use the same parent at +0x50.
  - The zero-w normalisation experiment matched the Taka instruction stream but failed literal placement. Its helper was removed. Each isolated header and map comparison left all previous function results unchanged.

- **Contributor engine, Wave 54** (2026-12-27). Retail `asm` and `check --diff`.
  - Aura A loads the model at gp-0x220C. Shougrd dispatches through 0x003BE4E0
    and uses model pointers at 0x003FC794/98. The returns at 0x002C0C50,
    0x002C0DA4 and 0x002C0DC4 separate the clear, packet setup and tail jump.
  - A separate clear at 0x002B3338 ends Shabon initialisation and restores the
    packet literals. Shadow has another entry at 0x002B4368. The 68-byte
    MakePacket and the call from abDrawAllShadows confirm its object spelling.
  - Kazedama stores both model pointers at 0x00288224/28. Returns and padding
    separate 0x00287AC0, 0x00288308 and 0x00288320. The demo names the pair
    at 0x002891E0/9440. The unrelated 0x00289FD0 jumps to 0x00289F68, so the
    latter pair uses address names. Kaze uses the tables identified in Wave 53.
  - The matrix copy at 0x002F2FB0 loads all four columns before storing them.
    VU1 float and integer dumps advance vi1 after each read. Isolated header
    and map comparisons preserved every existing result.
  - The 3,696-byte Itemptcl A pilot stopped after exactly twelve comparisons.
    Round five gave 541 differing words. No sibling was replicated.

- **Contributor engine, Wave 53** (2026-12-27). Retail `asm` and `check --diff`.
  - The matrix blend and orthonormalisation at 0x0020A2A8 and the series at
    0x0020AB38/98 use audited VU0 helpers. Nakano reuses the series and square
    root. The CLI test exercises both the audited `_sqrt` and flagged `_atan2`.
  - The uncached buffers at 0x00214868..88 place PacketBuffer1 at 0x003B6F00.
    Both sync sites in SfxDrawOutLine require the original scheduling freedom.
  - Two rotation routines supply 20 .lit4 values for six matches in okzdraw.
    Three collision searches supply the three 65535.0f literals for OkGimPolyScale.
    All five have complete bodies but remain outside the ledger. GetMichiRotXY4
    still uses its original flagged asm. OkDrawHrVpo2 lost its layout conflict.
  - The return at 0x0028419C precedes separate jumps at 0x002841A8 and 0x002841B0.
    The demo constructor key and 76 matching bytes identify the Jigen initialiser.
    Kaze reads three eight-byte records at 0x003BC870, indexes colours from 0x003BC888
    at 0x00284250..0x00284498 and uses 0x003FBF60/64 at 0x002855E4 and 0x00285608.
    Isolated header and map checks preserved all earlier matches. Only the buffer
    mapping changed a comparison, from ERROR to flagged EXACT before sync conversion.

### Hardware helpers (base `3205991`)

**Quadword copy experiment.** The pinned `ee-gcc 2.9-ee-991111-01` produced a
retail-style adjacent pair through `$6` (`$a2`) in pure C++. Reproduce with
`ee-gcc -O2 -gstabs -fno-exceptions -DSCE -DRETAIL -S verdict.cc -o verdict.cc.s`.
This is the complete input and the instruction stream from the resulting `.s`
(debug records, labels and assembler directives omitted). There was no `#APP`.

```cpp
typedef unsigned int u_long128 __attribute__((mode(TI)));
struct Item { int a, b, c, d; u_long128 v[4]; };
int copy(Item *d, const Item *s) {
    int a = s->a;
    d->v[0] = s->v[0];
    d->v[1] = s->v[1];
    d->v[2] = s->v[2];
    d->v[3] = s->v[3];
    d->a = a;
    return a;
}
```

```asm
	lq $3,16($5)
	lw	$2,0($5)
	sq $3,16($4)
	sw	$2,0($4)
	lq $3,32($5)
	sq $3,32($4)
	lq $6,48($5)
	sq $6,48($4)
	lq $3,64($5)
	j	$31
	sq $3,64($4)
```

The third vector uses `$a2` at offset 48. The other copies show why this
does not establish a fixed scratch register or a match for any Abe function.
With the same typedef and flags, `void copy(u_long128 *d, const u_long128 *s) { *d = *s; }`
gave `lq $2,0($5)`, `j $31`, `sq $2,0($4)`. Casting aligned `sceVu0FVECTOR`
pointers to the same types gave that sequence too. Assigning an aligned
16-byte struct of four integers used two `ld`/`sd` pairs. The positive result
supersedes the Wave 16 negative observation for a single pair.

**Quadword helper decision** (2026-12-27, base `4456c35`). Wave 35 reproduced
five adjacent pairs in pure C++ but missed offsets and scheduling. Wave 36
reached 16 differing words in 120 bytes for Pool A. Wave 37 found repeated
17- and 12-pair sequences. In Wave 38 the compiler still folded the addresses
in the monitor update. These are separate observations from the copy above.

In a private copy, `kl2.py asm 0x002A36D8` shows four pairs at
0x002A36FC..0x002A3718 and one at 0x002A3724..0x002A3728.
Two inline SDK helpers took register addresses, copied through `$6` at
offsets 0, 16, 32 and 48 for the matrix and 0 for the camera position,
and declared `$6` and memory clobbers. With the original checker,
`kl2.py check src/abe/ab_pool_a.cc -f CObjPoolA::OnDrEff --diff` gave
EXACT, 120 bytes, zero differing words, still flagged. The maintainer
approved `lq` and `sq` only with audited header provenance, GPR operands
and a signed 16-bit literal displacement. The policy change adds no helpers
or ledger entries.

**Origin experiment.** With `-gstabs` at `-O1` for C and `-O2 -fno-exceptions`
for C++, `static inline void fence(void) { __asm__ volatile("sync.l"); }`
in `include/sdk/hw.h` switched `.stabs` to the header (132, N_SOL) and
`.stabn` to its line (68, N_SLINE) before `#APP`. A macro expanding to the
same asm and a direct statement both used the caller's file. In `.i`/`.ii`
the helper's asm lies between header entry (flag 1) and return (flag 2).
The macro's asm follows the return. Two inlined calls can share a block
in C++. The compiler also accepts explicit GNU line markers in a TU,
so the checker withholds the exception on remapping. The regression test
`test_compiling_keeps_the_preprocessed_source` exercises both front ends.

**Policy check.** `verify` re-proved 5,110/5,110 ledger entries. The two
`check --all --json` reports were byte-identical across 362 TUs and 5,368
functions. `compare` found zero changes. All 66 flagged EXACT (including
`_atan2`), 13 flagged DIFFER and one flagged ERROR kept their flags.
No match was recorded.

### Earlier findings

- **Xenosaga and Project Zohar** (2026-12-11, [research note](research-xenosaga.md)): reviewed
  public sources and CI reports for object ownership and validation ahead of Phase 3B.
- **Pilot, `hEvObjMukiChange` (`src/hoshino/h_event.c`)**: its two `.lit4` constants differed. Retail
  holds `0x40490FD8`, which is `3.141592f`, the value of `M_PIf` in `include/defines.h`. The same file
  already uses `M_PIf` elsewhere. Writing `M_PIf` instead of `3.14f` made it EXACT (no other `3.14f` is
  left in `src/`). The lesson: when a DIFFER note points at a literal, decode retail's bytes before you
  change any code.
- **Checker audits**: two independent reviews found ways the checker could call a non-matching function
  EXACT. Each now has a test in `tools/tests/test_compare.py`. The first review:
  - a callee the map gives several addresses was accepted by name;
  - a call to this file's function was satisfied by another file's copy of the same name;
  - a literal used for several addresses was compared at the first one only;
  - functions of one file could place its data at different addresses;
  - a single zero-filled static could sit on any zero bytes;
  - a global the map places did not fix where the rest of its section sits (found while re-measuring:
    `okprofile.c`);
  - inline asm from a top-level `asm` statement or an included `.s` file was not flagged.

  `check` and `verify` also stopped treating environment errors as per-file failures, and `check` exits
  1 for inline-asm matches. The stricter rules removed the 11 ledger entries listed above. The second
  review:
  - data could land in a retail section of another kind, such as a `.sdata` static read from `.lit4`;
  - each use of a literal was compared on its own, as if the linker merged literal pools. It does not
    (docs/toolchain.md), so a file's pool now sits at one place like its other data;
  - a global the map places was checked by its address, not by its bytes;
  - a static's non-zero bytes confirmed its place even where retail did not hold them;
  - `check` accepted a path that leaves `src/` through `..`, and exited 0 for a TU without functions;
  - the WSL mirror could miss a same-size edit made within a second (rsync now compares contents).

  None of these changed a real result: every data reference of the EXACT functions already landed in
  the retail section of its own name (`.sbss` 110, `.sdata` 150, `.lit4` 43, `.data` 28, `.bss` 22,
  `.rodata` 16; script check), and each TU's literal uses imply one pool, for example `h_event.c` at
  0x003F6C4C and `klohit0.c` at 0x003F7388. Two more findings change what EXACT means, code layout and C++
  names; the maintainer decided both (below).
- **Cold start** (2026-12-03): a fresh agent session, given only the repository, went from `CLAUDE.md`
  to a first compile-and-compare round (`OkSetStrMemberBIN`) in about 25 tool calls, and every number
  in this file reproduced. Its findings were folded into AGENTS.md and this file. The Phase 0 files were
  then committed and pushed to the fork (SalustLab/klonoa2_decomp), so clones and worktrees have them.
- **Map coverage**: `tools/symbol_addrs_all.txt` lists the function boundaries that are known, not all of
  them: the audit added 75 starts and the closing 248 more, with 8 candidates left unresolved (Findings,
  "Closing the audit").
  `symbol_addrs.txt` lacks most `func_XXXXXXXX` entries (it has 179 of the 2,407), so spans computed from
  it are too long. Seen:
  `GetNormalDistribution` appeared as 8,200 bytes.
- **Map fits retail, not the demo**: 7,306 of the map's 7,962 functions (before the audit) sit right
  after a `jr ra` within 7 words, against only 610 of 7,374 demo-build function addresses (script check, 2026-12-03).
- **Map errors**: the map held a second, bogus copy of 30 `.sbss` names 0x10000 higher, for example
  `key_data_top_index` at both 0x003FC46C and 0x0040C46C; Phase 2C removed it (Findings, "Phase 2C"). The
  checker resolves statics by layout because the map's names for them were unreliable.
- **Repeated map names**: until Phase 2, `freemem` had 132 entries in both map files,
  `sceVu0OuterProduct` 8, `sceVu0CopyVector` 4, `sceVu0UnitMatrix` 3 (`grep -c`). All but one of each
  were tail-call thunks; Phase 2 unnamed them (Findings, "Phase 2"). Names that still repeat include
  `ObjInit` (28), `ObjMain` (26), `abRotTransPers` (12), `CGifPacket::SendFromSPAD` (10) and `DrawObj` (8),
  mostly statics and inline copies of several files (2026-12-04).
- **Names that differ between source and map**: the static `ObjFuncTbl` in `src/nakano/objkazd.c` is
  `ObjKazeFuncTbl` (0x00375C28) in the map, and its 6 entries match retail. The map's
  `key_data_top_index` is `key_data_top` since Phase 2C, as the demo and `src/nakano/keyfsv.c` spell it.
- **No asm stand-ins in the sources**: `src/` has no `INCLUDE_ASM` or non-matching markers. Every file
  is written in C or C++, with 45 inline `__asm__` blocks and one `asm("sync")`
  (`src/vtusr/taro/taro_movie.c`; `grep`, audit). Upstream is moving to splat in
  entriphy/kl2_lv (docs/research.md).
- **Phase 1, clean-room SDK headers** (2026-12-03): `include/sdk/` grew from 8 near-empty files to 15:
  7 new (`libcdvd.h`, `sifdev.h`, `sif.h`, `sifrpc.h`, `libdev.h`, `libsdr.h`, `deci2.h`) and 7 extended
  (`eetypes.h`, `eeregs.h`, `eestruct.h`, `eekernel.h`, `libdma.h`, `libgraph.h`, `libipu.h`). They declare
  276 macros, 38 types, 70 prototypes and 2 inline functions (script count), each with its evidence in a
  comment, and made 128 TUs compile. How the evidence was found is in docs/toolchain.md ("SDK headers").
  Examples:
  - IPU commands from the words the game stores to `IPU_CMD` (`vtIPU_decode` writes `0x10010000 | dtd << 24`);
  - DECI2 events 1 to 6 from `EventHandler`'s six-entry jump table, whose targets are the cases of
    `src/okanoyo/linux/pdriver.c` in order;
  - `sceDmaEnv` is an opaque 0x14 bytes because `src/take/object.h` puts the next field there;
  - prototypes: argument widths from each library prologue, `sceOpen` variadic because it saves all eight
    argument registers, and `int` where the function leaves a result in `$v0` for its caller; `void` where
    `$v0` holds only a temporary.
- **Phase 1 header audits** (2026-12-04): two independent reviews checked `include/sdk/` against the
  clean-room and evidence rules: one covered `libgraph.h`, `eestruct.h` and `libvu0.h`, the other the
  remaining 12 files. All their findings were applied:
  - what the game never names was removed or made opaque: `tD_CHCR` names only MOD, TTE and STR,
    `sceDmaChan` only `chcr`, `qwc` and `tadr`, `sceCdlFILE` only `lsn` and `size`; `tGS_SMODE2`,
    `sceIpuRGB32` and `sceIpuINDX4` are opaque;
  - parameter names are neutral, and splits that retail shows only as sums are labeled inferences
    (T_MODE CLKS/CUE, SCE_WRONLY/TRUNC, SCECdErNO/ABRT);
  - every remaining value cites a retail function or address.

  One value was wrong: `SCE_GS_ZNOUSE` is 0, not 1 (`EffBuffClear`, `DrawClipZone` and `nkGsInitFF` store
  or pass 0 where the source names it; evidence comment in `include/sdk/libgraph.h`). The fix made
  `kitInitAlphaPlane` (from 26 differing words) and `nkGsInitFF` (from 2) EXACT, took `DrawClipZone` from 120
  to 2 differing words and `EffBuffClear` from 135 to 2, and changed no other function
  (`check --all --json` before and after, compared per function; the same in an LF clone).
- **`qword` is signed** (measured in Phase 1; the audit found more functions depend on it now, and the
  conclusion holds): with `unsigned int` instead of `int` in `include/sdk/eetypes.h`, 6 EXACT
  functions differ (`hr_mv_onvram`, `hr_pmes_waku_draw`, `hr_skip_drawM`, `hr_pfade_drawN`, `nkDecodeData`,
  `hr_pmes_kas_drawS`), `nkStageInit1` (ERROR either way) goes from 0 to 178 differing words, and nothing improves
  (`check --all --json` both ways, compared per function).
- **Hardware registers are volatile** (measured): `kitPacketKickPath3` went from DIFFER (42 words) to EXACT
  once `D2_CHCR` and its neighbours in `include/sdk/eeregs.h` were volatile pointers: retail reloads
  `D2_CHCR` on every pass of its wait loop (`tools/kl2.py asm kitPacketKickPath3`).
- **One address, two TUs, resolved in Phase 2C**: `kitInitEffectBufAll` was defined in both
  `src/hoshino/kit/kitoutlinefunc.c` and `kitoutlineprog.c`, both EXACT at 0x0021E768. The map places it
  right after `kitPacketDump` and before `kitoutlineprog.c`'s other functions, in that file's order, while
  `kitoutlinefunc.c` defined its copy before `kitPacketDump`; Phase 2C removed that copy (`a40f144`).
- **Line endings, resolved in Phase 2** (measured): with `core.autocrlf=true` a Windows checkout got CRLF,
  and GCC 2.9 rejects a backslash before CRLF ("stray '\' in program"), so the 8 sources with such
  continuations failed there: `src/harada/hr_mapdr.c`, `src/kazuya/bios.c`, `src/nakano/map00.c`,
  `src/take/berny.c`, `hotaru.c`, `kurosuke.c`, `ndhit.c` and `object.c`. `.gitattributes` now checks out
  `*.c`, `*.cc` and `*.h` with LF everywhere (docs/toolchain.md, "Line endings"); the repository already
  stored LF, so no content changed. Validated on 2026-12-04: in a fresh clone made on Windows with
  `core.autocrlf=true`, as in this tree, `git ls-files --eol` shows `i/lf w/lf` for all 417 non-empty such
  files, and the 8 TUs compile there with the same result for each of their 182 functions as in the tree
  `check --all` measured from WSL (`check --json`, compared by script). The 119 EXACT functions it
  unblocked were audited before recording (no inline asm, no duplicate address, one map entry each, at
  the address matched). `hotaru.c`, `kurosuke.c` and `object.c` imply two `.text` bases each, as
  `objkazd.c` does, so they are not TU matches (Maintainer decisions).
- **Phase 2, Demo Disc 2.3 identified and parsed** (2026-12-04): the disc is "PlayStation 2 Demo Disc
  Version 2.3 (USA)", volume `SCUS_97155`, created 2001-07-19 (retail: 2001-05-29), boot `SCUS_971.55`.
  Klonoa 2 is in `/KLONOA2/`: `MAIN.ELF`, 17,521,894 bytes, SHA-1 `a3bb363a7b97f4f0bb4059b0d55dd38ca2a27082`,
  the same ELF `entriphy/kl2_lv` targets (docs/research.md), with `.mdebug` symbols; and `M/KL2.IRX`,
  143,777 bytes, SHA-1 `937da1f8743a1b5f65dbe07bb97f921f52961c0a`, which differs from retail's (145,640
  bytes). ccc v2.1's `stdump` reads it (docs/research.md): 7,374 functions, 572 source files, 2,722
  globals, with types, statics, locals and each file's command-line path. Everything extracted stays in
  the ignored `local/demo/`. The disc was made after retail's, but nothing here shows whether its build is
  older or newer; it is treated as a separate build, not as retail.
- **Phase 2, demo-to-retail function alignment** (`tools/kl2.py demo-align`, `tools/kl2lib/demo.py`;
  measured with the map at `165dea2`, before the Phase 2 renames): unique names in both, kept in address order (longest increasing
  run), then gaps filled by unique names, then by unique masked code (jump targets and 16-bit address
  immediates cleared), then by equal gap sizes. 4,423 of retail's 7,962 functions pair with a demo
  function: 3,778 by name, 86 by name in a gap, 372 by code, 187 by order. 2,950 of the pairs have the same
  masked code. 3,875 agree on the name, 104 disagree, and 444 are `func_XXXXXXXX` in the map (327 of them
  with the same masked code). With the map at the end of Phase 2: 4,429 pairs, 2,951 with the same masked
  code, 91 disagreements, 449 `func_XXXXXXXX` (330 with the same masked code); Phase 2C below. The tool
  writes one row per retail function to the ignored `local/demo/corr.tsv`; it reproduced the session's
  first table byte for byte with that map. A pairing is only a lead: every map change in Phase 2 was decided on
  retail bytes (callers' `jal` targets, data references) and measured with `check --all --json`.
- **Phase 2, tail-call thunks** (measured): of `freemem`'s 132 map entries, `sceVu0OuterProduct`'s 8,
  `sceVu0CopyVector`'s 4 and `sceVu0UnitMatrix`'s 3, one each is the body (0x001D3560, 0x00304B78,
  0x00304DA8, 0x00304E20) and the other 143 start with `j <body>; nop`. Every checked caller in `src/`
  calls the body. The thunks are now `func_XXXXXXXX`. The demo names them `ntl::allocator<T>::deallocate`
  and `abVu0OuterProduct`, C++ inline functions emitted per TU (auxiliary); those names were not applied,
  because thunks of one target have identical bytes and a wrong `T` could still match. Gain: 46 EXACT.
- **Phase 2, `pDma`** (measured): retail encodes 0x00398BC8 for `pDma` (66 references) and 0x00398BE4 for
  `pDma+0x1C`; `DMAPTR` (`src/take/object.h`) is 0x38 bytes and 0x00398BC8 + 0x38 is `Scr`. The map entry
  moved from 0x00398BD8 (size 0x28) to 0x00398BC8 (size 0x38); the demo declares a global `DMAPTR` of 56
  bytes (auxiliary). Gain: 21 EXACT. `DrawClipZone` went from DIFFER 2w to ERROR with 0 differing words:
  its only `.bss` static, `TmpIVector.18`, is zero and nothing confirms its place (ERROR outranks DIFFER).
- **Phase 2, names corrected in the map** (each from a retail `jal` or data reference to that address;
  the demo agrees where it covers it): `OkEXcnt`, `OkDebEXcnt` and `OkDebEXId` had two addresses each, and
  the second copies became `func_001CF988`, `D_3FBB70` and `D_3FBB74` (the last two are `OkDebHTcnt` and
  `OkDebKLcnt` since Phase 2C, from the demo's `OkZakoInitArea`);
  18 renames, such as `hr_take_motion_pause` to `hr_take_motionPause`, `SndMainBuffer` to `SndPacket`,
  C++-qualified names that the demo defines as free functions (`abSetExplosion`, `abKazdSet`) and
  file-prefixed data (`OKZFK00.OkReBalloon` to `OkReBalloon`); 5 additions (`cb_stack`, `KZOFFX`,
  `KZOFFY`, `D_3FB93C`, `D_3FAD70`); and `pt_cam_lrspd1` and `hr_Envelope1vert`, spelled as the sources
  and the demo spell them. Details are in the commit messages (`git log -- tools/symbol_addrs_all.txt`).
  Gain, with the source fixes below: 38 EXACT.
- **Phase 2, where a file defines its data** (technique): GCC emits a variable and its stab where it is
  defined, and the linker places each object's `.sdata` as one block. When a file's functions disagree on
  where its section sits, compare the order of retail's data with the demo's stabs: a global whose stab
  follows the last function was defined after the functions. This moved the globals of
  `src/harada/hr_main.c` (19 EXACT), `src/okanoyo/okprofile.c` (5, the Phase 0 near miss: the first
  hypothesis held) and `src/harada/hr_vpa.c` (2) to the end of their files, in their order. In
  `hr_pall.c` and `object.c` the same move gained nothing (Near misses); `h_gamesnd.c` needed declarations
  first, added in Phase 2C (Findings, "Phase 2C, data-layout fixes").
- **Phase 2, other source fixes**: `MenuGbl` is `static` in `src/take/t_menu.c`, as in the other menu files
  and in the demo (2 EXACT); `src/nakano/game.c` called `nkKeyframePlay`, which nothing defines, and now
  calls `nkKeyFramePlay`, which retail `GameMain` calls (1 EXACT); `hr_main.c`'s `"hrp"` is `"/hrp"`, as
  retail holds it at 0x003FA3A8.
- **Phase 2, two static pairs recorded with pins**: `src/abe/sample.c` and `src/take/t_sample.c` each
  define static `SampleInit` and `SampleMain`, and the map has both names twice. Pinned, each file is EXACT
  only at its own pair (0x00101228/0x001013E0 and 0x00216CF0/0x00216DF8) and differs in 109 to 113 words
  crossed; the demo lists them as statics of those files in the same order. `check --all` reported them
  ERROR for the repeated names until Phase 2C's layout rule (below); `verify` pins the recorded addresses.
- **`KZOFFX` and `KZOFFY` are 0 in retail** (measured): 12 `bios.c` functions read them at 0x003FAD78 and
  0x003FAD7C, where retail holds 0 in both words, while `src/kazuya/cvar.c` initializes them to 0x6C00 and
  0x7900. No checked function covers `cvar.c`'s data yet, so the source is unchanged.
- **Phase 2C, the last three TUs** (2026-12-04; the Phase 2C request asked for them, without stubs):
  - `src/hoshino/h_init.c`: retail reboots the IOP with `cdrom0:\M\IOPRP213.IMG;1` (0x003EB798). The
    reboot call now sits under `RETAIL`, like the module list next to it, with the `cdrom0:` device, and
    `include/sdk/sifdev.h` defines `IOP_IMAGE_FILE` from that string. Its 4 functions are EXACT.
  - `src/abe/ab_util.cc`: `CMatrix`'s operators are declared as the demo's stabs list them; a `-gstabs+`
    probe of the declaration reproduces the demo's class stab apart from type numbers. The TU defines no
    function.
  - `src/nakano/cpad.cc`: clean-room `include/sdk/libpad.h` (C linkage; arguments from the retail
    callers) and `include/sdk/cmath` (newlib's `math.h`, docs/toolchain.md), and the data tables'
    retail values. 14 of 16 functions are EXACT (Near misses).
- **Phase 2C, C++ code generation** (measured in `cpad.cc`): newlib's `(f32)M_PI` and `(f32)M_TWOPI`
  give the exact float pi (0x40490FDB) and 2 pi that retail's `.lit4` holds, where `M_PIf` is 0x40490FD8.
  A `const int &` parameter of an inline member, as the demo's stabs give `CBasicPad::Setup`, keeps the
  caller's loop from being strength-reduced, as in retail.
- **Phase 2C, statics resolved by layout** (checker, `a8c419e`, 3 tests; docs/matching.md): where no
  function of a section has a unique name, the placement that keeps most of them at their distances in
  the object gives the section's base. The two static `SampleInit`/`SampleMain` pairs are EXACT in
  `check --all` now, not only through `verify`'s pins.
- **Phase 2C, map recovery** (each batch decided on retail bytes and measured with `check --all --json`;
  the evidence of each name is in its commit message, `git log -- tools/symbol_addrs_all.txt`):
  - functions: 98 game and 85 library functions that `demo-align` pairs on identical masked code with
    agreeing callers and callees, 23 per-file copies of shared inline, template and static functions,
    38 names that disagreed with the demo, and 26 functions that data tables point at;
  - data: `modules` renamed `LoadModuleList`; 9 `{Init, Main}` handler tables and `hrPtFuncTbl`; `hG`
    moved to 0x0040E9D0, where retail's `hInit` clears 0x5D0 bytes; 12 VU microcode labels; `klspd`,
    `klposb`, `OkDebHTcnt`, `OkDebKLcnt`, `mfifo_base` and `nkMeterWork`; the shifted `.sbss` copy removed
    (Map errors);
  - not applied: names whose only evidence is order or masked code (thunks, trivial functions, repeated
    sequences), a duplicate copy (`DrawObjTest`) that would make its callers ambiguous, and names that
    are unsafe for the map (operators, spaces);
  - `demo-align` after Phase 2C: 4,429 pairs, 2,951 with the same masked code, 58 disagreements (91
    before), 216 `func_XXXXXXXX` with a demo name (449 before; 120 with the same masked code).
- **Phase 2C, evidence techniques**: a function-pointer table names a function when the demo's table holds
  the demo function in the same slot; a per-file copy of a shared function takes the name its demo file
  gives it, when its neighbours pair with that file; each object's small data keeps the link order of
  `.text` (`h_cdvd.c`, `h_game.c`, `h_gamehall.c`, `h_gamesnd.c`, `h_sound.c` and `h_str.c` items follow
  their files' order), so a block between two files' items belongs to a file between them; every VU
  microcode label in `.vudata` starts with a DMA tag that points at the label plus 0x10.
- **Phase 2C, the 0x003FA830 block** (retail bytes; inference where marked): retail's `.sdata` holds
  `h_cdvd.c`'s `cD` and `cQ` from 0x003FA808, `h_game.c`'s `gD`, `h_gamehall.c`'s `cH`, `h_gamesnd.c`'s
  three items up to 0x003FA820, the string `"_TEST"` at 0x003FA828, the block, `h_sound.c`'s `sD` at
  0x003FA83C, then `h_str.c`'s `bD`, `pD` and `aD`. The string is `h_menu.c`'s (inference): no function
  reads it, and the one pointer to it is in a `.data` record at 0x00348990, `{"SOUND TEST", "_TEST", 1,
  0}`, between `h_init.c`'s `LoadModuleList` and `h_menu.c`'s `hMenuFuncTbl`, with the layout the demo's
  stabs give `hMenuMain`'s static `MenuCont`. A probe compiled with the C flags puts such a string, up to
  8 bytes, in `.sdata` with 8-byte alignment, among the file's other definitions in source order, and the
  longer one in read-only data (measured). So the block is defined after `hMenuMain` in `h_menu.c`, or in
  `h_packet.c`, `h_pad.c`, `h_rpc.c` or a file between them that `src/` lacks (inference). It is not
  defined in `h_cdvd.c`, `h_str.c` or `h_init.c`, nor in the demo's `h_gms.c`, a file without functions
  that links before `h_init.c`.
- **Phase 2C, source fixes** (each from retail bytes): `hrAreaInit` and `hrStageEnd` (`hr_main.c`);
  `ObjMain` calls `OkGetKeyDoorOpen`, the map's name for its callee, instead of an undeclared misspelling;
  `h_movie.cc`'s placeholder `hMov_002da2b0` is `func_002DA2B0`; `OkZakoInitArea` clears `OkDebKLcnt` and
  `OkDebHTcnt`, and `src/okanoyo/okmain.c` defines its counters in retail's order (it has no function, so
  the checker does not verify that data). `include/sdk/libgraph.h` and `libcdvd.h` now give their
  functions C linkage under C++ (`a00e31c`): `ab_mfifo.cc` and `h_movie.cc` referenced four mangled names
  that no library defines and the demo's symbol table gives unmangled. The checker demangles names, so it
  could not see this (Maintainer decisions, "C++ names"); `check --all` did not change. `kz_Set_Line`
  (`bios.c`) adds `KZOFFY`, not `KZOFFX`, to its y coordinates, as retail loads 0x003FAD7C for both and
  every other y coordinate in the file does (EXACT, `e881f14`). In `src/harada/hr_mapv.c` (`e5e700f`):
  `MapVConf` points `avt_tbl` at `&hr_avt_tbl[avtcnt - 1]`, not `[avtcnt]`, as retail builds
  `hr_avt_tbl - 0x10` (0x00334B70) at `MapVConf`+0xC00 and takes that branch only with `avtcnt` 1 or 2
  on a two-entry table (the old index read past it); `MapConfFileWrite`'s first message ends in
  `ok! <NEW>\n` (retail 0x003EA510); `hrPtInit` prints `"-- Fog\n"` (0x003FA4A8); and `pt_menu_x` steps
  `irp` with `++` and `--`, as retail computes the left case from `irp`'s register.
- **Phase 2C, data-layout fixes** (each measured with `check --all --json`; no other function changed):
  - **8-byte handler tables are in `.data`** (measured): under `-G8` the pinned compiler puts an 8-byte
    array declared with its size (`s32 (*tbl[2])()`) in `.sdata`, and one sized by its initializer
    (`s32 (*tbl[])()`) in `.data`, unless a declaration with the size is in scope (a probe compiled
    with the C flags). The map places all 15 `{Init, Main}` tables that `src/` declared `[2]` in
    retail's `.data` (0x00331900 to 0x003DBC14). Declared unsized in `hr_mapv.c` and `hr_mapv.h`, as
    `src/take` already writes its tables, `hrMapVFuncTbl` and `HrPtFuncTbl` moved there: `hrGetMapBuf`
    and `pri_chk_vecmat` are EXACT and `MapvInit` differs in 1 word instead of 4 (`4b257e6`); it is
    EXACT since `e5e700f` (below). The other 13 are still declared `[2]` (`abFuncTbl`, `abMenuFuncTbl`,
    `abFiretestFuncTbl`, `abSampleFuncTbl`, `hrFuncTbl`, `hrMenuFuncTbl`, `hrVpoVFuncTbl`, `HFuncTbl`,
    `hMenuFuncTbl`, `hTestFuncTbl`, `MapVFuncTbl`, `MenuFuncTbl`, `nkFuncTbl`): unsizing them all moved
    no checked function, so they were left for when their files are worked on.
  - **`h_gamesnd.c` defines its SE tables after its functions** (`3bb1bb2`): the demo's stabs list `SeGrp`,
    `seGrp`, `SeObj`, `seObj`, `SeVoice` and `seVo` after the file's last function, and retail's 0x40
    bytes between `EnvSE` and `SeGrp` are `hSeInitGrp`'s static `list` (0x00346DE0, the map's
    `hSeInitGrp__list`), which GCC emits with its function. With the six moved to the end of the file and
    declared in `h_gamesnd.h`, `hSeInitGrp`, `hSeEnvKeyOn` and `hSeEnvStart` are EXACT.
- **Phase 2C, `hr_mapv.c`'s placeholders decompiled** (`e5e700f`; code from retail, locals and types from
  the demo's stabs): `pt_camera_menu` (976 bytes), `hr_initclut2` (336) and `hr_clutsp2` (440) had 8-byte
  `// TODO` bodies. With them and the source fixes above, the file is 48 of 48 EXACT (34 at `3bb1bb2`).
  - `pt_camera_menu`: its `name[]` initializer (`.rodata` 0x003EA5F8, pointers to the `.sdata` strings
    "PIA", "IPA", "PAI" and "IAP") and its three jump tables are the 0xB0 bytes that made the later
    functions place `.rodata` elsewhere. The demo's line table puts all of `mv` on one line; of the forms
    tried, only `mv = 0; if (kpd0->lvl & 0xC) { mv++; }` (or `mv |= 1`) matches, while `mv = 1`, if/else,
    the ternary and `!= 0` give `movz` or `sltu`.
  - `hr_initclut2`: the CLUT case is the `else` of `if (psm != SCE_GS_PSMCT32 || rrw > 16)`, which gives
    retail's rolled loop and the order of its tests.
  - `hr_clutsp2`: with its colour bytes written as byte loads, `((u8 *)rgba)[k]`, the instructions were
    retail's and 20 words differed in register allocation; written as `*rgba & 0xFF`,
    `(*rgba >> 8) & 0xFF` and so on, it matches (docs/toolchain.md, "Compiler"). Its packet header is the
    demo's `ATR_CLUTSP2`, 0x30 bytes, added to `hr_mapv.h`.
  - `hrPtMain` (2,636 bytes) is EXACT only with every placeholder at its real size: with `pt_camera_menu`
    decompiled and the other two still 8 bytes, it was 2,640 bytes and 297 words differed, from one more
    `nop` (docs/toolchain.md, "Compiler"; the audit found it depends on the assembler's input before
    the function, not only on the function's offset).
- **Phase 2C, map names from the C# port** (inference): some map names look like the Phantasy Reverie
  Series port's, not the original's, for example `key_data_top_index` (an index where the C code has a
  pointer, now `key_data_top`) and class-qualified names the demo defines as free functions. Such names
  among the 58 remaining disagreements need that evidence (Phase 2B).
- **Independent audit of Phases 0 to 2C** (2026-12-04, `55017db` to `0370e8e`): baseline reproduced in a
  clean worktree (every number of the Phase 2C column, 86 tests). No critical finding and no false EXACT:
  the ledger equals the EXACT functions without inline asm, address by address. Fixed, each in its own
  commit, with a test where the tools changed:
  - checker (`e4dd05e`): padding after a function must be shorter than 8 bytes, not 16; two functions of
    one TU resolving to one address are ERROR; a reference to a section the object does not load is
    ERROR; `--record` refuses an address the map does not name for the function, or one another source
    holds; the ledger rejects a function listed twice; `verify` fails an entry the map no longer names;
    `check --all` reports what a link would reject (docs/matching.md). None changed a function's status;
  - `src/nakano/objklo0.c` (`2020bce`): `SetKlonoaMode` was `static`, but retail calls it from
    `hr_ptback_klo` (0x0010FA94) and from 0x00153680; the link report found it;
  - `include/sdk/` (`b9ae501`, `27a422e`): `libdma.h`, `libipu.h` and `eekernel.h` declare C linkage under
    C++ (the demo's symbol table names those functions unmangled), and `libpad.h` uses neutral parameter
    names;
  - map (`77d3cd5`, `0a44c8d`): 75 function starts retail's bytes show (22 targets of `.data` function
    tables after a `jr ra`, 53 after a `j` thunk followed by code), none inside a ledger function; and
    0x001CF990, named `OkEXId`, reads `OkDebKLcnt` (`jr ra; lw v0, -0x24FC(gp)`), so it is
    `func_001CF990` again;
  - repository (`4e705dc`, `0370e8e`): Python, TSV and map files are LF on every platform, the disc's
    other files are ignored, and `check` now writes the `.i`/`.ii` files it reports.

  Recorded, not fixed (Open decisions, docs/matching.md "Known limits"):
  - 113 ledger entries rest on placements proven only by distances (for example the `.sbss` of
    `hr_pread.c`, `hr_preak.c` and `hr_pream.c`); `nkSetMatrix` is confirmed only through items a DIFFER
    sibling uses;
  - about 110 more function-start candidates, after tail calls (for example in `kzWM_Draw_VpmModel` at
    0x00189A08), each needing a manual check;
  - 7 function names have two map addresses within one source file, against the demo (for example
    `OkKloDistCheckY`), and 28 names recovered in Phase 2C rest on position or order alone;
  - `hrPtMain`'s extra `nop` (Phase 2C above) depends on the assembler input before the function: with
    `.p2align 2` directives that move no code, it appears for 9 of 161 counts, in a pattern that repeats
    every 59, and two offsets that are both multiples of 32 give different sizes
    (`local/audit/src-mapv/`, not committed);
  - `h_init.c` compiles only with `-DRETAIL`: its other branch uses `IOP_IMAGE_file`, which
    `include/sdk/sifdev.h` does not define (it defines `IOP_IMAGE_FILE`);
  - the size of `PsfxWorkBuff` does not fit retail's spacing. Wave 6 corrected `texdeb`. The map has a malformed
    `pi/2 = 0x00520000` entry (data only; no function metric changes);
  - `demo-align` stays auxiliary: its masking also clears `li` constants and load/store offsets, its
    "agree" count includes spelling variants, and its "order" pairs are often wrong. After the audit it
    pairs 4,472 of 8,037 functions;
  - two commits of Phase 1 carry a personal author identity (`73be313`, `2d67e6e`); history is not
    rewritten.

- **Closing the audit** (2026-12-04, `de90378` to `435cbc3`; Maintainer decisions, "Audit decisions"):
  - **Data placement** (`bc4d88e`): a TU section none of whose items is confirmed by a non-zero byte or a
    pointer makes its EXACT functions ERROR, whatever the number of items, unless the map names one of the
    items there or, for two or more items, a map symbol of exactly the section's size starts there
    (docs/matching.md). Of the audit's 113 distances-only entries, the 107 of `hr_pread.c`, `hr_preak.c` and
    `hr_pream.c` stay: upstream's map (2024, `e61dc15`) has `HR_PREAD`, `HR_PREAK` and `HR_PREAM` at their
    `.sbss` bases, sized 0x3C, 0x2C and 0x1C like the objects' sections. The other six left the ledger
    (Near misses): `hrMapFileRead` and `hrPtMain` (`hr_mapv.c` `.bss` at 0x003FCA70), `nkGsDrawFF` and
    `nkGsInitFF` (`gssub.c` `.data` at 0x0036E530, the globals `nkScr` and `nkff`, which the map lacks),
    `nkDrawHitModel` (`map01.c` `.sbss` at 0x003FC488) and `nkSetMatrix` (`menu.c` `.bss` at 0x00639770,
    kept until now only by items its DIFFER sibling `MenuInit` uses). Their code is still byte-identical;
    what is unproven is that the file's own statics sit where the code points. Auxiliary, not proof:
    `hr_mapv.c`'s `.bss` fills exactly the map's gap between `MenuGbl` (0x003FCA60, 0x10) and `hatrot`
    (0x003FCD20), and `map01.c`'s the gap between `lgtLwd` and `MapVMenu`. A first version that let any
    covering map symbol confirm a single item made `hMovInit` (`mV`) and `ReadFile` (`sim_fname`) EXACT;
    it was rejected, as those names are the open decisions below;
  - **Map** (`af07057`, `435cbc3`): the audit's 28 position-only names (13 `CObjwork<...>::CopyToSPAD`,
    5 `CGifPacket::SendFromSPAD`, 6 `CObjectManager<...>::DrEff`, `abEraseObjwork<_objwork>`,
    `CObjwork<CParticlePoolA::CMonitor>::Search`, `OkVpoInit` and `GimDraw`) are `func_XXXXXXXX` again: no
    data word points at any of them, 16 have no caller, and the others are called only by unnamed
    functions or, for `Search`, by a caller whose demo copy never calls it. 248 function starts were
    added by a criterion stated in `435cbc3` (aligned; after `jr ra` or `j` and its delay slot; no branch
    of the container crossing it; a prologue, or reached from outside by `jal`, `j`, a `.data` word, or a
    `lui`/`addiu` address that is then stored, called or passed). 8 candidates stay out, unresolved
    (listed there). No added start falls inside a ledger function. `demo-align` now pairs 4,626 of 8,285
    functions;
  - **Sources**: the 13 handler tables are declared unsized (`901d4ea`), so they leave `.sdata` as retail
    has them in `.data`; no function changed. `CBasicPad::Open` and `SetPressureMode` take `const` as the
    demo's symbol table spells them (`9466ba8`), and their ledger lines were re-recorded;
  - **SDK headers** (`5ab65d0`): parameters are named by position, as in `libpad.h` (docs/toolchain.md);
  - **Tools** (`4bf7cd6`): `tools/kl2.py compare OLD NEW` lists, per function, what changed between two
    `check --all --json` reports. The audit's `run_all.sh` is only the documented command sequence, so it
    stays local;
  - **History**: the 9 audit commits were pushed after a check of identities and content; the two Phase 1
    commits with a personal identity stayed as published until the identity rewrite of 2026-12-05
    (Maintainer decisions).

- **Phase 2B, Phantasy Reverie Series** (2026-12-05, uncommitted over `94207fa`; build and procedure in
  docs/research.md). Classes: *retail* (retail bytes prove it), *probable* (demo or port plus retail
  structure), *hypothesis*, *port-divergent*, *insufficient*. Every change below was measured with
  `check --all --json` and `compare`:
  - **Tool**: `tools/kl2.py prs-align` (`tools/kl2lib/prs.py`, 3 tests) indexes ILSpy's C# output
    into the ignored `local/prs/index.tsv`: 41,858 declarations, 4,929 named in the demo, 5,253 in the
    map, 3,795 attributed to a demo file by their neighbours (`near_file`) (207 of the demo names were
    false, corrected by the audit below);
  - **Missing float prototypes** (retail; the largest gain): without a prototype, C passes a `float`
    argument as `double` and reads a result as `int`. Retail's `sceVu0DivVector`, `DivVectorXYZ`,
    `ScaleVector`, `ScaleVectorXYZ`, `RotMatrixX/Y/Z` and `ViewScreenMatrix` read single floats from
    `$f12` (and `$f13`-`$f19` and the stack) and set no `$v0`; `sceVu0InnerProduct` returns in `$f0`.
    Prototypes in `include/sdk/libvu0.h` took EXACT without inline asm from 1,654 to 1,727 and lost none. A scan of all C TUs
    with `-Wimplicit-function-declaration` (191 undeclared names) against retail's float registers
    found the game functions with the same fault: `raycrs.h`, `camera.h`, `objklo0.h` and
    `okanoyo/init.h` were not included where they are used, and `OkGetDistanceXYZ`, `NoriHitCheck4X`,
    `OkZakoDefScale`, `OkBallonDefScale` (now in `okzbios.h`, return types from retail's `$f0`) and
    `nkObjPolyHit` (local `extern`, as its file `hpobj.c` has no TU) had no declaration: 12 more EXACT.
    `AxisInterPolate` stays undeclared in `motsys.c`, where the source records that the original file
    called it undeclared (declaring it loses `InterPolateMatrix`);
  - **`hr_pall.c`** (retail): `hrPtDataLoad` appends `"u.bin"` (retail's 8-byte `.sdata` string at
    0x003FA690), and the data definitions follow the last function in retail's `.sdata` order, with
    `hrpt_id` and `hrptm_res` moved here from `hr_pbgm.c`: 13 to 27 of 27 EXACT;
  - **`HITMAPINFO`** (retail; name probable): 0x34 bytes with `u32 *index_top` at 0x30 (the port's name;
    `HitBlocksList` at `HitMapInfo` + 0x38 and the `.bss` fit give the size). With the prototypes above,
    `raycrs.c` went from 8 to 20 EXACT, 10 of them through inline asm;
  - **`abStageInitA`** (retail): stores 0 to `MfifoOn` before `abGimInit()`. EXACT;
  - **`hCdInit`** (retail): `HEADPACK.BIN`'s entry 1 is the 86 x 12-byte BGM table and entry 2 the
    1,060 x 8-byte PPT table, so `BgmTable` takes `GetFHMAddress(buff, 1) + 1` and `PptTable` entry 2;
    the source had them swapped. 3 to 1 differing word; the last is `FileData`'s place (Blockers);
  - **`KZOFFX`, `KZOFFY`** (retail): retail holds 0; `func_00175AD0`, the only writer (the port's
    `kzSetColorSystem`, probable), sets 0x6C00 and 0x7900 or 0x7A00 at run time (GS 12.4 origins:
    2048 - 320, - 112, - 96). The initializers are now 0; no function changed;
  - **Map** (21 renames in both files, no metric change): demo names on retail evidence for duplicates
    and misplacements: `OkDistCheckY`/`XZ` (0x001DE0B8/0x001DE0F8, 3-argument bodies; the 2-argument
    `OkKloDistCheck*` follow), `OkInitBalloonHitDead2` (0x001E0020), `htZObakeNull` (0x0015F950, slot 0
    of `ObjZObakeTbl`, spelled `ObjZObakaTbl` before), `htB2_EffWaveAttack` (0x001225A8, slot 0 of
    `ObjB2_EffTbl`), `htCheckNormal` (0x0012A000, where the map had the port's `htNormalVectorFromPos3`),
    `OkHTcnt` and `OkKLcnt` (0x001CF988/0x001CF990 return `OkDebHTcnt` and `OkDebKLcnt`), `KumoDraw`
    (0x002182E0, by callees), and `func_001D3E00` (the map's `_okDraw2DLine` is 0x270 bytes in the demo
    and cannot fit this 24-byte body). Port qualifiers dropped where retail has C callers and the demo a
    free function: 7 `AbFunc::` names, `VIKING::nkBalloonHit`, and `BRIDGE_B7::ObjMain`/`ObjDraw`
    (`bridge_b7.c`'s statics `ObjMain`/`DrawObj`);
  - **Answered from the brief** (no change): `OkDebEXId`, `OkDPSTcnt` and the counter family are
    `okmain.c`'s, in the current order (probable); `OkDebEXId` is a bitmask of up to 7 items; retail has
    no `OkEXId` getter (port-divergent). `hrse_pack`, `hr_resFg` and `hr_resSV` are `hr_main.c`'s, already
    matched (probable). `profileFlag` is spelled `profileflag` by both the demo and the port (probable).
    The port adds no struct field names: the 106 padding fields are the demo's; `TEXINFO`, `HR_ECONT`,
    `HR_CALL` + 0x390, `tOBJECT2` + 4 and `HR_OBJW` + 0xDC are already as retail shows. The port has no
    C++ mangling and inlines the 0x003FA830 tables, so it answers neither linkage nor that block's TU;
    the demo's linkage supports the existing `extern "C"` blocks (probable). `mV` at 0x003FC0C8 is the
    port's name and the map's likely came from it (Open decisions). Port order for `kazuya` data and
    `hr_obcdata` contradicts retail addresses (port-divergent);
  - **Retail structure found, not applied** (Open decisions): unreached function starts at 0x0016CFB0
    and 0x0016CFD0 (the demo's `hSndMute`) inside `hSndFadeInAll`'s span, and at 0x0027AEC0, 0x0027AEE0
    and 0x0027AEE8 in `ab_init.cc`'s tail (byte-identical to mapped copies); the retail constructor list
    at 0x00331918 shows that 0x0025DC88 (`CObjEbWaveA::Initialize`, a duplicate name), 0x0026E480,
    0x002840B8, 0x002AAEE8 and 0x002FCE58 are static initializers; `randMT` exists twice (0x002DB760,
    unnamed, has the size of the demo's `randMT::generateMT`; `randmt.cc` matches 0x002FD518); `htB7BitAttack2`..`5` and
    the `htHitCheckReflect2`/`htDeleteHtZako` pair look shifted by one (order and callees, probable).

- **Audit of Phase 2B** (2026-12-05, over `d3277b3`; scripts, reports and the port-name selection in the
  ignored `local/audit2b/`). Every Phase 2B number was reproduced at `d3277b3` (`verify` 1,739 of 1,739;
  `progress` 330,648 bytes; 188 of 188 TUs; 236 DIFFER, 14 ERROR; 106 tests), and its 104 new ledger
  lines agree with `check --all --json` (EXACT, no inline asm, same name, address and size). Checked on
  retail (`tools/kl2.py asm`): the `libvu0` functions read `$f12` (`ViewScreenMatrix` `$f12`-`$f19` and the
  stack) and `sceVu0InnerProduct` ends with `mtc1 $v0, $f0`; `KZOFFX`/`KZOFFY` hold 0; `hrpt_id` and
  `hrptm_res` sit between `hrpt_deb` and `hrpt_patch` in `hr_pall.c`'s block; `InterPolateMatrix` calls
  `fptodp` on `Weight` before `jal AxisInterPolate` (0x0020C210), so the original caller had no
  prototype and leaving it undeclared is retail-proven. Found and fixed:
  - **`prs-align` precision** (medium): the demo file was matched by name alone, so struct fields, enum
    values and types took the file of a global with the same name (`hEvTBODY.Rot` and `PsfxMODEL.Rot`
    took `take/view.c`). Only static members (the port's functions and globals) take one now; 4,722 demo
    names instead of 4,929, and 3,782 `near_file` instead of 3,795. One test; the index is the same on
    two runs. `near_file` stays a separate column, an inference from order, and nothing reads it as an
    attribution;
  - **report wording** (low): "24 cases" was the inline-asm EXACT functions of the recorded TUs (15 are
    new overall); the five static initializers were listed under six names; 0x002DB760 was mapped, only
    unnamed, and its tie to the demo's copy is its size. Corrected above.
  - **Name provenance** (maintainer decision of 2026-12-05). Three classes: *original* (the demo's debug
    symbols, or other historical evidence), *port, confirmed* (a Phantasy Reverie Series name whose
    function or datum retail confirms independently: a delegate-table slot of a table other slots
    identify, a named retail caller that calls it where the port's twin calls the name, a complete callee
    sequence of at least 3, or the body itself), and *hypothesis* (anything else, not applied). A port
    name is not proven original. No qualifier, namespace or signature from the port was applied;
  - **Port names applied** (*port, confirmed*): `kzSetColorSystem` (0x00175AD0; stores `mode`, 0x6C00 and
    0x7900/0x7A00 to `kz_colsys_mode`, `KZOFFX`, `KZOFFY`; the port's extra `sceGsResetGraph` call is
    port-divergent), `OkSetKeyUsedID` (0x001D3E00; `okitemKeyusedflag |= 1 << id`, word for word),
    `htNormalVectorFromPos3` (0x00129E70; the unit cross product of `p0 - p1` and `p0 - p2` into `a0`; the
    port's body is empty), `hMovSync` (0x002DA058; returns `mV->cdStat`, + 0x20), `hMovRun` (0x002DA1B0;
    returns -1 or the frame), `hMovRunTest` (0x002DA2B0; calls `hMovStart` and loops on `hMovRun`, and
    `h_test.c` tests its -1), the data `kzClearEventTbl` (0x0034C2C8, 0x80 bytes: 32 words, each the
    map's `kz_Clr_Event_*` in the port's order), `mV` (map unchanged; `h_movie.cc`'s `mD` renamed),
    `hSndFadeInSE` (below), and 58 handlers from `local/audit2b/port_selection.txt`: 39 by table slot, 9
    by a retail caller, 10 by complete callees (3 to 18), three of them checked by hand against the
    port's body (`htArea2702Init`, `OkGumScaleset`, `kzTD_Draw_PressStart`). `ObjB7BitTbl` (0x00337248)
    has 24 slots, as the port's table, with `htB7BitWait` in slots 2 and 4 in both: the map's
    `htB7BitAttack3`..`5` were shifted by one (an upstream Ghidra export), so 5 renames, and 7 more slots
    named. The other 85 candidates (partial or 2-of-2 callees, or order only) stay hypotheses;
  - **Original names applied**: `hrStageDecode` (0x00103508, the demo's name; the ledger line replaced by
    `check --record`, which already keeps one line when a function of the same file is renamed; no tool
    change), `profileflag` (0x003FBC90, demo and port agree), `hSndMute` (0x0016CFD0, below);
  - **Function starts without references**: the closing's criterion (`435cbc3`, applied by hand, no tool
    encodes it) asked for a prologue or an outside reference. Revised: a start that nothing reaches is
    accepted when the code before it ends with `jr ra` or `j` and its delay slot (plus alignment padding),
    it is 8-byte aligned, no control flow crosses it, its body is complete (ends in `jr ra` or a tail `j`
    with its delay slot) and a second, independent fact identifies it: a byte-identical mapped function,
    or a demo or port function with the same behaviour. An EXACT result is never that fact. Accepted:
    0x0016CFB0 (`hSndFadeInSE`: `fadeFlag = 4`, `fadeCnt = 0`, `fadeMax = frame`, as the port's body;
    retail had it inside `hSndFadeInAll`'s span) and 0x0016CFD0 (`hSndMute`: `sD->Mute = 1`, 16 bytes,
    the demo's 16-byte `hSndMute()`, the port's body), and in `func_0027AE20`'s tail 0x0027AEC0
    (byte-identical to `CGifPacket::Init` at 0x0025E0B8), 0x0027AEE0 (`j abRotTransPers`) and 0x0027AEE8
    (`j sceVu0OuterProduct`), thunks of the same form as the mapped `abVu0RotTransPers` (0x0025E0D8): an
    out-of-line copy of an inline function, named `func_XXXXXXXX` because a second map entry under the
    same name would add an ambiguity the evidence does not need. Rejected as starts: the padding words
    before each, which are not code;
  - **Static initializers**: retail's `__sn_cpp_structors` (0x0033191C, 0x14 entries) lists them. The five
    the map named as members (`CObjEbWaveA::Initialize` a second time at 0x0025DC88,
    `CGateManager::ctor` 0x0026E480, `AbJigenA::__static` 0x002840B8, `PtEffectManager::__static`
    0x002AAEE8, `randMT::ctor` 0x002FCE58) are now `func_XXXXXXXX`: this toolchain names an initializer
    `_GLOBAL_$I$<first global function of the TU>` (`ab_enemywave_a.cc` gives `_GLOBAL_$I$main2__Fv`),
    and no original TU's first function is known, so the suffix cannot be shown. The list's other entries
    keep upstream's names (`__unk_ctor0`..`2`, `<file>__ctor`, `func_XXXXXXXX`); its 20th word is
    `reg_frame`. `func_002DB760` and `randMT::generateMT` (0x002FD518) are two different bodies (frames of
    0x20 and 0x10 bytes, other tables); the first has the size of the demo's `generateMT` (452 bytes),
    which does not attribute it, so it stays unnamed;
  - **Blockers re-read** (0x003FA830 block, `bios.c` tables): no new evidence; unchanged.

- **Phase 3A, local assembly baseline** (2026-12-11, commands and measured layout in docs/toolchain.md).
  - `python3 tools/kl2build.py extract`, `clean`, `build`, `validate` on WSL. A passes. GNU ld's
    0x2FC188 stored bytes equal retail's at offset 0x1000 (`cmp -i 4096 -n $((0x2fc188))`,
    SHA-1 `e7c47daca9d3adcfcdcf35939958e3257d110109` on both slices). The same 0x565A44 bytes
    of memory start at 0x100000. B passes after serializing the stripped ELF metadata.
    `cmp`, `readelf -WhlS`, `wc -c` and `sha1sum` agree on both files, 3,208,684 bytes,
    `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`. Two clean runs give identical SHA-256 lists
    for the 62 split inputs and five outputs (`local/phase3a/run{1,2}.sha256`).
  - 571,329 words assembled, including nops, plus a 16-byte opaque range in .text.
    `readelf -Wr` on text.o counts 41,342 relocations. VU sections, DVP overlays and data
    remain local opaque inputs. No src/ TU participates and no function or byte enters the ledger.
  - `python3 tools/kl2.py verify` re-proves 1,741 of 1,741. `progress` reports 1,741 of 8,290
    and 330,752 of 2,285,324 bytes. `check --all` gives 188 of 188 TUs, 1,807 EXACT (66 inline),
    235 DIFFER, 13 ERROR and no link diagnostics. `compare` on `check --all --json` before and
    after gives 0 changes, and `cmp` agrees. Reports in `local/phase3a/{baseline,final}/`.
    `~/.cache/kl2/venv/bin/python -m pytest tools/tests -rs` went from 107 to 123 passed.
    Tests change real assembly and data inputs, the linker script, raw link, section headers,
    relocation fields, padding and metadata, and reject a reference with a different SHA-1.

- **Phase 3B, stage 3** (2026-12-18, working tree over `ada41f5`). Two clean
  [Gold builds](toolchain.md#stage-3-gold) reproduced the qualified binary. Two
  [stage3 runs](phase3b-plan.md#stage-3-experimental-mixed-link) passed the raw gate
  with the original `drawof.o` providing all 448 bytes. Only byte 0x2c differs from
  stock Gold's mixed ELF (header count 2 to 1). Both independent BFD controls passed A/B.
  `pytest tools/tests -rs` went from 293 to 307 passed, no skips. Both opt-in matrices
  passed. `verify`, `progress` and all 188 objects matched the Phase 3B baseline.
  `compare` found zero changes and `cmp` confirmed identical `check --all --json` reports.

- **Phase 3B, stage 4** (2026-12-18, working tree over `ada41f5`). The
  [private test](toolchain.md#stage-4-private-tests) proved both admission failures
  and the [one-byte causal delta](phase3b-plan.md#stage-4-negative-admission-and-causality)
  at file 0x8eed4. BFD and positive mixed packages passed A/B. The structurally
  valid mutant failed both levels at that byte. The full suite went from 307 to
  353 passes with no skips, plus 12 per corrected Gold executable. Both checker
  modes and all 188 object hashes reproduced. `compare` found zero changes.
  Phase 3A remains operational. No ledger, metric or pilot status changed.

- **Phase 3B, stage 5** (2026-12-18, working tree over `ada41f5`).
  **Rejected. No pilot admitted.** The [independent audit](phase3b-plan.md#stage-5-independent-audit)
  reproduced both build paths twice, all four functions, the two negative
  experiments and the one-byte change. All 2,055 checker rows stayed identical.
  Both suites passed before and after (353 tests and 12 per Gold, zero skips).
  In separate fault tests, stages 3 and 4 reported success even with a missing
  or invalid BFD control package. The [evidence checks](toolchain.md#stage-5-evidence-failure)
  failed at stages 3 and 4. Phase 3A remains the only operational build.

- **Phase 3B, stage 3 reopened** (2026-12-18, working tree over `ada41f5`).
  [Evidence correction](phase3b-plan.md#stage-3-evidence-correction) verified.
  The four stage 3 faults now exit 1 before either link manifest. Both direct
  links and their BFD controls reproduced. `pytest` went from 353 to 379
  passes, plus 12 per Gold, zero skips. Both checker reports, 2,055 results,
  188 objects and 564 saved compiler files including those objects matched.

- **Phase 3B, stage 4 reopened** (2026-12-18, working tree over `ada41f5`).
  [Consumer and archive checks](phase3b-plan.md#stage-4-evidence-correction) passed.
  After a successful stage 3, the old driver accepted four damaged deliveries
  and a substituted clean source. All five now exit 1 without a completion manifest.
  Each qualified Gold reproduced the positive link, normal refusals and causal
  A/B failures. The suite grew from 379 to 434 passes, plus 12 per Gold, zero
  skips. All 2,055 checker results, 188 objects and 564 compiler files matched.

- **Phase 3B, stage 5 repeated** (2026-12-18, working tree over `ada41f5`).
  **Rejected again, 18/20.** The [independent audit](toolchain.md#stage-5-independent-recheck)
  reproduced the link, the one-byte experiment and the five corrected refusals.
  Both qualified Gold builds exposed a stage 3 success manifest that can name
  the wrong checker report. Criteria 16 and 20 failed. The stage 4 path check
  caught the line break. Both suites passed (434 plus 12 per Gold, no skips).
  All 2,055 checker rows were unchanged. No pilot admitted or matching credit.

- **Phase 3B, stage 3 path validation (STD-3, 2026-12-18).** Both Gold builds
  rejected both multiline report names before the link. Four positive runs
  preserved all 491/86/5 ordered digests. Full pytest went from 434 to 448,
  plus 12 per Gold, no skips. All 2,055 function records and 67 independent
  BFD files matched. See [reproduction](toolchain.md#stage-3-manifest-paths).

- **Phase 3B, stage 4 after STD-3 (2026-12-18).** Both qualified Gold builds
  passed the [real integration test](toolchain.md#stage-4-after-std-3). The
  positive packages and independent BFD controls matched retail. Each mutant
  failed A and B at the predicted byte. Both runs proved all five refusals.
  Before and after, 448 tests and 12 per Gold passed without skips. All 2,055
  checker results matched. The previous stage 5 decision stands.

- **Phase 3B, stage 5 after STD-3** (2026-12-18, working tree over `5434598`).
  [Independent audit passed 20/20](phase3b-plan.md#stage-5-after-std-3).
  Both Gold builds rejected both ambiguous report names. The 491/86/5
  and 126 rows resolved to the intended files. The clean provider, four
  refusals, direct omission and one-byte causal experiment all reproduced.
  Two fresh BFD builds passed A/B. Before and after, 448 tests plus 12 per
  Gold passed without skips. All 2,055 function records were identical.
  This decision covers the private pilot only. No matching credit changed.

- **Phase 3B, stage 6** (2026-12-18, working tree over 5d76963).
  [Three separate links passed 20/20 each](phase3b-plan.md#stage-6).
  Two HI/LO pairs in ab_access.o use retained GameGbl. Four GP fields in
  ht_bcommon.o use retained ht_g_rand. In a separate link ht_gblpara.o
  provides only that word. NOBITS remains preserved. Both Gold paths and
  independent BFD controls passed. Three single-byte interventions failed
  A and B as predicted. The suite grew from 448 to 550 plus 12 per Gold
  without skips. All 2,055 function records and 564 intermediates agreed.

- **Phase 3B, stage 7 first attempt** (2026-12-18, working tree over dd3802c).
  [The direct HT pair failed](phase3b-plan.md#stage-7). Both qualified
  Gold binaries rejected duplicate late local compiler markers. Separate
  omissions exposed both functions and all four GP references. No combined
  ELF or causal image resulted from this attempt. Both independent BFD builds passed A/B.
  All four individual drivers passed before and after on each path.
  The suite grew from 550 to 578, plus 12 existing and four synthetic
  checks per Gold. All 2,055 records and 564 compiler files agreed.

- **Phase 3B, stage 7 reopened** (2026-12-19, working tree over dd3802c).
  The [experimental reader](toolchain.md#stage-7-reader-and-pair-reproduction)
  preserved all 188 checker objects. Four individual admissions passed 20/20
  each on both builds. The [HT pair passed 20/20](phase3b-plan.md#stage-7-pair-admission)
  with four GP relocations to the original data TU, four distinct local
  markers, both real omissions and both predicted single-byte mutations.
  The positive matched all 3,208,684 bytes. Both mutants failed A and B.
  General tests rose from 578 to 596, plus 12 + 4 per earlier Gold and
  12 + 4 + 40 per reader build, zero skips. All 2,055 function records,
  564 intermediates, 1,741 ledger entries and 67 BFD files agreed.

- **[Phase 3B, stage 8](phase3b-plan.md#stage-8)** (2026-12-27, `a52260e`).
  `tools/tests/stage8.py` rederived `ht_gblpara`, `drawof` and `ab_access`
  with changes confined to `.mdebug` in the checker objects. The current
  `ht_bcommon.o` failed the single-base check. The [standalone census](phase3b-plan.md#linkability-census)
  found 19 clean Gold links in 442 TUs. Of 241 fully recorded, nonempty
  TUs with one aligned text base, 12 linked. Both clean BFD builds
  reproduced retail. All 6,255 ledger entries and 753 tests passed.

- **[Phase 3B, stage 9A](phase3b-plan.md#stage-9a)** (2026-12-27, over `698033e`).
  `tools/tests/stage9a.py --wave 1` and `--wave 2` reproduced retail twice
  each with 11 and 45 original checker objects. The larger link contains
  192 functions (43 local), 31,604 compiled text bytes and four bytes of
  `.sdata`. No `ht_bcommon.o` or Tier 3 input entered either wave. The
  independent ELF audits, 56 omissions and 13 one-byte trials passed.
  `verify` proved 6,255 entries. `check --all --json` and all 1,326
  intermediates matched the baseline. All 813 general tests passed.
  The operational BFD build reproduced all 67 control files.

- **[Phase 3B, stage 9B](phase3b-plan.md#stage-9b)** (2026-12-27, over `1aa45f7`).
  `tools/tests/stage9b.py --wave 1` and `--wave 2` reproduced retail twice
  each with 51 and 101 original objects. The larger link covered 580
  functions, 120,868 text bytes and six data sections. Of the 58 new
  candidates, `t_func.c` required two data bases and a retained word
  matched an address inside `FiretestMain` in `firetest.c`. Both stayed
  out. Independent ELF audits, 152 omissions and 12 one-byte trials passed.
  `verify` proved 6,255 entries. The checker JSON, 1,326 intermediates
  and all 67 BFD control files matched the baseline. All 864 general
  tests passed without skips. Gold remains experimental.

- **[Phase 3B, stage 9C](phase3b-plan.md#stage-9c)** (2026-12-27 to 2026-12-28, over `67e6c0e`).
  `tools/tests/stage9c.py --wave 1` and `--wave 2` reproduced retail twice
  each with 189 C objects and then 189 C plus ten C++ objects. All 101
  providers from 9B.2 remained. The final link covered 1,638 functions
  and 452,720 of 2,285,332 retail text bytes (19.81%). The two waves
  excluded 29 new C and nine C++ inputs. The independent ELF audits,
  388 omissions and seven single-byte trials passed. `verify` proved
  6,255 entries, `compare` found no changes and all 917 tests passed
  without skips. The operational BFD build reproduced all 67 files.

- **[Phase 3B, stage 10A](phase3b-plan.md#stage-10a)** (2026-12-28, over `6d8d9a1`).
  Six of 141 TUs were contiguous in retail order. Reordering preserved
  all 103 EXACT functions and gave each object one aligned text base.
  `tools/tests/stage10a.py --wave 1` retained all 199 providers and added
  `hr_bgwk.c`, `okggun00.c` and `tk_2e4bc0.cc`. Both runs reproduced retail
  with 1,663 functions and 460,336 compiled text bytes (20.1431%).
  The independent ELF audits and all three omissions passed. The three
  one-byte trials covered all four profiles but fell short of four
  distinct additions. The stage remains open. `verify` proved 6,255
  entries, `compare` found no changes and 929 tests passed without skips.
  Phase 3A reproduced all 67 BFD files.

- **[Phase 3B, stage 10B.1](phase3b-plan.md#stage-10b)** (over `305be90`).
  Checking REL indices admitted six C++ TUs without manufacturing imports.
  Both private runs reproduced retail with 208 providers, 1,721 functions
  and 486,044 bytes of compiled text (21.2680%). Six omissions and two
  one-byte interventions passed. `verify` proved 6,255 entries. The checker
  reports were identical, 938 tests passed without skips, and Phase 3A
  reproduced all 67 BFD files.

- **[Phase 3B, stage 10B.2](phase3b-plan.md#stage-10b)** (over `11acc58`).
  Structural checks on 179 retained words admitted ten more providers.
  Two retail-identical runs linked 218 TUs and 1,846 functions, covering
  528,408 text bytes (23.1217%). All ten omissions and six source mutations
  passed. The checker reproduced its prior results, 946 tests passed
  without skips and all 67 Phase 3A files matched.

- **[Phase 3B, stage 10B.3](phase3b-plan.md#stage-10b)** (over `a6a01dc`).
  Caller and storage evidence qualified `hr_anmvp`, `hr_pall`, `hr_pread`,
  `h_gamesnd`, `td_mhjob`, `dma` and `ab_util`. No candidate fits the
  reader's leading COMMON pool. Both links reproduced retail with 225 TUs,
  2,114 functions and 562,432 text bytes (24.6105%). Seven omissions and
  seven single-byte interventions passed. The checker results were identical,
  966 tests passed without skips and all 67 BFD files matched.

- **[Phase 3B, stage 10B.4](phase3b-plan.md#stage-10b)** (over `7a04ad2`).
  Batch 1 qualified 9 additional TUs. Both clean links reproduced retail with
  234 inputs (214 C and 20 C++), 2,230 functions and 600,332 text bytes
  (26.2689%). All 9 omission checks and 4 causal trials passed. The checker
  proved 6,264 entries with no regressions. All 968 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.5](phase3b-plan.md#stage-10b)** (over `59b925c`).
  Batch 2 qualified 8 additional TUs. Both clean links reproduced retail with
  242 inputs (218 C and 24 C++), 2,357 functions and 618,936 text bytes
  (27.0830%). All 8 omission checks and 7 causal trials passed. The checker
  proved 6,276 entries with no regressions. All 969 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.6](phase3b-plan.md#stage-10b)** (over `3d5fe43`).
  Batch 3 qualified 8 additional TUs. Both clean links reproduced retail with
  250 inputs (220 C and 30 C++), 2,599 functions and 663,008 text bytes
  (29.0115%). All 8 omission checks and 7 causal trials passed. The checker
  proved 6,290 entries with no regressions. All 969 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.7](phase3b-plan.md#stage-10b)** (over `0ec70c2`).
  Batch 4 qualified 5 additional TUs. Both clean links reproduced retail with
  255 inputs (223 C and 32 C++), 2,691 functions and 684,756 text bytes
  (29.9631%). All 5 omission checks and 5 causal trials passed. The checker
  proved 6,296 entries with no regressions. All 969 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.8](phase3b-plan.md#stage-10b)** (over `3a337db`).
  Batch 5 qualified 3 additional TUs. Both clean links reproduced retail with
  258 inputs (224 C and 34 C++), 2,745 functions and 697,232 text bytes
  (30.5090%). All 3 omission checks and 3 causal trials passed. The checker
  proved 6,299 entries with no regressions. All 969 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.9](phase3b-plan.md#stage-10b)** (over `08b0ba8`).
  Batch 6 qualified 5 additional TUs. Both clean links reproduced retail with
  263 inputs (226 C and 37 C++), 2,786 functions and 721,624 text bytes
  (31.5763%). All 5 omission checks and 5 causal trials passed. The checker
  proved 6,306 entries with no regressions. All 969 tests passed without skips.
  CI passed and BFD matched 67/67 files.

- **[Phase 3B, stage 10B.10](phase3b-plan.md#stage-10b)** (over `c3019b3`).
  Two typed literals in retained data prove the remaining hits inside
  kabe's private arrays. The link now uses 264 TUs, 2,790 functions and
  722,960 text bytes (31.6348%). The omission, single-byte mutation and
  independent ELF audit passed. Both runs reproduced retail. The checker
  verified 6,306 entries without regressions. All 1,008 tests passed
  without skips, CI passed and BFD matched 67/67 files.

- **External contributions, step 2** (working tree over `b7850fb`).
  The [README](../README.md), [contributor guide](../CONTRIBUTING.md) and issue and PR templates
  cover reservations and local evidence. [Contributor checks](../.github/workflows/contributor-checks.yml)
  use `tools/ci_checks.py` to scan tracked blobs, validate ledger structure and check pytest skips.
  The upstream build and matching rules are unchanged. In WSL, `python3 -m pytest tools/tests -rs`
  passed all 648 tests with retail. A local workflow simulation without retail or the EE compiler
  passed 623, including all 52 new tests. Only 11 integration and 14 rebuild cases skipped.
  `verify` passed 1,741/1,741. Comparing `check --all --json` against `b7850fb` showed all 188 TUs
  compiled and all 2,055 function results were unchanged. A GitHub trial needs the checker on the
  base branch first. The workflow stops if it is missing.

- **Contributor engine, step 3** (2026-12-20). Counts below are non-asm EXACT functions per
  source from `check SRC`. Retail evidence comes from `asm NAME` and `check SRC -f NAME --diff`.
  - `hr_mapdr.c` 50/56 → 55/56. The 0xC0 advance at 0x001063C4 gives 11 payload qwords after
    the DMA tag in `ATR_MIRR_0`. The clear packet sends seven qwords (GIF tag and six writes).
    At 0x00106698–A4 the value 5 sets both clamp modes to 1 and register 9 selects `CLAMP_2`,
    consistent with the other context 2 registers. Odd frames restore `draw01`, even frames
    `draw11`. Both mirror packet loops use `GameGbl.wsm` at 0x003668C0.
  - `hr_obcon3.c` 15/16 → 16/16. Both copies in `hr_ptefc_copy` call `sceVu0CopyVectorXYZ`
    (0x00305640). The rotation copy at 0x001104D8 leaves W for a later store of 1.0f.
  - `hr_pread.c` 170/174 → 174/174. The calls at 0x00116344 and 0x00117868 subtract position
    from target (`sceVu0SubVector`). `pt_icam_matg` calls `pt_comm_intc` at 0x001186EC and
    `pt_sys_rot_mv` returns 1 at 0x00116440 after `hr_pall_rot180V`.
  - `okio.c` 15/16 → 16/16. `memoryAreaFormat` forms the address of `prgBufTop` (0x0038A148)
    before `prgBufPtr` (0x0038A138). Reversing the chained assignment reproduced all four words.
  - `hr_mirr.c` 26/30 → 30/30. Both clipping tests use `d_wvm` (0x003669C0), `hr_mir_work` uses
    `d_cam` (0x00366A70) and the `hr_cmir_hokan` threshold at 0x003F614C is `0.9999f`.
  - New pilot `src/hato/ht_boss02.c` 2/2. The map names two unclaimed starts. Auxiliary
    `demo.correlate` agrees on names and masked signatures and assigns both to this absent TU,
    alongside the existing `ht_boss02.h`. No case or source stem collision. Retail accesses
    `OBJWORK.work` (+0x18) and the boss flag, three pointers and SFX object (+0x20, +0x24–2C,
    +0xD4). Static `htDelBunsinSub` (0x00139370, 48 bytes) ends in a tail jump and delay slot.
    `htDelBunsin` (0x001393A0, 148 bytes) calls it at 0x001393CC, 0x001393E4 and 0x001393FC.
    Four zero bytes precede the next prologue at 0x00139438. The two neighbors call
    `htDrawModel2` (0x0013932C, 0x0013934C) and `htHuttobiKlonoa` (0x00139504). Both callees
    still lack declarations.
  - The tail jump at 0x00139398 passes the original object to `htDeleteObjwork` (0x00122D68),
    which frees non-null work and passes the object to `InitObjWork`. Added the `htDeleteObjwork`
    prototype to `ht_bcommon.h` separately. Before adding the pilot, `compare` across this header alone
    reported zero changes in 188 TUs. The map and the historical Phase 3B pins are unchanged.
  - WSL with pinned binutils, `python3 -m pytest tools/tests -rs` passed 648 with no skips.
    `python3 tools/ci_checks.py` checked 528 paths and 1,758 ledger rows in a temporary Git
    index containing the changes. Only the retail checker proves the function matches.

- **Contributor engine, Wave 4** (2026-12-20, base `5305230`). The two smallest remaining
  instruction distances in `check --all --json` after excluding data and asm were 3 and 6 words.
  Evidence below uses `asm NAME`, `check SRC -f NAME --diff` and `check SRC`. New paths follow
  in-memory `demo.correlate` attribution and retail call groups from the contributor plan.
  Both were absent, with distinct stems and no previously checked addresses.
  No new near misses were reported. Unresolved dependencies are listed below.
  - `hr_mapdr.c` 55/56 → 56/56. Local scope evidence supported revisiting `hr_setp_mirstr`
    (0x00106BB8). Keeping the vectors and object inside the position branch and reusing `rgb`
    as the three-qword cursor restored the retail register for `hfmcam`.
  - `okzminit.c` 3/4 → 4/4. `OkTObjScaleSet` loads the SFX pointer at 0x001F5B48 before
    writing X, Y, Z and W in order with `SETVECTOR`.
  - `hato/ht_boss02.c` 2/2 → 76/76 (+12,624 mapped bytes). Draw, collision, armor, movement
    and clone routines follow retail order with gaps for unimplemented functions. The two
    unused matrices in `htBoss02DrawArmor` have auxiliary local-variable evidence and fit
    the 0xA0 bytes below the saves at 0x001391F0. `htHitCheckRolling2` uses the same X
    component for all axes at 0x0013A15C/16C/17C. `htCheckHitFlag` has no defined result
    for other objects. These are function matches. The entire TU layout remains unproven.
    - `demo.correlate` supports the linkage of 66 functions. For the ten unpaired functions
      file-local linkage is inferred. Retail materializes the four draw callbacks at
      0x00141904/910, 0x0013D564 and 0x0013F6E0. Three state pointers are at
      0x00337554/7634/763C and three helpers have calls at 0x0013D558, 0x0013D674
      and 0x0013ED08. No stand-ins for missing handlers or externs for the three local
      state tables at 0x00337550/7648/7730. `htBoss02CalcColDown` (0x00139030)
      still lacks evidence for the local type in its 0x10 stack frame.
  - `ht_bcommon.h` now declares the calls to `htDrawModel2` (tail jump at 0x001391D4,
    four pointers, scale in f12 and condition in t0), `htHuttobiKlonoa` (0x00139504,
    signed route length in a2), `htCheckActEnd` (0x0013D25C, SFX pointer and boolean
    result) and `htCheckKloRtMuki` (0x0013B7B4, camera index plus a signed route comparison).
    `okzbios.h` declares `OkGetOBJWORKD`. At 0x001DDE60 the two IDs are sign-extended
    from 16 bits and the search writes the next index through a3 at 0x001DDEB4.
  - `htHitCheckBalloonCmnC` (0x00128B08, declared in `ht_bcommon.h`) takes a position and
    radius at 0x0013A8D8, searches (2, 0) and returns 1 or 0. Both maps now distinguish
    `htHitCheckBalloonCmnD` at 0x00128BE0 (*port, confirmed*). It searches (7, 18),
    tests against 11 and returns an object or NULL to `htBit2BitHitCheck` at 0x001319CC.
  - New `kazuya/wm_main.c` 8/8, contiguous from 0x00189738 to 0x00189E28 exclusive.
    `kzWM_Read_Data` calls `kzWM_Set_Path` at 0x00189810/86C/894. The table at 0x003656E0
    points to the final two static functions at 0x00189AB8 and 0x00189C08. The calls at
    0x00189BD4/BE0 target `kzStageInit1` and `kzTD_Change_Job`. The indirect call at
    0x00189CF0 indexes `kzTwoDmsnJobTbl` at 0x00361450. Added declarations in `sinit.h` and
    `td_job.h`. Kept `func_00189A08` unnamed.
  - Both maps now distinguish three pad pairs. `kzWM_Main` stores the two GameGbl pad
    addresses at 0x00189C24/C5C to 0x003FAD24/28, also set by `kzStageInit1`. The stores
    at 0x00253008/014 in `abEffectMain` save its two arguments to 0x003FBEA0/A4
    (`abe_sys::kpd0/1`, auxiliary names, second previously also called kpd0). Only
    `TitleDraw` accesses 0x003FC4D4/D8 via GP, storing at 0x002179D8/A10. `title_kpd0/1`
    are map labels for the demo's file-local pair. Wave 12 used these labels in
    `take/title.c`. This does not establish whole-program linkage.
  - New `okanoyo/okisw00.c` 20/20, contiguous from 0x001D5ED0 to 0x001D64F8 exclusive.
    Two starts without direct demo pairs have retail callers at 0x002CF52C
    (`OkReSetSwitchFlag`) and 0x001D6934 (`ItemSwitchHitJob` in the same switch group).
    `OkGetSwitchFlag` adds the base to the ID before calling `OkgetSwitchFlag`. The setters combine
    the base and ID with OR at 0x001D6380 and 0x001D63D8. Both maps now spell
    `okitemSwitchID` as in `okimain.c`. Seven GP stores including 0x001D6118 and both
    getters at 0x001D62BC/C4 identify 0x003FBAB4. Retail accepts index 9 for a nine-entry
    fallback table (0x001D5F24) and takes the zero-life branch directly to the epilogue
    (0x001D6448). Kept the tail call at `func_001D6418`. The next function, `I_Swit00`,
    needs the missing switch layout and `TEKI_DATA` field at +0xC0 (0x001D6530).

- **Wave 4, data ownership** (read-only). Scanned retail GP operands, HI/LO pairs and aligned
  words in `.data` and `.sdata` with `kl2.load_retail()`, cross-checked `asm`, baseline objects
  and in-memory demo attribution. No definitions moved. The earlier +53 and +10 were separate
  experiments. At `5305230`, 53 of 70 DIFFER results across the three files have zero differing words.
  - `hCdInit` alone writes the three zero slots at 0x003FA830/34/38 (0x0016630C/320/334).
    They have 3/7/3 direct GP loads and no aligned absolute pointers in either data section.
    All 62 starts in [0x0016ADF8, 0x0016CA20) map to the four candidate files below,
    with no code gap beyond alignment or GP reference to these slots. Under this link order
    an intervening object would have to be data-only. Neither the owner nor the first name
    is proven. Separately, `hStrInit` points at 0x0034BC00, where 0x150 zero bytes fit
    `PptData`. Stage 20B resolved its placement and the hPptReset and hStrInfo differences.
  - Sound effects. HI/LO pairs at 0x0017395C/60 and 0x001739A8/AC reach 0x0034C2B8. Its three
    pointers target 32-byte records at 0x0034C258/278/298 between `bankname` and the 32
    event handlers at 0x0034C2C8. Another hypothesis is to retain these four definitions in
    `bios.c` and identify the providers of the all-zero region [0x00350740, 0x00350A20).
  - Music. 0x00173870/74 forms 0x00361C08. Its pointers lead to descriptors at 0x003FB170/178,
    with 28 entries at 0x00361AB8 and 55 at 0x00361B28. The first list is an ordered
    subsequence of the second. The 178 job pointers ending at 0x00361718 and the gallery
    pointer at 0x00361C10 → 0x003FB180 suggest checking the boundary between `td_job.c`
    and the missing `td_mhjob.c`, including a possible data-only object. Keep all seven
    definitions until the providers are proven. An extern-only probe can hide a missing one.

- **Contributor engine, Wave 5** (2026-12-20, base `c9955a5`). Evidence from
  `python3 tools/kl2.py asm NAME`, `check SRC -f NAME --diff` and mapped retail spans.
  - `kazuya/td_mhjob.c` adds all nine menu jobs in [0x00182410, 0x00183840).
    The dispatcher at 0x00361450 points into this block from 0x00361698. Gallery
    indexes 0x00361C10 at 0x001834F0 and 0x001837D8. Its 19 pointers lead to eight-byte
    records starting at 0x003FB180 and ending just before 0x003FB218. The 25 selector
    entries start at 0x00361C60. Checking four pad triggers together recovers the word
    load at 0x00183770. Placement of the referenced data agrees across the nine functions.
  - Two pause graphics use 0x003FB080/0x003FB088 at 0x00181DC0/0x00181DD4 and
    0x001829F4/0x00182A08. The tile arguments at 0x001829C4/CC and 0x00183560/70
    locate the origin and full-screen vectors at 0x003FB698/A0. Both maps now name
    those four vectors. The loads at 0x001825FC and 0x001830EC read `gamdat.clear`
    at 0x00350788. Both maps retain the field names and add the base at 0x00350760.
    Retail load and save copy 0x1C0 bytes (0x0017D120/13C and 0x0017D214/25C).
    That is the transfer size. Both maps leave the size of `gamdat` unspecified.
    The current `bios.o` symbol is 0x1B8 bytes with the
    next matrix at +0x1C0 (`readelf -sW`). The trailing layout remains open.
  - `okanoyo/okisw00.c` 20/20 → 21/21. The eight world map functions already reach
    the next group at 0x00189E28. `I_Swit00` calls `ItemSwitchHitJob` at 0x001D6934.
    Both 0x001D6530 and 0x001E51AC use `tekidata` + 0xC0 and 0x40-byte records.
    The next group starts at 0x001D6A48 and uses +0xC8. Preserve the 0xC0 allocation
    for a 0x50 stride and the possibly unset hit result passed at 0x001D6954.
  - `nakano/gimmick/gim_route.c` adds five functions in [0x00220480, 0x00220AF0).
    `nkObjRouteBunki` calls `GimMichiBunki` at 0x00220AA4. It ranks transformed
    endpoints. Its two calls at 0x002205F0 and 0x00220600 and the loads and store
    at 0x00304B00–28 support the shared clean-room `sceVu0ApplyMatrix` declaration.
    Three vector conversions remain open below.
  - `harada/hr_pmes.c` 33/34 → 34/34. `hr_pmes_sprite` (0x00115128, 70 → 0 words)
    builds both UV and screen corners and gates both offsets on dx. `okanoyo/okprint.c`
    16/17 → 17/17. Computing screen coordinates after the first UV write and reusing
    them for the opposite corner matches `OkFontFlush` (0x001DA6A0, 118 → 0).
  - `vtusr/kit/kitwavevuprog.c` adds all 23 starts in [0x00234C28, 0x00237D70).
    `kitExecWave` calls the packet builder at 0x00234554. The two address pairs at
    0x002360B0–BC form 0x00330728 and 0x0032F6D0 in `.vutext`. The difference shifted
    right four gives 0x105 quadwords. Adding address labels to both maps resolved
    the four relocations in `func_002360B0` without changing the function.
  - `hato/ht_boss06.c` covers 112 of 147 mapped starts in [0x0014BE20, 0x00152438).
    Linkage is inferred for 31 of them. The indirect call
    at 0x00152420 indexes the state table at 0x00337AE0. `htSetBoss06` reads
    0x00337DF8 at 0x0014D0C0/C4. The nested loops through 0x0014D114 copy 64 integers
    (42 zeros, 17 ones, five twos) to work +0xB0. Both maps label that attack pattern
    `ht_g_atk_table`. The former `htFuncTbl` label has no proven replacement address.
    Leave the main and substate tables at 0x003379E8 and 0x00337AE0 out until the
    missing states are understood. Preserve the incoming s1 on the no-hit path at
    0x0014C614/618 and the conflicting bounds in `htBoss06HitPrePre` at 0x0014D7EC
    and 0x0014D804.
  - The two `htHitCheckEleKlonoa` calls at 0x0014C100/0x0014C128 use 0x001277E8
    (`htHitCheckKlonoaBossCmn2`, distance and height). Calls at 0x00131B08,
    0x00133048 and 0x0015D258 use 0x001278B0 (distance only, `htHitCheckKlonoaBossCmn3`).
    Auxiliary name and call evidence agree. Both maps leave 0x00127948 unnamed.
    Its separate height test can return 4 at 0x001279F0. The shared declarations
    in `ht_bcommon.h` follow `htSearchKlonoa` (0x001501D4, signed comparison and
    speed negation at 0x00125E00–0C) and `htReviseRot` (0x0014C478, three float
    arguments and a float result at 0x001261CC).
  - Object symbols (`readelf -sW`, subtract offsets from checked addresses) give a
    single text base per group for the nine menu jobs (0x00182410), 21 switches
    (0x001D5ED0) and 23 wave functions (0x00234C28). Missing route functions split
    the candidate code into three runs. These checks do not establish whole-TU matches.

- **Wave 5, sound data**. `asm kzTD_Job_Mom_Concert` shows calls to BGM helpers at
  0x00183204, 0x001832A8 and 0x00183308. The getter at 0x00173870 addresses 0x00361C08.
  Reading aligned words with `kl2.load_retail()` places 58 records at 0x00361718
  (stride 16). The 28 pointers at 0x00361AB8 are the exact prefix of the 55 at
  0x00361B28, which omit zero-based slots 39, 46 and 55. The job table ends at the first
  record. The music ranges [0x00361718, 0x00361C10) and [0x003FB170, 0x003FB180)
  end exactly where the gallery pointers and records begin. `GoodNight` accesses
  0x003FB16C and returns at 0x00182404. The next job starts at 0x00182410.
  This fits a suffix of the preceding object, a prefix of the menu object or an intervening
  data-only provider. Calls and adjacency do not establish ownership. No definitions moved.
  - The zero-filled range [0x00350740, 0x00350A20) includes save data, light matrices
    and gallery pointers. `kzStageInit1` stores 19 pointers from 0x003509A0 through
    0x003509E8 (0x0017BAE4–0x0017BBBC). `kz_Load_CompGms` indexes that base at
    0x00173A20–30. Gallery can select index 18. Stage 19B extended
    `D_3509A0` to 19 entries in `bios.c`. The last store leaves 0x34 bytes before
    0x00350A20. This observation alone cannot place the sound effects or BGM definitions.

- **Contributor engine, Wave 6** (2026-12-20, base `6a818c0`). Retail evidence from
  `python3 tools/kl2.py asm NAME`, `check SRC -f NAME --diff` and the mapped spans.
  - `harada/hr_obcon1.c` 3/4 → 4/4. The initialization path returns early. Including
    `nakano/camera.h` gives the final transfer to `CamRelease` at 0x0010F400 its
    float argument (60.0). `hr_sw_0402` at 0x0010F2E8 went from 15 words to zero.
  - `hato/ht_bdraw.c` adds 18 of 23 starts in [0x00129CA8, 0x0012EA18). The sphere
    calls packet initialization at 0x0012A2E8 and clipping at 0x0012A418. Clipping
    calls the VU0 transform at 0x00129F3C. Five functions remain open below.
    Seven direct calls, including the three Obi calls at 0x0012C23C, 0x0012C824
    and 0x0012CDFC, select 0x00123D40 for `htTexEnvSet0`. None selects 0x00124008.
    Both maps use `func_00124008` for that distinct routine pending a name.
  - `htDrawObi2` at 0x0012C1D0–0x0012C214 indexes `texdeb` at 0x00379908 with
    stride 0x108 and reads signed halfwords at +0x100 and +0x102. Both maps had
    the first width as the base. The 256 records in `okmain.c` now span the gap
    from the end of `texinfo` to `profile` at 0x0038A108. The two map fixes
    resolve the texture references of six drawing functions.
  - `hato/ht_boss03.c` adds 85 of 88 starts in [0x00141D50, 0x00146270).
    The dispatches at 0x00144BA8 and 0x00146258 use 38 and 33 handler pointers
    at 0x00337770 and 0x00337808 (`readelf -rW`, 71 table relocations).
    The zero at 0x0033788C may be padding. The return-only handlers at 0x001430C0,
    0x00144928 and 0x00144C98 remain declarations.
  - Eight retail calls reach 0x00244188. The calls at 0x0013F378, 0x001446D8
    and 0x0014FAE8 pass a position vector, 500.0 and 180. The callee copies that
    vector at 0x00244214 and returns the object at 0x0024426C. Both maps retain
    the public name `abSetBossLightA` without the port container. C linkage is
    inferred from the callers. The stripped binary cannot prove original spelling.
  - `kazuya/td_sys.c` adds 45 of 46 starts in [0x00185148, 0x00188518).
    `kzTD_Draw_Window` calls the ground, selector and 0x001881C8 helpers at
    0x001883AC, 0x001883F4 and 0x001884D8. Both maps label ten four-byte
    coordinate pairs at 0x003FB6A8 through 0x003FB6F0, eight bytes apart.
    In address order the GP references are 0x00188214, 0x001869CC, 0x00186A40,
    0x00186A50, 0x001869E0, 0x00186A64, 0x00186A80, 0x00186B8C, 0x00186BA0
    and 0x00186AB0. `libvu0.h` cites the plate transform and its four callees.
  - `okanoyo/okzmot.c` adds all 47 starts in [0x001F5C78, 0x001F8E00).
    `Z_Walk00` calls `OkZMot` at 0x001FEDF8. That dispatcher calls 41 handlers.
    The declarations in `okzdraw.h` follow the existing definitions, the pointer
    load at 0x001E1624 after the call at 0x001F5FFC, and the scale vectors passed
    at 0x001F7C88 and 0x001F8B94 to 0x001E2290.
  - `vtusr/ao/aoVU1pkt.c` adds eight of nine starts in [0x0022ABA8, 0x0022B9D0).
    `aoWaveInit` calls `SetParam` at 0x0022A958 and 0x0022A9CC. `aoExecWave`
    calls `DrawParticle` at 0x0022AAF0. The address pairs at 0x0022AA7C/80 and
    0x0022ACD0/D4 establish `D_3E9C00` in `.vudata`. The TEX0 field masks in
    `set_common_data` are documented in `eestruct.h`. Preserve the unchecked
    spray count and the swap flag retail leaves clear in `combsort`.
    `DrawParticle` passes `data` +0x10 to `h_vp_init` at 0x0022AC1C. The aligned
    object spans 0xC0 bytes (`readelf -sW`), while the map gives 0xB8. Its end is unproven.
  - Subtracting object symbol offsets from checked addresses gives one text base
    each for the switch, motion and particle sources, three for drawing, four for
    boss 03 and two for the menu helpers. These are function matches only.

- **Contributor engine, Wave 7** (2026-12-21, base `b6aefa1`). Evidence from
  `python3 tools/kl2.py asm NAME`, `check SRC -f NAME --diff`, retail words and
  object relocations. The six ranges below omit 39 return-only functions and
  `htAttackIceMain` (closed in Stage 11.2). The 313 entries contain 70,344 code bytes.
  - The three shared declarations in `hato/ht_bcommon.h`
    match the demo signatures and retail calls at 0x00120684 (`htGetObjworkMem`),
    0x00121E60 (`htHitCheckKlonoaMe`) and 0x00120BC0 (`htRotateRot`).
  - `hato/ht_b2sub.c` adds 29/40 in [0x00120550, 0x001227B0), 8,712 bytes.
    Boss 02 calls `htB2_ArmorButtobiSet` at 0x0013EB80 and 0x0013EBA0.
    After the return at 0x0012232C, `htDrawAttackCircle` starts at 0x00122338.
    Nine words match the demo function at 0x0012D028. The remaining word jumps to
    `htDrawCircle` in both builds (retail 0x00122358 → 0x0012DA70).
  - `hato/ht_bmyu.c` adds 27/31 in [0x00132828, 0x00133B30), 4,840 bytes.
    Boss 04 calls `htSetBoardMyuPa` at 0x0014A4BC. The dispatches use 5, 4 and
    14 pointers at 0x00337388, 0x003373A0 and 0x003373B0. `htBMyuPaEnd`
    at 0x00132CB0 transfers to `htDeleteObjwork` despite its eight-byte span.
  - `hato/ht_boss04.c` adds 112/122 in [0x00146270, 0x0014BE20), 22,984 bytes.
    `htWhichBossSet` calls `htSetBoss04` at 0x00122A44. Six tables carry 83
    pointers. `htDeleteHtObject` calls the ring, nut and ice cleanup handlers at
    0x0014BDC0, 0x0014BDD0 and 0x0014BDE0. After the return at 0x00148C70,
    `htEndKloCheck` at 0x00148C78 limits the Z separation from Klonoa using
    1500.0 at 0x003F68BC (port, confirmed). Preserve the missing failure result
    at 0x0014A684 in `htSetBoostRing`. All three callers ignore the return value.
  - `hato/ht_tat.c` adds 49/57 in [0x0015E1E0, 0x0015FEA0), 7,296 bytes.
    `htWhichBossSet` calls `htSetZTat` at 0x001229E4. Stores at 0x0015E6FC
    and 0x0015EF94 distinguish `htDrawZTat` and `htDrawZTatTat` (models at +0
    and +4). The former had the latter's name. The callback loaded at 0x0015FAD0
    draws the bomb at scale 2 (`htDrawTatBomb`, port, confirmed). The tail jump
    at 0x0015FAA0 and its delay slot precede `func_0015FAA8`, identical to
    `htZBalloonNull` and consistent with the port's empty effect callback.
  - `hato/ht_zako.c` adds 52/59 in [0x001623F8, 0x00165A20), 13,808 bytes.
    `htSetZBalloon` selects the bit and normal callbacks at 0x00162754 and
    0x00162770. After the return at 0x001628F4, the pipe callback at 0x00162900
    duplicates 0x001627F0. The three draw names are port, confirmed. All four
    calls to `htBezPointSet3` target 0x00129BC8, including 0x001628C4 with
    offsets 50 and -50. The other two bodies at 0x001299F8 and 0x00129AD0
    negate positive Y differences. They now use address names.
    `htZakoBitBezSet` calls 0x00293540 three times from 0x0016245C.
    `htZakoBitBezDel` transfers to 0x002935A8 three times from 0x00162504.
    Both maps drop the port's `AbFunc::` prefix from `abSetLightningB` and
    `abDeleteLightningB`. C linkage is inferred from those callers.
    The 0x40-byte local area of `htZBalSubPipeBeShoot` is measured. Its unused
    vectors and angles are inferred from the sibling handlers and demo locals.
  - `okanoyo/okzse.c` adds 44/44 in [0x001F9A88, 0x001FCE90), 13,320 bytes.
    `Z_Walk06` calls `OkSeCheck` and `OkZSe` at 0x00202308 and 0x00202574.
    `OkSePitReq` builds pointers at +0x30/+0x38 and writes halfwords at
    0x001F9C60/68. These are two four-slot arrays within the demo's `sedat`.
  - Each added start is eight-byte aligned, follows a completed return or tail
    transfer, has a complete body and has no crossing branches (retail scan).
    Subtracting object symbol offsets from retail addresses gives 3, 4, 9, 7, 5
    and 1 text bases respectively. Only function matches are claimed.

- **Contributor engine, Wave 8** (2026-12-21). Retail `kl2.py asm`, data reads,
  `check --record` and `progress` give 76,752 bytes of instructions and 77,456
  mapped bytes including alignment. Counts below are additions, with mapped bytes.
  - `hato/ht_bcommon.c` adds 100 (27,144 bytes). `htWhichStageSet` calls
    `htRetryBossSet` and `htSetFireTexture` at 0x001228C4/D4. `func_00125F08`
    replaces the unconfirmed `ht???Klonoa` label. It uses `GameGbl.klonoa` and
    `GetMichiVec` and sets hit flags at +0x22. `htHitCheckBoss00` calls
    `htHitCheckBalloonCmn7` (0x001347F8 to 0x00128660, normalises speed) and
    `htHitCheckReflect2` (0x00134824 to 0x00128CD0, writes eight times the normal).
    The port distinguishes these bodies. At 0x00128F58 `htDeleteHtItem` calls
    `htDeleteItem` (0x0015A788), which jumps to `htItemDel` (0x0015A708).
    Six loads at 0x00126A1C..0x00126AA8 compare vector components with negative
    zero (0x80000000 at `D_3FA7C4`, also referenced by 0x003FA7C8). Its extent
    is unknown. `func_00128F08` stays out because its callee `htBMyuDelete` is
    static in `ht_bmyu.c`.
  - `hato/ht_boss07.c` adds 74 (13,872 bytes). `htWhichBossSet` calls `htSetBoss07`
    at 0x00122A64. Retail tables at 0x00337BF8, 0x00337C78 and 0x00337CD0
    account for 32, 21 and 16 relocations. The allocation request stays 0x400
    (0x00152CAC/B0) despite reads at +0x400..40C and a write at +0x41C (0x00153738).
  - `hato/ht_tat2.c` adds 57 (6,432 bytes). The call at 0x001229F4 targets
    `func_001602C8` (stat1 = 23). Four tables have 52 relocations, including
    duplicate AttackEnd slots 7 and 8. Without `func_00160160` the missing
    500000.0f literal splits the inferred .lit4 base (0x003F6B90 vs 0x003F6B94).
    Left `func_0015FEA0` and `func_0015FEB8` out pending the smoke check.
  - `okanoyo/okcam.c` adds 5 (4,888 bytes). Only `OkHandyCamMan` (0x001C0948)
    accesses the five GP-relative words at `D_3FC4B4` (7, 7, 4, 19 and 1 accesses
    in a retail scan). The adjacent words belong to other users. The demo has
    consecutive ang, zoom, zoom2, time and posofs at 0x0037596C..0x0037597C.
    Retail resets the first two at 0x001C17AC/B0, sets zoom2 at 0x001C18E0,
    clears time at 0x001C1218 and stores posofs at 0x001C1A9C. The 0x14-byte
    label describes the range of statics, without assuming a struct.
  - `okanoyo/okzbios.c` adds 63 (13,992 bytes). The object's 2,384 .data bytes
    equal retail [0x00395040, 0x00395990). `OkZHitJob` and `OkModelSetBigT`
    call `OkZakoDefHITTBL2` and `OkZakoDefScale` at 0x001B84D8 and 0x001E2B04.
  - `okanoyo/okzfk00.c` adds 16 (5,976 bytes). `Fukurami2_Sub` calls
    `func_001E9AE8` at 0x001EAF4C/90 with offset -10 and directions 1 and -1.
    `Z_Balloon00` calls `OkZBallonKSetRot` at 0x001EEFBC (target 0x001EE158).
    Demo 0x001C2868 and the port support the name. Retail calls `OkSeOnReq`
    with 17 at 0x001EE22C and uses motions 19, 18 and 16.
  - `okanoyo/okzwk00.c` adds 16 (5,152 bytes). `OkSetZStatus` calls
    `setZwalk00Jump` at 0x001DD480 (0x001FD830, identical to the demo's 68 bytes
    at 0x001CDC40). The 17 slots at 0x00395B80 include five nulls and two
    `OkWalkJumpSub` entries.
  - The maps infer C linkage from retail calls to `_abSetSmokeC2` (0x00129778
    to 0x002C82C0), `abDrawLaserA3` (0x00153360 to 0x0028EA28) and `abSetBuppyA`
    (0x001DFFD4 to 0x0025FC10). The calls prove the targets, not the original linkage.
  - Cross-TU declarations need reconciliation. `ht_boss03.c` declares the last
    arguments of `OkInitBalloonHitDead2` as `ZAKO_WORK *` and `s32`. The body
    uses `ZAKO_COMMON *` and dereferences an `OBJWORK *`. All three calls pass
    zero last. `ht_bmyu.c` ignores the pointer returned by `func_001E1210`
    (0x001E1324). `nakano/vtmrg.c` declares `OkGetTex0` as returning `sceGsTex0`
    where the demo supports `u64`. The checker compares functions individually.
    Retail addresses minus object symbol offsets give 9, 7, 7, 4, 5, 6 and 2
    distinct text bases in TU order. Whole-object layout remains unproved.

- **Contributor engine, Wave 9** (2026-12-21). The 388 additions from
  `check SRC --record` cover 101,396 instruction bytes and 102,168 mapped bytes
  including alignment. Retail evidence
  comes from `kl2.py asm`, data reads and the GP-relative references below.
  - `hato/ht_b7bit.c` adds 73 (11,576 bytes). The filename is inferred from
    the retail cluster at 0x0012FAC0..0x00132827. The demo groups earlier
    versions with Boss07. The dispatcher at 0x00131C8C/A0 indexes 24 pointers
    at 0x00337248 (0x60 bytes, including the repeated wait handler). The two
    dispatchers at 0x001323E8/EC and 0x001327F8/FC index five pointers each
    at 0x00337358 and 0x00337370. All four tables have 78 relocations in total.
    After the returns and stack restores at 0x00131CC0/C4 and 0x00132508/0C,
    `htB7BitCheckWait` tests +0x24 and +0x26 for 2 and 4 at 0x00131CC8.
    `func_00132510` loads work from its argument and jumps to `htDrawModel2`
    at 0x0013252C with condition 4. Both start outside the preceding control flow.
  - `hato/ht_boss00.c` adds 102 (18,632 bytes). After the tail jump at
    0x0013515C, 0x00135168 has the same 16-byte shadow call as 0x00137990.
    The name `htDrawEffBoss00` is inferred from that sibling and the port,
    where the body is empty. After the return at 0x00138798, the leaf at
    0x001387A0 adds speed to position and tests the decremented timer at +0xB0
    for -1, as in the port's `htBoss00HandHuttobiReturn2`. The 164-byte
    `htBoss00Hand` ends in a stack restore at 0x001388E0 and alignment.
    The separate aligned return at 0x001388E8 has no implementation or credit.
  - `hato/ht_boss02.c` adds 94 (25,008 bytes). The three tables at
    0x00337550, 0x00337648 and 0x00337730 have 135 relocations. The type of
    the local in `htBoss02CalcColDown` (0x00139030) is still unknown.
  - `hato/ht_boss08.c` adds 51 (8,136 bytes). The three dispatch tables
    at 0x00337D10/7D70/7DC8 have 50 relocations. `htBoss08SubSubSetNemo`
    calls 0x00131DC8 at 0x00157A64 with the boss and an option derived from
    damage and `htGetRand() & 3`. This and the callee's 7/30 status pair
    support the port name `htB7BitPaSet`. The caller ignores its return.
    At 0x00131DF8 retail branches to the epilogue without setting a result.
  - `hato/ht_bcommon.h` declares five existing EXACT definitions. Retail calls
    `htVec2RotY` at 0x00130B4C, `htCalcHeightInter2SpdY` at 0x00130440,
    `htCalcRotTarget` at 0x0012FDA0, `htDeleteZakoCmn` at 0x00156220 and
    `htBezPointSet3` at 0x00137958. Local types in unused stack slots remain
    inferences, including the matrix in Boss08 Rush2 from Rush's +0x10 matrix
    and +0x50 target. Per-function matches do not establish whole-object layout.
  - `okanoyo/okzdraw.c` adds 16 (5,808 bytes). `OkGetLight` and `OkGetLight2`
    pass the shifted route distance in t0 at 0x001E1780 and 0x001E1A80.
    `OkSetShadow` calls `abSetShadow2`. Lighting calls at 0x001E4DD8 and
    0x001E5088 use the two matrix pairs between N2T and the switch matrices.
  - `okanoyo/okzfk00.c` adds 26 (21,488 bytes). `sceVu0CopyVector` writes `klortvec`
    (0x00395A50) at 0x001E8CB0 and 0x001EAD34 and reads it at 0x001EAD48.
    The load at 0x001EAFC0 reaches `klmcn` (0x003FBCC4). The delay slot of
    `MichiMove` at 0x001EAFCC subtracts the current route distance. The port
    supports both names. Retail saves s0 at sp+0x20 in
    `BalloonRiseSub` (0x001EC678). The extra vector at sp+0x10 is inferred
    from the paired speed and position vectors in the matched balloon handlers.
    Only the first vector is accessed. The two route copies at 0x001EC688..A4
    are present in both retail and the port.
  - `okanoyo/okzdraw.h` follows the drawing TU's definitions. Retail calls
    `OkhObjScaleUp` at 0x001EEAC4, `OkTObjScaleffXZ` at 0x001EB20C and
    `OkhobjScaleSet` at 0x001ED544. At 0x001E9444 `OkModelSetBlnT` receives
    `OkDrawGeneralFT` and `OkDrawGeneralMirFT` (0x001E2F58/4870).
  - `kazuya/td_job.c` adds 26 (11,520 bytes). The demo identifies the job TU.
    At 0x0017FE00/08 the title menu passes 0x0034C680 to `mcard_read_kl2`
    as its second argument. The map leaves the buffer size open. A retail
    scan found 12 consecutive GP-relative words at 0x003FC3F4..0x003FC420
    used by these jobs. The existing VisionOver symbol at 0x003FC420
    anchors .sbss (0x00182208 and 0x001822AC). The adjacent words are used
    by File LoadDataSel and Mom Top. Comparing the object sections to the ELF
    found the complete 600-byte .sdata at 0x003FAF18 and 156-byte .data at
    0x003613B0. The first word of .sdata is 1, read at 0x00174DE0 and cleared
    at 0x0017BC88. The port also initialises `first_enter` to 1 before
    `ttlppt_cancel_flag`. The placement of `after_puppet_dst` remains unknown.

- **Contributor engine, Wave 10** (2026-12-22). The 347 additions cover
  102,476 instruction bytes and 103,216 mapped bytes including alignment.
  The figures below use mapped spans. Evidence comes from `kl2.py asm`,
  retail data and relocations in the checked objects. Demo and PRS evidence
  helps identify source files and types.
  - `hato/ht_item.c` adds 24 (3,840 bytes). The demo names the TU. The retail
    cluster starts at 0x00159900 and uses 14 handlers at 0x00337F20, including
    a repeated deletion handler. Life caps at 3 and 99 at 0x0015A1E4/25C.
    The particle call passes 30 at 0x0015A4C0. The unused route work in
    `htSetItemCoinRoute24` also appears in PRS. The local vector in
    `htItemStayMain` is inferred from its 0x30-byte frame and `htItemMain`.
  - `hato/ht_jora.c` adds 25 (2,976 bytes). Filename inferred from the Jora
    event cluster at 0x0015A810. Two dispatch tables at 0x00337F58/80 hold
    9 and 17 function pointers followed by alignment. Ten empty callbacks
    remain outside the ledger. Both paths reset bun1 in PRS and retail
    still reads ht_g_boss at 0x0015AE8C. The flag name at +0x54 is inferred.
  - `hato/ht_mist.c` adds 27 (5,040 bytes). Filename inferred from the Boss06
    mist cluster at 0x0015BB40. The dispatcher at 0x0015CEC0 uses 19 pointers
    at 0x00337FE8. The empty callback at 0x0015CEB8 remains external.
    Initialisation at 0x0015C350 places 128 trail vectors at +0xD0 after
    colours at +0xB0/C0.
  - `kazuya/obj_mmd.c`, `obj_std.c`, `obj_vov.c` and `obj_wmp.c` add 13, 13,
    13 and 15 (2,704, 1,608, 1,632 and 2,272 bytes). The demo identifies
    `obj_std.c`. The other filenames follow the retail function prefixes
    and PRS object types. Each group has its own 508-byte light setup and
    40 bytes of direction and colour data at 0x00354CA0, 0x003551A8,
    0x00355258 and 0x00355338 respectively. The parallel with 0x00178990
    supports `kzOMD_Init_Light` at 0x00177F00. The matrix arguments at
    0x001780A0, 0x00178B30, 0x00179178 and 0x001797D8 locate the normal
    matrices at 0x005185D0, 0x00518650, 0x005186D0 and 0x00518750.
    Three new labels distinguish them from the existing `NormalLight`.
    The entry functions index two pointers each at 0x00354CC8 and 0x00355280
    (0x00178180/0x00178460 and 0x00179258/0x001793C0). Both sizes are now 8.
    The clean-room `libvu0.h` declaration for `sceVu0InterVectorXYZ` follows
    calls at 0x001784AC/C0. At 0x00305660 the callee reads a1, a2 and f12,
    writes through a0 and leaves v0 untouched.
  - `kazuya/pnt_event.c` adds 33 (3,592 bytes). Filename inferred from the
    point handlers starting at 0x0017A6C0. The dispatcher at 0x0017B498
    indexes 25 pointers at 0x00355388 (0x64 bytes). The GP store of -1 at
    0x0017B194 locates `mmh_puppet_scene` at 0x003FAE68. The shared
    `obj_wmp.h` follows the action read at +0x14 at 0x0017A724 and the
    route, length and speed stores at +0x30/34/38 in `kzOWM_Start_Move`.
    The existing local declaration in `td_job.c` ends at route_no (+0x30)
    and agrees with the shared header through that field.
  - `kazuya/td_fljob.c` adds 25 (8,976 bytes), the demo file selector group
    at 0x0017D3F8..0x0017F707. Slot addressing at 0x0017D530..40 gives a
    0x1C0 stride from +0x20 within each 0x720-byte user record. The 32
    message records occupy 320 bytes at 0x00361270. The calls around
    0x0017EFEC/F8 use `STRBASE_OPT_SCREXPLAIN` at 0x003FAF80 from `td_job.c`.
    The area-end argument at 0x003FC3F0 is written at 0x0017F0D0 and read
    at 0x0017F1E0. The duplicate `kzTD_Load_UserData` at 0x00184530 is
    `kzTD_Job_Nam_Entry` (demo 0x0016F9C0). At 0x001845E4 it calls the real
    loader at 0x0017D098, also called from 0x0017F0BC.
  - `okanoyo/okbman.c` adds 31 (7,512 bytes) alongside `OkBossFlag`.
    `BossManMain` uses seven dispatch tables at 0x00376068..0x003760C7.
    Retail reads tekidata +0x9C/+0x64 at 0x001BC868/6C. The index loop at
    0x001BC918..44 starts at -1, unlike PRS. The call at 0x001BD648 passes
    22 in its delay slot even though the callee ignores it.
  - `okanoyo/okgbs10.c` and `okgbs11.c` add 18 and 13 (9,520 and 5,800
    bytes). Their dispatch tables at 0x003760F8 and 0x00376120 and different
    tekidata offsets and strides (+0x78/0x50 and +0x7C/0x60) distinguish
    the groups. The demo identifies 0x001C5420 as OkBASE11MoveSub. The
    third vector in G_Base11 is inferred from the space before the s0 save
    at sp+0x30. Stores at 0x001CCDF4, 0x001CCE08 and 0x001CCE30 and reads
    at 0x001C6330, 0x001C645C and 0x001C633C locate hmp02/03/05 at
    0x003FBA7C/80/88. A return and stack restore at 0x001C36E8/EC precede
    a separate jr ra and nop at 0x001C36F0, consistent with the empty
    switch callback in PRS. The map separates it and the ledger omits it.
  - `okanoyo/okggum00.c` adds 9 (4,048 bytes). The demo groups these routines
    with G_Gum00. The return and restore at 0x001CA61C/20 and padding at
    0x001CA624 precede `OkKloRouteSign` at 0x001CA628. Its 48 bytes test
    HERO_WORK +0x84 for 0x2000 and 0x8000 and return -1, 1 or 0, as in
    PRS. The demo identifies the routine at 0x001A7220. The retail
    dispatch at 0x001CAA80 uses 12 slots at 0x00376198. Stage 11.4
    later closed the four callbacks and the gap at 0x001CA590.
  - `okanoyo/okisub.c` adds 19 (8,544 bytes). One text base covers the
    demo group from 0x001D3D70. The switch at 0x001D3EA8/AC uses a jump
    table at 0x003EDDF0. I_Sub00 accesses tekidata +0xBC with stride
    0x40. Retail reloads pSfx after the first erase at 0x001D4904 and can
    skip setting s5 at 0x001D5B20..30 before forwarding it at 0x001D5C68.
  - `okanoyo/okzfc00.c` adds 16 (4,968 bytes). The 16 demo names agree
    with the retail cluster at 0x001E71F0. The dispatch at 0x001E8460/64
    uses 11 pointers at 0x003959A0. Loads at 0x001E8350/58 locate records
    at tekidata +0x54 with stride 0x40.
  - `okanoyo/okzfk01.c` adds 10 (5,296 bytes). The demo groups the balloon
    handlers together. Retail places the hit data at 0x00395A60 and
    the 11-slot dispatch table at 0x00395A70. The two unused vectors in
    Fukurami2_Sub are inferred from the stack offsets at 0x001EFAE0 and
    0x001EFCA4/B0 and the sibling in `okzfk00.c`. The contradictory limits
    at 0x001F03B4..D4 also occur in PRS. InitNageFukurami remains external
    because of the VU code at 0x001EF758.
  - `vtusr/kit/kitfirecpu.c` and `kitfiremain.c` add 20 and 23 (9,904
    and 14,984 bytes). The grouping follows retail diagnostics at
    0x003F0AB0/E0 and the parallel fire routines including the demo's
    kitExecFireMovieSend and kitSetBaseVec. The shared `kitfire.h` follows
    the 0x4D0 allocation at 0x0022CC78, the call from 0x0022F844 to
    0x00231898 and the particle pointer and stride (+0xC0, 0x30) at
    0x00231A30/34. The setters at 0x0022D4C0 and 0x0022D508 mirror
    0x0022FC60/A8. The first returns at 0x0022D500/04 and the second
    clears +0xCD. A return at 0x00232CAC/B0 and padding precede the
    12-quadword packet writer at 0x00232CB8, which returns a0 + 0xC0.
    The address pair at 0x0022FDA0/A4 locates vtFireGlobal at 0x003BC270.
    Stores and loads at 0x0022CE48/CF2C and 0x0022F5E8/F6CC locate the
    state pointers at 0x003FBE40/58. Paired stores at 0x0022DB24/28
    and 0x002302FC/300 locate eight-byte alpha arrays at 0x003FBE38/50.
    The packet length at 0x0022FFD0..EC uses the difference between
    0x0032F6D8 and 0x0032F400 shifted right by four. Both labels keep
    unknown sizes. This replaces the tentative one-byte microprogram label.

- **Contributor engine, Wave 11** (2026-12-22). The new Okanoyo functions
  cover 57,976 instruction bytes and 58,312 mapped bytes. Figures below
  include alignment. Evidence comes from `kl2.py asm`, retail pointer tables
  and checked objects. The demo and PRS inform names and types. Empty
  callbacks stay outside the ledger.
  - `okalc.h` shares the two records passed to SetTekiJump2 and SetTekiSpd.
    GetZBornInfo loads the tables at 0x001F3F68/98 and calls the helpers at
    0x001F3F78/A4. GetZBornInfoAll calls them at 0x001F4134/58.
  - `okafl00.c` adds 6 (2,632 bytes). The demo groups SetTekiSpd with the flight
    handlers. Retail uses tekidata +0x18 and stride 0x50 at 0x001B98E4/EC.
    SetTekiSpd rotates about Y, X and Z at 0x001B94C0/D0/E0. The six
    slots at 0x00375FF0 include the empty handler at 0x001B9898.
  - `okajp00.c` adds 7 (4,808 bytes). The demo's jump group ends with a
    2,908-byte retail dispatcher at 0x001BA500. It uses tekidata +0x14,
    stride 0x40, seven slots at 0x00376008 and a 36-entry model switch
    at 0x003ED490. The -1 route at 0x001BA7C8 skips the position write
    but still passes pos[1] at 0x001BA874.
  - `okawk00.c` adds 11 (2,664 bytes). The demo groups the Whai11 handlers.
    Retail uses tekidata +0x1C and stride 0x30 at 0x001BB254..60. Four
    of the 16 entries at 0x00376028 come from `okzwk00.c`.
    Whai11_Taiki_Sub2 stores speed twice at 0x001BB098/B0.
  - `okgbs16.c` and `okgbs17.c` add 5 (2,696 bytes) and 12 (5,440 bytes).
    Filenames follow the Base16 and Base17 groups in PRS and the demo
    platform siblings. Their shared `okgbs.h` follows the 0x80 allocation
    at 0x00221438 and embedded VPOINFO at 0x001C8A60. The matrix starts
    at +0x10 (0x001C8A58). The tables at tekidata +0x90/94 have strides
    0x30 and 0x60 at 0x001C79CC..D8 and 0x001C8AB0..C4. The dispatch
    tables at 0x00376160/70 have three and nine slots. OkHpoInit stores
    hmp00, hmp01 and hmp04 at 0x001CCDCC/DE0 and 0x001CCE1C. Loads at
    0x001C8DF4, 0x001C8E44 and 0x001C7A88 confirm the new map entries
    at 0x003FBA74/78/84. Both collision helpers place ray endpoints at
    sp+0x10/20. The unused vectors in Base16 are inferred from these
    frames, the gap before sp+0x50 and the platform siblings. Base17
    normalises the angles twice at 0x001C90F4 and 0x001C91BC.
  - `okggun00.c` adds 11 (3,712 bytes). The demo identifies the gun handlers.
    Retail indexes 0x40-byte records via tekidata +0x70 at 0x001CB610..20
    and uses nine slots at 0x003761C8. The demo places the unused tmp
    in Gun_Launch at sp+0x20. The VU routine at 0x001CB1D8 stays external.
  - `okzfl00.h` shares the demo's ZAKO_WORK3. Stores at 0x001F1768..17A0
    place vec2 and vec1 at +0xD0 and +0xC0. The route handler writes
    mcn and vec1[1] at 0x001F1AB4/FC. The two FLY_RCOMMON users load
    time at +0x20 (0x001F1A64 and 0x001F2850). The route, distance and
    offset flag loads at 0x001F2D14/04/88 agree with this layout.
  - `okzfl00.c` adds 7 (3,288 bytes). The five slots at 0x00395AA0 include the
    shared Stop and Wait handlers. Retail indexes 0x40-byte records via
    tekidata +0x0C at 0x001F1694/98. The rotation calls at 0x001F19FC
    and 0x001F2664 use the same target. The wait handler discards the
    cosf results at 0x001F0E24/64. The rotation routine tests the flag
    set to 1 at 0x001F1390 again at 0x001F157C.
  - `okzfl01.c` adds 5 (1,896 bytes). The demo identifies the route group.
    Five pointers at 0x00395AB8 include 0x001F1A40 and 0x001F1B90.
    The latter stores mcn at 0x001F1C14, unlike Fly00_RouteCircle_Sub.
    The two PargeSub pointers follow at 0x00395AD0. The dispatcher
    remains unrecorded (Near misses).
  - `okzfl02.c` adds 9 (2,256 bytes). The filename follows PRS and the 11 slots
    at 0x00395AD8. Retail indexes 0x50-byte records via tekidata +0x4C
    at 0x001F2CCC/D4. The stores at 0x001F2B68/A4 reset the saved timer
    at +0 despite testing time at +0x50. A third vector is inferred
    from the frame at 0x001F2CA4 and the backup at 0x001F282C..48.
  - `okzfx00.c` adds 6 (1,792 bytes). The demo's Fix00 group uses 0x20-byte
    records via tekidata +0xCC (0x001F2F9C/A0) and seven slots at
    0x00395B08. The return and restore at 0x001F33B4/B8 and padding
    precede a separate jr ra/nop at 0x001F33C0/C4, consistent with
    the demo's OkCactusBrk. The full map now separates this start.
  - `okzfx01.c` adds 6 (1,688 bytes). Filename inferred from G_Fix01 in PRS.
    The 0x30-byte records use tekidata +0xD0 (0x001F39EC..F4), with five
    dispatch slots at 0x00395B28. The position vector is inferred from
    the frame at 0x001F3828 and the copy at 0x001F3708..24. The call at
    0x001F376C goes to abObjFireB at 0x00268FE0. Its tail jump reaches
    the dispatcher indexing 0x003BC780 by bun0 at 0x0026BE4C..6C.
    PRS also separates the wrapper and update method. Both maps now
    use func_0026BE38 for the dispatcher.
  - `okzjg00.c` adds 15 (3,760 bytes). The demo groups the generation routines.
    Retail uses 0x28-byte records via tekidata +0x48 at 0x001F49DC..E4
    and six slots at 0x00395B40. Walk34_SetZako has a 19-entry jump
    table at 0x003EEE00. GetZBornInfo adds to an uninitialised vector
    at 0x001F3FCC..4004 then normalises objw->spd at 0x001F400C.
  - `okzwk.h` groups the nine consecutive table pointers at tekidata
    +0x20..40. The demo identifies Walk01, 02, 04, 05, 06 and 10.
    Filenames for 03, 07 and 08 follow their retail dispatchers and
    PRS groups. Walk03 and 07 share FIRE_COMMON2 at +0x28. Their
    calls at 0x002004C0 and 0x00202818/48 target OkZBornMislSub.
  - `okzwk01.c` adds 2 (1,568 bytes). At 0x001FF014/18 the record stride is
    0x20. At 0x001FF0A4/A8 the model allocation uses stride 0x80 as
    in OkDrawGeneralNT. Retail passes zero as a fifth argument at
    0x001FF3BC. TkGetLpMAtrix uses only the first four. The demo
    identifies the unused vector locals in both routines.
  - `okzwk02.c` adds 9 (3,696 bytes). The stride is 0x30 at 0x00200090..98
    and the dispatch at 0x00200288..A4 indexes 0x00395BC8.
    OkWalk02WalkCore2 branches past the assignment to f20 at
    0x001FF808 and uses it at 0x001FF960/7C. PRS initialises it.
  - `okzwk03.c` adds 5 (1,240 bytes). The stride is 0x58 at 0x002005D4..DC.
    Six slots at 0x00395BE0 include two nulls. Fire and Wait only
    initialise their times for types 34 and 51 (0x0020045C..90 and
    0x00200508..68). The two vector locals are inferred from the
    0x70 frame, rtw at sp+0x10 and the demo's Walk02 and 05 locals.
  - `okzwk04.c` adds 7 (1,464 bytes). The multiplies and loads at
    0x0020089C..A4 and 0x00200BB0..B8 give a 0x28 stride. The
    dispatch at 0x00200CA8 uses 0x00395BF8. The hit path can
    tail-call OkSetSwitchID at 0x00200D60.
  - `okzwk05.c` adds 7 (2,640 bytes). The stride is 0x28 at 0x00201444..50
    with six dispatch slots at 0x00395C10. The direction's fourth
    component stays 1.0f at 0x00201074, unlike PRS. The interval and
    parent stores at 0x00200EB8/BC support OkZBornMislSub over the
    demo's order-only pairing. TU placement follows adjacency and PRS.
  - `okzwk06.c` adds 7 (3,480 bytes). Retail uses 0x20-byte records at
    0x0020222C/30 and eight slots at 0x00395C28. The demo identifies
    the unused direction vectors before rot at sp+0x10 in Turn and SDown.
  - `okzwk07.c` adds 8 (2,536 bytes). The stride is 0x58 at 0x00202B48..50
    with eight slots at 0x00395C48. Move shifts by 12 at 0x00202604,
    Land by 8 at 0x002028FC. The spare normal in Jump is inferred from
    the 0x80 frame, two vector stores and OkWalkJumpSub in `okzwk00.c`.
  - `okzwk08.c` adds 9 (2,408 bytes). The stride is 0x20 at 0x00203448/4C.
    The calls at 0x00203554/78 use four movement slots at 0x00395C80
    and six attack slots at 0x00395C68. At 0x00203880 retail tests
    only the low half of the first OkZakoKAZDHitCheck2 pointer.
  - `okzwk10.c` adds 4 (2,648 bytes). The stride at 0x00203BEC..F4 is 0x30,
    16 bytes larger than the demo. The interpolation at 0x00203F30..6C
    uses 64-bit products. The demo identifies the unused matrix.
    A spare vector is inferred from norm at sp+0x20 and Walk06.
    Standby skips saving rotbak but reads it at 0x002041AC. The
    dispatcher at 0x00395C90 has non-null slots 1 and 6.

- **Contributor engine, Wave 12** (2026-12-23). The 58 additions cover 29,636
  instruction bytes. Figures below include alignment. Evidence comes from
  `kl2.py asm`, the retail ELF and checked objects. Counts are per function.
  - `okanoyo/okimot.c` adds four (7,184 bytes). Retail jump tables at
    0x003EDA70 and 0x003EDB40 dispatch 40 item IDs and 65 switch states.
    After three identical item results, the matched switch sibling showed
    how ee-gcc keeps separate exits. Returning from state 2 for items 32/33
    preserves the test at 0x001D028C. The two timers use if/else assignments
    to f21 at 0x001D149C and 0x001D1624.
  - `take/title.c` adds 16 (6,928 bytes). The table at 0x003BA100 holds
    TitleInit, TitleDraw and NULL. KumoCnt starts at 60.0f at 0x003FBD78.
    TitleKumoDraw advances the packet index from 0x48 to 0x60 at
    0x002194D8..E4 and passes the second vector array uninitialised.
  - `nakano/gscreen.c` resolves four DIFFER (5,648 bytes). The GP store at
    0x001910B4 targets a zero in .sdata at 0x003FB8FC. Both 0x003F70C0 and
    0x003F70DC hold M_PIf / 60.0f. Both maps now size mm_ti at 0x120.
    Twelve consecutive 0x18-byte texture records at 0x0036E3E0 end at
    stj_mt (0x0036E500). All twelve have 0x180 by 0x180 dimensions.
    PRS also groups them as twelve. DrawGameScreen uses the first six.
  - `okanoyo/okgmain.c` adds 18 (4,208 bytes). Both maps split OkInitMichiG
    at 0x001CCFF8 after the return and store at 0x001CCFF0/F4. It reads
    a fresh count from a0 and returns it at 0x001CD078/7C. The demo agrees
    on the 0x88-byte length. At 0x001CD008..24 retail clears 64 pointers
    at 0x00376488, then writes relocated routes there at 0x001CD034..50.
    Both maps use the demo name pOKRouteG. OkPolHitInit and gimLoop1
    retain the incoming s2 and f20 reads at 0x001CDD4C and 0x001CE20C.
  - `nakano/gimmick/timer.c` adds six (3,744 bytes). Filename inferred
    from the timer group between tatto and train. The five texture records
    start at 0x003BC518. The callback at 0x00228268 belongs to the next
    group per the train draw pointer store at 0x002286DC..E4.
  - `okanoyo/okio.c` adds ten (2,016 bytes). In `include/okanoyo.h`, GIM_TAG
    now has byte fields bw and psm. OkLoad_gim loads +3 and +2 with lbu at
    0x001D225C/74 and advances by 0x10 at 0x001D22C0. OkGet_gim_wh reads
    the halfwords at +0xC/E. OkGet_tim_wh retains the demo's s16 signature
    and retail's fall-through.
  - Direct VU0 operations keep OkObjPolyHit/B/2 and RegisterInit_EFF,
    RotTransPers_EFF and RtpNum outside this C batch. A scan for pointers
    and independent address pairs outside the two gssub routines found
    no anchor for nkScr or nkff in [0x0036E530, 0x0036E8F0).

- **Contributor engine, Wave 13** (2026-12-23). The new entries cover 25,872
  instruction bytes. The figures below include alignment. Evidence comes from
  `kl2.py asm`, the retail ELF, `check` and object symbol offsets.
  - **Zone C** adds 62 functions (22,592 bytes) in 13 TUs. The names
    `hato/ht_bossmeter.c` and `ht_nemo.c` are inferred. The former groups
    13 starts after htBoss08SubSub. Its dispatcher indexes 0x00337DE0
    (Null, Init, Main, NULL) at 0x00159004..14. After its return at
    0x00159020/24, two independent jr ra / nop pairs start at 0x00159028
    and 0x00159030. Both remain unnamed. htCalcColBM passes 0.0f and 1.0f
    in f12/f13 at 0x00157F1C..28. The new libvu0.h prototype follows
    0x00305108..28. The nine Nemo functions include the dispatcher at
    0x0015D3D8, with five handlers at 0x00338038. No change to ht_bdraw.c.
  - `kazuya/sinit.c` adds kzStageInit0 and kzAreaInit. Tables at 0x003EC080,
    0x003EC0A0 and 0x003EC0C0 select slots 0, 1, 4, 2, 3. At 0x0017B98C
    the selected entry indexes the GMS offsets. first_enter at 0x003FAF18
    holds 1, read at 0x00174DE0 and cleared at 0x0017BC88. The gap is
    kzStageInit1. Stage 19B accounted for all 19 pointers in bios.c.
  - Eight Nakano gimmick files add 31 functions. Bridge and puzzle door
    dispatch through 0x003BC338/40, Myu and spotlight through 0x003BC508/10.
    The two 0x40-byte matrices myuNormalLight and myuLightColor at
    0x0064F680/C0 are destinations at 0x00224DD4..0x00224E00 and inputs at
    0x00224EB8..D0. The call at 0x00224A74 passes objTatto to nkInitTatto
    (0x00226ED0). Both that function and nkDrawActTatto address actModel
    at 0x0064F700, 0x60 bytes before bGbl_wsm. The demo agrees on the types.
    Train dispatches through 0x003BC590 and uses M_PIf / 60.0f at 0x003F9430.
    Its draw callback and nkDrawActTatto contain direct VU0 operations.
    The wind record at 0x003BC5A0 holds route 1, position 672, limits 592
    and 752 and height -500.0f. This places func_00229458 in wblowup.c
    after w_slider.c, consistent with the demo and PRS.
  - `vtusr/kit/kitwavemain.c` adds six functions. kitwave.h shares the
    layouts already proved by kitwavevuprog.c. The calls at 0x0023456C/7C/84
    and the light block at +0x63C0 support grouping the four unnamed helpers
    here. At 0x00234768..7C the DMA count is (0x00331878 - 0x00330720) >> 4.
    Both maps label the endpoints. In taro_movie.c, sharing the VIF DIRECT
    base across both tags matches 0x00239ADC..F4. The other 39 results stand.
  - **Abe C++ pilot** adds 23 functions (3,480 bytes) in seven TUs with
    `-O2 -gstabs -fno-exceptions`. At 0x0027AE10..18 Instance returns
    0x003BE7A8. abGimInit clears 672 words via the call at 0x00278BC0.
    The static class member emits `_11CTexManager$m_instance` in .data,
    matching all 0xA80 zero bytes. The demo supports a class member but
    has only 62 entries. Public access in ab_tex.h is inferred. Inline
    Index resolves the texture loads at 0x0027B438..50 and 0x002AC8D8..F0.
  - **Wave 14 model pattern**. Keep CGifPacket and the integer texture
    helpers together (ab_packet.h). The two MakeDrawEnv methods share
    packet offsets +4/+8/+C and read texinfo and texdeb with strides
    0x30 and 0x108. Returning s32 from Pw/Ph avoids extra sign extensions.
    In CBasicModel::Init, reading TEX0 through the bitfield type, then
    storing test before alpha, matches 0x002AC968..74. The jump to
    abRotTransPers at 0x002ACBE0 follows the return at 0x002ACBD4 and
    now has its own unnamed start. The seven XSI helpers call the same
    `Init__11CBasicModeliUlUl` definition. In ab_ptmodel.h the count at
    +4, first model at +0x20 and size in quadwords follow 0x002D9B8C..C8.
    Load tests the low seven ID bits at 0x002D9FE4..E8. Its type strings
    and dispatch table start at 0x003F1930 and 0x003F1950.
  - **Wave 14 callbacks**. The two tables at 0x003BCD40 and 0x003BCD58
    share OnDelete at 0x0026C050. The entries at +4 and +0xC give the
    four fixed-model OnInit/OnMain names. The analogous tables at
    0x003BCBF0 and 0x003BCC08 identify the B/C item callbacks. At
    0x0027EDB0..C0 the loop calls B twice, advancing by 0x170 with a
    signed comparison to base + 0x2E0. The demo names support both groups.
    The two ab_effect.cc entries call stage and effect functions with C
    linkage. The demo uses P8_objwork where the current tag gives P7OBJWORK.
    The demangled checker cannot prove parameter identity. EnergyForge
    linkage is inferred from the adjacent C exports.
  - **Pilot limits**. The object offsets give multiple .text bases for
    sinit.c, ab_effect.cc, ab_fixedmodel.cc and ab_itemptcl_b.cc because
    intervening functions are absent. Counts are per function. A clean
    advisory link report does not establish a full link.

- **Contributor engine, Wave 52** (2026-12-27). Elvil C added four matches
  (1,184 bytes), Flaer seven (832), Hahen A two (920) and PtEff eleven (888).
  The return before 0x002AAEA0 separates an eight-byte freemem tail. Stores
  at 0x0026F428 and 0x0026F42C identify D_3FC61C and D_3FC620. Each map
  step preserved the full comparison and verified ledger before integration.
  The experimental xyz helper was discarded. Hahen A assumes valid game
  objects and texture indices. Shizuku A was excluded after a link warning.

- **Contributor engine, Wave 51** (2026-12-27). Retail `asm` and `check --diff`.
  - hCHallRun returns at 0x00168DE8. The voice list count starts at
    0x00168DF0. DebugVIFcode returns at 0x001A38B4, followed by padding
    and a block relocation loop at 0x001A38C0. The loop trusts game data
    and rebases offsets in place. The 2,048 cap belongs to nkDrawHitModel.
    Its count and head use gp-0x1BE8 and gp-0x1BE4. nkSetMatrix accesses
    MenuGbl at 0x00639770. MenuInit uses double pi before rounding to float.
  - The return at 0x0026D57C precedes the packet initialiser at 0x0026D588
    and an independent tail at 0x0026D5A8. The pointer at 0x003FBEFC is
    stored at 0x0026CA64 and loaded at 0x0026CAEC.
  - CalcNorm copies the normal through t6 at 0x002FB22C. Position converts
    vf2 to vf1 at 0x002559F4. A single source line keeps C++ debug line
    attribution inside the SDK helper. The load at 0x002557E8 reads the
    first word of the gate pool at 0x003BC7A0. SetGateRev passes that
    address to 0x00255350. The map covers only the first word.
  - BossHit divides 125 by the signed step and resets in blocks of 28.
    Bubble A uses two blocks of 25. The Instance chain still needs OnDrEff.
    Isolated header and map checks preserved all 5,418 entries. Four
    existing results became EXACT in the first map check.

- **Contributor engine, Wave 50** (2026-12-27). Retail reads, `asm` and `check --diff`.
  - The return at 0x002C9874 precedes a separate return and status clear
    at 0x002C9880. This adds one mapped function without changing byte coverage.
  - DrawClipZone projects eight vectors at 0x0064F490..0x0064F50F.
    tkTornadoInit stores the object at gp-0x2394 and writes the translation
    at 0x00395E20. WallVec starts just 16 bytes later. All isolated map
    checks preserved 5,383 entries. No shared header change was retained.
  - The 128 motion IDs at 0x00396200 precede eight-byte names AA to Z9
    and an empty entry. OutlineEnv starts at 0x003B6E40. The full 134,336
    bytes of object.c data match the retail range ending at 0x003B6EC0.
  - Elvil D uses 12 slots in groups of three. Its caller at 0x00257848
    supplies the direction endpoints. Shibuki A at 0x002B65D8 resets
    60 entries in groups of 30. At 0x002B6B80 it resets 100 in groups
    of 25. Ougu A installs both draw callbacks at 0x0029FF70.

- **Contributor engine, Wave 49** (2026-12-27). Retail data reads and `check --diff`.
  - hTrans2IOP writes at 0x004171C0. The first receive buffer at 0x00417200
    needs 64-byte alignment to agree with sndRpc at 0x00417280.
  - WriteVram sends the five words at 0x00366408. The fourteen FRAME
    entries starting at 0x003EC3A0 have width 10. The light at 0x0036E998
    uses 26 at +12. The last meter colour at 0x00375D50 is yellow.
  - DrawKabe reads 24 vertices at 0x00395E30 and 36 edges at 0x00395FB0.
    SetNdhit uses 0.62831855f three times at 0x003F90C4. DrawNdhit reads
    pi/7, pi and 2*pi at 0x003EF918. BaseMove calls dpsub at +0x2D8 and
    +0x310, then dpadd at +0x348.
  - Loads at 0x002BD7F8 and 0x00269AE0 identify the DMA pointers at
    0x003FBF1C and 0x003FBEB8. The isolated map check preserved all
    5,371 entries and all comparison results. No SDK header changed.
  - In 30 projection probes the audited DrawSfxKlonoa_SS still gains
    a nop at +0x24C. Clip result widths and corner pointer qualifiers
    in 25 partial abJigenDraw probes did not recover the full packet loop.

- **Contributor engine, Wave 48** (2026-12-27). Retail packet boundaries and waterfall work lists.
  - Taki B at 0x002D4258 and Itemptcl B at 0x0027F168 have the same 200
    bytes. Their first 192 bytes also match Aura A at 0x0023DCA8. The
    send and init routines occupy 160 and 32 bytes. Separate the final
    jumps to 0x002D9998 and give the two Taki B copies distinct names.
  - The store at 0x0027DA28 and DMA read at 0x0027E040 refer to the same
    0x60-byte Itemptcl B model via gp-0x212C. The second transfer places
    the work object at 0x70000A40.
  - Taki A reads its instance at 0x002D08DC, stores it at 0x002D092C
    and clears it at 0x002D097C. The preceding word at 0x003FC058 starts
    at one and is cleared at 0x002D0DBC. As in retail, the line loader
    assumes trusted level data with 3 to 20 points. The return at
    0x002D1F9C and padding at 0x002D1FA4 separate the freemem tail
    at 0x002D1FA8 from the cursor search.
  - Three serial map checks preserved all 5,348 entries and every
    existing comparison result. No shared header changed.

- **Contributor engine, Wave 47** (2026-12-27). All three separate map checks preserved the 5,321 verified
  functions. Five additional entry points raise the total to 8,548.
  - Hanabi stores its model at gp-0x2150 at 0x00272F44 and loads
    it at 0x002733F4. The initialiser writes xyz and copies the whole
    quadword, leaving w untouched. The divisions for the angular step,
    including the first iteration at zero angle, follow the EE code.
    The return at 0x00274E4C precedes a packet reset at 0x00274E58
    and two distinct tail jumps at 0x00274E78 and 0x00274E80.
  - The Jigen animation table selects ObjInit, ObjMain and ObjDelete
    at 0x00283918, 0x00283938 and 0x00283D50. The main callback starts
    Tsumuji A when the scale becomes positive, then rotates its matrix
    around Y and X. All three resolve without address overrides.
  - The rescan associated 0x00284B48 with Jigen A. Its command layout,
    the preceding initialiser and the angular update belong to Kaze A.
    Keeping those two existing definitions in place also preserves
    eight consecutive float literals. The new draw routine fades
    over 60 units at either end of the vertical range.
  - The Kaze factory forms 0x002869A8 at 0x00285670 and 0x00285678
    and stores it at 0x002856EC and 0x002856F0. The preceding routine
    returns at 0x002869A0. The Tsumuji draw callback at 0x002D8478
    jumps to 0x002D7568. The next entry at 0x002D8488 jumps to freemem.

- **Contributor engine, Wave 46** (2026-12-27). Independent full runs for four map edits and the SDK header
  preserved every previous result and verified all 5,302 entries.
  - The two mirror routines copy the camera position and angles
    to 0x0064F7B0 and 0x0064F7A0, then restore them when the mirror pass ends.
    At 0x00252828 and 0x00252830 the code forms 0x003BFE50 and stores
    it in draw_env at 0x0025283C. The 128-byte environment ends where
    MovData starts. The mirror camera uses rotations in Z, X, Y order.
    C++ computes the sines and cosines before each VU sequence.
  - The 192-byte packet pairs at 0x00240898 and 0x0024E3C0 are
    byte-identical to Aura A at 0x0023DCA8. The return at 0x0024092C
    precedes the newly mapped reset at 0x00240938. Distinct names
    for Core A keep the original Aura A definitions at their own
    addresses. The Core A factory calls Init after installing both
    effect callbacks.
  - Hanabitama A initialises a 16-point trail, advances its head
    backwards modulo 16 and reduces alpha each frame. The return at
    0x00275FF4 precedes a separate eight-byte stat0 reset at 0x00276000,
    identical to 0x002499A0. Together the two splits give 8,543 starts.
    The callback at 0x00276020 matched in isolation but failed the
    link check, so it is excluded.

- **Contributor engine, Wave 45** (2026-12-27). Retail disassembly and pinned C and C++ checks. Each map change,
  each VU helper and the Okanoyo declaration passed a separate full
  check, comparison and verification of all 5,272 earlier entries.
  - The 192 bytes at 0x00249A18 match the packet send and reset at
    0x002BB658. The return at 0x00249AAC precedes the new entry at
    0x00249AB8. In Stone A, 0x0024AFF4 and 0x0024B014 form 0x0024C278.
    Both callback slots receive this address at 0x0024B0AC and
    0x0024B0B0. The earlier body returns at 0x0024C26C. Both splits
    together raise the function denominator to 8,541.
  - Buppy B scales xyz at 0x00247A24 and copies the old w. The wrapper
    at 0x002484F8 returns the object from 0x00248530. The C caller
    ignores it. A void return instead generates a 32-byte tail call,
    losing the return address save and restore. The other wrapper at
    0x00248698 accepts the same opaque effect pointer as Aura C.
  - Buppy Stone A builds a Z rotation from sine, negative sine and
    cosine at 0x0024A818. The model routine projects each vertex,
    rejects invalid coordinates and tests X and Y against the viewport.
  - Ougu A uses two adjacent scratchpad vectors. A particle reaching
    z greater than -10 gets two random coordinates in [-400, 400]
    and moves back 390 units. The spawn routine negates the direction
    before calling 0x002A0410 and sets both draw slots to 0x002A1ED0.

- **Contributor engine, Wave 44** (2026-12-27). Retail checks and disassembly. The Shibuki and flare map entries,
  the VU helper and the Kazedama callback name each went through a
  separate full comparison and verification. All 5,253 entries held.
  - The first 160 bytes at 0x002BB658 and the next 32 at 0x002BB6F8
    match 0x002B8808 and 0x002B88A8 respectively, including alignment.
    The final eight at 0x002BB718 match the jump at 0x0023DD68. These
    two new boundaries raise the function count to 8,539. Shibuki C
    reads its instance at 0x002B9ECC, writes it at 0x002B9F44 and
    clears it at 0x002B9FB4, all through gp-0x2080.
  - The lens flare setup stores one allocation at 0x003FC6D4 and
    0x003FC6D8. The draw routine loads the first at 0x002915BC and
    changes the active pointer at 0x0029163C. The model closes the
    ring by copying vertex one after the 16 rotated vertices.
  - CreateInstance forms 0x00288A98 at 0x0028919C and 0x002891A0
    before storing the draw callback. Qualifying this ObjDraw by
    its owner leaves the other two at 0x00100158 and 0x001AD598.
    ObjInit and ObjDelete surround ObjMain. The VU sequence starting
    at 0x00289324 normalises xyz and preserves w.
  - Itemptcl A reloads the packet fields after the colour loop at
    0x0027B860 and the model cursor at 0x0027B9E8. Its caller passes
    the scratchpad address 0x700001D0. Shizuku A and Shibuki C reuse
    the billboard projection sequence with different scalar work.

- **Contributor engine, Wave 43** (2026-12-27). Retail disassembly and pinned checks. The callback split and
  shared sound declaration each preserved all results and verified
  5,244 entries in separate full runs.
  - 0x00273A74 and 0x00273A84 form 0x00274DA0. Stores at 0x00273B34
    and 0x00273B3C install it as two draw callbacks. The body follows
    a return at 0x00274D94 and branches back to 0x00273F30. This splits
    an existing span and raises the denominator to 8,537 functions.
  - The Bubble and Hanabi draw routines share the same 74 VU operations.
    Both write UV, colour and projected coordinates for two vertices.
    The clip tests combine the two depth and visibility results before
    setting the high bit. Their matrix scales and colours differ.
  - 0x002659A0 jumps directly to hSeKeyOn. Its void wrapper matches
    eight bytes. It follows the call to abSetExpcntA at 0x00265960
    and precedes abEffectLoad, so it is placed with the explosion code.
    Hanabi and Lightning share the CSound declaration.
  - Smoke A steps back 0x60 bytes before asking for the first particle
    at 0x002C5734. The two cursors are stored at sp+0x10 and sp+0.
    Its update adds the speed and acceleration vectors, tests the
    lifetime and wraps the angle.

- **Contributor engine, Wave 42** (2026-12-27). Retail disassembly, pinned comparisons and a full link check.
  - The Switch call sequence at 0x002CD754 and 0x002CD7A4..0x002CD7C4
    copies 16 bytes from 0x003F1670. The four little-endian counts
    are 3, 4, 6 and 24. The next table starts at 0x003F1680.
  - Sharing the existing fixed model layout makes the 0x40-byte base
    available to Taki B. The 0x60-byte allocation at 0x002D41B4
    includes the offset at +0x40 and the halfword at +0x50.
    Keeping the failed creation result in a boolean accounts for the
    branch at 0x002D41FC. The demo places the factory in ab_taki_b.cc.
  - Taki B initially lacked a definition of CObjFixedModel::Init.
    The conversions at 0x0026BF9C and 0x0026BFE8 use vf2 and vf1,
    followed by scaling by 16. The two bounds have w set to one.
    Four isolated checks for the map, shared class declarations,
    access to CClipBox and VU helper each changed zero results and
    verified 5,236 entries.
  - Houshi interpolates all four components at 0x00276A90 and wraps
    in camera space. Shibuki appends at most 150 requests, keeping
    separate quadword copies of the colour and position.

- **Contributor engine, Wave 41** (2026-12-27). Retail disassembly and two isolated map comparisons, each with
  zero changes and 5,225 verified entries.
  - All 489 direct calls to the four identical projection stubs use
    `abVu0RotTransPers` at 0x0023DD68. Each jumps to 0x002D9998.
    The copies at 0x0024E480, 0x0025E0D8 and 0x002C5B58 now have
    address names. The five calls to the two stubs for 0x002EDDD8 use
    0x002EDE00. The copy at 0x002F2FD8 also has an address name.
  - 0x00242030 and 0x0024203C form 0x00243428, stored twice at
    0x002420E8/EC. This separate callback follows the return at
    0x0024341C and tail-calls 0x00241E10. The split raises the function
    denominator from 8,535 to 8,536 without adding mapped bytes.
    The zero and one results at 0x00242ED4 and 0x002433E8 explain the
    boolean result used in the declaration of the draw pass.
  - The calls at 0x002C7D54, 0x002C8284 and 0x002C83F4 all target
    0x002C6B60. The speculative name with a trailing question mark
    is now an address name. Smoke E keeps its offset pointer. Enemy
    Wave A either uses the camera matrix or stores its own copy.

- **Contributor engine, Wave 40** (2026-12-27). Retail `kl2.py asm` and pinned comparisons.
  - The matrix application, the Itemptcl initialiser names and the xyz
    addition passed three separate full comparisons, each with zero
    changes and 5,206 verified entries. The two Kiryu A routines at
    0x0028B820 and 0x0028B968 apply the same matrix. The addition in
    0x0028BAB8 preserves w from the first source.
  - Calls at 0x0027F038, 0x0027ED44 and 0x0027F108 confirm the two B
    initialisers and the C initialiser, respectively. The demo names the
    overloads. The retail allocation at 0x0027F0A4 and both loops use two
    0x170-byte rings. The demo has three. The gradient steps the destination
    before the loop index. Reversing those increments costs five words.
  - Itemptcl A initialises 308 slots in blocks of 44 at 0x0027BBF0. The two
    singleton paths pass different texture and gravity values. Shabon A and
    the board command now keep their explicit addresses for the copies.

- **Contributor engine, Wave 39** (2026-12-27). Retail `kl2.py asm` and pinned comparisons.
  - Three isolated checks covered ee_qword.h and the Jigen and Hoshi
    map entries. Each preserved every baseline result and verified 5,183/5,183.
    The stores at 0x00283EB0/4 and 0x0028400C/10 place the two pairs of
    model pointers relative to gp. The demo gives their names. At 0x00281700
    abJigenDraw reads jigenModel. Copying the first rim vertex after the
    six iterations closes the disk in abInitJigen.
  - Pool A copies its matrix and camera through a2. Updating both monitor
    positions twice on initialisation restores the two Attach paths and
    their callers. The 0x40-byte slot search starts at 0x002A55B8.
  - The three raycrs drawing routines retain their retail bytes with SDK
    transfers. The Fire B path at 0x00268F48 still stores bun0 even if the
    object search fails. The two floats in its signature are inferred from
    the callee and the unchanged caller.
  - Twelve 5,520-byte bodies differ only at +0xF38 and +0xF40. At 0x002BCEB0
    two separate jumps to freemem follow the return. The comparison below
    uses the clean 5,520-byte span at 0x00270C70. No function boundary moved.

- **Contributor engine, Wave 38** (2026-12-27). Retail `kl2.py asm`, reads
  at VA minus 0xFF000 and pinned compiler comparisons.
  - Three separate checks covered the Shabon data symbol, the square root
    and the matrix helpers, in that order. At each step `compare` showed
    zero changes, the JSON matched the baseline byte for byte and `verify`
    proved all 5,168 entries before any TU was integrated.
  - Shabon stores its model pointer at 0x002B2700 and reads it at 0x002B2718,
    0x002B27E4 and 0x002B30FC. gp minus 0x2094 gives 0x003FBFDC. The demo
    names it CObjShabonA::modelData. The 0xC20-byte model has TEX0, texture
    ID and size at +0xC10, +0xC18 and +0xC1C. The draw routine at 0x002B2780
    transfers the model to scratchpad, computes alpha from the light range
    in vision group 13 and projects the scaled billboard. The header cites
    the retail identity, multiplication and translation sequences.
  - Shibuki uses three random components before the vector stores. Its
    particle step applies gravity, scales velocity by 0.99 and reduces alpha.
    The camera distance test at 0x002B6A20 uses the command at work+0x30.
  - GetDistanceXZ at 0x001B2670 returns the result directly. In the split
    helper GCC assigned the second block to route.c in STABS. One block
    with a tied a2 output keeps the four VU instructions at 0x001B26B4
    through 0x001B26C0 together. GCC emits the surrounding COP1 moves.
    Applying this form to GetVectorLenXZ or GetDistanceXYZ costs two words.
  - Five Pool A functions matched in isolation. The global check found
    four unresolved C++ names (both Attach overloads, abSetPoolA and
    CMonitor::Update). All five candidates and their ledger rows were
    excluded. D_3BCCC8 links 0x0029BC88 and 0x0029BF20 to the dispatcher
    at 0x0029C098. Both pass the slot before the first particle to
    0x00253960, which advances by 0x30 before testing its state.
  - The hardware queue still includes eleven retail `vcallms` instructions
    across 616 mapped bytes. In sfxcalc.c nine functions already match
    with inline assembly (448 bytes). The other two are at 0x00218170 and
    0x002181C0 in title.c. For example 0x002145EC and 0x00218178 contain
    0x4A000038. Even inside an audited header this operation is excluded
    by the current rule. The two `vcall` cases of
    `test_reject_non_hardware_even_in_sdk_header` passed. No exemption
    was added and no part of this group was counted.

- **Contributor engine, Wave 37** (2026-12-27). Retail `kl2.py asm`, little-endian
  reads from SLUS at VA minus 0xFF000 and pinned `check --diff` trials.
  - The two ee_vu0.h operations build the wave frame at 0x002FA6AC..0x002FA6C0
    and 0x002FA6D0..0x002FA6F4. The caller clears the grid. The isolated
    header check, a trial CalcNorm declaration and its subsequent removal
    each preserved the full baseline JSON and verified 5,154/5,154.
  - abJigenAnime selects 0x00283918, 0x00283938 or 0x00283D50 from
    0x003BC860 by bun0. The writer at 0x00283D90 stores 2 at +0x24.
    Retail places 0x00284848 and 0x00284AB8 among the Kaze routines.
    Calls at 0x00285474 and 0x002855B0 target the first and 0x002859B0
    targets the second. This supersedes the provisional Jigen grouping.
  - abLocatePtEffect uses 142 entries at 0x003F1410. The FLUSH path
    subtracts Pt2600_FlushOrg at 0x002A9158..0x002A9164. The demo lists
    vf0 at sp+0 and retail has the direction at sp+0x10. Retail retains
    three comparisons through 0x002A90A8. The discarded fourth comparison
    against w = 1 is inferred. Testing only xyz gave 400 of 416 bytes
    and 90 differing words.
  - abSetTakiA reads the width at +0x154 (0x002D0CA0 and 0x002D0CB8),
    written at 0x002D0454. BossHit calls 0x00240FF8 at 0x002424C8
    with work+0x30 in a1. It advances the particle and updates alpha.
    At 0x00242538 no surviving particles leads to disposal. The calls
    at 0x00242310 and 0x00242374 release data and list nodes.
  - Seven 5,536-byte Abe spans share 17 adjacent a2 copies at the same
    offsets. Inspect the boundary before attempting the whole span.
    The 5,520-byte body before 0x002AAD00 has two eight-byte tails.
    Nine 3,552-byte spans share 12 such copies. The Shizuku and Fire B
    bodies at 0x002BCEB0 and 0x0026A7C0 differ only at +0xF38 and
    +0xF40. Both use 236 VU instructions. The corresponding smaller
    pair at 0x002BE6B0 and 0x00269200 differs by 31 words. Kiryu's
    eight spans each use 2 to 12 copies.

- **Contributor engine, Wave 36** (2026-12-27). Retail `kl2.py asm`, literal
  reads and `check --diff` with the pinned compiler.
  - Four isolated versions of ee_vu0.h (square root and integer conversion,
    vector arithmetic, multiply and blend, C++ formatting) each preserved
    the baseline JSON byte for byte and verified 5,132/5,132 before integration.
    CamCCD2 at 0x001BE5AC..0x001BE5C0 uses a2 in both directions. Tying
    the two VU0 operations through that register lets GCC emit both COP1
    moves. A single read/write operand used v0. The C++ front end attributes
    the asm statements to their closing line, so each occupies one source
    line with one instruction per emitted line.
  - The camera literals at 0x003F6E54 and 0x003F6EEC are 4.712388f.
    KloSlidePipe uses 0.43f at 0x003F753C when pressing up. GetMichiSaka
    calls atan2f at 0x001B2650. The nine camera square roots also restore
    the literal layout for OkGetViewAngY and func_001BFAB8. Its vector
    between vec and trs is inferred from the 0xE0 frame and CamCCDCorePos1.
    The latter overwrites the signed direction at 0x001BF43C..0x001BF450.
  - CParticlePoolA::Func calls the segment-plane test at 0x002A2B9C.
    The plane starts at particle +0x20. Command +0x90 supplies the vertices
    at 0x002A29A8. Model data starts at +0x10 with stride 0xE0 at
    0x002A29F0..0x002A2A30. The three-element count comes from the demo
    CModel. Init and Detach confirm the monitor at object +0xC8.
  - In all three klmot projections the compiler switches assembler mode
    after c.lt.s. The assembler adds a nop before the branch. The original
    flagged forms remain in place. No compiler flags or directives changed.

- **Contributor engine, Wave 35** (2026-12-27). Retail `kl2.py asm`,
  `check --diff`, the compiler's `#APP` blocks and the unchanged checker.
  - Of 66 flagged EXACT, eight used only allowed instructions. Three
    `sync` sites in DmaSend_Mac, _mk1DmaTagToIPU and vtIPU_IDCT now use
    ee_sync.h. Five complete VU0 bodies remain flagged (hr_setEnvelopeMatrix,
    vu0_RotTransPers2, Vu0RegisterInit, SetMatrix and SetMatrix4).
    Another 16 had only a `.set noreorder` directive beyond the allowed
    operations. Thirteen matched without it. Three still need different
    scheduling. The other 42 contain excluded operations, including the
    four k_math.c bodies. All 50 remaining flags stay out of the ledger.
  - Each isolated header step (ee_sync.h, ee_vu0.h and two operand trials)
    gave zero changes with `compare` and verified 5,110/5,110 before TU
    integration. ee_vu0.h uses the game's volatile register operands with
    the pinned compiler. Explicit array operands changed register allocation.
    A memory clobber forced a reload in ChkHitPol at +0x264. DrawEvRt
    0x0018E204..0x0018E238 confirms the vf4..vf7 load and projection.
  - At 0x001A8C88 ObjMain converts a 12-bit fractional vector. Slots 14
    and 41 at 0x003EC650 point to 0x001EF0A0 and 0x001CEAC8. ObjKlo's
    slot 3 at table base 0x00375C40 points to KloSlideBehind (0x001AB570).
    In gim_route.c, vitof12 at 0x00220864, 0x0022091C and 0x00220A18
    precedes matrix application with w = 1 for positions and 0 for directions.
    The Y getter leaves f0 untouched on the null gimmick path.
  - Pool A's packet loop calls 0x002A2378 at 0x002A62E4 to set TEX1_2
    to 0x60 and calls the draw callback at 0x002A6448. Only packet setup
    matched. Reusing one C++ `u_long128` temporary with volatile destinations
    reproduced all five adjacent a2 pairs in OnDrEff with zero `#APP` blocks.
    Offsets and scheduling still differ. No adjacent-copy match is claimed.

- **Contributor engine, Wave 34** (2026-12-26). Retail disassembly, data
  reads, demo filenames and `check --diff` support the following groupings.
  - In abGimInit the count precedes the offset array. Indexing that array
    keeps its base in s2 and reproduces the 216-byte function. The loop
    clears 672 texture IDs before loading entries 1 and 0 of each nested
    pack through CTexManager::Load at 0x002D4338. Load uses unsigned
    16-bit indices and stores the return from OkSendTex. Retail assumes valid
    inner packs. abAreaInit and the longer pool resets remain open.
  - Smoke A and Hahen A dispatch through 0x003BE4F0 and 0x003BC7D0.
    Fire B uses three eight-byte member pointers at 0x003BC780, targeting
    0x00268A30, 0x00268B20 and 0x00268CB0. Those bodies remain open.
    Kazedama B uses the three function pointers at 0x003BC8A8.
  - Smoke B stores a model pointer at 0x003FC014 at 0x002C5BE4.
    The 896-byte draw at 0x002C7020 copies 0x90 bytes to scratchpad.
    The otherwise exact update at 0x002C6BB0 needs the VU-dependent
    CParticleSmokeB::Func, so it stays out to preserve a clean link report.
    Keeping a packet pointer after Init matches the alternating buffers.
    Exp01 advances two STQ layers at 0x00261490. An inline traversal
    helper reproduces the 0x70-byte frame at 0x00262A60.
  - Returns and delay slots separate Next from deletion in Exp01,
    Hahen A and Smoke B, and Fire B cleanup from the flag clear.
    Four packet tails separate SendFromSPAD, Init and the transform jump.
    Smoke B also has four adjacent draw callbacks followed by a getter.
    Direct VU code and adjacent a2 quadword copies remain outside this pass.

- **Contributor engine, Wave 33** (2026-12-26). Retail disassembly,
  table reads, demo types and whole-TU checks.
  - The ten mcard functions share the same small data layout and
    sceMcSync outputs at 0x003FC3E0 and 0x003FC3E4. The filename
    follows the retail group between the KL2 wrappers and menu code.
    mcparam_init uses an inline path at +0x1C. At 0x00176728 and
    0x00176750 the stride is 0x40 and the count is ten. The first
    directory entry starts at +0x80. The resulting 0x300-byte
    mc_status at 0x0034C380 ends exactly at 0x0034C680. Both title
    users now include the same definition.
  - kzSTR_Get_StringPtr dispatches through 0x003EC0E0. Cases 4 and 5
    use different tables at 0x0035CD80 and 0x00360CE8. The former
    keeps an address label because the language is uncertain. The
    number buffers occupy 0x200 bytes each at 0x005187D0 and
    0x005189D0. The calls from 0x0017C574 and 0x0017C584 to
    0x00227B50 establish external linkage for nkGetTimerNum.
  - The camera effect walks a pair of rain pointers at 0x003FBFD0
    before reading CObjHoushiA::m_objw at 0x003FBF2C. Using signed
    components from two UV and two XY packet entries reproduces the
    frame draws. The container lookup at 0x0024D008 follows a return
    and stack restore and scans 32 objects at a stride of 0xF0.
    A separate GIF packet initialiser begins at 0x0024D450.
  - Shibuki A uses the singleton at 0x003FBFE0. Its packet initialiser
    at 0x002B88A8 precedes a tail jump at 0x002B88C8. Shibuki B uses
    0x003FBFEC and allocates 75 slots in blocks of 25. Two jumps at
    0x002B9398 and 0x002B93A0 follow the stack restore. The two
    freemem thunks at 0x002B9578 and 0x002B9580 follow a tail call
    and alignment. Both abSetShibukiB entry points matched alone
    but need the unresolved Create method.
  - Aura C adds eight routines including SetScale. Its initialiser
    shares Aura A's scheduling difference. The drawing path still
    has a literal gap alongside a direct VU body.

- **Contributor engine, Wave 32** (2026-12-26). Retail disassembly,
  call sites and whole-TU checks.
  - The eleven title display functions after kzTD_Draw_Window use
    the cloud UV origin and size at 0x003FB770 and 0x003FB778.
    PressStart copies the colour at 0x003FB790 through HI/LO and
    advances the counter at 0x003FB794 through gp. Its first 100
    steps drive the sine fade, with a reset after 120.
  - The jump action at 0x001CC438 branches from +0x390 to the
    shared motion update at +0x410. The route, collision and
    movement helpers now reproduce the same branch.
  - SetTornado and SetTornadoTrans agree with their callers in
    efftornado.c. The environment, smoke and Bezier routines use
    a shared particle layout. The filename tornado.c is inferred
    from the group between title.c and view.c.
  - The dispatcher at 0x002F1880 selects particle drawing by mode.
    Returning SpriteXYZ by value after Set reproduces the packed
    vertex writes at 0x002EFF00 in tk_partman.cc.
  - Aura A uses an instance pointer at 0x003FBE60, loaded at
    0x0023BBC4 and stored at 0x0023BC14. Its reservation test
    reads a halfword at +0xD0. The manager, list and particle
    routines add 20 matches alongside the two GIF helpers.

- **Contributor engine, Wave 31** (2026-12-26). Retail disassembly,
  demo symbols and whole-TU checks.
  - The twelve name entry routines include the 3,096-byte job at
    0x00184530. Both ten-halfword transfers begin at name[1] and
    reach pad and sound. A union exposes the combined storage.
    The overlap check steps through four user records at a stride of
    0x720. The panel draw at 0x001846C4 addresses GCOL_PSH at
    0x003FB680 through gp-0x29F0.
  - The demo G_Wnd10 counterpart calls OkGupWndSub and returns
    at 0x001CEE80, restoring the stack at 0x001CEE84. A separate
    139-case vision switch starts at 0x001CEE88. Its placement in
    okgwnd10.c is provisional by adjacency. No direct caller was found.
  - The missile movement paths use separate copies of the same
    HITTBL2 initialiser at 0x003EE0E0 and 0x003EE0F0. Within each
    pair the compiler shares the literal. This supports separate
    okmmis00.c and okmmis01.c TUs. The route initialiser's local
    layout follows its world counterpart.
  - Eight additions bring ht_bcommon.c to 110 EXACT. These include
    the 912-byte htDrawHatData and retail draw entry points that
    return immediately. The path at 0x00128F08 still references
    htBMyuDelete, which is static in ht_bmyu.c.

- **Contributor engine, Wave 30** (2026-12-26). Retail disassembly,
  demo types and whole-TU checks.
  - ab_worklist.h shares the anonymous particle slots, pools and list
    cleanup from ab_objfunc.cc. All 192 results in ab_objfunc.cc remain
    EXACT. Pool A builds a list of 36 slots in blocks of nine. The
    Bubble A and Shizuku A Next loops at 0x00246298 and 0x002BE660
    advance by 0x110 and 0x20 with flags at +0xB0 and +0 respectively.
    The singleton stores identify 0x003FBE78 and 0x003FBFF8.
  - Switch A has independent jumps to freemem at 0x002CED68 and
    0x002CEEC0. Separate GIF packet initialisers follow SendFromSPAD
    at 0x00258DE8, 0x0027D9B8 and 0x002949A0. Each ends before a
    tail jump. Lightning A has two more entries at 0x002949C8 and
    0x002949D0. Houshi A installs 0x00278AB8 as a callback at
    0x0027751C..0x00277524, after the preceding function returns.
  - Lightning A stores its OBJWORK pointer at 0x003FBFA4 and sets
    bun0 through that pointer at 0x00293528. Houshi A uses 0x003FBF2C.
    Bubble B and Itemptcl A singleton pointers precede the model
    data and table pointers at 0x003FBF34..0x003FBF40. abGetColor
    selects among the seven RGBA vectors at 0x003BC7F0.
  - abEffectLoad and its two helpers matched in isolation. The
    dependency through CObjShizukuA::Instance and Init still needs
    CObjwork<CParticleShizukuA>::Reset. The independent subset
    links cleanly. Bubble A's Instance path needs OnDrEff, which
    uses the excluded $a2 vector copy at 0x00245D60.

- **Contributor engine, Wave 29** (2026-12-26). Retail disassembly,
  section comparisons and whole-TU checks.
  - Both CBasicPad::Update switches recognise the JogCon (0x300).
    Read handles pressure entry in phase 0x31 and shares the wait path
    across 0x21, 0x32 and 0x3A. The combined id and exec_status load
    follows the status store at Read+0x20C.
  - At 0x001D7CA8 the demo M_Cam02 correspondence gives the camera
    track at tekidata+0xAC, stride 0x120. Retail uses reg5 for the
    target and time3 for both Z intervals. The string at 0x003FBE00 in
    okvagnameN is "ERROR".
  - h_test.c uses a 98-word playlist at 0x0034BF98 with four runs
    of indices 0..23 and a final zero. hTestPPT stores the request
    ID at 0x003FC2F4 and reloads it at 0x0017013C for hPptStop.
    The volume step is 0.002f. The 748 bytes of .sdata, 848 bytes
    of relocated .data and 52 bytes of .lit4 agree with retail.
    The two words at 0x003FAB20 are 50 and 1. Their use is unknown.

- **Contributor engine, Wave 28** (2026-12-26). Retail `kl2.py asm`,
  vtable reads and whole-TU checks.
  - htBoss06 returns early for bun0 >= 55. The calls at 0x00150170 and
    0x00150188 then compile as jal. The literal chain from 0x003F69C8
    through 0x003F6A08 holds for all 26 new matches. SubDash05 checks
    frames 27 and 95 and each foot independently. Seven empty handlers
    are actual table targets, including slots at 0x003379E8 and 0x00337BF0.
  - At 0x003F1D88..0x003F1E27 four 0x28-byte vtables point to type
    information for TakaEffEngineSmoke, TakaEffElmCol, TakaEffVeil and
    TakaEffElement. Their constructors store the vptr at +0x40.
    The shared declarations preserve the original CreateEff matches.
    The element glow writes alpha, then both scales, then flags. The
    smoke update reads the literal at 0x003FA1BC. The constructor at
    0x002E02F0 also matched in isolation but requires TakaBarrier::ctor.
  - drawJL only reserves and releases 0x50 bytes. Demo 0x001BBBE8
    identifies a vector and a matrix in that frame. Retesting the other
    17 scalar candidates still split .lit4 between 0x003F86BC,
    0x003F870C, 0x003F873C and 0x003F87E4.

- **Contributor engine, Wave 27** (2026-12-26). Retail `kl2.py asm`,
  instruction scans and whole-TU checks.
  - In ab_objfunc.cc an iterator assignment returning a copy, as in the
    demo list types, reproduces the final stores at 0x00298630. The same
    form works for 21 cleanups. The other matches are 59 deallocation
    thunks, four Next bodies, one CopyToSPAD and one work reset.
    Seventeen thunks start after a return and stack restore or another
    thunk. Each has the same jump to freemem and empty delay slot as
    adjacent mapped copies. At 0x002989E0 and 0x00298DE0/E8 they follow
    Next. No direct call sites were found. Both maps together changed
    zero previous results.
  - The traversal pilot reached the 308-byte body and 0xA0 frame. A
    copy followed by decrement and return allocates the first pointers
    in a1/a2 but saves the adjusted value at +0x68. Retail preserves
    both the original at sp+0x40 and the result at sp+0x20. Returning
    a new iterator directly gives 296 bytes. Stopped after 15 hypotheses.
  - Demo objsub.c identifies OkZHitJob. Case 54 at 0x001B9164 branches
    to the epilogue with a hitram store and no return value assignment.
    In oktminit.c the 152 model IDs come from the retail branch tree
    and return slots. Duplicate results use separate case returns. The
    neighbouring 80..83 selector remains unnamed. OktModelInit calls
    GetSfxObjectData twice, then SetObjEffDraw for the mirror.
  - In object.c the 128 motion records and 936 labels at 0x00396E00
    produced eight potential matches but exposed an unconfirmed local
    static in SfxObjBallClipCheck. Its five outputs at 0x00648780..C0
    agree with the map. GCC emits TmpIVector.111. Kept the original TU
    to avoid changing DIFFER to ERROR. In okio.c isolating OkLoad_gim
    without the TIM tables would break five earlier matches.

- **Contributor engine, Wave 26** (2026-12-26). Retail `kl2.py asm`,
  table reads and whole-TU checks.
  - GetLocalMotion restores the OutMode switch at 0x003EF870. MotionMix,
    SetBaseMatrix and DecodeMotion now agree on the section placement.
    Demo locals at 0x001D5200 support the motion stack layout. DecodeMotion
    uses M_PI / 32768.0 and double precision for the
    full turn (2 * M_PI). The two existing asm bodies remain uncounted.
  - Demo ab_expcnt_a.cc groups the three routines from 0x00263CC8.
    The load at 0x00263ECC and clear at 0x00292E34 use gp-0x20D0.
    The call at 0x00264378 reaches the lightning particle search via
    0x00293098. This identifies CObjLightningA::m_instance at 0x003FBFA0.
  - abObjExpcntA loads 0x003BC770 at 0x00263CCC/D4 and indexes it
    by bun0. Its first three words select 0x00263A70, 0x00263A78 and
    0x00263CC0. Both maps distinguish this ObjFuncTbl from the two
    namesakes. The table remains external. The main callback uses direct
    VU0 at 0x00263B88..94.

- **Contributor engine, Wave 25** (2026-12-26). Retail `kl2.py asm`,
  literal reads and whole-TU checks.
  - At 0x00196D0C/10 the screen base is 0x0036E530. The draw environment
    calls at 0x00197014/34 use +0x1C0 and +0x240. The count at +0x1A0
    is read at 0x00195EB4 for DMA from +0x1B0. At 0x00195F00 the texture
    environment is 0x0036E8A0, +0xB0 from the base loaded at 0x00195F24/28
    with ALPHA and its register ID at +0xF0/F8. These uses identify nkScr
    and nkff independently of the distance between them.
  - hrPtMain restores and saves the first camera field at 0x0010B57C/84
    and 0x0010B7F0/F4. Both loops copy between 0x003FCA70 and the start
    of the camera. Five 0x50-byte records agree with the demo PCAMSC
    temporaries starting at ptmp_wp. Separately, 0x00107654..70 copies
    "Map" from 0x003FA450 to 0x003FCC20 and calls hr_stage_no.
    Adding the three names to both maps alone resolved four ERRORs.
  - The clip limits at 0x003F90E0/F0 and 0x003F9100 are 16777215.0f.
    SfxSkinCalc at +0x39C sends from 0xF0002230, the DMA packet written
    at scratchpad offset 0x2230. The VU helpers remain excluded.

- **Contributor engine, Wave 24** (2026-12-26). Retail `kl2.py asm`, data
  inspection and whole-TU checks.
  - The initialiser at 0x002FDEB0 calls 0x002FD860 and 0x002FD9E8.
    Their objects are 0x2808 bytes apart, consistent with two words and
    512 requests of 20 bytes each. The sound routines cover double
    buffering and volume fades. The allocator returns at 0x002FDF94
    and 0x002FDF9C. A separate getter at 0x002FDFA8 reads +8.
  - The address pairs ending at 0x002DE748/948 select two vectors
    at 0x003C03D0 and three pairs at 0x003C03F0. The latter contain
    extents of 10, 20 and 20. The gp-relative pairs at 0x002DE6F0/F8
    and 0x002DE8E0/900 identify two UV arrays of eight bytes each.
  - Among the remaining manager spans, 45 repeat calls to the same
    Next routine around a particle callback. The 312 and 328 byte
    examples still differ in the first iterator loop. Seven 320 byte
    spans also include a separate jump to freemem after the return.

- **Contributor engine, Wave 23** (2026-12-26). Retail `kl2.py asm` and TU checks.
  - Movie strings at 0x003F2E60..2EFF identify aSevenMovie and aMemoryBuffer.
    The address pair at 0x002FE0F4/FC reaches 0x003D94D8. The gp-relative
    reads at 0x002FF6B4/E4 locate the movie pointer and argument. The 16
    matches cover initialisation, buffering and playback states. The picture
    composition path at 0x002FE9F8 was later matched in Stage 10B.
  - The vtable word at 0x003F1D7C points to 0x002E03D8 after the return
    and padding at 0x002E03CC..D4. This method passes the sprite at +0x50
    to TakaOT::AddPrim. The file name tk_2de630.cc is provisional.
  - In ab_objfunc.cc the 24 Next copies have a halfword reservation flag,
    the free pointer at +0xC and strides from 0x10 to 0x1A0. Calls at
    0x00299218 and 0x00299288 select the 0x30 stride at 0x00299148.

- **Contributor engine, Wave 22** (2026-12-26). Retail `kl2.py asm`, word
  scans and whole-TU checks.
  - abObjFunc reads ObjJTbl (0x003BC8B8). Sixty Update bodies from
    0x002982A0 through 0x0029F370 each load a separate base in
    0x003BC9E0..0x003BCF68. Each table holds three 8-byte member pointers
    with 0xFFFF0000 and a mapped function address. The halfword adjustment
    and indirect call at 0x00298310..31C support the common dispatch type.
    The object types behind the anonymous rows remain unknown. All 21
    manager cleanup paths call a clear routine and a freemem thunk before
    the tail jump to abEraseObjwork. Both maps together changed zero
    previous results before source integration.
  - ht_boss06.c uses ObjBoss06SubTbl and exposes the jump vector at
    +0x850 and boss clear flag at +0x44. In motsys.c the two key searches
    advance after testing the interval. The angular scale at 0x003F90B8
    matches M_PI / 32768.0. Two existing asm matches remain unrecorded.

- **Contributor engine, Wave 21** (2026-12-26). Retail `kl2.py asm` and TU checks.
  - At 0x002FE9F8 the movie path calls sceMpegGetPicture and the existing
    GIF helpers. The adjacent bodies at 0x002FEF30 through 0x002FF520
    match ten GifPacket::Add specialisations and the sprite packet builder.
    The last calls 0x002E3C18. The filename tk_mpeg.cc is provisional.
  - The table at 0x00355380 points to 0x0017A4C0 and 0x0017A4E0.
    kzObjTest returns at 0x0017A6AC with its delay slot and one padding
    word before the separate jr ra at 0x0017A6B8. Demo objtest.c has the
    same sequence and sizes (52 and 8 bytes), supporting kzSetObjTest
    and the new boundary in both maps. The three static functions keep
    address labels to distinguish the Abe namesakes.

- **Contributor engine, Wave 20** (2026-12-23). Retail `kl2.py asm`, SLUS
  word scans and whole-TU `check` with `-O2 -gstabs -fno-exceptions`.
  - **AddEffect**. The 38 entries at 0x003F2230 reach 22 destinations in
    0x002E7930 (11,976 bytes). The seven directly called constructors
    are CWave, CRadioMan, CBezierMan, CPp1306Man, CSsmkMan, CPp2601Man
    and CPp2700Man. Each already matched, as did randMT::srand and list
    insertion at 0x002EB1E8. The switch and 0x002EA7F8 now match together.
    TkAddEffect returns the boolean at 0x002FCB54. This closes the link
    for TkAddPpEffect, 0x002FCB60 and CWave::Execute (0x002FA878).
  - **Storage**. Both maps separate EffectManObj (0x003FC118) from
    D_3FC11C, cleared at 0x002EB3C8 and filled by 0x002EA7F8 for IDs
    15, 31 and 32. In tk_effect_pool.h, CanAlloc checks capacity and
    TakeReserved clears the pointer inside operator new (cases 29/38).
    tk_effect.h declares the CTkEffect pointer result. tk_tkeffect.h
    shares the type at +0, packet at +8, timing and parameters at +0x30
    and +0x34, and age at +0x38 (0x002E6860, 0x002EC4A0). The two lhu
    at 0x002EA7AC/B0 read D_3FC11A. SetId and SetSubId store halfwords
    at +0x3C/3E. The CEffect prefix preserves the pointer overload at
    0x002EB060. The class hierarchy is inferred. The stores in 0x002E6860
    and 0x002F61B8 identify D_3FC110 and D_3FC148.
  - **Layouts**. tk_effects.h shares the concrete classes, including
    CMirror's four default-constructed vectors. tk_line.h models the
    +0x40 vptr and 0x70 derived stride in case 22 (0x002E9654).
    tk_partman.h uses the +0x34 vptr, +0x18 z and +0x23 alpha fields
    in the particle paths. The PP array strides and counts agree with
    their accessors. tk_wave.h shares the grid from 0x002FA178 and
    0x002FBA70. CLoadPlate calls CWave::Execute at 0x002EDE54, then
    uses state, duration and opacity at +0x2518/1C/20. With nonzero
    state and opacity, retail leaves the params pointer in v0. The
    matching source falls off the end, which is undefined in C++.
  - **Sprites**. taka_spr.h shares the layouts used by the constructors
    from 0x002E0580 through 0x002E2F88 and the five effect constructors
    from 0x002DBC08 through 0x002DCD10. Address pairs in the Jishin2
    and Sphere paths identify 0x003C0300/320/340/368 (low halves at
    0x002DBD50, 0x002DC364, 0x002DC224 and 0x002DBD68 respectively).
  - **Maps**. RTTI functions at table +4 lead to the length-prefixed
    names of all 38 new vtables in both maps. Six effect tables start
    at 0x003F1BD0, nine sprite tables at 0x003F1E90, the CAccel pair at
    0x003F20D8. The remaining 21 cover the 18 switch dependencies and
    CLineMan, CLine and CPartMan. Constructor names follow the vptr
    stores and initialisation sequences. The maps rename 22 starts and
    add CLine and CPart constructor boundaries. Of the 43 new starts
    in symbol_addrs_all.txt, 20 are targets of new table slots and three
    are PP Execute slots at +0x14 of 0x003F2620/26A0/2730. The remaining
    boundaries follow returns or tail jumps and their delay slots,
    including 0x002E44C0/D0 and 0x002EDD10. A table reference alone
    gives no credit for the method body.

- **Contributor engine, Wave 19** (2026-12-23). Retail `kl2.py asm`, SLUS
  word scans and `check SRC --diff` with the standard C++ flags.
  - **TakaEffectManager**. Both maps remove 0x002DD44C and 0x002DD4AC.
    They continue cases in taka_EffCreate (table at 0x003F19E0). The calls
    at 0x002DD458 and 0x002DD4B8 target 0x002DDC08 and 0x002DDDE8.
    All ten CreateEff specialisations share the 32-slot search, allocation
    through 0x002DE5D0 and virtual Init. Only the allocation sizes and
    constructor calls differ. The second switch at 0x003F1A30 dispatches
    18 IDs. Initialisation places the packet at +0x80 and TakaOT at +0xB0.
  - **Effects**. The store at 0x002EB3C8 clears the buffer at 0x003FC11C
    (then modelled as EffectManObj +4, corrected in Wave 20). tk_tkeffect.h shares
    CTkEffect between CMoveGim, CWave and the particle managers. The
    CWave constructor stores the base and derived vtables at +0x7FC
    (0x003F21E8 and 0x003F2B18) and seeds randMT at +0x40. The fifth
    slot belongs to the derived classes. The packet builders at 0x002EB3D8
    through 0x002EB8C8 use signed dimensions from u16 texture fields.
    A u64 loop count before the EOP bit matched 0x002E20A8.
  - **Particles**. Both maps name six constructors and their vtables from
    the stores at +0x7FC and the RTTI reached through the first entry.
    CBezierMan uses 0x003F2158 and CPart at 0x003F2590. CPp1306Man,
    CPp2601Man, CPp2700Man, CRadioMan and CSsmkMan use 0x003F2620,
    0x003F26A0, 0x003F2730, 0x003F27B0 and 0x003F28F8. Each is followed
    at +0x38 by its particle table. tk_partman.h models age, active and
    life at +0/+2/+6 (0x002F2E50) and the particle vptr at +0x34.
    Slots +0x2C/+0x34 give the twelve array accessors and counts in
    symbol_addrs_all.txt. Particle slot +0xC gives 0x002F2E50 and
    0x002F5498. The four other splits at 0x002E6080, 0x002F2E88,
    0x002F5A88 and 0x002F71B8 follow returns and delay slots.
    Class layouts, virtual declarations and TU names remain provisional.
  - **AddEffect**. Wave 19 matched the seven direct constructors.
    Wave 20 subsequently matched the switch and its callers.
    Skip the $t6 copy at 0x002E5884 and the VU0 path at 0x002F5898.

- **Contributor engine, Wave 18** (2026-12-23). Retail `kl2.py asm`, word
  comparisons in SLUS_201.51 and `check SRC --diff` with the standard C++ flags.
  - **Effects**. The jump at 0x002EDFE8 passes tick in a1 to MainLoop
    (tk_effect.h). In tk_effect_pool.h, using u32 block addresses and a
    distinct state enum reduced MainLoop from 88 differing words to 17
    and then zero. The free routine at 0x002E7128 matches the same
    coalescing logic as MainLoop and both removal paths. The allocator
    at 0x002E73C0 consumes a reserved pointer at +0x3F8 or rounds up
    to 2 KiB blocks. The list initialiser stores 42 at +0x23C (0x002EB3A8).
  - **GIF**. tk_gif.h reproduces 119 A+D helpers and 25 vertex packet
    builders. At 0x002E3888 the counters sit at +4/+8, the tag at +0x10,
    the value at +0x18 and the loop count at +0x20. A signed register
    parameter matched the stores. The builders call 0x002E3C18. Keeping
    the byte count in a u32 before rounding to qwords preserves both
    shifts at 0x002E3E50/58. No movie or SDK helpers were counted.
  - **Boundaries**. In symbol_addrs_all.txt the first 99 splits cover
    96 additional GIF entries (same 0x98 stride, return and delay slot
    as 0x002E3888 or 0x002E3C18), 0x002EC0B8 after the last A+D entry,
    0x002FC228 (vtable word 0x003F2B44) and 0x002FC300 (four active
    flags at stride 0x30 after the return at 0x002FC2F4). Further splits
    at 0x002E40F0 and 0x002EC9E0 follow matching 0xC0 vertex spans.
    Twelve starts from 0x002E70A8 to 0x002E73C0 follow returns and
    alignment. The table at 0x003F21E8 names the first three virtual
    slots in reverse address order after Init.
  - **TU attribution**. Filenames remain provisional. Retail tables at
    0x003F21B0, 0x003F2398, 0x003F29C8 and 0x003F2A00 lead to RTTI
    naming CBlur, CFlash, CTile and CTone at 0x003FC108/128/158/160.
    CMirror, CMoveGim and CPartMan tables at 0x003F24A0/4E8/558
    separate their draw paths. The CWave table at 0x003F2B18 dispatches
    Draw to 0x002FB280. CalcAllWaveHeight uses four waves at +0x800,
    the grid at +0x93C with 0x98 stride and virtual slot +0x2C.
    Per-function matches do not establish whole-TU layout.
  - **Memory and OT**. Both maps drop the question mark on
    TakaMemManager::Alloc. Calls at 0x002DE5E0/608 target 0x002DE4E0,
    which calls AllocBlock at 0x002DE50C. taka_mem.h models the 16-byte
    block with magic 0xA5 at +0xC and used at +0xE. Free checks heap
    base/size at +0x10/14. TakaOT::AddPrim preserves the original OR
    test (0x002E0654). Release calls Free at 0x002E0750/770.
  - **Wrappers**. The missing AddEffect provider blocked integration
    until Wave 20.

- **Contributor engine, Wave 17** (2026-12-23). Retail `kl2.py asm`, binary
  word scans and `check SRC --diff` with the standard C++ flags.
  - **Taka pilot**. The four TUs account for 29 functions and 2,592 mapped
    bytes. The range 0x002DB760 to 0x002FF760 includes other code too,
    e.g. randMT at 0x002FD518 (demo okanoyo/randmt.cc).
    Of 36,864 retail words, 218 have COP2 opcodes, 100 LQC2 and 47 SQC2.
    All 72 adjacent lq/sq pairs with a common transfer register use $t6.
    These are opcode counts, not proof of source-level asm. 0x002FCE90
    mixes vector instructions and quadword copies. The manager code matches
    without either. Prioritise scalar dispatch and list methods in Wave 18.
  - **Two managers**. TakaEffectManager scans 32 pointers, checks UID at
    +4 and dispatches through the vptr at +0x40. The 0x94 map size for
    taka_effman needs review given the +0xC8 store at 0x002DD330.
    The 20-entry switch at 0x003F19E0 branches past mapped starts inside
    taka_EffCreate (0x002DD44C/4AC). Establish boundaries before resuming.
  - **CEffectMan**. tk_effect.h shares the manager layout (buffer at +4,
    loaded at 0x002EAEB4 and cleared at 0x002EAEC8). Both maps distinguish
    IsExistEffect(int) at 0x002EAFF0 by the call at 0x002FCBF8 and halfword
    comparison at 0x002EB02C, versus the pointer overload at 0x002EB060.
    Init stores dat_addr at 0x003FC120 (0x002E753C) and uses 0x003C0620
    and 0x003C0C60 (0x002E7554/58) for two arrays of 42 block descriptors
    and a 64 KiB buffer in 2 KiB units. 0x002EB00C loads the head at
    0x003C0A20+0x230. The list has 43 nodes of 12 bytes. Both maps name
    those four data addresses. TkInit fills 4,096 sine entries. The PP
    setter calls sceVu0CopyVector at 0x002FCDC0, an external call.
  - **MoveGim**. Both maps drop buMakeBackupFileImage at 0x002EF330.
    The vtable at 0x003F24E8 points to that function at +12 and RTTI
    at 0x002EFE78 (+4), with 8CMoveGim at 0x003F2518. The function calls
    0x002E6860 and virtual slot +0x28 then jumps to 0x002EF168. Inspect
    the GIF helpers after the DMA tail jump at 0x002EF68C before tackling
    the oversized 0x002EF378 span. New Taka filenames are provisional.
    Separated retail ranges in tk_effect.cc, tk_effectman.cc and ab_pteff.cc
    preclude whole-TU claims.
  - **Abe**. The two maps name CParticle Next and CopyToSPAD in ab_exp00.cc
    (demo Next at 0x002165C0). Retail calls at 0x00260AA8/AF8 and
    0x0026092C/A3C target 0x0025FCF8 and 0x0025FEF8 with stride 0x40.
    Kiryu stores m_instance at 0x003FBF90 (0x0028C574), loads it at
    0x0028CAAC and sets both draw callbacks to 0x0028DC78 at 0x0028CB28/40.
    The new start loads work at +0x18 and jumps to 0x0028CE98.
    PtEffectManager::Instance returns 0x003FC5F0. Allocation of 0x500
    and stride 0x14 at 0x002A7AA0/D0 give 64 entries. SearchAndDelete
    preserves the one-past-end access at 0x002A7C60 and possible Delete.
  - **Deferred wrappers**. Wave 18 recovered TkMainLoop. Wave 20
    recovered TkAddEffect, func_002FCB60 and TkAddPpEffect.

- **Contributor engine, Wave 16** (2026-12-23). Retail `kl2.py asm`, the demo
  line tables and `check SRC --diff` with the standard C++ flags.
  - **Dome and Sonic**. Putting scale and delta before the texid store and
    TEX0 lookup (demo lines 44, 47, 48) gives the load at 0x0024DDFC and
    store at 0x0024DE08. This admits CoreA Initialize and Dome Init together.
    The demo gives `CVector<float>::Set` a reference result. Returning `*this`
    leaves the integrated comparison unchanged. SonicA Init at 0x002C9040
    sets zoom before an inline colour setter (call at 0x002C985C). OnDelete
    calls Heap::Delete at 0x002C90C4, targeting the freemem jump at 0x002C9898.
    ab_heap.h shares both deletion helpers without importing a second CVector.
  - **Quadword copies**. Scanning adjacent retail words from 0x00240000 to
    0x002DA268 for `lq` followed by `sq` gives 1,187 pairs. All transfer via `$a2`.
    Neither base uses `$a2`. There are 763 single copies and 106 groups at
    0/16/32/48. The demo attributes both Monitor Update copies to ab_vu0.h
    lines 359/371. GCC's `-da` delay-slot dump for Eb Init splits a TImode
    copy across a branch, whereas retail first moves the direction out of a2.
    A helper with a fixed clobber is likely. No tested C++ form reproduced it.
    Both Monitor Init overloads still match alone and need Update.
  - **Particle iteration and DMA**. 15 Next and 24 CopyToSPAD instantiations
    reuse ab_objwork.h. Each retail draw caller selects both targets by jal.
    Next reads a halfword at +0 and advances by the stride used by the DMA
    iterator arithmetic. Switch Func clears that halfword at 0x002CCA5C.
    These accesses support CObject in ab_object.h. For example, 0x00246EA0
    calls 0x00245FC8 (0x20), 0x00246D1C calls 0x002462E8, and the same caller
    uses Bubble's draw environment at 0x00244828. Houshi advances by 0x40,
    despite the demo's 0x30. Hanabi B belongs to ab_hanabi_a.cc in the demo.
    For nine draws that call a distant Next we recorded only the local DMA
    copy from this template pair. Particle names and TU assignments are inferred
    from these calls, matched siblings and demo alignment. No further standalone
    Wave 15 draw environment was found. Itemptcl A also accepts ParticleClamp.
  - **Models**. ab_particle_model.h shares the 17-point Lightning and
    24-point Sonic initialisers. The six gp-relative pointer stores and
    corresponding loads below follow `getBuff` and feed draw code. Addresses
    are hexadecimal. The demo supports the static member names.

    | Model user | Store | Pointer | Load |
    |---|---|---|---|
    | Elvil A | 2560D4 | 3FBEAC | 258418 |
    | Elvil C | 258E6C | 3FBEB0 | 25A6C0 |
    | Elvil D | 25ACEC | 3FBEA8 | 25C6C8 |
    | Lightning A | 291E80 | 3FBFA8 | 2943E8 |
    | Sonic A | 2C8FC4 | 3FC018 | 2C9134 |
    | Switch A | 2CC5FC | 3FC028 | 2CE7B8 |

  - **Particle commands**. The calls at 0x00256E84, 0x002599BC, 0x0025B9BC
    and 0x002CD6B4 pass the command at +0x30 to the Elvil A/C/D and Switch A
    Init methods. The rndnum recurrence at 0x002CC980..A8 also appears in
    Elvil and Itemptcl B (ab_random.h). Retail Elvil A writes three width
    slots at +0x140/144/148 and updates rotation at +0x14C, four bytes later
    than the demo. Switch Func at 0x002CC9F0 has callers at 0x00299E08,
    0x002CDBB0 and 0x002CDD70. Lightning takes a texture ID from a0 at
    0x00291E18/68, unlike the demo. As in earlier waves, intervening functions
    are missing and the checker establishes individual matches only.
- **Contributor engine, Wave 15** (2026-12-23). Retail disassembly and
  `check SRC --diff` with the standard C++ flags establish the following.
  - **Particle draw environments**. The 18 packet builders from 0x00240BB8
    to 0x002D6268 share TEX0 field assignments and CLAMP packing. At
    0x002CC678 the model loads use +0x310 and +0x318. The masks clear TCC,
    TFX and CSM and set CSA and CLD to 1. In ab_particle_env.h template
    constants also reproduce TCC=1 and TFX=1 variants. Houshi and Ougu
    read TEX0 before TEXFLUSH. Model names and TU assignments are inferred
    from adjacent initialisers and demo alignment. In particular the
    Search/Next pairs at 0x00248740/7D0 and 0x0024B1B0/B240 indicate Buppy B
    then BuppyStone A despite the map label at 0x00249AE8.
  - **Kaze alpha**. The 64-bit load at 0x00284534 and store at 0x00285600
    use gp-0x2118. Both maps name these eight bytes D_3FBF58. The load
    feeds ALPHA_2. The initial zero alone cannot establish TU ownership.
  - **Pool DMA**. CopyToSPAD at 0x002A5848 uses 0x70-byte particles and
    writes D9 at offsets 0x80, 0x10, 0x20 and 0. Volatile base and capacity
    are inferred from the observed access order. Monitor Init at 0x002A6740
    and 0x002A6780 matched separately but both need Update, so remain out.
  - **Stopped candidates**. CoreA Initialize needed Dome Init. Its
    integer colour setter and TEX0 variations gave three identical 2-word
    misses. Enemy wave Init and OnMain and pool Update still require the
    vector copy through a2. Direct VU0 paths were left alone.
- **Contributor engine, Wave 14** (2026-12-23). Evidence from `kl2.py asm`,
  retail tables and `check` with the standard C++ flags. Addresses below are
  retail. File grouping for Aura C, the effect table and switches is inferred.
  - **Packet providers**. At 0x0025308C/33CC and 0x00253440/360C, the calls select 0x0023DD48 and 0x0023DCA8. Even
    0x0024D5B8/DC4C uses this pair. Both maps use the demo's GCC names for
    these definitions in ab_aura_a.cc. Four other named pairs remain.
    In ab_packet.h, Init takes a buffer and SendFromSPAD takes no argument.
    Assigning end before the two tag pointers reproduces the stores at
    0x0023DD50..60. abAlphaFill and abEff2Begin share the draw environment
    at gp-0x1FF0, reading scissor, frame and XY offset at +0x30, +0 and +0x20.
  - **Object deletion**. The callback tables at 0x003BCD40/58 share 0x0026C050.
    Both that method and CoreA call a Heap::Delete tail jump to freemem
    (0x0026C978 and 0x0024E3B8) then jump to 0x0023F998, which clears stat0
    at +0x1C. ab_util.h shares the template declarations and Heap definition.
    The object tag in the map follows OBJWORK here, versus _objwork in the demo.
    The store at 0x0024D498 identifies CoreA modelData at 0x003FBE90.
    Wave 16 supplies CDomeModel::Init and records CoreA::Initialize.
  - **Effects and switches**. The two seven-entry callback arrays copied at
    0x002558E0 and in Delete are at 0x003F0DC0/E0. They remain external.
    The 15 command handlers at 0x003BC730 dispatch eight-byte records.
    Create and Delete replace slot 1 with 0x002558C8 and 0x00255948.
    The switch calls at 0x002CF3B0/F8 pass 0x003BC690 and distinguish
    Delete(int) at 0x00255E70. ab_effecttable.h shares the layout, with
    status at +0x10. Switch Update uses one bank of 32 flags and virtual
    calls through +4. Initialize still needs ten switch objects and vtables.
  - **Waves and shadows**. ab_object.h adds EbWaveA modelData and methods.
    The store at 0x0025CCF8 and loads at 0x0025CD64/DE4 place the pointer
    at 0x003FBEB4. Three models of 0x320 bytes use texture indices 11, 22, 11.
    The two main2-related ERRORs predate this wave. At 0x002B3938..39A4
    two matrix tables start at 0x00658040 with stride 0x2010, draw count
    +0x2000. The pointers at 0x003FC764/68 swap via 0x002B4520. The model
    at 0x0065C060 holds 32 points followed by three colours at +0x200.
  - **Pool**. The two Detach methods walk monitors at this+0xC8, stride
    0x40, testing type +0x3E and pointer +0x30. The jumps at 0x002A3938,
    0x002A39A0 and 0x002A3A10 distinguish the SFX Attach/Detach and OBJWORK
    Attach methods. Calls at 0x002A3270/337C distinguish the two monitor Init
    overloads. GCC names reflect current tags. Instance loads 0x003FBFB8
    at 0x002A2F54. Six wrappers and both Init methods match separately but
    still need C++ definitions. No new evidence for Itemptcl A/B vector copies
    or texture ordering. Direct VU0 paths remain out of scope.

## Blockers

- **Taka (Wave 20)**. Stage 19B matched the standalone CWarpMan
  constructor (0x002F9E00). The ledger includes CStartPlate (0x002F83B0) and both
  line constructors (0x002EDC30 and 0x002EDD70). The paired interface
  and implementation pragmas in Stage 18B preserve inlining in derived
  effects. The line object still needs the retail order described above.
  CWave::Draw uses VU0. Stage 10B resolved 0x002EC100 by comparing two
  projection frames. See Near misses for virtual methods still in progress.

1. **C/C++ integration (Phase 3B).** The assembly baseline links. Replacing a range needs evidence
   for the entire object's code and data placement, including local literals, alignment, names
   and cross-object references. The present linker script accepts only the split input sections.
   [Investigation completed](phase3b-plan.md) (2026-12-12). Pinned ld rejected all 188 checker
   objects at `.symtab`. `hr_bgwk.c` had three text bases until [stage 10A](phase3b-plan.md#stage-10a).
   The `objkazd.c` example below is historical. Stage 3 resolved one positive link
   with a separate Gold pin. Stage 4 proved causality for that interval. Stage 5
   blocked admission because the manifests could certify incomplete or changed evidence.
   Stages 3 and 4 passed their reopened checks. The second audit independently
   blocked admission on stage 3 manifest identity. Stage 2 was the last
   fully validated gate at that point. STD-3 passed its scoped recheck.
   The subsequent stage 5 audit cleared both failures for the qualified
   `drawof.o` only. Stage 6 qualified three further inputs separately.
   Stage 7 resolved the [late-local collision](toolchain.md#stage-7) for
   the original HT pair on the reader revision. [Stage 8](phase3b-plan.md#stage-8)
   stopped before linking the current pair. The 110 recorded functions of
   `ht_bcommon.o` imply seven text bases. At the old base, offset 0x608
   puts `htDrawEff3DSpriteTex3` at the start of `htDrawNowScr2Eff`.
   Neither the three-provider nor the four-provider link ran.
   [Stage 9A](phase3b-plan.md#stage-9a) qualified separate batches
   without the expanded object. The seven-base conflict remains open.
2. **The data block at retail 0x003FA830 to 0x003FA838** (Near misses, `h_str.c` and `h_cdvd.c`): which TU
   defines the `KlTable`/`FileData`, `PptTable` and `BgmTable` pointers decides about 53 functions. Since
   Phase 2C the link order narrows it to `h_menu.c`, `h_packet.c`, `h_pad.c`, `h_rpc.c` or a file `src/`
   lacks (Findings), but nothing here names the file (Open decisions). Phase 2B established the order the
   defining file must give them (`FileData`, `BgmTable`, `PptTable`, the `HEADPACK.BIN` entries 0, 1, 2);
   the port inlines the tables and does not answer.
3. **IOP (`iop/`) and VU (`vu/`) sources** remain outside the build. Phase 3A preserves VU bytes.

## Maintainer decisions

Taken on 2026-12-03, at the end of Phase 0. Changing any of them is again a maintainer decision.

- **Checker rules**: the strict rules added after the two audits stand, and so does the removal of the
  11 unproven ledger entries.
- **Function match and TU match are separate.** A function proven EXACT counts on its own, even when its
  TU's functions imply different code bases. A TU counts as fully matching only when every function and
  every data item it defines match and they imply one place per section, code included; a layout
  inconsistency is recorded here and keeps the TU from that status. No tool reports TU matches yet.
- **`src/nakano/objkazd.c`** keeps its 6 ledger entries: each is proven at its own map address, with no
  ambiguous identity or relocation (below). The TU is not fully matching: `ObjIki` is 0x40 bytes too
  long, so the 3 entries before it place `.text` at 0x001A5CA0 and the 3 after it at 0x001A5C60.
  - `DrawKazdMir`, `DrawKazd`, `ObjModoWait`, `ObjWait` and `ObjKazd` each have one map entry.
  - `ObjInit` has 28, but the map lists the one at 0x001A5CB0 right after `DrawKazd`, where `verify`
    pins it, and nothing between them depends on `ObjIki`.
  - The checker makes a function ERROR when a callee or global it references is ambiguous, so EXACT
    already excludes ambiguous relocations; the static function table is checked by layout.
- **C++ names**: verify mangled names and `extern "C"` linkage once evidence allows it, for example the
  demo's debug symbols. Until then they are an open limit (docs/matching.md), never filled in by
  guessing. Ambiguous names stay ERROR. For example, the 22 `src/nakano/nkpad.cc` entries are declared
  `extern "C"` by the source; the demo's symbol table names 21 of them unmangled (audit), which is
  auxiliary evidence only.
- **Inline asm** (updated over `3205991`). Flagged functions never count. Only compiler-generated
  functions whose every asm block has audited header provenance and exclusively allowlisted hardware
  instructions qualify for the exception (docs/matching.md). No labels, control flow or game-body
  asm qualify. The Pool A decision above covers quadword transfers.
- **Sony SDK**: anyone who owns a legally obtained copy may use it locally, outside Git (`local/` or
  outside the checkout, both ignored). It is never committed or distributed. `include/sdk/` stays
  clean-room, each item with its evidence, and separate from the real SDK.
- **License**: none is added to code inherited from upstream without its author's authorization.
- **Demo Disc 2.3 symbols and the Phantasy Reverie Series `Assembly-CSharp.dll`** may be investigated
  locally. The binaries, and their proprietary content, are never committed or distributed; findings
  derived from them are recorded as auxiliary evidence (AGENTS.md, "Evidence hierarchy").
- **No skills, hooks, subagent definitions, Docker or new dependencies** without a concrete need.
- **AGENTS.md** is the canonical guide and `CLAUDE.md` only imports it.
- **Line endings** (2026-12-04, Phase 2 request): `.gitattributes` checks out `*.c`, `*.cc` and `*.h`
  with `eol=lf` on every platform (Findings).
- **The last three TUs** (2026-12-04, Phase 2C request): `ab_util.cc`, `h_init.c` and `cpad.cc` compile
  without fictitious stubs. That closed the Phase 1 open decisions on `<cmath>` and `IOP_IMAGE_FILE`: both
  are clean-room stand-ins in `include/sdk/`, under the SDK-header rule (Findings, "Phase 2C").

- **Audit decisions** (2026-12-04, closing the independent audit): the map's names and addresses may
  strengthen a data placement but are not an authority, and never confirm it circularly; entries whose
  placement nothing else proves leave the ledger. Position-only map names become `func_XXXXXXXX` unless
  retail shows otherwise. Function starts enter the map only when retail's bytes prove them, and the
  denominators follow. The 13 handler tables are unsized, `cpad.cc` takes the demo's `const`, and SDK
  parameter names are neutral. Published history is not rewritten; maintainer commits use only the SalustLab
  identity. (2026-12-05, maintainer request: the six commits published with a personal identity,
  two of Phase 1 and the four of Phase 2B, were rewritten to SalustLab, from the first of them onward; the
  75 commits from there got new hashes, cited here by their new values; upstream's commits are unchanged.
  The repository's local Git config sets the SalustLab identity.) Phase 2B stays pending; Phases 3 and 4 have not started.
- **Phase 2B decisions** (2026-12-05, after its audit): Phantasy Reverie Series names may enter the map
  when retail confirms the function or datum independently, recorded as *port, confirmed*, never as
  original; a function start that nothing reaches is accepted on structural evidence plus one
  independent identification; static initializers take provisional names only; `profileflag` and
  `hrStageDecode` are applied (Findings, "Audit of Phase 2B"). Phase 3 needs its own decision.

- **Phase 3B paused at stage 7** (2026-12-19). Preserve the admitted HT pair, tests and private
  artifacts at the qualified baseline. Phase 3A with BFD remains the only operational build.
  Resuming Gold work or adding any object requires separate authorization.
- **External authorship** (2026-12-19). Contributors keep their own authorship. The SalustLab
  identity rule applies only to maintainer commits. Publication stays under human control.
- **Work queue** (2026-12-19). Reserve one whole TU per GitHub issue (`ready` → `claimed` → linked PR).
  The first planned issue covers `src/harada/hr_mapdr.c`. A new TU requires reviewed retail evidence
  of ownership and at least one newly recorded EXACT function without inline asm.
- **Public checks** (2026-12-19). The [pilot decisions](contributor-engine-plan.md#pilot-decisions)
  authorize public onboarding and a separate advisory workflow. Revisit required checks after a fork PR
  trial. The maintainer still runs `verify` and `check --all` locally against retail before merging.

## Open decisions for the maintainer

- **Upstream material**: whether to use the unlicensed entriphy/kl2_lv repository (docs/research.md).
- **A separate inline-asm status**: its evidence rules, if one is wanted.
- **Who defines retail's 0x003FA830 to 0x003FA838, and under which names** (Phase 2; narrowed in Phase 2C,
  Findings, "Phase 2C, the 0x003FA830 block"): the three table pointers that `hCdInit` writes. `h_cdvd.c`
  imports `FileData` as of Stage 21B, and `h_str.c` imports the pointers. The
  link order rules both files out. The map retains `kldataSectors` as an alias. Moving the definitions
  affected about 53 functions in separate probes (Near misses). The demo has `FileData` as a 1,600-byte array in `h_cdvd.c`
  and `PptTable` and `BgmTable` as static arrays in `h_str.c`, so it does not answer for retail.
- **Sound table ownership**. Stage 20B removed the misplaced definitions from
  `bios.c` with maintainer approval. Their original defining objects remain open.
- **Function-scope statics** (Phase 2C): GCC 2 names a static inside a function `name.N`, and N depends on
  the build. Stage 19B placed the aligned `sim_fname` buffer at file scope.
  The mapped address 0x006487D0 now confirms `ReadFile` without a checker change.
  Accepting arbitrary local names without their numeric
  suffix would be a checker rule change. `DrawClipZone` would also need a map name at 0x0064F490, where it
  places `TmpIVector.18`: the map's `TmpIVector` is at 0x00648780, and only the checker's own placement
  points at 0x0064F490, which cannot be the evidence for it.
- **Port class qualifiers** (Phase 2B): Wave 6 resolved the call to `abSetBossLightA`. Wave 7 resolved
  `abSetLightningB` and `abDeleteLightningB`. Wave 8 resolved `_abSetSmokeC2`,
  `abDrawLaserA3` and `abSetBuppyA`. The remaining four `AbFunc::` and eight
  `WorldMapSys::` names still need linkage evidence.
- **`kz_Pnt_Event_Stg_Warp1`/`2` or `kz_Pnt_Event_Warp1`/`2`** (audit 2B): `kzPointEventTbl` slots 23 and 24
  (0x0017B3E0, 0x0017B438); the map's names came from upstream's Ghidra export with no recorded source,
  the port's from its table. Nothing independent decides between the spellings, so the map is unchanged.
- **Demo debug symbols and `include/sdk/`** (Phase 1): the demo's stabs also record the types of Sony's own
  headers, names and layouts, so taking them into `include/sdk/` would bring SDK content into the
  repository. Phase 1 took none: what only the stabs could name stays padding or opaque. Whether names or
  layouts that the stabs confirm may be used is the maintainer's call.


## Near misses

Add one line per function you stopped working on:
`name | address | best differing words | what you tried | best hypothesis | date`. Delete the line when
the function matches.

- `func_00292200` | 0x00292200 | 3, no notes | signed endpoints after the camera match and demo initialiser | stores agree, but loads at +0x0C/20/2C give 8, -7, 176 instead of 176, 8, -7. Stopped on identical outputs 03/06/10 | 2026-12-30
- `func_002923D0` | 0x002923D0 | 0 plus placement | point array and count from the Hato callers | removing 0x00292200 loses 0.8f at 0x003F9D98. The inferred `.lit4` base is 0x003F9D94 instead of 0x003F9D90 | 2026-12-30
- `func_002925C8` | 0x002925C8 | 0 plus placement | named XYZ fields and W restored after the camera add | its second 0.8f is at 0x003F9DC4 and cannot replace the missing literal at 0x003F9D98 | 2026-12-30
- `func_00292CB8` | 0x00292CB8 | 0 plus placement | both packet paths and distance fade | same four-byte `.lit4` conflict without 0x00292200. With that draft all three siblings match, but the draft itself differs | 2026-12-30
- `AbKazedamaB_ObjDraw` | 0x00288A98 | 43, no notes | boolean local recovers xori, ten more trials after the first result failed to improve it | GCC PRE hoists sp+32 to the loop entry instead of the jalr delay slot at +0x1EC | 2026-12-30
- `MichiBunki` | 0x001B28B8 | 177 unflagged | triage only, previous helper control | bc1t at +0x164 needs a filled slot. Kept flagged EXACT | 2026-12-30
- `MichiBunki2` | 0x001B30E8 | 59 unflagged | triage only, previous helper control | filled slots after +0x300 and +0x380 require excluded scheduling control. Kept flagged EXACT | 2026-12-30
- `MichiBunki2Cir` | 0x001B34B8 | 57 unflagged | triage only, previous helper control | same constraint at +0x17C and +0x1FC. Kept flagged EXACT | 2026-12-30
- `DrawObj` (popuka.c) | 0x001ADA50 | 300 unflagged | triage only, previous helper control | GAS needs a nop for the pair at +0x114. Kept flagged EXACT | 2026-12-30
- `SupGhost` | 0x001AE528 | 33 unflagged | triage only, previous helper control | the slot after +0x208 restores ra in retail. Kept flagged EXACT | 2026-12-30
- `OkObjPolyHit` | 0x001CD890 | 38 | triage only, previous `vu0_SquareRoot` control | filled bc1tl slot after +0xF8 requires excluded `.set noreorder`. Kept DIFFER | 2026-12-30
- `OkObjPolyHitB` | 0x001CDA10 | 42 | triage only, previous `vu0_SquareRoot` control | same bc1tl constraint at +0x11C. Kept DIFFER | 2026-12-30
- `OkObjPolyHit2` | 0x001CDBB8 | 37 | triage only, previous `vu0_SquareRoot` control | same bc1tl constraint at +0xF0. Kept DIFFER | 2026-12-30
- `GetMichiRotXY2` | 0x001E1F80 | 51 | audited `ee_sqrt_xz_f12` | GAS inserts a nop at +0x5C where retail moves s0 into a0 in the second fptodp delay slot. Forcing the slot needs an excluded directive. Kept 55 | 2026-12-30
- `GetMichiRotXY21` | 0x001E20A8 | 67 | same square root and conversion sequence | extra nop at +0x68 before the move in the second fptodp delay slot. Kept 71 | 2026-12-30
- `OkfGetDis` | 0x001BE2F8 | 4 on the previous map | two f32 arguments and `ee_sqrt_a2` | f12 instead of f0, 44 emitted bytes for 40 mapped. GAS closes the return slot shared with oktest | 2026-12-30
- `CopyRotMatrix` | 0x0020C3C0 | 0 flagged | retail instruction triage | each lq feeds sd, pexew and sw. Those three instructions fall outside the helper allowlist | 2026-12-30
- `ClearQwordMem` | 0x0020DA68 | 0 flagged | retail instruction triage | sq is allowed, the trapping addi pair and bne with zero first are excluded | 2026-12-30
- `RotTransPers_EFF` | 0x00218170 | absent | retail instruction triage | vcallms 0 at 0x00218178 and the addi/bne loop are excluded | 2026-12-30
- `RtpNum` | 0x002181C0 | absent | retail instruction triage | vcallms 0x10 at 0x002181E8 and the addi/bne loop are excluded | 2026-12-30
- `vtIPU_wait` | 0x00238C38 | 0 flagged | retail instruction triage | addi, bltz and the bc0f poll at 0x00238CAC require excluded CPU and branch instructions | 2026-12-30
- `nkKazdLight` | 0x001A1A50 | 28 unflagged | corrected Y lane and audited square and square root | GAS inserts a nop between c.lt.s and bc1t at +0xB4. The old helper uses .set noreorder. Kept the flagged one-word DIFFER | 2026-12-30
- `abAreaInit` | 0x00278C80 | 0 with three notes | two new C++ definitions reduced missing calls from nine to seven | 0x0024D328 is unconfirmed and 0x00240960 shares the Bosshit name with 0x00241470. The draft still lacks six particle initialisers and CObjAnime::Initialize | 2026-12-30
- `StTriFloat` | 0x001B1CB8 | 0 flagged | C loop with a VU memory helper emits two addiu instructions and a nop | retail uses two trapping addi instructions and bne with zero first, outside the hardware allowlist | 2026-12-30
- `func_002D8570` | 0x002D8570 | 305 | 4,888 bytes, 21/22 calls aligned, identical rounds 15/16/22 | strip address follows the static guard and leaves six .bss placement notes | 2026-12-30
- `func_002DF1A8` | 0x002DF1A8 | 53 in 15C, 101 in 16B | ten rounds with the adjacent UV and colour tables, 640 bytes and one placement note | fp holds the manager where retail keeps texdeb and reloads the manager | 2026-12-30
- `func_002DF428` | 0x002DF428 | 65 | inline age reference restored the 0x70 frame, 324 bytes for a 320-byte span, identical rounds 4/11/12 | age offset applied to index instead of base and first product stays live across vector copy | 2026-12-30
- `TakaEffBarrier::ctor` | 0x002E02F0 | 0 in isolation | rechecked call at 0x002E0324 and vptr store at 0x002E0328 | no TakaBarrier constructor definition at 0x002E2F88 or derived vtable mapping at 0x003F1D60 | 2026-12-30
- `TakaBarrier::ctor` | 0x002E2F88 | 0 | 288 bytes with the matching strip | one .lit4 placement note at 0x003FA1FC versus 0x003FA204 without the two intervening literals | 2026-12-30
- `func_002E3180` | 0x002E3180 | 0 | 332 bytes with scalar lighting and three clamps | one .lit4 placement note at 0x003FA210 versus 0x003FA214 without the opacity literal | 2026-12-30
- `func_002E32D0` | 0x002E32D0 | 1 | byte fade and two early returns, ten rounds without improvement | +0x54 masks v1 where retail reloads 128 into v0 | 2026-12-30
- `func_002F77B8` | 0x002F77B8 | 0 in isolation | qualified CWave call at 0x002F79C0 gives 23/23 clean local matches across three text bases | the full link check leaves Draw__5CWave undefined | 2026-12-30
- `CWave::Draw` | 0x002FB280 | 227 with four notes | unflagged VU helpers, 1,792 bytes, identical rounds 5/10/11 at 1,800 bytes | retail jumps into a branch delay slot at +0x154 and reloads the normals pointer twice | 2026-12-30
- `func_002724D0` | 0x002724D0 | 5 | CGifPacket initialisation | 28 bytes match, mapped span also covers two external tail jumps at 0x2724F0 and 0x2724F8 | 2026-12-28
- `CObjItemptclB::Initialize` | 0x0027D9E0 | 10 | ItemUV and volatile TEX0 store, three identical 508-byte results | getBuff result moves before the texture 17 lookup | 2026-12-27
- `func_002BF5C0` | 0x002BF5C0 | 47 | previous Shizuku traversal probes | iterator spill still open after the reset and search matches | 2026-12-27
- `OkZWalkSetRot3` | 0x001E6FB0 | 6 | speed vector copies in case 28 | f0/f1 order and branch delay | 2026-12-27
- `BuppyStone model initialisation` | 0x00249AE8 | 90 | 1,688 bytes | TEX0 reload and point store order | 2026-12-27
- `BuppyStone list functions` | 0x0024AEB0, 0x0024B290 | 48, 34 | cursor and reservation loops | register lifetimes | 2026-12-27
- `ObjMain (Gus)` | 0x00221D50 | 186 | two square root helpers and a local accumulator | split transfer matches the branch-likely but GAS inserts a nop at +0xA4 before it | 2026-12-28
- `CLightningModel::MakePacket`, `MakePacketB` | 0x002A6C10, 0x002A7048 | 49, 647 | matrix, buffer flip and STQ loop | saved register allocation and live ranges | 2026-12-27
- `CAccelPart::Execute` | 0x002E4E20 | 5 | vtable slot +0x0C | a2 and a3 position and acceleration pointers | 2026-12-27
- `CLine::Draw` | 0x002ECA88 | 17 | inline matrix projection | matrix argument, alpha branch and return delay slot | 2026-12-27
- `CParticleAuraA::Initialize`, `CParticleShibukiA::Initialize` | 0x0023A3E8, 0x002B5900 | 117, 51 | revisited texture coordinates and member access | no improvement over the previous register schedules | 2026-12-27
- `Reset` | 0x00253828, 0x002539B0, 0x002552B0 | 18, 18, 20 | gate iterators | iterator lifetimes | 2026-12-27
- `Search` | 0x002538D0, 0x00253A58, 0x00255350 | 27 each | gate iterators | reservation branches | 2026-12-27
- `switch triggers` | 0x002CF7A8, 0x002CF868, 0x002CF938 | 2, 4, 4 | effect operands | argument and floating-point move order | 2026-12-27
- `func_002FC410`, `func_002FC620` | 0x002FC410, 0x002FC620 | 52, 21 | life before velocity and EffectTiming pointer for the second function | first still needs line index reuse, second has rand delay slot and +0xC4 to +0x130 scheduling | 2026-12-28
- `ab_hamon_a` | 0x0026F898 / 0x00270530 | 669/6 | matrix constructors, local vector pointers and final scale store | draw stack and register allocation for status and position at +0x5C..80 | 2026-12-28
- `ab_sparc_a` | 0x002C9C98 / 0x002CA3C8 | 301/119 | packet locals and vector loads | cursor copies | 2026-12-27
- `ab_tool` | 0x002D6058 | ERROR | searches and resets now match, 14/15 in the trial | the tail jump to 0x002D9998 has 12 map candidates for `abRotTransPers`. Trial reverted.
- `ab_switch_events` | 0x002CF690 | not attempted | RTTI accessor | vtable at 0x003F1724 targets a separate jump at 0x002CF6E0 inside the span | 2026-12-28
- `ab_shibuki_c` | 0x002B9588 / 0x002BA1C8 / 0x002BB508 / 0x002BB5B0 | 10/24/0/3 | model, spawn, pool resize and reserve | unlabelled jump to freemem at 0x002BB640 | 2026-12-28
- `func_002DB760` | 0x002DB760 | 0 | vector conversion with ee_itof0 | inline assembly flag, omitted | 2026-12-27
- `func_00273D50` | 0x00273D50 | 11 | pool reserve with postincrement | candidate pointer reloaded | 2026-12-27
- `func_0027F7E8` | 0x0027F7E8 | 264 | specialised CopyToSPAD, vector colour copy and zoom in loop, three unchanged outputs at 4,672 bytes | t1 vs v1 at +0x880, TEX0 masks and early colour address at +0xC94 | 2026-12-30
- `CObjwork<CParticleBosshitA>::Reset` | 0x00242150 | 15 | 0xB0 frame with default particle | end hoisted across Delete | 2026-12-27
- `ab_hahen_a` | 0x0026EE48 | 9 | local seed | mask | 2026-12-27
- `tk_ssmk` | 0x002F6A00 / 0x002F6FA8 | 91/90 | axis setup and motion | compare nops and loop pointer induction | 2026-12-27
- `ab_elvil_d` | 0x0025B178 / 0x0025B2F0 / 0x0025B900 / 0x0025BB20 / 0x0025BC08 | 2/50/89/58/29 | vector loop, basis, work list and pool | countdown, s0/s1 and iterator temporaries | 2026-12-27
- `func_0021F340` | 0x0021F340 | 61 | split square root, staged XZ sum and reversed comparison, three identical 476-byte results | f1 vs f0 and assembler nop after c.lt.s at +0xF4 | 2026-12-28
- `nkKuLightObj` | 0x002232E0 | 5 | audited VU square root | attenuation operand allocation | 2026-12-27
- `nkBalloonHit (Pendulum)` | 0x00223810 | 18 | inline angle mask, square and both audited square roots | missing mov.s at +0x78 and extra nop at +0xBC, splitting the angle restores the move but yields 396 bytes and 62 differences | 2026-12-28
- `RtDoor0Draw` | 0x00223DC8 | 9 | depth tests at 144 and 1000 | branch order | 2026-12-27
- `ab_tsumuji_a` | 0x002D6068 / 0x002D8550 | 10/unresolved | TEX0 setup and tail call | ambiguous abRotTransPers tail | 2026-12-27
- `Energy Forge draw callbacks` | 0x0025E428 / 0x0025E438 | 0/0 | isolated matches | CObjTakiB::OnDrEff is undefined at link time | 2026-12-27
- `func_00268190` | 0x00268190 | 67 | particle spawn | precedes the placed Fire B text at 0x002683D0 | 2026-12-27
- `ab_kiryu_a` | 0x0028B1A0 / 0x0028CB78 / 0x0028CC40 | 10/0/0 | texture lookup and pool methods | held with 0x0028C570 | 2026-12-28
- `vu1dump` | 0x0022BDE0 / 0x0022BE70 | 0/0 | print_pkt and adjacent diagnostics | missing control register strings leave a 0x158 gap | 2026-12-27
- `ab_elvil_a` | 0x00256D98 / 0x00257468 | 107/50 | list iteration and scoped target and colour arrays | cursor temporaries and stack reuse | 2026-12-27
- `mcard_deldir_kl2` | 0x00176590 | 15 | cached index and error returns | branch-likely placement at +0x90..D0 | 2026-12-27
- `vtInitFire` | 0x0021D5B8 | 8 | alternate epilogue | nop placement | 2026-12-27
- `Bubble A initialisation` | 0x00244628 | 4 | texture ID and position variants | texture load order | 2026-12-27
- `ObjMain`, `nkBalloonHit` (Viking) | 0x00228E00 / 0x00228C70 | 7 / 51 | route and collision variants | route registers exchanged, filled COP1 slot blocks collision callback | 2026-12-30
- `Lightning allocation and search` | 0x00293050 / 0x00293110 / 0x002931F0 / 0x002935B0 / 0x00293698 / 0x002938C0 | 21 / 23 / 95 / 13 / 23 / 53 | cursor rotation, allocation and traversal | search spills and end reuse | 2026-12-27
- `abSetLightningB` | 0x00293540 | 0 | local match | Create lacks a definition at link time | 2026-12-27
- `abSetJetimoA` | 0x0027F230 | 3 | varied pool allocation and iterator temporaries | cursor store scheduling | 2026-12-27
- `Buppy B pool routines` | 0x00248200 / 0x002486A0 / 0x00248740 / 0x00248820 | 27 / 25 / 15 / 34 | allocation, search and update loops | cursor temporaries and loop scheduling | 2026-12-27
- `CParticleExp01::Initialize`, `func_00263730`, `func_00263890` | 0x00260E98 / 0x00263730 / 0x00263890 | 363 / 4 / 15 | model texture loop, callback and allocation | TEX0 hoists, missing 0x110 frame and cursor spills | 2026-12-27
- `func_002E2248` | 0x002E2248 | 0 | shared index, matrix reference and zero-w normalisation | .lit4 needs 0x003FA1E4 and 0x003FA210, naming constants swaps f1 and f2 | 2026-12-27
- `TakaGenkiRing`, `TakaHitBit` draws | 0x002E0EF8 / 0x002E1480 / 0x002E25A8 | 342 / 301 / 270 | paired and indexed strips with closing pair | projected positions and loop counters spill differently | 2026-12-27
- `ZAKO_Out` | 0x001F5200 | 20 | array indexing and table base | shutu[64] adds an address instruction inside the array at 0x00394EF0 | 2026-12-27
- `func_00279210`, `func_00279398`, `func_00279440` | 0x00279210 / 0x00279398 / 0x00279440 | 14 / 14 / 7 | default particle, allocation and postfix increment | end reload and free pointer spills | 2026-12-27
- `func_002554A8` | 0x002554A8 | unresolved | tail jump to 0x002D9998 | twelve addresses for abRotTransPers | 2026-12-28
- `func_002894A8`, `func_00289548` | 0x002894A8 / 0x00289548 | 36 / 10 | iterator copies, cached first and last slots | temporary stores and reservation frame | 2026-12-27
- `func_00285028`, `func_00285508` | 0x00285028, 0x00285508 | 220, 24 | clip state and 12-slot fills | first node search branches to loop test and moves spills | 2026-12-27
- `func_00285790`, `func_00285830`, `func_00285910` | 0x00285790, 0x00285830, 0x00285910 | 31, 28, 34 | pool reset and active-node traversal | copy constructors and postfix increments change stack temporaries | 2026-12-27
- `func_002BF828` | 0x002BF828 | 644 | three identical 3,084-byte draws with early Y rotation | check the transform order | 2026-12-27
- `func_002B4368` | 0x002B4368 | 2 | three identical destination pointer forms | increment store precedes destination addu | 2026-12-27
- `print_vu1_ControlRegister` | 0x0022BCA0 | 68 | last three identical with split read and label copies | stack address before vlqi leaves an extra nop | 2026-12-27
- `LinerInterPolateMatrixBuff` | 0x0020A1B8 | 57 | last three mask loop probes identical | addiu instead of addi, blend weights reloaded in loop | 2026-12-27
- `func_0027F228`, `func_002D4318`, `abRotTransPers` | 0x0027F228, 0x002D4318, 0x002D30A0 | ambiguous | tail jumps to 0x002D9998 | multiple addresses for abRotTransPers | 2026-12-27
- `func_002D00C8` | 0x002D00C8 | 24 | 436 bytes plus padding, TEX0 before IDs | t3/t4 reversed from +0xC4. The model store issues at +0x1A0 instead of +0x154. Ten rounds without improvement, identical outputs in 2, 5 and 10 | 2026-12-31
- `func_002D0348` | 0x002D0348 | 32 | 404 of 416 bytes | indexed sign extension becomes lb and a running pointer, literal gap before abSetTakiA | 2026-12-27
- `func_002D0B78` | 0x002D0B78 | 33 | explicit cursor | top spills across the search despite the 0x60 frame | 2026-12-27
- `func_002D1E50` | 0x002D1E50 | 14 | 196 of 200 bytes | end stays live instead of reloading after Delete | 2026-12-27
- `func_002D1F18` | 0x002D1F18 | 30 | cursor copies | missing temporaries in the 0x50 frame | 2026-12-27
- `func_002D1FC0` | 0x002D1FC0 | 93 | 1,284 bytes plus alignment | TEX0, CLAMP and UV delta registers differ | 2026-12-27
- `func_002D24C8` | 0x002D24C8 | 14 | 2,832 bytes, CLAMP reuse and independent row addresses fixed +0x888 and +0x98C | reload reuses sp+0x48 instead of spilling to +0x50 at +0x290. Side iteration still copies s1 at +0x708. Identical outputs in rounds 6, 8 and 14 | 2026-12-31
- `CObjTakiB::OnDrEff` | 0x002D3110 | 61 | camera vector copy and matrix scopes, ten unsuccessful refinements | seven spill/preload words at +0x50..6C and 54 s0/s1 differences | 2026-12-30
- `abLensFlaer` | 0x00291470 | 465 | 2,044 of 2,024 bytes | recovering the 0x1A0 frame and two projection spills did not restore the three vertex passes | 2026-12-27
- `func_0025B178` | 0x0025B178 | 2 | 15 random vectors | compiler counts from 14 with bgez, retail from 15 with bnez | 2026-12-27
- `func_0025B2F0` | 0x0025B2F0 | 50 | basis and rotation | first cross product swaps s0 and s1 | 2026-12-27
- `SetSmokeE` | 0x00255500 | 3 | three unchanged results | scroll, life and alpha load order at +0x88, +0x90 and +0x9C | 2026-12-27
- `func_0026D5A8` | 0x0026D5A8 | ERROR | tail jump to 0x002D9998 | twelve abRotTransPers targets in the map | 2026-12-27
- `func_0028C570` | 0x0028C570 | 2 | Kiryu A | the Reserve branch skips a second test and fills the delay slot at +0x2A8 | 2026-12-28
- `func_0028C898` | 0x0028C898 | 0 | copy before forming the previous position address | needs 0x0028C570 in the same TU | 2026-12-28
- `func_0026EE48` | 0x0026EE48 | 84 | Hahen A | rndnum spills around ee_copy_qword | 2026-12-27
- `func_00256588` | 0x00256588 | 14 | both rotations and the random loop match | matrix and point addresses differ from +0x328 to +0x3D8 | 2026-12-27
- `func_00256F90` | 0x00256F90 | 0 | matched with the previous draw routine | without five floats .lit4 moves from 0x003F981C to 0x003F9830 | 2026-12-27
- `func_002573D8` | 0x002573D8 | 11 | vector constructors restore frame size | colour stores and registers still differ at +0x14 | 2026-12-27
- `func_00257740` | 0x00257740 | 25 | second colour pointer | scratchpad address materialised later at +0xA4 | 2026-12-27
- `func_00257870` | 0x00257870 | unresolved | constructor loops for 2 and 17 vectors | current arrays omit both loops | 2026-12-27
- `func_00257958` | 0x00257958 | unresolved | object reservation | CObject has no setter for its private flag | 2026-12-27
- `func_00273328` | 0x00273328 | 51 | complete loop and frame | first rotation pointer in s7 instead of s3 displaces the seed multiplier | 2026-12-27
- `func_00273CA8` | 0x00273CA8 | 25 | iterator postincrement | frame 0x60 instead of 0x90 | 2026-12-27
- `func_00274E80` | 0x00274E80 | unresolved | jump to 0x002D9998 | twelve definitions of abRotTransPers | 2026-12-27
- `func_00285610` | 0x00285610 | 7 | early exit on failure | retail continues and moving the condition hoists the allocation size | 2026-12-27
- `CParticleTsumujiA::Initialize` | 0x002D6068 | unresolved | texture environment | missing model pointer at 0x003FC064 | 2026-12-27
- `abEffectMain` | 0x00252FE8 | unresolved | manager accesses at 0x0025301C and 0x00253038 | ambiguous m_instance entries at 0x003BC7A0 and 0x003BE710 | 2026-12-27
- `func_0024A498` | 0x0024A498 | 35 | initial direction matches | random calls, constant loads and alpha divisor diverge at +0x1AC | 2026-12-27
- `func_0024AFD8` | 0x0024AFD8 | 43 | draw callback resolves | allocation size leaves the delay slot at +0x84 | 2026-12-27
- `abSetShadow` | 0x002B39E0 | 30 | 1,040 bytes with a local X axis | table increment scheduling and rotation basis addresses differ | 2026-12-27
- `abSetShadow2` | 0x002B3DF0 | 73 | caller supplies the axis | frame 16 bytes short and .lit4 moves by 16 without the first routine | 2026-12-27
- `CPacketStrip::DrawNormal` | 0x002AB080 | 172 | strip and cursor variants | Nonvolatile temporary coordinates lose scratchpad stores, while volatile variants materialise separate pointers and shift register allocation. | 2026-12-27
- `CBasicModel::DrawNormal` | 0x002AB388 | 12 | strip and cursor variants | Correct loop and return, but the compiler schedules strip address setup in the initial branch delay slot. Three unchanged results. | 2026-12-27
- `func_002AB420` | 0x002AB420 | 219 | strip and cursor variants | Vertex decode and projection keep the cursor and mask in registers instead of the retail stack frame of 0xC0. | 2026-12-27
- `func_002AB7B0` | 0x002AB7B0 | 12 | strip and cursor variants | The first strip address and prologue saves differ. Three unchanged results. | 2026-12-27
- `func_002AB850` | 0x002AB850 | 208 | strip and cursor variants | Scrolling UV path compiles to 868 of 904 bytes with different cursor and flag handling. | 2026-12-27
- `func_002ABBD8` | 0x002ABBD8 | 14 | strip and cursor variants | Four-argument strip wrapper matches the loop after prologue scheduling differences. Three unchanged results. | 2026-12-27
- `func_002ABC80` | 0x002ABC80 | 241 | strip and cursor variants | Cached vertex branch lacks the 48-byte packet copy to the stack observed at 0x002ABD48 and spills differ around projection. | 2026-12-27
- `func_002AC068` | 0x002AC068 | 22 | strip and cursor variants | Computing the texture flag before storing the cursor fixed the giftag. Only the prologue through +0x58 differs. Three unchanged results. | 2026-12-27
- `CPacketStrip::MakePacket` | 0x002AC1F0 | 239 | strip and cursor variants | Compiler changes scratchpad addressing and projection spills. An alternative conversion reaches 992 of 1000 bytes but differs in 249 words. | 2026-12-27
- `CBasicModel::MakePacket` | 0x002AC5D8 | 2 | strip and cursor variants | A local count with per-iteration reload matches all but lh v0,0x20(s3) and addiu s0,s3,0x22 in reverse order at +0x280 and +0x284. | 2026-12-27
- `MimizuDraw` | 0x00288400 | 174 | visibility and pointer forms | xori instead of movn before the first GIF tag | 2026-12-27
- `func_002BC898` | 0x002BC898 | 2 | explicit availability test and copied cursor | iterator stores at +0x20 and +0x2C reversed | 2026-12-27
- `func_002BB718` | 0x002BB718 | unresolved | tail jump to 0x002D9998 | twelve addresses named abRotTransPers | 2026-12-27
- `func_00272A38` | 0x00272A38 | 47 | unrolled random calls | compiler omits the first seed store and advances the division guard | 2026-12-27
- `func_00273920` | 0x00273920 | 55 | cursor temporaries | returning by value restores the 0xB0 frame but shifts branch scheduling | 2026-12-27
- `func_002D4248` | 0x002D4248 | 0 in isolation | tail call at 0x002D424C | CObjTakiB::OnDrEff at 0x002D3110 still differs | 2026-12-28
- `func_002CD1C0` | 0x002CD1C0 | 16 | nine slots in blocks of three | alpha conversion at +0x54 and clip flags at +0x28C reorder | 2026-12-27
- `func_002CD4E0` | 0x002CD4E0 | 46 | timer matches | cursor search three words short, two missing loads at 0x002CCC94/A4 split .lit4 | 2026-12-27
- `func_002CCA68` | 0x002CCA68 | inspected | projection now resolves | two distinct VU rotations at 0x002CCBD4 and 0x002CCCBC | 2026-12-27
- `func_00240ED8` | 0x00240ED8 | 57 | quadword position copy, 280 of 288 bytes | first random division scheduled differently | 2026-12-27
- `func_002632C8` | 0x002632C8 | 3 | colour before speed | stores at +0xD4/DC/E4 reordered | 2026-12-27
- `func_00263408` | 0x00263408 | 4 | Create and direction helper | 96 and 64 use a2/t0 at +0xAC | 2026-12-27
- `abSetBoardEffectA` | 0x00263528 | 1 | separate length and seven palette entries | sp and s4 reversed at +0xDC | 2026-12-27
- `func_002615A0` | 0x002615A0 | inspected | 288 VU operations | missing rotation sequence at 0x00261A20..0x00261A64 | 2026-12-27
- `func_0028CE98` | 0x0028CE98 | inspected | calls to 0x0023DD68 | projection name resolved in Wave 41, Kiryu siblings matched in Wave 61 | 2026-12-27
- `abSetHamonB` | 0x00270800 | 17 | four copies and random selection | iterator allocation at +0xC4..+0x124 | 2026-12-27
- `func_002A3750` | 0x002A3750 | 55 | xyz sum preserving w | 220 of 248 bytes, scratchpad addressing | 2026-12-27
- `CamCCD`, `CamAngFollow` | 0x001C1BB0, 0x001C2138 | 14, 20 scalar | VU0 gives 295, 174 | f0 vs f12 and nop after the fptodp call | 2026-12-27
- `sbHeroKabeCheck` | 0x0019F6C0 | 18 | shared speed temporary | f1 instead of f0 at +0x144 and +0x25C | 2026-12-27
- `DrawSfxKlonoa`, `DrawSfxKlonoa_SS`, `DrawSfxKlonoa_BH` | 0x0019A000, 0x0019B648, 0x0019C398 | 1,203, 596, 1,083 with audited helpers | sign-extend sound ID 0x8DA00803 in the first, use d_wsm in the others | all three match only with the flagged helpers. Without noreorder a nop follows c.lt.s at +0x388, +0x24C, +0x1CC | 2026-12-27
- `func_002A2ED8` | 0x002A2ED8 | 24 | volatile scratchpad destination | folded colour source offset | 2026-12-27
- `func_002A35E0` | 0x002A35E0 | 42 | inline Pool A monitor loop | a2 copy becomes v0 | 2026-12-27
- `SetSfxObject` | 0x00210CB8 | 22 | temporary and declaration variants | DataSize in s2 vs s0 with ActAdrs live | 2026-12-26
- `func_0027D8B0` | 0x0027D8B0 | 16 | Itemptcl A clear loop | retail reloads the end at +0x24 | 2026-12-26
- `func_00126F18` | 0x00126F18 | 26 | vector locals | frame 0xC0 vs 0xD0 | 2026-12-26
- `CParticleAuraA::Initialize` | 0x0023A3E8 | 117 | 1,144 bytes | billboard register allocation and scheduling | 2026-12-26
- `CParticleEbMonoA::Initialize` | 0x0024E488 | 409 | six 0xB0-byte models, 3,324 instruction bytes | differences from +0x124, three identical results | 2026-12-26
- `CParticleShibukiA::Initialize` | 0x002B5900 | 51 | 596 bytes, 64-bit TEX0 | float allocation and prologue scheduling | 2026-12-26
- `func_0023EFC8` | 0x0023EFC8 | 2 | Aura C traversal | iterator spills at +0x18 and +0x24 are reversed | 2026-12-27
- `func_0023F810`, `func_0023F8B8` | 0x0023F810, 0x0023F8B8 | 32, 30 | Aura C allocation | iterator temporaries | 2026-12-26
- `func_002F3030` | 0x002F3030 | 133 | rotation by value and packet | t6 vector copies, 568 vs 560 bytes | 2026-12-26
- `func_002F3720` | 0x002F3720 | 57 | SmokeVector copies | t6 vs v0, 316 vs 320 bytes | 2026-12-26
- `func_002F3860` | 0x002F3860 | 53 | vector by value | frame 0x50 vs 0x60 | 2026-12-26

- `func_002E6178` | 0x002E6178 | 2 | blur packet setup, ten more rounds | store to 8(s1) and li v0,1 still reversed at +0x58/5C | 2026-12-28
- `func_002EC5E8` | 0x002EC5E8 | 4 | EndPacket matched the tail, three identical results | packet base and cursor initialisation at +0x24..30 | 2026-12-28
- `func_002F5CB0` | 0x002F5CB0 | 4 | EndPacket and postincrement, which added 16 bytes | split packet and cursor setup at +0x24..30 | 2026-12-28
- `func_002F6148` | 0x002F6148 | 4 | smoke particle float expressions | register choice for +0x30 and literal loads | 2026-12-23
- `func_002E1FD0` | 0x002E1FD0 | 40 | sprite position and distance expressions | retail duplicates fptodp before sqrt | 2026-12-23
- `func_002EF378` | 0x002EF378 | 5 | packet accessors and inline colour setters | tag clear precedes pos = 1 at +0x4C, third pointer for EndPacket worsens to 46 | 2026-12-28
- `func_002F8480` | 0x002F8480 | 6 | packet accessors and initialisation order from TakaEffectManager | scratchpad address and timing mode load order | 2026-12-23
- `CObjwork<CParticlePoolA>::Search` | 0x002A5648 | 32 | inline Extend around m_free++ and iterator assignment by value restored the 0x50 frame | loop stores still hoisted | 2026-12-23
- `CObjwork<CParticlePoolA::CMonitor>::Reset` | 0x002A5428 | 15 | allocation helper and pointer assignment by value reduced 31 to 15, three identical outputs | reloads iterator instead of end, stride 0x40 | 2026-12-23
- `CObjwork<CParticlePoolA>::Reset` | 0x002A54F0 | 13 | same helper and capacity variants, three identical outputs | same iterator reload, stride 0x70, defer replication | 2026-12-23
- `func_002EF168` | 0x002EF168 | 113 | vector, struct, inline Set and pointer variants, three identical, 440 vs 456 bytes | compiler merged two 0x20-stride column iterators | 2026-12-23
- `abDeletePtEffect` | 0x002A8E90 | 101 | loop forms and PTEFC, 472 bytes, repeated 116 | id-1 and switch table at 0x003F11D0 hoisted into s2/s3 | 2026-12-23
- `CParticleShizukuA::Initialize` | 0x002BB720 | 10 | three identical results with cached index, argument and local model | same early getBuff move as Kiryu | 2026-12-23
- `CParticleKiryuA::Initialize` | 0x0028B1A0 | 10 | cached texture ID and inline SetTexel reduced 142 to 10, three identical results after varying texid and TEXINFO access | getBuff result moves before the texture lookup at +0x1C..4C | 2026-12-23
- `CObjwork<CParticleBosshitA>::Search` | 0x002421F0 | 33 | iterator assignment returning by value, loop and end comparisons, three unchanged results | 0x40 frame instead of 0x50 as in Pool Search | 2026-12-23
- `CObjEbWaveA::Init` | 0x0025CE80 | 18 | volatile u128 member reduced 19 to 18, 92 vs 96 bytes, aligned aggregate 28 | direction moves out of a2 before the first copy at 0x0025CE94 | 2026-12-23
- `CObjItemptclB::Init(int)` | 0x0027DD20 | 21 | u128, memcpy, reused u_long128 with volatile stores and both loop directions | v1 or v0 instead of a2 at 0x0027DD4C after abGetColor | 2026-12-27
- `CircleDraw` | 0x00218720 | 58 | three identical outputs with for, break and do/while | frame 0x85A0 vs 0x85B0 and bottom entry at 0x002189E4. Reversed iteration changed behaviour and was rejected | 2026-12-23
- `func_001BBDA0` | 0x001BBDA0 | 0 | full boss manager batch | .lit4 and .rodata layout depends on missing handlers | 2026-12-22
- `BossMan0801DrEff` | 0x001BC640 | 0 | full batch with a temporary name at 0x0028EA10 | missing literal and data layout. Reverted the name | 2026-12-22
- `func_001BCBA0` | 0x001BCBA0 | 267 | postincrement, scopes, temporaries and signed indices | 0x190 vs 0x1A0 frame and spilled index base | 2026-12-22
- `func_0022F328` | 0x0022F328 | 13 | packet and tag length expressions, allocation order and temporaries | register selection around the four allocations at +0x1F8..2A4 | 2026-12-22
- `okzdraw.c` | 17 candidates (9,024 mapped bytes) | 0 | full scalar batch | missing VU paths leave .lit4 and .rodata gaps. Recheck `OkTObjScaleff` and `OkTObjScaleffo`, `OkModelSetBlnT`, `OkDrawGeneralFT`, `OkDrawHrVpo` and X/2/3, `OkModelSetV`, `GetMichiRotXYi`, `ItemDrawInitCoreT`, `ItemDrawTestCoreTestT` and its mirror, `OkZSubstDraw`, `OkZWalkSetRot` and 21/21a as a group | 2026-12-21
- `Hero_Hakobare_OkSub` | 0x001EF0A0 | 394 | scalar conversion in C | retail uses `vitof12.xyzw` at 0x001EF128 | 2026-12-21

- `Z_Walk00` | 0x001FE6D0 | 11 | scoped turn flag and reordered route distance declarations, size 1,992 | a0/a1 swapped, three identical outputs | 2026-12-21

- `htRotTrans` | 0x00129E40 | 12 | scalar matrix multiplication and a library call | retail emits VU0 operations directly | 2026-12-20
- `htNormalVectorFromPos3` | 0x00129E70 | 42 | scalar and library normalization and cross product | retail uses VU0 vector operations and the Q register | 2026-12-20
- `htDrawSphere` | 0x0012A0A8 | 17 | varied types, conversions, temporaries and GIF tag construction, size 2,256 | packet and red component use opposite s2/s3 registers | 2026-12-20
- `htDrawSphereNoTex` | 0x0012A978 | 3 | checked with and without the preceding sphere | EXACT only with that candidate supplying the shared .rodata layout | 2026-12-20
- `func_0012B0F8` | 0x0012B0F8 | 6 | repeated the sphere layout check | same .rodata dependency | 2026-12-20
- `calc_dist_vu0` | 0x0022B9A0 | 13 | three scalar XZ distance forms | retail subtracts and squares in VU0 before integer conversion | 2026-12-20


- `nkDrawHitModel` (`map01.c`), `nkSetMatrix` (`menu.c`) | 0x001A3A20,
  0x001A4DE0 | 0 (ERROR) | code byte-identical; removed from the ledger when the placement rule stopped
  accepting distances alone | each needs retail or map evidence of its file's data place, for example a
  name for one of the statics there that does not come from this placement | 2026-12-04
- `object.c` | - | - | moving the globals after the last function, as for `hr_main.c`, left 26 EXACT
  unchanged (reverted); the same move fixed `hr_pall.c` once its missing `"u.bin"` string and two misplaced
  definitions were found (Phase 2B) | another data item is out of place; not found | 2026-12-05
- `hr_Envelope1vert` | 0x00111FB8 | 6 (size) | renamed in the map; not attempted further | - | 2026-12-04
- `CTexManager::Initialize` (`src/abe/ab_tex.cc`) | none in retail | ERROR | found its body, 672 calls of
  `Instance()` that store 0, at the start of `abGimInit` (0x00278B98, a 54w placeholder) | retail inlines
  it there and keeps no copy (the demo has one); decompiling `abGimInit` would settle both | 2026-12-04

## Roadmap

- **Phase 0** (done, 2026-12-03): tools, checker, ledger and pilot.
- **Phase 1** (done, 2026-12-04): clean-room SDK headers; 177 of 188 TUs compile.
- **Phase 2.0** (done, 2026-12-04): line-ending policy (`.gitattributes`), checked in a fresh Windows
  clone and in WSL; the 119 EXACT functions it unblocked audited, then recorded.
- **Phase 2A, Demo Disc 2.3** (done for this pass, 2026-12-04): disc and build identified, symbols parsed
  with ccc, functions aligned with retail, and the groups Phase 1 left re-measured: 128 ambiguous and 23
  `pDma` ERROR functions resolved, 51 missing names down to 22, the 119 placement-only DIFFER functions
  replaced by a different set of 126 (Findings). Open leads, each needing retail evidence before a map or
  source change:
  - 449 `func_XXXXXXXX` with a demo name (330 with the same masked code) and 91 name disagreements
    (`tools/kl2.py demo-align` on the Phase 2 map; Phase 2C took them up);
  - the static and data names the demo's stabs give per file, for the 126 placement-only DIFFER functions;
  - the near misses above.
- **Phase 2B, Phantasy Reverie Series** (done for this pass, 2026-12-05): build 20629963 identified,
  decompiled locally with `ilspycmd`, indexed by `tools/kl2.py prs-align` (docs/research.md), and
  correlated three ways with retail and the demo. The brief's targets were answered or turned into open
  decisions; the search for float arguments it started gave most of the 104 new ledger entries
  (Findings, "Phase 2B"). Open leads, each needing retail evidence:
  - the 85 port names the audit left as hypotheses (`local/audit2b/port_selection.txt`), each needing
    retail evidence of the classes in Findings, "Audit of Phase 2B";
  - the open decisions above (the 0x003FA830 block, `bios.c`'s tables, the Warp names);
  - the remaining undeclared functions in C TUs (`-Wimplicit-function-declaration`); a scan of their
    retail bodies for float argument registers and `$f0` results found no other case, so declaring them
    should not change code;
  - `near_file` attributions for the `func_XXXXXXXX` the port places among one demo file's functions.
- **Phase 2C, compilation and retail symbols** (done, 2026-12-04): the last three TUs compile, the checker
  resolves repeated static names by layout, 233 `func_XXXXXXXX` and 38 wrong function names were
  corrected from the demo and checked on retail, data names were recovered, the 0x003FA830 block was
  narrowed, source and data-layout fixes were made, `hr_mapv.c`'s three placeholders were decompiled, and
  the ledger grew by 65, from 1,576 to 1,641 (Findings, "Phase 2C"). Open leads, each needing retail
  evidence:
  - 216 `func_XXXXXXXX` with a demo name (120 with the same masked code) and 58 name disagreements
    (`tools/kl2.py demo-align`), many of them thunks, trivial functions or repeated sequences that the
    demo alone cannot tell apart;
  - the zero-word DIFFER files (Near misses) and the open decisions above.
- **Independent audit of Phases 0, 1, 2.0, 2A and 2C** (done, 2026-12-04): baseline reproduced, checker
  and ledger rules tightened, map and source fixes, no false EXACT found (Findings, "Independent audit").
  Phase 2B stayed pending; Phases 3 and 4 were not started.
- **Closing the audit** (done, 2026-12-04): the maintainer's decisions applied (Findings, "Closing the
  audit"). Phase 2B was done after it (above); Phases 3 and 4 have not started.
- **Audit of Phase 2B** (done, 2026-12-05): numbers reproduced, one tool fix, the maintainer's decisions
  applied: in the map, 77 `func_XXXXXXXX` named, 6 names corrected, 5 initializers unnamed, 5 function
  starts and 1 data name added; 2 new ledger entries and 1 renamed (Findings, "Audit of
  Phase 2B").
- **Phase 3A** (done, 2026-12-11): reproducible local assembly and data build, A and B verified
  (Findings).
- **Phase 3B** (2026-12-18). Stage 5 rejected admission of `drawof.o`.
  The reopened stages 3 and 4 passed their separate integrity checks.
  The second stage 5 audit rejected admission again. The authorized stage 3
  recheck passed for STD-3 only. The subsequent stage 4 integration passed
  with both Gold builds. The third audit passed all 20 checks for the
  qualified object. The maintainer then authorized the three stage 6
  experiments above and subsequently the HT pair alone. A separate
  authorization reopened the reader and pair. Both passed on 2026-12-19.
  Stage 8 stopped on the current HT layout. The [stage 9A batches](phase3b-plan.md#stage-9a)
  passed separately with the same reader and the Stage 8 checker inputs.
  Phase 3A with BFD remains the only operational build.

### Front D integration over Stage 12.25

Front D (`a9c7b56`) added 42 verified functions and 5,432 mapped bytes
across nine new TUs and five existing ones. The largest addition was
`CircleDraw` in `title.c` (1,592 bytes). The constructor in `ab_packet.cc`
accounts for the new C++ TU.

Running `check --record` on all 14 files and then `verify` confirmed
7,211 ledger entries. Against `c7f1451`, `compare` showed only 42 new
EXACT results. Neither full check reported link problems. The assembly
flags and all 14 reserved TUs stayed unchanged. The mixed link figures
above still refer to Stage 12.25.
