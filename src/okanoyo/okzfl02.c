#include "okanoyo/okzfl00.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    FLY_RCOMMON flypara;
    s16 wait;
    s16 pad0;
    s16 tbl2;
    s16 ntbl2;
    s64 pad1;
} ZAKO_FLY02;

typedef struct {
    u16 timer;
    u16 count;
    s32 mcndif;
    s32 pad;
    sceVu0FVECTOR sposi;
    sceVu0FVECTOR dposi;
    sceVu0FVECTOR posi;
    sceVu0FVECTOR spd;
    s32 time;
} ZAKO_FOLBEE;

extern struct {
    u8 unk[0x4C];
    ZAKO_FLY02 *zako_fly02;
} tekidata;

extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern s32 OkChkKloScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern s32 OkLoopDiechk(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK3 *zakow);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

static void func_001F26B0(OBJWORK *objw) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;
    ZAKO_WORK3 *zakow = objw->work;

    COPYVECTOR(bee->sposi, zakow->vec1);
    COPYVECTOR(bee->dposi, zakow->vec2);
    COPYVECTOR(bee->posi, objw->posi);
    COPYVECTOR(bee->spd, objw->spd);
    bee->timer = zakow->timer;
    bee->count = zakow->count;
    bee->mcndif = objw->reg5;
}

static void func_001F2758(OBJWORK *objw) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;
    ZAKO_WORK3 *zakow = objw->work;

    COPYVECTOR(zakow->vec1, bee->sposi);
    COPYVECTOR(zakow->vec2, bee->dposi);
    COPYVECTOR(objw->posi, bee->posi);
    COPYVECTOR(objw->spd, bee->spd);
    zakow->timer = bee->timer;
    zakow->count = bee->count;
    objw->reg5 = bee->mcndif;
}

static void func_001F2800(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FLY02 *zakom = zakow->movetbl;
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;
    sceVu0FVECTOR pos;
    f32 work;
    s32 spd;

    COPYVECTOR(pos, objw->posi);
    work = sinf(M_PIf * (zakow->count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    spd = objw->reg5 * work;
    OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7 + zakow->gimspd, spd, 1);
    if (objw->reg6 & 0x2000) {
        zakow->vec1[1] += zakow->gmp->spd[1];
    }
    objw->posi[1] = zakow->vec1[1] + zakow->vec2[1] * work;
    objw->spd[0] = objw->posi[0] - pos[0];
    objw->spd[2] = objw->posi[2] - pos[2];
    objw->spd[0] = -objw->spd[0];
    objw->spd[2] = -objw->spd[2];
    if (++zakow->count >= zakom->flypara.time << 2) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) && zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }

    if (OkChkKloScope(zakom->tbl2, zakom->ntbl2, -1, objw)) {
        objw->reg0 = 1;
    } else {
        objw->reg0 = 0;
    }
    if (objw->reg0 == 1) {
        if (objw->reg1 >= zakom->wait) {
            ZMOTSET(zakow, 18);
            func_001F26B0(objw);
            OkSeOffReq(objw, 16);
            bee->time = 0;
            objw->reg2 = objw->bun0;
            objw->bun0 = 6;
            objw->reg1 = 0;
        } else {
            objw->reg1++;
        }
    } else {
        objw->reg1 = 0;
    }
}

static void func_001F2A38(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;

    objw->spd[0] = 0.0f;
    objw->spd[2] = 0.0f;
    if (bee->time >= 30) {
        objw->spd[1] = -2.0f;
        objw->bun0 = 7;
    } else {
        bee->time++;
    }
    objw->freg1 = bee->time / 30.0f;
}

static void func_001F2A98(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;

    if (RayCrsJudgzN(objw->posi, objw->spd) < 30.0f) {
        ZMOTSET(zakow, 30);
        OkSeOnReq(objw, 17);
        objw->bun0 = 8;
        objw->spd[1] = -0.5f;
        bee->time = 0;
        objw->freg1 = 0.0f;
    } else {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += 0.5f;
    }
}

