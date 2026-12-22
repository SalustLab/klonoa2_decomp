#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "nakano/camera.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"

typedef struct {
    OBJWORK *gabu[4];
} OUGU_WORK;

typedef struct {
    ZAKO_BORN zgene;
    sceVu0FVECTOR tpos;
    s16 tbl2;
    s16 ntbl2;
    s32 rno;
    s32 mcn;
    f32 juryoku;
    s16 width;
    s16 height;
    s16 time;
    s16 pad0;
    s64 pad1;
} ZAKO_FLIC00;

// Z_Flic00 and OkZFLICKGeroSub index 0x40-byte records through tekidata + 0x54.
extern struct {
    u8 unk[0x54];
    ZAKO_FLIC00 *zako_flic00;
} tekidata;

extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern HERO_WORK *OkGetKloWork2(void);
extern OBJWORK *OkGetKloPtr2(void);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern void abSetOuguA(sceVu0FVECTOR posi, sceVu0FVECTOR direction, s32 life);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern void OkSetv0Speed(sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR spd,
                         sceVu0FVECTOR g, s32 time, s32 width, f32 gspd);
extern s32 OkSetPosition2(OBJWORK *objw);
extern s32 OkSetPosition(OBJWORK *objw);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkSetOutLineOff(OBJWORK *objw);
extern void OkSfxTarns(OBJWORK *objw, s32 num, sceVu0FVECTOR pos);
extern void OkhobjScaleUp(OBJWORK *objw, f32 target, f32 div);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));

s32 OkChkZakScopeAll(OBJWORK *objw, s32 klin) {
    s32 i = 0;
    s32 j;
    s32 ret = 0;
    OBJWORK *zak;
    sceVu0FVECTOR spos0;
    sceVu0FVECTOR spos1;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    OUGU_WORK *ow = objw->prim;
    s32 flag;

    SETVECTOR(spos0, objw->freg0, objw->freg1, objw->freg2, 1.0f);
    if (GameGbl.kloLife[0] == 0) {
        return 0;
    }

    while ((zak = OkGetOBJWORKS(3, i, &i)) != NULL) {
        if (zak->stat1 != 0x800 && zak->stat1 != 0x803) {
            continue;
        }
        if (objw->reg1 >= 4 || zak->bun0 == 63) {
            continue;
        }
        flag = 0;
        for (j = 0; j < 4 - objw->reg1; j++) {
            if (ow->gabu[j] == zak) {
                flag = 1;
            }
        }
        if (flag == 1) {
            continue;
        }
        SETVECTOR(spos1, zak->posi[0], zak->posi[1], zak->posi[2], 1.0f);
        if (OkGetDistanceXYZ(spos0, spos1) < 180.0f) {
            ret = 1;
            zak->bun0 = 63;
            ow->gabu[objw->reg1] = zak;
            objw->reg1++;
        }
    }

    i = 0;
    while ((zak = OkGetOBJWORKS(2, i, &i)) != NULL) {
        if (zak->stat1 != 0 || objw->reg1 >= 4 || zak->bun0 == 63) {
            continue;
        }
        if ((zak->hitram & 0x173) || zak->bun0 == 8) {
            continue;
        }
        if (zak->bun0 != 5 && zak->bun0 != 7 && klin != 1) {
            continue;
        }
        flag = 0;
        for (j = 0; j < 4 - objw->reg1; j++) {
            if (ow->gabu[j] == zak) {
                flag = 1;
            }
        }
        if (flag == 1) {
            continue;
        }
        SETVECTOR(spos1, zak->posi[0], zak->posi[1], zak->posi[2], 1.0f);
        if (OkGetDistanceXYZ(spos0, spos1) < 180.0f) {
            ret = 1;
            if (klw->mochifuku == zak) {
                klw->mochifuku = NULL;
                klo->reg0 &= ~1;
                if (klw->gimm_flag & 0x8000) {
                    klw->gimm_flag &= ~0x8000;
                }
                if (klw->gimm_flag & 0x10000) {
                    klw->gimm_flag &= ~0x10000;
                }
            }
            ow->gabu[objw->reg1] = zak;
            objw->reg1++;
            zak->bun0 = 63;
        }
    }
    return ret;
}

