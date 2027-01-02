/* Clean-room reconstruction from SLUS_201.51. sceGsResetGraph gets this
 * address at 0x002FF7B0. The halfword stores at +0,+2,+4,+6 and the handler
 * checks at +8,+12 describe the block initialised at 0x003D9510. */
#include <types.h>
#include <ee_mmio.h>
#include <libgraph.h>
#include <ee_sync.h>
#include <ee_interrupt.h>
#include <ee_vu_control.h>
#include <ee_gs_fifo.h>
#include <stdio.h>

typedef struct {
    short interlace;
    short mode;
    short frame;
    short revision;
    int handlerActive;
    int handlerId;
    /* sceGszbufaddr and sceGsSetDefDBuffDc read the first four
       halfwords in one aligned 64-bit load. */
} GsParams __attribute__((aligned(8)));

static GsParams params = { SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME, 3, 0, 0 };

GsParams *sceGsGetGParam(void) {
    return &params;
}

extern void func_00327AA0(int interlace, int mode, int frame);
extern u64 GsPutIMR(u64 mask);
extern int DisableIntc(int line);
extern int RemoveIntcHandler(int line, int id);

void sceGsResetGraph(short reset, short interlace, short mode, short frame) {
    GsParams *param;
    switch (reset) {
        case 0:
            param = sceGsGetGParam();
            *(vu64 *)0x12001000 = 0x200;
            param->interlace = interlace;
            param->mode = mode;
            param->revision = (*(vu64 *)0x12001000 >> 16) & 0xFF;
            GsPutIMR(0xFF00);
            param->frame = frame != 0;
            if (param->handlerActive) {
                DisableIntc(2);
                RemoveIntcHandler(2, param->handlerId);
                param->handlerActive = 0;
                param->handlerId = 0;
            }
            func_00327AA0(interlace & 1, mode & 0xFF, frame & 1);
            break;
        case 1:
            *(vu64 *)0x12001000 = 0x100;
            break;
    }
}

/* At 0x002FF8B8..0x002FF8DC, a1 points to the two VIF1 quadwords
 * at 0x003D9520. The first travels through a0, the second through v0. */
static u32 resetPacket[8] __attribute__((aligned(16))) = {
    0x01000404, 0x20000000, 0, 0x05000000,
    0x06000000, 0x03000000, 0x02000000, 0x04000000
};

void sceGsResetPath(void) {
    u32 control;
    u32 *gifControl;
    register const u128 *packet __asm__("$5");
    register u128 data __asm__("$4");

    *(vu32 *)0x10003C10 = 1;
    *(vu32 *)0x10003C20 = 2;
    control = ee_sync_read_fbrst();
    ee_vu_write_fbrst(control | 0x200);
    ee_sync_p();
    gifControl = (u32 *)0x10003000;
    packet = (const u128 *)resetPacket;
    data = packet[0];
    *(volatile u128 *)0x10005000 = data;
    ee_vif1_end_packet((volatile u128 *)0x10005000, packet[1]);
    *gifControl = 1;
}

typedef struct {
    unsigned long pmode, smode2, dispfb, display, bgcolor;
} DisplayEnv;

/* DISPLAY uses the number of horizontal clock periods per pixel
 * minus one. Both output modes target 2560 clocks. */
#define GS_MAG(width) (((width) + 2559) / (width))
#define GS_DISPLAY(dx, dy, mx, w, h) \
    (((unsigned long)(mx) << 23) | ((unsigned long)(h) << 44) | \
     (unsigned long)(dx) | ((unsigned long)(dy) << 12) | ((unsigned long)(w) << 32))

