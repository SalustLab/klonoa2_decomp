#include "ht_bcommon.h"
#include "harada/hr_mapdr.h"
#include "nakano/camera.h"
#include "nakano/light.h"
#include "nakano/objfunc.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    VPOINFO *vpo;
    s32 i_pad02;
    s32 i_pad01;
    s32 i_pad00;
    sceVu0FVECTOR scale;
    sceVu0FMATRIX mtx;
} htButtobiData;

typedef struct {
    SFXOBJ *sfx_homing;
    s32 ppos_st;
    s32 draw_n;
    s32 draw_n_dd;
    VPOINFO *vpo;
    VPOINFO *v_pad02;
    VPOINFO *v_pad01;
    VPOINFO *v_pad00;
    sceVu0FVECTOR scale;
    sceVu0FMATRIX mat;
    htSndData se;
    sceVu0FVECTOR ppos[32];
} htHomingData;

// Fields shared by the ring and shock wave effects.
typedef struct {
    u8 pad00[0x10];
    sceVu0FVECTOR posi;
    union {
        f32 radius;
        f32 height;
    } size;
    s32 comm;
} htB2Effect;

typedef struct {
    htSndData se;
    htB2Effect *taka_ring_para;
    s32 taka_ring_uid;
} htCircleAttackData;

#define BUTTOBI(objw) ((htButtobiData *)(objw)->work)
#define HOMING(objw) ((htHomingData *)(objw)->work)
#define CIRCLE(objw) ((htCircleAttackData *)(objw)->work)

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void func_002C8978(OBJWORK *objw);
extern void htCalcRotTarget(sceVu0FVECTOR pos, sceVu0FVECTOR target, sceVu0FVECTOR rot);
extern void htCallAbEffectSmokeC2(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale, s32 life);
extern void htDrawCircle(sceVu0FVECTOR center, sceVu0FVECTOR rot, f32 radius, f32 width,
                         s32 tex, s32 div, s32 f_abe, s32 alpha);
extern OBJWORK *htCallAbEffectSmokeE2(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale, s32 life);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 taka_EffCreate(s32 type);
extern htB2Effect *taka_EffGetWork(s32 uid);

void htB2_EffSub(OBJWORK *objw);

static void htDrawModelB2(OBJWORK *objw) {
    sceVu0FMATRIX m;

    sceVu0MulMatrix(m, GameGbl.wsm, BUTTOBI(objw)->mtx);
    hrDrawVpoi(m, BUTTOBI(objw)->vpo, 0);
}

static void htDrawModelB3(OBJWORK *objw) {
    SFXOBJ *obj = (SFXOBJ *)objw->reg6;
    sceVu0FMATRIX nlm, lcm;
    sceVu0FVECTOR scale;

    SetObjCondition(obj, 1);
    scale[0] = objw->freg4;
    scale[1] = objw->freg4;
    scale[2] = objw->freg4;
    SetObjScale(obj, scale);
    SetBaseMatrix(obj, objw->rot, objw->posi, 5);
    nkSetLightNo(nlm, lcm, 0, objw->posi);
    SetObjNormalLight(obj, nlm);
    SetObjLightColor(obj, lcm);
    SetObjPause(obj, GameGbl.pause_flag);
    ModelDraw(obj);
}

