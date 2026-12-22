#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"

void OkZBornMislSub(OBJWORK *objw, s32 trno, s32 tmcn, s32 cnt, f32 g, s32 time,
                    s32 itv, s32 rndw, s16 live, s32 type) {
    ZAKO_WORK *zakow = objw->work;
    OBJWORK *misl;
    ZAKO_WORK *mw;
    s32 i;

    misl = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (misl == NULL) {
        return;
    }
    InitObjWork(misl);
    misl->stat0 = 3;
    misl->stat1 = 0x3801;
    misl->work = getmem(0x100);
    mw = misl->work;
    for (i = 0; i < 4; i++) {
        mw->seno[i] = 0;
    }
    misl->bun0 = 0;
    misl->bun1 = cnt;
    misl->reg6 = -1;
    misl->reg7 = objw->rtw.mcn;
    misl->spd[3] = g;
    misl->reg1 = rndw;
    misl->pad0 = type;
    misl->dummy = time;
    *(s32 *)&misl->freg1 = itv;
    *(OBJWORK **)&misl->freg2 = objw;
    misl->reg2 = trno;
    misl->reg3 = tmcn;
    if (misl->reg2 != objw->reg6) {
        misl->pad0 |= 2;
    }
    misl->htblid = -1;
    misl->stat = live;
    switch (zakow->tekipic) {
        case 49:
            misl->pad0 |= 0x10;
            mw->tekipic = 94;
            break;
        case 51:
            misl->pad0 |= 0x20;
            mw->tekipic = 95;
            break;
        case 34:
            misl->pad0 |= 0x40;
            mw->tekipic = 96;
            break;
        case 50:
            misl->pad0 |= 0x90;
            mw->tekipic = 98;
            break;
    }
}

void OkZWALK05JumpSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 i;
    sceVu0FVECTOR nor;
    sceVu0FVECTOR vec;
    f32 dy;
    f32 ypos;

    objw->spd[1] += zakow->juryoku;
    if (objw->spd[1] > 8.0f) {
        objw->spd[1] = 7.99975f;
    }
    objw->reg5 = zakow->wspd;
    zakow->mcn += objw->reg5;
    if (objw->spd[1] > 0.0f) {
        SETVECTOR(vec, objw->posi[0], objw->posi[1] - 11.25f, objw->posi[2], 1.0f);
        SETVECTOR(nor, objw->spd[0], objw->spd[1], objw->spd[2], 1.0f);
        dy = RayCrsJudgzN(vec, nor);
        if (dy != 65535.0f) {
            ypos = dy + vec[1];
        }
        if (dy != 65535.0f && objw->posi[1] > ypos) {
            i = MichiBunki(&objw->rtw, objw->posi);
            if (i != -1) {
                objw->rtw.rtp = GetMichiAdrs(i);
                zakow->michinori = GetMichinori(&objw->rtw);
            }
            objw->spd[0] = objw->spd[2] = 0.0f;
            objw->spd[1] = 0.0f;
            objw->posi[1] = ypos;
            ZMOTSET(zakow, 4);
            objw->bun0 = 5;
            zakow->timer = -1;
            objw->reg5 = 0;
        }
    }
    objw->spd[3] = objw->spd[1];
}

void OkZWALK05LandSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK05 *zmv = &tekidata.zako_walk05[objw->option];
    s32 i = 0;
    s32 mcn = objw->rtw.mcn >> 12;
    s32 next;

    if (zakow->wspd < 0) {
        next = mcn - objw->reg4;
    } else {
        next = mcn + objw->reg4;
    }
    if (zakow->wspd < 0 && zmv->target0 != -1 && next < zmv->target0) {
        i = 1;
    } else if (zakow->wspd > 0 && zmv->target1 != -1 && next > zmv->target1) {
        i = 1;
    }
    if (i == 1) {
        objw->bun0 = 3;
        objw->spd[1] = 0.0f;
        zakow->wspd = -zakow->wspd;
    } else if (zakow->timer > 30) {
        objw->bun0 = 4;
        zakow->timer = -1;
        objw->spd[1] = -zakow->jumpspd;
        OkSeOnReq(objw, 16);
        ZMOTSET(zakow, 2);
    }
}

