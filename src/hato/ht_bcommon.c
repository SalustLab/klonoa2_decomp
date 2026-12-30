#include "ht_bcommon.h"
#include "ht_gblpara.h"
#include "nakano/calc3d.h"
#include "nakano/camera.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"
#include <sifdev.h>

// Only the two balloon fields read here are named. See ht_zako.c.
typedef struct {
    u8 pad00[0xA0];
    s32 model;
    s32 h_opt;
} htZBalData;

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_clear;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void htRetryBossSet(void);
extern void htSetFireTexture(HT_GBL_BOSS *boss);
extern void htSetJora(void);
extern void htSetZTat(void);
extern void func_001602C8(void);
extern void htSetBoostRing1702(void);
extern void htSetBoss00(void);
extern void htSetBoss02(void);
extern void htSetBoss03(void);
extern void htSetBoss04(void);
extern void htSetBoss06(void);
extern void htSetBoss07(void);
extern void htSetArea2702(void);
extern void htSetBoss08(void);
extern s32 OkSendTex(char *name, char *buff);
extern u64 OkGetTex0(s32 index);
extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *work);
extern void OkInitBalloonHitDead2(OBJWORK *objw, ZAKO_COMMON *work, OBJWORK *bln);
extern s32 htZakoBalloonDead(OBJWORK *objw);
extern void htBMyuDelete(OBJWORK *objw);
extern void htDeleteItem(OBJWORK *objw);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern void _abSetSmokeC2(sceVu0FVECTOR pos, sceVu0FVECTOR spd, f32 scale, s32 num,
                          sceVu0IVECTOR col, s32 life, s32 mode);
extern OBJWORK *func_002C87E8(sceVu0FVECTOR pos, sceVu0FVECTOR spd, f32 scale, sceVu0IVECTOR col, s32 life, s32 mode);
extern void OkSetZRest(OBJWORK *objw);
extern void OkSetZBorn(OBJWORK *objw);

void htInitRand(s32 seed) {
    if (seed != 0)
        ht_g_rand = seed;
    else
        ht_g_rand = 1;
}

s32 htGetRand() {
    s32 tmp;

    ht_g_rand &= 0x7FFF;
    tmp = ht_g_rand & 1;
    ht_g_rand >>= 1;
    ht_g_rand |= tmp << 14;
    ht_g_rand ^= tmp << 7;
    return ht_g_rand - 1;
}

void HtDeb2PTblInit(void) {
}

void HtDeb2PTbl(void) {
}

void htViewHtObject(void) {
    s32 num = 0;

    while (OkGetOBJWORKS(7, num, &num) != NULL) {
    }
}

void htWhichStageSet(s32 gvsn) {
    s32 flag;
    s32 i;
    s32 *mem;

    ht_g_boss = NULL;
    switch (gvsn >> 8) {
        case 4:
        case 6:
        case 8:
        case 17:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
            flag = 0;
            break;
        default:
            flag = 1;
            break;
    }
    if (flag == 0) {
        ht_g_boss = getBuff(1, 0x800, NULL, NULL);
        mem = (s32 *)ht_g_boss;
        for (i = 0; i < 0x800 / sizeof(s32); i++)
            mem[i] = 0;
        htRetryBossSet();
        htSetFireTexture(ht_g_boss);
    }
}

void htWhichBossSet(s32 vsn) {
    if (ht_g_boss == NULL)
        return;
    if (vsn != 0x1500 && vsn != 0x1B00 && ht_g_boss->f_clear == 1)
        return;
    switch (vsn) {
        case 0x401:
            htSetJora();
            break;
        case 0x40A:
            htSetZTat();
            break;
        case 0x605:
            func_001602C8();
            break;
        case 0x1102:
            htSetBoostRing1702();
            break;
        case 0x1500:
            htSetBoss00();
            break;
        case 0x1600:
            htSetBoss02();
            break;
        case 0x1700:
            htSetBoss03();
            break;
        case 0x1800:
            htSetBoss04();
            break;
        case 0x1A00:
            htSetBoss06();
            break;
        case 0x1B00:
            htSetBoss07();
            break;
        case 0x1B01:
            htSetArea2702();
            break;
        case 0x1B02:
            htSetBoss08();
            break;
    }
}

s32 *htReadFile(char *fnam, s32 *buf) {
    s32 fd;
    s32 size;
    s32 *p;
    s32 ret;
    s32 tmp;

    fd = sceOpen(fnam, SCE_RDONLY);
    if (fd < 0)
        return (s32 *)-1;
    size = sceLseek(fd, 0, SCE_SEEK_END);
    sceLseek(fd, 0, SCE_SEEK_SET);
    if (buf == NULL) {
        tmp = (s32)getBuff(1, size, NULL, &ret);
        if (tmp == -1) {
            sceClose(fd);
            return (s32 *)-2;
        }
        p = (s32 *)tmp;
    } else {
        p = buf;
    }
    tmp = sceRead(fd, p, size);
    if (tmp < 0) {
        sceClose(fd);
        if (buf == NULL)
            free(p);
        return (s32 *)-3;
    }
    sceClose(fd);
    return p;
}

s32 htLoadTexture(char *fnam) {
    s32 tex_index;
    s32 size;
    s32 fd;
    s32 ret;
    char *p;

    fd = sceOpen(fnam, SCE_RDONLY);
    if (fd < 0)
        return -1;
    size = sceLseek(fd, 0, SCE_SEEK_END);
    sceLseek(fd, 0, SCE_SEEK_SET);
    sceClose(fd);
    p = getBuff(1, size, NULL, &ret);
    if ((s32)p == -1)
        return -1;
    tex_index = OkSendTex(fnam, p);
    freeBuff(1, size, p);
    return tex_index;
}

OBJWORK *htGetObjworkMem(s32 size) {
    OBJWORK *objw;
    s32 i;
    s32 *p_mem;

    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw == NULL)
        return NULL;
    InitObjWork(objw);
    if (size != 0) {
        p_mem = getmem(size);
        if (p_mem == NULL)
            return NULL;
        objw->work = p_mem;
        for (i = 0; i < size / sizeof(s32); i++)
            p_mem[i] = 0;
    }
    return objw;
}

s32 *htGetWorkMem(s32 size) {
    s32 i;
    s32 *p_mem = NULL;

    if (size != 0) {
        p_mem = getmem(size);
        if (p_mem != NULL) {
            for (i = 0; i < size / sizeof(s32); i++)
                p_mem[i] = 0;
        }
    }
    return p_mem;
}

void htDeleteObjwork(OBJWORK *objw) {
    if (objw->work != NULL)
        freemem(objw->work);
    InitObjWork(objw);
}

// The retail build returns immediately from these draw entry points.
void htDrawTri(OBJWORK *objw) {
}

void htDrawTriangle(sceVu0FVECTOR org_pos, sceVu0FVECTOR pos0, sceVu0FVECTOR pos1, sceVu0FVECTOR pos2, sceVu0FVECTOR rot) {
}

void htDrawEff3DSpriteTex2(sceVu0FVECTOR pos, s32 size, s32 tex, s32 rr, s32 gg, s32 bb, s32 aa,
                           s32 u0, s32 v0, s32 u1, s32 v1, f32 s0, f32 t0, f32 s1, f32 t1) {
}

typedef struct {
    qword_uni *buf;
    qword_uni *top;
    qword_uni *prim;
    u32 size;
    u32 loop;
    u32 nreg;
    u64 reg;
} htGifPacket;

#define HT_WRITE_REG(pp, data, addr) { \
    (pp)->buf[(pp)->size].u_u64[0] = (data); \
    (pp)->buf[(pp)->size].u_u64[1] = (addr); \
    (pp)->size++; \
}

#define HT_ADD_REG(pp, data, addr) { \
    HT_WRITE_REG(pp, data, addr); \
    loop++; \
}

#define HT_ADD_AD(pp, data, addr) { \
    HT_WRITE_REG(pp, data, addr); \
    reg = (reg << 4) | 0xE; \
    loop++; \
}

