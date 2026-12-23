#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"
#include "take/sfxbios.h"

static sceVu0FMATRIX myuNormalLight;
static sceVu0FMATRIX myuLightColor;

void SmplMyuLightInit() {
    static s32 dir[3][2] = {
        { -38, 17 },
        { 155, 0 },
        { 0, 0 }
    };
    static u8 col[4][4] = {
        { 84, 63, 31, 0 },
        { 12, 22, 23, 0 },
        { 0, 0, 0, 0 },
        { 64, 64, 64, 0 }
    };
    sceVu0FVECTOR light[3];
    sceVu0FVECTOR color[4];
    s32 i, j;

    for (i = 0; i < 3; i++) {
        light[i][0] = sinf(M_TWOPIf * dir[i][0] / 360.0f);
        light[i][0] *= cosf(M_TWOPIf * dir[i][1] / 360.0f);
        light[i][2] = cosf(M_TWOPIf * dir[i][0] / 360.0f);
        light[i][2] *= cosf(M_TWOPIf * dir[i][1] / 360.0f);
        light[i][1] = sinf(M_TWOPIf * dir[i][1] / 360.0f);
        light[i][3] = 0.0f;
    }

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            color[i][j] = col[i][j] / 255.0f;
        }
    }

    sceVu0NormalLightMatrix(myuNormalLight, light[0], light[1], light[2]);
    sceVu0LightColorMatrix(myuLightColor, color[0], color[1], color[2], color[3]);
}

static void DrawObj(OBJWORK *objw) {
    SFXOBJ *pObj;
    PsfxMODEL *model = objw->prim;

    OutLineEnvInit(GameGbl.fr, GameGbl.inter);
    sceVu0CopyMatrix(Scr.WvMtx, GameGbl.wvm);
    sceVu0CopyMatrix(Scr.VsMtx, GameGbl.vsm);
    sceVu0CopyMatrix(Scr.WsMtx, GameGbl.wsm);
    Vu0ProgTrans();
    pObj = model->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    pObj->Condition = 1;
    SetObjNormalLight(pObj, myuNormalLight);
    SetObjLightColor(pObj, myuLightColor);
    SETVEC(model->Rot, 0.0f, 0.0f, 0.0f, 0.0f);
    SETVEC(model->Trans, 0.0f, 0.0f, -3600.0f, 0.0f);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
}

static void ObjInit(OBJWORK *objw) {
    PsfxMODEL *model = getmem(sizeof(PsfxMODEL));
    SFXOBJ *pObj;

    objw->prim = model;
    objw->draw = DrawObj;
    pObj = GetSfxObjectData(0x1C8);
    model->pObj = pObj;
    pObj->Condition = 1;
    model->ActNum = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(model->Scale, 1.0f, 1.0f, 1.0f, 0.0f);
    SmplMyuLightInit();
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj = model->pObj;

    if (GameGbl.kpd[0].trg & 0x20) {
        model->ActNum++;
        if (model->ActNum >= 16) {
            model->ActNum = 1;
        }
        SetActIp(pObj, model->ActNum);
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void SmplMyu(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetSmplMyu() {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 14;
}