void sceGsSetDefDispEnv(DisplayEnv *env, short psm, short width, short height, short x, short y) {
    GsParams *p = sceGsGetGParam();

    env->pmode = 0x66;
    if (p->interlace) {
        if (p->frame) env->smode2 = 3;
        else env->smode2 = 1;
    } else {
        env->smode2 = 2;
    }
    env->dispfb = ((unsigned long)(psm & 15) << 15) | ((unsigned long)(((width + 63) >> 6) & 63) << 9);
    if (p->mode == SCE_GS_NTSC) {
        if (p->interlace == 1) {
            env->display = GS_DISPLAY((636UL + x * GS_MAG(width)) & 4095, (50 + y) & 4095,
                                      GS_MAG(width) - 1, GS_MAG(width) * width - 1,
                                      p->frame ? height * 2 - 1 : height - 1);
        } else {
            env->display = GS_DISPLAY((636UL + x * GS_MAG(width)) & 4095, (25 + y) & 4095,
                                      GS_MAG(width) - 1, GS_MAG(width) * width - 1, height - 1);
        }
    } else if (p->mode == 3) { /* PAL */
        if (p->interlace == 1) {
            env->display = GS_DISPLAY((656UL + x * GS_MAG(width)) & 4095, (72 + y) & 4095,
                                      GS_MAG(width) - 1, GS_MAG(width) * width - 1,
                                      p->frame ? height * 2 - 1 : height - 1);
        } else {
            env->display = GS_DISPLAY((656UL + x * GS_MAG(width)) & 4095, (36 + y) & 4095,
                                      GS_MAG(width) - 1, GS_MAG(width) * width - 1, height - 1);
        }
    } else {
        printf("sceGsDefDispEnv:Not support displaymode for %d!!\n", p->mode);
    }
    env->bgcolor = 0;
}

short sceGszbufaddr(short psm, short width, short height) {
    GsParams *p = sceGsGetGParam();
    int x = (width + 63) / 64;
    int y;
    if (psm & 2) y = (height + 63) / 64;
    else y = (height + 31) / 32;
    if (p->interlace == 1 && p->frame == 0) return x * y;
    return x * y * 2;
}

int sceGsSetDefDrawEnv(sceGsDrawEnv1 *env, short psm, short width, short height, short test, short zpsm) {
    unsigned long *p = (unsigned long *)env;
    p[1] = SCE_GS_FRAME_1;
    p[0] = SCE_GS_SET_FRAME(0, ((width + 63) >> 6) & 63, psm & 15, 0);
    p[3] = SCE_GS_ZBUF_1;
    if (!test) p[2] = SCE_GS_SET_ZBUF(sceGszbufaddr(psm, width, height), zpsm & 15, 1);
    else p[2] = SCE_GS_SET_ZBUF(sceGszbufaddr(psm, width, height), zpsm & 15, 0);
    p[5] = SCE_GS_XYOFFSET_1;
    p[4] = SCE_GS_SET_XYOFFSET((2048UL - (width >> 1)) << 4, (2048UL - (height >> 1)) << 4);
    p[7] = SCE_GS_SCISSOR_1;
    p[6] = SCE_GS_SET_SCISSOR(0, width - 1, 0, height - 1);
    p[9] = 0x1A; /* PRMODECONT */
    p[8] |= 1;
    p[11] = 0x46; /* COLCLAMP */
    p[10] |= 1;
    p[13] = 0x45; /* DTHE */
    if (psm & 2) p[12] |= 1;
    else p[12] &= ~1UL;
    p[15] = SCE_GS_TEST_1;
    if (test) p[14] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, test & 3);
    else p[14] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1);
    ee_sync();
    return 8;
}

int sceGsSetDefClear(sceGsClear *env, short test, short x, short y, short w, short h,
                      u8 r, u8 g, u8 b, u8 a, u32 z) {
    unsigned long *p = (unsigned long *)env;
    p[1] = SCE_GS_TEST_1;
    p[0] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p[3] = SCE_GS_PRIM;
    p[2] = SCE_GS_PRIM_SPRITE;
    p[5] = SCE_GS_RGBAQ;
    p[4] = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
    p[7] = SCE_GS_XYZ2;
    p[6] = SCE_GS_SET_XYZ(x << 4, y << 4, z);
    p[9] = SCE_GS_XYZ2;
    p[8] = SCE_GS_SET_XYZ((x + w) << 4, (y + h) << 4, z);
    p[11] = SCE_GS_TEST_1;
    if (test) p[10] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, test & 3);
    else p[10] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    ee_sync();
    return 6;
}

extern void VSync(void);
extern long VSync2(void);

