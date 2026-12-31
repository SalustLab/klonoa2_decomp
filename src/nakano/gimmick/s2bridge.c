#include "nakano/gimmick/gimsys.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

extern void func_002244F8(OBJWORK *objw);
extern void nkInitTatto(OBJWORK *objw);
extern s32 OkGetSwitchFlag2(s32 type, s32 id);
extern void nkTattoMain(OBJWORK *objw);

static OBJWORK objTatto;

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