void htDrawNowScr2Eff(void) {
    htGifPacket pack;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;
    s32 frame;

    pack.size = 0;
    pack.buf = SPR_MEM;
    frame = (GameGbl.fr & 1) ? 0x8C0 : 0;
    loop = 0;
    reg = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_BITBLTBUF(frame, 10, 0, 0x1680, 10, 0), SCE_GS_BITBLTBUF);
    HT_ADD_AD(&pack, SCE_GS_SET_TRXPOS(0, 0, 0, 0, 0), SCE_GS_TRXPOS);
    HT_ADD_AD(&pack, SCE_GS_SET_TRXREG(640, 224), SCE_GS_TRXREG);
    HT_ADD_AD(&pack, SCE_GS_SET_TRXDIR(2), SCE_GS_TRXDIR);

    nreg = 4;
    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawEff3DSpriteTex3(sceVu0FVECTOR pos, s32 size, s32 tex, s32 rr, s32 gg, s32 bb, s32 aa) {
}

void htDrawEff3DSpriteTex(sceVu0FVECTOR pos, s32 size, s32 tex, s32 rr, s32 gg, s32 bb, s32 aa) {
}

void htTexEnvSet(s32 tex, s32 prim) {
    htGifPacket pack;
    qword_uni *tag;
    s32 nreg, loop;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_REG(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_REG(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_REG(&pack, OkGetTex0(tex), SCE_GS_TEX0_2);
    HT_ADD_REG(&pack, SCE_GS_SET_ALPHA_2(0, 2, 0, 1, 128), SCE_GS_ALPHA_2);
    HT_ADD_REG(&pack, SCE_GS_SET_TEST_2(1, 0, 0, 3, 0, 0, 1, 3), SCE_GS_TEST_2);
    HT_ADD_REG(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);

    nreg = 6;
    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 1, prim & 0x7FF, 0, nreg);
    tag->u_u64[1] = 0xEEEEEE;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSet2(s32 tex, s32 prim) {
    htGifPacket pack;
    qword_uni *tag;
    s32 nreg, loop;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_REG(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_REG(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_REG(&pack, OkGetTex0(tex), SCE_GS_TEX0_2);

    nreg = 3;
    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, prim & 0x7FF, 0, nreg);
    tag->u_u64[1] = 0xEEE;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSet3(s32 tex, s32 flg) {
    htGifPacket pack;
    qword_uni *top;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, (OkGetTex0(tex) & ~(7UL << 34)) | (1UL << 34), SCE_GS_TEX0_2);
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(0, 0, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    if (flg) {
        HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(0, 2, 0, 1, 128), SCE_GS_ALPHA_2);
        HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 0, 0, 3, 0, 0, 1, 3), SCE_GS_TEST_2);
        HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);
    }

    nreg = loop;
    top->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSet4(s32 tex, s32 flg) {
    htGifPacket pack;
    htGifPacket *pp = &pack;
    qword_uni *top;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    if (flg) {
        HT_ADD_AD(pp, SCE_GS_SET_ALPHA_2(0, 2, 0, 1, 128), SCE_GS_ALPHA_2);
        HT_ADD_AD(pp, SCE_GS_SET_TEST_2(1, 0, 0, 3, 0, 0, 1, 3), SCE_GS_TEST_2);
        HT_ADD_AD(pp, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);
    } else {
        HT_ADD_AD(pp, SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 1, 3), SCE_GS_TEST_2);
        HT_ADD_AD(pp, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 0), SCE_GS_ZBUF_2);
    }

    nreg = loop;
    top->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSet5(u64 tex0, s32 px, s32 py, s32 ww, s32 hh) {
    htGifPacket pack;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, tex0, SCE_GS_TEX0_2);
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(1, 1, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(0, 2, 0, 1, 128), SCE_GS_ALPHA_2);
    HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 6, 1, 0, 0, 0, 1, 1), SCE_GS_TEST_2);
    HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);

    nreg = loop;
    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(1, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void func_00123AE0(u64 tex0, s32 px, s32 py, s32 ww, s32 hh) {
    htGifPacket pack;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, tex0, SCE_GS_TEX0_2);
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(1, 1, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(0, 1, 0, 1, 128), SCE_GS_ALPHA_2);
    HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 6, 1, 0, 0, 0, 1, 1), SCE_GS_TEST_2);
    HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);

    nreg = 7;
    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSet0(s32 tex, s32 flg, s32 alpha) {
    htGifPacket pack;
    qword_uni *top;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, (OkGetTex0(tex) & ~(7UL << 34)) | (1UL << 34), SCE_GS_TEX0_2);
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(1, 1, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    if (flg) {
        HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(alpha, 0, 0, 0, 128), SCE_GS_ALPHA_2);
        HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 6, 20, 0, 0, 0, 1, 3), SCE_GS_TEST_2);
        HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 0), SCE_GS_ZBUF_2);
    }

    nreg = loop;
    top->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void func_00124008(s32 tex, s32 flg, s32 alpha) {
    htGifPacket pack;
    qword_uni *top;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;
    s32 umin, vmin;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, (OkGetTex0(tex) & ~(7UL << 34)) | (1UL << 34), SCE_GS_TEX0_2);
    umin = texinfo[tex].px;
    vmin = texinfo[tex].py;
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(2, 2, umin, umin + texdeb[tex].pw - 1, vmin, vmin + texdeb[tex].ph - 1), SCE_GS_CLAMP_2);
    if (flg) {
        HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(alpha, 0, 0, 0, 128), SCE_GS_ALPHA_2);
        HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 6, 20, 0, 0, 0, 1, 3), SCE_GS_TEST_2);
        HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);
    }

    nreg = loop;
    top->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htTexEnvSetScr(s32 flg, s32 tbp0) {
    htGifPacket pack;
    qword_uni *top;
    qword_uni *tag;
    s32 nreg, loop;
    u64 reg;

    pack.size = 0;
    pack.buf = SPR_MEM;
    loop = 0;
    reg = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    pack.buf[pack.size].u_u128 = 0;
    tag = &pack.buf[pack.size];
    pack.size++;

    HT_ADD_AD(&pack, SCE_GS_SET_TEXA(0xFF, 1, 0), SCE_GS_TEXA);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0), SCE_GS_TEX1_2);
    HT_ADD_AD(&pack, SCE_GS_SET_TEX0_2(tbp0, 10, 0, 10, 9, 0, 0, 0, 0, 0, 0, 0), SCE_GS_TEX0_2);
    HT_ADD_AD(&pack, SCE_GS_SET_CLAMP_2(0, 0, 0, 0, 0, 0), SCE_GS_CLAMP_2);
    if (flg) {
        HT_ADD_AD(&pack, SCE_GS_SET_ALPHA_2(0, 2, 0, 1, 128), SCE_GS_ALPHA_2);
        HT_ADD_AD(&pack, SCE_GS_SET_TEST_2(1, 0, 0, 3, 0, 0, 1, 1), SCE_GS_TEST_2);
        HT_ADD_AD(&pack, SCE_GS_SET_ZBUF_2(0x8C, 0x3A, 1), SCE_GS_ZBUF_2);
    }

    nreg = loop;
    top->u_u32[0] = DMAend | (loop + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 0, 0, 0, nreg);
    tag->u_u64[1] = reg;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

#undef HT_WRITE_REG
#undef HT_ADD_REG
#undef HT_ADD_AD

#define HT_ADD4(pp, a, b, c, d) { \
    (pp)->buf[(pp)->size].u_u32[0] = (a); \
    (pp)->buf[(pp)->size].u_u32[1] = (b); \
    (pp)->buf[(pp)->size].u_u32[2] = (c); \
    (pp)->buf[(pp)->size].u_u32[3] = (d); \
    (pp)->size++; \
}

#define HT_ADD_HALF(value) { \
    dat->u_u64[flag] = (value); \
    flag = (flag + 1) & 1; \
    if (!flag) { \
        pp->size++; \
        dat = &pp->buf[pp->size]; \
    } \
}

