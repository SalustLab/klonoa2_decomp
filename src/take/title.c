#include <eetypes.h>
#include <libdev.h>
#include "sdk/ee_vu0.h"
#include "take/title.h"
#include "nakano/dma.h"
#include "nakano/map00.h"
#include "nakano/nkpad.h"
#include "nakano/objfunc.h"
#include "nakano/wmeter.h"
#include "okanoyo/okio.h"
#include "okanoyo/okprint.h"
#include "take/camera.h"
#include "take/effsub.h"
#include "take/klsfxsub.h"
#include "take/motip.h"
#include "take/motsys.h"
#include "take/object.h"
#include "take/sfxbios.h"
#include "take/sfxdraw.h"

s32 TitleInit(void);
s32 TitleDraw(void);
void TitleLogoInit(void);
static void TitleBgDraw(void);
void TitleKumoDraw(void);
static void RegisterInit_EFF(sceVu0FMATRIX mtx, sceVu0FVECTOR *clip, u16 adc, u16 mac, sceVu0FVECTOR *sub);
extern void RotTransPers_EFF(u128 *vert, u128 *vert2, u128 *rgba, u128 *stq, u128 *src, u128 *src2, s32 num);
void CircleDraw(void);
void func_00218D58(sceVu0FVECTOR *DistPos, f32 CenterX, f32 CenterY, f32 Range, s32 vnum);
void func_00218EA0(sceVu0FVECTOR *Stq, sceVu0FVECTOR *Xyz);
void CircleInit(void);
void KumoInit(void);

s32 (*tkTitleFuncTbl[])() = {
    TitleInit,
    TitleDraw,
    NULL
};
f32 KumoCnt = 60.0f;
s32 CircleGsEnvInd = 0;
qword_uni LogoGsEnv[64] = {};
int LogoGsEnvInd = 0;
qword_uni Kumo1GsEnv[64] = {};
int Kumo1GsEnvInd = 0;
qword_uni Kumo2GsEnv[64] = {};
int Kumo2GsEnvInd = 0;
void *pLogo = NULL;
void *pKumo1 = NULL;
void *pKumo2 = NULL;
static kPadDATA *title_kpd0;
static kPadDATA *title_kpd1;
static sceVu0FVECTOR SkyRot;
static sceVu0FVECTOR DbCameraRot;
static sceVu0FVECTOR DbCameraTra;

void SfxInitDebugCamera() {
    sceVu0FMATRIX TmpMtx;

    SETVEC(DbCameraRot, 0.0f, 0.0f, 0.0f, 0.0f);
    SETVEC(DbCameraTra, 0.0f, 0.0f, 0.0f, 1.0f);
    sceVu0UnitMatrix(TmpMtx);
    sceVu0RotMatrix(TmpMtx, TmpMtx, DbCameraRot);
    sceVu0RotMatrix(TmpMtx, TmpMtx, DbCameraRot); // why are you calling this twice
    sceVu0TransMatrix(TmpMtx, TmpMtx, DbCameraTra);
    GetRotTransMatrixZYX(TmpMtx, DbCameraRot, DbCameraTra);
    sceVu0InversMatrix(Scr.WvMtx, TmpMtx);
    sceVu0MulMatrix(Scr.WsMtx, Scr.VsMtx, Scr.WvMtx);
}

void SfxDebugCameraWork() {
	sceVu0FMATRIX TmpMtx;

    if (!(GameGbl.kpd[1].lvl & 0xF0FA)) { // If you || all of the macros below, compiler does ld instead of lw
        return;
    }

    if (PAD_LVL_CROSS(GameGbl.kpd[1])) {
        DbCameraRot[0] += M_PI / 60.0;
        if (DbCameraRot[0] > M_PI) {
            DbCameraRot[0] -= M_PI * 2.0;
        }
    }
    if (PAD_LVL_TRIANG(GameGbl.kpd[1])) {
        DbCameraRot[0] -= M_PI / 60.0;
        if (DbCameraRot[0] < -M_PI) {
            DbCameraRot[0] += M_PI * 2.0;
        }
    }
    if (PAD_LVL_CIRCLE(GameGbl.kpd[1])) {
        DbCameraRot[1] += M_PI / 60.0;
        if (DbCameraRot[1] > M_PI) {
            DbCameraRot[1] -= M_PI * 2.0;
        }
    }
    if (PAD_LVL_SQUARE(GameGbl.kpd[1])) {
        DbCameraRot[1] -= M_PI / 60.0;
        if (DbCameraRot[1] < -M_PI) {
            DbCameraRot[1] += M_PI * 2.0;
        }
    }

    if (PAD_LVL_DOWN(GameGbl.kpd[1])) {
        DbCameraTra[1] += 1.0;
    }
    if (PAD_LVL_UP(GameGbl.kpd[1])) {
        DbCameraTra[1] -= 1.0;
    }
    if (PAD_LVL_RIGHT(GameGbl.kpd[1])) {
        DbCameraTra[0] += 1.0;
    }
    if (PAD_LVL_LEFT(GameGbl.kpd[1])) {
        DbCameraTra[0] -= 1.0;
    }
    if (PAD_LVL_R1(GameGbl.kpd[1])) {
        DbCameraTra[2] -= 1.0;
    }
    if (PAD_LVL_R2(GameGbl.kpd[1])) {
        DbCameraTra[2] += 1.0;
    }

    GetRotTransMatrixZYX(TmpMtx, DbCameraRot, DbCameraTra);
    sceVu0InversMatrix(Scr.WvMtx, TmpMtx);
    sceVu0MulMatrix(Scr.WsMtx, Scr.VsMtx, Scr.WvMtx);
}