void htB2_ArmorButtobiSet(OBJWORK *boss, s32 opt) {
    OBJWORK *objw;
    sceVu0FVECTOR tmp, tmp2, tmp3, vec;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return;

    objw->stat0 = 7;
    objw->stat1 = 6;
    objw->bun0 = 1;
    objw->bun1 = 0;
    tmp[0] = htGetRand() % 1000 - 500.0f;
    tmp[1] = 0.0f;
    tmp[2] = htGetRand() % 1000 - 500.0f;
    sceVu0Normalize(tmp3, tmp);
    tmp2[0] = objw->posi[0];
    tmp2[1] = 0.0f;
    tmp2[2] = objw->posi[2];
    sceVu0Normalize(tmp, tmp2);
    tmp[0] *= 1.5f;
    tmp[2] *= 1.5f;
    tmp[0] += tmp3[0];
    tmp[1] += tmp3[1];
    tmp[2] += tmp3[2];
    sceVu0Normalize(vec, tmp);
    objw->spd[0] = vec[0] * 3.0f;
    objw->spd[2] = vec[2] * 3.0f;
    objw->spd[1] = (htGetRand() % 1000) / 200.0f + 2.0f;
    objw->freg0 = 0.07f;
    objw->freg1 = M_PIf / ((htGetRand() % 1000) / 10.0f + 5.0f);
    objw->reg0 = 300;
    objw->reg1 = 3;
    if (opt != 0)
        BUTTOBI(objw)->vpo = hrget_vpoinfo(0);
    else
        BUTTOBI(objw)->vpo = hrget_vpoinfo(1);
    objw->reg7 = 0;
    BUTTOBI(objw)->scale[0] = 0.2f;
    BUTTOBI(objw)->scale[1] = 0.2f;
    BUTTOBI(objw)->scale[2] = 0.2f;
    objw->posi[0] = boss->posi[0] + objw->spd[0] * 2.0f;
    objw->posi[1] = boss->posi[1] + objw->spd[1] * 2.0f;
    objw->posi[2] = boss->posi[2] + objw->spd[2] * 2.0f;
    objw->draw = htDrawModelB2;
}

void htB2_ArmorButtobiSet2(sceVu0FVECTOR pos, SFXOBJ *sfx_obj, s32 tex) {
    OBJWORK *objw;
    sceVu0FVECTOR tmp, tmp2, tmp3, vec;

    objw = htGetObjworkMem(0);
    if (objw == NULL)
        return;

    objw->stat0 = 7;
    objw->stat1 = 6;
    objw->bun0 = 3;
    objw->bun1 = 0;
    tmp[0] = htGetRand() % 1000 - 500.0f;
    tmp[1] = 0.0f;
    tmp[2] = htGetRand() % 1000 - 500.0f;
    sceVu0Normalize(tmp3, tmp);
    tmp2[0] = objw->posi[0];
    tmp2[1] = 0.0f;
    tmp2[2] = objw->posi[2];
    sceVu0Normalize(tmp, tmp2);
    tmp[0] *= 1.5f;
    tmp[2] *= 1.5f;
    tmp[0] += tmp3[0];
    tmp[1] += tmp3[1];
    tmp[2] += tmp3[2];
    sceVu0Normalize(vec, tmp);
    objw->spd[0] = vec[0] * 6.0f;
    objw->spd[2] = vec[2] * 6.0f;
    objw->spd[1] = (htGetRand() % 1000) / 200.0f + 2.0f;
    objw->freg0 = 0.07f;
    objw->freg1 = M_PIf / ((htGetRand() % 1000) / 10.0f + 5.0f);
    objw->freg4 = 1.0f;
    objw->reg0 = 300;
    objw->reg1 = 3;
    objw->reg6 = (s32)sfx_obj;
    objw->posi[0] = pos[0] + objw->spd[0] * 2.0f;
    objw->posi[1] = pos[1] + objw->spd[1] * 2.0f;
    objw->posi[2] = pos[2] + objw->spd[2] * 2.0f;
    objw->reg7 = 1;
    objw->draw = htDrawModelB3;
}

static void htB2_ArmorButtobi(OBJWORK *objw) {
    f32 xx, zz, rr;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] -= 0.07f;
    objw->posi[1] -= objw->spd[1];
    objw->rot[0] = htRotateRot(objw->rot[0], objw->freg1);
    objw->rot[1] = htRotateRot(objw->rot[1], objw->freg1);

    xx = objw->posi[0];
    zz = objw->posi[2];
    rr = xx * xx + zz * zz;
    if (rr < 90000.0f && rr > 40000.0f) {
        if (objw->posi[1] > -70.0f) {
            objw->reg1--;
            objw->spd[1] = -objw->spd[1];
            if (objw->reg7 == 0) {
                htCallAbEffectSmokeC2(objw, objw->posi, 3, -0.5f, 1.5f, 60);
                objw->reg7 = 1;
            }
        }
    } else if (objw->posi[1] > 250.0f) {
        objw->bun0 = 2;
    }

    sceVu0UnitMatrix(BUTTOBI(objw)->mtx);
    sceVu0RotMatrixZ(BUTTOBI(objw)->mtx, BUTTOBI(objw)->mtx, objw->rot[2]);
    sceVu0RotMatrixX(BUTTOBI(objw)->mtx, BUTTOBI(objw)->mtx, objw->rot[0]);
    sceVu0RotMatrixY(BUTTOBI(objw)->mtx, BUTTOBI(objw)->mtx, objw->rot[1]);
    sceVu0TransMatrix(BUTTOBI(objw)->mtx, BUTTOBI(objw)->mtx, objw->posi);
    sceVu0ScaleVectorXYZ(BUTTOBI(objw)->mtx[0], BUTTOBI(objw)->mtx[0], BUTTOBI(objw)->scale[0]);
    sceVu0ScaleVectorXYZ(BUTTOBI(objw)->mtx[1], BUTTOBI(objw)->mtx[1], BUTTOBI(objw)->scale[1]);
    sceVu0ScaleVectorXYZ(BUTTOBI(objw)->mtx[2], BUTTOBI(objw)->mtx[2], BUTTOBI(objw)->scale[2]);
}