s32 OkChkKlScope(OBJWORK *objw) {
    HERO_WORK *klw = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr2();
    sceVu0FVECTOR spos0;
    sceVu0FVECTOR spos1;
    OUGU_WORK *ow = objw->prim;

    SETVECTOR(spos0, objw->freg0, objw->freg1, objw->freg2, 1.0f);
    SETVECTOR(spos1, klo->posi[0], klo->posi[1], klo->posi[2], 1.0f);
    if (GameGbl.kloLife[0] == 0) {
        return 0;
    }
    if (klw->gimm_flag & 0x200000) {
        return 0;
    }
    if (OkGetDistanceXYZ(spos0, spos1) < 180.0f) {
        OBJWORK *zak = klw->mochifuku;

        if (zak != NULL && (klo->reg0 & 1)) {
            klw->mochifuku = NULL;
            klo->reg0 &= ~1;
            zak->bun0 = 63;
            ow->gabu[objw->reg1] = zak;
            objw->reg1++;
            klw->spflag &= ~1;
        }
        return 1;
    }
    return 0;
}

void OkPlyzZakMove(OBJWORK *objw, f32 div) {
    s32 i = 0;
    OBJWORK *zak;
    sceVu0FVECTOR tmp;
    OUGU_WORK *ow = objw->prim;

    tmp[0] = objw->ang[0];
    tmp[1] = objw->ang[1];
    tmp[2] = objw->ang[2];
    if (GameGbl.kloLife[0] == 0) {
        return;
    }
    for (; i < objw->reg1; i++) {
        zak = ow->gabu[i];
        zak->posi[0] += (tmp[0] - zak->posi[0]) / div;
        zak->posi[1] += (tmp[1] - zak->posi[1]) / div;
        zak->posi[2] += (tmp[2] - zak->posi[2]) / div;
        zak->rot[0] += M_PIf / 16.0f;
        zak->rot[1] += M_PIf / 16.0f;
        zak->rot[2] += M_PIf / 16.0f;
        NORMRAD(zak->rot[0]);
        NORMRAD(zak->rot[1]);
        NORMRAD(zak->rot[2]);
    }
}

void OkPlyzZakDie(OBJWORK *objw) {
    s32 i = 0;
    OBJWORK *zak;
    OUGU_WORK *ow = objw->prim;
    HERO_WORK *klw = OkGetKloWork2();

    if (GameGbl.kloLife[0] == 0) {
        return;
    }
    for (; i < objw->reg1; i++) {
        ZAKO_WORK *zw;

        zak = ow->gabu[i];
        zw = zak->work;
        if (zak->stat0 == 3) {
            zw->tekipic = 1;
            OkInitBalloonHitDead(zak, zak->work);
        } else {
            zak->hitram |= 0x20;
        }
        if (zw->tekipic == 23) {
            klw->gimm_flag &= ~0xC;
        }
    }
}

void OkRouteMove(OBJWORK *objw, ZAKO_COMMON *zakow) {
    zakow->michinori += zakow->wspd;
    if (zakow->michinori > 0x200000) {
        zakow->michinori = 0x200000;
    }
    if (zakow->michinori < 0) {
        zakow->michinori = 0;
    }
    SetMichinori(&objw->rtw, zakow->michinori);
    OkMichiPosi2(&objw->rtw, objw->posi);
}

static void OkZFLICKWaitSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    HERO_WORK *klw = OkGetKloWork2();
    s32 klin;
    s32 zkin;
    sceVu0FVECTOR pos;
    OBJWORK *klo = OkGetKloPtr2();

    klin = OkChkKlScope(objw);
    zkin = OkChkZakScopeAll(objw, klin);
    objw->reg2 = klin;
    if (klin || zkin) {
        objw->bun0 = 10;
        objw->reg0 = 0;
        pos[0] = objw->posi[0] + objw->muki[0] * 400.0f;
        pos[2] = objw->posi[2] + objw->muki[2] * 400.0f;
        pos[1] = objw->posi[1];
        pos[3] = 1.0f;
        abSetOuguA(pos, objw->muki, 48);
        OkSeOnReq(objw, 16);
    }
    if (klin) {
        hSeKeyOn(0xC80C80CA20116L, klo->posi, 0);
        GameGbl.cam.mode = 7;
        klw->gimm_flag |= 0x200000;
        klw->norigimm = objw;
    }
}