int sceGsSyncV(int mode) {
    GsParams *p = sceGsGetGParam();
    if (!p->handlerActive) {
        VSync();
        if (p->interlace == 1) return (*(vu64 *)0x12001000 >> 13) & 1;
    } else {
        long field = (VSync2() >> 13) & 1;
        if (p->interlace == 1) return field;
    }
    return 1;
}

/* The five wait loops share a timeout counter and the same register dump. */
#define GS_SYNC_TIMEOUT(unit) \
    ( \
        printf("sceGsSyncPath: " unit " does not terminate\r\n"), \
        printf("\t<D1_CHCR=%08x:", *ee_d1_chcr()), \
        printf("D1_TADR=%08x:", *ee_d1_tadr()), \
        printf("D1_MADR=%08x:", *ee_d1_madr()), \
        printf("D1_QWC=%08x>\r\n", *ee_d1_qwc()), \
        printf("\t<D2_CHCR=%08x:", *ee_d2_chcr()), \
        printf("D2_TADR=%08x:", *ee_d2_tadr()), \
        printf("D2_MADR=%08x:", *ee_d2_madr()), \
        printf("D2_QWC=%08x>\r\n", *ee_d2_qwc()), \
        printf("\t<VIF1_STAT=%08x:", *ee_vif1_stat()), \
        printf("GIF_STAT=%08x>\r\n", *ee_gif_stat()) \
    )

int sceGsSyncPath(int mode, int unused) {
    u32 wait = 0;
    register u32 status __asm__("$2");

    if (!mode) {
        while (*D1_CHCR & 0x100) {
            if (wait++ > 0x1000000) {
                GS_SYNC_TIMEOUT("DMA Ch.1");
                return -1;
            }
        }
        while (*D2_CHCR & 0x100) {
            if (wait++ > 0x1000000) {
                GS_SYNC_TIMEOUT("DMA Ch.2");
                return -1;
            }
        }
        while (*(vu32 *)0x10003C00 & 0x1F000003) {
            if (wait++ > 0x1000000) {
                GS_SYNC_TIMEOUT("VIF1");
                return -1;
            }
        }
        status = ee_vu_status_a2() & 0x100;
        while (status) {
            if (wait++ > 0x1000000) {
                GS_SYNC_TIMEOUT("VU1");
                return -1;
            }
            status = ee_vu_status_a2() & 0x100;
        }
        while (*(vu32 *)0x10003020 & 0xC00) {
            if (wait++ > 0x1000000) {
                GS_SYNC_TIMEOUT("GIF");
                return -1;
            }
        }
        return 0;
    } else {
        int busy = 0;
        if (*D1_CHCR & 0x100) busy |= 1;
        if (*D2_CHCR & 0x100) busy |= 2;
        if (*(vu32 *)0x10003C00 & 0x1F000003) busy |= 4;
        if (ee_vu_status_a2() & 0x100) busy |= 8;
        if (*(vu32 *)0x10003020 & 0xC00) busy |= 16;
        return busy;
    }
}

#undef GS_SYNC_TIMEOUT

int sceGsSetDefTexEnv(sceGsTexEnv *env, short flush, short tbp, short tbw, short psm, short tw, short th,
                     short tfx, short cbp, short cpsm, short cld, short filter) {
    unsigned long *p = env->opaque;

    if (flush) p[1] = SCE_GS_TEXFLUSH;
    else p[1] = 0x7F;
    p[0] = 0;
    p[5] = SCE_GS_TEX0_1;
    p[4] = SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, 1, tfx, cbp, cpsm, 0, 0, cld);
    p[3] = SCE_GS_TEX1_1;
    p[2] = SCE_GS_SET_TEX1(0, 0, filter & 1, filter, 0, 0, 0);
    p[7] = SCE_GS_CLAMP_1;
    p[6] = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
    ee_sync();
    return 4;
}

/* The image tag at +0x50 supplies the count for the second DMA. */
typedef struct {
    sceGifTag tag;
    unsigned long pairs[8];
    sceGifTag image;
} LoadPacket;

/* The load-image diagnostic at 0x003F30F0 precedes its format table. */
static const char loadSizeError[] __attribute__((aligned(16))) = "sceGsSetDefLoadImage: too big size\r\n";