static void htB2_ArmorButtobiEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

static void htB2_ArmorButtobi2(OBJWORK *objw) {
    f32 xx, zz, rr;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] -= 0.07f;
    objw->posi[1] -= objw->spd[1];
    objw->rot[0] += objw->freg1;
    if (objw->rot[0] < -M_PIf)
        objw->rot[0] += M_TWOPIf;
    else if (objw->rot[0] > M_PIf)
        objw->rot[0] -= M_TWOPIf;
    objw->rot[1] += objw->freg1;
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += M_TWOPIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= M_TWOPIf;
    if (objw->reg7 == 1) {
        objw->rot[2] += M_PIf / 50.0f;
        if (objw->rot[2] < -M_PIf)
            objw->rot[2] += M_TWOPIf;
        else if (objw->rot[2] > M_PIf)
            objw->rot[2] -= M_TWOPIf;
    }
    objw->freg4 -= 0.01f;
    if (objw->freg4 < 0.1f)
        objw->freg4 = 0.1f;

    xx = objw->posi[0];
    zz = objw->posi[2];
    rr = xx * xx + zz * zz;
    if (rr < 90000.0f && rr > 40000.0f) {
        if (objw->posi[1] > -70.0f) {
            objw->reg1--;
            objw->spd[1] = -objw->spd[1];
            htCallAbEffectSmokeC2(objw, objw->posi, 3, -0.5f, 1.5f, 60);
        }
    } else if (objw->posi[1] > 0.0f) {
        objw->bun0 = 4;
    }
    if (objw->reg1 == 0)
        objw->bun0 = 4;
}

static void htB2_ArmorButtobiEnd2(OBJWORK *objw) {
    abSetEnemyBreak(objw);
    htDeleteObjwork(objw);
}

OBJWORK *htB2_CamControlSetGet(void) {
    OBJWORK *cam = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    if (cam == NULL)
        return NULL;
    InitObjWork(cam);
    cam->stat0 = 7;
    cam->stat1 = 6;
    cam->bun0 = 5;
    cam->bun1 = 0;
    cam->reg0 = 255;
    return cam;
}

void htB2_CamControlSet(OBJWORK *cam, s32 mode, s32 inter) {
    cam->reg0 = mode;
    cam->reg1 = inter;
    GameGbl.cam.mode = 6;
    CamGetPrm(cam->posi, cam->ang, cam->rot);
}

