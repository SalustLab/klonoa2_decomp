#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/gmiss.h"
#include "nakano/k_math.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

extern void nkObjPhInit(GIMWORK *gim);
extern void func_002C8780(sceVu0FVECTOR pos);

static void func_00228268(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj;
    sceVu0FVECTOR vf;
    sceVu0FMATRIX *nl, *lc;
    f32 work;

    if (!model->pObj)
        return;

    pObj = model->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    SetObjClipFlag(pObj, 0);
    ee_load_matrix(GameGbl.d_wsm);
    ee_project_vector_noreorder(vf, objw->posi);
    if (vf[3] < 144.0f)
        pObj->Condition = 1;
    else if (vf[3] < 512.0f)
        pObj->Condition = 2;
    else
        pObj->Condition = 4;

    nkSetLight2(&objw->rtw, objw->posi, &nl, &lc);
    SetObjNormalLight(pObj, nl);
    SetObjLightColor(pObj, lc);
    SETVEC(model->Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
    sceVu0CopyVector(model->Trans, objw->posi);
    work = _sin(objw->freg1);
    if (work < 0.0f)
        work = -work;
    SetSfxVariationClut(pObj, 1, 0, work);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
}

static void ObjInit(OBJWORK *objw) {
    GIMWORK *gim;
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->gimmick = (u32 *)GetGimWork();
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    gim = (GIMWORK *)objw->gimmick;
    objw->draw = NULL;
    if (objw->bun1 == 0) {
        model->pObj = GetSfxObjectData(0x315);
        pObj = model->pObj;
        pObj->Condition = 1;
        model->ActNum = 2;
        SetObjOutlineOff(pObj);
        SetAct(pObj, model->ActNum);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
        gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[1];
    } else {
        model->pObj = GetSfxObjectData(0x317);
        pObj = model->pObj;
        pObj->Condition = 1;
        model->ActNum = 2;
        SetObjOutlineOff(pObj);
        SetAct(pObj, model->ActNum);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
        gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[2];
    }
    MichiPosi(&objw->rtw, objw->posi);
    GetMichiVec(&objw->rtw, objw->muki);
    objw->ang[1] = _atan2(objw->muki[0], objw->muki[2]);
    objw->ang[1] = nkRadMask(objw->ang[1]);
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
    SETVEC(gim->scale, 7.0f * 0.15f, 7.0f * 0.15f, 7.0f * 0.15f, 1.0f);
    SETVEC(model->Scale, 7.0f, 7.0f, 7.0f, 0.0f);
    objw->reg1 = 0;
    objw->reg2 = -1;
    nkObjPhInit(gim);
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    GIMWORK *gim;
    f32 work;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *herow = klo->work;
    sceVu0FVECTOR vf;

    gim = (GIMWORK *)objw->gimmick;
    GetMichiVec(&objw->rtw, objw->muki);
    work = _atan2(objw->muki[0], objw->muki[2]) - objw->ang[1];
    work = nkRadMask(work);
    objw->ang[1] += work / 20.0f;
    objw->ang[1] = nkRadMask(objw->ang[1]);
    if (klo->posi[1] < -6800.0f && objw->reg1 == 0) {
        objw->reg1 = 1;
        objw->draw = func_00228268;
        if (objw->bun1 == 0) {
            if (objw->reg2 == -1) {
                objw->reg2 = hSeKeyOn((s32)0x89A0AF00, objw->posi, 0);
            }
            func_002C8780(objw->rot);
        }
    }
    if (objw->reg1 == 1) {
        objw->reg3 = -0x6000;
        objw->reg1 = 2;
    }
    if (objw->reg1 == 2 && objw->reg4 == 4 && (objw->rtw.mcn >> 12) < 0x28A0) {
        objw->reg3 += 0x100;
        if (objw->reg3 >= 0) {
            objw->reg3 = 0;
            objw->reg1 = 3;
        }
    }
    MichiMove(&objw->rtw, objw->reg3);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    if (herow->movebox == objw) {
        herow->gimspd = objw->reg3;
        if (objw->bun1 == 1) {
            nkKloNoLife(klo, herow);
        }
    }
    if (objw->bun1 == 1) {
        objw->freg1 += M_PIf / 60.0f;
        objw->freg1 = nkRadMask(objw->freg1);
    }
    MichiPosi(&objw->rtw, objw->posi);
    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0RotMatrixZ(gim->hpo_mat, gim->hpo_mat, objw->ang[2]);
    sceVu0RotMatrixX(gim->hpo_mat, gim->hpo_mat, objw->ang[0]);
    sceVu0RotMatrixY(gim->hpo_mat, gim->hpo_mat, objw->ang[1]);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->posi);
    SETVEC(vf, 0.0f, -272.0f, -130.0f, 1.0f);
    sceVu0ApplyMatrix(objw->rot, gim->hpo_mat, vf);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[0], gim->hpo_mat[0], gim->scale[0]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[1], gim->hpo_mat[1], gim->scale[1]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[2], gim->hpo_mat[2], gim->scale[2]);
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void ObjGimTrain(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimTrain() {
    OBJWORK *objw;
    s32 rtcnt;
    s32 i;
    f32 rad;

    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    objw->stat0 = 1;
    objw->stat1 = 5;
    objw->prty = 0x81;
    objw->reg4 = -1;
    SetRouteNo(&objw->rtw, 3);
    SetMichinori(&objw->rtw, 0x2CF0 << 12);
    objw->bun1 = 0;
    rtcnt = 0x2E40;
    rad = 0.0f;
    for (i = 0; i < 5; i++, rtcnt += 0x100) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        objw->stat0 = 1;
        objw->stat1 = 5;
        objw->prty = 0x81;
        objw->bun1 = 1;
        SetRouteNo(&objw->rtw, 3);
        SetMichinori(&objw->rtw, rtcnt << 12);
        objw->freg1 = rad;
        objw->reg4 = i;
        rad += M_5PI_3f;
        rad = nkRadMask(rad);
    }
}