int sceGsSetDefLoadImage(sceGsLoadImage *env, short dbp, short dbw, short psm, short x, short y, short w, short h) {
    LoadPacket *packet = (LoadPacket *)env;
    unsigned long *p = (unsigned long *)env;
    int qwc = 0;

    /* The table at 0x3F3120 groups formats by bits per pixel. */
    switch (psm) {
        case SCE_GS_PSMCT32: case SCE_GS_PSMZ32:
            qwc = (w * h) >> 2;
            break;
        case SCE_GS_PSMCT24: case SCE_GS_PSMZ24:
            qwc = (w * h * 3) >> 4;
            break;
        case SCE_GS_PSMCT16: case SCE_GS_PSMCT16S: case 0x32: case SCE_GS_PSMZ16S:
            qwc = (w * h) >> 3;
            break;
        case SCE_GS_PSMT8: case 0x1B:
            qwc = (w * h) >> 4;
            break;
        case SCE_GS_PSMT4: case 0x24: case 0x2C:
            qwc = (w * h) >> 5;
            break;
    }
    if (qwc > 0x7FFF) {
        printf(loadSizeError);
        return 0;
    }
    SCE_GIF_CLEAR_TAG(&packet->image);
    SCE_GIF_CLEAR_TAG(&packet->tag);
    packet->tag.NLOOP = 4;
    packet->tag.NREG = 1;
    packet->tag.REGS0 = SCE_GIF_PACKED_AD;
    p[2] = SCE_GS_SET_BITBLTBUF(0, 0, 0, dbp, dbw, psm);
    p[3] = SCE_GS_BITBLTBUF;
    p[4] = SCE_GS_SET_TRXPOS(0, 0, x, y, 0);
    p[5] = SCE_GS_TRXPOS;
    p[6] = SCE_GS_SET_TRXREG(w, h);
    p[7] = SCE_GS_TRXREG;
    p[8] = 0;
    p[9] = SCE_GS_TRXDIR;
    packet->image.NLOOP = qwc;
    packet->image.EOP = 1;
    packet->image.FLG = SCE_GIF_IMAGE;
    ee_sync();
    return 6;
}

/* The store command starts with four VIF words. The GS image
 * rectangle follows the transfer position at +0x40. */
typedef struct {
    u32 words[4];
    sceGifTag tag;
    unsigned long pairs[10];
} StorePacket;

int sceGsSetDefStoreImage(sceGsStoreImage *env, short sbp, short sbw, short psm, short x, short y, short w, short h) {
    StorePacket *packet = (StorePacket *)env;
    unsigned long *p = (unsigned long *)env;

    packet->words[0] = 0;
    packet->words[1] = 0x06008000;
    packet->words[2] = 0x13000000;
    packet->words[3] = 0x50000006;
    SCE_GIF_CLEAR_TAG(&packet->tag);
    packet->tag.NLOOP = 5;
    packet->tag.EOP = 1;
    packet->tag.NREG = 1;
    packet->tag.REGS0 = SCE_GIF_PACKED_AD;
    p[4] = SCE_GS_SET_BITBLTBUF(sbp, sbw, psm, 0, 0, 0);
    p[5] = SCE_GS_BITBLTBUF;
    p[6] = SCE_GS_SET_TRXPOS(x, y, 0, 0, 0);
    p[7] = SCE_GS_TRXPOS;
    p[8] = SCE_GS_SET_TRXREG(w, h);
    p[9] = SCE_GS_TRXREG;
    p[10] = 0;
    p[11] = SCE_GS_FINISH;
    p[12] = 1;
    p[13] = SCE_GS_TRXDIR;
    ee_sync();
    return 7;
}

