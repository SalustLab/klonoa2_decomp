#include "ht_bcommon.h"
#include "harada/hr_mapdr.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"

extern OBJWORK *htHitCheckBalloonCmn9(sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);

typedef struct {
    VPOINFO *vpo;
    VPOINFO *normal;
    VPOINFO *lit;
    s32 unk0C;
    s32 on_top;
    s32 prev_state;
    f32 brightness;
    f32 phase;
    u8 unk20[8];
    f32 speed;
    f32 gravity;
    f32 length;
    f32 width;
    u8 unk38[0x58];
    sceVu0FMATRIX nlm;
    sceVu0FMATRIX lcm;
} htYukaWork;

#define YUKA(objw) ((htYukaWork *)(objw)->work)

void htUgoYukaChg(OBJWORK *objw, s32 opt) {
    if (opt == 0) {
        YUKA(objw)->prev_state = objw->bun0;
        objw->bun0 = 7;
    } else {
        YUKA(objw)->prev_state = objw->bun0;
        objw->bun0 = 8;
    }
}

OBJWORK *htUgoYukaSet(sceVu0FVECTOR pos, sceVu0FVECTOR rot, s32 rt_now) {
    // The 0x80-byte local area is unused. nkSetLightNo receives matrices in the work.
    sceVu0FMATRIX nlm, lcm;
    OBJWORK *objw = htGetObjworkMem(0x400);

    if (!objw) {
        return NULL;
    }
    objw->stat0 = 7;
    objw->stat1 = 7;
    objw->bun0 = 1;
    objw->prty = 0x81;
    objw->reg0 = rt_now;
    objw->rot[0] = rot[0];
    objw->rot[1] = rot[1];
    objw->rot[2] = rot[2];
    YUKA(objw)->speed = 0.07f;
    YUKA(objw)->gravity = -0.6f;
    YUKA(objw)->length = 60.0f;
    YUKA(objw)->width = 30.0f;
    nkSetLightNo(YUKA(objw)->nlm, YUKA(objw)->lcm, 0, objw->posi);
    return objw;
}

static void htDrawGimm(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0FMATRIX mat;

    sceVu0MulMatrix(mat, GameGbl.wsm, gim->hpo_mat);
    hrDrawVpoi(mat, YUKA(objw)->vpo, 0);
}

static void htDrawGimmLt(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0FMATRIX mat, lcm;
    f32 brightness = YUKA(objw)->brightness;
    s32 i, j;
    f32 value;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            value = brightness * YUKA(objw)->lcm[i][j];
            if (value > 1.0f) {
                value = 1.0f;
            }
            if (value < 0.0f) {
                value = 0.0f;
            }
            lcm[i][j] = value;
        }
    }
    hrDrawVpoLt(YUKA(objw)->nlm, lcm);
    sceVu0MulMatrix(mat, GameGbl.wsm, gim->hpo_mat);
    hrDrawVpoi(mat, YUKA(objw)->vpo, 0);
}

void htDrawEffGimm(OBJWORK *objw) {
}

static s32 htUgoYukaHitCheck(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *hero;
    // At 0x00159340 the relative position is still stored before the movebox test.
    sceVu0FVECTOR pos, vec;

    vec[0] = klo->posi[0] - objw->posi[0];
    vec[1] = klo->posi[1] - objw->posi[1];
    vec[2] = klo->posi[2] - objw->posi[2];
    vec[3] = 1.0f;
    hero = klo->work;
    if (hero->movebox == objw) {
        hero->gimspd = 0;
        return 1;
    }
    return 0;
}

static void htUgoYukaCalcMatrix(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;

    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0RotMatrixZ(gim->hpo_mat, gim->hpo_mat, objw->rot[2]);
    sceVu0RotMatrixX(gim->hpo_mat, gim->hpo_mat, objw->rot[0]);
    sceVu0RotMatrixY(gim->hpo_mat, gim->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[0], gim->hpo_mat[0], gim->scale[0]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[1], gim->hpo_mat[1], gim->scale[1]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[2], gim->hpo_mat[2], gim->scale[2]);
}