void func_00217498() {
    if (!(GameGbl.kpd[1].lvl & 0xF0FA)) {
        return;
    }

    if (PAD_LVL_CROSS(GameGbl.kpd[1])) {
        SkyRot[0] += M_PI / 60.0;
        if (SkyRot[0] > M_PI) {
            SkyRot[0] -= M_PI * 2.0;
        }
    }
    if (PAD_LVL_TRIANG(GameGbl.kpd[1])) {
        SkyRot[0] -= M_PI / 60.0;
        if (SkyRot[0] < -M_PI) {
            SkyRot[0] += M_PI * 2.0;
        }
    }
    if (PAD_LVL_CIRCLE(GameGbl.kpd[1])) {
        SkyRot[1] += M_PI / 60.0;
        if (SkyRot[1] > M_PI) {
            SkyRot[1] -= M_PI * 2.0;
        }
    }
    if (PAD_LVL_SQUARE(GameGbl.kpd[1])) {
        SkyRot[1] -= M_PI / 60.0;
        if (SkyRot[1] < -M_PI) {
            SkyRot[1] += M_PI * 2.0;
        }
    }
}

// Both title callbacks fall through without returning a value in retail.
s32 TitleInit(void) {
    s32 ret;
    s32 size;

    SysGbl.objwork = malloc(sizeof(OBJWORK) * 128);
    SysGbl.n_objw = 128;
    InitAllObjWork(SysGbl.objwork, 128);
    sceGsResetPath();
    sceDevGifReset();
    sceDevVif1Reset();
    sceDevVu1Reset();
    sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    sceGsSetDefDBuffDc(&GameGbl.db, SCE_GS_PSMCT32, SCR_WIDTH, SCR_HEIGHT, SCE_GS_ZGREATER, SCE_GS_PSMZ16S, SCE_GS_CLEAR);
    FlushCache(WRITEBACK_DCACHE);
    nkInitDma();
    OkSetIDprofile();
    OkDefaultSysInit(SCR_WIDTH, SCR_HEIGHT, 12, 6);
    OkPrintSysInit(7, SCR_WIDTH, SCR_HEIGHT, 12, 6);
    memoryStageFormat();
    DataBuffPtr = getBuff(1, 0x100000, NULL, &ret);
    pDma.Vif0 = sceDmaGetChan(DMAC_VIF0);
    pDma.Vif1 = sceDmaGetChan(DMAC_VIF1);
    pDma.Gif = sceDmaGetChan(DMAC_GIF);
    pDma.ToSpr = sceDmaGetChan(DMAC_TO_SPR);
    pDma.FromSpr = sceDmaGetChan(DMAC_FROM_SPR);
    ScreenInit();
    LightInit();
    SfxInitDebugCamera();
    nkPathReset();
    nkInitAtrMain();
    sceGsSyncPath(0, 0);
    nkDebFlush();
    nkPathFlush();
    nkPathReset();
    GetWsMtx();
    size = ReadFile("host0:../../dat/st30/seltitle.gms", (qword *)DataBuffPtr);
    pLogo = DataBuffPtr; // Overwritten by the next load in retail.
    DataBuffPtr = ALIGN_ALT(DataBuffPtr, size);
    size = ReadFile("host0:../../dat/st30/sellogo.gms", (qword *)DataBuffPtr);
    pLogo = DataBuffPtr;
    DataBuffPtr = ALIGN_ALT(DataBuffPtr, size);
    size = ReadFile("host0:../../dat/st30/selkumo1.gms", (qword *)DataBuffPtr);
    pKumo1 = DataBuffPtr;
    DataBuffPtr = ALIGN_ALT(DataBuffPtr, size);
    size = ReadFile("host0:../../dat/st30/selkumo2.gms", (qword *)DataBuffPtr);
    pKumo2 = DataBuffPtr;
    DataBuffPtr = ALIGN_ALT(DataBuffPtr, size);
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, Fadr(pLogo, 0));
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, Fadr(pKumo1, 0));
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, Fadr(pKumo2, 0));
    sceDmaSync(pDma.Gif, 0, 0);
    TitleLogoInit();
    CircleInit();
    KumoInit();
    SysGbl.smode++;
}

s32 TitleDraw(void) {
    s32 inter;

    nkSetMeter();
    Vu0EffProgTrans();
    title_kpd0 = &GameGbl.kpd[0];
    nkGetPad();
    title_kpd0->lvl = nkGetPlvl(0);
    title_kpd0->trg = nkGetPtrg(0);
    title_kpd0->rep = nkGetPrep(0);

    title_kpd1 = &GameGbl.kpd[1];
    title_kpd1->lvl = nkGetPlvl(1);
    title_kpd1->trg = nkGetPtrg(1);
    title_kpd1->rep = nkGetPrep(1);

    SfxDebugCameraWork();
    TitleBgDraw();
    TitleKumoDraw();
    CircleDraw();
    sceGsSyncPath(0, 0);
    nkSetMeter();
    nkDrawWorkMeter();
    OkPFontFlush(pPAD_TRG_SQUARE(title_kpd0) && pPAD_LVL_CIRCLE(title_kpd0));
    OkPFontFlush(PAD_TRG_SELECT(GameGbl.kpd[1]));

    inter = sceGsSyncV(0) ^ 1;
    if (GameGbl.fr & 1) {
        sceGsSetHalfOffset(&GameGbl.db.draw11, 0x800, 0x800, inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw12, 0x800, 0x800, inter);
    } else {
        sceGsSetHalfOffset(&GameGbl.db.draw01, 0x800, 0x800, inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw02, 0x800, 0x800, inter);
    }
    sceGsSwapDBuffDc(&GameGbl.db, GameGbl.fr);
    GameGbl.inter = inter;
    GameGbl.fr++;
    nkResetMeter();

    if (pPAD_TRG_SELECT(title_kpd0)) {
        DebmemFormat(7);
        SysGbl.fmode = 0;
        SysGbl.smode = 0;
    }
}