void htDrawHatData(sceVu0FVECTOR pos, sceVu0FVECTOR rot, s32 tex, s32 *hatdat, s32 prim) {
    htGifPacket pack;
    htGifPacket *pp = &pack;
    qword_uni *top, *tag, *dat;
    sceVu0FVECTOR vf0;
    sceVu0IVECTOR vi0;
    sceVu0FMATRIX lmat;
    s32 size, loop, nreg, num, flag;
    s32 rr, gg, bb, aa;
    f32 ss, tt, qq;

    if (nkVu0ClipScreen(pos))
        return;
    htTexEnvSet(tex, prim | 0x250);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, pos);
    sceVu0MulMatrix(lmat, GameGbl.wsm, lmat);

    pp->size = 0;
    pp->buf = SPR_MEM;
    loop = 0;
    top = &pp->buf[pp->size];
    pp->buf[pp->size].u_u128 = 0;
    pp->size++;
    pp->buf[pp->size].u_u128 = 0;
    tag = &pp->buf[pp->size];
    pp->size++;
    flag = 0;
    dat = &pp->buf[pp->size];
    num = *hatdat++;
    while (num > 0) {
        ss = *(f32 *)hatdat++;
        tt = *(f32 *)hatdat++;
        rr = *hatdat & 0xFF;
        gg = (*hatdat >> 8) & 0xFF;
        bb = (*hatdat >> 16) & 0xFF;
        aa = (*hatdat >> 24) & 0xFF;
        hatdat++;
        vf0[0] = *(f32 *)hatdat++;
        vf0[1] = *(f32 *)hatdat++;
        vf0[2] = *(f32 *)hatdat++;
        vf0[3] = *(f32 *)hatdat++;
        sceVu0RotTransPers(vi0, lmat, vf0, 1);
        qq = 16.0f / vi0[3];
        ss *= qq;
        tt *= qq;
        HT_ADD_HALF(*(u32 *)&ss | ((u64)*(u32 *)&tt << 32));
        HT_ADD_HALF(SCE_GS_SET_RGBAQ(rr, gg, bb, aa, *(u32 *)&qq));
        HT_ADD_HALF(SCE_GS_SET_XYZ(vi0[0], vi0[1], vi0[2]));
        loop++;
        num--;
    }
    nreg = 3;
    size = loop * nreg;
    top->u_u32[0] = DMAend | (size - size / 2 + 1);
    tag->u_u64[0] = SCE_GIF_SET_TAG(loop, 1, 0, 0, 1, nreg);
    tag->u_u64[1] = 0x512;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

#undef HT_ADD_HALF

