#include "take.h"
#include "take/object.h"
#include "take/motip.h"
#include "nakano/dma.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "okanoyo/okmain.h"
#include "take/effsub.h"

typedef struct {
    /* 0x000 */ u8 unk000[0x40];
    /* 0x040 */ qword_uni GsEnv[2][16];
    /* 0x240 */ s32 GsEnvInd[2];
    /* 0x248 */ s16 px[2];
    /* 0x24C */ s16 py[2];
    /* 0x250 */ s16 ph[2];
    /* 0x254 */ s16 pw[2];
    /* 0x258 */ f32 Scale[2];
    /* 0x260 */ f32 Range[6];
    /* 0x278 */ f32 Radius[31];
    /* 0x300 */ sceVu0FVECTOR Point[7]; // The last ring reads Point[6] with zero weight.
    /* 0x370 */ f32 RotSpd[6];
    /* 0x388 */ f32 Spin[2];
    /* 0x390 */ f32 Rot[6];
    /* 0x3A8 */ f32 Angle[2];
    /* 0x3B0 */ s16 Cnt[2];
    /* 0x3B4 */ s32 Index;
    /* 0x3C0 */ sceVu0FVECTOR SmokePos[128];
    /* 0xBC0 */ sceVu0FVECTOR SmokeVector[128];
    /* 0x13C0 */ s32 Smoke[128];
    /* 0x15C0 */ u64 SmokeTex0;
    /* 0x15C8 */ s16 SmokePx;
    /* 0x15CA */ s16 SmokePy;
    /* 0x15CC */ s16 SmokePh;
    /* 0x15CE */ s16 SmokePw;
} TORNADO;

typedef struct {
    u8 unk00[0x40];
    sceVu0FVECTOR Trans;
} TORNADOTRANS;

extern void DrawTornado(OBJWORK *objw);
static void TornadeEnvInit(TORNADO *pTr);

OBJWORK *SetTornado(void) {
    s32 i;
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    TORNADO *pTr;
    TORNADOTRANS *pTrans;
    f32 scale;

    InitObjWork(objw);
    objw->stat0 = 9;
    objw->dreff = DrawTornado;
    pTr = getmem(0x2000);
    pTrans = getmem(0x1000);
    objw->reg0 = (s32)pTr;
    objw->reg1 = (s32)pTrans;
    pTr->Scale[0] = 1.4f;
    pTr->Scale[1] = 1.7f;
    pTr->Cnt[0] = 0;
    pTr->Cnt[1] = 0;
    for (i = 0, scale = 0.0f; i < 6; i++) {
        pTr->Point[i][1] = scale * -120.0f;
        pTr->Point[i][3] = 1.0f;
        scale += 1.0f;
    }
    for (i = 0; i < 6; i++) {
        pTr->Range[i] = (rand() % 60) + 30.0f;
        pTr->RotSpd[i] = M_PI / (f32)((rand() % 200) + 100);
        pTr->Rot[i] = (f32)(rand() % 10) * (M_TWOPI / 10);
        if (pTr->Rot[i] > M_PI) {
            pTr->Rot[i] -= M_TWOPI;
        }
        if (pTr->Rot[i] < -M_PI) {
            pTr->Rot[i] += M_TWOPI;
        }
    }
    pTr->Range[0] = 5.0f;
    for (i = 0, scale = 1.0f; i < 31; i++) {
        pTr->Radius[i] = scale * 30.0f;
        scale *= 1.08f;
    }
    pTr->Spin[0] = M_PI / 7;
    pTr->Angle[0] = 0.0f;
    pTr->Spin[1] = M_PI / 5;
    pTr->Angle[1] = -M_PI / 2;
    TornadeEnvInit(pTr);
    pTr->Index = 0;
    for (i = 0; i < 128; i++) {
        pTr->Smoke[i] = 0;
    }
    return objw;
}

