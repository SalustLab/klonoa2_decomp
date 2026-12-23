#include "nakano/k_math.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/vu0mac.h"

void nkDrawSpotEff(nkGifPacket *pp) {
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(3, 0, 0, 0, 0, 1);
    pp->buf[pp->size++].ul64[1] = SCE_GIF_PACKED_AD;
    pp->buf[pp->size].ul64[1] = SCE_GS_TEX0_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_TEX0(0x1680, 10, SCE_GS_PSMCT32, 10, 8, 1, 0, 0, 0, 0, 0, 0);
    pp->buf[pp->size].ul64[1] = SCE_GS_ALPHA_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_ALPHA(0, 2, 0, 1, 0);
    pp->buf[pp->size].ul64[1] = SCE_GS_TEST_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_TEST(1, 4, 0, 0, 0, 1, 1, SCE_GS_ZGREATER);

    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(4, 1, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 1, 0, 0, 0, 1, 1, 0), 0, 3);
    pp->buf[pp->size++].ul64[1] = SCE_GS_UV | SCE_GS_RGBAQ << 4 | SCE_GS_XYZF2 << 8;
    pp->buf[pp->size].ul32[0] = 0;
    pp->buf[pp->size].ul32[1] = 0xE00;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 136;
    pp->buf[pp->size].ul32[1] = 136;
    pp->buf[pp->size].ul32[2] = 136;
    pp->buf[pp->size].ul32[3] = 64;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00;
    pp->buf[pp->size].ul32[1] = 0x8700;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = 0;
    pp->buf[pp->size].ul32[1] = 0;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 136;
    pp->buf[pp->size].ul32[1] = 136;
    pp->buf[pp->size].ul32[2] = 136;
    pp->buf[pp->size].ul32[3] = 64;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00;
    pp->buf[pp->size].ul32[1] = 0x7900;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = 0x2800;
    pp->buf[pp->size].ul32[1] = 0xE00;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 136;
    pp->buf[pp->size].ul32[1] = 136;
    pp->buf[pp->size].ul32[2] = 136;
    pp->buf[pp->size].ul32[3] = 64;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x9400;
    pp->buf[pp->size].ul32[1] = 0x8700;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = 0x2800;
    pp->buf[pp->size].ul32[1] = 0;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 136;
    pp->buf[pp->size].ul32[1] = 136;
    pp->buf[pp->size].ul32[2] = 136;
    pp->buf[pp->size].ul32[3] = 64;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x9400;
    pp->buf[pp->size].ul32[1] = 0x7900;
    pp->buf[pp->size].ul32[2] = 0xFFFFF;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
}

static void nkClearEffFR(nkGifPacket *pp) {
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(2, 0, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 1, 1, 0), 0, 2);
    pp->buf[pp->size++].ul64[1] = SCE_GS_RGBAQ | SCE_GS_XYZF2 << 4;
    pp->buf[pp->size].ul32[0] = 0;
    pp->buf[pp->size].ul32[1] = 0;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 32;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x6C00;
    pp->buf[pp->size].ul32[1] = 0x7900;
    pp->buf[pp->size].ul32[2] = 0xFFFFE;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;

    pp->buf[pp->size].ul32[0] = 0;
    pp->buf[pp->size].ul32[1] = 0;
    pp->buf[pp->size].ul32[2] = 0;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
    pp->buf[pp->size].ul32[0] = 0x9400;
    pp->buf[pp->size].ul32[1] = 0x8700;
    pp->buf[pp->size].ul32[2] = 0xFFFFE;
    pp->buf[pp->size].ul32[3] = 0;
    pp->size++;
}