static void func_001F2B48(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;

    if (bee->time >= 60) {
        objw->bun0 = 9;
        bee->timer = 0;
    } else {
        bee->time++;
    }
}

static void func_001F2B78(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;

    if (bee->time >= 60) {
        ZMOTSET(zakow, 19);
        objw->bun0 = 10;
        bee->timer = 0;
    } else {
        bee->time++;
        objw->posi[1] += objw->spd[1];
    }
}

static void func_001F2BC8(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FOLBEE *bee = (ZAKO_FOLBEE *)objw->reg3;

    objw->posi[1] += (bee->posi[1] - objw->posi[1]) / 16.0f;
    if (fabs(objw->posi[1] - bee->posi[1]) < 2.0) {
        ZMOTSET(zakow, 17);
        OkSeOnReq(objw, 16);
        func_001F2758(objw);
        objw->bun0 = objw->reg2;
    }
}

static void (*Z_Fly02_MoveSubA[])(OBJWORK *, ZAKO_WORK3 *) = {
    NULL, Fly00_Stop_Sub, Fly00_Wait_Sub, func_001F2800, NULL, NULL,
    func_001F2A38, func_001F2A98, func_001F2B48, func_001F2B78, func_001F2BC8
};

void func_001F2C90(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    ZAKO_FLY02 *zakom;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR zero;
    sceVu0FVECTOR bak; // Inferred from sp+0x20 before the s0 save and the position backup in func_001F2800.
    s32 mcn;
    s32 mcnbak;

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        zakow->movetbl = &tekidata.zako_fly02[objw->option];
        zakom = zakow->movetbl;
        zakow->flag = zakow->count = 0;
        objw->freg5 = 0.0f;
        objw->reg0 = 0;
        pos[1] = zakom->flypara.ofs;
        OkRoute2World2(zakow->gmp, &objw->rtw, pos, zakom->flypara.rno, zakom->flypara.mcn << 12, 0);
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        if (OkLoopDiechk(zakom->zgene.bake, zakom->zgene.nbake, objw, zakow) != 1) {
            return;
        }
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        objw->reg3 = (s32)getmem(0x100);
        if (zakom->flypara.ofsmove) {
            objw->reg5 = zakom->flypara.mcn << 12;
        } else {
            objw->reg5 = (zakom->flypara.mcn << 12) - objw->reg7;
        }
        if (zakom->flypara.ofsmove) {
            zakow->vec2[1] = pos[1];
        }
        pos[0] -= objw->posi[0];
        pos[1] -= objw->posi[1];
        pos[2] -= objw->posi[2];
        zero[0] = zero[1] = zero[2] = 0.0f;
        zakow->vec2[0] = OkGetDistanceXYZ(pos, zero);
        if (!zakom->flypara.ofsmove) {
            zakow->vec2[1] = pos[1];
        }
        if (objw->reg6 & 0x2000) {
            zakow->vec2[1] = zakom->flypara.ofs;
        }
        objw->bun0 = 1;
        zakow->vec1[1] = objw->posi[1];
        zakow->flag2 = -1;
        zakow->look = zakom->zgene.look;
        if (zakom->flypara.dummy > 0.0f) {
            zakow->gspd = 1.0f;
        } else {
            zakow->gspd = -1.0f;
        }
        OkSeOnReq(objw, 16);
        objw->freg1 = 0.0f;
    }
    if (objw->bun0 == 63) {
        return;
    }
    zakom = zakow->movetbl;
    mcnbak = GetMichinori(&objw->rtw);
    zakow->gimspd = 0;
    Z_Fly02_MoveSubA[objw->bun0](objw, zakow);
    mcn = GetMichinori(&objw->rtw);
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        freemem((void *)objw->reg3);
        return;
    }
    objw->freg0 = objw->posi[1];
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    func_001F1358(objw);
    zakow->timer++;
    objw->freg5++;
}