void TitleLogoInit(void) {
    LogoGsEnv[2].u_u64[0] = SCE_GS_SET_TEX0_2(0x2F80, 10, SCE_GS_PSMT8, 10, 9, 1, 0, 0x3340, SCE_GS_PSMCT32, 0, 0, 1);
    LogoGsEnv[2].u_u64[1] = SCE_GS_TEX0_2;
    LogoGsEnv[3].u_u64[0] = SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0);
    LogoGsEnv[3].u_u64[1] = SCE_GS_TEX1_2;
    LogoGsEnv[4].u_u64[0] = SCE_GS_SET_TEST_2(1, 3, 10, 1, 0, 0, 1, 1);
    LogoGsEnv[4].u_u64[1] = SCE_GS_TEST_2;
    LogoGsEnv[5].u_u64[0] = SCE_GS_SET_ALPHA_2(0, 1, 0, 1, 0x80);
    LogoGsEnv[5].u_u64[1] = SCE_GS_ALPHA_2;
    LogoGsEnv[6].u_u64[0] = SCE_GS_SET_ZBUF_2(0x8C, SCE_GS_PSMZ16S, 0);
    LogoGsEnv[6].u_u64[1] = SCE_GS_ZBUF_2;
    LogoGsEnv[7].u_u64[0] = SCE_GS_SET_FBA_2(1);
    LogoGsEnv[7].u_u64[1] = SCE_GS_FBA_2;
    LogoGsEnv[8].u_u64[0] = SCE_GS_SET_FBA_1(0);
    LogoGsEnv[8].u_u64[1] = SCE_GS_FBA_1;
    LogoGsEnv[9].u_u64[0] = SCE_GS_SET_TEXA(0x40, 0, 0x40);
    LogoGsEnv[9].u_u64[1] = SCE_GS_TEXA;
    LogoGsEnv[10].u_u64[0] = SCE_GS_SET_CLAMP_2(2, 2, 0, 591, 0, 383);
    LogoGsEnv[10].u_u64[1] = SCE_GS_CLAMP_2;
    LogoGsEnv[11].u_u64[0] = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    LogoGsEnv[11].u_u64[1] = SCE_GS_RGBAQ;
    LogoGsEnvInd = 12;
    LogoGsEnv[0].u_u128 = 0;
    LogoGsEnv[0].u_u32[0] = 0x70000000 | (LogoGsEnvInd - 1);
    LogoGsEnv[1].u_u64[0] = SCE_GIF_SET_TAG(LogoGsEnvInd - 2, 0, 0, 0, 0, 1);
    LogoGsEnv[1].u_u64[1] = SCE_GIF_PACKED_AD;
}

void TitleKumoInit(void) {
    Kumo1GsEnv[2].u_u64[0] = SCE_GS_SET_TEX0_2(0x27E0, 4, SCE_GS_PSMT8, 8, 8, 1, 0, 0x28E0, SCE_GS_PSMCT32, 0, 0, 1);
    Kumo1GsEnv[2].u_u64[1] = SCE_GS_TEX0_2;
    Kumo1GsEnv[3].u_u64[0] = SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0);
    Kumo1GsEnv[3].u_u64[1] = SCE_GS_TEX1_2;
    Kumo1GsEnv[4].u_u64[0] = SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 1, 2);
    Kumo1GsEnv[4].u_u64[1] = SCE_GS_TEST_2;
    Kumo1GsEnv[5].u_u64[0] = SCE_GS_SET_ALPHA_2(0, 1, 0, 1, 0x80);
    Kumo1GsEnv[5].u_u64[1] = SCE_GS_ALPHA_2;
    Kumo1GsEnv[6].u_u64[0] = SCE_GS_SET_ZBUF_2(0x8C, SCE_GS_PSMZ16S, 1);
    Kumo1GsEnv[6].u_u64[1] = SCE_GS_ZBUF_2;
    Kumo1GsEnv[7].u_u64[0] = SCE_GS_SET_FBA_2(1);
    Kumo1GsEnv[7].u_u64[1] = SCE_GS_FBA_2;
    Kumo1GsEnv[8].u_u64[0] = SCE_GS_SET_FBA_1(0);
    Kumo1GsEnv[8].u_u64[1] = SCE_GS_FBA_1;
    Kumo1GsEnv[9].u_u64[0] = SCE_GS_SET_TEXA(0x40, 0, 0x40);
    Kumo1GsEnv[9].u_u64[1] = SCE_GS_TEXA;
    Kumo1GsEnv[10].u_u64[0] = SCE_GS_SET_CLAMP_2(0, 0, 0, 0, 0, 0);
    Kumo1GsEnv[10].u_u64[1] = SCE_GS_CLAMP_2;
    Kumo1GsEnv[11].u_u64[0] = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    Kumo1GsEnv[11].u_u64[1] = SCE_GS_RGBAQ;
    Kumo1GsEnvInd = 12;
    Kumo1GsEnv[0].u_u128 = 0;
    Kumo1GsEnv[0].u_u32[0] = 0x70000000 | (Kumo1GsEnvInd - 1);
    Kumo1GsEnv[1].u_u64[0] = SCE_GIF_SET_TAG(Kumo1GsEnvInd - 2, 0, 0, 0, 0, 1);
    Kumo1GsEnv[1].u_u64[1] = SCE_GIF_PACKED_AD;

    Kumo2GsEnv[2].u_u64[0] = SCE_GS_SET_TEX0_2(0x2900, 4, SCE_GS_PSMT8, 8, 8, 1, 0, 0x2A00, SCE_GS_PSMCT32, 0, 0, 1);
    Kumo2GsEnv[2].u_u64[1] = SCE_GS_TEX0_2;
    Kumo2GsEnv[3].u_u64[0] = SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0);
    Kumo2GsEnv[3].u_u64[1] = SCE_GS_TEX1_2;
    Kumo2GsEnv[4].u_u64[0] = SCE_GS_SET_TEST_2(1, 5, 10, 1, 0, 0, 1, 2);
    Kumo2GsEnv[4].u_u64[1] = SCE_GS_TEST_2;
    Kumo2GsEnv[5].u_u64[0] = SCE_GS_SET_ALPHA_2(0, 1, 0, 1, 0x80);
    Kumo2GsEnv[5].u_u64[1] = SCE_GS_ALPHA_2;
    Kumo2GsEnv[6].u_u64[0] = SCE_GS_SET_ZBUF_2(0x8C, SCE_GS_PSMZ16S, 1);
    Kumo2GsEnv[6].u_u64[1] = SCE_GS_ZBUF_2;
    Kumo2GsEnv[7].u_u64[0] = SCE_GS_SET_FBA_2(1);
    Kumo2GsEnv[7].u_u64[1] = SCE_GS_FBA_2;
    Kumo2GsEnv[8].u_u64[0] = SCE_GS_SET_FBA_1(0);
    Kumo2GsEnv[8].u_u64[1] = SCE_GS_FBA_1;
    Kumo2GsEnv[9].u_u64[0] = SCE_GS_SET_TEXA(0x40, 0, 0x40);
    Kumo2GsEnv[9].u_u64[1] = SCE_GS_TEXA;
    Kumo2GsEnv[10].u_u64[0] = SCE_GS_SET_CLAMP_2(0, 0, 0, 0, 0, 0);
    Kumo2GsEnv[10].u_u64[1] = SCE_GS_CLAMP_2;
    Kumo2GsEnv[11].u_u64[0] = SCE_GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    Kumo2GsEnv[11].u_u64[1] = SCE_GS_RGBAQ;
    Kumo2GsEnvInd = 12;
    Kumo2GsEnv[0].u_u128 = 0;
    Kumo2GsEnv[0].u_u32[0] = 0x70000000 | (Kumo2GsEnvInd - 1);
    Kumo2GsEnv[1].u_u64[0] = SCE_GIF_SET_TAG(Kumo2GsEnvInd - 2, 0, 0, 0, 0, 1);
    Kumo2GsEnv[1].u_u64[1] = SCE_GIF_PACKED_AD;
}

