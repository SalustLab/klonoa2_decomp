#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okzfl00.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    f32 height;
    f32 width;
    f32 min;
    s32 wait;
    u16 time;
    u16 fwait;
    s32 lno0;
    s32 lno1;
    s16 tbl2;
    s16 ntbl2;
} GIMM_FIX01;

extern struct {
    u8 unk[0xD0];
    GIMM_FIX01 *gimm_fix01;
} tekidata;

extern void abObjFireB(OBJWORK *objw);
extern s32 OkChkKloScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern void func_00268FD0(OBJWORK *objw, f32 length);
extern void func_00268FB8(OBJWORK *objw);
extern OBJWORK *OkGetKloPtr(void);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern s32 OkLoopDiechk(s8 bake, s8 nbake, OBJWORK *objw, ZAKO_WORK3 *zakow);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void GetMichiRotXY4(sceVu0FVECTOR vec, sceVu0FVECTOR rot);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern s32 htHitCheckPntLine(sceVu0FVECTOR pnt, sceVu0FVECTOR lpnt1, sceVu0FVECTOR line_vec, f32 line_len, f32 hit_wid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK3 *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZSe(OBJWORK *objw, s32 tekipic);

static OBJWORK *func_001F3690(OBJWORK *objw, f32 len, f32 area, s32 col) {
    OBJWORK *fire;
    ZAKO_WORK *zakow;

    if ((fire = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw)) != NULL) {
        InitObjWork(fire);
        fire->stat0 = 3;
        fire->stat1 = 0x4000;
        fire->work = getmem(sizeof(ZAKO_WORK));
        zakow = fire->work;
        fire->reg6 = -1;
        COPYVECTOR(fire->posi, objw->spd);
        COPYVECTOR(fire->muki, objw->muki);
        fire->option = -1;
        fire->htblid = -1;
        zakow->xzdis = -32768;
        zakow->ydis = -32768;
        fire->freg0 = len;
        fire->freg1 = area;
        fire->reg0 = col;
        abObjFireB(fire);
    }
    return fire;
}

static void func_001F3798(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX01 *gimv = &tekidata.gimm_fix01[objw->option];

    if (OkChkKloScope(gimv->tbl2, gimv->ntbl2, -1, objw)) {
        if (objw->reg1 > gimv->fwait) {
            objw->bun0 = 2;
            objw->reg2 = 0;
        } else {
            objw->reg1++;
        }
    }
}

static void func_001F3820(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX01 *gimv = &tekidata.gimm_fix01[objw->option];

    if (objw->reg2 > gimv->wait - 1) {
        if (objw->reg4 == 0) {
            // Inferred from the 16 bytes before the s0 save. The fire
            // helper now takes its position from objw->spd.
            sceVu0FVECTOR pos;

            objw->reg4 = (s32)func_001F3690(objw, gimv->height, gimv->width, 4);
            OkSeOnReq(objw, 16);
        }
        objw->bun0 = 3;
    } else {
        objw->reg2++;
    }
}

static void func_001F38B8(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX01 *gimv = &tekidata.gimm_fix01[objw->option];

    func_00268FD0((OBJWORK *)objw->reg4, gimv->height);
    objw->bun0 = 4;
    objw->reg2++;
}

static void func_001F3910(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX01 *gimv = &tekidata.gimm_fix01[objw->option];

    if (objw->reg2 > gimv->wait + gimv->time) {
        OBJWORK *fire = (OBJWORK *)objw->reg4;

        if (gimv->min != 0.0f) {
            func_00268FD0(fire, gimv->min);
        } else {
            func_00268FB8(fire);
            OkSeOffReq(objw, 16);
            objw->reg4 = 0;
        }
        objw->bun0 = 1;
    } else {
        objw->reg2++;
    }
}

static void (*G_Fix01_MoveSub[])(OBJWORK *, ZAKO_WORK3 *) = {
    NULL,
    func_001F3798,
    func_001F3820,
    func_001F38B8,
    func_001F3910
};

void func_001F39B8(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    OBJWORK *klo = OkGetKloPtr();
    GIMM_FIX01 *gimv = &tekidata.gimm_fix01[objw->option];

    if (objw->bun0 == 0) {
        if (objw->reg6 & 0x4000) {
            OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        } else {
            OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        }
        if (OkLoopDiechk(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow) != 1) {
            return;
        }
        if (zakow->tekipic) {
            OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        }
        GetMichiVec(&objw->rtw, objw->muki);
        if (objw->reg6 & 0x4000) {
            GetMichiRotXY4(objw->muki, objw->rot);
            objw->muki[3] = 1.0f;
            sceVu0Normalize(objw->muki, objw->muki);
        } else {
            GetMichiRotXY(objw->muki, objw->rot);
            SETVECTOR(objw->muki, 0.0f, -1.0f, 0.0f, 1.0f);
        }
        objw->spd[0] = objw->posi[0] + objw->muki[0] * 10.0f;
        objw->spd[1] = objw->posi[1] + objw->muki[1] * 10.0f;
        objw->spd[2] = objw->posi[2] + objw->muki[2] * 10.0f;
        objw->spd[3] = 1.0f;
        objw->reg1 = 0;
        objw->reg4 = 0;
        OkSetLight(objw, gimv->lno0, gimv->lno1, -1, 0, objw->posi[1], 0);
        objw->bun0 = 1;
        if (gimv->min != 0.0f) {
            objw->reg4 = (s32)func_001F3690(objw, gimv->min, gimv->width, 4);
            OkSeOnReq(objw, 16);
        }
        zakow->flag2 = -1;
    }

    G_Fix01_MoveSub[objw->bun0](objw, zakow);
    if (objw->reg4 != 0) {
        OBJWORK *fire = (OBJWORK *)objw->reg4;
        sceVu0FVECTOR pos;

        sceVu0CopyVector(pos, klo->posi);
        pos[1] += okkldmhit->yoff;
        if (htHitCheckPntLine(pos, objw->spd, objw->muki, fire->freg2, fire->freg3)) {
            klo->hitram |= 1;
        }
        pos[1] -= okkldmhit->ysize;
        if (htHitCheckPntLine(pos, objw->spd, objw->muki, fire->freg2, fire->freg3)) {
            klo->hitram |= 1;
        }
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    if (objw->bun0 != 3) {
        OkPoseZako1(objw, zakow->flag2);
        if (OkDisappearChk(objw) == -1) {
            if (objw->reg4 != 0) {
                func_00268FB8((OBJWORK *)objw->reg4);
                objw->reg4 = 0;
            }
            freemem(objw->gimmick);
            objw->gimmick = NULL;
            OkKillObj(objw, NULL);
            return;
        }
    }
    OkZSe(objw, zakow->tekipic);
}
