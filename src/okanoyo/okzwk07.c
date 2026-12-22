#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

static void OkZWALK07MoveSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];

    if (objw->bun0 == 2) {
        s32 turn = 0;

        if (zakow->wspd < 0 && zakom->target0 != -1 && (zakow->mcn >> 12) < zakom->target0 - objw->reg4) {
            turn = 1;
        } else if (zakow->wspd > 0 && zakom->target1 != -1 && (zakow->mcn >> 12) > zakom->target1 + objw->reg4) {
            turn = 1;
        }
        if (turn) {
            objw->bun0 = 3;
            zakow->timer = -1;
            objw->freg0 = 0.0f;
        }
        objw->reg3 = zakow->wspd;
    }
}

static void OkZWALK07JumpSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];
    FIRE_COMMON2 *fire = &zakom->fire;

    objw->spd[1] += zakow->juryoku;
    objw->reg3 = zakow->wspd;
    if (objw->spd[1] > 0.0f) {
        sceVu0FVECTOR spd;
        sceVu0FVECTOR pos;
        sceVu0FVECTOR rnor; // Inferred from the frame and OkWalkJumpSub.
        OBJWORK *klo = GameGbl.klonoa;

        SETVECTOR(pos, objw->posi[0], objw->posi[1] - 11.25f, objw->posi[2], 1.0f);
        SETVECTOR(spd, objw->spd[0], objw->spd[1], objw->spd[2], 1.0f);
        if (zakow->tekipic == 49 || zakow->tekipic == 50) {
            if (zakom->jumptime / 2 == zakow->timer) {
                s32 tmcn = fire->tmcn;

                if (fire->trno == objw->reg6 && objw->reg6 != -1) {
                    if (!(zakow->look & 1)) {
                        if (zakom->walkspd < 0) {
                            tmcn *= -1;
                        }
                    } else if (objw->reg7 > klo->rtw.mcn) {
                        tmcn *= -1;
                    }
                }
                if (objw->reg5 == 1) {
                    switch (zakow->tekipic) {
                        case 49:
                        case 50:
                            objw->reg2++;
                            if (objw->reg2 == fire->inter) {
                                OkZBornMislSub(objw, fire->trno, tmcn, fire->m_cnt, fire->g,
                                               fire->time, 6, fire->rndw, fire->live, 1);
                                objw->reg2 = 0;
                            }
                            break;
                        default:
                            OkZBornMislSub(objw, fire->trno, tmcn, fire->m_cnt, fire->g,
                                           fire->time, fire->inter, fire->rndw, fire->live, 0);
                            break;
                    }
                }
            }
        }
        if (zakom->jumptime == zakow->timer) {
            objw->spd[0] = objw->spd[2] = 0.0f;
            objw->spd[1] = 0.0f;
            ZMOTSET(zakow, 4);
            objw->bun0 = 6;
            zakow->timer = -1;
            objw->reg3 = 0;
        }
    }
    objw->spd[3] = objw->spd[1];
}

static void OkZWALK07LandSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 turn = 0;
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];

    if (zakow->wspd < 0 && zakom->target0 != -1 && (zakow->mcn >> 8) < zakom->target0) {
        turn = 1;
    } else if (zakow->wspd > 0 && zakom->target1 != -1 && (zakow->mcn >> 8) > zakom->target1) {
        turn = 1;
    }
    if (turn) {
        objw->bun0 = 3;
        objw->spd[1] = 0.0f;
        zakow->wspd = -zakow->wspd;
        return;
    }
    if (zakow->timer == 8 && (zakow->tekipic == 49 || zakow->tekipic == 50)) {
        ZMOTSET(zakow, 0);
    }
    if (zakow->timer > 30) {
        objw->bun0 = 5;
        zakow->timer = -1;
        objw->spd[1] = -zakow->jumpspd;
        OkSeOnReq(objw, 16);
        ZMOTSET(zakow, 2);
    }
}

static void OkZWALK07TurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        ZMOTSET(zakow, 2);
        objw->bun0 = 5;
        zakow->timer = -1;
        objw->spd[1] = -zakow->jumpspd;
        OkSeOnReq(objw, 16);
    }
}

static void OkZWALK07StopSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];

    if (zakow->timer > zakom->wait) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 2);
    }
}

static void OkZWALK07WaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 7;
        ZMOTSET(zakow, 2);
        zakow->timer = -1;
    }
}

static void OkZWALK07Wait2Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        ZMOTSET(zakow, 2);
        objw->bun0 = 5;
        objw->spd[1] = -zakow->jumpspd;
        zakow->timer = -1;
        OkSeOnReq(objw, 16);
    }
}

static void (*Z_Walk07_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkZWALK07WaitSub, OkZWALK07MoveSub, OkZWALK07TurnSub,
    OkZWALK07StopSub, OkZWALK07JumpSub, OkZWALK07LandSub, OkZWALK07Wait2Sub
};

void Z_Walk07(OBJWORK *objw) {
    ZAKO_WALK07 *zakom = &tekidata.zako_walk07[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR rot;
    FIRE_COMMON2 *fire;

    if (zakom->jumphigh < 0) {
        zakow->gspd = -1.0f;
    } else {
        zakow->gspd = 1.0f;
    }
    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        zakow->mcn = 0;
        zakow->wspd = zakom->walkspd;
        zakow->look = zakom->zgene.look;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        OkSetZakoNomJumpSpd(zakom->jumphigh, zakom->jumptime, &zakow->jumpspd, &zakow->juryoku);
        objw->reg2 = 0;
        if (zakom->target0 == zakom->target1) {
            zakow->wspd = 0;
        }
        objw->reg4 = zakow->wspd * zakom->jumptime;
        if (zakow->tekipic == 49 || zakow->tekipic == 50) {
            RT_WRK rtw;

            fire = &zakom->fire;
            OkRoute2World2(NULL, &rtw, objw->ang, fire->trno, fire->tmcn << 12, 0);
        }
        zakow->look = zakom->zgene.look;
        zakow->flag2 = -1;
        zakow->gspd = 1.0f;
        objw->bun0++;
        ZMOTSET(zakow, 240);
        objw->reg5 = 0;
    }
    if (objw->bun0 == 63) {
        return;
    }
    Z_Walk07_Move_Sub[objw->bun0](objw, zakow);
    if (objw->reg6 != -1) {
        OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, zakow->mcn, 0);
        objw->rtw.mcn = GetMichinori(&objw->rtw);
    }
    zakow->mcn += objw->reg3;
    fire = &zakom->fire;
    if (OkChkKloScope(fire->tbl2, fire->ntbl2, -1, objw)) {
        objw->reg5 = 1;
    } else {
        objw->reg5 = 0;
    }
    if (fire->trno != objw->reg6 || objw->reg6 == -1) {
        f32 ang = atan2(objw->ang[0] - objw->posi[0], objw->ang[2] - objw->posi[2]) + M_PIf;
        NORMRAD(ang);
        objw->rot[1] += OkAngDef(objw->rot[1], ang) / 16.0f;
    } else if ((zakow->look & 1) || objw->bun0 == 1) {
        OBJWORK *klo = GameGbl.klonoa;
        f32 ang = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;
        NORMRAD(ang);
        objw->rot[1] += OkAngDef(objw->rot[1], ang) / 16.0f;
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
    if (OkZHitJob(objw, zakow, zakom) != -1) {
        OkZSe(objw, zakow->tekipic);
        OkZMot(objw, zakow->tekipic);
        objw->posi[1] += objw->spd[1];
        zakow->timer++;
        zakow->gimspd = 0;
    }
}