static void htB2_CamControl(OBJWORK *objw) {
    sceVu0FVECTOR vec, tmp;

    switch (objw->reg0) {
        case 255:
            break;
        case 0:
            if (objw->reg1-- == 0) {
                CamRelease(256.0f);
                CamSetFlwFlag(4);
                objw->reg0 = 255;
            }
            break;
        case 1:
            objw->ang[0] -= M_PIf / 1500.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= 1.5f;
            vec[2] *= 1.5f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] -= 1.0f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 120;
            }
            break;
        case 2:
            objw->ang[0] -= M_PIf / 1000.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= -1.0f;
            vec[2] *= -1.0f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] += 0.01f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 180;
            }
            break;
        case 3:
            objw->ang[0] += M_PIf / 1000.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            // Retail uses double precision for these two products.
            vec[0] *= 5.0;
            vec[2] *= 5.0;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] -= 0.1f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 50;
            }
            break;
        case 4:
            objw->ang[0] += M_PIf / 800.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= 2.0f;
            vec[2] *= 2.0f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] -= 1.0f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 100;
            }
            break;
        case 5:
            objw->ang[0] += M_PIf / 1000.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= 8.0f;
            vec[2] *= 8.0f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] -= 3.0f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 40;
            }
            break;
        case 6:
            objw->ang[0] -= M_PIf / 800.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            objw->posi[1] += 1.0f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 600;
            }
            break;
        case 7:
            objw->ang[0] -= M_PIf / 1200.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= -1.0f;
            vec[2] *= -1.0f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] += 0.05f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 10;
            }
            break;
        case 8:
            objw->ang[0] -= M_PIf / 1200.0f;
            if (objw->ang[0] < -M_PIf)
                objw->ang[0] += M_TWOPIf;
            else if (objw->ang[0] > M_PIf)
                objw->ang[0] -= M_TWOPIf;
            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(vec, tmp);
            vec[0] *= 3.0f;
            vec[2] *= 3.0f;
            objw->posi[0] += vec[0];
            objw->posi[2] += vec[2];
            objw->posi[1] -= 0.6f;
            CamExtCtrl(objw->posi, objw->ang, objw->rot);
            if (objw->reg1-- == 0) {
                objw->reg0 = 0;
                objw->reg1 = 100;
            }
            break;
    }
}

void htB2_BombSet(sceVu0FVECTOR pos) {
}

static void htB2_Bomb(OBJWORK *objw) {
}

static void htDrawHoming(OBJWORK *objw) {
    sceVu0FMATRIX m;

    sceVu0MulMatrix(m, GameGbl.wsm, HOMING(objw)->mat);
    hrDrawVpoi(m, HOMING(objw)->vpo, 0);
}

static void htDrawEffHoming(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    s32 i, index;
    f32 scale;

    SETVEC(c0, 128, 0, 0, 128);
    SETVEC(c1, 0, 0, 0, 0);
    scale = 25.0f;
    index = HOMING(objw)->ppos_st;
    for (i = 0; i < HOMING(objw)->draw_n; i += 4) {
        abDrawFlaer(HOMING(objw)->ppos[index], scale, c0, c1, -30.0f);
        scale -= 2.0f;
        index--;
        if (index < 0)
            index += 32;
    }
}

void htB2_HomingSet(OBJWORK *boss, sceVu0FVECTOR pos, sceVu0FVECTOR muki, s32 life,
                    s32 chase_interval, s32 chase_time, f32 chase, f32 spd) {
    OBJWORK *objw;
    sceVu0FVECTOR vec;
    sceVu0FMATRIX m;
    sceVu0FVECTOR offset;
    s32 i;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return;

    HOMING(objw)->vpo = hrget_vpoinfo(0);
    objw->stat0 = 7;
    objw->stat1 = 6;
    objw->bun0 = 7;
    objw->bun1 = 0;
    sceVu0Normalize(vec, muki);
    vec[0] *= spd;
    vec[2] *= spd;
    objw->spd[0] = vec[0];
    objw->spd[1] = -5.0f;
    objw->spd[2] = vec[2];
    objw->reg0 = life;
    objw->reg1 = chase_interval;
    objw->reg2 = chase_time;
    objw->reg3 = objw->reg0 - 15;
    objw->reg4 = (s32)htCallAbEffectSmokeE2(objw, objw->posi, 0, -1.0f, 2.0f, 60);
    objw->reg7 = (s32)boss;
    objw->freg0 = chase;
    objw->freg1 = spd;
    objw->freg2 = -5.0f;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];

    SETVEC(offset, 0.0f, -50.0f, 0.0f, 1.0f);
    HOMING(objw)->ppos_st = 0;
    for (i = 0; i < 32; i++) {
        sceVu0UnitMatrix(m);
        sceVu0RotMatrixZ(m, m, objw->rot[2]);
        sceVu0RotMatrixX(m, m, objw->rot[0]);
        sceVu0RotMatrixY(m, m, objw->rot[1]);
        sceVu0ApplyMatrix(offset, m, offset);
        HOMING(objw)->ppos[i][0] = objw->posi[0] + offset[0];
        HOMING(objw)->ppos[i][1] = objw->posi[1] + offset[1];
        HOMING(objw)->ppos[i][2] = objw->posi[2] + offset[2];
        HOMING(objw)->ppos[i][3] = 1.0f;
    }

    HOMING(objw)->draw_n = 12;
    HOMING(objw)->draw_n_dd = 1;
    objw->draw = htDrawHoming;
    objw->dreff = htDrawEffHoming;
    SETVEC(HOMING(objw)->scale, 0.125f, 0.125f, 0.125f, 0.125f);
    htSoundSEKeyOn(0x4B04B004A0DD03L, objw->posi, 0, NULL);
    htSoundSEKeyOn(0x4B04B001A0DD04L, objw->posi, 0, &HOMING(objw)->se);
}

