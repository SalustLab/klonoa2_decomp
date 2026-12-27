#include "okanoyo/okio.h"
#include "nakano/route.h"
#include <math.h>

typedef struct {
    ZAKO_BORN zgene;
    u8 unk10[6];
    s16 scale;
    u8 unk18[0x10];
    f32 ypos0;
    f32 ypos1;
    u8 unk30[6];
    s16 time;
    s16 id;
    u8 unk3A[0x16];
} GIMM_BASE14;

extern struct {
    u8 unk00[0x88];
    GIMM_BASE14 *gimm_base14;
    u8 unk8C[0x54];
} tekidata;

typedef struct {
    u8 unk00[0xA];
    s16 flag2;
    u8 unk0C[0x3C];
    OBJWORK *gmp;
    u8 unk4C[0x34];
    s32 id;
} BASE14_WORK;

extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale);
extern void OkDrawHrVpo(OBJWORK *objw);
extern void func_001C3288(OBJWORK *objw, sceVu0FVECTOR ang);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE14_WORK *zakow);
extern s32 OkDisappearChk(OBJWORK *objw);

// G_Base14
void func_001C71F0(OBJWORK *objw) {
    GIMM_BASE14 *gimv = &tekidata.gimm_base14[objw->option];
    BASE14_WORK *zakow = objw->work;
    sceVu0FVECTOR scale;

    if (!objw->bun0) {
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        zakow->flag2 = -1;
        objw->spd[1] = 0.0f;
        objw->prty = 0x81;
        SETVECTOR(scale, 1.0f, 1.0f, gimv->scale / 4096.0f, 1.0f);
        OkGimmInit(objw, 0, scale);
        GetMichiVec(&objw->rtw, objw->muki);
        objw->ang[1] = atan2(objw->muki[0], objw->muki[2]);
        NORMRAD(objw->ang[1]);
        OkVModelSet(objw, 0x888, OkDrawHrVpo, NULL);
        objw->bun0 = 1;
        objw->freg1 = gimv->ypos1 - gimv->ypos0;
        objw->freg2 = -1.0f;
        zakow->id = gimv->id;
    }

    OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
    GetMichiVec(&objw->rtw, objw->muki);
    objw->ang[1] = atan2(objw->muki[0], objw->muki[2]);
    NORMRAD(objw->ang[1]);
    objw->ang[1] += zakow->gmp->rot[1];
    NORMRAD(objw->ang[1]);
    objw->reg3 = 0;
    objw->spd[1] = cosf(objw->freg2) * objw->freg1;
    objw->freg3 = objw->spd[1];
    objw->posi[1] += objw->spd[1];
    objw->freg2 = M_TWOPIf / gimv->time + objw->freg2;
    NORMRAD(objw->freg2);
    func_001C3288(objw, objw->ang);
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    OkDisappearChk(objw);
}