void htDrawSpriteTex(s32 sx, s32 sy, s32 ww, s32 hh, s32 tex) {
    htGifPacket pack;
    qword_uni *prim;
    sceVu0IVECTOR vi0;
    s32 rr, gg, aa;
    f32 ss, tt, qq;

    htTexEnvSet3(tex, 0);
    rr = 255;
    gg = 160;
    aa = 64;
    pack.buf = SPR_MEM;
    pack.size = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    prim = &pack.buf[pack.size];
    pack.size++;

    vi0[0] = (sx << 4) + 0x6C00;
    vi0[1] = (sy << 4) + 0x7900;
    vi0[2] = -1;
    ss = 0.0f;
    tt = 0.0f;
    qq = 1.0f;
    HT_ADD4(&pack, *(u32 *)&ss, *(u32 *)&tt, *(u32 *)&qq, 0);
    HT_ADD4(&pack, rr, gg, gg, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    vi0[0] = ((sx + ww) << 4) + 0x6C00;
    vi0[1] = ((sy + hh) << 4) + 0x7900;
    ss = 1.0f;
    tt = 1.0f;
    qq = 1.0f;
    HT_ADD4(&pack, *(u32 *)&ss, *(u32 *)&tt, *(u32 *)&qq, 0);
    HT_ADD4(&pack, rr, gg, gg, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (pack.size - 1);
    prim->u_u64[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(6, 1, 1, 0, 0, 0, 0, 1, 0), 0, 3);
    prim->u_u64[1] = 0x512;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}


void htDrawSpriteTex2(s32 sx, s32 sy, s32 ww, s32 hh, u64 tex0, s32 px, s32 py) {
    htGifPacket pack;
    qword_uni *prim;
    sceVu0IVECTOR vi0;
    s32 rr, aa;
    s32 uu, vv;

    htTexEnvSet5(tex0, px, py, ww, hh);
    rr = 128;
    aa = 128;
    pack.buf = SPR_MEM;
    pack.size = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    prim = &pack.buf[pack.size];
    pack.size++;

    vi0[0] = (sx << 4) + 0x6C00;
    vi0[1] = (sy << 4) + 0x7900;
    vi0[2] = -1;
    uu = (px + 1) << 4;
    vv = (py + 1) << 4;
    HT_ADD4(&pack, uu, vv, 0, 0);
    HT_ADD4(&pack, rr, rr, rr, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    vi0[0] = ((sx + ww) << 4) + 0x6C00;
    vi0[1] = ((sy + hh / 2) << 4) + 0x7900;
    px -= 2;
    uu = (ww + px) << 4;
    py -= 2;
    vv = (hh + py) << 4;
    HT_ADD4(&pack, uu, vv, 0, 0);
    HT_ADD4(&pack, rr, rr, rr, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (pack.size - 1);
    prim->u_u64[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(6, 1, 1, 0, 1, 0, 1, 1, 0), 0, 3);
    prim->u_u64[1] = 0x513;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}


void htDrawSpriteTex3(s32 sx, s32 sy, s32 ww, s32 hh, u64 tex0, s32 px, s32 py) {
    htGifPacket pack;
    qword_uni *prim;
    sceVu0IVECTOR vi0;
    s32 rr, aa;
    s32 uu, vv;

    func_00123AE0(tex0, px, py, ww, hh);
    rr = 128;
    aa = 128;
    pack.buf = SPR_MEM;
    pack.size = 0;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    prim = &pack.buf[pack.size];
    pack.size++;

    vi0[0] = (sx << 4) + 0x6C00;
    vi0[1] = (sy << 4) + 0x7900;
    vi0[2] = -1;
    uu = (px + 1) << 4;
    vv = (py + 1) << 4;
    HT_ADD4(&pack, uu, vv, 0, 0);
    HT_ADD4(&pack, rr, rr, rr, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    vi0[0] = ((sx + ww) << 4) + 0x6C00;
    vi0[1] = ((sy + hh / 2) << 4) + 0x7900;
    px -= 2;
    uu = (ww + px) << 4;
    py -= 2;
    vv = (hh + py) << 4;
    HT_ADD4(&pack, uu, vv, 0, 0);
    HT_ADD4(&pack, rr, rr, rr, aa);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);

    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (pack.size - 1);
    prim->u_u64[0] = SCE_GIF_SET_TAG(2, 1, 1, SCE_GS_SET_PRIM(6, 1, 1, 0, 1, 0, 1, 1, 0), 0, 3);
    prim->u_u64[1] = 0x513;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htGetTWTH(s32 tex, s32 *tw, s32 *th) {
    s32 i, ttw, tth;
    u64 tex0 = OkGetTex0(tex);

    ttw = (tex0 >> 26) & 0xF;
    tth = (tex0 >> 30) & 0xF;
    *tw = 1;
    for (i = 0; i < ttw; i++)
        *tw *= 2;
    *th = 1;
    for (i = 0; i < tth; i++)
        *th *= 2;
}

void htDrawSpriteTexTest(s32 sx, s32 sy, s32 ww, s32 hh, s32 tex, s32 flg, s32 alpha) {
    htGifPacket pack;
    htGifPacket *pp = &pack;
    qword_uni *top, *prim;
    sceVu0IVECTOR vi0;
    s32 rr, gg, bb, aa;
    s32 tw, th;
    f32 qq;
    f32 ss, tt;
    s32 loop;

    htGetTWTH(tex, &tw, &th);
    htTexEnvSet0(tex, flg, alpha);
    rr = 255;
    gg = 160;
    bb = 160;
    aa = 64;
    pack.buf = SPR_MEM;
    pack.size = 0;
    top = &pack.buf[pack.size];
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    prim = &pack.buf[pack.size];
    loop = 0;
    pack.size++;

    vi0[0] = (sx << 4) + 0x6C00;
    vi0[1] = (sy << 4) + 0x7900;
    vi0[2] = -1;
    qq = 1.0f;
    ss = (f32)texinfo[tex].px / tw * qq;
    tt = (f32)texinfo[tex].py / th * qq;
    HT_ADD4(pp, *(u32 *)&ss, *(u32 *)&tt, *(u32 *)&qq, 0);
    HT_ADD4(pp, rr, gg, bb, aa);
    HT_ADD4(pp, vi0[0], vi0[1], vi0[2], 0);
    loop++;

    vi0[0] = ((sx + ww) << 4) + 0x6C00;
    vi0[1] = ((sy + hh) << 4) + 0x7900;
    qq = 1.0f;
    ss = ((f32)texinfo[tex].px + texdeb[tex].pw) / tw * qq;
    tt = ((f32)texinfo[tex].py + texdeb[tex].ph) / th * qq;
    HT_ADD4(pp, *(u32 *)&ss, *(u32 *)&tt, *(u32 *)&qq, 0);
    HT_ADD4(pp, rr, gg, bb, aa);
    HT_ADD4(pp, vi0[0], vi0[1], vi0[2], 0);
    loop++;

    top->u_u32[0] = DMAend | (pp->size - 1);
    prim->u_u64[0] = SCE_GIF_SET_TAG(loop, 1, 1, SCE_GS_SET_PRIM(6, 1, 1, 0, flg, 0, 0, 1, 0), 0, 3);
    prim->u_u64[1] = 0x512;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

void htDrawLine(OBJWORK *objw, sceVu0FVECTOR vf0, sceVu0FVECTOR vf1, sceVu0FVECTOR rot) {
    htGifPacket pack;
    qword_uni *prim;
    sceVu0IVECTOR vi0;
    sceVu0FMATRIX lmat;
    s32 loop, nreg;
    s32 rr = 255;

    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixX(lmat, lmat, rot[0]);
    sceVu0RotMatrixY(lmat, lmat, rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, rot[2]);
    sceVu0TransMatrix(lmat, lmat, objw->posi);
    sceVu0MulMatrix(lmat, GameGbl.wsm, lmat);

    pack.size = 0;
    pack.buf = SPR_MEM;
    pack.buf[pack.size].u_u128 = 0;
    pack.size++;
    prim = &pack.buf[pack.size];
    pack.size++;
    loop = 0;

    sceVu0RotTransPers(vi0, lmat, vf0, 1);
    HT_ADD4(&pack, rr, 0, 0, 0);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);
    loop += 2;
    sceVu0RotTransPers(vi0, lmat, vf1, 1);
    HT_ADD4(&pack, rr, 0, 0, 0);
    HT_ADD4(&pack, vi0[0], vi0[1], vi0[2], 0);
    loop += 2;

    ((qword_uni *)SPR_MEM)->u_u32[0] = DMAend | (loop + 1);
    nreg = 2;
    prim->u_u64[0] = SCE_GIF_SET_TAG(loop / nreg, 1, 1, SCE_GS_SET_PRIM(1, 1, 0, 0, 0, 0, 0, 1, 0), 0, nreg);
    prim->u_u64[1] = 0x51;
    FlushCache(0);
    DmaChGIF->chcr.TTE = 1;
    sceDmaSend(DmaChGIF, SPR_SEND);
    sceDmaSync(DmaChGIF, 0, 0);
}

#undef HT_ADD4

s32 htSearchKlonoa(OBJWORK *objw, s32 spd, s32 rt_max) {
    s32 michi = GetMichinori(&objw->rtw);
    s32 len = GetMichinori(&GameGbl.klonoa->rtw) - michi;

    if (len < 0)
        len += rt_max;
    if (len < rt_max / 2)
        return spd;
    return -spd;
}

s32 htSearchKlonoa2(OBJWORK *objw, s32 spd) {
    s32 michi = GetMichinori(&objw->rtw);

    if (GetMichinori(&GameGbl.klonoa->rtw) - michi < 0)
        return -spd;
    return spd;
}

void htHuttobiKlonoa(OBJWORK *objw, OBJWORK *klonoa, s32 rt_len) {
    s32 michi = GetMichinori(&objw->rtw);
    s32 len;

    klonoa = GameGbl.klonoa;
    len = michi - GetMichinori(&klonoa->rtw);
    if (len < 0)
        len += rt_len;
    if (len > rt_len / 2)
        klonoa->hitram |= 2;
    else
        klonoa->hitram |= 1;
}

void func_00125F08(sceVu0FVECTOR pos) {
    sceVu0FVECTOR michi, vec;
    OBJWORK *klonoa = GameGbl.klonoa;

    GetMichiVec(&klonoa->rtw, michi);
    sceVu0SubVector(vec, klonoa->posi, pos);
    sceVu0Normalize(vec, vec);
    if (sceVu0InnerProduct(vec, michi) < 0.0f)
        klonoa->hitram |= 1;
    else
        klonoa->hitram |= 2;
}

void htHajikareKlonoa(OBJWORK *objw, OBJWORK *klonoa, s32 rt_len) {
    s32 michi = GetMichinori(&objw->rtw);
    s32 len;

    klonoa = GameGbl.klonoa;
    len = michi - GetMichinori(&klonoa->rtw);
    if (len < 0)
        len += rt_len;
    if (len > rt_len / 2)
        klonoa->hitram |= 8;
    else
        klonoa->hitram |= 4;
}

f32 htVec2RotY(sceVu0FVECTOR vec) {
    sceVu0FVECTOR v;

    sceVu0Normalize(v, vec);
    return atan2f(-v[0], -v[2]);
}

f32 htVec2RotX(sceVu0FVECTOR vec) {
    sceVu0FVECTOR v;

    sceVu0Normalize(v, vec);
    return atan2f(-v[2], -v[1]);
}

f32 htVec2RotZ(sceVu0FVECTOR vec) {
    sceVu0FVECTOR v;

    sceVu0Normalize(v, vec);
    return atan2f(-v[1], -v[0]);
}

f32 htRotY2TargetSetMuki(OBJWORK *me, sceVu0FVECTOR target) {
    sceVu0FVECTOR vec;

    vec[0] = target[0] - me->posi[0];
    vec[1] = 0.0f;
    vec[2] = target[2] - me->posi[2];
    sceVu0Normalize(me->muki, vec);
    return atan2f(-me->muki[0], -me->muki[2]);
}

f32 htReviseRot(f32 now, f32 tar, f32 div) {
    f32 dd = tar - now;
    f32 sign;

    if (dd >= 0.0f) {
        sign = 1.0f;
    } else {
        dd = -dd;
        sign = -1.0f;
    }
    if (dd < div)
        return tar;
    if (dd > M_PIf)
        sign = -sign;
    now += sign * div;
    if (now < -M_PIf)
        now += M_TWOPIf;
    else if (now > M_PIf)
        now -= M_TWOPIf;
    return now;
}

f32 htReviseRotE(f32 now, f32 tar, f32 div) {
    f32 dd = tar - now;
    f32 sign;

    if (dd > 0.0f) {
        sign = 1.0f;
    } else {
        dd = -dd;
        sign = -1.0f;
    }
    if (dd < div)
        return tar;
    if (dd > M_PIf)
        sign = -sign;
    now += sign * div;
    if (now < -M_PIf)
        now += M_TWOPIf;
    else if (now > M_PIf)
        now -= M_TWOPIf;
    return now;
}

f32 htReviseRotRev(f32 now, f32 tar, f32 div) {
    f32 dd = tar - now;
    f32 sign;

    if (dd >= 0.0f) {
        sign = 1.0f;
    } else {
        dd = -dd;
        sign = -1.0f;
    }
    if (dd < div)
        return tar;
    if (dd >= M_PIf)
        sign = -sign;
    now += sign * div;
    if (now < -M_PIf)
        now += M_TWOPIf;
    else if (now > M_PIf)
        now -= M_TWOPIf;
    return now;
}

s32 htCalcInterPoint2RouteByY(f32 v0, f32 gg, f32 yy1, f32 yy0) {
    f32 yy = yy1 - yy0;

    if (yy < 0.0f)
        yy = -yy;
    return (s32)((v0 + sqrtf(v0 * v0 + 2.0f * gg * yy)) / gg);
}

s32 htCalcInterPoint2RouteByY2(f32 v0, f32 gg, f32 yy1, f32 yy0) {
    f32 yy = yy1 - yy0;
    f32 inter;

    if (yy < 0.0f)
        yy = -yy;
    inter = (v0 + sqrtf(v0 * v0 + 2.0f * gg * yy)) / gg;
    inter = 2.0f * -v0 / gg - inter;
    return (s32)inter;
}

f32 htCalcHeightInter2SpdY(f32 y_st, f32 y_ed, f32 gg, s32 inter) {
    f32 yy = y_ed - y_st;
    f32 t = inter;

    return yy / t - gg * 0.5f * t;
}

void htCalcRotTarget(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;
    f32 rev = 0.03141592f;

    vec[0] = tar[0] - me_pos[0];
    vec[1] = 0.0f;
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htReviseRot(me_rot[1], htVec2RotY(vec), rev);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = htReviseRot(me_rot[0], rot, rev);
}

void htCalcRotTarget2(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;

    vec[0] = tar[0] - me_pos[0];
    vec[1] = 0.0f;
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htVec2RotY(vec);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = rot;
    me_rot[2] = 0.0f;
}

void htCalcRotTarget3(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;

    vec[0] = tar[0] - me_pos[0];
    vec[1] = 0.0f;
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htVec2RotY(vec);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = rot;
}

void htCalcRotTarget4(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;

    vec[0] = 0.0f;
    vec[1] = tar[1] - me_pos[1];
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[0] = htVec2RotX(vec);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[1] * muki[1] + muki[2] * muki[2]), -muki[0]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[2] = rot;
    me_rot[1] = 0.0f;
}

void func_00126918(sceVu0FVECTOR me_rot, sceVu0FVECTOR tar_vec) {
    sceVu0FVECTOR vec, muki;
    f32 rot;

    vec[0] = tar_vec[0];
    vec[1] = 0.0f;
    vec[2] = tar_vec[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htVec2RotY(vec);

    sceVu0Normalize(muki, tar_vec);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = rot;
    me_rot[2] = 0.0f;
}

// Retail compares six components with -0.0f at 0x003FA7C4. The owning TU is unknown.
extern f32 D_3FA7C4[];

#define HT_CLEAR_NEG_ZERO(v) { \
    f32 val = (v); \
    if (val == D_3FA7C4[0]) \
        (v) = 0.0f; \
}

void func_001269E8(sceVu0FVECTOR me_rot, sceVu0FVECTOR top_vec, sceVu0FVECTOR front_vec) {
    sceVu0FVECTOR tvec, fvec;
    f32 tmp;

    sceVu0Normalize(tvec, top_vec);
    sceVu0Normalize(fvec, front_vec);
    HT_CLEAR_NEG_ZERO(tvec[0]);
    HT_CLEAR_NEG_ZERO(tvec[1]);
    HT_CLEAR_NEG_ZERO(tvec[2]);
    HT_CLEAR_NEG_ZERO(fvec[0]);
    HT_CLEAR_NEG_ZERO(fvec[1]);
    HT_CLEAR_NEG_ZERO(fvec[2]);
    if (tvec[0] == 0.0f) {
        if (tvec[1] < 0.0f)
            me_rot[2] = -M_PI_2f;
        else if (tvec[1] > 0.0f)
            me_rot[2] = M_PI_2f;
        else
            me_rot[2] = 0.0f;
    } else {
        me_rot[2] = atan2f(tvec[0], -tvec[1]);
    }
    me_rot[0] = asinf(tvec[2]);
    tmp = -(fvec[2] / cosf(me_rot[0]));
    if (tmp > 1.0f)
        tmp = 1.0f;
    else if (tmp < -1.0f)
        tmp = -1.0f;
    if (fvec[0] > 0.0f)
        me_rot[1] = -acosf(tmp);
    else
        me_rot[1] = acosf(tmp);
}

#undef HT_CLEAR_NEG_ZERO

void htCalcRotTargetYXZ(sceVu0FVECTOR me_rot, sceVu0FVECTOR top_vec, sceVu0FVECTOR front_vec) {
    sceVu0FVECTOR tvec, fvec;
    f32 tmp;

    sceVu0Normalize(tvec, top_vec);
    sceVu0Normalize(fvec, front_vec);
    me_rot[1] = atan2f(-fvec[0], -fvec[2]);
    me_rot[0] = asinf(fvec[1]);
    tmp = -(tvec[1] / cosf(me_rot[0]));
    if (tmp > 1.0f)
        tmp = 1.0f;
    if (tmp < -1.0f)
        tmp = -1.0f;
    if (tvec[0] < 0.0f)
        me_rot[2] = -acosf(tmp);
    else
        me_rot[2] = acosf(tmp);
}

void func_00126CA8(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;
    f32 rev = 0.03141592f;

    vec[0] = tar[0] - me_pos[0];
    vec[1] = 0.0f;
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htReviseRot(me_rot[1], htVec2RotY(vec), rev);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = htReviseRot(me_rot[0], rot, rev);
}

void htCalcRotTargetBoss00(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot) {
    sceVu0FVECTOR vec, muki;
    f32 rot;

    vec[0] = tar[0] - me_pos[0];
    vec[1] = 0.0f;
    vec[2] = tar[2] - me_pos[2];
    sceVu0Normalize(vec, vec);
    me_rot[1] = htRotateRot(htVec2RotY(vec), 0.0f);

    muki[0] = tar[0] - me_pos[0];
    muki[1] = tar[1] - me_pos[1];
    muki[2] = tar[2] - me_pos[2];
    sceVu0Normalize(muki, muki);
    rot = atan2f(-sqrtf(muki[0] * muki[0] + muki[2] * muki[2]), -muki[1]);
    if (rot < 0.0f)
        rot = -rot;
    me_rot[0] = htRotateRot(rot, 0.0f);
}

void func_00126F18(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot, f32 angle) {
    // The rotated target is at sp+0x10. Retail leaves the first vector unused.
    sceVu0FVECTOR target[2];
    sceVu0FVECTOR delta;
    sceVu0FMATRIX rot;

    sceVu0SubVector(delta, tar, me_pos);
    sceVu0UnitMatrix(rot);
    sceVu0RotMatrixY(rot, rot, -angle);
    sceVu0ApplyMatrix(delta, rot, delta);
    sceVu0AddVector(target[1], me_pos, delta);
    htCalcRotTarget(me_pos, target[1], me_rot);
}

f32 htCalcRotYKlonoaMuki(OBJWORK *objw) {
    sceVu0FVECTOR v0, v1;
    f32 r0, r1;

    sceVu0CopyVector(v0, GameGbl.klonoa->posi);
    v0[1] = 0.0f;
    sceVu0Normalize(v0, v0);
    sceVu0CopyVector(v1, objw->posi);
    v1[1] = 0.0f;
    sceVu0Normalize(v1, v1);
    r0 = htVec2RotY(v0);
    r1 = htVec2RotY(v1);
    return htRotateRot(r0 - r1, 0.0f);
}

f32 htCalcPnt2LineLen(sceVu0FVECTOR pnt, sceVu0FVECTOR vec) {
    sceVu0FVECTOR nvec, tmp;
    f32 len, dd;

    sceVu0Normalize(nvec, vec);
    len = sceVu0InnerProduct(vec, vec);
    len = sqrtf(len);
    sceVu0OuterProduct(tmp, vec, pnt);
    dd = sceVu0InnerProduct(tmp, tmp);
    return sqrtf(dd) / len;
}

s32 htHitCheckPntLine(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR line_vec, f32 line_len, f32 hit_wid) {
    sceVu0FVECTOR vec, nvec, pvec, npvec, n_lvec, lpnt2, tmp;
    f32 inner, len, dd;

    sceVu0Normalize(n_lvec, line_vec);
    lpnt2[0] = line_len * n_lvec[0] + lpnt1[0];
    lpnt2[1] = line_len * n_lvec[1] + lpnt1[1];
    lpnt2[2] = line_len * n_lvec[2] + lpnt1[2];
    vec[0] = lpnt2[0] - lpnt1[0];
    vec[1] = lpnt2[1] - lpnt1[1];
    vec[2] = lpnt2[2] - lpnt1[2];
    pvec[0] = pnt[0] - lpnt1[0];
    pvec[1] = pnt[1] - lpnt1[1];
    pvec[2] = pnt[2] - lpnt1[2];
    sceVu0Normalize(nvec, vec);
    sceVu0Normalize(npvec, pvec);
    inner = sceVu0InnerProduct(nvec, npvec);
    if (inner < 0.0f)
        return 0;
    len = sceVu0InnerProduct(pvec, pvec);
    len = sqrtf(len) * inner;
    if (len > line_len)
        return 0;
    sceVu0OuterProduct(tmp, vec, pvec);
    dd = sceVu0InnerProduct(tmp, tmp);
    dd = sqrtf(dd) / line_len;
    if (dd > hit_wid)
        return 0;
    return 1;
}

s32 func_001272E8(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR lpnt2, f32 hit_wid) {
    sceVu0FVECTOR vec, nvec, pvec, npvec, n_lvec, tmp;
    f32 inner, len, dd, line_len;

    vec[0] = lpnt2[0] - lpnt1[0];
    vec[1] = lpnt2[1] - lpnt1[1];
    vec[2] = lpnt2[2] - lpnt1[2];
    sceVu0Normalize(n_lvec, vec);
    line_len = sceVu0InnerProduct(vec, vec);
    line_len = sqrtf(line_len);
    pvec[0] = pnt[0] - lpnt1[0];
    pvec[1] = pnt[1] - lpnt1[1];
    pvec[2] = pnt[2] - lpnt1[2];
    sceVu0Normalize(nvec, vec);
    sceVu0Normalize(npvec, pvec);
    inner = sceVu0InnerProduct(nvec, npvec);
    if (inner < 0.0f)
        return 0;
    len = sceVu0InnerProduct(pvec, pvec);
    len = sqrtf(len) * inner;
    if (len > line_len)
        return 0;
    sceVu0OuterProduct(tmp, vec, pvec);
    dd = sceVu0InnerProduct(tmp, tmp);
    dd = sqrtf(dd) / line_len;
    if (dd > hit_wid)
        return 0;
    return 1;
}

s32 htHitCheckPntLineRetVec(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR line_vec, f32 line_len, f32 hit_wid, sceVu0FVECTOR rvec) {
    sceVu0FVECTOR vec, nvec, pvec, npvec, n_lvec, lpnt2, tmp;
    f32 inner, len, dd;

    sceVu0Normalize(n_lvec, line_vec);
    lpnt2[0] = line_len * n_lvec[0] + lpnt1[0];
    lpnt2[1] = line_len * n_lvec[1] + lpnt1[1];
    lpnt2[2] = line_len * n_lvec[2] + lpnt1[2];
    vec[0] = lpnt2[0] - lpnt1[0];
    vec[1] = lpnt2[1] - lpnt1[1];
    vec[2] = lpnt2[2] - lpnt1[2];
    pvec[0] = pnt[0] - lpnt1[0];
    pvec[1] = pnt[1] - lpnt1[1];
    pvec[2] = pnt[2] - lpnt1[2];
    sceVu0Normalize(nvec, vec);
    sceVu0Normalize(npvec, pvec);
    inner = sceVu0InnerProduct(nvec, npvec);
    if (inner < 0.0f)
        return 0;
    len = sceVu0InnerProduct(pvec, pvec);
    len = sqrtf(len) * inner;
    if (len > line_len)
        return 0;
    sceVu0OuterProduct(tmp, vec, pvec);
    dd = sceVu0InnerProduct(tmp, tmp);
    dd = sqrtf(dd) / line_len;
    if (dd > hit_wid)
        return 0;
    tmp[0] = len * n_lvec[0] + lpnt1[0];
    tmp[2] = len * n_lvec[2] + lpnt1[2];
    tmp[0] -= pnt[0];
    tmp[1] = 0.0f;
    tmp[2] -= pnt[2];
    sceVu0Normalize(rvec, tmp);
    return 1;
}

s32 htHitCheckKlonoaBossCmn(OBJWORK *boss, OBJWORK *target, s32 range, f32 height, f32 offset_y, s32 rt_max) {
    s32 boss_michi = GetMichinori(&boss->rtw);
    s32 leng = boss_michi - GetMichinori(&target->rtw);
    f32 pos_y;

    if (leng < 0)
        leng += rt_max;
    if (leng > range && leng < rt_max - range)
        return 0;
    pos_y = boss->posi[1] - offset_y;
    if (target->posi[1] < pos_y - height)
        return 0;
    if (target->posi[1] - 60.0f > pos_y + height)
        return 0;
    return 1;
}

s32 htHitCheckKlonoaBossCmn2(sceVu0FVECTOR pos, sceVu0FVECTOR tar_pos, f32 range) {
    f32 xx = tar_pos[0] - pos[0];
    f32 yy = tar_pos[1] - pos[1];
    f32 zz = tar_pos[2] - pos[2];

    if (sqrtf(xx * xx + yy * yy + zz * zz) > range)
        return 0;
    if (tar_pos[1] < pos[1])
        return 0;
    return 1;
}

s32 htHitCheckKlonoaBossCmn3(sceVu0FVECTOR pos, sceVu0FVECTOR tar_pos, f32 range) {
    f32 xx = tar_pos[0] - pos[0];
    f32 yy = tar_pos[1] - pos[1];
    f32 zz = tar_pos[2] - pos[2];

    if (sqrtf(xx * xx + yy * yy + zz * zz) > range)
        return 0;
    return 1;
}

s32 func_00127948(sceVu0FVECTOR pos, sceVu0FVECTOR tar_pos, f32 range) {
    f32 xx = tar_pos[0] - pos[0];
    f32 yy = tar_pos[1] - pos[1];
    f32 zz = tar_pos[2] - pos[2];

    if (sqrtf(xx * xx + yy * yy + zz * zz) > range)
        return 0;
    if (tar_pos[1] < pos[1])
        return 4;
    return 1;
}

s32 htHitCheckKlonoaMe(sceVu0FVECTOR pos, f32 range) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 xx, yy, zz;
    sceVu0FVECTOR m_vec, tmp;

    xx = klonoa->posi[0] - pos[0];
    yy = klonoa->posi[1] - 32.0f - pos[1];
    zz = klonoa->posi[2] - pos[2];
    if (xx * xx + yy * yy + zz * zz < range * range) {
        GetMichiVec(&klonoa->rtw, m_vec);
        tmp[0] = pos[0] - klonoa->posi[0];
        tmp[1] = 0.0f;
        tmp[2] = pos[2] - klonoa->posi[2];
        sceVu0Normalize(m_vec, m_vec);
        sceVu0Normalize(tmp, tmp);
        if (sceVu0InnerProduct(m_vec, tmp) < 0.0f)
            klonoa->hitram |= 2;
        else
            klonoa->hitram |= 1;
        return 1;
    }
    return 0;
}

s32 htHitCheckKlonoaMeHajiki(sceVu0FVECTOR pos, f32 range) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 xx, yy, zz;
    sceVu0FVECTOR m_vec, tmp;

    xx = klonoa->posi[0] - pos[0];
    yy = klonoa->posi[1] - 32.0f - pos[1];
    zz = klonoa->posi[2] - pos[2];
    if (xx * xx + yy * yy + zz * zz < range * range) {
        GetMichiVec(&klonoa->rtw, m_vec);
        tmp[0] = pos[0] - klonoa->posi[0];
        tmp[1] = 0.0f;
        tmp[2] = pos[2] - klonoa->posi[2];
        sceVu0Normalize(m_vec, m_vec);
        sceVu0Normalize(tmp, tmp);
        if (sceVu0InnerProduct(m_vec, tmp) < 0.0f)
            klonoa->hitram |= 8;
        else
            klonoa->hitram |= 4;
        return 1;
    }
    return 0;
}

s32 htHitCheckKlonoaMePipe(sceVu0FVECTOR pos, f32 range, sceVu0FVECTOR rpos) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 xx, yy, zz;
    sceVu0FVECTOR m_vec, tmp, off;

    sceVu0CopyVector(off, klonoa->posi);
    off[2] = 0.0f;
    sceVu0Normalize(off, off);
    off[0] *= -32.0f;
    off[1] *= -32.0f;
    xx = klonoa->posi[0] - pos[0] + off[0];
    yy = klonoa->posi[1] - pos[1] + off[1];
    zz = klonoa->posi[2] - pos[2];
    SETVEC(rpos, xx, yy, zz, 1.0f);
    if (xx * xx + yy * yy + zz * zz < range * range) {
        GetMichiVec(&klonoa->rtw, m_vec);
        tmp[0] = pos[0] - klonoa->posi[0];
        tmp[1] = 0.0f;
        tmp[2] = pos[2] - klonoa->posi[2];
        sceVu0Normalize(m_vec, m_vec);
        sceVu0Normalize(tmp, tmp);
        if (sceVu0InnerProduct(m_vec, tmp) < 0.0f)
            klonoa->hitram |= 2;
        else
            klonoa->hitram |= 1;
        return 1;
    }
    return 0;
}

s32 htHitCheckKlonoaMe2(sceVu0FVECTOR pos, f32 range) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 xx, yy, zz;

    xx = klonoa->posi[0] - pos[0];
    yy = klonoa->posi[1] - 32.0f - pos[1];
    zz = klonoa->posi[2] - pos[2];
    if (xx * xx + yy * yy + zz * zz < range * range) {
        return 1;
    }
    return 0;
}

