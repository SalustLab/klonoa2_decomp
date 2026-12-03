# Status, findings and blockers

The project's memory between sessions. Update it whenever you record matches, find something others
need, hit a blocker or give up on a function. Keep it short:

- one line per item;
- delete or rewrite what stops being true;
- say how each fact was established.

## Baseline and current numbers

Measured on 2026-12-03 with `tools/kl2.py check --all`, `verify` and `progress`, all with the current
checker. "Baseline" is upstream's code at commit `2c4735c`; "Now" adds the Phase 0 pilot
(`hEvObjMukiChange`, see Findings). The two differ only in `src/hoshino/h_event.c`, and upstream's version
of that file was checked in a private copy of the tree.

| Measure | Baseline | Now |
|---|---|---|
| TUs that compile with `tools/kl2.py` (`src/**/*.c`, `*.cc`) | 49 of 188 | 49 of 188 |
| Functions compared in those TUs | 230 | 230 |
| EXACT (of which only through inline asm, not counted) | 184 (8) | 185 (8) |
| DIFFER / ERROR | 27 / 19 | 26 / 19 |
| Ledger `tools/matched.tsv`, re-proved by `verify` | none upstream (176 provable) | 177 of 177, in 30 TUs (28 C, 2 C++) |
| Progress, functions (of 7,962: 5,817 named, 2,145 `func_XXXXXXXX`) | 176 (2.21%) | 177 (2.22%) |
| Progress, bytes (of 2,285,324; 8 more precede the first mapped function) | 30,024 (1.31%) | 30,440 (1.33%) |
| Whole-executable build | upstream's CMake stops while configuring: `cmake/ps2_ee.cmake:6`, "SCESDK needs to be defined." (exit 1). It needs the proprietary SDK (see Blockers) | same |

The checker as first written in Phase 0 called 196 functions EXACT on the same code, and the ledger held
188 of them. The rules added after the first audit (Findings) showed 11 of those unproven; they were
removed from the ledger and appear in the lists below. The rules added after the second audit changed no
function's status (`check --all` before and after).

Tool tests: 78. All pass on WSL; on Windows, 71 pass and the 7 integration tests are skipped. The 78th,
added in the final Phase 0 audit, checks that an executable with another SHA-1 is refused; that check
guarded every measurement but had no test.

## Why 139 TUs do not compile

Categories come from the compiler errors in `check --all --json`; a TU can have several.

- **A missing SDK header stops 37 TUs.** By header (TUs that include it): `libcdvd.h` 21,
  `sifdev.h` 11, `libdev.h` 7, `sifrpc.h` 2, `libsdr.h` 2, `sif.h` 1, `libpad.h` 1, `deci2.h` 1.
- **102 TUs stop on undeclared SDK names.** Number of TUs per name:
  - GS and GIF macros: `SCE_GS_RGBAQ` 30, `SCE_GIF_PACKED_AD` 30, `SCE_GS_ALPHA_2` 22,
    `SCE_GS_TEST_2` 22, `SCE_GS_PRIM_TRISTRIP` 21, ...;
  - `WRITEBACK_DCACHE` 26;
  - the `qword` type 26 (first use at `include/harada.h:273`);
  - DMA register macros `DPUT_*` (`src/abe/ab_mfifo.cc`).
- **Source errors**: `src/abe/ab_util.h` has C++ operator declarations this compiler rejects (lines 103-108).

Clean-room declarations in `include/sdk/`, each with its evidence (docs/toolchain.md), unblock these TUs
without waiting for any decision. One declaration can unblock many TUs, so this is the highest-leverage
work.

## Functions that compile but do not match

From the current `check --all`. `w` is differing words. These are inherited, not attempted, except where
noted. Re-check with `tools/kl2.py check SRC -f NAME --diff`.

- **Placeholders** (an empty body where retail has code): `abGimInit` 54w, `abJigenDraw` 2700w
  (`src/abe/ab_init.cc`, `ab_jigen_a.cc`); `TkInit` 42w, `TkMainLoop` 4w, `TkAddEffect` 10w
  (`src/taka/tk_effect.cc`).
