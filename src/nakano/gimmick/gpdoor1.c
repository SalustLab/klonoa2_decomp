#include "nakano/gimmick/gimsys.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

extern void func_00221830(OBJWORK *objw);

static void ObjInit(OBJWORK *objw) {
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->draw = func_00221830;
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    pObj = GetSfxObjectData(38);
    model->pObj = pObj;
    model->ActNum = 1;
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(objw->posi, 1066.3f, -447.9f, 1440.0f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
    objw->reg0 = 0;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 dist;

    if (!objw->reg0 && (GameGbl.kpd[0].lvl & 0x1000) && GetMichiNo(klo->rtw.rtp) == 4) {
        dist = 2526 - (klo->rtw.mcn >> 12);
        if (abs(dist) < 32 && ((HERO_WORK *)GameGbl.klonoa->work)->yuka_hit) {
            objw->reg0 = 1;
            hSeKeyOn((s32)0x84A09601, objw->posi, 0);
        }
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void ObjGimGpDoor1(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimGpDoor1(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 10;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
}