s32 htHitCheckKlonoaMe3(sceVu0FVECTOR pos, sceVu0FVECTOR size) {
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 i;
    f32 min, max;

    for (i = 0; i < 3; i++) {
        min = pos[i] - size[i] * 0.5;
        max = pos[i] + size[i] * 0.5;
        if (klonoa->posi[i] < min || klonoa->posi[i] > max)
            return 0;
    }
    return 1;
}

s32 func_00127F58(sceVu0FVECTOR me, sceVu0FVECTOR tar, f32 range) {
    f32 xx = tar[0] - me[0];
    f32 yy = tar[1] - me[1];
    f32 zz = tar[2] - me[2];

    if (xx * xx + yy * yy + zz * zz < range * range)
        return 1;
    return 0;
}

s32 htHitCheckBalloonCmn(sceVu0FVECTOR me_pos, f32 range, f32 height) {
    s32 num, hit_dir;
    OBJWORK *teki;
    f32 xx, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            xx = teki->posi[0] - me_pos[0];
            zz = teki->posi[2] - me_pos[2];
            if (xx * xx + zz * zz > range * range)
                continue;
            if (teki->posi[1] < me_pos[1] - height || teki->posi[1] > height + me_pos[1])
                continue;
            hit_dir = me_pos[0] < 0.0f ? 2 : 1;
            OkInitBalloonHitDead(teki, teki->work);
            return hit_dir;
        }
    }
    return 0;
}