static void htB2_Homing(OBJWORK *objw) {
    sceVu0FVECTOR muki, tmp, spd, old_pos;
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FMATRIX m;
    sceVu0FVECTOR offset;
    s32 index;

    old_pos[0] = objw->posi[0];
    old_pos[1] = objw->posi[1];
    old_pos[2] = objw->posi[2];
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    tmp[0] = klonoa->posi[0] - objw->posi[0];
    tmp[1] = klonoa->posi[1] - objw->posi[1];
    tmp[2] = klonoa->posi[2] - objw->posi[2];
    sceVu0Normalize(muki, tmp);
    if (objw->reg0 < objw->reg3 && objw->reg0 % objw->reg1 < objw->reg2) {
        sceVu0Normalize(spd, objw->spd);
        spd[0] += muki[0] * objw->freg0;
        spd[2] += muki[2] * objw->freg0;
        if (objw->freg2 > 0.0f) {
            spd[1] += muki[1] * objw->freg0 + objw->freg2;
            objw->freg2 += 0.05f;
        } else {
            spd[1] += muki[1] * objw->freg0;
        }
        sceVu0Normalize(objw->spd, spd);
        objw->spd[0] *= objw->freg1;
        objw->spd[1] *= objw->freg1;
        objw->spd[2] *= objw->freg1;
    }

    htCalcRotTarget(objw->posi, klonoa->posi, objw->rot);
    if (RayCrsJudgzNL(old_pos, objw->posi) != 65535.0f)
        objw->bun0 = 8;
    if (objw->reg0-- == 0)
        objw->bun0 = 8;
    if (objw->posi[1] > 0.0f)
        objw->bun0 = 8;
    if (klonoa->spd[1] > -20.0f && htHitCheckKlonoaMe(objw->posi, 20.0f))
        objw->bun0 = 8;

    if (HOMING(objw)->draw_n > 28) {
        if (htGetRand() % 3)
            HOMING(objw)->draw_n_dd = 1;
        else
            HOMING(objw)->draw_n_dd = -1;
    } else if (HOMING(objw)->draw_n < 12) {
        if (htGetRand() % 3)
            HOMING(objw)->draw_n_dd = -1;
        else
            HOMING(objw)->draw_n_dd = 1;
    }
    HOMING(objw)->draw_n += HOMING(objw)->draw_n_dd;
    if (HOMING(objw)->draw_n < 8)
        HOMING(objw)->draw_n = 8;
    if (HOMING(objw)->draw_n >= 32)
        HOMING(objw)->draw_n = 32;

    SETVEC(offset, 0.0f, -50.0f, 0.0f, 1.0f);
    index = HOMING(objw)->ppos_st;
    index++;
    if (index >= 32)
        index = 0;
    HOMING(objw)->ppos_st = index;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, objw->rot[2]);
    sceVu0RotMatrixX(m, m, objw->rot[0]);
    sceVu0RotMatrixY(m, m, objw->rot[1]);
    sceVu0ApplyMatrix(offset, m, offset);
    HOMING(objw)->ppos[index][0] = objw->posi[0] + offset[0];
    HOMING(objw)->ppos[index][1] = objw->posi[1] + offset[1];
    HOMING(objw)->ppos[index][2] = objw->posi[2] + offset[2];
    HOMING(objw)->ppos[index][3] = 1.0f;

    sceVu0UnitMatrix(HOMING(objw)->mat);
    sceVu0RotMatrixZ(HOMING(objw)->mat, HOMING(objw)->mat, objw->rot[2]);
    sceVu0RotMatrixX(HOMING(objw)->mat, HOMING(objw)->mat, objw->rot[0]);
    sceVu0RotMatrixY(HOMING(objw)->mat, HOMING(objw)->mat, objw->rot[1]);
    sceVu0TransMatrix(HOMING(objw)->mat, HOMING(objw)->mat, objw->posi);
    sceVu0ScaleVectorXYZ(HOMING(objw)->mat[0], HOMING(objw)->mat[0], HOMING(objw)->scale[0]);
    sceVu0ScaleVectorXYZ(HOMING(objw)->mat[1], HOMING(objw)->mat[1], HOMING(objw)->scale[1]);
    sceVu0ScaleVectorXYZ(HOMING(objw)->mat[2], HOMING(objw)->mat[2], HOMING(objw)->scale[2]);
}