int sceGsExecLoadImage(sceGsLoadImage *env, u_long128 *src) {
    u32 wait = 0;
    while (*D2_CHCR & 0x100) {
        if (wait++ > 0x1000000) {
            printf("sceGsExecLoadImage: DMA Ch.2 does not terminate\r\n");
            return -1;
        }
    }
    *D2_QWC = 6;
    if (((u32)env & 0x70000000) == 0x70000000) {
        *D2_MADR = ((u32)env & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D2_MADR = (u32)env & 0x0FFFFFFF;
    }
    *D2_CHCR = 0x101;
    while (*D2_CHCR & 0x100) {
        if (wait++ > 0x1000000) {
            printf("sceGsExecLoadImage: DMA Ch.2 does not terminate\r\n");
            return -1;
        }
    }
    *D2_QWC = ((LoadPacket *)env)->image.NLOOP;
    if (((u32)src & 0x70000000) == 0x70000000) {
        *D2_MADR = ((u32)src & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D2_MADR = (u32)src & 0x0FFFFFFF;
    }
    *D2_CHCR = 0x101;
    return 0;
}

#define D1_MADR ((vu32 *)0x10009010)
#define D1_QWC ((vu32 *)0x10009020)
#define VIF1_STAT ((vu32 *)0x10003C00)
#define VIF1_FBRST ((vu32 *)0x10003C10)
#define VIF1_FIFO ((volatile u128 *)0x10005000)
#define GIF_CTRL ((vu32 *)0x10003000)
#define GS_CSR ((vu64 *)0x12001000)
#define GS_BUSDIR ((vu64 *)0x12001040)

extern u64 GsGetIMR(void);

/* VIF1 flush at 0x003D9540 follows the two VIF reset quadwords. */
static u32 flushPacket[4] __attribute__((aligned(16))) = { 0x06000000, 0, 0, 0 };

/* The timeout string at 0x003F3250 starts the store-image diagnostics. */
static const char storeDmaTimeout[] __attribute__((aligned(16))) = "sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n";

static inline int gsResetReadback(void) {
    *GS_CSR = 0x100;
    *GS_BUSDIR = 0;
    *GIF_CTRL = 1;
    *VIF1_FBRST = 1;
    return -1;
}

int sceGsExecStoreImage(sceGsStoreImage *env, u_long128 *dst) {
    u32 wait = 0;
    int size;
    u64 mask;
    int i, bytes;
    int dma = 0, fifo = 0, tail = 0, skip = 0;
    int rows = 0;
    union { u128 q; u8 data[16]; } last;
    unsigned long *p = (unsigned long *)env;
    int w = p[8] & 0xFFF;
    int h = (p[8] >> 32) & 0xFFF;
    int psm = (p[4] >> 24) & 63;

    switch (psm) {
        case SCE_GS_PSMCT32: case SCE_GS_PSMZ32:
            bytes = w * h * 4;
            fifo = (bytes >> 4) & 7;
            tail = bytes & 15;
            dma = (bytes >> 4) & 0xFFFFFFF8;
            if (!tail) {
                rows = h;
                skip = 0;
            } else {
                rows = (h + 3) & 0xFFFFFFFC;
                size = (w * rows) >> 2;
                skip = size - dma - fifo - 1;
            }
            break;
        case SCE_GS_PSMCT24: case SCE_GS_PSMZ24:
            bytes = w * h * 3;
            fifo = (bytes >> 4) & 7;
            tail = bytes & 15;
            dma = (bytes >> 4) & 0xFFFFFFF8;
            if (!tail) {
                rows = h;
                skip = 0;
            } else {
                rows = (h + 15) & 0xFFFFFFF0;
                size = (w * rows * 3) >> 4;
                skip = size - dma - fifo - 1;
            }
            break;
        case SCE_GS_PSMCT16: case SCE_GS_PSMCT16S: case 0x32: case SCE_GS_PSMZ16S:
            bytes = w * h * 2;
            fifo = (bytes >> 4) & 7;
            tail = bytes & 15;
            dma = (bytes >> 4) & 0xFFFFFFF8;
            if (!tail) {
                rows = h;
                skip = 0;
            } else {
                rows = (h + 7) & 0xFFFFFFF8;
                size = (w * rows) >> 3;
                skip = size - dma - fifo - 1;
            }
            break;
        case SCE_GS_PSMT8: case 0x1B:
            bytes = w * h;
            fifo = (bytes >> 4) & 7;
            tail = bytes & 15;
            dma = (bytes >> 4) & 0xFFFFFFF8;
            if (!tail) {
                rows = h;
                skip = 0;
            } else {
                rows = (h + 7) & 0xFFFFFFF8;
                size = (w * rows) >> 4;
                skip = size - dma - fifo - 1;
            }
            break;
        case SCE_GS_PSMT4: case 0x24: case 0x2C:
            bytes = (w * h) >> 1;
            fifo = (bytes >> 4) & 7;
            tail = bytes & 15;
            dma = (bytes >> 4) & 0xFFFFFFF8;
            if (!tail) {
                rows = h;
                skip = 0;
            } else {
                rows = (h + 7) & 0xFFFFFFF8;
                size = (w * rows) >> 5;
                skip = size - dma - fifo - 1;
            }
            break;
    }
    if (tail) {
        *(unsigned long *)((u32)&p[8] | 0x20000000) = SCE_GS_SET_TRXREG((int)(p[8] & 0xFFF), rows);
    }
    while (*D1_CHCR & 0x100) {
        if (wait++ > 0x1000000) {
            printf(storeDmaTimeout);
            return -1;
        }
    }
    mask = GsPutIMR(GsGetIMR() | 0x200UL);
    *GS_CSR = 2;
    *D1_QWC = 7;
    if (((u32)env & 0x70000000) == 0x70000000) {
        *D1_MADR = ((u32)env & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D1_MADR = (u32)env & 0x0FFFFFFF;
    }
    *D1_CHCR = 0x101;
    while (*D1_CHCR & 0x100) {
        if (wait++ > 0x1000000) {
            printf(storeDmaTimeout);
            return -1;
        }
    }
    while (!(*GS_CSR & 2)) {
        if (wait++ > 0x1000000) {
            printf("sceGsExecStoreImage: GS does not terminate\r\n");
            *VIF1_FIFO = *(u128 *)flushPacket;
            return -1;
        }
    }
    *VIF1_STAT = 0x800000;
    *GS_BUSDIR = 1;
    if (dma) {
        *D1_QWC = dma;
        if (((u32)dst & 0x70000000) == 0x70000000) {
            *D1_MADR = ((u32)dst & 0x0FFFFFFF) | 0x80000000;
        } else {
            *D1_MADR = (u32)dst & 0x0FFFFFFF;
        }
        *D1_CHCR = 0x100;
        while (*D1_CHCR & 0x100) {
            if (wait++ > 0x1000000) {
                printf("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
                return gsResetReadback();
            }
        }
    }
    for (i = 0; i < fifo; ++i) {
        while (!(*VIF1_STAT & 0x1F000000)) {
            if (wait++ > 0x1000000) {
                printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                return gsResetReadback();
            }
        }
        dst[dma + i] = *VIF1_FIFO;
    }
    if (tail) {
        while (!(*VIF1_STAT & 0x1F000000)) {
            if (wait++ > 0x1000000) {
                printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                return gsResetReadback();
            }
        }
        last.q = *VIF1_FIFO;
        for (i = 0; i < tail; ++i) {
            ((u8 *)&dst[dma + fifo])[i] = last.data[i];
        }
        for (i = 0; i < skip; ++i) {
            while (!(*VIF1_STAT & 0x1F000000)) {
                if (wait++ > 0x1000000) {
                    printf("sceGsExecStoreImage: Enough data does not reach VIF1\n");
                    return gsResetReadback();
                }
            }
            last.q = *VIF1_FIFO;
        }
    }
    *VIF1_STAT = 0;
    *ee_gs_busdir() = 0;
    GsPutIMR(mask);
    *GS_CSR = 2;
    *VIF1_FIFO = *(u128 *)flushPacket;
    return 0;
}

void sceGsSetHalfOffset(sceGsDrawEnv1 *env, short cx, short cy, short half) {
    unsigned long scissor = env->scissor1;
    int y = (scissor >> 48) & 0x7FF;
    int x = (scissor >> 16) & 0x7FF;
    unsigned long fy = (cy - ((unsigned long)(y + 1) >> 1)) << 4;
    unsigned long fx = (cx - ((unsigned long)(x + 1) >> 1)) << 4;
    env->xyoffset1 = SCE_GS_SET_XYOFFSET(fx, half ? fy + 8 : fy);
}

int sceGsSetDefDrawEnv2(sceGsDrawEnv2 *env, short psm, short width, short height, short test, short zpsm) {
    unsigned long *p = (unsigned long *)env;
    p[1] = SCE_GS_FRAME_2;
    p[0] = SCE_GS_SET_FRAME(0, (width >> 6) & 63, psm & 15, 0);
    p[3] = SCE_GS_ZBUF_2;
    if (!test) p[2] = SCE_GS_SET_ZBUF(sceGszbufaddr(psm, width, height), zpsm & 15, 1);
    else p[2] = SCE_GS_SET_ZBUF(sceGszbufaddr(psm, width, height), zpsm & 15, 0);
    p[5] = SCE_GS_XYOFFSET_2;
    p[4] = SCE_GS_SET_XYOFFSET((2048UL - (width >> 1)) << 4, (2048UL - (height >> 1)) << 4);
    p[7] = SCE_GS_SCISSOR_2;
    p[6] = SCE_GS_SET_SCISSOR(0, width - 1, 0, height - 1);
    p[9] = 0x1A; /* PRMODECONT */
    p[8] |= 1;
    p[11] = 0x46; /* COLCLAMP */
    p[10] |= 1;
    p[13] = 0x45; /* DTHE */
    if (psm & 2) p[12] |= 1;
    else p[12] &= ~1UL;
    p[15] = SCE_GS_TEST_2;
    if (test) p[14] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, test & 3);
    else p[14] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1);
    ee_sync();
    return 8;
}

int sceGsSetDefClear2(sceGsClear *env, short test, short x, short y, short w, short h,
                      u8 r, u8 g, u8 b, u8 a, u32 z) {
    unsigned long *p = (unsigned long *)env;
    p[1] = SCE_GS_TEST_2;
    p[0] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    p[3] = SCE_GS_PRIM;
    p[2] = SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 1, 0);
    p[5] = SCE_GS_RGBAQ;
    p[4] = SCE_GS_SET_RGBAQ(r, g, b, a, 0x3F800000);
    p[7] = SCE_GS_XYZ2;
    p[6] = SCE_GS_SET_XYZ(x << 4, y << 4, z);
    p[9] = SCE_GS_XYZ2;
    p[8] = SCE_GS_SET_XYZ((x + w) << 4, (y + h) << 4, z);
    p[11] = SCE_GS_TEST_2;
    if (test) p[10] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, test & 3);
    else p[10] = SCE_GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, SCE_GS_ZALWAYS);
    ee_sync();
    return 6;
}

