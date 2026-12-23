#include "nakano/gimmick/gimsys.h"
#include "nakano/klmot.h"
#include "nakano/light.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

extern s32 OkgetSwitchID();

static void func_0021FAF0(OBJWORK *objw) {
    SFXOBJ *pObj;
    sceVu0FMATRIX *nl, *lc;
    PsfxMODEL *model = objw->prim;

    if (model->pObj != NULL) {
        pObj = model->pObj;
        SetObjPause(pObj, GameGbl.pause_flag);
        nkSetLight2(&objw->rtw, objw->posi, &nl, &lc);
        SetObjNormalLight(pObj, *nl);
        SetObjLightColor(pObj, *lc);
        if (objw->reg0) {
            nkCallMotion(pObj, &model->ActNum, 2);
        }
        SETVEC(model->Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
        sceVu0CopyVector(model->Trans, objw->posi);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
        SetObjScale(pObj, model->Scale);
        ModelDraw(pObj);
    }
}

static void ObjInit(OBJWORK *objw) {
    s32 act_no;
    PsfxMODEL *model;
    s32 chr_no;
    SFXOBJ *pObj;

    objw->gimmick = (u32 *)GetGimWork();
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    objw->draw = func_0021FAF0;
    switch (objw->bun1) {
        case 2:
            chr_no = 39;
            act_no = 1;
            SETVEC(objw->posi, -199.8f, -136.3f, -32.1f, 1.0f);
            SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
            break;
        case 4:
            chr_no = 40;
            act_no = 1;
            SETVEC(objw->posi, 661.7f, -135.3f, -1.1f, 1.0f);
            SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
            break;
        case 6:
            chr_no = 41;
            act_no = 1;
            SETVEC(objw->posi, 647.3f, -135.6f, -32.5f, 1.0f);
            SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
            break;
        case 8:
            chr_no = 42;
            act_no = 1;
            SETVEC(objw->posi, 497.0f, -135.6f, -7.0f, 1.0f);
            SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
            break;
    }
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    pObj = GetSfxObjectData(chr_no);
    model->pObj = pObj;
    model->ActNum = act_no;
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    objw->reg0 = 0;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    if (objw->reg0 == 0 && !(OkgetSwitchID() & 0xFF)) {
        objw->reg0 = 1;
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void ObjGimDoor04Pazzle(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimDoor04Pazzle(s32 vision) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 11;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
    objw->bun1 = vision - 0x400;
}