static void TornadeEnvInit(TORNADO *pTr) {
    s32 idx;
    u64 tex0;

    idx = abGetTexIndex(259);
    pTr->px[0] = texinfo[idx].px;
    pTr->py[0] = texinfo[idx].py;
    pTr->pw[0] = texinfo[idx].pw;
    pTr->ph[0] = texinfo[idx].ph;
    tex0 = texinfo[idx].tex0;

    pTr->GsEnvInd[0] = 2;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = (tex0 | (1L << GS_TEX0_TCC_O)) & ~(3L << GS_TEX0_TFX_O);
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_TEX0_2;
    pTr->GsEnvInd[0]++;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = SCE_GS_SET_CLAMP_2(3, 3, pTr->pw[0] - 1, pTr->px[0], pTr->ph[0] - 1, pTr->py[0]);
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_CLAMP_2;
    pTr->GsEnvInd[0]++;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = 0x20;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_TEX1_2;
    pTr->GsEnvInd[0]++;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = 0x5010D;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_TEST_2;
    pTr->GsEnvInd[0]++;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = 0x8000000044;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_ALPHA_2;
    pTr->GsEnvInd[0]++;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[0] = 0x3A00008C;
    pTr->GsEnv[0][pTr->GsEnvInd[0]].u_u64[1] = SCE_GS_ZBUF_2;
    pTr->GsEnvInd[0]++;

    pTr->GsEnv[0][0].u_u128 = 0;
    pTr->GsEnv[0][0].u_u32[0] = (pTr->GsEnvInd[0] - 1) | 0x70000000;
    pTr->GsEnv[0][1].u_u64[0] = SCE_GIF_SET_TAG(pTr->GsEnvInd[0] - 2, 1, 0, 0, 0, 1);
    pTr->GsEnv[0][1].u_u64[1] = SCE_GIF_PACKED_AD;

    idx = abGetTexIndex(258);
    pTr->px[1] = texinfo[idx].px;
    pTr->py[1] = texinfo[idx].py;
    pTr->pw[1] = texinfo[idx].pw;
    pTr->ph[1] = texinfo[idx].ph;
    tex0 = texinfo[idx].tex0;

    pTr->GsEnvInd[1] = 2;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = (tex0 | (1L << GS_TEX0_TCC_O)) & ~(3L << GS_TEX0_TFX_O);
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_TEX0_2;
    pTr->GsEnvInd[1]++;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = SCE_GS_SET_CLAMP_2(3, 3, pTr->pw[1] - 1, pTr->px[1], pTr->ph[1] - 1, pTr->py[1]);
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_CLAMP_2;
    pTr->GsEnvInd[1]++;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = 0x20;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_TEX1_2;
    pTr->GsEnvInd[1]++;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = 0x5010D;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_TEST_2;
    pTr->GsEnvInd[1]++;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = 0x8000000044;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_ALPHA_2;
    pTr->GsEnvInd[1]++;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[0] = 0x3A00008C;
    pTr->GsEnv[1][pTr->GsEnvInd[1]].u_u64[1] = SCE_GS_ZBUF_2;
    pTr->GsEnvInd[1]++;

    pTr->GsEnv[1][0].u_u128 = 0;
    pTr->GsEnv[1][0].u_u32[0] = (pTr->GsEnvInd[1] - 1) | 0x70000000;
    pTr->GsEnv[1][1].u_u64[0] = SCE_GIF_SET_TAG(pTr->GsEnvInd[1] - 2, 0, 0, 0, 0, 1);
    pTr->GsEnv[1][1].u_u64[1] = SCE_GIF_PACKED_AD;

    idx = abGetTexIndex(21);
    pTr->SmokePx = texinfo[idx].px;
    pTr->SmokePy = texinfo[idx].py;
    pTr->SmokePw = texinfo[idx].pw;
    pTr->SmokePh = texinfo[idx].ph;
    tex0 = texinfo[idx].tex0;
    tex0 = (tex0 | (1L << GS_TEX0_TCC_O)) & ~(3L << GS_TEX0_TFX_O);
    pTr->SmokeTex0 = tex0;
}

void DrawSmoke(u64 tex0, sceVu0IVECTOR *Xyz, s32 px, s32 py, s32 pw, s32 ph, s8 alpha);
void Bezier(sceVu0FVECTOR dst, sceVu0FVECTOR *point, s32 count, s32 n, f32 t);

// Each projected array spans 0x3450 bytes, with 0x1170 per layer and 0x90 per ring.
static sceVu0IVECTOR D_648BF0[3][31][9]; // XYZ
static sceVu0IVECTOR D_64C040[3][31][9]; // UV
// The packet index and pointer are shared with AlphaClear.
s32 D_3FBD1C = 0;
qword_uni *D_3FBD20 = NULL;