static void OkZV2Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OkChkZakScopeAll(objw, 0);
    OkPlyzZakMove(objw, 16.0f);
    if (objw->reg0 >= 12) {
        zakow->motno = 0x80000000 | 33;
        objw->bun0 = 2;
        objw->reg0 = 0;
        objw->freg4 = OkZakoDefScale(zakow->tekipic) * 2.0f;
        zakow->wspd = 0x14000;
    }
    objw->reg0++;
}

void OkZFLICKAtackSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    HERO_WORK *klw = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr2();

    OkRouteMove(objw, zakow);
    OkChkZakScopeAll(objw, 0);
    if (objw->reg2 == 1) {
        klo->posi[0] += (objw->ang[0] - klo->posi[0]) / 16.0f;
        klo->posi[1] += (objw->ang[1] + 40.0f - klo->posi[1]) / 16.0f;
        klo->posi[2] += (objw->ang[2] - klo->posi[2]) / 16.0f;
    }
    OkPlyzZakMove(objw, 4.0f);
    if (objw->reg0 >= 12) {
        objw->bun0 = 5;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

void OkZFLICKVacuumSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    HERO_WORK *klw = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr2();

    OkChkZakScopeAll(objw, 0);
    if (objw->reg2 == 1) {
        klo->posi[0] += (objw->ang[0] - klo->posi[0]) / 16.0f;
        klo->posi[1] += (objw->ang[1] + 40.0f - klo->posi[1]) / 16.0f;
        klo->posi[2] += (objw->ang[2] - klo->posi[2]) / 16.0f;
    }
    OkPlyzZakMove(objw, 2.0f);
    if (objw->reg0 == 0) {
        zakow->motno = 0x80000000 | 34;
    }
    if (objw->reg0 >= 12) {
        OkSeOnReq(objw, 17);
        objw->bun0 = 3;
        objw->reg0 = 0;
        zakow->wspd = -0x10000;
        if (objw->reg2 == 1) {
            klo->posi[0] = objw->posi[0];
            klo->posi[1] = objw->posi[1] + 40.0f;
            klo->posi[2] = objw->posi[2];
        }
    } else {
        objw->reg0++;
    }
}

void OkZFLICKTurnSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OkRouteMove(objw, zakow);
    OkPlyzZakMove(objw, 1.0f);
    if (objw->reg0 >= 12) {
        zakow->motno = 0x80000000 | 35;
        OkSeOnReq(objw, 18);
        objw->bun0 = 4;
        objw->reg0 = 0;
        objw->freg4 = OkZakoDefScale(zakow->tekipic) * 1.66f;
    } else {
        objw->reg0++;
    }
}

void OkZFLICKEatSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    HERO_WORK *klw = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr2();
    OUGU_WORK *ow = objw->prim;
    s32 i;

    OkPlyzZakDie(objw);
    objw->reg1 = 0;
    for (i = 0; i < 4; i++) {
        ow->gabu[i] = NULL;
    }
    if (objw->reg0 >= 240) {
        zakow->motno = 0x80000000 | 32;
        OkSeOffReq(objw, 18);
        objw->bun0 = 6;
        objw->reg0 = 0;
        objw->freg4 = OkZakoDefScale(zakow->tekipic);
        return;
    }
    if (objw->reg2 == 1 && objw->reg0 == 60) {
        klw->gimm_flag &= ~0xC;
        klo->hitram |= 1;
    }
    if (objw->reg2 == 1 && objw->reg0 >= 90) {
        zakow->motno = 0x80000000 | 36;
        OkSeOffReq(objw, 18);
        OkSeOnReq(objw, 19);
        objw->bun0 = 7;
        zakow->wspd = 0x20000;
        objw->reg0 = 0;
    } else {
        objw->reg0++;
    }
}

void OkZFLICKTurn2Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OkRouteMove(objw, zakow);
    if (objw->reg0 >= 6) {
        objw->reg0 = 0;
        objw->bun0 = 1;
        zakow->michinori = 0;
        zakow->wspd = 0x14000;
    } else {
        objw->reg0++;
    }
}

void OkZFLICKGero0Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OBJWORK *klo = OkGetKloPtr2();

    OkRouteMove(objw, zakow);
    if (objw->reg0 >= 6) {
        objw->reg0 = 0;
        objw->bun0 = 8;
        klo->posi[0] = objw->ang[0];
        klo->posi[1] = objw->ang[1];
        klo->posi[2] = objw->ang[2];
    } else {
        objw->reg0++;
    }
}

