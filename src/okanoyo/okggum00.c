#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "nakano/route.h"

typedef struct { // 0x40
    ZAKO_BORN zgene;
    s32 mcn1;
    f32 ypos1;
    s32 wait;
    s32 move;
    s32 tofs;
    s32 stop;
    s32 time;
    s32 type;
    s32 mcn0;
    f32 ypos0;
    s32 wspd;
    s32 dcnt;
} GIMM_GUM00;

typedef struct {
    u8 unk0[0x68];
    GIMM_GUM00 *gimm_gum00;
    u8 unk6C[0x74];
} TEKI_DATA;

typedef struct { // 0xF0
    u8 unk0[0xA];
    s16 flag2;
    s16 flag3;
    s16 itempic;
    void *movetbl;
    s16 look;
    s16 defbai;
    s32 motno;
    u8 unk1C[0x68];
    s16 res0;
    s16 res1;
    s16 res2;
    s16 res3;
    u8 unk8C[0x14];
    s32 movmcn;
    s32 timer1;
    s32 mcn;
    u8 unkAC[0x14];
    sceVu0FVECTOR scale;
    f32 itpst;
    f32 compos;
    f32 comspd;
    f32 zfbkspd;
    s32 test0;
    s32 zmcnbak;
} ITEM_WORK3;

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

extern TEKI_DATA tekidata;
extern s32 OkjumpTrg;
extern f32 OkfMoveSetPos(s32 mcn0, s32 mcn1, s32 now);
extern f32 OkfGetDis(f32 xdis, f32 ydis);
extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern OBJWORK *OkGetKloPtr2(void);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *zhit);
extern void OkSetKloRoute(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));

f32 OkfMoveInit2(OBJWORK *objw, s32 mcn0, s32 mcn1, s32 now, f32 ypos0, f32 ypos1, s32 spd) {
    f32 xdis;
    f32 ydis;
    ITEM_WORK3 *buff = objw->work;

    if (mcn0 == mcn1) {
        buff->compos = OkfMoveSetPos(ypos0, ypos1, objw->posi[1]);
    } else {
        buff->compos = OkfMoveSetPos(mcn0, mcn1, now);
    }
    xdis = (f32)mcn1 - (f32)mcn0;
    ydis = ypos1 - ypos0;
    buff->comspd = (f32)spd / 4096.0f / OkfGetDis(xdis, ydis);
    return fabs(buff->comspd);
}

f32 OkFrtMove2(OBJWORK *objw, ITEM_WORK3 *buff, f32 pos, f32 spd, f32 t0, f32 t1, f32 y0, f32 y1) {
    long mcn;

    pos += spd;
    mcn = t1 * pos + t0 * (1.0f - pos);
    if (t0 == t1) {
        mcn = t0;
    }
    buff->mcn = mcn;
    SetMichinori(&objw->rtw, buff->mcn);
    MichiMove(&objw->rtw, 0);
    OkMichiPosi2(&objw->rtw, objw->posi);
    objw->freg3 = (1.0f - buff->compos) * y0 + buff->compos * y1;
    return pos;
}

void Gum00MoveSub(OBJWORK *objw, GIMM_GUM00 *zakom) {
    s32 hit = 0;
    ITEM_WORK3 *buff = objw->work;

    buff->compos = OkFrtMove2(objw, buff, buff->compos, buff->comspd, zakom->mcn0 * 4096.0f,
                              zakom->mcn1 * 4096.0f, zakom->ypos0, zakom->ypos1);
    if (buff->comspd < 0.0f && zakom->mcn0 != -1 && buff->compos + buff->comspd <= 0.0f + buff->zfbkspd) {
        hit = 1;
    } else if (buff->comspd > 0.0f && zakom->mcn1 != -1 && buff->compos + buff->comspd >= 1.0f - buff->zfbkspd) {
        hit = 1;
    }
    if (hit) {
        objw->bun0 = 10;
        objw->reg4 = -1;
    }
}

