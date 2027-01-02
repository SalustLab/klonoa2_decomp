#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/k_math.h"
#include "nakano/klmot.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"
#include "take/camera.h"
#include "take/motsys.h"
#include "take/object.h"

extern s32 OkGetSwitchFlag2(s32 type, s32 id);

typedef struct {
    s32 ModelDataIndex;
    u32 *DataBuffPtr;
    qword *ModelData;
    s32 MdlNum;
    s32 MotionNum;
    s32 ActNum;
    sceVu0FVECTOR Trans;
    sceVu0FVECTOR Rot;
    SFXOBJ *Obj;
    s32 old_muki;
    s32 wip_timer;
    f32 *NormalLight;
    f32 *LightColor;
} actMODEL;

static actMODEL actModel;

void nkDrawActTatto(OBJWORK *objw) {
    actMODEL *model = &actModel;
    OBJWORK *klo = GameGbl.klonoa;
    SFXOBJ *pObj;
    sceVu0FVECTOR vf;
    s32 route;

    if (objw->reg1 >= 500)
        return;
    route = GetMichiNo(klo->rtw.rtp);
    if (route != 4 && route != 5)
        return;
    if (!model->Obj)
        return;

    pObj = model->Obj;
    ee_load_matrix(GameGbl.d_wsm);
    ee_project_vector_noreorder(vf, objw->posi);
    if (vf[3] < 144.0f)
        pObj->Condition = 2;
    else if (vf[3] < 512.0f)
        pObj->Condition = 2;
    else
        pObj->Condition = 4;
    GetActiveSfx(pObj);
    if (objw->reg0 == 2)
        nkCallMotion(pObj, &model->ActNum, 5);
    else
        nkCallMotion(pObj, &model->ActNum, 7);
    sceVu0CopyVector(model->Trans, objw->posi);
    sceVu0CopyVector(model->Rot, objw->rot);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    ModelDraw(pObj);
}

void nkInitTatto(OBJWORK *objw) {
    actMODEL *model = &actModel;
    SFXOBJ *pObj;

    model->ModelDataIndex = 0;
    model->MdlNum = 0;
    model->MotionNum = 0;
    model->ActNum = 1;
    model->wip_timer = 0;
    SETVEC(model->Rot, 0.0f, 0.0f, 0.0f, 0.0f);
    SETVEC(model->Trans, 0.0f, 25.0f, 200.0f, 1.0f);
    pObj = GetSfxObjectData(12);
    model->Obj = pObj;
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    GetWsMtx();

    SetRouteNo(&objw->rtw, 4);
    SetMichinori(&objw->rtw, 0x610000);
    MichiPosiXZ(&objw->rtw, objw->posi);
    objw->posi[1] = -464.0f;
    GetMichiVec(&objw->rtw, objw->muki);
    objw->reg0 = 0;
    objw->reg1 = 0;
    objw->reg3 = 0;
    model->MdlNum++;
    objw->rot[1] = _atan2(objw->muki[0], objw->muki[2]) - M_PI_2f;
    objw->rot[1] = nkRadMask(objw->rot[1]);
    if (OkGetSwitchFlag2(1, 1)) {
        objw->reg1 = 1000;
    }
}

void nkTattoMain(OBJWORK *objw) {
    f32 work;

    GetMichiVec(&objw->rtw, objw->muki);
    if (objw->reg0 == 1) {
        objw->reg1++;
        if (objw->reg1 < 140) {
            objw->posi[1] += 0.9f;
        } else if (objw->reg1 == 140) {
            objw->spd[1] = -4.0f;
        } else if (objw->reg1 > 140) {
            work = _atan2(objw->muki[0], objw->muki[2]) + M_PIf;
            work -= objw->rot[1];
            work = nkRadMask(work);
            objw->rot[1] += work / 8.0f;
            objw->rot[1] = nkRadMask(objw->rot[1]);
            objw->posi[1] += objw->spd[1];
            objw->spd[1] += 0.2f;
            MichiMove(&objw->rtw, 0x2000);
        }
    } else if (objw->reg0 == 2) {
        objw->reg1++;
        if (objw->reg1 < 260) {
            MichiMove(&objw->rtw, 0x2000);
        } else if (objw->reg1 < 270) {
            objw->rot[1] += M_PIf / 20.0f;
            objw->rot[1] = nkRadMask(objw->rot[1]);
        } else if (objw->reg1 == 270) {
            objw->spd[1] = -3.0f;
            if (objw->reg3 == 0) {
                objw->reg3 = 5;
            }
        } else if (objw->reg1 < 332) {
            objw->posi[1] += objw->spd[1];
            objw->spd[1] += 0.2f;
            if (objw->spd[1] > 3.0f) {
                objw->spd[1] = -3.0f;
            }
        } else if (objw->reg1 < 500) {
            work = _atan2(objw->muki[0], objw->muki[2]) + M_PIf;
            work -= objw->rot[1];
            work = nkRadMask(work);
            objw->rot[1] += work / 8.0f;
            objw->rot[1] = nkRadMask(objw->rot[1]);
            MichiMove(&objw->rtw, 0x2000);
            objw->rot[1] = _atan2(objw->muki[0], objw->muki[2]) + M_PIf;
            objw->rot[1] = nkRadMask(objw->rot[1]);
        }
    }
    MichiPosiXZ(&objw->rtw, objw->posi);
}