static inline void SendPacket(s32 eop) {
    sceDmaChan *gif;

    D_3FBD20[0].u_u128 = 0;
    D_3FBD20[0].u_u32[0] = 0x70000000 | (D_3FBD1C - 1);
    D_3FBD20[1].u_u64[0] = SCE_GIF_SET_TAG(D_3FBD1C - 2, eop, 0, 0, 0, 1);
    D_3FBD20[1].u_u64[1] = SCE_GIF_PACKED_AD;
    gif = pDma.Gif;
    while (*(vs32 *)&gif->chcr & D_CHCR_STR_M) {
    }
    gif->chcr.TTE = 0;
    gif->tadr = SPR_SRC(D_3FBD20);
    gif->qwc = 0;
    gif->chcr.MOD = 1;
    gif->chcr.STR = 1;
}

void DrawTornado(OBJWORK *objw) {
    sceVu0FMATRIX m;
    u128 *pPacketBuff[2];
    // The span between the curve at sp+0x50 and the vertex grid at sp+0x630
    // holds 94 vectors. Only the first 31 centres are accessed here.
    sceVu0FVECTOR Center[94];
    sceVu0FVECTOR Pos[3][31][9];
    sceVu0IVECTOR Col[2]; // Only the first colour is used before smokePos at sp+0x3AA0.
    sceVu0FVECTOR smokePos[4];
    sceVu0IVECTOR smokeXyz[4];
    sceVu0FVECTOR corners[4] = {
        { 96.0f, 96.0f, 0.0f, 0.0f },
        { 96.0f, -96.0f, 0.0f, 0.0f },
        { -96.0f, 96.0f, 0.0f, 0.0f },
        { -96.0f, -96.0f, 0.0f, 0.0f }
    };
    s32 ActiveBuff, i, j, k;
    s32 ind, clip;
    TORNADO *pTr = (TORNADO *)objw->reg0;
    TORNADOTRANS *pTrans = (TORNADOTRANS *)objw->reg1;
    qword_uni *pPacket, *pEnd;
    f32 t, a, r, angle;
    s16 v;

    pDma.Gif->chcr.TTE = 0;
    pEnd = (qword_uni *)0x70002300;
    pEnd->u_u128 = 0;
    pEnd->u_u32[0] = 0x70000001;
    ind = 1;
    pEnd[ind].u_u64[0] = SCE_GIF_SET_TAG(0, 1, 0, 0, 0, 1);
    pEnd[ind].u_u64[1] = 0xF;
    ActiveBuff = 0;
    pPacketBuff[0] = (u128 *)0x70000000;
    pPacketBuff[1] = (u128 *)0x70001100;

    sceVu0UnitMatrix(m);
    sceVu0TransMatrix(m, m, pTrans->Trans);
    sceVu0MulMatrix(m, Scr.WvMtx, m);
    sceVu0MulMatrix(m, Scr.VsMtx, m);
    for (i = 0; i < 6; i++) {
        pTr->Point[i][0] = __cos(pTr->Rot[i]) * pTr->Range[i];
        pTr->Point[i][2] = __sin(pTr->Rot[i]) * pTr->Range[i];
        if (!GameGbl.pause_flag) {
            pTr->Rot[i] += pTr->RotSpd[i];
            if (pTr->Rot[i] > M_PI) {
                pTr->Rot[i] -= M_TWOPI;
            }
            if (pTr->Rot[i] < -M_PI) {
                pTr->Rot[i] += M_TWOPI;
            }
        }
    }
    for (i = 0; i < 31; i++) {
        j = i / 6;
        t = (i % 6) / 6.0f;
        Bezier(Center[i], pTr->Point, 5, j, t);
        Center[i][1] = pTr->Point[j][1] * (1.0f - t) + pTr->Point[j + 1][1] * t;
        Center[i][3] = 1.0f;
    }
    if (!GameGbl.pause_flag) {
        for (i = 0; i < 2; i++) {
            pTr->Angle[i] += pTr->Spin[i];
            if (pTr->Angle[i] > M_PI) {
                pTr->Angle[i] -= M_TWOPI;
            }
            if (pTr->Angle[i] < -M_PI) {
                pTr->Angle[i] += M_TWOPI;
            }
        }
    }
    SETVEC(Col[0], 64, 64, 64, 72);
    pTr->Cnt[0] = (pTr->Cnt[0] - 2) % 0xFFFU % pTr->ph[0];
    pTr->Cnt[1] = (pTr->Cnt[1] - 1) % 0xFFFU % pTr->ph[1];
    if (!GameGbl.pause_flag) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 31; j++) {
                r = pTr->Radius[j] + rand() % 10;
                v = ((pTr->py[i] + pTr->ph[i] / 30 * j) << 4) + 8 + (pTr->Cnt[i] << 4);
                for (k = 0, a = 0.0f; k < 9; k++, a += 1.0f) {
                    angle = a * (f32)(M_PI / 4.0) + pTr->Angle[i];
                    if (angle > M_PI) {
                        angle -= (f32)M_TWOPI;
                    }
                    D_64C040[i][j][k][0] = (pTr->px[i] + k * 8) << 4;
                    D_64C040[i][j][k][1] = v;
                    Pos[i][j][k][0] = Center[j][0] + __cos(angle) * r * pTr->Scale[i];
                    Pos[i][j][k][1] = Center[j][1];
                    Pos[i][j][k][2] = Center[j][2] + __sin(angle) * r * pTr->Scale[i];
                    Pos[i][j][k][3] = 1.0f;
                    sceVu0RotTransPers(D_648BF0[i][j][k], m, Pos[i][j][k], 0);
                    if (D_648BF0[i][j][k][2] > 0xFFFFFFU || D_648BF0[i][j][k][0] < 0x63E0 || D_648BF0[i][j][k][0] > 0x9C20 ||
                        D_648BF0[i][j][k][1] < 0x76A0 || D_648BF0[i][j][k][1] > 0x8960) {
                        D_648BF0[i][j][k][3] = 0x8000;
                    } else {
                        D_648BF0[i][j][k][3] = 0;
                    }
                }
            }
        }
    }

    sceVu0MulMatrix(m, Scr.VsMtx, Scr.WvMtx);
    if (!GameGbl.pause_flag) {
        if (pTr->Smoke[pTr->Index] == 0) {
            sceVu0CopyVector(pTr->SmokePos[pTr->Index], pTrans->Trans);
            pTr->SmokePos[pTr->Index][0] += Pos[0][0][0][0] * 1.5f;
            pTr->SmokePos[pTr->Index][1] += Pos[0][0][0][1] * 1.5f;
            pTr->SmokePos[pTr->Index][2] += Pos[0][0][0][2] * 1.5f;
            pTr->SmokePos[pTr->Index][3] = 1.0f;
            pTr->SmokeVector[pTr->Index][0] = rand() % 5 - 2;
            pTr->SmokeVector[pTr->Index][1] = (-9.0f + rand() % 5) * 0.7f;
            pTr->SmokeVector[pTr->Index][2] = rand() % 5 - 2;
            pTr->SmokeVector[pTr->Index][3] = 0.0f;
            pTr->Smoke[pTr->Index] = 127;
        }
        pTr->Index = (pTr->Index + 1) % 128;
    }

    D_3FBD1C = 2;
    D_3FBD20 = (qword_uni *)0x70000000;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0x8000000044;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_ALPHA_2;
    D_3FBD1C++;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0x50003;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_TEST_2;
    D_3FBD1C++;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_CLAMP_2;
    D_3FBD1C++;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0x13A00008C;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_ZBUF_2;
    D_3FBD1C++;
    SendPacket(1);

    for (i = 0; i < 128; i++) {
        if (pTr->Smoke[i]) {
            if (!GameGbl.pause_flag) {
                sceVu0AddVector(pTr->SmokePos[i], pTr->SmokePos[i], pTr->SmokeVector[i]);
            }
            sceVu0AddVector(smokePos[0], corners[0], pTr->SmokePos[i]);
            sceVu0AddVector(smokePos[1], corners[1], pTr->SmokePos[i]);
            sceVu0AddVector(smokePos[2], corners[2], pTr->SmokePos[i]);
            sceVu0AddVector(smokePos[3], corners[3], pTr->SmokePos[i]);
            sceVu0RotTransPers(smokeXyz[0], m, smokePos[0], 0);
            sceVu0RotTransPers(smokeXyz[1], m, smokePos[1], 0);
            sceVu0RotTransPers(smokeXyz[2], m, smokePos[2], 0);
            sceVu0RotTransPers(smokeXyz[3], m, smokePos[3], 0);
            if (smokeXyz[0][2] <= 0xFFFFFFU && smokeXyz[0][0] >= 0x63E0 && smokeXyz[0][0] <= 0x9C20 &&
                smokeXyz[0][1] >= 0x76A0 && smokeXyz[0][1] <= 0x8960) {
                DrawSmoke(pTr->SmokeTex0, smokeXyz, pTr->SmokePx, pTr->SmokePy, pTr->SmokePw, pTr->SmokePh, pTr->Smoke[i]);
            }
            if (!GameGbl.pause_flag) {
                pTr->Smoke[i]--;
            }
        }
    }
    sceDmaSync(pDma.Gif, 0, 0);
    for (i = 0; i < 2; i++) {
        sceDmaSync(pDma.Gif, 0, 0);
        sceDmaSend(pDma.Gif, pTr->GsEnv[i]);
        for (j = 0; j < 30; j++) {
            pPacket = (qword_uni *)pPacketBuff[ActiveBuff];
            ActiveBuff = (ActiveBuff + 1) % 2;
            SCE_GIF_CLEAR_TAG(pPacket);
            pPacket[0].u_u32[0] = 0x70000000 | 55;
            pPacket[1].u_u64[0] = SCE_GIF_SET_TAG(18, 0, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 1, 1, 0), 0, 3);
            pPacket[1].u_u64[1] = SCE_GS_UV | SCE_GS_RGBAQ << 4 | SCE_GS_XYZF2 << 8;
            ind = 2;
            clip = 0;
            for (k = 0; k < 9; k++) {
                pPacket[ind++].u_u128 = *(u128 *)D_64C040[i][j][k];
                pPacket[ind++].u_u128 = *(u128 *)Col[0];
                pPacket[ind].u_u128 = *(u128 *)D_648BF0[i][j][k];
                if (D_648BF0[i][j][k][3]) {
                    clip = 3;
                }
                if (clip) {
                    clip--;
                    pPacket[ind].u_u32[3] = 0x8000;
                }
                ind++;
                pPacket[ind++].u_u128 = *(u128 *)D_64C040[i][j + 1][k];
                pPacket[ind++].u_u128 = *(u128 *)Col[0];
                pPacket[ind].u_u128 = *(u128 *)D_648BF0[i][j + 1][k];
                if (D_648BF0[i][j + 1][k][3]) {
                    clip = 3;
                }
                if (clip) {
                    clip--;
                    pPacket[ind].u_u32[3] = 0x8000;
                }
                ind++;
            }
            sceDmaSync(pDma.Gif, 0, 0);
            sceDmaSend(pDma.Gif, SPR_SRC(pPacket));
        }
        sceDmaSync(pDma.Gif, 0, 0);
        sceDmaSend(pDma.Gif, (void *)(0x70002300 | 0x80000000));
    }
}

