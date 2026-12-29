#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"
#include "take/berny.h"

extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *zhit);
extern OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *zhit);
extern OBJWORK *OkGetKloPtr(void);

static void OkBurnieAWait(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK08 *zakom = &tekidata.zako_walk08[objw->option];

    zakow->flag |= 0x20;
    objw->freg1 += (40.0f - objw->freg1) / 64.0f;
    objw->freg2 += (M_TWOPIf / 128.0f - objw->freg2) / 64.0f;
    if (OkChkKloScope(zakom->tbl2, zakom->ntbl2, -1, objw)) {
        OkSeOnReq(objw, 16);
        ZMOTSET(zakow, 14);
        objw->bun1 = 2;
        objw->reg0 = 0;
    }
}

static void OkBurnieAttack0(OBJWORK *objw, ZAKO_COMMON *zakow) {
    zakow->flag |= 0x20;
    objw->freg1 += (20.0f - objw->freg1) / 16.0f;
    objw->freg2 += (M_TWOPIf / 48.0f - objw->freg2) / 8.0f;
    if (objw->reg0 >= 40) {
        OkSeOnReq(objw, 17);
        ZMOTSET(zakow, 15);
        objw->bun1 = 3;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

static void OkBurnieAttack1(OBJWORK *objw, ZAKO_COMMON *zakow) {
    zakow->flag &= ~0x20;
    objw->freg1 += (100.0f - objw->freg1) / 32.0f;
    objw->freg2 += (M_TWOPIf / 48.0f - objw->freg2) / 16.0f;
    if (objw->reg0 >= 140) {
        objw->bun1 = 4;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

static void OkBurnieAttack2(OBJWORK *objw, ZAKO_COMMON *zakow) {
    objw->freg1 += (100.0f - objw->freg1) / 32.0f;
    objw->freg2 += (M_TWOPIf / 48.0f - objw->freg2) / 16.0f;
    if (objw->reg0 >= 60) {
        OkSeOffReq(objw, 17);
        ZMOTSET(zakow, 1);
        objw->bun1 = 5;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

static void OkBurnieAttack3(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK08 *zakom = &tekidata.zako_walk08[objw->option];

    objw->freg1 += (40.0f - objw->freg1) / 128.0f;
    objw->freg2 += (M_TWOPIf / 128.0f - objw->freg2) / 64.0f;
    if (objw->reg0 >= zakom->wait) {
        objw->bun1 = 1;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

static void OkZWALK08WaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK08 *zakom = &tekidata.zako_walk08[objw->option];

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 1);
        zakow->timer = -1;
    }
}

static void OkZWALK08MoveSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK08 *zakom = &tekidata.zako_walk08[objw->option];

    if (objw->bun0 == 2) {
        s32 turn = 0;

        if (zakow->wspd < 0 && zakom->target0 != -1 && (zakow->michinori >> 12) < zakom->target0) {
            turn = 1;
        } else if (zakow->wspd > 0 && zakom->target1 != -1 && (zakow->michinori >> 12) > zakom->target1) {
            turn = 1;
        }
        if (turn) {
            objw->bun0 = 3;
            zakow->timer = -1;
            zakow->wspd = -zakow->wspd;
        }
    }
}

static void OkZWALK08TurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        objw->bun0 = 2;
        zakow->timer = -1;
    }
}

static void (*Z_Walk08_AttackSub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkBurnieAWait, OkBurnieAttack0, OkBurnieAttack1, OkBurnieAttack2, OkBurnieAttack3
};

static void (*Z_Walk08_MoveSub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkZWALK08WaitSub, OkZWALK08MoveSub, OkZWALK08TurnSub
};

void Z_Walk08(OBJWORK *objw) {
    ZAKO_WALK08 *zakom = &tekidata.zako_walk08[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR rot;
    HITTBL2 inner;
    HITTBL2 outer;
    s16 hit;

    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        zakow->wspd = zakom->walkspd;
        zakow->look = zakom->zgene.look;
        zakow->flag2 = -1;
        zakow->mcn = 0;
        ZMOTSET(zakow, 240);
        objw->bun0 = 1;
        objw->bun1 = 1;
        objw->freg1 = 40.0f;
        objw->freg2 = M_TWOPIf / 128.0f;
        if (zakom->jyuryoku < 0) {
            zakow->gspd = -1.0f;
        } else {
            zakow->gspd = 1.0f;
        }
        if (!objw->reg5) {
            objw->reg5 = (s32)SetBernyFire(((tOBJECT2 *)objw->_hOp)->pSfx);
        }
    }
    if (objw->bun0 == 63) {
        return;
    }
    Z_Walk08_MoveSub[objw->bun0](objw, zakow);
    Z_Walk08_AttackSub[objw->bun1](objw, zakow);
    objw->ang[1] += objw->freg2;
    NORMRAD(objw->ang[1]);
    if ((zakow->look & 1) || objw->bun0 == 1) {
        OBJWORK *klo = GameGbl.klonoa;
        f32 tmp = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;

        NORMRAD(tmp);
        objw->rot[1] += OkAngDef(objw->rot[1], tmp) / 16.0f;
    } else {
        GetMichiVec(&objw->rtw, objw->muki);
        if (zakow->wspd < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        GetMichiRotXY(objw->muki, rot);
        objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 16.0f;
    }
    NORMRAD(objw->rot[1]);
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
    SetBernyData((OBJWORK *)objw->reg5, objw->freg1, objw->freg2);
    if (objw->bun0 != 1 && objw->bun0 != 3) {
        OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, zakow->mcn, 1);
        zakow->mcn += zakow->wspd;
        zakow->michinori += zakow->wspd;
    }
    if (OkZHitJob(objw, zakow, zakom) == -1) {
        if (objw->reg5) {
            EraseBernyFire((OBJWORK *)objw->reg5);
            objw->reg5 = 0;
        }
        return;
    }

    outer.len = objw->freg1;
    outer.yoff = -20.0f;
    outer.ysize = 20.0f;
    inner.len = objw->freg1 - 15.0f;
    inner.yoff = -20.0f;
    inner.ysize = 20.0f;
    if (zakow->gspd < 0.0f) {
        outer.yoff = -outer.yoff;
        inner.yoff = -inner.yoff;
    }
    if ((hit = OkZakoKLHitCheck4(objw, &outer)) && !OkZakoKLHitCheck4(objw, &inner)) {
        OkGetKloPtr()->hitram |= hit;
    }
    // Retail tests only the low half of the outer hit pointer at 0x00203880.
    if ((hit = (s16)OkZakoKAZDHitCheck2(objw, &outer)) && !OkZakoKAZDHitCheck2(objw, &inner)) {
        GameGbl.kazd->hitram = 2;
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    objw->posi[1] += objw->spd[1];
    zakow->timer++;
    zakow->gimspd = 0;
}

void testdraw(OBJWORK *objw) {
}
