/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * EE hardware registers. Addresses and bit positions are facts of the hardware; each group names the
 * retail code (tools/kl2.py asm NAME) that shows them. The code uses a register name as a pointer
 * (`*T0_COUNT`, `*D_CTRL |= ...`) and reads or writes through DGET_x() and DPUT_x(v). Retail reloads
 * D2_CHCR on every pass of kitPacketKickPath3's wait loop, so the pointers are volatile; and it reads and
 * writes the DMAC and timer registers with lw/sw (32 bits), the GS privileged registers with sd (64 bits).
 */
#ifndef KL2_SDK_EEREGS_H
#define KL2_SDK_EEREGS_H

#include <eetypes.h>

/* Timer 0. T0_MODE = 0x10000010, written 0x83 by main (0x001A2E60). main shows only the sum, so the split
 * into CLKS 3 and CUE 0x80 is an inference. */
#define T0_COUNT ((volatile unsigned int *)0x10000000)
#define T0_MODE  ((volatile unsigned int *)0x10000010)
#define T_MODE_CLKS_M 0x0003
#define T_MODE_CUE_M  0x0080
#define DGET_T0_COUNT()  (*T0_COUNT)
#define DPUT_T0_COUNT(x) (*T0_COUNT = (x))

/*
 * DMA channels. sceDmaGetChan returns channel n's block from its table at 0x003D9550: 0x10008000 (0, VIF0),
 * 0x10009000 (1, VIF1), 0x1000A000 (2, GIF), 0x1000B000 (3, fromIPU), 0x1000B400 (4, toIPU), 0x1000D000
 * (8, fromSPR), 0x1000D400 (9, toSPR). Registers inside a block: CHCR +0x00, MADR +0x10, QWC +0x20,
 * TADR +0x30, SADR +0x80. Retail, by channel: Vu0ProgTrans (D0 CHCR, QWC, TADR), WriteVram (D1 CHCR),
 * kitPacketKickPath3 (D2 CHCR, MADR, QWC), abMfifoInit (D2 TADR, D8 MADR), vtIPU_decode (D3 CHCR, MADR,
 * QWC; D4 CHCR, MADR, QWC, TADR), abMfifoSend (D8 CHCR, QWC, SADR), vtIPU_sendBsdataToSPR (D9 CHCR, MADR,
 * QWC, SADR).
 */
#define D0_CHCR ((volatile unsigned int *)0x10008000)
#define D0_QWC  ((volatile unsigned int *)0x10008020)
#define D0_TADR ((volatile unsigned int *)0x10008030)
#define D1_CHCR ((volatile unsigned int *)0x10009000)
#define D2_CHCR ((volatile unsigned int *)0x1000a000)
#define D2_MADR ((volatile unsigned int *)0x1000a010)
#define D2_QWC  ((volatile unsigned int *)0x1000a020)
#define D2_TADR ((volatile unsigned int *)0x1000a030)
/* IPU command and control: vtIPU_decodeSCE writes 0x10002010 and 0x10002000 (tools/kl2.py asm vtIPU_decodeSCE). */
#define IPU_CMD  ((volatile unsigned int *)0x10002000)
#define IPU_CTRL ((volatile unsigned int *)0x10002010)

#define D3_CHCR ((volatile unsigned int *)0x1000b000)
#define D3_MADR ((volatile unsigned int *)0x1000b010)
#define D3_QWC  ((volatile unsigned int *)0x1000b020)
#define D4_CHCR ((volatile unsigned int *)0x1000b400)
#define D4_MADR ((volatile unsigned int *)0x1000b410)
#define D4_QWC  ((volatile unsigned int *)0x1000b420)
#define D4_TADR ((volatile unsigned int *)0x1000b430)
#define D8_CHCR ((volatile unsigned int *)0x1000d000)
#define D8_MADR ((volatile unsigned int *)0x1000d010)
#define D8_QWC  ((volatile unsigned int *)0x1000d020)
#define D8_SADR ((volatile unsigned int *)0x1000d080)
#define D9_CHCR ((volatile unsigned int *)0x1000d400)
#define D9_MADR ((volatile unsigned int *)0x1000d410)
#define D9_QWC  ((volatile unsigned int *)0x1000d420)
#define D9_SADR ((volatile unsigned int *)0x1000d480)

/* DMAC control. D_CTRL 0x1000E000, D_STAT 0x1000E010, D_PCR 0x1000E020 (vtIPU_init); D_RBSR 0x1000E040 and
 * D_RBOR 0x1000E050 (abMfifoInit). */
