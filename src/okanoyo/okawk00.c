#include "okanoyo/okzbios.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    WALK_COMMON walkpara;
    s16 myrootno;
    s16 bakerootno;
    s32 myroot;
    s32 bakeroot;
    s16 test;
    s16 testang;
} ZAKO_WALC00;

extern struct {
    u8 unk[0x1C];
    ZAKO_WALC00 *zako_walc00;
} tekidata;

extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern s32 OkRouteHitEZ(OBJWORK *objw, s32 tekipic, s32 zwspd, s64 mcn);
extern void OkSetZakoNomJumpSpd(s16 jumphigh, s16 jumptime, f32 *jumpspd, f32 *juryoku);
extern void OkWalkJumpSub(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkWalkTurnSub(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkWalkFlyTrunSub(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkWalkLandSub(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkgimInit(OBJWORK *objw, s32 tekipic);
extern s32 OkOnikInovol(OBJWORK *objw, s32 timer);
extern void Walk00_Aruki_And_MapHit(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 tekipic, s32 spd);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern void OkHitKloFlick(OBJWORK *objw, HITTBL2 *hit);
extern void OkZWalkSetRot21(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

static void Whai11_Taiki_Sub2(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = zakow->movetbl;

    if (++zakow->count > zakom->zgene.turnint) {
        zakow->wspd = zakom->zgene.hoko ? -zakow->walkpa->walkspd : zakow->walkpa->walkspd;
        if (zakom->zgene.hoko & 0xF) {
            zakow->wspd = -zakom->walkpara.walkspd;
        } else {
            zakow->wspd = zakom->walkpara.walkspd;
        }
        objw->bun0 = 14;
        zakow->timer = 0;
        zakow->count = 0;
    }
}

static void Whai11_Taiki_Sub1(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = zakow->movetbl;
    s32 test;

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 5;
        Whai11_Taiki_Sub2(objw, zakow);
        ZMOTSET(zakow, 1);
    }
    if (objw->reg4 != -1 && zakow->timer > objw->reg4) {
        objw->bun0 = 1;
        ZMOTSET(zakow, 1);
        zakow->timer = -1;
        test = zakom->test;
        if (zakom->test == -1) {
            test = rand() % 5 + 1;
        }
        switch (test) {
            case 1:
                objw->bun0 = 8;
                ZMOTSET(zakow, 8);
                break;
            case 2:
                objw->bun0 = 10;
                ZMOTSET(zakow, 10);
                break;
            case 3:
                objw->bun0 = 13;
                ZMOTSET(zakow, 5);
                break;
            case 4:
                objw->bun0 = 13;
                ZMOTSET(zakow, 6);
                break;
            case 5:
                objw->bun0 = 13;
                ZMOTSET(zakow, 7);
                break;
        }
    }
}

static void Whai11_Taiki_Sub3(OBJWORK *objw, ZAKO_COMMON *zakow) {
}

static void Whai11_Walk_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = &tekidata.zako_walc00[objw->option];
    s32 ret = OkRouteHitEZ(objw, 22, zakow->wspd, zakow->michinori);

    switch (ret) {
        case 0:
            return;
        case 1:
            zakow->wspd = -zakow->wspd;
            zakow->timer = -1;
            return;
    }
    switch (zakom->walkpara.mizo) {
        case 0:
            zakow->wspd = -zakow->wspd;
            zakow->timer = -1;
            break;
        case 1:
            objw->spd[1] = -zakow->jumpspd;
            objw->spd[3] = -zakow->jumpspd;
            objw->bun0 = 2;
            zakow->flag |= 4;
            zakow->timer = -1;
            break;
        case 2:
        default:
            objw->spd[1] = 0.0001f;
            objw->bun0 = 2;
            zakow->flag |= 4;
            zakow->timer = -1;
            break;
    }
}

static void Whai11_Nap_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = zakow->movetbl;

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 12;
        ZMOTSET(zakow, 12);
        zakow->timer = -1;
    } else if (objw->reg4 != -1 && zakow->timer > objw->reg4) {
        objw->bun0 = 9;
        ZMOTSET(zakow, 9);
        zakow->timer = -1;
    }
}

static void Whai11_Wake_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 120) {
        objw->bun0 = 6;
        ZMOTSET(zakow, 0);
        zakow->timer = -1;
    }
}

static void Whai11_Sleep_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = zakow->movetbl;

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 12;
        ZMOTSET(zakow, 12);
        zakow->timer = -1;
    } else if (objw->reg4 != -1 && zakow->timer > objw->reg4) {
        objw->bun0 = 11;
        ZMOTSET(zakow, 11);
        zakow->timer = -1;
    }
}

static void Whai11_Getup_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 20) {
        objw->bun0 = 6;
        ZMOTSET(zakow, 0);
        zakow->timer = -1;
    }
}

static void Whai11_Scare_Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer == 10) {
        OkSetZakoNomJumpSpd(80, 20, &objw->freg0, &objw->freg1);
        objw->freg0 = -objw->freg0;
    }
    if (zakow->timer > 10 && zakow->timer < 30) {
        objw->freg0 += objw->freg1;
        objw->posi[1] += objw->freg0;
    }
    if (zakow->timer == 41) {
        objw->freg0 = 0.0f;
    }
    if (zakow->timer > 51) {
        objw->bun0 = 5;
        ZMOTSET(zakow, 1);
        zakow->timer = -1;
    }
}