void DrawSmoke(u64 tex0, sceVu0IVECTOR *Xyz, s32 px, s32 py, s32 pw, s32 ph, s8 alpha) {
    sceVu0IVECTOR uv[4];
    sceVu0IVECTOR rgba;
    qword_uni *spr;

    SETVEC(rgba, 0xE5, 0xDB, 0x8A, alpha);
    SETVEC(uv[0], (px << 4) + 8, (py << 4) + 8, 0, 0);
    SETVEC(uv[1], (px << 4) + 8, ((py + ph) << 4) + 8, 0, 0);
    SETVEC(uv[2], ((px + pw) << 4) + 8, (py << 4) + 8, 0, 0);
    SETVEC(uv[3], ((px + pw) << 4) + 8, ((py + ph) << 4) + 8, 0, 0);

    sceDmaSync(pDma.Gif, 0, 0);
    spr = (qword_uni *)0x70000000;
    spr->u_u128 = 0;
    spr->u_u32[0] = 0x70000000 | 11;
    ((qword_uni *)0x70000010)->u_u64[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 1, 0, 1, 1, 0), 0, 10);
    ((qword_uni *)0x70000010)->u_u64[1] = (u64)SCE_GIF_PACKED_AD | (u64)SCE_GS_RGBAQ << 4 \
        | (u64)SCE_GS_UV << 8 | (u64)SCE_GS_XYZF2 << 12 \
        | (u64)SCE_GS_UV << 16 | (u64)SCE_GS_XYZF2 << 20 \
        | (u64)SCE_GS_UV << 24 | (u64)SCE_GS_XYZF2 << 28 \
        | (u64)SCE_GS_UV << 32 | (u64)SCE_GS_XYZF2 << 36;
    ((qword_uni *)0x70000020)->u_u64[0] = tex0;
    ((qword_uni *)0x70000020)->u_u64[1] = SCE_GS_TEX0_2;
    ((qword_uni *)0x70000030)->u_u128 = ((qword_uni *)rgba)->u_u128;
    ((qword_uni *)0x70000040)->u_u128 = ((qword_uni *)uv[0])->u_u128;
    ((qword_uni *)0x70000050)->u_u128 = ((qword_uni *)Xyz[0])->u_u128;
    ((qword_uni *)0x70000060)->u_u128 = ((qword_uni *)uv[1])->u_u128;
    ((qword_uni *)0x70000070)->u_u128 = ((qword_uni *)Xyz[1])->u_u128;
    ((qword_uni *)0x70000080)->u_u128 = ((qword_uni *)uv[2])->u_u128;
    ((qword_uni *)0x70000090)->u_u128 = ((qword_uni *)Xyz[2])->u_u128;
    ((qword_uni *)0x700000A0)->u_u128 = ((qword_uni *)uv[3])->u_u128;
    ((qword_uni *)0x700000B0)->u_u128 = ((qword_uni *)Xyz[3])->u_u128;

    sceDmaSend(pDma.Gif, (void *)(0x70000000 | 0x80000000));
}