#define D_CTRL  ((volatile unsigned int *)0x1000e000)
#define D_STAT  ((volatile unsigned int *)0x1000e010)
#define D_PCR   ((volatile unsigned int *)0x1000e020)
#define D_RBSR  ((volatile unsigned int *)0x1000e040)
#define D_RBOR  ((volatile unsigned int *)0x1000e050)
/* Read and write addresses of the same register (jDmaPauseOn). */
#define D_ENABLER ((volatile unsigned int *)0x1000f520)
#define D_ENABLEW ((volatile unsigned int *)0x1000f590)

#define DGET_D2_CHCR()   (*D2_CHCR)
#define DGET_D2_TADR()   (*D2_TADR)
#define DGET_D8_CHCR()   (*D8_CHCR)
#define DGET_D8_MADR()   (*D8_MADR)
#define DGET_D_CTRL()    (*D_CTRL)
#define DGET_D_ENABLER() (*D_ENABLER)
#define DPUT_D0_CHCR(x)  (*D0_CHCR = (x))
#define DPUT_D0_QWC(x)   (*D0_QWC = (x))
#define DPUT_D0_TADR(x)  (*D0_TADR = (x))
#define DPUT_D2_CHCR(x)  (*D2_CHCR = (x))
#define DPUT_D2_MADR(x)  (*D2_MADR = (x))
#define DPUT_D2_QWC(x)   (*D2_QWC = (x))
#define DPUT_D2_TADR(x)  (*D2_TADR = (x))
#define DPUT_D8_MADR(x)  (*D8_MADR = (x))
#define DPUT_D8_QWC(x)   (*D8_QWC = (x))
#define DPUT_D8_SADR(x)  (*D8_SADR = (x))
#define DPUT_D_CTRL(x)   (*D_CTRL = (x))
#define DPUT_D_STAT(x)   (*D_STAT = (x))
#define DPUT_D_RBSR(x)   (*D_RBSR = (x))
#define DPUT_D_RBOR(x)   (*D_RBOR = (x))
#define DPUT_D_ENABLEW(x) (*D_ENABLEW = (x))

/*
 * Bit fields: _O is the bit offset, _M the mask. CHCR: MOD at bits 2-3, TTE at bit 6, STR at bit 8
 * (DmaSend_Mac clears bits 2-3 and ors 0x104 for MOD 1 and STR 1; kz_Set_Line ors 0x40 for TTE; nkInitDma
 * stores 0x44 for MOD 1 and TTE 1; kitPacketKickPath3 tests 0x100). D_CTRL MFD is bits 2-3
 * (abMfifoSwapDBuffDc masks it with -0xD, then ors 0xC); D_PCR CPCn is bit n (vtIPU_init ors 0x318 for 3, 4,
 * 8, 9); D_ENABLER CPND is bit 16 (jDmaPauseOn).
 */
#define D_CHCR_MOD_O 2
#define D_CHCR_TTE_O 6
#define D_CHCR_STR_M 0x00000100
#define D_CTRL_MFD_M 0x0000000c
#define D_PCR_CPC3_M 0x00000008
#define D_PCR_CPC4_M 0x00000010
#define D_PCR_CPC8_M 0x00000100
#define D_PCR_CPC9_M 0x00000200
#define D_ENABLER_CPND_M 0x00010000

/* A channel's CHCR (sceDmaChan in libdma.h): the fields the game sets by name, MOD (DmaSend_Mac), TTE
 * (kz_Set_Line) and STR (DmaSend_Mac), at the bits above. The other bits are unnamed. */
typedef struct {
    unsigned : 2;
    unsigned MOD : 2;
    unsigned : 2;
    unsigned TTE : 1;
    unsigned : 1;
    unsigned STR : 1;
    unsigned : 23;
} tD_CHCR;

/*
 * GS privileged registers, written 64 bits at a time (sd in nkGsInitFF): PMODE 0x12000000, DISPFB1
 * 0x12000070, DISPLAY1 0x12000080, DISPFB2 0x12000090, DISPLAY2 0x120000A0, BGCOLOR 0x120000E0. The matched
 * nkGsInitFF sets the PMODE, DISPFB, DISPLAY and BGCOLOR fields below by name (for example DISPLAY.MAGH,
 * bits 23-26, with the mask 0xF87FFFFF).
 */
