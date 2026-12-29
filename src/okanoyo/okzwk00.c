#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "take/object.h"
#include "hoshino/h_gamesnd.h"

typedef struct {
    ZAKO_BORN zgene;
    WALK_COMMON walkpara;
} ZAKO_WALK00;

extern struct {
    u8 unk[8];
    ZAKO_WALK00 *zako_walk00;
} tekidata;

extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkSetZakoNomJumpSpd(s16 jumphigh, s16 jumptime, f32 *jumpspd, f32 *juryoku);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkModelSet2T(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralsT(OBJWORK *objw);
extern s32 OkOnikInovol(OBJWORK *objw, s32 timer);
extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern void OkZWalkSetRot21(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void abSetBuppyA(sceVu0FVECTOR posi);
extern s32 OkGetKlorno(void);
extern s32 OkGetKlomcn(void);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern void abSetBoardEffectA(sceVu0FVECTOR posi, sceVu0FVECTOR normal, s32 material);
extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern void OkTObjScaleffo(sceVu0FVECTOR out, f32 rad, f32 mult, f32 org);
extern void gimLoop2(OBJWORK *objw);
extern void gimLoop3(OBJWORK *objw);
extern void OkModelSetBigT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern void abDrawFlaer(sceVu0FVECTOR posi, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

void OkWalkWalkSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK00 *zakom = zakow->movetbl;
    RT_WRK rtw;
    HITTBL2 *hittbl;
    HITTBL2 hit;
    f32 fy;
    f32 cy;
    s32 ofs;
    f32 ypos;

    objw->reg4 = 0;
    objw->spd[1] = 0.0f;
    if (GetMichiNo(objw->rtw.rtp) == OkGetKlorno()) {
        objw->reg2 = OkGetKlomcn() - zakow->michinori;
        if (zakom->zgene.turnint >= 0 && zakow->furimuki >= zakom->zgene.turnint) {
            objw->bun0 = 3;
            zakow->timer = -1;
            objw->reg0 = 0;
            zakow->furimuki = 0;
        } else if (objw->reg0) {
            zakow->furimuki++;
        }
    } else {
        objw->reg0 = zakow->furimuki = 0;
    }

    if (zakom->walkpara.tachido >= 0 && zakom->walkpara.tachido <= zakow->timer) {
        objw->bun0 = 5;
        ZMOTSET(zakow, 5 + rand() % 3);
        zakow->count = 0;
        zakow->timer = -1;
    }
    if (zakow->gmp != NULL) {
        return;
    }
    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize;
    if (zakow->gspd < 0.0f) {
        hit.yoff = -hit.yoff;
        hit.ysize = -hit.ysize;
    }
    ofs = zakow->wspd >= 0 ? hit.len * 4096.0f : hit.len * -4096.0f;
    rtw.rtp = objw->rtw.rtp;
    SetMichinori(&rtw, zakow->michinori);
    SetMichinori(&rtw, zakow->michinori + zakow->wspd);
    cy = MichiPosiY(&rtw);
    SetMichinori(&rtw, zakow->michinori + ofs + zakow->wspd);
    fy = MichiPosiY(&rtw);
    ypos = objw->posi[1];
    if (ypos >= cy - 16.0f && ypos < fy + 16.0) {
        return;
    }
    if (ypos > fy + 16.0) {
        objw->bun0 = 3;
        ZMOTSET(zakow, 3);
        zakow->timer = -1;
        return;
    }
    switch (zakom->walkpara.mizo) {
        case 0:
            objw->bun0 = 3;
            ZMOTSET(zakow, 3);
            zakow->timer = -1;
            break;
        case 1:
            objw->spd[1] = -zakow->jumpspd;
            objw->bun0 = 2;
            zakow->flag |= 4;
            ZMOTSET(zakow, 2);
            zakow->timer = -1;
            break;
        case 2:
        default:
            objw->spd[1] = 0.0001f;
            objw->bun0 = 2;
            zakow->flag |= 4;
            ZMOTSET(zakow, 2);
            zakow->timer = -1;
            break;
    }
}

void OkWalkRefSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    RT_WRK rtw;
    f32 fy;
    f32 cy;
    s32 mcn;
    HITTBL2 *hittbl;
    HITTBL2 hit;
    s32 ofs;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR pos;

    objw->reg5 -= 512;
    if (objw->reg5 < 0) {
        zakow->timer = 0;
        objw->reg5 = 0;
        objw->bun0 = 1;
        ZMOTSET(zakow, 1);
    }
    SETVECTOR(norm, 0.0f, -1.0f, 0.0f, 1.0f);
    SETVECTOR(pos, objw->posi[0], objw->posi[1] - 1.0f, objw->posi[2], 1.0f);
    if ((SysGbl.irqc & 15) == 15) {
        abSetBoardEffectA(objw->posi, norm, 1);
    }
    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize;
    if (zakow->gspd < 0.0f) {
        hit.yoff = -hit.yoff;
        hit.ysize = -hit.ysize;
    }
    ofs = objw->reg1 >= 0 ? hit.len * 4096.0f : hit.len * -4096.0f;
    mcn = objw->reg5 * objw->reg1;
    rtw.rtp = objw->rtw.rtp;
    SetMichinori(&rtw, zakow->michinori + mcn);
    cy = MichiPosiY(&rtw);
    SetMichinori(&rtw, zakow->michinori + mcn + ofs);
    fy = MichiPosiY(&rtw);
    if (objw->posi[1] >= cy - 16.0f && objw->posi[1] < fy + 16.0) {
        return;
    }
    if (objw->posi[1] < cy - 16.0f) {
        objw->spd[1] = -2.0001f;
        objw->bun0 = 2;
        zakow->flag |= 4;
        zakow->timer = -1;
        objw->reg4 = 1;
        objw->reg5 = 12288;
    } else {
        zakow->timer = 0;
        objw->reg5 = 0;
        objw->bun0 = 1;
        ZMOTSET(zakow, 1);
    }
}

void setZwalk00Jump(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;

    objw->spd[1] = -zakow->jumpspd;
    objw->bun0 = 12;
    zakow->flag |= 4;
    zakow->timer = -1;
    ZMOTSET(zakow, 2);
    zakow->furimuki = objw->reg0 = 0;
}

void OkWalkJumpSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 i;
    s32 sign = zakow->juryoku > 0.0f ? 1 : -1;

    if (zakow->flag & 4) {
        objw->spd[1] += 0.25;
        zakow->flag &= ~4;
    }
    objw->spd[1] += zakow->juryoku;
    switch (zakow->tekipic) {
        case 12:
        case 13:
            break;
        default:
            if (objw->spd[1] * sign > 8.0f) {
                objw->spd[1] = 7.99975f * sign;
            }
    }
    if (objw->spd[1] * sign > 0.0f) {
        sceVu0FVECTOR nor;
        sceVu0FVECTOR vec;
        sceVu0FVECTOR rnor;
        u32 hitcolor;
        f32 dy;
        f32 ypos;

        SETVECTOR(vec, objw->posi[0], objw->posi[1] - 11.25f * sign, objw->posi[2], 1.0f);
        SETVECTOR(nor, objw->spd[0], objw->spd[1], objw->spd[2], 1.0f);
        sceVu0AddVector(nor, nor, vec);
        dy = RayCrsJudgzNLcol(vec, nor, &hitcolor, rnor);
        if (dy != 65535.0f) {
            ypos = vec[1] + dy * sign;
        }
        if (dy != 65535.0f && objw->posi[1] * sign > ypos * sign) {
            i = MichiBunki(&objw->rtw, objw->posi);
            if (i != -1) {
                objw->rtw.rtp = GetMichiAdrs(i);
                zakow->michinori = GetMichinori(&objw->rtw);
            }
            zakow->flag &= ~4;
            objw->spd[0] = objw->spd[2] = 0.0f;
            objw->spd[1] = 0.0f;
            objw->posi[1] = ypos;
            if (objw->bun0 == 4) {
                objw->bun0 = 3;
                ZMOTSET(zakow, 3);
            } else {
                objw->bun0 = 15;
                ZMOTSET(zakow, 4);
                zakow->timer = -1;
                objw->reg5 = 0;
            }
        }
        if (dy < 20.0f) {
            switch ((s32)hitcolor) {
                case 0xFF:
                case 0x8000:
                case 0x800000:
                case 0xFF0000:
                case 0xFFFF00:
                    objw->hitram |= 0x20;
                    break;
            }
        }
    }
    objw->spd[3] = objw->spd[1];
    objw->reg5 -= 128;
    if (objw->reg5 < 0) {
        objw->reg5 = 0;
    }
}

void OkWalkTurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    objw->rot[1] += M_PIf / 30.0f;
    NORMRAD(objw->rot[1]);
    if (zakow->timer >= 29) {
        zakow->wspd = -zakow->wspd;
        zakow->furimuki = 0;
        objw->reg0 = 0;
        zakow->timer = -1;
        zakow->flag &= ~3;
        objw->bun0 = 1;
        ZMOTSET(zakow, 1);
        GetMichiVec(&objw->rtw, objw->muki);
    }
}

void OkWalkFlyTrunSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OkWalkJumpSub(objw, zakow);
    if (objw->bun0 == 4 && zakow->timer >= 30) {
        zakow->wspd = -zakow->wspd;
        objw->spd[0] = 0.0f;
        zakow->furimuki = objw->reg0 = 0;
        zakow->flag &= ~3;
        objw->bun0 = 2;
        objw->rot[1] = atan2(-objw->muki[0], -objw->muki[2]) + M_PIf;
        NORMRAD(objw->rot[1]);
        ZMOTSET(zakow, 2);
    }
}

void OkWalkStopSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 hoko = 1;
    ZAKO_WALK00 *zakom = zakow->movetbl;

    if (zakow->timer >= 96) {
        switch (zakom->zgene.hoko >> 4) {
            case 0:
                objw->bun0 = 1;
                ZMOTSET(zakow, 1);
                break;
            case 2:
                hoko = rand() % 1;
                // fall through
            case 1:
                hoko = rand() % 2;
                if (hoko) {
                    objw->bun0 = 3;
                    ZMOTSET(zakow, 3);
                } else {
                    objw->bun0 = 1;
                    ZMOTSET(zakow, 1);
                }
                break;
        }
        zakow->timer = -1;
        zakow->furimuki = objw->reg0 = 0;
    }
}

