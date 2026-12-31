#include "nakano/gimmick/gimsys.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

extern void func_002214A0(OBJWORK *objw);

static void ObjInit(OBJWORK *objw) {
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->draw = func_002214A0;
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    pObj = GetSfxObjectData(37);
    model->pObj = pObj;
    model->ActNum = 1;
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(objw->posi, 796.4f, -454.1f, 1759.6f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.6719516f, 0.0f, 1.0f);
    objw->reg0 = 0;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    OBJWORK *klobj = GameGbl.klonoa;

    if (!objw->reg0 && GetMichiNo(klobj->rtw.rtp) == 4 && klobj->rtw.mcn > 0x78E000) {
        objw->reg0 = 1;
        hSeKeyOn((s32)0x84A09600, objw->posi, 0);
    }
}

static void (*D_3BC3E0[])(OBJWORK *) = { ObjInit, ObjMain };

void ObjGimGpDoor0(OBJWORK *objw) {
    D_3BC3E0[objw->bun0](objw);
}

void SetGimGpDoor0(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 9;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
}