// Gum00BreakeSub
void func_001CA028(OBJWORK *objw, GIMM_GUM00 *zakom) {
    ITEM_WORK3 *buff = objw->work;
    s32 accnt = zakom->dcnt;
    f32 spd = cosf(M_PI_2f * objw->reg4 / accnt) * buff->comspd;

    buff->compos = OkFrtMove2(objw, buff, buff->compos, spd, zakom->mcn0 * 4096.0f,
                              zakom->mcn1 * 4096.0f, zakom->ypos0, zakom->ypos1);
    if (objw->reg4 == accnt) {
        objw->bun0 = 8;
        objw->reg4 = -1;
    }
}

// Gum00AcceleSub
void func_001CA0F0(OBJWORK *objw, GIMM_GUM00 *zakom) {
    s32 accnt = zakom->dcnt;
    ITEM_WORK3 *buff = objw->work;
    f32 spd = sinf(M_PI_2f * objw->reg4 / accnt) * buff->comspd;

    buff->compos = OkFrtMove2(objw, buff, buff->compos, spd, zakom->mcn0 * 4096.0f,
                              zakom->mcn1 * 4096.0f, zakom->ypos0, zakom->ypos1);
    if (objw->reg4 == accnt) {
        objw->bun0 = 9;
        objw->reg4 = -1;
    }
}

// Gum00StopSub
void func_001CA1B8(OBJWORK *objw, GIMM_GUM00 *zakom) {
    ITEM_WORK3 *buff = objw->work;
    s32 wait = zakom->wait;

    if (objw->reg4 > wait) {
        objw->bun0 = 11;
        objw->reg4 = -1;
        buff->comspd = -buff->comspd;
    }
}

// Gum00_Wait_Sub
void func_001CA1F0(OBJWORK *objw, GIMM_GUM00 *zakom) {
    ITEM_WORK3 *buff = objw->work;

    if (buff->timer1 >= zakom->wait && zakom->mcn1 != -1) {
        objw->bun0++;
        buff->timer1 = 0;
    } else {
        buff->timer1++;
    }
}

// Gum00_Stanby_Sub
static void func_001CA238(OBJWORK *objw, GIMM_GUM00 *zakom) {
    ITEM_WORK3 *buff = objw->work;

    if (zakom->mcn0 == -1) {
        return;
    }
    if (buff->res3 != 0) {
        objw->bun0 += 2;
        buff->res3 = 0;
    }
    if (zakom->stop > 0) {
        if (buff->timer1 >= zakom->stop) {
            objw->bun0 += 2;
            buff->res3 = 0;
            buff->timer1 = 0;
        } else {
            buff->timer1++;
        }
    }
}

static void Gum00_RouteFly_Sub(OBJWORK *objw, GIMM_GUM00 *zakom) {
    f32 work;
    s32 mcn;
    s32 count;
    ITEM_WORK3 *buff = objw->work;

    if (buff->res2 >> 2) {
        count = (zakom->time << 2) - objw->reg5;
    } else {
        count = objw->reg5;
    }
    work = sinf(M_PIf * (count - zakom->time * 2) / (zakom->time * 2));
    mcn = buff->movmcn * work;
    SetMichinori(&objw->rtw, objw->reg7);
    MichiMove(&objw->rtw, mcn);
    buff->mcn = mcn;
    MichiPosiXZ(&objw->rtw, objw->posi);
    objw->freg3 = objw->freg1 + objw->freg5 * work;
    if (++objw->reg5 >= zakom->time << 2) {
        objw->reg5 = 0;
    }
    if ((objw->reg5 == zakom->time || objw->reg5 == zakom->time * 3) && zakom->wait > 0) {
        objw->bun0--;
        buff->timer1 = 0;
    }
}

void Gum00_RouteCircle_Sub(OBJWORK *objw, GIMM_GUM00 *zakom) {
    f32 work;
    s32 mcn;
    s32 count;
    ITEM_WORK3 *buff = objw->work;

    if (buff->res2 >> 2) {
        count = (zakom->time << 2) - objw->reg5;
    } else {
        count = objw->reg5;
    }
    work = sinf(M_PIf * (count - zakom->time * 2) / (zakom->time * 2));
    mcn = buff->movmcn * work;
    SetMichinori(&objw->rtw, objw->reg7);
    MichiMove(&objw->rtw, mcn);
    buff->mcn = mcn;
    MichiPosiXZ(&objw->rtw, objw->posi);
    work = cosf(M_PIf * (count - zakom->time * 2) / (zakom->time * 2));
    objw->freg3 = objw->freg1 + objw->freg4 * work;
    if (++objw->reg5 >= zakom->time << 2) {
        objw->reg5 = 0;
    }
    if ((objw->reg5 == zakom->time || objw->reg5 == zakom->time * 3) && zakom->wait > 0) {
        objw->bun0--;
        buff->timer1 = 0;
    }
}

