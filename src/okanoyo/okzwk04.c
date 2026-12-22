#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern f32 OkAngSupplement(f32 org, f32 target, f32 div);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern void OkSetSwitchID(s32 id);

void WalkAndMapHit3(OBJWORK *objw, ZAKO_COMMON *zakow) {
    zakow->michinori += objw->reg3;
    zakow->mcn += objw->reg3;
    SetMichinori(&objw->rtw, zakow->michinori);
    if (objw->bun0 == 2) {
        MichiPosi(&objw->rtw, objw->posi);
    } else {
        OkMichiPosi2(&objw->rtw, objw->posi);
    }
}

void OkZBASEMoveSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 i;
    ZAKO_WALK04 *zmv = &tekidata.zako_walk04[objw->option];

    if (objw->bun0 == 2) {
        i = 0;
        if (zakow->gmp != NULL) {
            if (zakow->wspd < 0 && zmv->target0 != -1 && (zakow->mcn >> 12) < zmv->target0) {
                i = 1;
            } else if (zakow->wspd > 0 && zmv->target1 != -1 && (zakow->mcn >> 12) > zmv->target1) {
                i = 1;
            }
        } else {
            if (zakow->wspd < 0 && zmv->target0 != -1 && (zakow->michinori >> 12) < zmv->target0) {
                i = 1;
            } else if (zakow->wspd > 0 && zmv->target1 != -1 && (zakow->michinori >> 12) > zmv->target1) {
                i = 1;
            }
        }
        if (i) {
            objw->bun0 = 3;
            zakow->timer = -1;
            objw->freg0 = 0.0f;
        }
        objw->reg3 = zakow->wspd;
    }
}

void OkZBASETurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        zakow->wspd *= -1;
        objw->bun0 = 4;
        zakow->timer = -1;
    }
}

void OkZBASEStopSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK04 *gimv = &tekidata.zako_walk04[objw->option];

    if (zakow->timer > gimv->wait) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 2);
    }
}

void OkZBASEWaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK04 *zakm = &tekidata.zako_walk04[objw->option];

    if (OkKLSwitchCheck(zakm->zgene.herootno, zakm->zgene.heroot)) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 2);
    }
}

void SetRotSpin(OBJWORK *objw) {
    sceVu0FVECTOR test;
    ZAKO_COMMON *zakow = objw->work;

    GetMichiRotXY(objw->muki, test);
    test[1] += M_PI_2f;
    NORMRAD(test[1]);
    objw->rot[1] += OkAngSupplement(objw->rot[1], test[1], 4.0f);
    NORMRAD(objw->rot[1]);
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
}

static void (*Z_Walk04_MoveSub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkZBASEWaitSub, OkZBASEMoveSub, OkZBASETurnSub, OkZBASEStopSub
};

void Z_Walk04(OBJWORK *objw) {
    ZAKO_WALK04 *gimv = &tekidata.zako_walk04[objw->option];
    ZAKO_COMMON *zakow = objw->work;

    if (gimv->jumphigh < 0) {
        zakow->gspd = -1.0f;
    } else {
        zakow->gspd = 1.0f;
    }
    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        if (objw->reg6 != -1 && (objw->reg6 & 0x2000)) {
            zakow->gmp = OkGetGimOBJWORK(objw->reg6);
            objw->posi[1] = zakow->gmp->posi[1];
        }
        zakow->mcn = 0;
        zakow->wspd = gimv->walkspd;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        zakow->flag2 = -1;
        zakow->look = gimv->zgene.look;
        ZMOTSET(zakow, 240);
        objw->bun0++;
    }
    if (objw->bun0 == 63) {
        return;
    }
    Z_Walk04_MoveSub[objw->bun0](objw, zakow);
    if (zakow->gmp != NULL) {
        OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, zakow->gmp->reg7 + objw->reg7, zakow->mcn, 0);
        objw->posi[1] = zakow->gmp->posi[1];
        zakow->mcn += objw->reg3;
    } else {
        WalkAndMapHit3(objw, zakow);
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (OkZHitJob(objw, zakow, gimv) == -1) {
        if (gimv->pad0 != -1) {
            OkSetSwitchID(gimv->pad0);
        }
        return;
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    SetRotSpin(objw);
    objw->posi[1] += objw->spd[1];
    zakow->timer++;
    zakow->gimspd = 0;
}
