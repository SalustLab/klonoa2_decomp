#include "take.h"
#include "take/object.h"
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
    /* 0x300 */ sceVu0FVECTOR Point[6];
    /* 0x360 */ u8 unk360[0x10];
    /* 0x370 */ f32 RotSpd[6];
    /* 0x388 */ f32 Spin[2];
    /* 0x390 */ f32 Rot[6];
    /* 0x3A8 */ f32 Angle[2];
    /* 0x3B0 */ s16 Cnt[2];
    /* 0x3B4 */ s32 Index;
    /* 0x3B8 */ u8 unk3B8[0x1008];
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