int sceGsSetDefTexEnv2(sceGsTexEnv2 *env, short flush, short tbp, short tbw, short psm, short tw, short th,
                     short tfx, short cbp, short cpsm, short cld, short filter) {
    unsigned long *p = env->opaque;

    if (flush) p[1] = SCE_GS_TEXFLUSH;
    else p[1] = 0x7F;
    p[0] = 0;
    p[5] = SCE_GS_TEX0_2;
    p[4] = SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, 1, tfx, cbp, cpsm, 0, 0, cld);
    p[3] = SCE_GS_TEX1_2;
    p[2] = SCE_GS_SET_TEX1(0, 0, filter & 1, filter, 0, 0, 0);
    p[7] = SCE_GS_CLAMP_2;
    p[6] = SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0);
    ee_sync();
    return 4;
}

void sceGsSetHalfOffset2(sceGsDrawEnv2 *env, short cx, short cy, short half) {
    unsigned long scissor = env->scissor2;
    int y = (scissor >> 48) & 0x7FF;
    int x = (scissor >> 16) & 0x7FF;
    unsigned long fy = (cy - ((unsigned long)(y + 1) >> 1)) << 4;
    unsigned long fx = (cx - ((unsigned long)(x + 1) >> 1)) << 4;
    env->xyoffset2 = SCE_GS_SET_XYOFFSET(fx, half ? fy + 8 : fy);
}