void OkZFLICKGeroSub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OBJWORK *klo = OkGetKloPtr2();
    HERO_WORK *klw = OkGetKloWork2();
    ZAKO_FLIC00 *flic = &tekidata.zako_flic00[objw->option];

    if (objw->reg0 == 0) {
        RT_WRK rtw;
        sceVu0FVECTOR tmp;
        sceVu0FVECTOR acc;
        f32 g = 0.5f;

        rtw.rtp = GetMichiAdrs(flic->rno);
        SetMichinori(&rtw, flic->mcn * 4096);
        MichiPosi(&rtw, tmp);
        objw->spd[3] = g;
        OkSetv0Speed(klo->posi, tmp, objw->spd, acc, flic->time, flic->width, objw->spd[3]);
        objw->freg5 = acc[0];
        objw->freg6 = acc[2];
        klo->rtw = rtw;
        GameGbl.cam.mode = 7;
        klw->gimm_flag &= ~0x200000;
        klw->gimm_flag |= 0x400000;
    }
    klo->posi[0] += objw->spd[0];
    klo->posi[1] += objw->spd[1];
    klo->posi[2] += objw->spd[2];
    objw->spd[0] += objw->freg5;
    objw->spd[2] += objw->freg6;
    MichiBunki1(&klo->rtw, klo->posi, klo->rtw.rtp);
    klo->rtw.mcn = GetMichinori(&klo->rtw);
    objw->spd[1] += objw->spd[3];
    if (objw->reg0 >= 60) {
        klw->gimm_flag &= ~0x400000;
        objw->reg2 = 0;
        zakow->motno = 0x80000000 | 32;
        objw->bun0 = 9;
        objw->reg0 = 0;
        objw->freg4 = OkZakoDefScale(zakow->tekipic);
        zakow->wspd = -0x10000;
    } else {
        objw->reg0++;
    }
}

void OkZFLICKGero2Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OkRouteMove(objw, zakow);
    if (objw->reg0 >= 12) {
        objw->reg0 = 0;
        objw->bun0 = 1;
        zakow->michinori = 0;
        zakow->wspd = 0x10000;
        CamRelease(32.0f);
    } else {
        objw->reg0++;
    }
}

void Z_Flic00(OBJWORK *objw) {
    static void (*MoveSub[])(OBJWORK *, ZAKO_COMMON *) = {
        NULL,
        OkZFLICKWaitSub,
        OkZFLICKAtackSub,
        OkZFLICKTurnSub,
        OkZFLICKEatSub,
        OkZFLICKVacuumSub,
        OkZFLICKTurn2Sub,
        OkZFLICKGero0Sub,
        OkZFLICKGeroSub,
        OkZFLICKGero2Sub,
        OkZV2Sub,
    };
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_FLIC00 *flic = &tekidata.zako_flic00[objw->option];

    if (objw->bun0 == 0) {
        OUGU_WORK *ow;
        s32 i;

        objw->spd[1] = objw->posi[1];
        objw->reg7 = 0x200000;
        OkSetPosition2(objw);
        objw->freg0 = objw->posi[0];
        objw->freg1 = objw->posi[1];
        objw->freg2 = objw->posi[2];
        objw->reg7 = 0;
        objw->posi[1] = objw->spd[1];
        objw->spd[1] = 0.0f;
        zakow->michinori = OkSetPosition(objw);
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        OkSetOutLineOff(objw);
        zakow->motno = 0x80000000 | 32;
        objw->freg4 = OkZakoDefScale(zakow->tekipic);
        objw->freg3 = 0.0f;
        GetMichiVec(&objw->rtw, objw->muki);
        GetMichiRotXY(objw->muki, objw->rot);
        zakow->flag2 = -1;
        objw->reg1 = 0;
        objw->reg2 = 0;
        ow = objw->prim;
        for (i = 0; i < 4; i++) {
            ow->gabu[i] = NULL;
        }
        objw->bun0++;
    }
    OkSfxTarns(objw, 6, objw->ang);
    MoveSub[objw->bun0](objw, zakow);
    objw->freg3 = (f32)zakow->michinori / 524288.0f;
    if (objw->freg3 > 1.0f) {
        objw->freg3 = 1.0f;
    }
    OkhobjScaleUp(objw, objw->freg4, 8.0f);
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    OkZakoPoseCheck(flic->zgene.bake, flic->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        OkPlyzZakDie(objw);
        OkKillObj(objw, NULL);
    }
}