static void htB2_HomingDel(OBJWORK *objw) {
    func_002C8978((OBJWORK *)objw->reg4);
    htCallAbEffectSmokeC2(objw, objw->posi, 10, 0.5f, 3.0f, 60);
    htSoundSEKeyOFF(&HOMING(objw)->se);
    htSoundSEKeyOn(0xC80C802A0DD07L, objw->posi, 0, NULL);
    EraseSfxObject(HOMING(objw)->sfx_homing);
    htDeleteObjwork(objw);
}

void htDeleteHoming(void) {
    OBJWORK *eff_obj;
    s32 num = 0;

    while ((eff_obj = OkGetOBJWORKD(7, 6, num, &num)) != NULL) {
        if (eff_obj->bun0 == 7)
            htB2_HomingDel(eff_obj);
    }
}

static void htB2_Smoke(OBJWORK *objw) {
}

static void htConPaticleDraw(OBJWORK *objw) {
}

void htB2_ConSet(OBJWORK *boss, s32 timer, s32 tex) {
}

void htB2_ConSet2(OBJWORK *boss, s32 timer, s32 tex) {
}

// Retail returns without setting a result.
static s32 htSearchCon(OBJWORK *objw) {
}

static void htConPaticleSet(OBJWORK *objw) {
}

static void htConPaticleMain(OBJWORK *objw) {
}

static void htDeleteConObj(OBJWORK *objw) {
}

static void htB2_Con(OBJWORK *objw) {
}

void htB2_CircleAttackSet(sceVu0FVECTOR pos, f32 start_len, f32 width, f32 spd, s32 timer, s32 tex, s32 div) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw == NULL)
        return;
    objw->reg4 = 128;
    objw->reg5 = div;
    objw->reg6 = tex;
    objw->reg7 = timer;
    objw->freg0 = start_len;
    objw->freg1 = width;
    objw->freg2 = spd;
    objw->stat0 = 7;
    objw->stat1 = 6;
    objw->bun0 = 11;
    objw->bun1 = 0;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    CIRCLE(objw)->taka_ring_uid = taka_EffCreate(3);
    CIRCLE(objw)->taka_ring_para = taka_EffGetWork(CIRCLE(objw)->taka_ring_uid);
    sceVu0CopyVector(CIRCLE(objw)->taka_ring_para->posi, objw->posi);
    CIRCLE(objw)->taka_ring_para->size.radius = objw->freg0;
}

void htDrawAttackCircle(OBJWORK *objw) {
    htDrawCircle(objw->posi, objw->rot, objw->freg0, objw->freg1, objw->reg6, 30, 1, 96);
}

static s32 htHitCheckCircle(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 xx, zz, rr;
    f32 len0, len1;
    s32 sign;

    xx = klonoa->posi[0] - objw->posi[0];
    zz = klonoa->posi[2] - objw->posi[2];
    rr = xx * xx + zz * zz;
    len0 = objw->freg0;
    len1 = len0 + objw->freg1;
    if (rr > len0 * len0 && rr < len1 * len1 && klonoa->posi[1] > objw->posi[1]) {
        // Retail subtracts one from the remainder, so sign cannot be positive.
        sign = htGetRand() % 2 - 1;
        if (sign > 0)
            klonoa->hitram |= 1;
        else
            klonoa->hitram |= 2;
        return 1;
    }
    return 0;
}