void Bezier(sceVu0FVECTOR dst, sceVu0FVECTOR *point, s32 count, s32 n, f32 t) {
    s32 i;
    s32 prev = n - 1;
    s32 end = n + 1;
    s32 next = n + 2;
    f32 p[4];
    f32 u;

    if (prev < 0) {
        prev = 0;
    }
    if (next >= count) {
        next = end;
    }
    for (i = 0; i < 3; i++) {
        p[0] = point[n][i];
        p[1] = (point[end][i] - point[prev][i]) / 6.0f + p[0];
        p[2] = point[end][i] - (point[next][i] - point[end][i]) / 6.0f;
        p[3] = point[end][i];
        u = 1.0f - t;
        dst[i] = u * u * u * p[0] + 3.0f * u * u * t * p[1] + 3.0f * u * t * t * p[2] + t * t * t * p[3];
    }
}

void SetTornadoTrans(OBJWORK *objw, sceVu0FVECTOR trans) {
    TORNADOTRANS *pTrans = (TORNADOTRANS *)objw->reg1;
    sceVu0CopyVector(pTrans->Trans, trans);
}

void AlphaClear(void) {
    sceVu0IVECTOR rgba;
    sceVu0IVECTOR xyz[4];
    qword_uni packet[64];
    qword_uni *pPacket;

    D_3FBD1C = 2;
    D_3FBD20 = (qword_uni *)0x70000000;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0x8000000068;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_ALPHA_2;
    D_3FBD1C++;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_TEST_2;
    D_3FBD1C++;
    D_3FBD20[D_3FBD1C].u_u64[0] = 0x13A00008C;
    D_3FBD20[D_3FBD1C].u_u64[1] = SCE_GS_ZBUF_2;
    D_3FBD1C++;
    SendPacket(1);

    SETVEC(xyz[0], 0x6C00, 0x7900, 1, 0);
    SETVEC(xyz[1], 0x6C00, 0x8700, 1, 0);
    SETVEC(xyz[2], 0x9400, 0x7900, 1, 0);
    SETVEC(xyz[3], 0x9400, 0x8700, 1, 0);
    SETVEC(rgba, 0, 0, 0, 0);

    pPacket = packet;
    packet[0].u_u128 = 0;
    packet[0].u_u32[0] = 0x70000000 | 6;
    packet[1].u_u64[0] = SCE_GIF_SET_TAG(1, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 0, 0, 0, 1, 0, 0, 1, 0), 0, 5);
    packet[1].u_u64[1] = SCE_GS_RGBAQ | SCE_GS_XYZF2 << 4 | SCE_GS_XYZF2 << 8 | SCE_GS_XYZF2 << 12 | SCE_GS_XYZF2 << 16;
    packet[2].u_u128 = *(u128 *)rgba;
    packet[3].u_u128 = *(u128 *)xyz[0];
    packet[4].u_u128 = *(u128 *)xyz[1];
    packet[5].u_u128 = *(u128 *)xyz[2];
    packet[6].u_u128 = *(u128 *)xyz[3];

    FlushCache(0);
    pDma.Gif->chcr.TTE = 0;
    sceDmaSend(pDma.Gif, pPacket);
    sceDmaSync(pDma.Gif, 0, 0);
}

void func_0021B558(OBJWORK *objw) {
    objw->stat0 = 0;
    freemem((TORNADO *)objw->reg0);
    freemem((TORNADOTRANS *)objw->reg1);
}
