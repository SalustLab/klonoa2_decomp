#include "kazuya.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"
#include "hoshino/h_gamesnd.h"
#include "nakano/route.h"
#include "kazuya/obj_wmp.h"

extern OBJ_WMP_INFO *WmpObjects[];
extern sceVu0FMATRIX kz_normal_light;
extern sceVu0FMATRIX kz_light_color;

void kzOWM_Set_Act(s32 obj_no, s32 act_no);
void kzOWM_Move(OBJ_WMP_INFO *info);
extern void kzOWM_Get_Rot_OnMove(RT_WRK *rtw, sceVu0FVECTOR rot);

static sceVu0FMATRIX kzOWM_NormalLight;
static sceVu0FMATRIX LightColor;

void func_00179638(void) {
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
    sceVu0NormalLightMatrix(kzOWM_NormalLight, light[0], light[1], light[2]);
    sceVu0LightColorMatrix(LightColor, color[0], color[1], color[2], color[3]);
}

void kzOWM_Draw(OBJWORK *objw) {
    SFXOBJ *pObj;

    sceVu0CopyMatrix(Scr.WvMtx, GameGbl.wvm);
    sceVu0CopyMatrix(Scr.VsMtx, GameGbl.vsm);
    sceVu0CopyMatrix(Scr.WsMtx, GameGbl.wsm);
    pObj = ((PsfxMODEL *)objw->prim)->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    pObj->Condition = 1;
    ModelDraw(pObj);
}

void kzOWM_Init(OBJWORK *objw) {
    OBJ_WMP_INFO *info = objw->work;
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    objw->draw = kzOWM_Draw;
    model->pObj = GetSfxObjectData(info->chr_no);
    info->objw = objw;
    info->pObj = model->pObj;
    pObj = model->pObj;
    pObj->Condition = 1;
    kzOWM_Set_Act(info->obj_no, info->act_basic);
    if (!info->outline) {
        SetObjOutlineOff(pObj);
    }
    COPYVECTOR(model->Trans, info->pos);
    COPYVECTOR(model->Rot, info->rot);
    COPYVECTOR(model->Scale, info->scale);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SetObjScale(pObj, model->Scale);
    objw->bun0++;
}

void kzOWM_Main(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    OBJ_WMP_INFO *info = objw->work;
    SFXOBJ *pObj = model->pObj;

    if (info->route_no >= 0) {
        kzOWM_Move(info);
    }
    COPYVECTOR(model->Trans, info->pos);
    COPYVECTOR(model->Rot, info->rot);
    COPYVECTOR(model->Scale, info->scale);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SetObjScale(pObj, model->Scale);
    SetObjNormalLight(pObj, &kz_normal_light);
    SetObjLightColor(pObj, &kz_light_color);
}

void (*kzObjectWorldmapFuncTbl[])(OBJWORK *) = {
    kzOWM_Init,
    kzOWM_Main
};

void kzOWM_Entry(OBJWORK *objw) {
    kzObjectWorldmapFuncTbl[objw->bun0](objw);
}

OBJ_WMP_INFO *kzOWM_Get_Info(s32 obj_no) {
    return WmpObjects[obj_no];
}

void kzOWM_Setup(s32 obj_no) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    if (objw != NULL) {
        objw->work = kzOWM_Get_Info(obj_no);
        objw->stat0 = 8;
        objw->stat1 = 3;
        objw->bun0 = 0;
    }
}

void kzOWM_Erase(s32 obj_no) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);

    EraseSfxObject(info->pObj);
    InitObjWork(info->objw);
}

void kzOWM_Set_Pos(s32 obj_no, sceVu0FVECTOR pos) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);

    info->pos[0] = pos[0];
    info->pos[1] = pos[1];
    info->pos[2] = pos[2];
}

void kzOWM_Set_Rot(s32 obj_no, sceVu0FVECTOR rot) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);

    info->rot[0] = rot[0];
    info->rot[1] = rot[1];
    info->rot[2] = rot[2];
}

void kzOWM_Set_Scale(s32 obj_no, sceVu0FVECTOR scale) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);

    info->scale[0] = scale[0];
    info->scale[1] = scale[1];
    info->scale[2] = scale[2];
}

void kzOWM_Set_Act(s32 obj_no, s32 act_no) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);
    PsfxMODEL *model = info->objw->prim;

    model->ActNum = act_no;
    SetAct(info->pObj, act_no);
}

void kzOWM_Set_ActIp(s32 obj_no, s32 act_no) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);
    PsfxMODEL *model = info->objw->prim;

    model->ActNum = act_no;
    SetActIp(info->pObj, act_no);
}

void kzOWM_Start_Move(s32 obj_no, s32 route_no, s32 move_spd) {
    OBJ_WMP_INFO *info = kzOWM_Get_Info(obj_no);
    RT_WRK *rtw = &info->objw->rtw;

    SetRouteNo(rtw, route_no);
    SetMichinori(rtw, 0);
    info->route_no = route_no;
    info->route_len = GetRouteLength(rtw->rtp) << 12;
    info->move_spd = move_spd;
}

void kzOWM_Move(OBJ_WMP_INFO *info) {
    RT_WRK *rtw = &info->objw->rtw;
    f32 cnt;

    MichiMove(rtw, info->move_spd);
    if (GetMichinori(rtw) >= info->route_len) {
        SetMichinori(rtw, info->route_len);
        info->route_no = -1;
    }
    MichiPosi(rtw, info->pos);
    kzOWM_Get_Rot_OnMove(rtw, info->rot);
    cnt = GetActCnt(info->pObj);
    if (cnt > 9.5f && cnt < 10.5f) {
        hSeKeyOn(0x4B04B018A10009L, NULL, 0);
    }
    if (cnt > 29.5f && cnt < 30.5f) {
        hSeKeyOn(0x4B04B018A10009L, NULL, 0);
    }
}

void kzOWM_Get_Rot_OnMove(RT_WRK *rtw, sceVu0FVECTOR rot) {
    sceVu0FVECTOR vec, target, prev, delta;
    s32 turn;
    f32 d;

    GetMichiVec(rtw, vec);
    GetMichiRotXY(vec, target);
    prev[0] = rot[0];
    prev[1] = rot[1];
    prev[2] = rot[2];
    prev[3] = rot[3];
    prev[1] += M_PIf;
    target[1] += M_PIf;
    if (prev[1] > target[1]) {
        delta[1] = prev[1] - target[1];
        turn = 0;
    } else {
        delta[1] = target[1] - prev[1];
        turn = 1;
    }
    if (delta[1] > M_PIf) {
        delta[1] = M_TWOPIf - delta[1];
        turn ^= 1;
    }
    d = delta[1];
    d = ee_sqrt(d);
    d -= ee_sqrt_a2_noreorder(M_PIf / 1024.0f);
    delta[1] = d;
    if (delta[1] < 0.0f) {
        delta[1] = 0.0f;
    } else {
        delta[1] *= delta[1];
    }
    if (turn) {
        rot[1] = target[1] - M_PIf - delta[1];
    } else {
        rot[1] = target[1] - M_PIf + delta[1];
    }
    if (rot[1] > M_PIf)
        rot[1] -= M_TWOPIf;
    if (rot[1] < -M_PIf)
        rot[1] += M_TWOPIf;
}
