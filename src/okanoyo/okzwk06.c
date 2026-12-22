#include "okanoyo/okzwk.h"
#include "okanoyo/okzbios.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"

extern s32 OkGetKlorno(void);

s32 OkEzRouteHit(OBJWORK *objw, ZAKO_WORK *zakow, s64 mcn, s32 spd) {
    RT_WRK rtw;
    HITTBL2 hit;
    HITTBL2 *hittbl;
    f32 fy;
    f32 cy;
    s32 ofs;

    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize;
    if (spd < 0) {
        hit.yoff = -hit.yoff;
        hit.ysize = -hit.ysize;
    }
    ofs = spd >= 0 ? hit.len * 8192.0f : hit.len * -8192.0f;
    mcn += spd;
    rtw.rtp = objw->rtw.rtp;
    SetMichinori(&rtw, mcn);
    cy = MichiPosiY(&rtw);
    SetMichinori(&rtw, mcn + ofs);
    fy = MichiPosiY(&rtw);
    if (objw->posi[1] <= cy - 16.0f) {
        return 1;
    }
    if (objw->posi[1] > fy + 16.0f) {
        return 2;
    }
    return -1;
}

void OkZWALK06WaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK06 *zakom = &tekidata.zako_walk06[objw->option];

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 1);
    }
}

void OkZWALK06MoveSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK06 *zakom = &tekidata.zako_walk06[objw->option];
    s32 i;
    s32 zmcndiffb;

    if (zakow->timer < zakom->walkpara.tachido) {
        objw->reg3 += zakow->wspd / zakom->walkpara.tachido;
        zakow->timer++;
    } else {
        objw->reg3 = zakow->wspd;
    }
    if (GetMichiNo(objw->rtw.rtp) == OkGetKlorno()) {
        zmcndiffb = objw->reg2;
        objw->reg2 = OkGetKlomcn() - zakow->michinori;
        if (objw->reg2 >= 0) {
            if (zmcndiffb < 0 && zakow->wspd < 0) {
                objw->reg0 = 1;
            }
        } else if (zmcndiffb >= 0 && zakow->wspd >= 0) {
            objw->reg0 = 1;
        }
    }
    if (objw->reg0) {
        if (zakow->count > zakom->zgene.turnint) {
            ZMOTSET(zakow, 16);
            OkSeOnReq(objw, 18);
            objw->bun0 = 7;
            zakow->timer = 0;
            zakow->count = 0;
        } else {
            zakow->count++;
        }
    } else {
        zakow->count = 0;
    }

    i = 0;
    if (zakow->wspd < 0 && zakom->walkpara.target0 != -1 &&
        (zakow->michinori >> 12) < zakom->walkpara.target0 - (objw->reg4 >> 12)) {
        i = 1;
    } else if (zakow->wspd > 0 && zakom->walkpara.target1 != -1 &&
               (zakow->michinori >> 12) > zakom->walkpara.target1 + (objw->reg4 >> 12)) {
        i = 1;
    }
    if (i) {
        objw->bun0 = 3;
        zakow->timer = 0;
        objw->reg3 = 0;
    }
    if (zakow->tekipic == 58) {
        return;
    }
    switch (OkEzRouteHit(objw, (ZAKO_WORK *)zakow, zakow->michinori, zakow->wspd)) {
        case 1:
            switch (zakom->walkpara.mizo) {
                case 0:
                    objw->bun0 = 3;
                    zakow->timer = 0;
                    objw->reg3 = 0;
                    break;
                case 1:
                    ZMOTSET(zakow, 2);
                    objw->bun0 = 5;
                    zakow->timer = 0;
                    objw->reg3 = 0;
                    objw->spd[1] = -8.0f;
                    break;
                case 2:
                    ZMOTSET(zakow, 2);
                    objw->bun0 = 5;
                    zakow->timer = 0;
                    objw->reg3 = 0;
                    objw->spd[1] = -2.0f;
                    break;
            }
            break;
        case 2:
            objw->bun0 = 3;
            zakow->timer = 0;
            objw->reg3 = 0;
            break;
    }
}

void OkZWALK06TurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    sceVu0FVECTOR muki;
    sceVu0FVECTOR rot;
    s32 sign = -1;

    if (zakow->timer >= 12) {
        ZMOTSET(zakow, 1);
        objw->bun0 = 2;
        zakow->wspd = -zakow->wspd;
        zakow->timer = 0;
        sign = -1;
        objw->reg0 = 0;
    } else {
        zakow->timer++;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (sign * zakow->wspd < 0) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    GetMichiRotXY(objw->muki, rot);
    objw->rot[0] += OkAngDef(objw->rot[0], rot[0]) / 16.0f;
    NORMRAD(objw->rot[0]);
    objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 8.0f;
    NORMRAD(objw->rot[1]);
}

extern void OkZWALK06StopSub(OBJWORK *objw, ZAKO_COMMON *zakow);

