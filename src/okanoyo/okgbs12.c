#include "okanoyo/okgbs.h"
#include "okanoyo/okio.h"
#include "harada/hr_mapdr.h"
#include "nakano/route.h"
#include <math.h>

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

extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern s32 OkSetPosition(OBJWORK *objw);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale);
extern void OkDrawHrVpo2(OBJWORK *objw);
extern void func_001C3288(OBJWORK *objw, sceVu0FVECTOR ang);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE12_WORK *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkGimDel(OBJWORK *objw);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void OkZSe(OBJWORK *objw, s32 tekipic);

// GimDraw
static void func_001C6AC8(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

// OkBASE12MoveSub
void func_001C6B10(OBJWORK *objw, BASE12_WORK *zakow) {
    f32 r = objw->freg6;
    s64 mcnbak;
    f32 rad;
    f32 time = objw->freg5;
    f32 lim = objw->freg4;

    if (time > 1.0f && (objw->freg0 == 0.0f || objw->freg0 == time * 0.5f)) {
        OkSeOnReq(objw, 33);
    }
    rad = sinf(objw->freg0 * M_TWOPIf / time) * M_PIf / lim;
    objw->posi[1] = r * sinf(rad + M_PI_2f) + zakow->pos[1];
    mcnbak = zakow->michinori;
    zakow->michinori = (s32)(r * 4096.0f * cosf(rad + M_PI_2f)) + objw->reg0;
    SetMichinori(&objw->rtw, zakow->michinori);
    MichiMove(&objw->rtw, 0);
    OkMichiPosi2(&objw->rtw, objw->posi);
    objw->ang[0] = rad * 0.5f;
    objw->reg3 = zakow->michinori - mcnbak;
    if (objw->freg0 >= time) {
        objw->freg0 = 0.0f;
    } else {
        objw->freg0++;
    }
}

// OkBASE12StandbySub
void func_001C6CC0(OBJWORK *objw, BASE12_WORK *zakow) {
    objw->bun0 = 2;
    objw->freg0 = 0.0f;
}

// OkBASE12WaitSub
void func_001C6CD0(OBJWORK *objw, BASE12_WORK *zakow) {
    if (objw->freg0 >= 10.0f) {
        objw->bun0 = 2;
        objw->freg0 = 0.0f;
    } else {
        objw->freg0++;
    }
    objw->bun0 = 2;
    objw->freg0 = 0.0f;
}

// G_Base12
void func_001C6D18(OBJWORK *objw) {
    static void (*sub[])(OBJWORK *, BASE12_WORK *) = {
        NULL, func_001C6CC0, func_001C6B10, func_001C6CD0
    };
    GIMM_BASE12 *gimv = &tekidata.gimm_base12[objw->option];
    BASE12_WORK *zakow = objw->work;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR org;

    if (!objw->bun0) {
        zakow->michinori = OkSetPosition(objw);
        COPYVECTOR(objw->muki, objw->posi);
        zakow->flag2 = -1;
        objw->spd[1] = 0.0f;
        objw->prty = 0x81;
        if (zakow->tekipic & 0x800) {
            OkVModelSet(objw, zakow->tekipic, OkDrawHrVpo2, NULL);
        } else {
            objw->draw = func_001C6AC8;
        }
        objw->bun0 = 1;
        SETVECTOR(scale, 1.0f, 0.2f, 0.5f, 1.0f);
        OkGimmInit(objw, 0, scale);
        objw->freg4 = gimv->lim / 4096.0f;
        objw->freg5 = gimv->time;
        objw->freg6 = gimv->r;
        objw->posi[1] -= objw->freg6;
        COPYVECTOR(zakow->pos, objw->posi);
        zakow->id = gimv->id;
        objw->reg0 = zakow->michinori;
    }

    objw->reg3 = 0;
    sub[objw->bun0](objw, zakow);
    GetMichiVec(&objw->rtw, org);
    objw->ang[1] = atan2(org[0], org[2]) + M_PIf;
    NORMRAD(objw->ang[1]);
    SETVECTOR(ang, 0.0f, 0.0f, 0.0f, 1.0f);
    func_001C3288(objw, ang);
    if (OkDisappearChk(objw) == -1) {
        OkKillObj(objw, OkGimDel);
        return;
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    if (zakow->flag2 != -1) {
        objw->posi[1] = objw->muki[1];
    }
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