s32 htHitCheckBalloonCmn2(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range) {
                OkInitBalloonHitDead(teki, teki->work);
                return 1;
            }
        }
    }
    return 0;
}

s32 htHitCheckBalloonCmn3(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 1, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range) {
                OkInitBalloonHitDead(teki, teki->work);
                return 1;
            }
        }
    }
    return 0;
}

s32 htHitCheckBalloonCmn3NonDel(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range)
                return 1;
        }
    }
    return 0;
}

OBJWORK *htHitCheckBalloonCmn4(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(7, 18, num, &num)) != NULL) {
        xx = teki->posi[0] - me_pos[0];
        yy = teki->posi[1] - me_pos[1];
        zz = teki->posi[2] - me_pos[2];
        if (sqrtf(xx * xx + yy * yy + zz * zz) < range)
            return teki;
    }
    return NULL;
}

s32 htHitCheckBalloonCmnPipe(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(7, 18, num, &num)) != NULL) {
        if (teki->bun1 == 24) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range) {
                if (htZakoBalloonDead(teki))
                    return 1;
            }
        }
    }
    return 0;
}

OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid) {
    s32 num;
    OBJWORK *teki;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            if (htHitCheckPntLine(teki->posi, hit_pos, vec, len, wid) == 1)
                return teki;
        }
    }
    return NULL;
}

