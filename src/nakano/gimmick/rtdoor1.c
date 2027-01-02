#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/klmot.h"
#include "nakano/light.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

static void func_00224168(OBJWORK *objw) {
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

    nkSetLightNo(nl, lc, 0, NULL);
    SetObjNormalLight(pObj, &nl);
    SetObjLightColor(pObj, &lc);
    if (objw->reg0)
        nkCallMotion(pObj, &model->ActNum, 2);
    sceVu0CopyVector(model->Trans, objw->posi);
    sceVu0CopyVector(model->Rot, objw->rot);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
}

static void ObjInit(OBJWORK *objw) {
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->draw = func_00224168;
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    model->pObj = GetSfxObjectData(84);
    model->ActNum = 1;
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    SETVEC(objw->rot, 0.0f, M_PI_2f, 0.0f, 1.0f);
    pObj = model->pObj;
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(objw->posi, 176.0144f, -400.0f, 52.5568f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
    objw->reg0 = 0;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 dist;

    if (!objw->reg0 && (GameGbl.kpd[0].trg & 0x1000) && GetMichiNo(klo->rtw.rtp) == 2) {
        dist = 304 - (klo->rtw.mcn >> 12);
        if (abs(dist) < 32 && ((HERO_WORK *)GameGbl.klonoa->work)->yuka_hit) {
            objw->reg0 = 1;
        }
    }
}

static void (*D_3BC4D0[])(OBJWORK *) = { ObjInit, ObjMain };

void ObjGimRtDoor1(OBJWORK *objw) {
    D_3BC4D0[objw->bun0](objw);
}

void SetGimRtDoor1(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x18;
    objw->prty = 0x81;
}