void OkZWALK06JumpSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 i;

    objw->spd[1] += zakow->juryoku;
    if (objw->spd[1] > 8.0f) {
        objw->spd[1] = 7.99975f;
    }
    objw->reg3 = zakow->wspd;
    if (objw->spd[1] > 0.0f) {
        sceVu0FVECTOR nor;
        sceVu0FVECTOR vec;
        f32 dy;
        f32 ypos;

        SETVECTOR(vec, objw->posi[0], objw->posi[1] - 11.25f, objw->posi[2], 1.0f);
        SETVECTOR(nor, objw->spd[0], objw->spd[1], objw->spd[2], 1.0f);
        dy = RayCrsJudgzN(vec, nor);
        if (dy != 65535.0f) {
            ypos = vec[1] + dy;
        }
        if (dy != 65535.0f && objw->posi[1] > ypos) {
            i = MichiBunki(&objw->rtw, objw->posi);
            if (i != -1) {
                objw->rtw.rtp = GetMichiAdrs(i);
                zakow->michinori = GetMichinori(&objw->rtw);
            }
            SETVECTOR(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
            objw->posi[1] = ypos;
            objw->bun0 = 2;
            zakow->wspd = -zakow->wspd;
            zakow->timer = 0;
            objw->reg0 = 0;
        }
    }
    objw->spd[3] = objw->spd[1];
    objw->reg3 = zakow->wspd;
}

extern void OkZWALK06LandSub(OBJWORK *objw, ZAKO_COMMON *zakow);

void OkZWALK06SDownSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    sceVu0FVECTOR muki;
    sceVu0FVECTOR rot;
    ZAKO_WALK06 *zakom = &tekidata.zako_walk06[objw->option];
    s32 i;

    objw->reg3 -= zakow->wspd / zakom->walkpara.tachido;
    if (zakow->timer >= zakom->walkpara.tachido) {
        ZMOTSET(zakow, 1);
        objw->bun0 = 3;
        zakow->timer = 0;
    } else {
        zakow->timer++;
    }
    i = 0;
    if (zakow->wspd < 0 && zakom->walkpara.target0 != -1 &&
        (zakow->michinori >> 12) < zakom->walkpara.target0 - (objw->reg4 >> 12)) {
        i = 1;
    } else if (zakow->wspd > 0 && zakom->walkpara.target1 != -1 &&
               (zakow->michinori >> 12) > zakom->walkpara.target1 + (objw->reg4 >> 12)) {
        i = 1;
    }
    if (i) {
        ZMOTSET(zakow, 1);
        objw->bun0 = 3;
        zakow->timer = 0;
        objw->reg3 = 0;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (-zakow->wspd < 0) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    GetMichiRotXY(objw->muki, rot);
    objw->rot[0] += OkAngDef(objw->rot[0], rot[0]) / 16.0f;
    NORMRAD(objw->rot[0]);
    objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 64.0f;
    NORMRAD(objw->rot[1]);
    if (OkEzRouteHit(objw, (ZAKO_WORK *)zakow, zakow->michinori, zakow->wspd) == 2) {
        objw->bun0 = 3;
        zakow->timer = 0;
        objw->reg3 = 0;
    }
}

static void (*Z_Walk06_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL,
    OkZWALK06WaitSub,
    OkZWALK06MoveSub,
    OkZWALK06TurnSub,
    OkZWALK06StopSub,
    OkZWALK06JumpSub,
    OkZWALK06LandSub,
    OkZWALK06SDownSub
};

void Z_Walk06(OBJWORK *objw) {
    ZAKO_WALK06 *zakom = &tekidata.zako_walk06[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR rot;

    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        zakow->mcn = 0;
        objw->reg0 = 0;
        zakow->wspd = zakom->walkpara.walkspd;
        zakow->count = 0;
        zakow->flag &= ~0x8F;
        zakow->flag &= ~0x20;
        zakow->flag2 = -1;
        zakow->gspd = 1.0f;
        objw->reg0 = 0;
        objw->reg4 = zakow->wspd;
        objw->reg5 = 0;
        OkSetZakoNomJumpSpd(zakom->walkpara.jumphigh, zakom->walkpara.jumptime, &zakow->jumpspd, &zakow->juryoku);
        ZMOTSET(zakow, 240);
        objw->bun0 = 1;
        if ((zakow->tekipic == 48 || zakow->tekipic == 58) && OkSeCheck(objw, 64) != 1) {
            OkSeOnReq(objw, 64);
        }
    }
    Z_Walk06_Move_Sub[objw->bun0](objw, zakow);
    if (objw->bun0 != 1 && objw->bun0 != 5) {
        if (objw->reg5 > 18) {
            sceVu0FVECTOR nor;
            sceVu0FVECTOR pos;

            SETVECTOR(nor, 0.0f, -2.0f, 0.0f, 1.0f);
            SETVECTOR(pos, objw->posi[0], objw->posi[1] - 1.0f, objw->posi[2], 1.0f);
            abSetBoardEffectA(objw->posi, nor, 1);
            objw->reg5 = 0;
        } else {
            objw->reg5++;
        }
    }
    OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, zakow->mcn, objw->bun0 != 5);
    if (zakow->tekipic == 48) {
        objw->posi[1] -= 80.0f;
    }
    zakow->mcn += objw->reg3;
    zakow->michinori += objw->reg3;
    if (objw->bun0 != 7 && objw->bun0 != 3) {
        GetMichiVec(&objw->rtw, objw->muki);
        if (zakow->wspd < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        GetMichiRotXY(objw->muki, rot);
        objw->rot[0] += OkAngDef(objw->rot[0], rot[0]) / 16.0f;
        objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 16.0f;
        NORMRAD(objw->rot[0]);
        NORMRAD(objw->rot[1]);
    }
    if (OkZHitJob(objw, zakow, zakom) != -1) {
        OkZSe(objw, zakow->tekipic);
        OkZMot(objw, zakow->tekipic);
        objw->posi[1] += objw->spd[1];
    }
}
