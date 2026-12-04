/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Evidence: the retail library functions (tools/kl2.py asm NAME), their callers, and the matched functions
 * (tools/matched.tsv) that use these names. The packets below are GS register value/number pairs: each
 * layout and size is what the named sceGsSetDef* function stores, and agrees with the game structures that
 * embed it (src/nakano/gssub.h, src/harada/hr_mapdr.h, src/nakano/wipe.h, include/gbl.h). Only the members
 * the game names are declared; the rest is opaque.
 * Parameters: the library sign-extends 16 bits of every argument typed short below (sll 16 then sra
 * 16); where it only masks the low 16 bits (sceGsSetHalfOffset's last one, sceGsSetDefTexEnv's second,
 * two of sceGsSetDefStoreImage's), short and unsigned short cannot be told apart, and short is used.
 * Parameter names describe what the game passes; neutral where nothing shows a meaning.
 * Return values: int where the function leaves a result in $v0 for its caller; void where $v0 holds only a
 * temporary when it returns (sceGsResetGraph 0x12001000, sceGsResetPath 0x10003C10, sceGsSetHalfOffset an
 * offset).
 * C linkage: the demo's symbol table names these functions unmangled, and src/abe/ab_mfifo.cc (C++)
 * calls sceGsSyncPath and sceGsSwapDBuffDc.
 */
#ifndef KL2_SDK_LIBGRAPH_H
#define KL2_SDK_LIBGRAPH_H

#include <eetypes.h>
#include <eestruct.h>
#include <eeregs.h>

/*
 * GS register numbers, as retail stores them wherever the game or the library writes the register: the
 * sceGsSetDef* functions put them in the packets' number slots (0x4C for FRAME_1 and 0x47 for TEST_1 in
 * sceGsSetDefDrawEnv). Matched functions prove most of them, for example ST and XYZF2 (nkGsDrawFF), UV
 * (hSetUV), TEX2_1 and TEX2_2 (vtIPU_sendClut), ALPHA_1 (hSetAlphaMode) and FBA_1 (nkGsSetFBA1). Others are
 * stored by FOGCOL's nkSetFogCol (0x001A3480), HWREG's kz_Set_DrawPixel (0x00172BF8) and PABE's BgDraw
 * (0x0021CCB0).
 */
#define SCE_GS_PRIM       0x00
#define SCE_GS_RGBAQ      0x01
#define SCE_GS_ST         0x02
#define SCE_GS_UV         0x03
#define SCE_GS_XYZF2      0x04
#define SCE_GS_XYZ2       0x05
#define SCE_GS_TEX0_1     0x06
#define SCE_GS_TEX0_2     0x07
#define SCE_GS_CLAMP_1    0x08
#define SCE_GS_CLAMP_2    0x09
#define SCE_GS_XYZ3       0x0d
#define SCE_GS_TEX1_1     0x14
#define SCE_GS_TEX1_2     0x15
#define SCE_GS_TEX2_1     0x16
#define SCE_GS_TEX2_2     0x17
#define SCE_GS_XYOFFSET_1 0x18
#define SCE_GS_XYOFFSET_2 0x19
#define SCE_GS_TEXA       0x3b
#define SCE_GS_FOGCOL     0x3d
#define SCE_GS_TEXFLUSH   0x3f
#define SCE_GS_SCISSOR_1  0x40
#define SCE_GS_SCISSOR_2  0x41
#define SCE_GS_ALPHA_1    0x42
#define SCE_GS_ALPHA_2    0x43
#define SCE_GS_TEST_1     0x47
#define SCE_GS_TEST_2     0x48
#define SCE_GS_PABE       0x49
#define SCE_GS_FBA_1      0x4a
#define SCE_GS_FBA_2      0x4b
#define SCE_GS_FRAME_1    0x4c
#define SCE_GS_FRAME_2    0x4d
#define SCE_GS_ZBUF_1     0x4e
#define SCE_GS_ZBUF_2     0x4f
#define SCE_GS_BITBLTBUF  0x50
#define SCE_GS_TRXPOS     0x51
#define SCE_GS_TRXREG     0x52
#define SCE_GS_TRXDIR     0x53
#define SCE_GS_HWREG      0x54
#define SCE_GS_FINISH     0x61

/*
 * Primitive types and PRIM flag bits. Matched functions encode POINT (hSetPoint), LINESTRIP (hSetLineF2S),
 * TRISTRIP (hSetPolyF3F) and ABE (hSetAlphaMode); hrSetPacketMirFan3 passes 0x2DD, TRIFAN with IIP, TME, ABE,
 * AA1 and CTXT (0x00106AF0); sceGsSetDefClear stores PRIM 6 for its sprite.
 */
#define SCE_GS_PRIM_POINT     0
#define SCE_GS_PRIM_LINE      1
#define SCE_GS_PRIM_LINESTRIP 2
#define SCE_GS_PRIM_TRI       3
#define SCE_GS_PRIM_TRISTRIP  4
#define SCE_GS_PRIM_TRIFAN    5
#define SCE_GS_PRIM_SPRITE    6
#define SCE_GS_PRIM_IIP       (1 << 3)
#define SCE_GS_PRIM_TME       (1 << 4)
#define SCE_GS_PRIM_ABE       (1 << 6)

/*
 * Pixel storage modes. nkGsInitEnv passes 0 for PSMCT32 and 0x3A for PSMZ16S, nkGsInitFF 1 for PSMCT24 and
 * SampleInit 0x30 for PSMZ32 (0x00216D80); matched functions use PSMCT16 and PSMT8 (hAddGim), PSMCT16S
 * (kitEffectBufEnable), PSMT4 (vtIPU_sendClut) and PSMZ24 (nkGsInitFrm).
 */
#define SCE_GS_PSMCT32  0x00
#define SCE_GS_PSMCT24  0x01
#define SCE_GS_PSMCT16  0x02
#define SCE_GS_PSMCT16S 0x0a
#define SCE_GS_PSMT8    0x13
#define SCE_GS_PSMT4    0x14
#define SCE_GS_PSMZ32   0x30
#define SCE_GS_PSMZ24   0x31
#define SCE_GS_PSMZ16S  0x3a

/*
 * Z test values; the game also passes them as ZBUF's ZMSK and as sceGsSetDefDrawEnv's ztest. ZNOUSE is 0:
 * EffBuffClear stores TEST_2 = 3 for SCE_GS_SET_TEST_2(1, 1, 0, 0, 0, 0, 0, ZNOUSE), DrawClipZone stores
 * ZBUF 0x3A00008C with ZMSK ZNOUSE, and nkGsInitFF passes 0 as ztest. ZALWAYS is 1: kitInitAlphaPlane
 * stores ZBUF_2 0x10A00008C with ZMSK ZALWAYS. nkGsInitEnv passes 3 for ZGREATER; the matched
 * OutlineExecution uses ZGEQUAL.
 */
#define SCE_GS_ZNOUSE   0
#define SCE_GS_ZALWAYS  1
#define SCE_GS_ZGEQUAL  2
#define SCE_GS_ZGREATER 3

/* TEX0.TFX and TEX1 filter values, used by matched functions: MODULATE and DECAL (OutlineExecution),
 * LINEAR (DrawSpriteRegSet). */
#define SCE_GS_MODULATE 0
#define SCE_GS_DECAL    1
#define SCE_GS_LINEAR   1

/* sceGsResetGraph and sceGsSetDefDBuffDc arguments: nkInitPS2 passes 1, 2, 1 for INTERLACE, NTSC, FRAME;
 * nkGsInitEnv passes 1 for CLEAR. */
#define SCE_GS_INTERLACE 1
#define SCE_GS_NTSC      2
#define SCE_GS_FRAME     1
#define SCE_GS_CLEAR     1

/*
 * Register value packing: each argument is widened to 64 bits, then shifted to its field. hSetRGB's constant
 * 0x180000000 for SCE_GS_SET_RGBAQ(r, g, b, 0x80, 1) shows the widening and that Q is packed as an integer.
 * Matched functions prove the positions, for example ALPHA (hSetAlphaMode), CLAMP and TEXA
 * (hSetTEXnDefault), TEX1 (SpecEnvInit), TEX2 (vtIPU_sendClut), TRXPOS and TRXDIR (hAddGim), UV (hSetUV),
 * XYOFFSET and FRAME (nkGsSetDrawEnv). nkDrawFilterShadeOff builds SCISSOR(0, 0x27F, 0, 0x1BF) as
 * 0x01BF0000027F0000. XYZF's F position does not show in retail: its only use passes 0.
 */
#define SCE_GS_SET_ALPHA(a, b, c, d, fix) ((unsigned long)(a) | ((unsigned long)(b) << 2) | ((unsigned long)(c) << 4) | ((unsigned long)(d) << 6) | ((unsigned long)(fix) << 32))
#define SCE_GS_SET_ALPHA_1 SCE_GS_SET_ALPHA
#define SCE_GS_SET_ALPHA_2 SCE_GS_SET_ALPHA
#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm) ((unsigned long)(sbp) | ((unsigned long)(sbw) << 16) | ((unsigned long)(spsm) << 24) | ((unsigned long)(dbp) << 32) | ((unsigned long)(dbw) << 48) | ((unsigned long)(dpsm) << 56))
#define SCE_GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv) ((unsigned long)(wms) | ((unsigned long)(wmt) << 2) | ((unsigned long)(minu) << 4) | ((unsigned long)(maxu) << 14) | ((unsigned long)(minv) << 24) | ((unsigned long)(maxv) << 34))
#define SCE_GS_SET_CLAMP_1 SCE_GS_SET_CLAMP
#define SCE_GS_SET_CLAMP_2 SCE_GS_SET_CLAMP
#define SCE_GS_SET_FBA(fba) ((unsigned long)(fba))
#define SCE_GS_SET_FBA_1 SCE_GS_SET_FBA
#define SCE_GS_SET_FBA_2 SCE_GS_SET_FBA
#define SCE_GS_SET_FRAME(fbp, fbw, psm, fbmsk) ((unsigned long)(fbp) | ((unsigned long)(fbw) << 16) | ((unsigned long)(psm) << 24) | ((unsigned long)(fbmsk) << 32))
#define SCE_GS_SET_FRAME_1 SCE_GS_SET_FRAME
#define SCE_GS_SET_FRAME_2 SCE_GS_SET_FRAME
#define SCE_GS_SET_PABE(pabe) ((unsigned long)(pabe))
#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) ((unsigned long)(prim) | ((unsigned long)(iip) << 3) | ((unsigned long)(tme) << 4) | ((unsigned long)(fge) << 5) | ((unsigned long)(abe) << 6) | ((unsigned long)(aa1) << 7) | ((unsigned long)(fst) << 8) | ((unsigned long)(ctxt) << 9) | ((unsigned long)(fix) << 10))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) ((unsigned long)(r) | ((unsigned long)(g) << 8) | ((unsigned long)(b) << 16) | ((unsigned long)(a) << 24) | ((unsigned long)(q) << 32))
#define SCE_GS_SET_SCISSOR(scax0, scax1, scay0, scay1) ((unsigned long)(scax0) | ((unsigned long)(scax1) << 16) | ((unsigned long)(scay0) << 32) | ((unsigned long)(scay1) << 48))
#define SCE_GS_SET_SCISSOR_2 SCE_GS_SET_SCISSOR
#define SCE_GS_SET_TEST(ate, atst, aref, afail, date, datm, zte, ztst) ((unsigned long)(ate) | ((unsigned long)(atst) << 1) | ((unsigned long)(aref) << 4) | ((unsigned long)(afail) << 12) | ((unsigned long)(date) << 14) | ((unsigned long)(datm) << 15) | ((unsigned long)(zte) << 16) | ((unsigned long)(ztst) << 17))
#define SCE_GS_SET_TEST_1 SCE_GS_SET_TEST
#define SCE_GS_SET_TEST_2 SCE_GS_SET_TEST
#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) ((unsigned long)(tbp) | ((unsigned long)(tbw) << 14) | ((unsigned long)(psm) << 20) | ((unsigned long)(tw) << 26) | ((unsigned long)(th) << 30) | ((unsigned long)(tcc) << 34) | ((unsigned long)(tfx) << 35) | ((unsigned long)(cbp) << 37) | ((unsigned long)(cpsm) << 51) | ((unsigned long)(csm) << 55) | ((unsigned long)(csa) << 56) | ((unsigned long)(cld) << 61))
#define SCE_GS_SET_TEX0_2 SCE_GS_SET_TEX0
#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k) ((unsigned long)(lcm) | ((unsigned long)(mxl) << 2) | ((unsigned long)(mmag) << 5) | ((unsigned long)(mmin) << 6) | ((unsigned long)(mtba) << 9) | ((unsigned long)(l) << 19) | ((unsigned long)(k) << 32))
#define SCE_GS_SET_TEX1_1 SCE_GS_SET_TEX1
#define SCE_GS_SET_TEX1_2 SCE_GS_SET_TEX1
#define SCE_GS_SET_TEX2(psm, cbp, cpsm, csm, csa, cld) (((unsigned long)(psm) << 20) | ((unsigned long)(cbp) << 37) | ((unsigned long)(cpsm) << 51) | ((unsigned long)(csm) << 55) | ((unsigned long)(csa) << 56) | ((unsigned long)(cld) << 61))
#define SCE_GS_SET_TEXA(ta0, aem, ta1) ((unsigned long)(ta0) | ((unsigned long)(aem) << 15) | ((unsigned long)(ta1) << 32))
#define SCE_GS_SET_TRXDIR(xdir) ((unsigned long)(xdir))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir) ((unsigned long)(ssax) | ((unsigned long)(ssay) << 16) | ((unsigned long)(dsax) << 32) | ((unsigned long)(dsay) << 48) | ((unsigned long)(dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) ((unsigned long)(rrw) | ((unsigned long)(rrh) << 32))
#define SCE_GS_SET_UV(u, v) ((unsigned long)(u) | ((unsigned long)(v) << 16))
#define SCE_GS_SET_XYOFFSET(ofx, ofy) ((unsigned long)(ofx) | ((unsigned long)(ofy) << 32))
#define SCE_GS_SET_XYOFFSET_2 SCE_GS_SET_XYOFFSET
#define SCE_GS_SET_XYZ(x, y, z) ((unsigned long)(x) | ((unsigned long)(y) << 16) | ((unsigned long)(z) << 32))
#define SCE_GS_SET_XYZ2 SCE_GS_SET_XYZ
#define SCE_GS_SET_XYZ3 SCE_GS_SET_XYZ
#define SCE_GS_SET_XYZF(x, y, z, f) ((unsigned long)(x) | ((unsigned long)(y) << 16) | ((unsigned long)(z) << 32) | ((unsigned long)(f) << 56))
#define SCE_GS_SET_XYZF2 SCE_GS_SET_XYZF
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((unsigned long)(zbp) | ((unsigned long)(psm) << 24) | ((unsigned long)(zmsk) << 32))
#define SCE_GS_SET_ZBUF_1 SCE_GS_SET_ZBUF
#define SCE_GS_SET_ZBUF_2 SCE_GS_SET_ZBUF

/*
 * sceGsSetDefDrawEnv's packet, 0x80 bytes: eight value/number pairs, FRAME_1 (+0x00), ZBUF_1 (+0x10),
 * XYOFFSET_1 (+0x20), SCISSOR_1 (+0x30), registers 0x1A, 0x46 and 0x45, then TEST_1 (+0x70).
 * sceGsSetDefDrawEnv2 stores the _2 registers in the same places.
 */
typedef struct {
    sceGsFrame frame1;
    unsigned long p0;
    sceGsZbuf zbuf1;
    unsigned long p1;
    unsigned long xyoffset1;
    unsigned long p2;
    unsigned long scissor1;
    unsigned long p3[7];
    unsigned long test1;
    unsigned long p4;
} sceGsDrawEnv1;

typedef struct {
    sceGsFrame frame2;
    unsigned long p0;
    sceGsZbuf zbuf2;
    unsigned long p1;
    unsigned long xyoffset2;
    unsigned long p2;
    unsigned long scissor2;
    unsigned long p3[7];
    unsigned long test2;
    unsigned long p4;
} sceGsDrawEnv2;

/* sceGsSetDefClear's packet, 0x60 bytes: TEST_1, PRIM (register 0, value 6), RGBAQ (+0x20), XYZ2, XYZ2,
 * TEST_1. */
typedef struct {
    unsigned long p0[4];
    sceGsRgbaq rgbaq;
    unsigned long p1[7];
} sceGsClear;

/* sceGsSetDefTexEnv's packet, 0x40 bytes: TEXFLUSH (0x3F, or 0x7F when flush is 0), TEX1_1, TEX0_1, CLAMP_1;
 * sceGsSetDefTexEnv2 stores the _2 registers. */
typedef struct {
    unsigned long opaque[8];
} sceGsTexEnv;

typedef struct {
    unsigned long opaque[8];
} sceGsTexEnv2;

/* sceGsSetDefLoadImage's packet, 0x60 bytes: a GIF tag, BITBLTBUF, TRXPOS, TRXREG, TRXDIR (0x50-0x53) and the
 * image's GIF tag. */
typedef struct {
    u_long128 opaque[6];
} sceGsLoadImage;

/* sceGsSetDefStoreImage's packet, 0x70 bytes: four words, a GIF tag, BITBLTBUF, TRXPOS, TRXREG, FINISH (0x61)
 * and TRXDIR. */
typedef struct {
    u_long128 opaque[7];
} sceGsStoreImage;

/*
 * sceGsSetDefDBuffDc's packets, 0x330 bytes as GAME_WORK.db in include/gbl.h needs: two display
 * environments (+0x000, +0x028) and a GIF tag (+0x050), then draw01 +0x060, draw02 +0x0E0, clear0 +0x160,
 * a GIF tag (+0x1C0), draw11 +0x1D0, draw12 +0x250 and clear1 +0x2D0.
 */
typedef struct {
    u_long128 p0[6];
    sceGsDrawEnv1 draw01;
    sceGsDrawEnv2 draw02;
    sceGsClear clear0;
    u_long128 p1;
    sceGsDrawEnv1 draw11;
    sceGsDrawEnv2 draw12;
    sceGsClear clear1;
} sceGsDBuffDc;

#ifdef __cplusplus
extern "C" {
#endif

/* nkInitPS2 passes 0, SCE_GS_INTERLACE, SCE_GS_NTSC and SCE_GS_FRAME. */
void sceGsResetGraph(short mode, short interlace, short video, short field);
void sceGsResetPath(void);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, int unused); /* the library never reads its second argument: its type is unknown */
void sceGsSetDefDBuffDc(sceGsDBuffDc *db, short psm, short w, short h, short ztest, short zpsm, short clear);
void sceGsSwapDBuffDc(sceGsDBuffDc *db, int id);
void sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short centerx, short centery, short halfoff);
void sceGsSetHalfOffset2(sceGsDrawEnv2 *draw, short centerx, short centery, short halfoff);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefDrawEnv2(sceGsDrawEnv2 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefClear(sceGsClear *cp, short ztest, short x, short y, short w, short h, unsigned char r,
                     unsigned char g, unsigned char b, unsigned char a, unsigned int z);
int sceGsSetDefClear2(sceGsClear *cp, short ztest, short x, short y, short w, short h, unsigned char r,
                      unsigned char g, unsigned char b, unsigned char a, unsigned int z);
/*
 * The last four arguments come on the stack (lh at 0, 8, 0x10 and 0x18): sceGsSetDefTexEnv shifts the first
 * three to TEX0's bits 37, 51 and 61 (CBP, CPSM, CLD) and masks the fourth with 1. TCC is always 1, and flush
 * selects TEXFLUSH or 0x7F for the first slot.
 */
int sceGsSetDefTexEnv(sceGsTexEnv *tp, short flush, short tbp0, short tbw, short psm, short w, short h,
                      short tfx, short cbp, short cpsm, short cld, short filter);
int sceGsSetDefTexEnv2(sceGsTexEnv2 *tp, short flush, short tbp0, short tbw, short psm, short w, short h,
                       short tfx, short cbp, short cpsm, short cld, short filter);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w,
                         short h);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w,
                          short h);
/* Both callers pass a u128 pointer (src/take/sfxbios.c, src/nakano/capture.c). */
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *src);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dst);

#ifdef __cplusplus
}
#endif

#endif