static void func_001BB560(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALC00 *zakom = zakow->movetbl;

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 5;
        ZMOTSET(zakow, 1);
        zakow->timer = -1;
    } else if (objw->reg4 != -1 && zakow->timer > objw->reg4) {
        objw->bun0 = 6;
        ZMOTSET(zakow, 0);
        zakow->timer = -1;
    }
}

static void func_001BB5E8(OBJWORK *objw, ZAKO_COMMON *zakow) {
    objw->bun0 = 1;
    zakow->timer = 0;
    zakow->count = 0;
}

static void (*Zako_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL,
    Whai11_Walk_Sub,
    OkWalkJumpSub,
    OkWalkTurnSub,
    OkWalkFlyTrunSub,
    Whai11_Taiki_Sub2,
    Whai11_Taiki_Sub1,
    Whai11_Taiki_Sub3,
    Whai11_Nap_Sub,
    Whai11_Wake_Sub,
    Whai11_Sleep_Sub,
    Whai11_Getup_Sub,
    Whai11_Scare_Sub,
    func_001BB560,
    func_001BB5E8,
    OkWalkLandSub
};

void func_001BB600(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_WALC00 *zakom;
    sceVu0FVECTOR pos;
    s32 mcnbak;

    switch (objw->bun0) {
        case 0:
        case 100: {
            s32 test;
            sceVu0FVECTOR rot;

            OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
            zakow->movetbl = &tekidata.zako_walc00[objw->option];
            zakom = zakow->movetbl;
            zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
            if (objw->reg6 == -1) {
                OkRoute2World2(zakow->gmp, &objw->rtw, pos, zakom->myrootno, zakom->myroot << 12, 1);
            }
            zakow->walkpa = &zakom->walkpara;
            OkSetZakoNomJumpSpd(zakow->walkpa->jumphigh, zakow->walkpa->jumptime, &zakow->jumpspd, &zakow->juryoku);
            zakow->timer = 0;
            zakow->flag = 0;
            zakow->flag2 = -1;
            zakow->count = 0;
            zakow->wspd = 0;
            zakow->look = 0;
            objw->bun0 = 6;
            objw->reg1 = 0;
            objw->reg2 = 0;
            objw->reg4 = zakow->walkpa->tachido;
            if (zakow->juryoku > 0.0f) {
                zakow->gspd = 1.0f;
            } else {
                zakow->gspd = -1.0f;
            }
            if (zakow->tekipic == 89) {
                OkgimInit(objw, zakow->tekipic);
            }
            test = zakom->test;
            if (zakom->test == -1) {
                test = rand() % 5 + 1;
            }
            switch (test) {
                case 1:
                    objw->bun0 = 8;
                    ZMOTSET(zakow, 8);
                    break;
                case 2:
                    objw->bun0 = 10;
                    ZMOTSET(zakow, 10);
                    break;
                case 3:
                    objw->bun0 = 13;
                    ZMOTSET(zakow, 5);
                    break;
                case 4:
                    objw->bun0 = 13;
                    ZMOTSET(zakow, 6);
                    break;
                case 5:
                    objw->bun0 = 13;
                    ZMOTSET(zakow, 7);
                    break;
            }
            GetMichiVec(&objw->rtw, objw->muki);
            if (zakow->wspd < 0 && objw->bun0 != 6) {
                objw->muki[0] = -objw->muki[0];
                objw->muki[1] = -objw->muki[1];
                objw->muki[2] = -objw->muki[2];
            }
            GetMichiRotXY(objw->muki, rot);
            objw->rot[1] = rot[1] + M_PI_180f * zakom->testang;
            NORMRAD(objw->rot[1]);
            objw->reg3 = 0;
            return;
        }
        case 63:
            return;
        case 62:
            OkOnikInovol(objw, objw->reg0);
            objw->reg0++;
            return;
    }

    mcnbak = zakow->michinori;
    COPYVECTOR(pos, objw->posi);
    zakom = zakow->movetbl;
    Zako_Move_Sub[objw->bun0](objw, zakow);
    if (objw->bun0 == 2) {
        zakow->michinori += zakow->wspd;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (zakow->wspd < 0 && objw->bun0 != 6) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    if (objw->bun0 == 2 || objw->bun0 == 1) {
        Walk00_Aruki_And_MapHit(objw, zakow);
    }
    if (objw->gimmick != NULL) {
        OkgimHit(objw, pos, zakow->tekipic, zakow->michinori - mcnbak);
    }
    if (objw->bun0 == 14) {
        objw->bun0 = 1;
    }
    if (OkZHitJob(objw, zakow, zakom) != -1) {
        if (zakow->tekipic == 89 || zakow->tekipic == 90) {
            OkHitKloFlick(objw, OkZakoDefHITTBL2(zakow->tekipic));
        }
        if (objw->bun0 < 8 && objw->bun0 != 6) {
            OkZWalkSetRot21(objw);
        }
        OkZMot(objw, zakow->tekipic);
        objw->posi[1] += objw->spd[1];
        zakow->timer++;
        if (objw->reg3) {
            objw->reg3--;
        }
    }
}