s32 htHitCheckBalloonCmn7(sceVu0FVECTOR me_pos, f32 range, sceVu0FVECTOR vec) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range) {
                sceVu0CopyVector(vec, teki->spd);
                sceVu0Normalize(vec, vec);
                OkInitBalloonHitDead(teki, teki->work);
                return 1;
            }
        }
    }
    return 0;
}

OBJWORK *func_00128788(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid) {
    s32 num;
    OBJWORK *teki;

    num = 0;
    while ((teki = OkGetOBJWORKD(7, 18, num, &num)) != NULL) {
        if (((htZBalData *)teki->work)->h_opt == 0) {
            if (htHitCheckPntLine(teki->posi, hit_pos, vec, len, wid) == 1)
                return teki;
        }
    }
    return NULL;
}

OBJWORK *htHitCheckBalloonCmn9(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid) {
    s32 num;
    OBJWORK *teki;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 7) {
            if (htHitCheckPntLine(teki->posi, hit_pos, vec, len, wid) == 1)
                return teki;
        }
    }
    return NULL;
}

OBJWORK *htHitCheckBalloonCmnA(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid, f32 offset) {
    sceVu0FVECTOR pos;
    s32 num;
    OBJWORK *teki;

    pos[0] = hit_pos[0] - offset * vec[0];
    pos[1] = hit_pos[1] - offset * vec[1];
    pos[2] = hit_pos[2] - offset * vec[2];
    len += offset;
    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            if (htHitCheckPntLine(teki->posi, pos, vec, len, wid) == 1)
                return teki;
        }
    }
    return NULL;
}

OBJWORK *htHitCheckBalloonCmnB(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid, f32 offset) {
    sceVu0FVECTOR pos;
    s32 num;
    OBJWORK *teki;

    pos[0] = hit_pos[0] - offset * vec[0];
    pos[1] = hit_pos[1] - offset * vec[1];
    pos[2] = hit_pos[2] - offset * vec[2];
    len += offset;
    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 2) {
            if (htHitCheckPntLine(teki->posi, pos, vec, len, wid) == 1)
                return teki;
        }
    }
    return NULL;
}

s32 htHitCheckBalloonCmnC(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 2) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range)
                return 1;
        }
    }
    return 0;
}

OBJWORK *htHitCheckBalloonCmnD(sceVu0FVECTOR me_pos, f32 range) {
    s32 num;
    OBJWORK *teki;
    f32 xx, yy, zz;

    num = 0;
    while ((teki = OkGetOBJWORKD(7, 18, num, &num)) != NULL) {
        if (((htZBalData *)teki->work)->model == 0 && teki->bun1 != 11) {
            xx = teki->posi[0] - me_pos[0];
            yy = teki->posi[1] - me_pos[1];
            zz = teki->posi[2] - me_pos[2];
            if (sqrtf(xx * xx + yy * yy + zz * zz) < range)
                return teki;
        }
    }
    return NULL;
}

OBJWORK *htHitCheckReflect2(sceVu0FVECTOR hit_pos, f32 range) {
    sceVu0FVECTOR vec;
    s32 num = 0;
    OBJWORK *teki;
    f32 len, spdy;

    while ((teki = OkGetOBJWORKD(2, 0, num, &num)) != NULL) {
        if (teki->bun0 == 5 || teki->bun0 == 7) {
            sceVu0SubVector(vec, teki->posi, hit_pos);
            len = sqrtf(sceVu0InnerProduct(vec, vec));
            sceVu0Normalize(vec, vec);
            if (len < range) {
                ((ZAKO_WORK *)teki->work)->flag2 |= 2;
                spdy = 0.0f;
                // Retail compares against positive 0.2f on both sides.
                if (teki->spd[1] < 0.2f && teki->spd[1] > 0.2f) {
                    spdy = teki->spd[1] * 10.0f;
                    if (teki->spd[1] == 0.0f)
                        spdy = -5.0f;
                }
                teki->spd[0] = vec[0] * 8.0f;
                teki->spd[1] = vec[1] * 8.0f - spdy;
                teki->spd[2] = vec[2] * 8.0f;
                return teki;
            }
        }
    }
    return NULL;
}

s32 htDeleteZakoCmn(void) {
    s32 num = 0;
    OBJWORK *teki;

    while ((teki = OkGetOBJWORKS(3, num, &num)) != NULL) {
        if (teki->stat1 != 0x1000)
            OkInitBalloonHitDead2(teki, teki->work, NULL);
    }
    return 0;
}

s32 htDeleteOkZako(void) {
    s32 num = 0;
    OBJWORK *teki;

    while ((teki = OkGetOBJWORKS(3, num, &num)) != NULL) {
        if (teki->stat1 < 0x2000)
            OkInitBalloonHitDead2(teki, teki->work, NULL);
    }
    return 0;
}

s32 func_00128F08(void) {
    s32 num = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKD(7, 13, num, &num)) != NULL)
        htBMyuDelete(objw);
    return 0;
}

s32 htDeleteHtItem(void) {
    s32 num = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKD(7, 20, num, &num)) != NULL)
        htDeleteItem(objw);
    return 0;
}

s32 htDeleteGimmCmn(void) {
    s32 num = 0;
    OBJWORK *teki;

    while ((teki = OkGetOBJWORKS(3, num, &num)) != NULL) {
        if (teki->stat1 >= 0x2000 && teki->stat1 < 0x3000)
            OkInitBalloonHitDead2(teki, teki->work, NULL);
    }
    return 0;
}

s32 func_00128FE0(void) {
    s32 num = 0;
    OBJWORK *teki;

    while ((teki = OkGetOBJWORKS(3, num, &num)) != NULL)
        OkInitBalloonHitDead2(teki, teki->work, NULL);
    return 0;
}

s32 htCheckActEnd(SFXOBJ *obj) {
    f32 cnt = GetActCnt(obj);
    f32 end = GetActEndCnt(obj);

    if (cnt == end)
        return 1;
    return 0;
}

