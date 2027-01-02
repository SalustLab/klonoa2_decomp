#include "nakano/gimmick/gimsys.h"
#include "nakano/k_math.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"
#include "harada/hr_mapdr.h"
#include "hoshino/h_gamesnd.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "okanoyo/okzbios.h"

extern void nkObjPhInit(GIMWORK *gim);

static void VikingDrawObj(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0FMATRIX mat;

    sceVu0MulMatrix(mat, GameGbl.d_wsm, gim->hpo_mat);
    if (objw->reg1) {
        hrDrawVpoi(mat, (VPOINFO *)objw->reg1, 0);
    }
}

static void VikingObjInit(OBJWORK *objw) {
    GIMWORK *gim;

    objw->gimmick = (u32 *)GetGimWork();
    gim = (GIMWORK *)objw->gimmick;
    objw->draw = VikingDrawObj;
    objw->reg1 = (s32)hrget_vpoinfo(0);
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[1];
    MichiPosiXZ(&objw->rtw, objw->posi);
    GetMichiVec(&objw->rtw, objw->muki);
    objw->ang[1] = _atan2(objw->muki[0], objw->muki[2]) - M_PI_2f;
    objw->ang[1] = nkRadMask(objw->ang[1]);
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    objw->freg0 = M_PIf / 6.0f;
    objw->freg2 = M_PIf;
    objw->freg4 = M_PIf / 640.0f;
    objw->freg5 = 0.0f;
    objw->freg6 += M_PI_8f;
    objw->reg2 = 0;
    nkObjPhInit(gim);
    objw->bun0++;
}

static s32 nkBalloonHit(OBJWORK *objw) {
    OBJWORK *klobj = GameGbl.klonoa;
    OBJWORK *teki;
    sceVu0FVECTOR vf;
    s32 num = 0;
    f32 ang, height, ret, rad;

    while ((teki = OkGetOBJWORKD(2, 0, num, &num))) {
        if (teki->hitram & 1) {
            continue;
        }
        sceVu0SubVector(vf, teki->posi, objw->posi);
        ang = _atan2(vf[0], vf[2]) - objw->ang[1];
        ang = nkRadMask(ang);
        height = vf[1];
        ee_square_noreorder(vf, vf);
        ret = vf[0];
        rad = vf[2];
        ret = ee_sqrt_f0_transfer(ret + rad);
        rad = 160.0f;
        if (ret < rad) {
            if (height >= 0.0f && height < 50.0f) {
                teki->hitram |= 1;
                if (klobj->reg0 & 1) {
                    klobj->reg0 &= ~1;
                    return 0;
                }
                if (ang > 0.0f) {
                    return 1;
                }
                return -1;
            }
        }
    }
    return 0;
}

static void ObjMain(OBJWORK *objw) {
    HERO_WORK *herow = GameGbl.klonoa->work;
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    RT_WRK *rtw;
    s32 work;
    f32 y;

    work = nkBalloonHit(objw);
    if (work) {
        if (objw->reg3 >= 0) {
            objw->freg4 -= M_PIf / 200.0f;
        } else {
            objw->freg4 = -objw->freg4 - M_PIf / 300.0f;
        }
    }
    GetMichiVec(&objw->rtw, objw->muki);
    objw->freg0 += objw->freg4;
    if (objw->freg0 > M_PIf * 2.0f / 3.0f || objw->freg0 < M_PIf / 3.0f) {
        objw->freg4 *= 0.9992f;
    }
    if (objw->freg0 > M_PI_2f) {
        if (objw->reg2 < 0) {
            hSeKeyOn(0x4B04B000A09605L, objw->posi, 0);
        }
        objw->reg2 = 1;
        objw->freg4 -= M_PIf / 8000.0f;
    } else {
        if (objw->reg2 > 0) {
            hSeKeyOn(0x4B04B000A09605L, objw->posi, 0);
        }
        objw->reg2 = -1;
        objw->freg4 += M_PIf / 8000.0f;
    }
    if (objw->freg0 < 0.0f) {
        objw->freg0 = 0.0f;
        objw->freg4 = 0.0f;
    }
    if (objw->freg0 > M_PIf) {
        objw->freg0 = M_PIf;
        objw->freg4 = 0.0f;
    }
    objw->freg1 = _cos(objw->freg0);
    work = (s32)(objw->freg1 * 4096.0f * 273.0f * 0.5f);
    work += 0x24B000;
    rtw = &objw->rtw;
    objw->reg3 = work - GetMichinori(rtw);
    SetMichinori(rtw, work);
    objw->freg1 = _sin(objw->freg0);
    y = objw->freg1 * 320.0f + 240.0f - 320.0f;
    objw->freg3 = y - objw->posi[1];
    objw->posi[1] = y;
    if (herow->movebox == objw) {
        herow->gimspd = objw->reg3;
    }
    MichiPosiXZ(&objw->rtw, objw->posi);
    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0RotMatrixZ(gim->hpo_mat, gim->hpo_mat, objw->ang[2]);
    sceVu0RotMatrixX(gim->hpo_mat, gim->hpo_mat, objw->ang[0]);
    sceVu0RotMatrixY(gim->hpo_mat, gim->hpo_mat, objw->ang[1]);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[0], gim->hpo_mat[0], gim->scale[0]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[1], gim->hpo_mat[1], gim->scale[1]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[2], gim->hpo_mat[2], gim->scale[2]);
}

// The two dispatch slots at 0x003BC598 point to 0x00228B30 and 0x00228E00.
static void (*D_3BC598[])(OBJWORK *) = {
    VikingObjInit,
    ObjMain
};

void ObjGimViking(OBJWORK *objw) {
    D_3BC598[objw->bun0](objw);
}

void SetGimViking(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 6;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 1);
    SetMichinori(&objw->rtw, 0x24C000);
    objw->posi[1] = 240.0f;
}
