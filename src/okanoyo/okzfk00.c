#include "okanoyo/okzfk00.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "hoshino/h_gamesnd.h"
#include "take/berny.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 item;
    s32 out;
    s32 cnt;
    s32 type;
    s32 o_rno;
    s32 o_mcn;
    f32 o_yofs;
    s32 o_time;
    s32 t_rno;
    f32 t_yofs;
    s32 t_mcn;
    s32 t_time;
} ITEM_SUB00;

extern f32 OkObjPolyHit(OBJWORK *objw, sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox);
extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern void OkItemChildSet(OBJWORK *org, ITEM_SUB00 *imov, s32 max);
extern void OkSetOutFlagStat(OBJWORK *objw, s16 flag);
extern void OkReSetOutFlagStatArea(s32 index, s32 stat, s32 area);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkOutFlagDieSet(s32 index);
extern void OkFreeOBJWORK(OBJWORK *objw);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void abSetBuppyA(sceVu0FVECTOR posi);
extern void abSetKiryuA(void);
extern void abDeleteJetimoA(OBJWORK *objw);
extern void abDrawFlaer(sceVu0FVECTOR posi, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void func_00257638(OBJWORK *objw);
extern void func_00257148(OBJWORK *objw);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSePitReq(OBJWORK *objw, s32 se_no, s16 pit, s16 add);
extern s32 OkSePitOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

f32 RikriCnt = 0.0f;
s32 OkReBalloon = 0;
s32 BuppyCnt = 0;
s32 bnd[4] = {};
s32 LastBalloonBnd = 0;
OBJWORK *LastFuror = NULL;
s32 OkReFuror = 0;
s32 LastFurorBnd = 0;

void SetBalloonDownSpdTime(OBJWORK *objw, s32 time, f32 spd) {
    ZAKO_WORK4 *zakow = objw->work;

    zakow->nageint = time;
    zakow->nagespd = spd;
}

void SetBalloonDownSpdTimeDefault(OBJWORK *objw) {
    ZAKO_WORK4 *zakow = objw->work;

    zakow->nageint = 60;
    zakow->nagespd = 8.0f;
}

s32 OkOnikInovol(OBJWORK *objw, s32 timer) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    OBJWORK *zak;
    ZAKO_WORK4 *zkw;
    ITEM_SUB00 imov;
    s32 i;
    f32 scope = 50.0f + timer * 5.0f;
    OBJWORK *kzd = GameGbl.kazd;

    if (scope > OkGetDistanceXYZ(objw->posi, klo->posi)) {
        klo->hitram = 2;
    }
    i = 0;
    while ((zak = OkGetOBJWORKS(3, i, &i)) != NULL) {
        if ((zak->stat1 & 0xFF00) != 0x800) {
            continue;
        }
        zkw = zak->work;
        if (zkw->tekipic == 9 || zkw->tekipic == 33 || (zak->hitram & 0x100)) {
            continue;
        }
        if (scope > OkGetDistanceXYZ(objw->posi, zak->posi)) {
            if ((zkw->tekipic == 29 || zkw->tekipic == 47 || zkw->tekipic == 50) && zak->sflag != 1) {
                imov.out = 0x100;
                imov.o_time = 60;
                if (zak->stat1 == 0x800) {
                    imov.type = 1;
                    OkItemChildSet(zak, &imov, 5);
                    OkSetOutFlagStat(zak, 4);
                } else {
                    imov.type = 0;
                    OkItemChildSet(zak, &imov, 5);
                    OkSetOutFlagStat(zak, 4);
                }
            }
            if (zkw->tekipic == 56 && zak->reg5 != 0) {
                EraseBernyFire((OBJWORK *)zak->reg5);
                zak->reg5 = 0;
            }
            OkInitBalloonHitDead(zak, (ZAKO_COMMON *)zkw);
            zak->hitram |= 0x100;
        }
    }

    i = 0;
    while ((zak = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
        if (zak == objw || (zak->hitram & 0x100)) {
            continue;
        }
        zkw = zak->work;
        if (scope > OkGetDistanceXYZ(objw->posi, zak->posi)) {
            zkw->timer = 0;
            switch (zkw->tekipic) {
                case 37:
                case 38:
                    zak->live = 4;
                    abSetEnemyBreak(zak);
                    abSetBuppyA(zak->posi);
                    OkSeOnReq(objw, 18);
                    zak->bun0 = 8;
                    zkw->flag = 0;
                    if (klw->mochifuku == zak) {
                        klo->reg0 &= ~1;
                        klw->mochifuku = NULL;
                        if (kzd->hitram == 1) {
                            kzd->hitram = 8;
                        }
                    }
                    break;
            }
        }
    }
    if (timer >= 10) {
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
        return -1;
    }
    if (timer == 3 && klw->mochifuku == objw) {
        klo->reg0 &= ~1;
        klw->mochifuku = NULL;
    }
    return 0;
}

void func_001E9818(OBJWORK *objw, OBJWORK *klo, sceVu0FVECTOR p0, f32 ofs, f32 dir, s32 type, s32 *flg) {
    ZAKO_WORK4 *zakow = objw->work;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR pos; // Demo OkTenHit local at sp+0x20, unused in retail.
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    u32 col;
    OBJWORK *movebox;
    f32 dy;
    f32 ty;
    f32 d;

    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    sceVu0Normalize(vec, vec);
    vec[1] = -1.0f;
    SETVECTOR(spd, vec[0], -52.0f, vec[2], 1.0f);
    sceVu0CopyVector(p1, p0);
    sceVu0CopyVector(p2, p1);
    sceVu0AddVector(p2, p2, spd);
    dy = RayCrsJudgzNLcol(p1, p2, &col, tmp);
    ty = OkObjPolyHit(objw, p1, p2, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    dy -= 10.0f;
    if (dy < 20.0f) {
        d = (40.0f - dy) * (20.0f + dy) / 40.0f / 2.0f;
        objw->posi[1] -= vec[1] * d;
        zakow->scale[1] *= (20.0f + dy) / 40.0f;
        zakow->scale[0] *= 1.0f + (1.0f - zakow->scale[0]);
        if (type == 0) {
            if (dy < 10.0f) {
                if (!(objw->hitram & 0x1000) && klo->spd[1] < 0.0f) {
                    klo->spd[1] = 0.0f;
                    objw->hitram |= 0x1000;
                }
            } else {
                objw->hitram &= ~0x1000;
            }
        } else if (type & 1) {
            if (dy < 10.0f) {
                if (!(objw->hitram & 0x1000) && klo->spd[1] < 0.0f) {
                    klo->spd[1] *= -1.0f;
                    objw->hitram |= 0x1000;
                }
            } else {
                objw->hitram &= ~0x1000;
            }
        }
        *flg |= 2;
    } else {
        objw->hitram &= ~0x1000;
        if (dy < 40.0f) {
            d = (40.0f - dy) / 2.0f;
            objw->posi[1] -= vec[1] * d;
            *flg |= 1;
        }
    }
}

void func_001E9AE8(OBJWORK *objw, OBJWORK *klo, sceVu0FVECTOR p0, sceVu0FVECTOR vec,
                   f32 ofs, f32 dir, s32 type, s32 *flg) {
    ZAKO_WORK4 *zakow = objw->work;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR pos; // Inferred from the same vector layout as func_001E9818.
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    u32 col;
    OBJWORK *movebox;
    f32 dy;
    f32 ty;
    f32 d;

    SETVECTOR(p1, p0[0] - vec[0] * 20.0f * dir, p0[1] + ofs, p0[2] - vec[2] * 20.0f * dir, 1.0f);
    SETVECTOR(spd, vec[0] * 52.0f * dir, 0.0f, vec[2] * 52.0f * dir, 1.0f);
    sceVu0CopyVector(p2, p1);
    sceVu0AddVector(p2, p2, spd);
    dy = RayCrsJudgzNLcol(p1, p2, &col, tmp);
    ty = OkObjPolyHit(objw, p1, p2, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    dy -= 10.0f;
    if (dy < 20.0f) {
        d = (40.0f - dy) * (20.0f + dy) / 40.0f / 2.0f;
        objw->posi[0] -= vec[0] * d * dir;
        objw->posi[2] -= vec[2] * d * dir;
        zakow->scale[0] *= (20.0f + dy) / 40.0f;
        zakow->scale[1] *= 1.0f + (1.0f - zakow->scale[0]);
        if (type == 0) {
            if (dy < 10.0f) {
                if (!(objw->hitram & 0x2000)) {
                    objw->hitram |= 0x2000;
                    klo->reg0 |= 2;
                }
                *flg |= 2;
            } else {
                objw->hitram &= ~0x2000;
                klo->reg0 &= ~2;
            }
        } else if (type == 1) {
            if (!(objw->hitram & 0x2000)) {
                objw->hitram |= 0x2000;
                klo->reg0 |= 2;
            }
            *flg |= 2;
        } else if (type == 3) {
            if (dy < 10.0f) {
                if (!(objw->hitram & 0x2000)) {
                    objw->hitram |= 0x2000;
                }
                *flg |= 2;
            } else {
                objw->hitram &= ~0x2000;
            }
            *flg |= 2;
        } else if (type == 4) {
            if (!(objw->hitram & 0x2000)) {
                objw->hitram |= 0x2000;
                klo->reg0 |= 2;
            }
            *flg |= 2;
        } else {
            *flg |= 2;
        }
    } else {
        objw->hitram &= ~0x2000;
        klo->reg0 &= ~2;
        if (dy < 40.0f) {
            d = (40.0f - dy) / 2.0f;
            objw->posi[0] -= vec[0] * d * dir;
            objw->posi[2] -= vec[2] * d * dir;
        }
    }
}

static void BalloonRiseSubX1(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->rtw = klo->rtw;
    objw->spd[1] = objw->spd[3] = 0.0f;
    objw->posi[0] = klo->posi[0];
    objw->posi[2] = klo->posi[2];
    if (objw->reg1 == 45) {
        okCwork.DirectCam = 13;
    }
    if (objw->reg1 == 74) {
        OkSeOffReq(objw, 18);
    }
    if (objw->reg1 == 75) {
        abSetKiryuA();
        abDeleteJetimoA(objw);
        OkSeOnReq(objw, 19);
        OkSeOnReq(objw, 21);
        OkSeOnReq(objw, 20);
        OkSePitReq(objw, 19, 0, 300 / zakow->bomtimer);
        OkSePitReq(objw, 20, 0, 300 / zakow->bomtimer);
        objw->reg1 = 0;
        okCwork.DirectCam = 14;
        hSeKeyOn(0xC80C80CA2010B, klo->posi, 0);
        objw->bun0++;
    }
    objw->reg1++;
}

static void BalloonRiseSubX2(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->rtw.rtp = klo->rtw.rtp;
    objw->rtw.mcn = klo->rtw.mcn;
    objw->spd[3] = 1.0f;
    objw->spd[1] -= objw->spd[3];
    objw->posi[0] = klo->posi[0];
    objw->posi[2] = klo->posi[2];
    objw->posi[1] += objw->spd[1];
    if (objw->reg1 >= zakow->bomtimer - 15) {
        okCwork.DirectCam = 15;
    }
    if (objw->reg1 == zakow->bomtimer) {
        OkSeOffReq(objw, 19);
        OkSePitOffReq(objw, 20);
        objw->reg1 = 0;
        objw->bun0++;
    }
    objw->reg1++;
}

static void BalloonTAME(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if ((!(klw->gimm_flag & 8) || klw->yuka_hit) && zakow->timer > 10) {
        func_00257638(objw);
        func_00257148(objw);
        abSetEnemyBreak(objw);
        if (klw->mochifuku == objw) {
            klw->mochifuku = NULL;
        }
        if (objw->sflag) {
            OkReSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
        }
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
        return;
    }
    zakow->timer++;
}

void func_001ECF50(OBJWORK *objw) {
    s32 r7 = objw->freg7;
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;

    switch (r7) {
        case 1:
            SETVECTOR(c0, 255, 255, 255, 128);
            SETVECTOR(c1, 255, 255, 0, 0);
            break;
        case 2:
            SETVECTOR(c0, 255, 255, 255, 128);
            SETVECTOR(c1, 0, 0, 255, 0);
            break;
        case 3:
        default:
            SETVECTOR(c0, 255, 255, 255, 128);
            SETVECTOR(c1, 255, 0, 0, 0);
            break;
    }
    abDrawFlaer(objw->posi, objw->freg2, c0, c1, -50.0f);
}

void DrawTest2(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    s32 alpha = objw->reg1;

    SETVECTOR(c0, 255, 255, 255, alpha);
    SETVECTOR(c1, 255, 255, 0, 0);
    abDrawFlaer(objw->posi, objw->freg2, c0, c1, -30.0f);
}

static void func_001EDA68(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    s32 i = 0;
    OBJWORK *klo = GameGbl.klonoa;
    OBJWORK *balloon;

    COPYVECTOR(objw->posi, klo->posi);
    if (zakow->timer >= 30) {
        objw->bun0 = 20;
        objw->reg4 = 0;
        zakow->timer = 0;
        OkFurorLightCount = 1860;
        while ((balloon = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
            if (balloon != objw) {
                balloon->hitram |= 2;
            }
        }
    } else {
        zakow->timer++;
    }
}

static void func_001EDB28(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;

    if (GameGbl.wipe.outtime == 64) {
        objw->reg4 = 1;
    }
    COPYVECTOR(objw->posi, klo->posi);
    if (zakow->timer >= 1860) {
        OkSeOnReq(objw, 18);
        objw->bun0 = 8;
        zakow->flag = 0;
        zakow->timer = 0;
        if (objw == LastFuror) {
            OkReSetOutFlagStatArea(LastFurorBnd & 0xFF, 2, (LastFurorBnd >> 8) & 0xFF);
            LastFurorBnd = -1;
            LastFuror = (OBJWORK *)-1;
        }
    } else if (objw->reg4 == 0) {
        zakow->timer++;
    }
}

void OkZBallonSetRot(OBJWORK *objw) {
    sceVu0FVECTOR rot;
    OBJWORK *klo = GameGbl.klonoa;

    rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf + objw->freg0;
    if (objw->bun0 == 5) {
        objw->freg0 += M_PIf / 16.0f;
    } else {
        objw->freg0 += M_PIf / 64.0f;
    }
    if (klo->bun0 == 41 && objw->bun0 != 5 && objw->bun0 != 7) {
        objw->freg0 += M_PI_4f;
    }
    if (objw->bun0 == 7) {
        objw->freg0 += M_PIf / 64.0f;
        objw->rot[0] += M_PIf / 16.0f;
        NORMRAD(objw->rot[0]);
    }
    NORMRAD(objw->freg0);
    NORMRAD(rot[1]);
    objw->rot[1] = rot[1];
    objw->rot[3] = 1.0f;
}

void OkZBallonJSetRot(OBJWORK *objw) {
    f32 rot;

    GetMichiVec(&objw->rtw, objw->muki);
    GetMichiRotXY(objw->muki, objw->rot);
    switch (objw->bun0) {
        case 11:
            objw->freg1 = M_PIf / 16.0f;
            objw->freg0 += objw->freg1;
            break;
        case 12:
            if (objw->freg1 < M_PIf / 128.0f) {
                objw->freg1 = M_PIf / 128.0f;
            } else {
                objw->freg1 -= 0.0022;
            }
            objw->freg0 += objw->freg1;
            break;
        default:
            objw->freg0 += M_PIf / 128.0f;
            break;
    }
    NORMRAD(objw->freg0);
    rot = objw->rot[1] + M_PIf + objw->freg0;
    NORMRAD(rot);
    objw->rot[1] = rot;
    objw->rot[0] = objw->rot[2] = 0.0f;
    objw->rot[3] = 1.0f;
}

void OkZBallonOSetRot(OBJWORK *objw) {
    sceVu0FVECTOR rot;
    OBJWORK *klo = GameGbl.klonoa;

    if (objw->bun0 == 3) {
        return;
    }
    rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf + objw->freg0;
    if (objw->bun0 == 5) {
        objw->freg0 += M_PIf / 16.0f;
    } else {
        objw->freg0 += M_PIf / 64.0f;
    }
    if (klo->bun0 == 41) {
        objw->freg0 += M_PI_4f;
    }
    if (objw->bun0 == 7) {
        objw->freg0 += M_PIf / 64.0f;
        objw->rot[0] += M_PIf / 16.0f;
        NORMRAD(objw->rot[0]);
    }
    NORMRAD(objw->freg0);
    NORMRAD(rot[1]);
    objw->rot[1] = rot[1];
    objw->rot[3] = 1.0f;
}

void OkZBallonKSetRot(OBJWORK *objw) {
    sceVu0FVECTOR rot;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    ZAKO_WORK4 *zakow = objw->work;
    HERO_WORK *herow;

    rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf + objw->freg0;
    if ((klw->trg & GameGbl.k_jump_button) && (klo->reg0 & 1) && klw->mochifuku == objw) {
        objw->freg1 = M_PI_8f;
        zakow->motno = 0x80000000 | 19;
        OkSeOnReq(objw, 17);
    }
    objw->freg0 += objw->freg1 + M_PIf / 64.0f;
    objw->freg1 -= 0.01;
    if (objw->freg1 < 0.0f) {
        objw->freg1 = 0.0f;
    }
    NORMRAD(objw->freg0);
    NORMRAD(rot[1]);
    objw->rot[1] = rot[1];
    objw->rot[0] = objw->rot[2] = 0.0f;
    objw->rot[3] = 1.0f;
    if (objw->freg1 == 0.0f) {
        if (klo->spd[1] != 0.0f) {
            if (objw->freg2 != 1.0f) {
                objw->freg2 = 1.0f;
                zakow->motno = 0x80000000 | 18;
            }
        } else {
            objw->freg2 = 0.0f;
            zakow->motno = 0x80000000 | 16;
        }
    }
    herow = GameGbl.klonoa->work;
    if (herow->mochifuku != NULL && herow->mochifuku->freg5 != 0.0f) {
        zakow->motno = 0x80000000 | 16;
    }
    OkZMot(objw, zakow->tekipic);
}