static void TitleBgDraw(void) {
    sceVu0IVECTOR COL0, COL1, COL2, COL3;
    sceVu0IVECTOR XYZ0, XYZ1, XYZ2, XYZ3;
    qword PacketBuff[64];
    qword_uni *pPacket;
    s32 ind;

    pDma.Gif->chcr.TTE = 0;
    pPacket = (qword_uni *)PacketBuff;
    ind = 2;
    pPacket[ind].u_u64[0] = SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 0, 0);
    pPacket[ind++].u_u64[1] = SCE_GS_TEST_2;
    pPacket[ind].u_u64[0] = SCE_GS_SET_ALPHA_2(1, 1, 0, 1, 0x80);
    pPacket[ind++].u_u64[1] = SCE_GS_ALPHA_2;
    pPacket[ind].u_u64[0] = SCE_GS_SET_TEXA(64, 0, 64);
    pPacket[ind++].u_u64[1] = SCE_GS_TEXA;
    pPacket[ind].u_u64[0] = SCE_GS_SET_ZBUF_2(0x8C, SCE_GS_PSMZ16S, 1);
    pPacket[ind++].u_u64[1] = SCE_GS_ZBUF_2;
    pPacket[ind].u_u64[0] = SCE_GS_SET_FBA_2(0);
    pPacket[ind++].u_u64[1] = SCE_GS_FBA_2;
    pPacket[ind].u_u64[0] = SCE_GS_SET_PABE(0);
    pPacket[ind++].u_u64[1] = SCE_GS_PABE;
    SCE_GIF_CLEAR_TAG(pPacket);
    pPacket[0].u_u32[0] = 0x70000000 | 7;
    pPacket[1].u_u64[0] = SCE_GIF_SET_TAG(6, 1, 0, 0, 0, 1);
    pPacket[1].u_u64[1] = SCE_GIF_PACKED_AD;

    FlushCache(0);
    pDma.Gif->chcr.TTE = 0;
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, pPacket);
    sceDmaSync(pDma.Gif, 0, 0);

    SETVEC(XYZ0, 0x6C00, 0x7900, 1, 0);
    SETVEC(XYZ1, 0x6C00, 0x8700, 1, 0);
    SETVEC(XYZ2, 0x9400, 0x7900, 1, 0);
    SETVEC(XYZ3, 0x9400, 0x8700, 1, 0);
    SETVEC(COL0, 34, 94, 253, 128);
    SETVEC(COL1, 127, 172, 255, 128);
    SETVEC(COL2, 34, 94, 253, 128);
    SETVEC(COL3, 127, 172, 255, 128);

    SCE_GIF_CLEAR_TAG(pPacket);
    pPacket[0].u_u32[0] = 0x70000000 | 9;
    ind = 1;
    pPacket[ind].u_u64[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 0, 0, 0, 0, 1, 1, 0), 0, 8);
    pPacket[ind++].u_u64[1] = 0x41414141;
    pPacket[ind++].u_u128 = *(u128 *)COL0;
    pPacket[ind++].u_u128 = *(u128 *)XYZ0;
    pPacket[ind++].u_u128 = *(u128 *)COL1;
    pPacket[ind++].u_u128 = *(u128 *)XYZ1;
    pPacket[ind++].u_u128 = *(u128 *)COL2;
    pPacket[ind++].u_u128 = *(u128 *)XYZ2;
    pPacket[ind++].u_u128 = *(u128 *)COL3;
    pPacket[ind++].u_u128 = *(u128 *)XYZ3;
    sceDmaSync(pDma.Gif, 0, 0);
    FlushCache(0);
    sceDmaSend(pDma.Gif, pPacket);
    sceDmaSync(pDma.Gif, 0, 0);
}