static void DrawSpot(OBJWORK *objw) {
    nkGifPacket packet;
    nkGifPacket *pp;
    sceVu0FVECTOR v0;
    f32 rad;
    sceVu0IVECTOR vi0;
    sceVu0FMATRIX mat;
    s32 lp0;
    sceGsDrawEnv2 *env2;

    if ((GameGbl.fr - 1) & 1) {
        env2 = &GameGbl.db.draw12;
    } else {
        env2 = &GameGbl.db.draw02;
    }

    sceVu0UnitMatrix(mat);
    sceVu0TransMatrix(mat, mat, objw->posi);
    sceVu0MulMatrix(mat, GameGbl.wsm, mat);

    pp = &packet;
    pp->size = 0;
    pp->buf = nkSPR;
    pp->buf[pp->size].ul128 = 0;
    pp->size++;
    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(4, 0, 0, 0, 0, 1);
    pp->buf[pp->size++].ul64[1] = SCE_GIF_PACKED_AD;
    pp->buf[pp->size].ul64[1] = SCE_GS_TEST_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_TEST(0, 1, 0, 0, 0, 0, 1, SCE_GS_ZGREATER);
    pp->buf[pp->size].ul64[1] = SCE_GS_ALPHA_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_ALPHA(0, 2, 0, 1, 0);
    pp->buf[pp->size].ul64[1] = SCE_GS_ZBUF_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_ZBUF(0x8C, SCE_GS_PSMZ16S, 1);
    pp->buf[pp->size].ul64[1] = SCE_GS_FRAME_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_FRAME(0xB4, 10, SCE_GS_PSMCT32, 0);
    nkClearEffFR(pp);

    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(34, 0, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 0, 0, 1, 0, 1, 1, 0), 0, 2);
    pp->buf[pp->size++].ul64[1] = SCE_GS_RGBAQ | SCE_GS_XYZF2 << 4;
    v0[3] = 1.0f;
    v0[1] = 0.0f;
    for (lp0 = 0; lp0 <= 16; lp0++) {
        rad = -M_PIf + lp0 * M_TWOPIf / 16.0f;
        rad = nkRadMask(rad);
        v0[0] = _sin(rad) * 128.0f;
        v0[2] = _cos(rad) * 128.0f;
        sceVu0RotTransPers(vi0, mat, v0, 0);
        pp->buf[pp->size].ul32[0] = 8;
        pp->buf[pp->size].ul32[1] = 8;
        pp->buf[pp->size].ul32[2] = 8;
        pp->buf[pp->size].ul32[3] = 128;
        pp->size++;
        pp->buf[pp->size].ul32[0] = vi0[0];
        pp->buf[pp->size].ul32[1] = vi0[1];
        pp->buf[pp->size].ul32[2] = vi0[2];
        pp->buf[pp->size].ul32[3] = vi0[3];
        pp->size++;

        v0[1] += 256.0f;
        sceVu0RotTransPers(vi0, mat, v0, 0);
        pp->buf[pp->size].ul32[0] = 8;
        pp->buf[pp->size].ul32[1] = 8;
        pp->buf[pp->size].ul32[2] = 8;
        pp->buf[pp->size].ul32[3] = 128;
        pp->size++;
        pp->buf[pp->size].ul32[0] = vi0[0];
        pp->buf[pp->size].ul32[1] = vi0[1];
        pp->buf[pp->size].ul32[2] = vi0[2];
        pp->buf[pp->size].ul32[3] = vi0[3];
        pp->size++;
        v0[1] -= 256.0f;
    }

    pp->buf[pp->size].ul64[0] = SCE_GIF_SET_TAG(2, 1, 0, 0, 0, 1);
    pp->buf[pp->size++].ul64[1] = SCE_GIF_PACKED_AD;
    pp->buf[pp->size].ul64[1] = SCE_GS_ZBUF_2;
    pp->buf[pp->size++].ul64[0] = SCE_GS_SET_ZBUF(0x8C, SCE_GS_PSMZ16S, 0);
    pp->buf[pp->size].ul64[1] = SCE_GS_FRAME_2;
    pp->buf[pp->size++].ul64[0] = *(u64 *)&env2->frame2;
    nkDrawSpotEff(pp);

    pp->buf[0].ul32[0] = DMAend | (pp->size - 1);
    FlushCache(0);
    sceDmaSend(DmaChGIF, SPR_SRC(pp->buf));
    sceDmaSync(DmaChGIF, 0, 0);
}

static void ObjInit(OBJWORK *objw) {
    objw->dreff = DrawSpot;
    objw->bun0++;
    objw->freg0 = 0.0f;
}

static void ObjMain(OBJWORK *objw) {
    OBJWORK *klobj = GameGbl.klonoa;
    sceVu0FVECTOR vf;

    sceVu0CopyVector(objw->posi, klobj->posi);
    vf[0] = _sin(objw->freg0) * 64.0f;
    vf[2] = _cos(objw->freg0) * 64.0f;
    objw->freg0 += M_PI_180f;
    objw->freg0 = nkRadMask(objw->freg0);
    objw->posi[0] += vf[0];
    objw->posi[2] += vf[2];
    objw->posi[1] -= 160.0f;
}

static void (*ObjFuncTbl[])(OBJWORK *) = { ObjInit, ObjMain };

void ObjSpotLight(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void nkSetSpotLight(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 12;
}