void htCamControl3(OBJWORK *objw, s32 cam_set, s32 *cam_now) {
    if (GameGbl.cam.mode != 7 && *cam_now != cam_set) {
        GameGbl.cam.mode = 10;
        SetBossCamTbl(cam_set);
        *cam_now = cam_set;
    }
}

s32 htCheckKloRtMuki(OBJWORK *objw, s32 n_cam, s32 pre_spd) {
    s32 spd = GetMichinori(&GameGbl.klonoa->rtw) - pre_spd;

    if (spd > 0)
        return n_cam + 1;
    if (spd < 0)
        return n_cam + 2;
    return n_cam;
}

f32 htRotateRot(f32 org, f32 dd) {
    org += dd;
    if (org < -M_PIf)
        org += M_TWOPIf;
    else if (org > M_PIf)
        org -= M_TWOPIf;
    return org;
}

void htDrawModel(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss) {
    sceVu0FVECTOR scale;
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, 1);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    nkSetLightNo(nlm, lcm, 0, pos);
    SetObjNormalLight(obj, &nlm);
    SetObjLightColor(obj, &lcm);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htDrawModel2(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd) {
    sceVu0FVECTOR scale;
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, cnd);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    SetObjPause(obj, GameGbl.pause_flag);
    nkSetLightNo(nlm, lcm, 0, pos);
    SetObjNormalLight(obj, &nlm);
    SetObjLightColor(obj, &lcm);
    ModelDraw(obj);
}

void htDrawModel3(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd, s32 lnum) {
    sceVu0FVECTOR scale;
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, cnd);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    nkSetLightNo(nlm, lcm, lnum, pos);
    SetObjNormalLight(obj, &nlm);
    SetObjLightColor(obj, &lcm);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htDrawModelScale(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, sceVu0FVECTOR scale, s32 cnd) {
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, cnd);
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    nkSetLightNo(nlm, lcm, 0, pos);
    SetObjNormalLight(obj, &nlm);
    SetObjLightColor(obj, &lcm);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htDrawModelRtLt(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd) {
    sceVu0FVECTOR scale;
    sceVu0FMATRIX *nlm, *lcm;

    SetObjCondition(obj, cnd);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    SetObjPause(obj, GameGbl.pause_flag);
    nkSetLight2(&objw->rtw, pos, &nlm, &lcm);
    SetObjNormalLight(obj, nlm);
    SetObjLightColor(obj, lcm);
    ModelDraw(obj);
}

void htDrawModelPt(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd) {
    sceVu0FVECTOR scale;
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, cnd);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    nkSetLightNo(nlm, lcm, 0, pos);
    SetObjNormalLight(obj, &nlm);
    SetObjLightColor(obj, &lcm);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htDrawModelPt2(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd) {
    sceVu0FVECTOR scale;
    // Retail retains the same two matrix slots as htDrawModelPt.
    sceVu0FMATRIX nlm, lcm;

    SetObjCondition(obj, cnd);
    scale[0] = ss;
    scale[1] = ss;
    scale[2] = ss;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, rot, pos, 1);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htCallabDrawShadow(SFXOBJ *sfx, sceVu0FVECTOR pos, f32 v0_yoff, f32 v1_yoff) {
    sceVu0FVECTOR v0, v1;

    v0[0] = pos[0];
    v0_yoff += pos[1];
    v0[1] = v0_yoff;
    v0[2] = pos[2];
    v1[0] = v0[0];
    v0_yoff += v1_yoff;
    v1[1] = v0_yoff;
    v1[2] = v0[2];
}

void htCallAbEffectSmokeC2(OBJWORK *objw, sceVu0FVECTOR npos, s32 num, f32 yspd, f32 scale, s32 life) {
    sceVu0FVECTOR spd;
    sceVu0IVECTOR col;

    SETVEC(col, 32, 32, 32, 128);
    spd[0] = 0.0f;
    spd[1] = yspd;
    spd[2] = 0.0f;
    _abSetSmokeC2(npos, spd, scale, num, col, life, 0);
}

OBJWORK *htCallAbEffectSmokeE2(OBJWORK *objw, sceVu0FVECTOR npos, s32 num, f32 yspd, f32 scale, s32 life) {
    sceVu0FVECTOR spd;
    sceVu0IVECTOR col;

    SETVEC(col, 32, 32, 32, 128);
    spd[0] = 0.0f;
    spd[1] = yspd;
    spd[2] = 0.0f;
    return func_002C87E8(npos, spd, scale, col, life, 0);
}

void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR npos, s32 num, f32 yspd, f32 scale, s32 life, f32 spdxz) {
    sceVu0FVECTOR spd, vec;
    sceVu0IVECTOR col;
    sceVu0FMATRIX mat;
    f32 div, rot;
    s32 i;

    SETVEC(col, 32, 32, 32, 128);
    div = 1.0f / num;
    for (i = 0; i < num; i++) {
        vec[0] = 1.0f;
        vec[1] = 0.0f;
        vec[2] = 0.0f;
        rot = i * M_TWOPIf * div + -M_PIf;
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, rot);
        htRotTrans(vec, mat, vec);
        spd[0] = spdxz * vec[0];
        spd[1] = yspd;
        spd[2] = spdxz * vec[2];
        _abSetSmokeC2(npos, spd, scale, 1, col, life, 0);
    }
}

void htJigenControlCmn(s32 *fl_jigen, s32 max) {
    s32 num = 0;
    s32 i = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKD(3, 0x1000, num, &num)) != NULL) {
        if (fl_jigen[i] == 0)
            OkSetZRest(objw);
        else
            OkSetZBorn(objw);
        if (++i >= max)
            break;
    }
}

void func_001299F8(sceVu0FVECTOR *bez, sceVu0FVECTOR sta, sceVu0FVECTOR tar) {
    f32 xx = tar[0] - sta[0];
    f32 yy = tar[1] - sta[1];
    f32 zz = tar[2] - sta[2];

    if (yy > 0.0f)
        yy = -yy;
    SETVEC(bez[0], sta[0], sta[1], sta[2], 1.0f);
    bez[1][0] = xx * 0.33f;
    bez[1][1] = yy * 0.33f - 200.0f;
    bez[1][2] = zz * 0.33f;
    bez[1][3] = 1.0f;
    bez[2][0] = xx * 0.66f;
    bez[2][1] = yy * 0.66f - 400.0f;
    bez[2][2] = zz * 0.66f;
    bez[2][3] = 1.0f;
    SETVEC(bez[3], tar[0], tar[1], tar[2], 1.0f);
}

void func_00129AD0(sceVu0FVECTOR *bez, sceVu0FVECTOR sta, sceVu0FVECTOR tar, f32 off1, f32 off2) {
    f32 xx = tar[0] - sta[0];
    f32 yy = tar[1] - sta[1];
    f32 zz = tar[2] - sta[2];

    if (yy > 0.0f)
        yy = -yy;
    SETVEC(bez[0], sta[0], sta[1], sta[2], 1.0f);
    bez[1][0] = xx * 0.33f + sta[0];
    bez[1][1] = yy * 0.33f + sta[1] + off1;
    bez[1][2] = zz * 0.33f + sta[2];
    bez[1][3] = 1.0f;
    bez[2][0] = xx * 0.66f + sta[0];
    bez[2][1] = yy * 0.66f + sta[1] + off2;
    bez[2][2] = zz * 0.66f + sta[2];
    bez[2][3] = 1.0f;
    SETVEC(bez[3], tar[0], tar[1], tar[2], 1.0f);
}

void htBezPointSet3(sceVu0FVECTOR *bez, sceVu0FVECTOR sta, sceVu0FVECTOR tar, f32 off1, f32 off2) {
    f32 xx = tar[0] - sta[0];
    f32 yy = tar[1] - sta[1];
    f32 zz = tar[2] - sta[2];

    SETVEC(bez[0], sta[0], sta[1], sta[2], 1.0f);
    bez[1][0] = xx * 0.33f + sta[0];
    bez[1][1] = yy * 0.33f + sta[1] + off1;
    bez[1][2] = zz * 0.33f + sta[2];
    bez[1][3] = 1.0f;
    bez[2][0] = xx * 0.66f + sta[0];
    bez[2][1] = yy * 0.66f + sta[1] + off2;
    bez[2][2] = zz * 0.66f + sta[2];
    bez[2][3] = 1.0f;
    SETVEC(bez[3], tar[0], tar[1], tar[2], 1.0f);
}