static void RegisterInit_EFF(sceVu0FMATRIX mtx, sceVu0FVECTOR *clip, u16 adc, u16 mac, sceVu0FVECTOR *sub) {
    ee_load_effect_transform(mtx, clip, adc, mac, sub);
}

void KumoInit(void) {
    pDma.Vif0 = sceDmaGetChan(DMAC_VIF0);
    pDma.Vif1 = sceDmaGetChan(DMAC_VIF1);
    pDma.Gif = sceDmaGetChan(DMAC_GIF);
    pDma.ToSpr = sceDmaGetChan(DMAC_TO_SPR);
    pDma.FromSpr = sceDmaGetChan(DMAC_FROM_SPR);
    ScreenInit();
    GetWsMtx();
    TitleKumoInit();
    SETVEC(SkyRot, -0.890117f, 1.623156f, 0.0f, 0.0f);
    SETVEC(GameGbl.cam.posi, 0.0f, 0.0f, 0.0f, 0.0f);
    SETVEC(GameGbl.cam.ang, 0.0f, 0.0f, 0.0f, 0.0f);
    KumoCnt = 0.5f;
}

void KumoDraw(void) {
    Vu0EffProgTrans();
    TitleBgDraw();
    sceVu0UnitMatrix(GameGbl.wvm);
    SETVEC(SkyRot, -0.890117f, 1.623156f, 0.0f, 0.0f);
    TitleKumoDraw();
    Vu0ProgTrans();
}

void PopKumoDraw(OBJWORK *objw) {
    Vu0EffProgTrans();
    TitleKumoDraw();
    CircleDraw();
    Vu0ProgTrans();
}

void func_00218368(qword_uni *pPacket, sceVu0IVECTOR *pVec, sceVu0IVECTOR *pRgb, sceVu0IVECTOR *pUv, s32 VertNum) {
    s32 ind;
    s32 i;

    SCE_GIF_CLEAR_TAG(pPacket);
    pPacket[0].u_u32[0] = 0x70000000 | (VertNum * 3 + 1);
    pPacket[1].u_u64[0] = SCE_GIF_SET_TAG(VertNum, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_LINESTRIP, 1, 0, 0, 1, 0, 1, 1, 0), 0, 3);
    pPacket[1].u_u64[1] = SCE_GS_RGBAQ | SCE_GS_UV << 4 | SCE_GS_XYZF2 << 8;

    ind = 2;
    for (i = 0; i < VertNum; i++) {
        pPacket[ind++].u_u128 = *(u128 *)pRgb[i];
        pPacket[ind++].u_u128 = *(u128 *)pUv[i];
        pPacket[ind++].u_u128 = *(u128 *)pVec[i];
    }

    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, (void *)((u32)pPacket | 0x80000000));
}

void CircleInit(void) {
    CircleGsEnvInd = 0;
}

OBJWORK *SetTitleKumo(void) {
    OBJWORK *objw;

    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    InitObjWork(objw);
    objw->stat0 = 9;
    objw->dreff = PopKumoDraw;
    objw->reg0 = (s32)getmem(0x1000);
    TitleLogoInit();
    CircleInit();
    KumoInit();
    SETVEC(SkyRot, -0.36651915f, 0.0f, 0.0f, 0.0f);
    return objw;
}

void EraseTitleKumo(OBJWORK *objw) {
    objw->stat0 = 0;
    freemem((void *)objw->reg0);
}

void TitleLogoDraw(void) {
    sceVu0IVECTOR XYZ0, XYZ1, XYZ2, XYZ3;
    sceVu0IVECTOR UV0, UV1, UV2, UV3;
    sceVu0IVECTOR COL;
    qword_uni *pPacket;
    s32 ind;

    FlushCache(0);
    pDma.Gif->chcr.TTE = 0;
    sceDmaSend(pDma.Gif, LogoGsEnv);
    sceDmaSync(pDma.Gif, 0, 0);

    SETVEC(XYZ0, 0x6F00, 0x7A40, 0xFFFFFF, 0);
    SETVEC(XYZ1, 0x6F00, 0x8640, 0xFFFFFF, 0);
    SETVEC(XYZ2, 0x9400, 0x7A40, 0xFFFFFF, 0);
    SETVEC(XYZ3, 0x9400, 0x8640, 0xFFFFFF, 0);
    SETVEC(UV0, 0, 0, 0, 0);
    SETVEC(UV1, 0, 384 << 4, 0, 0);
    SETVEC(UV2, 592 << 4, 0, 0, 0);
    SETVEC(UV3, 592 << 4, 384 << 4, 0, 0);
    SETVEC(COL, 128, 128, 128, 128);

    sceDmaSync(pDma.Gif, 0, 0);
    pPacket = (qword_uni *)0x70000000;
    SCE_GIF_CLEAR_TAG(pPacket);
    pPacket[0].u_u32[0] = 0x70000000 | 10;
    ind = 1;
    pPacket[ind].u_u64[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 1, 1, 0), 0, 9);
    pPacket[ind++].u_u64[1] = 0x434343431;
    pPacket[ind++].u_u128 = *(u128 *)COL;
    pPacket[ind++].u_u128 = *(u128 *)UV0;
    pPacket[ind++].u_u128 = *(u128 *)XYZ0;
    pPacket[ind++].u_u128 = *(u128 *)UV1;
    pPacket[ind++].u_u128 = *(u128 *)XYZ1;
    pPacket[ind++].u_u128 = *(u128 *)UV2;
    pPacket[ind++].u_u128 = *(u128 *)XYZ2;
    pPacket[ind++].u_u128 = *(u128 *)UV3;
    pPacket[ind++].u_u128 = *(u128 *)XYZ3;
    sceDmaSend(pDma.Gif, (void *)((u32)pPacket | 0x80000000));
    sceDmaSync(pDma.Gif, 0, 0);
}

