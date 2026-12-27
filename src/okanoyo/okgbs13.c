#include "okanoyo/okgbs.h"
#include "okanoyo/okio.h"
#include "harada/hr_mapdr.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 type;
    s16 scale;
    s32 r;
    s32 time;
    s32 lim;
    s32 rotz1;
    s16 dcnt;
    s16 id;
    f32 ypos0;
    f32 ypos1;
    u32 target0;
    u32 target1;
    s32 wait;
    s32 swid;
    s32 mcnlim0;
    s32 mcnlim1;
    s32 mdl;
    s32 ytype;
} GIMM_BASE12;

extern struct {
    u8 unk00[0x80];
    GIMM_BASE12 *gimm_base12;
    u8 unk84[0x5C];
} tekidata;

typedef struct {
    u8 unk00[0x0A];
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    u8 unk10[0x70];
    s32 id;
    u8 unk84[0x1C];
    sceVu0FVECTOR pos;
    u8 unkB0[0x28];
    s32 michinori;
} BASE12_WORK;

extern s32 OkSetPosition(OBJWORK *objw);
extern void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale);
extern void func_001C3288(OBJWORK *objw, sceVu0FVECTOR ang);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE12_WORK *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkGimDel(OBJWORK *objw);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void OkZSe(OBJWORK *objw, s32 tekipic);

// GimDraw
static void func_001C7008(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

// OkBASE13StandbySub
void func_001C7050(OBJWORK *objw, BASE12_WORK *zakow) {
}

// G_Base13
void func_001C7058(OBJWORK *objw) {
    static void (*sub[])(OBJWORK *, BASE12_WORK *) = { NULL, func_001C7050 };
    GIMM_BASE12 *gimv = &tekidata.gimm_base12[objw->option];
    BASE12_WORK *zakow = objw->work;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR ang;

    if (!objw->bun0) {
        OkSetPosition(objw);
        zakow->flag2 = -1;
        objw->spd[1] = 0.0f;
        objw->prty = 0x81;
        objw->draw = func_001C7008;
        objw->bun0 = 1;
        SETVECTOR(scale, 1.0f, 1.0f, 1.0f, 1.0f);
        OkGimmInit(objw, 0, scale);
        zakow->pos[1] = objw->posi[1];
        zakow->id = gimv->id;
    }

    objw->reg3 = 0;
    sub[objw->bun0](objw, zakow);
    GetMichiVec(&objw->rtw, objw->muki);
    SETVECTOR(ang, 0.0f, 0.0f, 0.0f, 1.0f);
    func_001C3288(objw, ang);
    if (OkDisappearChk(objw) == -1) {
        OkKillObj(objw, OkGimDel);
        return;
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (!objw->stat0) {
        OkKillObj(objw, OkGimDel);
        return;
    }
    OkZSe(objw, zakow->tekipic);
    if (zakow->tekipic == 90) {
        OkZMot(objw, zakow->tekipic);
    }
}
