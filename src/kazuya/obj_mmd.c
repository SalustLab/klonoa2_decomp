#include "kazuya/bios.h"
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"
#include "hoshino/h_gamesnd.h"
#include "kazuya/obj_wmp.h"

typedef struct {
    s32 outline;
    s32 obj_no;
    s32 chr_no;
    s32 act_basic;
    u64 se_no;
    s32 count;
    OBJWORK *objw;
    SFXOBJ *pObj;
    f32 *pos;
    f32 *rot;
    f32 *scale;
    f32 *Spos;
    f32 *Sscale;
    f32 *Dpos;
    f32 *Dscale;
} OBJ_MMD_INFO;

extern OBJ_MMD_INFO *MmdObjects[];
extern sceVu0FMATRIX kz_normal_light;
extern sceVu0FMATRIX kz_light_color;

void kzOMD_Set_Act(s32 obj_no, s32 act_no);
void kzOMD_Erase(s32 obj_no);

static sceVu0FMATRIX kzOMD_NormalLight;
static sceVu0FMATRIX LightColor;

void kzOMD_Init_Light(void) {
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
    sceVu0NormalLightMatrix(kzOMD_NormalLight, light[0], light[1], light[2]);
    sceVu0LightColorMatrix(LightColor, color[0], color[1], color[2], color[3]);
}

void kzOMD_Draw(OBJWORK *objw) {
    SFXOBJ *pObj;

    sceVu0CopyMatrix(Scr.WvMtx, GameGbl.wvm);
    sceVu0CopyMatrix(Scr.VsMtx, GameGbl.vsm);
    sceVu0CopyMatrix(Scr.WsMtx, GameGbl.wsm);
    pObj = ((PsfxMODEL *)objw->prim)->pObj;
    SetObjPause(pObj, GameGbl.pause_flag);
    pObj->Condition = 1;
    ModelDraw(pObj);
}

void kzOMD_Init(OBJWORK *objw) {
    OBJ_MMD_INFO *info = objw->work;
    OBJ_WMP_INFO *wmp = kzOWM_Get_Info(0);
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    objw->draw = kzOMD_Draw;
    model->pObj = GetSfxObjectData(info->chr_no);
    info->objw = objw;
    info->pObj = model->pObj;
    pObj = model->pObj;
    pObj->Condition = 1;
    kzOMD_Set_Act(info->obj_no, info->act_basic);
    if (!info->outline) {
        SetObjOutlineOff(pObj);
    }

    info->count = 0;
    COPYVECTOR(info->pos, wmp->pos);
    info->Spos[0] = info->pos[0] + 0.0f;
    info->Spos[1] = info->pos[1] + -50.0f;
    info->Spos[2] = info->pos[2] + 0.0f;
    info->Spos[3] = info->pos[3] + 0.0f;
    info->Dpos[0] = info->pos[0] + 50.0f;
    info->Dpos[1] = info->pos[1] + -100.0f;
    info->Dpos[2] = info->pos[2] + 0.0f;
    info->Dpos[3] = info->pos[3] + 0.0f;
    COPYVECTOR(info->scale, info->Sscale);

    COPYVECTOR(model->Trans, info->pos);
    COPYVECTOR(model->Rot, info->rot);
    COPYVECTOR(model->Scale, info->scale);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SetObjScale(pObj, model->Scale);
    hSeKeyOn(info->se_no, NULL, 0);
    hSeKeyOn(0xC80C81CA0EB02L, NULL, 0);
    objw->bun0++;
}

void kzOMD_Main(OBJWORK *objw) {
    PsfxMODEL *model = objw->prim;
    SFXOBJ *pObj = model->pObj;
    OBJ_MMD_INFO *info = objw->work;
    f32 t;
    f32 v;

    if (info->count < 10) {
        t = kz_Get_Coef_Intpl(info->count, 0, 10);
        sceVu0InterVectorXYZ(info->pos, info->Dpos, info->Spos, t);
        sceVu0InterVectorXYZ(info->scale, info->Dscale, info->Sscale, t);
    } else if (info->count <= 130) {
        t = kz_Get_Coef_Intpl(info->count, 10, 130);
        v = t * 5.0f;
        while (v > 1.0f) {
            v -= 2.0f;
        }
        v = _sin(v * M_PIf) * 0.2f;
        info->scale[0] = v + info->Dscale[0];
        info->scale[1] = v + info->Dscale[1];
        info->scale[2] = v + info->Dscale[2];
        info->scale[3] = info->Dscale[3] + 0.0f;

        v = t * 8.0f;
        while (v > 1.0f) {
            v -= 2.0f;
        }
        v = _sin(v * M_PIf) * M_PI_8f;
        info->rot[1] = v;
    } else {
        t = kz_Get_Coef_Intpl(info->count, 130, 140);
        sceVu0InterVectorXYZ(info->pos, info->Dpos, info->Spos, 1.0f - t);
        sceVu0InterVectorXYZ(info->scale, info->Dscale, info->Sscale, 1.0f - t);
    }

    COPYVECTOR(model->Trans, info->pos);
    COPYVECTOR(model->Rot, info->rot);
    COPYVECTOR(model->Scale, info->scale);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SetObjScale(pObj, model->Scale);
    SetObjNormalLight(pObj, &kz_normal_light);
    SetObjLightColor(pObj, &kz_light_color);
    if (++info->count >= 140) {
        kzOMD_Erase(info->obj_no);
    }
}

void (*kzObjectMmdollsFuncTbl[])(OBJWORK *) = {
    kzOMD_Init,
    kzOMD_Main
};

void kzOMD_Entry(OBJWORK *objw) {
    kzObjectMmdollsFuncTbl[objw->bun0](objw);
}

OBJ_MMD_INFO *kzOMD_Get_Info(s32 obj_no) {
    return MmdObjects[obj_no];
}

void kzOMD_Setup(s32 obj_no) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    if (objw != NULL) {
        objw->work = kzOMD_Get_Info(obj_no);
        objw->stat0 = 8;
        objw->stat1 = 4;
        objw->bun0 = 0;
    }
}

void kzOMD_Erase(s32 obj_no) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);

    EraseSfxObject(info->pObj);
    InitObjWork(info->objw);
}

void kzOMD_Set_Pos(s32 obj_no, sceVu0FVECTOR pos) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);

    info->pos[0] = pos[0];
    info->pos[1] = pos[1];
    info->pos[2] = pos[2];
}

void kzOMD_Set_Rot(s32 obj_no, sceVu0FVECTOR rot) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);

    info->rot[0] = rot[0];
    info->rot[1] = rot[1];
    info->rot[2] = rot[2];
}

void kzOMD_Set_Scale(s32 obj_no, sceVu0FVECTOR scale) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);

    info->scale[0] = scale[0];
    info->scale[1] = scale[1];
    info->scale[2] = scale[2];
}

void kzOMD_Set_Act(s32 obj_no, s32 act_no) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);
    PsfxMODEL *model = info->objw->prim;

    model->ActNum = act_no;
    SetAct(info->pObj, act_no);
}

void kzOMD_Set_ActIp(s32 obj_no, s32 act_no) {
    OBJ_MMD_INFO *info = kzOMD_Get_Info(obj_no);
    PsfxMODEL *model = info->objw->prim;

    model->ActNum = act_no;
    SetActIp(info->pObj, act_no);
}
