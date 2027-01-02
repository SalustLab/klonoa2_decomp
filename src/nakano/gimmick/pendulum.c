#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "harada/hr_mapdr.h"
#include "nakano/vu0mac.h"
#include "hoshino/h_gamesnd.h"

#include "nakano/k_math.h"
#include "okanoyo/okzbios.h"

extern void abSetEnemyBreak(OBJWORK *objw);
extern void SetGimBigRock(OBJWORK *objw, s32 no);

static void PendulumDraw(OBJWORK *objw) {
    sceVu0FMATRIX mat, nl, lc;
    sceVu0FVECTOR pos;

    nkSetLightNo(nl, lc, 0, NULL);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, objw->ang[1]);
    sceVu0RotMatrixX(mat, mat, objw->ang[0]);
    sceVu0RotMatrixY(mat, mat, -objw->ang[1]);
    sceVu0MulMatrix(nl, nl, mat);
    sceVu0MulMatrix(lc, lc, mat);
    sceVu0TransMatrix(mat, mat, objw->posi);
    SETVEC(pos, 0.0f, 416.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(objw->rot, mat, pos);
    SETVEC(pos, 0.0f, 480.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(objw->muki, mat, pos);
    hrDrawVpoLt(nl, lc);
    sceVu0MulMatrix(mat, GameGbl.wsm, mat);
    if (objw->reg1) {
        hrDrawVpoi(mat, (VPOINFO *)objw->reg1, 0);
    }
}

static void PendulumInit(OBJWORK *objw) {
    objw->draw = PendulumDraw;
    objw->reg1 = (s32)hrget_vpoinfo(0);
    SETVEC(objw->posi, 0.0f, -601.6f, 0.0f, 1.0f);
    objw->reg2 = 0;
    objw->reg3 = 0;
    objw->freg1 = 0.0f;
    objw->freg0 = 0.01f;
    objw->bun0++;
}

/* Pendulum's static nkBalloonHit at 0x00223810, called at 0x002239AC. */
static s32 nkBalloonHit_Pendulum(OBJWORK *objw, sceVu0FVECTOR posi) {
    sceVu0FVECTOR vec;
    s32 i;
    OBJWORK *bln;
    OBJWORK *klo = GameGbl.klonoa;
    f32 angle;
    f32 len;
    f32 radius;

    i = 0;
    while ((bln = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        if (bln->hitram & 1)
            continue;
        sceVu0SubVector(vec, bln->posi, posi);
        angle = _atan2(vec[0], vec[2]) - objw->ang[1];
        angle = nkRadMask(angle);
        ee_square_noreorder(vec, vec);
        len = vec[0];
        radius = vec[1];
        len = ee_sqrt(len + radius + vec[2]);
        radius = 80.0f;
        if (len < radius) {
            abSetEnemyBreak(bln);
            bln->hitram |= 1;
            if (klo->reg0 & 1) {
                klo->reg0 &= ~1;
                return 0;
            }
            objw->freg1 = -_atan2(bln->spd[0], bln->spd[2]);
            objw->freg1 = nkRadMask(objw->freg1);
            return 1;
        }
    }
    return 0;
}

static inline s32 PendulumSound(OBJWORK *objw) {
    if (objw->reg4 == 2) {
        return hSeKeyOn(0xC80C800A08E00L, objw->posi, 0);
    } else {
        return hSeKeyOn(0xC80C800A0C403L, objw->posi, 0);
    }
}

static void func_00223998(OBJWORK *objw) {
    f32 time;
    s32 se;

    if (nkBalloonHit_Pendulum(objw, objw->rot)) {
        objw->freg0 = 0.05f;
        objw->reg3 = 6;
        PendulumSound(objw);
    }
    time = objw->ang[0] * 30.0f;
    if (time > 1.0f || time < -1.0f) {
        objw->ang[1] += (objw->freg1 - objw->ang[1]) / time;
        objw->ang[1] = nkRadMask(objw->ang[1]);
    } else {
        objw->ang[1] = objw->freg1;
    }
    time = objw->reg3;
    if (objw->ang[0] > 0.0f) {
        objw->freg0 -= M_PIf / 3600.0f;
        if (objw->reg2 < 0 && objw->reg3 > 0) {
            se = PendulumSound(objw);
            hSeSetObjVol(se, time / 6.0f);
            objw->reg3--;
        }
        objw->reg2 = 1;
    } else if (objw->ang[0] < 0.0f) {
        objw->freg0 += M_PIf / 3600.0f;
        if (objw->reg2 > 0 && objw->reg3 > 0) {
            se = PendulumSound(objw);
            hSeSetObjVol(se, time / 6.0f);
            objw->reg3--;
        }
        objw->reg2 = -1;
    }
    objw->ang[0] += objw->freg0;
    objw->ang[0] = nkRadMask(objw->ang[0]);
    if (objw->freg0 > 0.01f) {
        objw->freg0 = objw->freg0 * 254.0f / 256.0f;
    }
}

// The two dispatch slots at 0x003BC4C0 point to 0x00223798 and 0x00223998.
static void (*Obj[])(OBJWORK *) = { PendulumInit, func_00223998 };

void ObjGimPendulum(OBJWORK *objw) {
    Obj[objw->bun0](objw);
}

void SetGimPendulum(s32 vision) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x12;
    objw->reg4 = vision >> 8;
    switch (objw->reg4) {
        case 2:
            SetGimBigRock(objw, 0);
            SetGimBigRock(objw, 1);
            break;
        case 12:
            SetGimBigRock(objw, 2);
            break;
    }
}