void OkWalkStandbySub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK00 *zakom = zakow->movetbl;

    if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot) || (zakow->flag & 0x10)) {
        objw->bun0 = 1;
        zakow->flag &= ~0x10;
        ZMOTSET(zakow, 1);
        if (zakom->zgene.hoko & 0xF) {
            zakow->wspd = -zakom->walkpara.walkspd;
            objw->reg2 = -1;
        } else {
            zakow->wspd = zakom->walkpara.walkspd;
            objw->reg2 = 1;
        }
    }
}

void OkWalkLandSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (zakow->timer > 10) {
        objw->bun0 = 1;
        zakow->timer = -1;
        ZMOTSET(zakow, 1);
    }
}

void OkScaleffXZ2(OBJWORK *objw, f32 rad, f32 mult, f32 base, f32 itp) {
    objw->ang[2] = (base + sinf(rad) * mult) * itp + base * (1.0f - itp);
    objw->ang[0] = (base + cosf(rad) * mult) * itp + base * (1.0f - itp);
    objw->ang[1] = objw->ang[0];
    objw->ang[3] = 0.0f;
}

void OkScaleffXZ2A(OBJWORK *objw, f32 rad, f32 mult) {
    objw->ang[1] *= 1.0f - sinf(rad) * mult;
}