// The demo names this approxSin. Retail evaluates the sine samples
// without assigning a return value. The error calculation is inferred.
s32 func_001CA590(f32 val, f32 mult, s32 max) {
    f32 test;
    s32 i;

    for (i = 0; i < max; i++) {
        test = sinf(M_PIf * (2 * i) / max) * mult - val;
        if (test < 0.0f)
            test = -test;
    }
}

s32 OkKloRouteSign(HERO_WORK *klow) {
    s32 spd = 0;

    if (klow->lvl & 0x2000) {
        spd = -1;
    } else if (klow->lvl & 0x8000) {
        spd = 1;
    }
    return spd;
}

void OkGumScaleset(OBJWORK *objw) {
    ITEM_WORK3 *buff = objw->work;
    ITEM_WORK3 *zakow = objw->work;

    SETVECTOR(buff->scale, 1.2f, 1.2f, 1.2f, 1.0f);
    objw->reg1 = 0;
    ZMOTSET(zakow, 266);
}

static void (*WMove_Sub[])(OBJWORK *, GIMM_GUM00 *) = {
    NULL, func_001CA238, func_001CA1F0, Gum00_RouteFly_Sub,
    func_001CA238, func_001CA1F0, Gum00_RouteCircle_Sub, func_001CA238,
    func_001CA1B8, Gum00MoveSub, func_001CA028, func_001CA0F0
};