/* The two tags at +0x50 and +0x1C0 cover sixteen register writes
 * and, when clearing, the six writes of the matching sprite. */
typedef struct {
    DisplayEnv display[2];
    sceGifTag tag0;
    sceGsDrawEnv1 draw01;
    sceGsDrawEnv2 draw02;
    sceGsClear clear0;
    sceGifTag tag1;
    sceGsDrawEnv1 draw11;
    sceGsDrawEnv2 draw12;
    sceGsClear clear1;
} GsBuffers;

void sceGsSetDefDBuffDc(sceGsDBuffDc *env, short psm, short width, short height, short test, short zpsm, short clear) {
    GsBuffers *db = (GsBuffers *)env;
    GsParams *p = sceGsGetGParam();
    int addr;

    sceGsSetDefDispEnv(&db->display[0], psm, width, height, 0, 0);
    sceGsSetDefDispEnv(&db->display[1], psm, width, height, 0, 0);
    sceGsSetDefDrawEnv(&db->draw01, psm, width, height, test, zpsm);
    sceGsSetDefDrawEnv2(&db->draw02, psm, width, height, test, zpsm);
    sceGsSetDefDrawEnv(&db->draw11, psm, width, height, test, zpsm);
    sceGsSetDefDrawEnv2(&db->draw12, psm, width, height, test, zpsm);
    if (clear) {
        sceGsSetDefClear(&db->clear0, test, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 0, 0);
        sceGsSetDefClear(&db->clear1, test, 2048 - (width >> 1), 2048 - (height >> 1), width, height, 0, 0, 0, 0, 0);
    }
    SCE_GIF_CLEAR_TAG(&db->tag0);
    SCE_GIF_CLEAR_TAG(&db->tag1);
    db->tag0.NLOOP = clear ? 22 : 16;
    db->tag0.EOP = 1;
    db->tag0.NREG = 1;
    db->tag0.REGS0 = SCE_GIF_PACKED_AD;
    db->tag1.NLOOP = clear ? 22 : 16;
    db->tag1.EOP = 1;
    db->tag1.NREG = 1;
    db->tag1.REGS0 = SCE_GIF_PACKED_AD;

    addr = sceGszbufaddr(psm, width, height);
    if ((p->interlace == 1 && p->frame == 1) || !p->interlace) {
        short base = addr >> 1;
        ((tGS_DISPFB1 *)&db->display[1].dispfb)->FBP = base;
        db->draw01.frame1.FBP = addr >> 1;
        db->draw02.frame2.FBP = addr >> 1;
    }
}