static void htUgoYukaInit(OBJWORK *objw) {
    GIMWORK *gim;
    f32 x, z;

    objw->draw = htDrawGimm;
    gim = GetGimWork();
    objw->gimmick = (u32 *)gim;
    YUKA(objw)->normal = hrget_vpoinfo(0);
    YUKA(objw)->lit = hrget_vpoinfo(1);
    YUKA(objw)->vpo = YUKA(objw)->normal;
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[2];
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, objw->reg0);
    MichiPosi(&objw->rtw, objw->posi);
    gim->scale[0] = 1.0f;
    gim->scale[1] = 1.0f;
    gim->scale[2] = 1.0f;
    gim->scale[3] = 1.0f;
    objw->bun0++;
    objw->reg0 = 100;
    x = objw->posi[0];
    z = objw->posi[2];
    objw->freg1 = sqrtf(x * x + z * z);
    objw->freg0 = objw->posi[1];
    objw->spd[1] = -2.0f;
    YUKA(objw)->on_top = 0;
}

static void htUgoYukaMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR vec;

    if (htUgoYukaHitCheck(objw) == 1 && !YUKA(objw)->on_top) {
        YUKA(objw)->on_top = 1;
        objw->bun0 = 5;
    }
    if (((HERO_WORK *)klo->work)->yuka_hit == 0) {
        YUKA(objw)->on_top = 0;
    } else {
        YUKA(objw)->on_top = 1;
    }
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    if (htHitCheckBalloonCmn9(objw->posi, vec, YUKA(objw)->length, YUKA(objw)->width)) {
        objw->bun0 = 3;
    }
    htUgoYukaCalcMatrix(objw);
}

static void htUgoYukaBoundInit(OBJWORK *objw) {
    objw->spd[1] = 12.0f;
    YUKA(objw)->gravity = -1.0f;
    objw->freg4 = objw->spd[1];
    htUgoYukaHitCheck(objw);
    htUgoYukaCalcMatrix(objw);
    htSoundSEKeyOn(0xC80C804A0E211L, objw->posi, 0, NULL);
    objw->bun0++;
}

static void htUgoYukaBound(OBJWORK *objw) {
    objw->posi[1] += objw->spd[1];
    objw->freg4 = objw->spd[1];
    objw->spd[1] += YUKA(objw)->gravity;
    if (objw->posi[1] < objw->freg0) {
        objw->freg4 = 0.0f;
        objw->posi[1] = objw->freg0;
        objw->bun0 = 2;
    }
    htUgoYukaHitCheck(objw);
    htUgoYukaCalcMatrix(objw);
}

static void htUgoYukaBound2Init(OBJWORK *objw) {
    objw->spd[1] = 4.0f;
    YUKA(objw)->gravity = -0.6f;
    objw->freg4 = objw->spd[1];
    htUgoYukaHitCheck(objw);
    htUgoYukaCalcMatrix(objw);
    htSoundSEKeyOn(0xC80C804A0E210L, objw->posi, 0, NULL);
    objw->bun0++;
}

static void htUgoYukaChange1(OBJWORK *objw) {
    YUKA(objw)->vpo = YUKA(objw)->lit;
    objw->draw = htDrawGimmLt;
    objw->bun0 = YUKA(objw)->prev_state;
}

static void htUgoYukaChange2(OBJWORK *objw) {
    YUKA(objw)->vpo = YUKA(objw)->normal;
    objw->draw = htDrawGimm;
    objw->bun0 = YUKA(objw)->prev_state;
}

static void htUgoYukaEnd(OBJWORK *objw) {
    freemem(objw->gimmick);
    htDeleteObjwork(objw);
}

static void htUgoYukaNull(OBJWORK *objw) {
}

// Retail dispatch at 0x00337EF8 uses the same movement for both bounce strengths.
static void (*htBoss_GimmTbl[])(OBJWORK *) = {
    htUgoYukaNull, htUgoYukaInit, htUgoYukaMain, htUgoYukaBoundInit, htUgoYukaBound,
    htUgoYukaBound2Init, htUgoYukaBound, htUgoYukaChange1, htUgoYukaChange2, htUgoYukaEnd
};

void htBoss_Gimm(OBJWORK *objw) {
    if (YUKA(objw)->vpo == YUKA(objw)->lit) {
        YUKA(objw)->phase = htRotateRot(YUKA(objw)->phase, 0.0785398f);
        YUKA(objw)->brightness = (sinf(YUKA(objw)->phase) + 1.0f) * 4.0f + 0.5f;
    }
    htBoss_GimmTbl[objw->bun0](objw);
}