#define GS_PMODE    ((volatile unsigned long *)0x12000000)
#define GS_DISPFB1  ((volatile unsigned long *)0x12000070)
#define GS_DISPLAY1 ((volatile unsigned long *)0x12000080)
#define GS_DISPFB2  ((volatile unsigned long *)0x12000090)
#define GS_DISPLAY2 ((volatile unsigned long *)0x120000a0)
#define GS_BGCOLOR  ((volatile unsigned long *)0x120000e0)
#define DPUT_GS_PMODE(x)    (*GS_PMODE = (x))
#define DPUT_GS_DISPFB1(x)  (*GS_DISPFB1 = (x))
#define DPUT_GS_DISPLAY1(x) (*GS_DISPLAY1 = (x))
#define DPUT_GS_DISPFB2(x)  (*GS_DISPFB2 = (x))
#define DPUT_GS_DISPLAY2(x) (*GS_DISPLAY2 = (x))
#define DPUT_GS_BGCOLOR(x)  (*GS_BGCOLOR = (x))

typedef struct {
    unsigned long EN1 : 1;
    unsigned long EN2 : 1;
    unsigned long CRTMD : 3;
    unsigned long MMOD : 1;
    unsigned long AMOD : 1;
    unsigned long SLBG : 1;
    unsigned long ALP : 8;
    unsigned long p0 : 48;
} tGS_PMODE;

/* SMODE2: src/nakano/gssub.h embeds one and names no field. */
typedef struct {
    unsigned long opaque;
} tGS_SMODE2;

typedef struct {
    unsigned long FBP : 9;
    unsigned long FBW : 6;
    unsigned long PSM : 5;
    unsigned long p0 : 12;
    unsigned long DBX : 11;
    unsigned long DBY : 11;
    unsigned long p1 : 10;
} tGS_DISPFB1;

typedef struct {
    unsigned long DX : 12;
    unsigned long DY : 11;
    unsigned long MAGH : 4;
    unsigned long MAGV : 2;
    unsigned long p0 : 3;
    unsigned long DW : 12;
    unsigned long DH : 11;
    unsigned long p1 : 9;
} tGS_DISPLAY1;

typedef struct {
    unsigned long R : 8;
    unsigned long G : 8;
    unsigned long B : 8;
    unsigned long p0 : 40;
} tGS_BGCOLOR;

/* VU data memories as the EE maps them: SetVu0MemImage reads 0x11004000, SetVu1MemImage 0x1100C000. */
#define VU0_MEM ((volatile unsigned int *)0x11004000)
#define VU1_MEM ((volatile unsigned int *)0x1100c000)
/* VU0 micro memory: vtIPU_sendClut stores 0x11000000 where taro_movie.c writes (u32)VU0_MICRO. */
#define VU0_MICRO ((volatile unsigned int *)0x11000000)

/*
 * GS register fields as bit offset (_O) and mask (_M), each used by a matched function: TEX0 TCC bit 34 and
 * TFX bits 35-36 (StarEnvInit, SpJumpEnvInit); PRIM FGE 5 (hSetFog), ABE 6 (hSetAlpha), AA1 7 (hSetAnti),
 * FST 8 (hSetFST), CTXT 9 (hSetCTXT), FIX 10 (hSetFIX); BITBLTBUF DBP bits 32-45 and DBW 48-53, TRXPOS DSAX
 * 32-42 and DSAY 48-58, TRXREG RRW 0-11 and RRH 32-43 (hr_read_gmsh).
 */
#define GS_TEX0_TCC_O 34
#define GS_TEX0_TFX_O 35
#define GS_PRIM_ABE_M (0x1 << 6)
#define GS_PRIM_AA1_M (0x1 << 7)
#define GS_PRIM_FST_O 8
#define GS_PRIM_FST_M (0x1 << 8)
#define GS_PRIM_CTXT_O 9
#define GS_PRIM_CTXT_M (0x1 << 9)
#define GS_PRIM_FIX_O 10
#define GS_PRIM_FIX_M (0x1 << 10)
#define GS_PRIM_FGE_M (0x1 << 5)
#define GS_BITBLTBUF_DBP_O 32
#define GS_BITBLTBUF_DBP_M (0x3fffUL << 32)
#define GS_BITBLTBUF_DBW_O 48
#define GS_BITBLTBUF_DBW_M (0x3fUL << 48)
#define GS_TRXPOS_DSAX_O 32
#define GS_TRXPOS_DSAX_M (0x7ffUL << 32)
#define GS_TRXPOS_DSAY_O 48
#define GS_TRXPOS_DSAY_M (0x7ffUL << 48)
#define GS_TRXREG_RRW_O 0
#define GS_TRXREG_RRW_M (0xfffUL << 0)
#define GS_TRXREG_RRH_O 32
#define GS_TRXREG_RRH_M (0xfffUL << 32)

#endif
