#include "nakano/gimmick/gimsys.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

extern s32 OkGetSwitchFlag2(s32 type, s32 id);

static void DrawObj(OBJWORK *objw) {
    SFXOBJ *pObj;
    sceVu0FMATRIX nl, lc;
    PsfxMODEL *model;
    f32 work;
    OBJWORK *klo = GameGbl.klonoa;

    if (GetMichiNo(klo->rtw.rtp) != 2 && GetMichiNo(klo->rtw.rtp) != 5 && GetMichiNo(klo->rtw.rtp) != 9) {
        return;
    }
    if (GetMichiNo(klo->rtw.rtp) == 2 && (klo->rtw.mcn < 0x689000 || klo->rtw.mcn > 0xBFB000)) {
        return;
    }
    if (GetMichiNo(klo->rtw.rtp) == 5 && klo->rtw.mcn < 0xC30000) {
        return;
    }
    if (GetMichiNo(klo->rtw.rtp) == 9 && (klo->rtw.mcn < 0xA00000 || klo->rtw.mcn > 0x13D5000)) {
        return;
    }

    model = objw->prim;
    if (model->pObj != NULL) {
        pObj = model->pObj;
        work = GetActCnt(pObj);
        if (objw->reg0 == 0 && work == 1.0f) {
            SetObjPause(pObj, 1);
        } else {
            SetObjPause(pObj, GameGbl.pause_flag);
        }
        SetObjClipFlag(pObj, 0);
        nkSetLightNo(nl, lc, 5, NULL);
        SetObjNormalLight(pObj, nl);
        SetObjLightColor(pObj, lc);
        SETVEC(model->Rot, 0.0f, objw->ang[1], 0.0f, 0.0f);
        sceVu0CopyVector(model->Trans, objw->posi);
        SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
        SetObjScale(pObj, model->Scale);
        ModelDraw(pObj);
    }
}

static void ObjInit(OBJWORK *objw) {
    GIMWORK *gim;
    PsfxMODEL *model;
    SFXOBJ *pObj;

    gim = GetGimWork();
    objw->gimmick = (u32 *)gim;
    model = getmem(sizeof(PsfxMODEL));
    objw->prim = model;
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[2];
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    SETVEC(objw->muki, -389.9312f, 357.6f, -429.0624f, 1.0f);
    model->ActNum = 2;
    SETVEC(model->Rot, 0.0f, 0.0f, 0.0f, 0.0f);
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    pObj = GetSfxObjectData(0x45);
    model->pObj = pObj;
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    objw->reg0 = 0;
    if (OkGetSwitchFlag2(1, 0)) {
        SetActCnt(model->pObj, GetActEndCnt(model->pObj) - 1.0f);
        gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[3];
        SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
        SETVEC(objw->muki, -645.6768f, 512.0f, -376.9088f, 1.0f);
        objw->reg0 = 1;
    }
    objw->draw = DrawObj;
    objw->prty = 0x81;
    SETVEC(objw->posi, -646.4f, 448.8f, -377.0f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.20943949f, 0.0f, 1.0f);
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;

    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->muki);
    if (!objw->reg0 && OkGetSwitchFlag2(1, 0)) {
        gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[3];
        SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
        SETVEC(objw->muki, -645.6768f, 512.0f, -376.9088f, 1.0f);
        hSeKeyOn((s32)0x84A09301, NULL, 0);
        objw->reg0 = 1;
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void ObjGimBridgeB7(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimBridgeB7() {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 7;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
}
