#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

static void OkWalkStandby03Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (objw->reg5 == 1) {
        objw->bun0 = 3;
        zakow->timer = -1;
        ZMOTSET(zakow, 17);
    }
}

static void OkWalkTurn03Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    sceVu0FVECTOR rot;

    zakow->timer--;
    if (zakow->count >= 30) {
        objw->reg4 = -objw->reg4;
        zakow->count = 0;
        objw->bun0 = 2;
        ZMOTSET(zakow, 14);
        GetMichiVec(&objw->rtw, objw->muki);
        if ((zakow->look & 1) && objw->reg4 < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        GetMichiRotXY(objw->muki, rot);
        objw->rot[1] = rot[1];
    } else {
        zakow->count++;
    }
}

static void OkWalkFire03Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK03 *zakom = zakow->movetbl;
    FIRE_COMMON2 *fire = &zakom->fire;
    s32 start;
    s32 end;
    s32 itv;

    switch (zakow->tekipic) {
        case 51:
            start = 6;
            end = 30;
            itv = 1;
            break;
        case 34:
            start = 24;
            end = 30;
            itv = 10;
            break;
    }
    if (zakow->timer == start) {
        s32 tmcn = fire->tmcn;
        OkZBornMislSub(objw, fire->trno, tmcn, fire->m_cnt, fire->g, fire->time,
                       itv, fire->rndw, fire->live, 1);
    }
    if (zakow->timer == end) {
        objw->bun0 = 5;
        ZMOTSET(zakow, 13);
    }
}

static void OkWalkWait03Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK03 *zakom = zakow->movetbl;
    FIRE_COMMON2 *fire = &zakom->fire;
    s32 wait;
    s32 end;
    s32 offset;

    switch (zakow->tekipic) {
        case 51:
            offset = 14;
            end = fire->live + offset;
            wait = fire->live + offset + fire->inter;
            if (zakow->timer == fire->live - 30 + offset) {
                ZMOTSET(zakow, 0);
            }
            break;
        case 34:
            end = 32;
            wait = 32 + fire->inter;
            break;
    }
    if (zakow->timer == end) {
        ZMOTSET(zakow, 240);
    }
    if (zakow->timer >= wait) {
        objw->bun0 = 1;
        zakow->timer = -1;
    }
}

static void (*Z_Walk03_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkWalkStandby03Sub, NULL, OkWalkFire03Sub, OkWalkTurn03Sub, OkWalkWait03Sub
};

void Z_Walk03(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_WALK03 *zakom;
    FIRE_COMMON2 *fire;
    // Vector locals inferred from the frame and the other Walk handlers.
    sceVu0FVECTOR pos;
    RT_WRK rtw;
    sceVu0FVECTOR rot;
    f32 ang;

    if (objw->bun0 == 0) {
        s32 mcn;

        zakow->movetbl = &tekidata.zako_walk03[objw->option];
        zakom = zakow->movetbl;
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        fire = &zakom->fire;
        if (fire->trno == objw->reg6) {
            objw->ang[1] = objw->posi[1];
            mcn = objw->reg7 + (fire->tmcn << 12);
        } else {
            mcn = fire->tmcn << 12;
        }
        OkRoute2World2(NULL, &rtw, objw->ang, fire->trno, mcn, 0);
        zakow->flag2 = -1;
        objw->bun0 = 1;
        zakow->gspd = 1.0f;
        ZMOTSET(zakow, 240);
        GetMichiVec(&objw->rtw, objw->muki);
    }
    zakom = zakow->movetbl;
    fire = &zakom->fire;
    if (OkChkKloScope(fire->tbl2, fire->ntbl2, -1, objw)) {
        objw->reg5 = 1;
    } else {
        objw->reg5 = 0;
    }
    ang = _atan2(objw->ang[0] - objw->posi[0], objw->ang[2] - objw->posi[2]) + M_PIf;
    NORMRAD(ang);
    objw->rot[1] += OkAngDef(objw->rot[1], ang) / 8.0f;
    NORMRAD(objw->rot[1]);
    Z_Walk03_Move_Sub[objw->bun0](objw, zakow);
    if (OkZHitJob(objw, zakow, zakom) != -1) {
        OkZSe(objw, zakow->tekipic);
        OkZMot(objw, zakow->tekipic);
        zakow->timer++;
    }
}
