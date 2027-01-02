#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/k_math.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/nkgf.h"
#include "nakano/objfunc.h"
#include "nakano/vu0mac.h"
#include "harada/hr_mapdr.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

extern void nkObjPhInit(GIMWORK *gim);

static void func_0021EE60(OBJWORK *objw) {
    sceVu0FMATRIX mat, nl, lc;
    PsfxMODEL *model;
    SFXOBJ *pObj;

    if (objw->gimmick) {
        nkSetLightNo(nl, lc, 3, NULL);
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixZ(mat, mat, objw->ang[2]);
        sceVu0RotMatrixY(mat, mat, objw->ang[1]);
        sceVu0RotMatrixX(mat, mat, objw->ang[0]);
        sceVu0MulMatrix(nl, nl, mat);
        sceVu0MulMatrix(lc, lc, mat);
        sceVu0TransMatrix(mat, mat, objw->posi);
        hrDrawVpoLt(nl, lc);
        sceVu0MulMatrix(mat, GameGbl.wsm, mat);
        if (objw->reg1) {
            hrDrawVpoi(mat, (VPOINFO *)objw->reg1, 0);
        }
    } else {
        model = objw->prim;
        pObj = model->pObj;
        if (pObj) {
            nkSetLightNo(nl, lc, 3, NULL);
            SetObjPause(pObj, GameGbl.pause_flag);
            SetObjClipFlag(pObj, 0);
            SetObjNormalLight(pObj, nl);
            SetObjLightColor(pObj, lc);
            SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
            SetObjScale(pObj, model->Scale);
            ModelDraw(pObj);
        }
    }
}

static void ObjInit(OBJWORK *objw) {
    GIMWORK *gim;
    PsfxMODEL *model;
    SFXOBJ *pObj;
    s32 flag;

    gim = GetGimWork();
    objw->gimmick = (u32 *)gim;
    objw->draw = func_0021EE60;
    objw->reg1 = (s32)hrget_vpoinfo(1);
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[1];
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    nkObjPhInit(gim);
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    flag = 0;
    switch (objw->reg3) {
        case 0:
            SETVEC(objw->posi, 292.11905f, -549.024f, 159.6208f, 1.0f);
            SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
            SETVEC(objw->muki, 351.2128f, -224.0f, 191.4416f, 1.0f);
            SETVEC(objw->rot, 0.0f, 0.0f, 0.0f, 1.0f);
            model->pObj = GetSfxObjectData(0x4A);
            model->ActNum = 2;
            flag = nkGfGet(1);
            break;
        case 1:
            SETVEC(objw->posi, -48.4688f, -549.0432f, 333.2688f, 1.0f);
            SETVEC(objw->ang, 0.0f, -1.1399982f, 0.0f, 1.0f);
            SETVEC(objw->muki, -59.7744f, -224.0f, 395.5088f, 1.0f);
            SETVEC(objw->rot, 0.0f, -1.2217302f, 0.0f, 1.0f);
            model->pObj = GetSfxObjectData(0x4A);
            model->ActNum = 3;
            flag = nkGfGet(2);
            break;
        case 2:
            SETVEC(objw->posi, 299.64f, -549.128f, -155.0f, 1.0f);
            SETVEC(objw->ang, 0.0f, 2.09991f, 0.0f, 1.0f);
            SETVEC(objw->muki, 357.2864f, -224.0f, -177.1664f, 1.0f);
            SETVEC(objw->rot, 0.0f, 0.9599309f, 0.0f, 1.0f);
            model->pObj = GetSfxObjectData(0x4C);
            model->ActNum = 2;
            flag = nkGfGet(1);
            break;
    }
    objw->ang[1] = nkRadMask(objw->ang[1]);
    pObj = model->pObj;
    SetAct(pObj, model->ActNum);
    pObj->Condition = 1;
    sceVu0CopyVector(model->Rot, objw->ang);
    sceVu0CopyVector(model->Trans, objw->posi);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    if (flag) {
        SetActCnt(model->pObj, GetActEndCnt(model->pObj) - 1.0f);
        objw->gimmick = NULL;
    }
    objw->bun0++;
}

static void func_0021F340(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    OBJWORK *trigger = (OBJWORK *)objw->reg2;
    sceVu0FVECTOR vf;
    f32 dist;
    f32 radius;

    if (gim) {
        sceVu0UnitMatrix(gim->hpo_mat);
        sceVu0RotMatrixZ(gim->hpo_mat, gim->hpo_mat, objw->rot[2]);
        sceVu0RotMatrixX(gim->hpo_mat, gim->hpo_mat, objw->rot[0]);
        sceVu0RotMatrixY(gim->hpo_mat, gim->hpo_mat, objw->rot[1]);
        sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->muki);
        sceVu0ScaleVectorXYZ(gim->hpo_mat[0], gim->hpo_mat[0], gim->scale[0]);
        sceVu0ScaleVectorXYZ(gim->hpo_mat[1], gim->hpo_mat[1], gim->scale[1]);
        sceVu0ScaleVectorXYZ(gim->hpo_mat[2], gim->hpo_mat[2], gim->scale[2]);
        sceVu0SubVector(vf, trigger->muki, objw->muki);
        ee_square_noreorder(vf, vf);
        dist = vf[0];
        radius = vf[2];
        dist = ee_sqrt(dist + radius);
        radius = 128.0f;
        if (dist < radius) {
            objw->gimmick = NULL;
            switch (objw->reg3) {
                case 0:
                    nkGfSetON(1);
                    break;
                case 1:
                    nkGfSetON(2);
                    break;
                case 2:
                    nkGfSetON(1);
                    break;
            }
            if (objw->reg3 < 2) {
                hSeKeyOn(0xC80C804A08E01L, objw->posi, 0);
            } else {
                hSeKeyOn(0xC80C804A0C404L, objw->posi, 0);
            }
        }
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    func_0021F340
};

void ObjGimBigRock(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimBigRock(OBJWORK *trigger, s32 id) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 19;
    objw->prty = 0x81;
    objw->reg2 = (s32)trigger;
    objw->reg3 = id;
}