void CircleDraw(void) {
    s32 i, ii;
    s32 ind;
    sceVu0FVECTOR CircleVecF[64];
    qword_uni *pPacket;
    qword_uni *pEnd;
    f32 Range;
    static f32 CirRange[16];
    static f32 CirRange2[16];
    static f32 CirPos[16][2];
    sceVu0IVECTOR CirRgb[16];
    sceVu0IVECTOR CirVec[16][64];
    sceVu0FVECTOR CirStq[16][64];
    // One unused vector inferred at sp+0x8500. The demo initialises a full CircleStq array.
    sceVu0IVECTOR CircleStq;

    SetDefaultDrawEnv();
    CircleGsEnvInd++;
    if (CircleGsEnvInd < 370) {
        return;
    }
    if (CircleGsEnvInd == 370) {
        Range = 2.0f;
        for (i = 0; i < 16; i++) {
            CirRange[i] = -Range * i;
            Range += 1.0f;
        }
    }

    sceDmaSync(pDma.Gif, 0, 0);
    FlushCache(0);
    pDma.Gif->chcr.TTE = 0;
    sceDmaSend(pDma.Gif, LogoGsEnv);
    sceDmaSync(pDma.Gif, 0, 0);
    for (i = 0; i < 16; i++) {
        CirRange[i] += 8.0f;
        CirPos[i][0] = 2048.0f;
        CirPos[i][1] = 2048.0f;
        SETVEC(CirRgb[i], 128, 128, 128, (i + 1) * 8);
    }
    for (i = 13; i >= 0; i -= 2) {
        CirRgb[i][3] /= 2;
    }
    CirRange[15] = 0.0f;
    for (i = 0; i < 16; i++) {
        CirRange2[i] = CirRange[i];
        if (CirRange2[i] < 0.0f) {
            CirRange2[i] = 0.0f;
        }
        if (CirRange[i] > 700.0f) {
            CirRange[i] = 700.0f;
            CirRange2[i] = 700.0f;
        }
        func_00218D58(CircleVecF, CirPos[i][0], CirPos[i][1], CirRange2[i], 64);
        func_00218EA0(CirStq[i], CircleVecF);
        for (ii = 0; ii < 64; ii++) {
            sceVu0FTOI4Vector(CirVec[i][ii], CircleVecF[ii]);
        }
    }

    for (i = 13; ; ) {
        for (ii = 0; ii < 64; ii++) {
            CirStq[i][ii][0] = CirStq[i][(ii + 1) % 64][0];
            CirStq[i][ii][1] = CirStq[i][(ii + 1) % 64][1];
        }
        i -= 2;
        if (i < 0) {
            break;
        }
        // At ii == 0 retail reads the previous ring's final vertex via a signed remainder.
        for (ii = 63; ii >= 0; ii--) {
            CirStq[i][ii][0] = CirStq[i][(ii - 1) % 64][0];
            CirStq[i][ii][1] = CirStq[i][(ii - 1) % 64][1];
        }
        i -= 2;
        if (i < 0) {
            break;
        }
    }

    sceDmaSync(pDma.Gif, 0, 0);
    for (i = 0; i < 15; i++) {
        if (CirRange2[i] == CirRange2[i + 1]) {
            continue;
        }
        pPacket = (qword_uni *)0x70000000;
        SCE_GIF_CLEAR_TAG(pPacket);
        pPacket[0].u_u32[0] = 0x70000000 | 391;
        ind = 1;
        pPacket[ind].u_u64[0] = SCE_GIF_SET_TAG(130, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 0, 1, 0), 0, 3);
        pPacket[ind++].u_u64[1] = 0x412;
        for (ii = 0; ii < 64; ii++) {
            pPacket[ind++].u_u128 = *(u128 *)CirStq[i][ii];
            pPacket[ind++].u_u128 = *(u128 *)CirRgb[i];
            pPacket[ind++].u_u128 = *(u128 *)CirVec[i][ii];
            pPacket[ind++].u_u128 = *(u128 *)CirStq[i + 1][ii];
            pPacket[ind++].u_u128 = *(u128 *)CirRgb[i + 1];
            pPacket[ind++].u_u128 = *(u128 *)CirVec[i + 1][ii];
        }
        pPacket[ind++].u_u128 = *(u128 *)CirStq[i][0];
        pPacket[ind++].u_u128 = *(u128 *)CirRgb[i];
        pPacket[ind++].u_u128 = *(u128 *)CirVec[i][0];
        pPacket[ind++].u_u128 = *(u128 *)CirStq[i + 1][0];
        pPacket[ind++].u_u128 = *(u128 *)CirRgb[i + 1];
        pPacket[ind++].u_u128 = *(u128 *)CirVec[i + 1][0];

        sceDmaSend(pDma.Gif, (void *)((u32)pPacket | 0x80000000));
        sceDmaSync(pDma.Gif, 0, 0);
    }
    pEnd = (qword_uni *)0x70002300;
    SCE_GIF_CLEAR_TAG(pEnd);
    pEnd[0].u_u32[0] = 0x70000001;
    ind = 1;
    pEnd[ind].u_u64[0] = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    pEnd[ind].u_u64[1] = 0xF;
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, (u128 *)0xF0002300);
}

