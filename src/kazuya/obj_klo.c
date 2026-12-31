#include "kazuya.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"
#include "take/sfxbios.h"

static s32 RTV_Now;
static sceVu0FMATRIX kzOKL_NormalLight;
static sceVu0FMATRIX kzOKL_LightColor;

void kzOKL_Init_Light(void) {
    static s32 dir[3][2] = {
        { -38, 17 }, { 155, 0 }, { 0, 0 }
    };
    static u8 col[4][4] = {
        { 84, 63, 31, 0 }, { 12, 22, 23, 0 }, { 0, 0, 0, 0 }, { 64, 64, 64, 0 }
    };
    sceVu0FVECTOR light[3];
    sceVu0FVECTOR color[4];
    s32 i;
    s32 j;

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
    sceVu0NormalLightMatrix(kzOKL_NormalLight, light[0], light[1], light[2]);
    sceVu0LightColorMatrix(kzOKL_LightColor, color[0], color[1], color[2], color[3]);
}

static sceVu0FVECTOR RTV_Buffer[65];

void kzOKL_Init_RTV_Buffer(RT_WRK *rtw, s16 rtn) {
    s32 i;
    sceVu0FVECTOR vct;
    ROUTE *mapr;

    SetRouteNo(rtw, rtn);
    RTV_Now = 32;
    SetMichinori(rtw, 0);
    GetMichiVec(rtw, RTV_Buffer[RTV_Now]);
    sceVu0CopyVector(vct, RTV_Buffer[RTV_Now]);
    for (i = 31; i >= 0; i--) {
        MichiMove(rtw, -0x1000);
        if (rtw->cnt >= 0) {
            GetMichiVec(rtw, vct);
        }
        sceVu0CopyVector(RTV_Buffer[i], vct);
    }
    SetMichinori(rtw, 0);
    sceVu0CopyVector(vct, RTV_Buffer[RTV_Now]);
    for (i = 33; i < 65; i++) {
        MichiMove(rtw, 0x1000);
        mapr = &rtw->rtp[rtw->plc];
        if ((rtw->cnt >> 12) <= mapr->co) {
            GetMichiVec(rtw, vct);
        }
        sceVu0CopyVector(RTV_Buffer[i], vct);
    }
    SetMichinori(rtw, 0);
}

void kzOKL_Renew_RTV_Buffer(RT_WRK *rtw) {
    s32 mcn = GetMichinori(rtw);
    s32 RTV_Top;
    s32 RTV_Prv;
    ROUTE *mapr;

    if (++RTV_Now >= 65) {
        RTV_Now -= 65;
    }
    RTV_Top = RTV_Now + 32;
    if (RTV_Top >= 65) {
        RTV_Top -= 65;
    }
    MichiMove(rtw, 0x20000);
    mapr = &rtw->rtp[rtw->plc];
    if ((rtw->cnt >> 12) <= mapr->co) {
        GetMichiVec(rtw, RTV_Buffer[RTV_Top]);
    } else {
        RTV_Prv = RTV_Top - 1;
        if (RTV_Prv < 0) {
            RTV_Prv += 65;
        }
        sceVu0CopyVector(RTV_Buffer[RTV_Top], RTV_Buffer[RTV_Prv]);
    }
    SetMichinori(rtw, mcn);
    MichiMove(rtw, 0x1000);
}

void kzOKL_Get_Rot(OBJWORK *objw) {
    sceVu0FVECTOR vct;
    s32 i;

    sceVu0CopyVector(vct, RTV_Buffer[0]);
    for (i = 1; i < 65; i++) {
        sceVu0AddVector(vct, vct, RTV_Buffer[i]);
    }
    sceVu0DivVector(vct, vct, 65.0f);
    GetMichiRotXY(vct, objw->rot);
}

void kzOKL_Draw(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj;

    OutLineEnvInit(GameGbl.fr, GameGbl.inter);
    sceVu0CopyMatrix(Scr.WvMtx, GameGbl.wvm);
    sceVu0CopyMatrix(Scr.VsMtx, GameGbl.vsm);
    sceVu0CopyMatrix(Scr.WsMtx, GameGbl.wsm);
    Vu0ProgTrans();
    pObj = model->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    pObj->Condition = 1;
    SetObjNormalLight(pObj, &kzOKL_NormalLight);
    SetObjLightColor(pObj, &kzOKL_LightColor);
    SETVEC(model->Rot, objw->rot[0], objw->rot[1], objw->rot[2], 0.0f);
    SETVEC(model->Trans, objw->posi[0], objw->posi[1], objw->posi[2], 0.0f);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 1);
    SetObjScale(pObj, model->Scale);
    ModelDraw(pObj);
}

void kzOKL_Init(OBJWORK *objw) {
    PsfxMODEL *model;
    SFXOBJ *pObj;
    s32 ret;

    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    objw->draw = kzOKL_Draw;
    kzOKL_Init_RTV_Buffer(&objw->rtw, 0);
    model->pObj = SetSfxObject(getBuff(0, 0, "host0:./dat/chr/kldata.bin", &ret));
    pObj = model->pObj;
    pObj->Condition = 1;
    model->ActNum = 11;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(model->Scale, 1.0f, 1.0f, 1.0f, 0.0f);
    kzOKL_Init_Light();
    objw->bun0++;
}

void kzOKL_Main(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj = model->pObj;

    MichiPosi(&objw->rtw, objw->posi);
    kzOKL_Get_Rot(objw);
    kzOKL_Renew_RTV_Buffer(&objw->rtw);
    if (PAD_TRG_CIRCLE(GameGbl.kpd[0])) {
        if (++model->ActNum >= 205) {
            model->ActNum = 1;
        }
        SetActIp(pObj, model->ActNum);
    }
}

static void (*kzObjectKLonoaFuncTbl[])(OBJWORK *) = {
    kzOKL_Init,
    kzOKL_Main
};

void kzOKL_Entry(OBJWORK *objw) {
    kzObjectKLonoaFuncTbl[objw->bun0](objw);
}

void kzOKL_Setup() {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw) {
        objw->stat0 = 8;
        objw->stat1 = 5;
        objw->bun0 = 0;
    }
}