void sceGsPutDispEnv(DisplayEnv *env) {
    GsParams *p = sceGsGetGParam();
    if (p->revision == 1) {
        *GS_PMODE = env->pmode;
        *GS_DISPFB1 = env->dispfb;
        *GS_DISPLAY1 = env->display;
        *(volatile unsigned long *)0x120000C0 = env->bgcolor;
    } else {
        *GS_PMODE = env->pmode;
        *(volatile unsigned long *)0x12000020 = env->smode2;
        *GS_DISPFB2 = env->dispfb;
        *GS_DISPLAY2 = env->display;
        *GS_BGCOLOR = env->bgcolor;
    }
}

int sceGsPutDrawEnv(void *env) {
    u32 wait = 0;
    while (*D2_CHCR & 0x100) {
        if (wait++ > 0x1000000) {
            printf("sceGsPutDrawEnv: DMA Ch.2 does not terminate\r\n");
            return -1;
        }
    }
    *D2_QWC = ((sceGifTag *)env)->NLOOP + 1;
    if (((u32)env & 0x70000000) == 0x70000000) {
        *D2_MADR = ((u32)env & 0x0FFFFFFF) | 0x80000000;
    } else {
        *D2_MADR = (u32)env & 0x0FFFFFFF;
    }
    *D2_CHCR = 0x101;
    return 0;
}

void sceGsSwapDBuffDc(sceGsDBuffDc *env, int id) {
    do {
        GsBuffers *db = (GsBuffers *)env;
        int index = id & 1;
        sceGsPutDispEnv(&db->display[index]);
        if (index) {
            sceGsPutDrawEnv(&db->tag1);
            break;
        }
        sceGsPutDrawEnv(&db->tag0);
    } while (0);
}