void func_00218D58(sceVu0FVECTOR *DistPos, f32 CenterX, f32 CenterY, f32 Range, s32 vnum) {
    s32 i;
    f32 i_f;
    f32 num = vnum;
    f32 Angle;

    for (i = 0, i_f = 0.0f; i < num; i++, i_f += 1.0f) {
        Angle = M_TWOPIf / num * i_f;
        if (Angle > M_PIf) {
            Angle -= M_TWOPIf;
        }
        DistPos[i][0] = __cos(Angle) * Range + CenterX;
        DistPos[i][1] = __sin(Angle) * Range * 0.92f * 0.5f + CenterY;
    }
}

void func_00218EA0(sceVu0FVECTOR *Stq, sceVu0FVECTOR *Xyz) {
    s32 i;

    for (i = 0; i < 64; i++) {
        Stq[i][0] = (Xyz[i][0] - 24.0f - 1728.0f) * 0.575f / 592.0f;
        Stq[i][1] = (Xyz[i][1] - 16.0f - 1936.0f) / 256.0f;
        Stq[i][2] = 1.0f;
    }
}

void TitleKumoDraw(void) {
    s32 il, iil, is, iis;
    s32 Kind0, Kind1, Kind2, Kind3;
    s32 Kind0_S, Kind1_S, Kind2_S, Kind3_S;
    s32 ind;
    s32 ActiveBuff;
    qword_uni *pEnd;
    u128 *pPacketBuff[2];
    qword_uni *pPacket;
    f32 il_f, iil_f, is_f, iis_f;
    f32 OffsetX, OffsetY;
    sceVu0FVECTOR L_VecF[162];
    sceVu0IVECTOR L_VecI[162];
    sceVu0FVECTOR L_VecF2[162];
    sceVu0IVECTOR L_VecI2[162];
    sceVu0FVECTOR S_VecF[162];
    sceVu0FVECTOR S_VecF2[162];
    sceVu0IVECTOR S_VecI[162];
    sceVu0IVECTOR S_VecI2[162];
    sceVu0FVECTOR S_Stq[162];
    sceVu0IVECTOR S_Rgba[162];
    sceVu0FMATRIX SkyMatrix;
    sceVu0FVECTOR clip;
    sceVu0FVECTOR sub;

    pEnd = (qword_uni *)0x70002300;
    SCE_GIF_CLEAR_TAG(pEnd);
    pEnd[0].u_u32[0] = 0x70000001;
    ind = 1;
    pEnd[ind].u_u64[0] = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    pEnd[ind].u_u64[1] = 0xF;

    ActiveBuff = 0;
    pPacketBuff[0] = (u128 *)0x70000000;
    pPacketBuff[1] = (u128 *)0x70001100;
    Scr.SrcZ = 500.0f;
    sceVu0ViewScreenMatrix(Scr.VsMtx, Scr.SrcZ, Scr.AspectX, Scr.AspectY, Scr.CenterX, Scr.CenterX, Scr.MinZ, Scr.MaxZ, Scr.NearZ, Scr.FarZ);
    FlushCache(0);
    pDma.Gif->chcr.TTE = 0;
    sceVu0UnitMatrix(SkyMatrix);
    sceVu0RotMatrix(SkyMatrix, SkyMatrix, SkyRot);
    sceVu0MulMatrix(SkyMatrix, SkyMatrix, GameGbl.wvm);
    sceVu0ScaleVectorXYZ(SkyMatrix[3], SkyMatrix[3], 0.0f);
    sceVu0MulMatrix(SkyMatrix, Scr.VsMtx, SkyMatrix);
    SETVEC(clip, 4095.0f, 4095.0f, 0.0f, 1048575.0f);
    SETVEC(sub, 128.0f, 0.0f, 0.0f, 0.016f);
    RegisterInit_EFF(SkyMatrix, &clip, 0x8000, 0xD0, &sub);

    KumoCnt += 0.0002f;
    if (KumoCnt > 2.0f) {
        KumoCnt -= 2.0f;
    }
    OffsetY = 0.0f;
    OffsetX = KumoCnt * 2.5;

    for (il = 0, il_f = -12800.0f; il < 9; il++, il_f += 3200.0f) {
        for (iil = 0, iil_f = -12800.0f; iil < 9; iil++, iil_f += 3200.0f) {
            ind = il * 9 + iil;
            SETVEC(L_VecF[ind], il_f, -820.0f, iil_f, 1.0f);
        }
    }
    // Retail passes L_VecF2 without initialising it. Only the first layer is tested below.
    RotTransPers_EFF((u128 *)L_VecI, (u128 *)L_VecI2, (u128 *)S_Rgba, (u128 *)S_Stq, (u128 *)L_VecF, (u128 *)L_VecF2, 81);

    for (il = 0; il < 8; il++) {
        for (iil = 0; iil < 8; iil++) {
            Kind0 = il * 9 + iil;
            Kind1 = il * 9 + (iil + 1);
            Kind2 = (il + 1) * 9 + iil;
            Kind3 = (il + 1) * 9 + (iil + 1);

            if (L_VecI[Kind0][3] && L_VecI[Kind1][3] && L_VecI[Kind2][3] && L_VecI[Kind3][3]) {
                continue;
            }
            for (is = 0, is_f = L_VecF[Kind0][0]; is < 9; is++, is_f += 400.0f) {
                for (iis = 0, iis_f = L_VecF[Kind0][2]; iis < 9; iis++, iis_f += 400.0f) {
                    ind = is * 9 + iis;
                    S_VecF[ind][0] = is_f;
                    S_VecF2[ind][0] = is_f;
                    S_VecF[ind][1] = -820.0f;
                    S_VecF2[ind][1] = -800.0f;
                    S_VecF[ind][2] = iis_f;
                    S_VecF2[ind][2] = iis_f;
                }
            }
            RotTransPers_EFF((u128 *)S_VecI, (u128 *)S_VecI2, (u128 *)S_Rgba, (u128 *)S_Stq, (u128 *)S_VecF, (u128 *)S_VecF2, 81);
            for (is = 0; is < 9; is++) {
                for (iis = 0; iis < 9; iis++) {
                    ind = is * 9 + iis;
                    S_Stq[ind][0] = iis * 0.125f + OffsetX;
                    S_Stq[ind][1] = is * 0.125f + OffsetY;
                    S_Stq[ind][2] = 1.0f;
                }
            }

            sceDmaSync(pDma.Gif, 0, 0);
            sceDmaSend(pDma.Gif, Kumo1GsEnv);
            sceDmaSync(pDma.Gif, 0, 0);
            for (is = 0; is < 8; is++) {
                for (iis = 0; iis < 8; iis++) {
                    Kind0_S = is * 9 + iis;
                    Kind1_S = Kind0_S + 1;
                    Kind2_S = (is + 1) * 9 + iis;
                    Kind3_S = Kind2_S + 1;

                    if (S_VecI[Kind0_S][3] || S_VecI[Kind1_S][3] || S_VecI[Kind2_S][3] || S_VecI[Kind3_S][3]) {
                        continue;
                    }

                    pPacket = (qword_uni *)pPacketBuff[ActiveBuff];
                    SCE_GIF_CLEAR_TAG(pPacket);
                    pPacket[0].u_u32[0] = 0x70000000 | 13;
                    ind = 1;
                    pPacket[ind].u_u64[0] = SCE_GIF_SET_TAG(1, 0, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 0, 1, 0), 0, 12);
                    pPacket[ind++].u_u64[1] = 0x512512512512;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind0_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind0_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI[Kind0_S];
                    pPacket[ind++].u_u32[2] = 3;
                    ind++; // Retail skips packet slot 5 in the first pass (0x002194D8-0x002194E4).
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind1_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind1_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI[Kind1_S];
                    pPacket[ind++].u_u32[2] = 3;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind2_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind2_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI[Kind2_S];
                    pPacket[ind++].u_u32[2] = 3;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind3_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind3_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI[Kind3_S];
                    pPacket[ind++].u_u32[2] = 3;

                    sceDmaSync(pDma.Gif, 0, 0);
                    sceDmaSend(pDma.Gif, (void *)((u32)pPacket | 0x80000000));
                    ActiveBuff = (ActiveBuff + 1) % 2;
                }
            }
            sceDmaSync(pDma.Gif, 0, 0);
            DmaSend_Mac(pDma.Gif, (u128 *)0xF0002300);

            sceDmaSync(pDma.Gif, 0, 0);
            sceDmaSend(pDma.Gif, Kumo2GsEnv);
            sceDmaSync(pDma.Gif, 0, 0);
            for (is = 0; is < 8; is++) {
                for (iis = 0; iis < 8; iis++) {
                    Kind0_S = is * 9 + iis;
                    Kind1_S = Kind0_S + 1;
                    Kind2_S = (is + 1) * 9 + iis;
                    Kind3_S = Kind2_S + 1;

                    if (S_VecI2[Kind0_S][3] || S_VecI2[Kind1_S][3] || S_VecI2[Kind2_S][3] || S_VecI2[Kind3_S][3]) {
                        continue;
                    }

                    pPacket = (qword_uni *)pPacketBuff[ActiveBuff];
                    SCE_GIF_CLEAR_TAG(pPacket);
                    pPacket[0].u_u32[0] = 0x70000000 | 13;
                    ind = 1;
                    pPacket[ind].u_u64[0] = SCE_GIF_SET_TAG(1, 0, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 0, 1, 0), 0, 12);
                    pPacket[ind++].u_u64[1] = 0x512512512512;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind0_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind0_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI2[Kind0_S];
                    pPacket[ind++].u_u32[2] = 4;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind1_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind1_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI2[Kind1_S];
                    pPacket[ind++].u_u32[2] = 4;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind2_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind2_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI2[Kind2_S];
                    pPacket[ind++].u_u32[2] = 4;
                    pPacket[ind++].u_u128 = *(u128 *)S_Stq[Kind3_S];
                    pPacket[ind++].u_u128 = *(u128 *)S_Rgba[Kind3_S];
                    pPacket[ind].u_u64[0] = *(u64 *)S_VecI2[Kind3_S];
                    pPacket[ind++].u_u32[2] = 4;

                    sceDmaSync(pDma.Gif, 0, 0);
                    sceDmaSend(pDma.Gif, (void *)((u32)pPacket | 0x80000000));
                    ActiveBuff = (ActiveBuff + 1) % 2;
                }
            }
            sceDmaSync(pDma.Gif, 0, 0);
            sceDmaSend(pDma.Gif, (u128 *)0xF0002300);
        }
    }
    sceDmaSync(pDma.Gif, 0, 0);

    pEnd = (qword_uni *)0x70002300;
    SCE_GIF_CLEAR_TAG(pEnd);
    pEnd[0].u_u32[0] = 0x70000001;
    ind = 1;
    pEnd[ind].u_u64[0] = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    pEnd[ind].u_u64[1] = 0xF;
    sceDmaSync(pDma.Gif, 0, 0);
    sceDmaSend(pDma.Gif, (u128 *)0xF0002300);
}
