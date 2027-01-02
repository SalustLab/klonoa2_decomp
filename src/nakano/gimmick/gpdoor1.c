#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/klmot.h"
#include "nakano/light.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

static void func_00221830(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj;
    sceVu0FMATRIX nl, lc;
    sceVu0FVECTOR vf;

    if (!model->pObj)
        return;

    pObj = model->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    SetObjClipFlag(pObj, 0);
    ee_load_matrix(GameGbl.d_wsm);
    ee_project_vector_noreorder(vf, objw->posi);
    if (vf[3] < 144.0f)
        pObj->Condition = 1;
    else if (vf[3] < 1000.0f)
        pObj->Condition = 1;
    else
        pObj->Condition = 4;

    nkSetLightNo(nl, lc, 11, NULL);
    SetObjNormalLight(pObj, &nl);
    SetObjLightColor(pObj, &lc);
    if (objw->reg0)
        nkCallMotion(pObj, &model->ActNum, 2);
    SETVEC(model->Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
    sceVu0CopyVector(model->Trans, objw->posi);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
}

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