// G_Gum00
void func_001CA690(OBJWORK *objw) {
    OBJWORK *klo = OkGetKloPtr2();
    HERO_WORK *klw = klo->work;
    OBJWORK *kazd = GameGbl.kazd;
    ITEM_WORK3 *buff = objw->work;
    ITEM_WORK3 *zakow = objw->work;
    GIMM_GUM00 *zakom = &tekidata.gimm_gum00[objw->option];
    sceVu0FVECTOR vec;
    s32 mcn;
    f32 vy;
    f32 p0;
    f32 abspd;
    s32 i;

    if (objw->bun0 == 0) {
        objw->rtw.rtp = GetMichiAdrs(objw->reg6);
        SetMichinori(&objw->rtw, zakom->mcn1 << 12);
        MichiPosiXZ(&objw->rtw, vec);
        vec[1] = zakom->ypos1;
        OkRoute2World2(NULL, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        objw->freg1 = objw->posi[1];
        objw->freg4 = OkGetDistanceXYZ(objw->posi, vec);
        objw->freg5 = objw->freg1 - zakom->ypos1;
        buff->movmcn = objw->reg7 - (zakom->mcn1 << 12);
        objw->reg4 = 0;
        abspd = OkfMoveInit2(objw, zakom->mcn0, zakom->mcn1, objw->reg7 >> 12,
                            (s32)zakom->ypos0, (s32)zakom->ypos1, zakom->wspd);
        buff->zfbkspd = 0.0f;
        for (i = 0; i < zakom->dcnt; i++) {
            buff->zfbkspd += cosf(M_PI_2f * i / zakom->dcnt) * abspd;
        }
        buff->zmcnbak = objw->reg7;
        objw->ang[0] = objw->posi[0];
        objw->ang[1] = objw->posi[1];
        objw->ang[2] = objw->posi[2];
        GetMichiVec(&objw->rtw, objw->muki);
        GetMichiRotXY(objw->muki, objw->rot);
        objw->rot[1] += M_PI_2f;
        NORMRAD(objw->rot[1]);
        if (zakom->move == 0 && buff->itempic != 68) {
            buff->itempic = 69;
        } else {
            buff->itempic = 68;
        }
        objw->bun0 = 1;
        buff->flag2 = -1;
        if (objw->draw == NULL) {
            OkModelSetT(objw, 69, OkDrawGeneralT, OkDrawGeneralMirT);
            objw->reg0 = objw->reg1 = objw->reg2 = 0;
            buff->res0 = 1;
            objw->freg3 = objw->posi[1];
            objw->reg5 = 0;
            objw->bun1 = 0;
            objw->reg1 = 0;
        }
        buff->res2 = zakom->move;
        objw->reg5 = zakom->tofs;
        switch ((buff->res2 >> 1) & 3) {
            case 0:
                Gum00_RouteFly_Sub(objw, zakom);
                break;
            case 1:
                Gum00_RouteCircle_Sub(objw, zakom);
                break;
            case 2:
                Gum00_RouteFly_Sub(objw, zakom);
                break;
        }
        switch (buff->res2 & 7) {
            case 0:
                objw->bun0 = 1;
                break;
            case 1:
                objw->bun0 = 3;
                break;
            case 2:
                objw->bun0 = 4;
                break;
            case 3:
                objw->bun0 = 6;
                break;
            case 4:
                objw->bun0 = 7;
                break;
            case 5:
                objw->bun0 = 9;
                break;
        }
        if ((objw->bun0 == 3 || objw->bun0 == 6) && zakom->stop > 0) {
            objw->bun0 -= 2;
        }
        buff->look = 0;
        objw->freg7 = 0.0f;
        objw->freg0 = 0.0f;
        SETVECTOR(buff->scale, 1.2f, 1.2f, 1.2f, 1.0f);
        ZMOTSET(zakow, 266);
        buff->itpst = 1.0f;
    }
    WMove_Sub[objw->bun0](objw, zakom);
    objw->freg0 = sinf(M_TWOPIf * (((objw->reg4 * 64) & 0xFFF) / 4096.0f)) * 2.0f;
    switch (objw->reg1) {
        case 0:
            objw->freg7 = 0.0f;
            break;
        case 16:
            ZMOTSET(zakow, 264);
            objw->reg0 = 0;
            objw->reg1 = 17;
            objw->freg2 = 20.0f;
            OkSeOnReq(objw, 16);
        case 17:
            objw->freg7 = sinf(M_TWOPIf * (objw->reg0 / 48.0f)) * objw->freg2;
            if (objw->reg0 >= 24) {
                objw->freg2 -= 0.5f;
            }
            if (objw->freg2 < 0.0f) {
                objw->freg2 = 0.0f;
            }
            if (objw->reg0 >= 96) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 266);
            }
            buff->scale[0] += (1.75f - buff->scale[0]) / 4.0f;
            buff->scale[1] = buff->scale[2] = buff->scale[0];
            objw->reg0++;
            break;
        case 32:
            ZMOTSET(zakow, 265);
            objw->reg0 = 0;
            objw->reg1 = 34;
            objw->freg2 = (0.0f - objw->freg7) / 12.0f;
        case 34:
            if (objw->reg0 >= 12) {
                objw->reg0 = 0;
                objw->reg1 = 33;
                objw->freg2 = 36.0f;
                OkSeOnReq(objw, 16);
            } else {
                objw->freg7 += objw->freg2;
                objw->reg0++;
            }
            break;
        case 33:
            objw->freg7 = sinf(M_TWOPIf * (objw->reg0 / 30.0f)) * objw->freg2;
            buff->scale[0] += (1.2f - buff->scale[0]) / 2.0f;
            buff->scale[1] = buff->scale[2] = buff->scale[0];
            if (objw->reg0 >= 15) {
                objw->freg2 -= 4.0f;
            }
            if (objw->reg0 >= 30) {
                objw->reg1 = 0;
                ZMOTSET(zakow, 266);
            }
            objw->reg0++;
            break;
    }
    objw->posi[1] = objw->freg3 + objw->freg7 + objw->freg0;
    if (klw->mochifuku == objw && (klw->trg & GameGbl.k_jump_button)) {
        klo->reg0 |= 0x100;
        objw->reg1 = 32;
    } else if ((kazd = OkZakoKAZDHitCheck2(objw, OkZakoDefHITTBL2(69))) != NULL &&
               objw->reg1 != 33 && !(klo->reg0 & 1) && klo->bun0 != 12 && klo->bun0 != 34 &&
               !(klw->gimm_flag & 0x200000) && OkjumpTrg == 0) {
        kazd->hitram |= 0x10;
        objw->reg3 = 0;
        klw->mochifuku = objw;
        objw->bun1 = 0;
        objw->reg1 = 16;
        objw->reg0 = 0;
        OkSetKloRoute(objw);
        klo->bun0 = 40;
    }
    if (klw->mochifuku == objw) {
        if (GameGbl.kloLife[0] == 0) {
            klo->reg0 &= ~0x140;
            kazd = GameGbl.kazd;
            kazd->hitram &= ~0x10;
            klw->mochifuku = NULL;
            if (klo->bun0 != 12 && klo->bun0 != 34) {
                klo->bun0 = 2;
            }
            SETVECTOR(buff->scale, 1.2f, 1.2f, 1.2f, 1.0f);
            ZMOTSET(zakow, 266);
            return;
        }
        if (klo->bun0 == 41 || (klw->spflag & 4)) {
            klo->reg0 &= ~0x140;
            klw->mochifuku = NULL;
            SETVECTOR(buff->scale, 1.2f, 1.2f, 1.2f, 1.0f);
            ZMOTSET(zakow, 266);
            return;
        }
        if ((klw->gimm_flag & 0x200000) || OkjumpTrg == 1) {
            klo->reg0 &= ~0x140;
            klw->mochifuku = NULL;
            SETVECTOR(buff->scale, 1.2f, 1.2f, 1.2f, 1.0f);
            ZMOTSET(zakow, 266);
            return;
        }
        if (klo->reg0 & 0x100) {
            klo->reg0 &= ~0x100;
            klo->reg0 |= 0x40;
            klw->mochifuku = NULL;
            objw->reg2 = 4096;
        }
        switch (objw->bun1) {
            case 0:
                objw->reg3 += 170;
                mcn = GetMichinori(&objw->rtw);
                mcn = klo->rtw.mcn / 4096 + (mcn - klo->rtw.mcn) / 4096 * objw->reg3 / 4096;
                if (klo->posi[1] > objw->posi[1] + 64.0f) {
                    p0 = objw->reg0 / 18.0f;
                    vy = (objw->posi[1] + 64.0f - klo->posi[1]) * p0;
                    klo->posi[1] += vy;
                }
                SetMichinori(&klo->rtw, mcn * 4096);
                if (objw->reg3 >= 4096) {
                    objw->bun1 = 1;
                    buff->res3 = 1;
                }
                break;
            case 1:
                klo->posi[0] = objw->posi[0];
                klo->posi[2] = objw->posi[2];
                klo->rtw = objw->rtw;
                if (klo->posi[1] > objw->posi[1] + 64.0f) {
                    klo->posi[1] = objw->posi[1] + 64.0f;
                    objw->spd[1] = 0.0f;
                }
                if (klo->reg0 & 0x100) {
                    klo->reg0 &= ~0x100;
                    klo->reg0 |= 0x40;
                    klw->mochifuku = NULL;
                    klo->posi[1] = objw->posi[1] + 64.0f;
                    objw->reg2 = 4096;
                    objw->bun1 = 2;
                    objw->pad1 = 0;
                }
                break;
            case 2:
                objw->pad1++;
                break;
        }
    }
    objw->reg4++;
    OkZSe(objw, buff->itempic);
    OkZMot(objw, buff->itempic);
    OkhobjScaleSet(objw, buff->scale[0]);
    OkZakoPoseCheck(zakom->zgene.bake, zakom->zgene.nbake, objw, (ZAKO_WORK *)buff);
    OkPoseZako1(objw, buff->flag2);
    if (OkDisappearChk(objw) == -1) {
        OkKillObj(objw, NULL);
        return;
    }
    if (buff->itpst < 1.0f) {
        buff->itpst += 0.01f;
    }
    if (GameGbl.kloLife[0] == 0 && klw->mochifuku == objw) {
        klo->reg0 &= ~0x140;
        klw->mochifuku = NULL;
    }
}
