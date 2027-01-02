#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/klmot.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/route.h"
#include "nakano/objfunc.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

extern void nkDrawActTatto(OBJWORK *objw);
extern void func_0025FAE0(f32 *pos, f32 radius, s32 count);
extern void nkInitTatto(OBJWORK *objw);
extern s32 OkGetSwitchFlag2(s32 type, s32 id);
extern void nkTattoMain(OBJWORK *objw);

static OBJWORK objTatto;

static void func_002244F8(OBJWORK *objw) {
    sceVu0FVECTOR vf;
    OBJWORK *klo = GameGbl.klonoa;
    PsfxMODEL *models;
    sceVu0FMATRIX nlm, lcm;
    PsfxMODEL *model;
    SFXOBJ *pObj;
    f32 work;
    sceVu0FVECTOR projected;

    if (GetMichiNo(klo->rtw.rtp) == 2 && (klo->rtw.mcn < 0x500000 || klo->rtw.mcn > 0x8A2000))
        return;
    if (GetMichiNo(klo->rtw.rtp) == 6 && klo->rtw.mcn < 0x670000)
        return;

    models = (PsfxMODEL *)objw->work;
    nkSetLightNo(nlm, lcm, 5, NULL);
    if (objTatto.reg3 == 0) {
        model = &models[0];
        pObj = model->pObj;
        work = GetActCnt(pObj);
        if (!objw->reg0 && work == 1.0f)
            SetObjPause(pObj, 1);
        else
            SetObjPause(pObj, GameGbl.pause_flag);
    } else {
        SFXOBJ *pObj3;

        model = &models[1];
        pObj = model->pObj;
        SetObjPause(pObj, GameGbl.pause_flag);
        SETVEC(models[2].Rot, 0.0f, objw->ang[1], 0.0f, 1.0f);
        SETVEC(models[2].Trans, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
        pObj3 = models[2].pObj;
        SetObjClipFlag(pObj3, 0);
        SetObjNormalLight(pObj3, &nlm);
        SetObjLightColor(pObj3, &lcm);
        SETVEC(models[2].Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
        sceVu0CopyVector(models[2].Trans, objw->posi);
        SetBaseMatrix(pObj3, models[2].Rot, models[2].Trans, 1);
        SetObjScale(pObj3, models[2].Scale);
        ModelDraw(pObj3);
    }

    sceVu0CopyVector(vf, objw->posi);
    ee_load_matrix(GameGbl.d_wsm);
    ee_project_vector_noreorder(projected, objw->posi);
    if (projected[3] < 144.0f)
        pObj->Condition = 1;
    else if (projected[3] < 1000.0f)
        pObj->Condition = 1;
    else
        pObj->Condition = 4;
    SetObjClipFlag(pObj, 0);
    SetObjNormalLight(pObj, &nlm);
    SetObjLightColor(pObj, &lcm);
    if (GetActStopFlag(pObj) && objw->reg0 == 1)
        objw->reg0 = 2;
    if (objTatto.reg3 == 5) {
        sceVu0FVECTOR pos;

        nkCallMotion(models[1].pObj, &model->ActNum, 1);
        nkCallMotion(models[2].pObj, &model->ActNum, 2);
        objTatto.reg3++;
        sceVu0CopyVector(pos, objw->posi);
        pos[1] -= 96.0f;
        hSeKeyOn(0xC80C804A09606L, objw->posi, 0);
        func_0025FAE0(pos, 32.0f, 5);
    }
    SETVEC(model->Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
    sceVu0CopyVector(model->Trans, objw->posi);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
    nkDrawActTatto(&objTatto);
}

static void ObjInit(OBJWORK *objw) {
    GIMWORK *gim;
    PsfxMODEL *model;

    objw->gimmick = (u32 *)GetGimWork();
    gim = (GIMWORK *)objw->gimmick;
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[4];
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    SETVEC(objw->muki, 640.0f, -312.0f, 2288.0f, 1.0f);
    objw->draw = func_002244F8;
    objw->work = getmem(sizeof(PsfxMODEL) * 3);
    model = (PsfxMODEL *)objw->work;
    {
        SFXOBJ *pObj = GetSfxObjectData(70);
        model->pObj = pObj;
        model->ActNum = 2;
        pObj->Condition = 1;
        SetAct(pObj, model->ActNum);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    }
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);

    model++;
    {
        SFXOBJ *pObj = GetSfxObjectData(71);
        model->pObj = pObj;
        model->ActNum = 1;
        pObj->Condition = 1;
        SetAct(pObj, model->ActNum);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    }
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);

    model++;
    {
        SFXOBJ *pObj = GetSfxObjectData(36);
        model->pObj = pObj;
        model->ActNum = 1;
        pObj->Condition = 1;
        SetAct(pObj, model->ActNum);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    }
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);

    SETVEC(objw->posi, 613.3f, -213.1f, 2287.2f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
    nkInitTatto(&objTatto);
    objw->reg0 = 0;
    objw->reg1 = 0;
    if (OkGetSwitchFlag2(1, 1)) {
        objTatto.reg3 = 5;
        objw->reg0 = 3;
        model->ActNum = 2;
        SetAct(model->pObj, 2);
        SetActCnt(model->pObj, GetActEndCnt(model->pObj) - 1.0f);
        objw->reg0 = 1;
    }
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;

    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->muki);
    if (!objw->reg0 && OkGetSwitchFlag2(1, 1)) {
        hSeKeyOn((s32)0x84A09300, objw->posi, 0);
        objw->reg0 = 1;
    }
    if (objw->reg0 && objw->reg1 < 140) {
        objw->muki[1] += 0.9142857f;
        objw->reg1++;
    }
    objTatto.reg0 = objw->reg0;
    nkTattoMain(&objTatto);
}

static void (*D_3BC4D8[])(OBJWORK *) = { ObjInit, ObjMain };

void ObjGimS2Bridge(OBJWORK *objw) {
    D_3BC4D8[objw->bun0](objw);
}

void SetGimS2Bridge(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 8;
}