void OkZWALK05TurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        ZMOTSET(zakow, 2);
        objw->bun0 = 4;
        zakow->timer = -1;
        objw->spd[1] = -zakow->jumpspd;
        OkSeOnReq(objw, 16);
    }
}

void OkZWALK05WaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK05 *zakm = &tekidata.zako_walk05[objw->option];
    s32 i = 0;
    s32 mcn = objw->rtw.mcn >> 12;
    s32 next;

    if (OkKLSwitchCheck(zakm->zgene.herootno, zakm->zgene.heroot)) {
        if (zakow->wspd < 0) {
            next = mcn - objw->reg4;
        } else {
            next = mcn + objw->reg4;
        }
        if (zakow->wspd < 0 && zakm->target0 != -1 && next < zakm->target0) {
            i = 1;
        } else if (zakow->wspd > 0 && zakm->target1 != -1 && next > zakm->target1) {
            i = 1;
        }
        if (i == 1) {
            objw->bun0 = 3;
            objw->spd[1] = 0.0f;
            zakow->wspd = -zakow->wspd;
        } else {
            objw->bun0 = 2;
            zakow->timer = -1;
            ZMOTSET(zakow, 2);
        }
    }
}

void OkZWALK05Wait2Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 30) {
        ZMOTSET(zakow, 2);
        objw->bun0 = 4;
        objw->spd[1] = -zakow->jumpspd;
        zakow->timer = -1;
        OkSeOnReq(objw, 16);
    }
}

static void (*Z_Walk05_MoveSub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkZWALK05WaitSub, OkZWALK05Wait2Sub, OkZWALK05TurnSub, OkZWALK05JumpSub, OkZWALK05LandSub
};

void Z_Walk05(OBJWORK *objw) {
    ZAKO_WALK05 *gimv = &tekidata.zako_walk05[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR rot;
    OBJWORK *klo;

    if (gimv->jumphigh < 0) {
        zakow->gspd = -1.0f;
    } else {
        zakow->gspd = 1.0f;
    }
    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        zakow->mcn = 0;
        zakow->wspd = gimv->walkspd;
        zakow->look = gimv->zgene.look;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        OkSetZakoNomJumpSpd(gimv->jumphigh, gimv->jumptime, &zakow->jumpspd, &zakow->juryoku);
        if (gimv->walkspd < 0) {
            objw->reg2 = -1;
        } else {
            objw->reg2 = 1;
        }
        if (gimv->jumptime == 300) {
            zakow->jumpspd = 10.0f;
            zakow->juryoku = 0.5f;
            gimv->jumptime = 60;
            if (zakow->wspd > 0) {
                zakow->wspd = 0x2400;
            } else {
                zakow->wspd = -0x2400;
            }
        }
        if (gimv->target0 == gimv->target1) {
            zakow->wspd = 0;
        }
        objw->reg4 = abs(gimv->jumptime * zakow->wspd) >> 12;
        zakow->look = gimv->zgene.look;
        zakow->flag2 = -1;
        zakow->gspd = 1.0f;
        ZMOTSET(zakow, 240);
        objw->bun0++;
        objw->reg5 = 0;
    }

    Z_Walk05_MoveSub[objw->bun0](objw, zakow);
    OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, zakow->mcn, 0);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    GetMichiVec(&objw->rtw, objw->muki);
    if (zakow->wspd < 0 || (zakow->wspd == 0 && objw->reg2 == -1)) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    GetMichiRotXY(objw->muki, rot);
    if ((zakow->look & 1) || objw->bun0 == 1) {
        klo = GameGbl.klonoa;
        rot[1] = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;
        NORMRAD(rot[1]);
    }
    objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 16.0f;
    NORMRAD(objw->rot[1]);
    if (OkZHitJob(objw, zakow, gimv) != -1) {
        OkZSe(objw, zakow->tekipic);
        OkZMot(objw, zakow->tekipic);
        objw->posi[1] += objw->spd[1];
        zakow->timer++;
        zakow->gimspd = 0;
        if (objw->reg3) {
            objw->reg3--;
        }
    }
}