static void htB2_CircleAttack(OBJWORK *objw) {
    objw->freg0 += objw->freg2;
    htHitCheckCircle(objw);
    CIRCLE(objw)->taka_ring_para->size.radius = objw->freg0;
    if (objw->reg7 != 0)
        objw->reg7--;
    else if (objw->reg4-- == 0)
        objw->bun0++;
}

static void htB2_CircleAttackDel(OBJWORK *objw) {
    htB2Effect *ring = CIRCLE(objw)->taka_ring_para;

    if (ring != NULL)
        ring->comm = 1;
    htDeleteObjwork(objw);
}

OBJWORK *htB2_EffWaveAttackSet(OBJWORK *boss, OBJWORK *teff, s32 spd, s32 se_flg) {
    OBJWORK *objw = htGetObjworkMem(0x100);
    s32 mcn;

    if (objw == NULL)
        return NULL;
    objw->stat0 = 7;
    objw->stat1 = 6;
    objw->bun0 = 0;
    objw->bun1 = 0;
    objw->rtw.rtp = boss->rtw.rtp;
    mcn = GetMichinori(&boss->rtw);
    SetMichinori(&objw->rtw, mcn);
    objw->reg0 = spd;
    objw->reg1 = 0;
    objw->reg2 = 0;
    objw->reg3 = 0;
    objw->reg5 = (s32)teff;
    objw->reg7 = GetRouteLength(objw->rtw.rtp) << 12;
    objw->reg7 /= 2;
    htSoundSEKeyOn(0xC80C801A0DB0BL, objw->posi, 0, objw->work);
    return objw;
}

static void htB2_EffWaveAttack(OBJWORK *objw) {
    htB2_EffSub(objw);
}

static void (*ObjB2_EffTbl[])(OBJWORK *) = {
    htB2_EffWaveAttack,
    htB2_ArmorButtobi,
    htB2_ArmorButtobiEnd,
    htB2_ArmorButtobi2,
    htB2_ArmorButtobiEnd2,
    htB2_CamControl,
    htB2_Bomb,
    htB2_Homing,
    htB2_HomingDel,
    htB2_Smoke,
    htB2_Con,
    htB2_CircleAttack,
    htB2_CircleAttackDel,
};

void htB2_Eff(OBJWORK *objw) {
    ObjB2_EffTbl[objw->bun0](objw);
}

static void htB2_EffWaveAttackSubInit(OBJWORK *objw) {
    htB2Effect *eff;

    MichiPosi(&objw->rtw, objw->posi);
    objw->reg3 = taka_EffCreate(1);
    eff = taka_EffGetWork(objw->reg3);
    if (eff != NULL) {
        sceVu0CopyVector(eff->posi, objw->posi);
        eff->size.height = 100.0f;
    }
    objw->bun1++;
}

static void htB2_EffWaveAttackSubAction(OBJWORK *objw) {
    s32 w_spd;
    htB2Effect *eff;

    MichiMove(&objw->rtw, objw->reg0);
    MichiPosi(&objw->rtw, objw->posi);
    eff = taka_EffGetWork(objw->reg3);
    if (eff != NULL) {
        sceVu0CopyVector(eff->posi, objw->posi);
        eff->size.height = 100.0f;
    }
    w_spd = objw->reg0;
    w_spd = w_spd < 0 ? -w_spd : w_spd;
    objw->reg1 += w_spd;
    if (objw->reg1 > objw->reg7)
        objw->bun1++;
    objw->reg2++;
    htHitCheckKlonoaMe(objw->posi, 50.0f);
}

static void htB2_EffWaveAttackSubEnd(OBJWORK *objw) {
    htB2Effect *eff = taka_EffGetWork(objw->reg3);

    if (eff != NULL)
        eff->comm = 1;
    htSoundSEKeyOFF(objw->work);
    htDeleteObjwork(objw);
}

static void (*ObjB2_EffTblSub[])(OBJWORK *) = {
    htB2_EffWaveAttackSubInit,
    htB2_EffWaveAttackSubAction,
    htB2_EffWaveAttackSubEnd,
};

void htB2_EffSub(OBJWORK *objw) {
    ObjB2_EffTblSub[objw->bun1](objw);
}