void OkScaleffXZ2AN(OBJWORK *objw, f32 rad, f32 mult) {
    objw->ang[1] *= 1.0f - sinf(rad) * mult;
    objw->ang[0] *= 1.0f - cosf(rad) * mult;
    objw->ang[2] = objw->ang[0];
}

void OkWalkBalloonSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OBJWORK *klo = OkGetGimRideKlo(objw);
    f32 h;
    sceVu0FVECTOR scale;

    if (klo != NULL && objw->stat == 0) {
        objw->freg0 = 90.0f;
        objw->freg2 = 0.0f;
    }
    if (klo != NULL) {
        objw->stat = 1;
    } else {
        objw->stat = 0;
    }
    if (objw->freg0 != 0.0f) {
        if (objw->stat == 1) {
            h = sinf(objw->freg2) * objw->freg0 / 180.0f;
            objw->freg2 += M_PIf / 30.0f;
        } else {
            h = sinf(objw->freg2) * objw->freg0 / 120.0f;
            objw->freg2 += M_PIf / 15.0f;
        }
        NORMRAD(objw->freg2);
        OkTObjScaleffo(scale, objw->freg2, h, OkBallonDefScale(zakow->tekipic) * 1.2f);
        COPYVECTOR(objw->ang, scale);
        SetObjScale(((tOBJECT2 *)objw->_hOp)->pSfx, scale);
        objw->freg0--;
    }
    gimLoop2(objw);
    if (zakow->timer > 180) {
        objw->bun0 = 14;
        zakow->timer = -1;
        objw->freg0 = 0.0f;
    }
}

void OkWalkBalloon1Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    f32 h;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;

    h = sinf(objw->freg2) * 60.0f / 120.0f;
    objw->freg2 += M_PIf / 30.0f;
    NORMRAD(objw->freg2);
    OkTObjScaleffo(scale, objw->freg2, h, OkBallonDefScale(zakow->tekipic) * 1.2f);
    COPYVECTOR(objw->ang, scale);
    SetObjScale(((tOBJECT2 *)objw->_hOp)->pSfx, scale);
    objw->freg0++;
    if (zakow->timer <= 120) {
        gimLoop2(objw);
    }
    if (zakow->timer == 108) {
        COPYVECTOR(pos, objw->posi);
        pos[1] -= 40.0f;
    }
    if (zakow->timer == 120) {
        gimLoop3(objw);
    }
    if (zakow->timer > 120) {
        zakow->timer = -1;
        objw->bun0 = 1;
        OkModelSetBigT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        ZMOTSET(zakow, 1);
        objw->prty = 0;
        if (objw->gimmick != NULL) {
            freemem(objw->gimmick);
            objw->gimmick = NULL;
        }
    }
}

void OkparalyzSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
}

void Walk00_Aruki_And_MapHit(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (objw->reg6 & 0x2000) {
        return;
    }
    if (objw->bun0 == 7) {
        zakow->michinori += objw->reg5 * objw->reg1;
        SetMichinori(&objw->rtw, zakow->michinori);
        MichiPosi(&objw->rtw, objw->posi);
    }
    if (objw->bun0 != 2 && objw->bun0 != 1) {
        return;
    }
    if (objw->spd[0] != 0.0f) {
        MichiMove(&objw->rtw, objw->spd[0]);
        zakow->michinori += objw->spd[0];
    } else {
        zakow->michinori += zakow->wspd;
        if (objw->reg5 != 0) {
            zakow->michinori += objw->reg1 * objw->reg5;
        } else if (objw->bun0 == 2 && objw->reg4 == 0) {
            zakow->michinori += zakow->wspd;
        }
        SetMichinori(&objw->rtw, zakow->michinori);
    }
    if (objw->bun0 == 1) {
        MichiPosi(&objw->rtw, objw->posi);
        return;
    }
    OkMichiPosi2(&objw->rtw, objw->posi);
}

