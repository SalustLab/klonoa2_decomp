/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * GS register values (64 bits) and the GIF tag (128 bits), as the packets in libgraph.h and the game's
 * structures embed them. Only the fields the game's code names are declared, at the bit positions the
 * named functions use; the other bits are unnamed. A register the game embeds without naming a field is
 * one opaque word.
 */
#ifndef KL2_SDK_EESTRUCT_H
#define KL2_SDK_EESTRUCT_H

#include <eetypes.h>

/*
 * GIF tag: NLOOP bits 0-14, EOP 15, PRE 46, PRIM 47-57, FLG 58-59, NREG 60-63, REGS0 64-67, the fields the
 * matched nkGsDrawFF, nkDrawEffFr, nkWipeEffBClear, nkDrawWipeEff and nkDrawWhiteOut set by name.
 * 16-byte aligned like every quadword the game sends (inference: each placement in its structures, such as
 * src/nakano/gssub.h, is a multiple of 16).
 */
typedef struct {
    unsigned long NLOOP : 15;
    unsigned long EOP : 1;
    unsigned long : 30;
    unsigned long PRE : 1;
    unsigned long PRIM : 11;
    unsigned long FLG : 2;
    unsigned long NREG : 4;
    unsigned long REGS0 : 4;
    unsigned long : 60;
} sceGifTag __attribute__((aligned(16)));

/* FRAME: FBP bits 0-8 and PSM 24-29, which the matched nkGsDrawFF reads by name. */
typedef struct {
    unsigned long FBP : 9;
    unsigned long : 15;
    unsigned long PSM : 6;
    unsigned long : 34;
} sceGsFrame;

/* ZBUF: ZBP bits 0-8 and ZMSK 32, which nkGsInitFF sets by name (tools/kl2.py asm nkGsInitFF). */
typedef struct {
    unsigned long ZBP : 9;
    unsigned long : 23;
    unsigned long ZMSK : 1;
    unsigned long : 31;
} sceGsZbuf;

/* RGBAQ: A, bits 24-31, which the matched nkGsInitEnv sets by name. */
typedef struct {
    unsigned long : 24;
    unsigned long A : 8;
    unsigned long : 32;
} sceGsRgbaq;

/* TEX0: CBP, bits 37-50, which the matched hAddGim reads by name. The game also returns it by value
 * (OkGetTex0 in src/nakano/vtmrg.c), so it stays one 8-byte structure. set_common_data loads
 * the doubleword at +0x80 and sets bit 34, clears bits 35-36 and replaces bits 56-60 with 5
 * (0x0022AFC8-0x0022B010). The positions agree with SCE_GS_SET_TEX0 in libgraph.h. */
typedef struct {
    unsigned long : 34;
    unsigned long TCC : 1;
    unsigned long TFX : 2;
    unsigned long CBP : 14;
    unsigned long : 5;
    unsigned long CSA : 5;
    unsigned long : 3;
} sceGsTex0;

/* TEST: src/nakano/gssub.h embeds one at 0x18 and names no field. */
typedef struct {
    unsigned long opaque;
} sceGsTest;

/*
 * GIF tag packing and data formats, at the bit positions above: FLG 0 PACKED, 2 IMAGE; register descriptor
 * 0xE is A+D, as nkGsInitFF stores in REGS0. SCE_GIF_CLEAR_TAG zeroes the 16-byte tag in one store:
 * DrawTexPoly has `por $v0, $zero, $zero; sq $v0, 0($sp)`.
 */
#define SCE_GIF_PACKED    0
#define SCE_GIF_IMAGE     2
#define SCE_GIF_PACKED_AD 0x0e
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) ((unsigned long)(nloop) | ((unsigned long)(eop) << 15) | ((unsigned long)(pre) << 46) | ((unsigned long)(prim) << 47) | ((unsigned long)(flg) << 58) | ((unsigned long)(nreg) << 60))
#define SCE_GIF_CLEAR_TAG(tp) (*(u_long128 *)(tp) = (u_long128)0)

/*
 * VIF codes: IMMEDIATE in bits 0-15, NUM 16-23, CMD 24-30, interrupt bit 31. Commands as retail encodes
 * them: NOP 0x00, STCYCL 0x01 (map00.c's only use, with 4 and 4, gives 0x01000404), OFFSET 0x02, BASE 0x03,
 * FLUSHE 0x10 (hrDrawVpo loads 0x10000000 for hr_dmavif's first argument), FLUSH 0x11 (hrSetMapREG,
 * 0x11000000), MSCAL 0x14, DIRECT 0x50, UNPACK 0x60 | format. The code passes UNPACK's format both bare
 * (0xC) and with the command bits (0x6C, "V4_32"), so the macro ORs 0x60 in. STCYCL's two lengths are
 * always equal in the game, so which argument goes to bits 8-15 is not observable.
 */
#define SCE_VIF_CODE(imm, num, cmd, irq) ((unsigned int)(imm) | ((unsigned int)(num) << 16) | ((unsigned int)(cmd) << 24) | ((unsigned int)(irq) << 31))
#define SCE_VIF1_SET_NOP(irq)                 SCE_VIF_CODE(0, 0, 0x00, irq)
#define SCE_VIF1_SET_STCYCL(a, b, irq)        SCE_VIF_CODE((b) | ((a) << 8), 0, 0x01, irq)
#define SCE_VIF1_SET_OFFSET(offset, irq)      SCE_VIF_CODE(offset, 0, 0x02, irq)
#define SCE_VIF1_SET_BASE(base, irq)          SCE_VIF_CODE(base, 0, 0x03, irq)
#define SCE_VIF1_SET_FLUSHE(irq)              SCE_VIF_CODE(0, 0, 0x10, irq)
#define SCE_VIF1_SET_FLUSH(irq)               SCE_VIF_CODE(0, 0, 0x11, irq)
#define SCE_VIF1_SET_MSCAL(vuaddr, irq)       SCE_VIF_CODE(vuaddr, 0, 0x14, irq)
#define SCE_VIF1_SET_DIRECT(count, irq)       SCE_VIF_CODE(count, 0, 0x50, irq)
#define SCE_VIF1_SET_UNPACK(vuaddr, num, cmd, irq) SCE_VIF_CODE(vuaddr, num, 0x60 | (cmd), irq)
#define SCE_VIF0_SET_UNPACK(vuaddr, num, cmd, irq) SCE_VIF_CODE(vuaddr, num, 0x60 | (cmd), irq)

#endif