- **Data layout differs** (fix the file's data first; the code itself may already match). Functions
  listed without a word count differ in no word: their notes say where they place the section.
  - `src/okanoyo/okprofile.c`: `okProfileInit`, `OkGetStrMember`, `OkSetStrMemberBIN` 2w,
    `OkSetStrMemberTXT`, `OkGetProfile`. The file's `.sdata` is `profileFlag` (8 bytes), then 14 strings
    from `"float"` at +0x08 to `"root"` at +0x70. Retail has `"float"` at 0x003FBC20, so the strings place
    the section at 0x003FBC18. But retail reads `profileFlag` at 0x003FBC90 (as the map says), right
    after `"root"`. Two hypotheses give the same bytes: the original defines it after the strings' last
    user, `OkGetProfile`; or it belongs to the next file's `.sdata` (`okkldmhit` follows at 0x003FBC98).
    Only debug symbols or linking can tell. Removed from the ledger.
  - `src/hoshino/h_gamesnd.c`: `hSeInitGrp` 2w, `hSeEnvKeyOn`, `hSeEnvStart`. The file's `.data` is
    0x40 bytes short somewhere between `EnvSE` (+0x4980) and `SeGrp` (+0x5920). The map's names for the
    first tables (`dm` at 0x003414C0, `st0100` to `st0203`) agree with the place `hSeEnvKeyOn` and
    `hSeEnvStart` use, so those two are probably right once the layout is fixed (inference). Those two
    were removed from the ledger.
  - `CTexManager::Instance` 2w: `m_instance` is in `.bss`, retail keeps it in `.data` at 0x003BE7A8.
  - `MainFunc` 1w: the source table has 2 of retail's 8 entries.
  - `ObjNFunc` 1w, `okvagnameN` 1w: the content of a referenced table or string differs.
- **Code differs**: `abStageInitA` 1w, `Ashi_HitSubUp` 67w; size differences in `Ashi_HitSub`,
  `TenjoHit` (`src/nakano/klohit0.c`) and `kitPacketKickPath3` (`src/hoshino/kit/packet.c`).
- **ERROR, because the map gives a callee several addresses**: `ObjDelete`, `ObjModori`, `SetKazd`,
  `GetJetMatrix` (these four were removed from the ledger), `TkGetLpMAtrix` 4w, `ObjIki` 531w and
  `axis2mat` 108w (their code also differs), and the inline-asm functions `HeroKabeCheck2`,
  `HeroKabeCheck3`, `InvRotMatrixZYX`, `InvRotMatrixYXZ`, `InvRotMatrixZXY`. The callees are `freemem`
  (132 map entries), `sceVu0CopyVector` (4), `sceVu0OuterProduct` (8) and `sceVu0UnitMatrix` (3).
  Retail calls one copy each, for example `ObjDelete` tail-calls `freemem` at 0x001D3560 and `SetKazd`
  calls `sceVu0CopyVector` at 0x00304DA8 (`tools/kl2.py asm`). To unblock, show which copies are
  file-local and give them other names in the map; the demo's debug symbols would show it (Blocker 3).
- **ERROR, because a name is not in the map**:
  - `abObjDummy` calls `abJigenAnime`;
  - `abMain` uses `abMenuFuncTbl`;
  - `ObjInit2` calls `abKazdSet`;
  - these functions themselves are missing: `abJigenAnime`, `main2`, `_GLOBAL_$I$main2` and
    `CTexManager::Initialize`.

  Find the retail address (for example from a caller's `jal`) and add it to the map with that evidence.
  A pin (`-f NAME=0xADDR`) places only a function the checked TU defines, so it cannot clear the ERROR
  of a caller in another TU.
- **Inline asm** (never counted):
  - DIFFER: `HeroKabeCheck`, `sbHeroKabeCheck`, `GetInterPolateAxis`, `__cos` 1w;
  - ERROR: the five listed above;
  - EXACT but not counted: `_atan2`, `_sin`, `_cos`, `_sqrt` (`src/nakano/k_math.c`),
    `LinerInterPolateMatrixBuff`, `LinerInterPolateMatrix`, `InterPolateMatrixLightTmp2`, `__sin`
    (`src/take/motip.c`).

## Findings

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
- **Map coverage**: `tools/symbol_addrs_all.txt` lists every function boundary. `symbol_addrs.txt` lacks
  the 2,145 `func_XXXXXXXX` entries, so spans computed from it are too long. Seen: `GetNormalDistribution`
  appeared as 8,200 bytes.
- **Map fits retail, not the demo**: 7,306 of the map's 7,962 functions sit right after a `jr ra`
  within 7 words, against only 610 of 7,374 demo-build function addresses (script check, 2026-12-03).
- **Map errors**: there is a second, bogus copy of `.sbss` variable names 0x10000 higher, for example
  `key_data_top_index` at both 0x003FC46C and 0x0040C46C. For that reason the checker resolves statics
  by layout.
- **Repeated map names**: `freemem` has 132 entries in both map files, `sceVu0OuterProduct` 8,
  `sceVu0CopyVector` 4, `sceVu0UnitMatrix` 3 (`grep -c`). Inference: most are file-local copies, for
  example from functions defined in a header, named like the global one.
- **Names that differ between source and map**: the static `ObjFuncTbl` in `src/nakano/objkazd.c` is
  `ObjKazeFuncTbl` (0x00375C28) in the map, and its 6 entries match retail. The map has
  `key_data_top_index`, which `src/nakano/keyfsv.c` comments out.
- **No asm stand-ins in the sources**: `src/` has no `INCLUDE_ASM` or non-matching markers. Every file
  is written in C or C++, with 45 inline `__asm__` blocks. Upstream is moving to splat in
  entriphy/kl2_lv (docs/research.md).

## Blockers

1. **Whole-executable build and match.** It needs the SDK's `crt0.s`, `app.cmd`, libraries and
   compiler (proprietary), or an assembly baseline for code not yet decompiled (splat, as upstream
   plans). Until then, matches are proven per function, not by linking.
2. **139 TUs do not compile** until `include/sdk/` declares what they use. That is work, not a pending
   decision (see above).
3. **Demo Disc 2.3 debug symbols** (types, static names, file layout) are not available here. They need
   the disc and `ccc`. They would also show which repeated map names are file-local.
4. **Phantasy Reverie Series `Assembly-CSharp.dll`** is not available here; it needs the commercial
   release.
5. **IOP (`iop/`) and VU (`vu/`) code** are not covered by the tools.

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
  - `ObjInit` has 29, but the map lists the one at 0x001A5CB0 right after `DrawKazd`, where `verify`
    pins it, and nothing between them depends on `ObjIki`.
  - The checker makes a function ERROR when a callee or global it references is ambiguous, so EXACT
    already excludes ambiguous relocations; the static function table is checked by layout.
- **C++ names**: verify mangled names and `extern "C"` linkage once evidence allows it, for example the
  demo's debug symbols. Until then they are an open limit (docs/matching.md), never filled in by
  guessing. Ambiguous names stay ERROR. For example, the 23 `src/nakano/nkpad.cc` entries are declared
  `extern "C"` by the source; nothing here confirms that linkage.
- **Inline asm** never counts toward matched functions or bytes. It may get a separate status of its own
  later, reported apart from progress.
- **Sony SDK**: anyone who owns a legally obtained copy may use it locally, outside Git (`local/` or
  outside the checkout, both ignored). It is never committed or distributed. `include/sdk/` stays
  clean-room, each item with its evidence, and separate from the real SDK.
- **License**: none is added to code inherited from upstream without its author's authorization.
- **Demo Disc 2.3 symbols and the Phantasy Reverie Series `Assembly-CSharp.dll`** may be investigated
  locally. The binaries, and their proprietary content, are never committed or distributed; findings
  derived from them are recorded as auxiliary evidence (AGENTS.md, "Evidence hierarchy").
- **No skills, hooks, subagent definitions, Docker or new dependencies** without a concrete need.
- **AGENTS.md** is the canonical guide and `CLAUDE.md` only imports it.

## Open decisions for the maintainer

- **Upstream material**: whether to use the unlicensed entriphy/kl2_lv repository (docs/research.md).
- **A separate inline-asm status**: its evidence rules, if one is wanted.

## Near misses

Add one line per function you stopped working on:
`name | address | best differing words | what you tried | best hypothesis | date`. Delete the line when
the function matches. None so far.
