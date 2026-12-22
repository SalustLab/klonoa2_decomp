#include "okanoyo/okzwk.h"
#include "nakano/route.h"

typedef struct {
    s16 xzdis;
    s16 ydis;
    u16 timer;
    u16 count;
    s16 flag;
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    void *movetbl;
    s16 look;
    s16 bomtimer;
    s32 motno;
    OBJWORK *prt;
    s32 seno[4];
    s32 sedat[4];
    OBJWORK *movebox;
    f32 gspd;
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    void *mp0;
    void *mp1;
    s16 res0;
    s16 res1;
    f32 jumpspd;
    s32 pad0;
    f32 juryoku;
    s64 otoM;
    s32 pad1;
    s16 plc;
    s16 rtn;
    s32 mcn;
    s32 wspd;
    s32 michinori;
    s32 furimuki;
    WALK_COMMON *walkpa;
    s32 wsbuf;
    s32 test0;
    s32 test1;
    HITTBL2 hittbl2;
    RT_WRK rtw;
} ZAKO_WORK5;

extern s32 OkLoopDiechk(s8 bake, s8 nbake, OBJWORK *objw, ZAKO_WORK5 *zakow);
extern void OkModelSet2T(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralsT(OBJWORK *objw);
extern OBJWORK *SetTornado(void);
extern void OkZWalkSetRot21a(OBJWORK *objw, RT_WRK *rtw);
extern s32 OkGetMotStat(ZAKO_COMMON *zakow);
extern void SetTornadoTrans(OBJWORK *objw, sceVu0FVECTOR pos);

extern void testdraw(OBJWORK *objw);

void OkWalk10WalkSub(OBJWORK *objw, ZAKO_WORK5 *zakow) {
    f32 sf = sinf(M_TWOPIf * zakow->timer / 30.0f);
    f32 cf = cosf(M_TWOPIf * zakow->timer / 30.0f);

    objw->freg1 = sf * 20.0f;
    objw->freg0 = cf / 20.0f;
    objw->freg2 = 0.0f;
    if (zakow->timer >= 30) {
        zakow->timer = 0;
    } else {
        zakow->timer++;
    }
}

void OkWalk10StandbySub(OBJWORK *objw, ZAKO_WORK5 *zakow) {
    ZAKO_WALK10 *zakom = zakow->movetbl;

    if (!OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        return;
    }
    objw->bun0 = 1;
    zakow->flag &= ~0x10;
    zakow->timer = 0;
    if (zakow->tekipic != 227) {
        ZMOTSET(zakow, 1);
    }
    switch (GameGbl.vision >> 8) {
        case 5:
            if (zakow->tekipic == 28) {
                OkSeOnReq(objw, 18);
            } else {
                OkSeOnReq(objw, 26);
            }
            break;
        case 10:
            OkSeOnReq(objw, 27);
            break;
        case 14:
            OkSeOnReq(objw, 28);
            break;
        default:
            OkSeOnReq(objw, 29);
            break;
    }
    if (zakom->zgene.hoko & 0xF) {
        zakow->wspd = -zakow->walkpa->walkspd;
    } else {
        zakow->wspd = zakow->walkpa->walkspd;
    }
}

void Walk10_Aruki_And_MapHit(OBJWORK *objw, ZAKO_WORK5 *zakow) {
    zakow->michinori += zakow->wspd;
    SetMichinori(&zakow->rtw, zakow->michinori);
    MichiPosi(&zakow->rtw, objw->posi);
    objw->rtw.mcn = zakow->michinori;
}

static void (*Z_Walk10_Move_Sub[])(OBJWORK *, ZAKO_WORK5 *) = {
    NULL, OkWalk10WalkSub, NULL, NULL, NULL, NULL, OkWalk10StandbySub, NULL, NULL, NULL
};

void Z_Walk10(OBJWORK *objw) {
    ZAKO_WORK5 *zakow = objw->work;
    ZAKO_WALK10 *zakom;
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR rotbak;
    // Inferred from the gap before norm at sp+0x20 and the Walk06 turn handlers.
    sceVu0FVECTOR muki;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR pos;
    s32 mcn = OkGetKlomcn();
    s32 diff;
    f32 def;

    if (objw->bun0 == 0) {
        zakow->movetbl = &tekidata.zako_walk10[objw->option];
        zakom = zakow->movetbl;
        zakow->michinori = OkRoute2World2(zakow->gmp, &zakow->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        if (OkLoopDiechk(zakom->zgene.bake, zakom->zgene.nbake, objw, zakow) != 1) {
            return;
        }
        zakow->walkpa = &zakom->walkpara;
        objw->bun0 = 6;
        zakow->wspd = 0;
        zakow->flag &= ~0x8F;
        zakow->flag &= ~0x20;
        zakow->look = zakom->zgene.look;
        zakow->flag2 = -1;
        zakow->timer = 0;
        zakow->juryoku = 1.0f;
        zakow->gspd = 1.0f;
        objw->freg1 = 0.0f;
        switch (zakow->tekipic) {
            case 12:
            case 13:
                OkModelSet2T(objw, zakow->tekipic, OkDrawGeneralsT, NULL);
                ZMOTSET(zakow, 240);
                break;
            default:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, NULL);
                ZMOTSET(zakow, 240);
                break;
            case 28:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, NULL);
                ZMOTSET(zakow, 31);
                break;
            case 54:
                if (!objw->reg4) {
                    objw->reg4 = (s32)SetTornado();
                }
                objw->draw = testdraw;
                break;
            case 40:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, NULL);
                ZMOTSET(zakow, 1);
                break;
        }
        objw->reg0 = 0;
        objw->reg1 = 0;
        objw->reg2 = mcn;
        objw->rtw = klo->rtw;
        MichiBunki1(&objw->rtw, objw->posi, objw->rtw.rtp);
        GetMichiVec(&zakow->rtw, objw->muki);
        if (zakow->wspd < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        switch (zakow->tekipic) {
            case 48:
            case 54:
            case 58:
                if (OkSeCheck(objw, 64) != 1) {
                    OkSeOnReq(objw, 64);
                }
                break;
            default:
                GetMichiRotXY(objw->muki, objw->rot);
                break;
        }
    }
    zakom = zakow->movetbl;
    if (objw->bun0 == 63) {
        return;
    }
    diff = mcn - objw->reg2;
    Z_Walk10_Move_Sub[objw->bun0](objw, zakow);
    if (objw->bun0 != 6) {
        COPYVECTOR(rotbak, objw->rot);
        GetMichiVec(&zakow->rtw, objw->muki);
        if (zakow->wspd < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        if (zakom->lim0 != -1) {
            if (diff < zakom->lim0) {
                zakow->wspd = zakom->spd0;
            } else if (diff > zakom->lim1) {
                zakow->wspd = zakom->spd1;
            } else {
                s64 range = zakom->lim1 - zakom->lim0;
                s64 dist = diff - zakom->lim0;
                s64 spd = zakom->spd0 * (range - dist) + zakom->spd1 * dist;

                zakow->wspd = spd / range;
            }
        }
        Walk10_Aruki_And_MapHit(objw, zakow);
        if ((objw->reg0 & 0xFF) >= 10 && zakow->tekipic != 227) {
            sceVu0FMATRIX mtx;
            f32 height;
            s32 type;

            height = zakow->tekipic == 28 ? -6.0f : -3.0f;
            SETVECTOR(norm, 0.0f, height, 0.0f, 1.0f);
            COPYVECTOR(pos, objw->posi);
            switch (GameGbl.vision >> 8) {
                case 5:
                    type = 1;
                    break;
                case 10:
                    type = 0;
                    break;
                case 14:
                    type = 2;
                    break;
                default:
                    type = 0;
                    break;
            }
            abSetBoardEffectA(pos, norm, type);
            objw->reg0 = (objw->reg0 & 0x4000) ^ 0x4000;
        } else {
            objw->reg0++;
        }
    }

    if (zakow->tekipic == 28) {
        sceVu0FVECTOR rot;

        GetMichiRotXY(objw->muki, rot);
        objw->rot[0] += objw->freg0;
        objw->rot[1] += OkAngDef(objw->rot[1], rot[1]) / 32.0f;
        objw->rot[2] = 0.0f;
        NORMRAD(objw->rot[0]);
        NORMRAD(objw->rot[1]);
        objw->posi[1] += objw->freg1;
    }
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        return;
    }
    objw->rtw = klo->rtw;
    MichiBunki1(&objw->rtw, objw->posi, objw->rtw.rtp);
    OkZWalkSetRot21a(objw, &zakow->rtw);
    if (zakow->tekipic == 48) {
        objw->rot[0] = 0.0f;
    }
    // Retail also reads rotbak in standby, before testing bun0 again.
    def = OkAngDef(objw->rot[1], rotbak[1]);
    if (objw->bun0 != 6 && zakow->tekipic != 227) {
        if (def > 0.01f) {
            if (OkGetMotStat((ZAKO_COMMON *)zakow) != 33 && objw->reg1 > 42) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 33);
            }
        } else if (def > 0.001f) {
            if (OkGetMotStat((ZAKO_COMMON *)zakow) != 35 && objw->reg1 > 42) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 35);
            }
        } else if (def < -0.01f) {
            if (OkGetMotStat((ZAKO_COMMON *)zakow) != 32 && objw->reg1 > 42) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 32);
            }
        } else if (def < -0.001f) {
            if (OkGetMotStat((ZAKO_COMMON *)zakow) != 34 && objw->reg1 > 42) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 34);
            }
        } else if (OkGetMotStat((ZAKO_COMMON *)zakow) != 1) {
            objw->reg1 = 0;
            ZMOTSET(zakow, 1);
        }
    }
    objw->reg1++;
    if (zakow->tekipic == 54) {
        SetTornadoTrans((OBJWORK *)objw->reg4, objw->posi);
    }
    OkZMot(objw, zakow->tekipic);
    OkZSe(objw, zakow->tekipic);
    objw->reg2 = mcn;
}