void DrawOinkTestZ(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    s32 red;
    f32 r;
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR pos;
    f32 time = zakow->bomtimer;

    red = zakow->bomtimer / 300 * 255;
    SETVECTOR(c0, 255, 255, 255, 128);
    SETVECTOR(c1, 255, 0, red, 0);
    COPYVECTOR(pos, objw->posi);
    if (objw->stat0 == 3) {
        pos[1] -= 20.0f;
    }
    if (zakow->bomtimer < 240) {
        r = sinf(M_PIf / (time / 1920.0f)) * 20.0f;
        abDrawFlaer(pos, 20.0f + r, c0, c1, -30.0f);
    } else {
        abDrawFlaer(pos, 20.0f, c0, c1, -30.0f);
    }
}

static void (*Z_Walk00_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkWalkWalkSub, OkWalkJumpSub, OkWalkTurnSub, OkWalkFlyTrunSub,
    OkWalkStopSub, OkWalkStandbySub, OkWalkRefSub, NULL, NULL, NULL, NULL,
    OkWalkJumpSub, OkWalkBalloonSub, OkWalkBalloon1Sub, OkWalkLandSub, OkparalyzSub
};

void Z_Walk00(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_WALK00 *zakom;
    s32 turn;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR pos;
    sceVu0FMATRIX mtx;

    if (objw->bun0 == 0) {
        zakow->movetbl = &tekidata.zako_walk00[objw->option];
        zakom = zakow->movetbl;
        if (objw->reg6 != -1 && objw->reg6 & 0x2000) {
            zakow->gmp = OkGetGimOBJWORK(objw->reg6);
            objw->posi[1] = zakow->gmp->posi[1];
        }
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        OkSetZakoNomJumpSpd(zakom->walkpara.jumphigh, zakom->walkpara.jumptime, &zakow->jumpspd, &zakow->juryoku);
        if (zakow->juryoku < 0.0f) {
            zakow->gspd = -1.0f;
        } else {
            zakow->gspd = 1.0f;
        }
        objw->bun0 = 6;
        zakow->wspd = 0;
        zakow->flag &= ~0xBF;
        zakow->look = zakom->zgene.look;
        zakow->flag2 = -1;
        zakow->timer = 0;
        zakow->furimuki = 0;
        objw->reg4 = 0;
        objw->reg1 = 0;
        objw->reg0 = 0;
        zakow->bomtimer = 0;
        zakow->test0 = 0;
        switch (zakow->tekipic) {
            default:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                break;
            case 12:
            case 13:
            case 22:
            case 30:
                OkModelSet2T(objw, zakow->tekipic, OkDrawGeneralsT, OkDrawGeneralMirT);
                break;
            case 29:
            case 47:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                objw->prty = 16;
                break;
        }
        if (zakow->tekipic == 22 || zakow->tekipic == 30) {
            zakow->flag &= ~0x20;
        }
        ZMOTSET(zakow, 240);
    }
    zakom = zakow->movetbl;
    zakow->gimspd = 0;
    if (objw->bun0 == 63) {
        return;
    }
    if (objw->bun0 == 62) {
        OkOnikInovol(objw, objw->reg0);
        objw->reg0++;
        return;
    }
    Z_Walk00_Move_Sub[objw->bun0](objw, zakow);
    if (zakow->tekipic == 38 && OkGetDistanceXYZ(objw->posi, klo->posi) < 150.0f && objw->dreff != DrawOinkTestZ) {
        objw->dreff = DrawOinkTestZ;
        zakow->bomtimer = 300;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (zakow->wspd < 0 && objw->bun0 != 6) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    if (!(objw->reg6 & 0x2000)) {
        if (objw->bun0 == 2 || objw->bun0 == 1) {
            turn = 0;

            if (zakow->wspd < 0 && zakom->walkpara.target0 != -1 && (zakow->michinori >> 12) < zakom->walkpara.target0) {
                turn = 1;
            } else if (zakow->wspd > 0 && zakom->walkpara.target1 != -1 && (zakow->michinori >> 12) > zakom->walkpara.target1) {
                turn = 1;
            }
            if (turn != 0) {
                objw->bun0 = 3;
                ZMOTSET(zakow, 3);
                objw->reg0 = 0;
                zakow->timer = -1;
            }
            Walk00_Aruki_And_MapHit(objw, zakow);
            objw->freg7 = objw->posi[1];
        }
    } else {
        GIMM_COMMON *gim = zakow->gmp->work;
        s32 mcn;
        s32 spd;

        // The port also uses the same route distance for both types of platform.
        if (gim->gmp == NULL) {
            mcn = zakow->michinori;
        } else {
            mcn = zakow->michinori;
        }

        if (objw->bun0 == 2 || objw->bun0 == 1) {
            turn = 0;

            if (zakow->wspd < 0 && zakom->walkpara.target0 != -1 && (mcn >> 12) < zakom->walkpara.target0) {
                turn = 1;
            } else if (zakow->wspd > 0 && zakom->walkpara.target1 != -1 && (mcn >> 12) > zakom->walkpara.target1) {
                turn = 1;
            }
            if (turn != 0) {
                objw->bun0 = 3;
                ZMOTSET(zakow, 3);
                objw->reg0 = 0;
                zakow->timer = -1;
            }
        }
        spd = (objw->bun0 == 2 || objw->bun0 == 1) ? zakow->wspd : 0;
        OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, zakow->michinori, spd, 0);
        objw->posi[0] += zakow->gmp->spd[0];
        objw->posi[1] += zakow->gmp->spd[1];
        objw->posi[2] += zakow->gmp->spd[2];
        if (gim->gmp == NULL) {
            zakow->michinori += zakow->gmp->reg3 + spd;
        } else {
            zakow->michinori += spd;
        }
        objw->freg7 = objw->posi[1];
    }
    if (objw->bun0 == 7) {
        Walk00_Aruki_And_MapHit(objw, zakow);
    }
    if (OkZHitJob(objw, zakow, zakom) == -1) {
        return;
    }
    if (objw->bun0 == 1 && zakow->tekipic == 12) {
        if ((zakow->test0 & 0xFF) >= 10) {
            f32 y = -3.0f;
            SETVECTOR(norm, 0.0f, y, 0.0f, 1.0f);
            COPYVECTOR(pos, objw->posi);
            abSetBoardEffectA(pos, norm, 1);
            zakow->test0 = (zakow->test0 & 0x4000) ^ 0x4000;
        } else {
            zakow->test0++;
        }
    }
    objw->posi[1] += objw->spd[1];
    if (objw->bun0 != 13 && objw->bun0 != 14 && objw->bun0 != 3) {
        if (objw->bun0 == 1) {
            f32 div = 16.0f;
            if (objw->rtw.rtp != NULL) {
                GetMichiRotXY(objw->muki, mtx[0]);
            }
            if ((objw->reg6 & 0x2000) && GameGbl.vision == 0x605) {
                mtx[0][1] += zakow->gmp->rot[1] + M_PIf;
                NORMRAD(mtx[0][1]);
            }
            objw->rot[1] += OkAngDef(objw->rot[1], mtx[0][1]) / div;
            NORMRAD(objw->rot[1]);
            if (zakow->juryoku < 0.0f) {
                objw->rot[2] = M_PIf;
            }
        } else {
            OkZWalkSetRot21(objw);
        }
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    if (objw->dreff == DrawOinkTestZ) {
        if (zakow->bomtimer == 0) {
            objw->bun0 = 62;
            objw->reg0 = 0;
            abSetBuppyA(objw->posi);
            hSeKeyOn(0xC806402A0A802, objw->posi, 0);
        }
        zakow->bomtimer--;
        objw->stat = zakow->bomtimer;
    }
    zakow->timer++;
}
