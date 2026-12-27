#include "sdk/ee_vu0.h"
#include "okanoyo.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzdraw.h"

extern void OkOutFlagDieSet(s32 index);
extern void OkFreeOBJWORK(OBJWORK *objw);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void abSetEnemyCatch(OBJWORK *objw);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern void func_002572A8(void);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *zhit);
extern void OkZBallonSetRot(OBJWORK *objw);
static void InitNageFukurami(OBJWORK *objw, ZAKO_WORK4 *zakow, OBJWORK *klo, HERO_WORK *klw);

static void Fukurami_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fukurami2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nage_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nage3_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nage2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Normal_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonDieSub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nwait_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);

HITTBL2 balloon_hit2 = { 15.0f, 15.0f, 30.0f, 0.0f };

static void (*MoveSub[])(OBJWORK *, ZAKO_WORK4 *) = {
    NULL,
    Fukurami_Sub,
    Fukurami2_Sub,
    Fuku_Normal_Sub,
    NULL,
    Fuku_Nage_Sub,
    NULL,
    Fuku_Nage2_Sub,
    BalloonDieSub,
    Fuku_Nage3_Sub,
    Fuku_Nwait_Sub,
};

static void InitFutsuuFukurami(OBJWORK *objw, ZAKO_WORK4 *zakow, OBJWORK *klo, HERO_WORK *klw) {
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    zakow->flag = 0;
    klo->reg0 &= ~1;
    klw->spflag = 0;
    COPYVECTOR(objw->ang, klo->muki);
    objw->bun0 = 3;
}

static void InitNageFukurami(OBJWORK *objw, ZAKO_WORK4 *zakow, OBJWORK *klo, HERO_WORK *klw) {
    f32 spd;
    sceVu0FVECTOR pow;

    klo->reg0 &= ~1;
    zakow->flag2 = klw->buki_muki;
    LastBalloonPic = -1;
    GetTaniVector(objw->posi, GameGbl.cam.posi, objw->spd);
    ee_square(pow, klo->spd);
    spd = ee_sqrt_xz_f12(pow) * 1.2f + 12.0f;
    objw->spd[0] = -(spd * objw->spd[0]);
    objw->spd[1] = spd * objw->spd[1];
    objw->spd[2] = -(spd * objw->spd[2]);
    zakow->ang = atan2(objw->spd[2], objw->spd[0]);
    zakow->yold = klo->posi[1] - 29.0f;
    objw->reg1 = 0;
    objw->reg2 = 8;
    zakow->timer = 0;
    switch (klo->bun1) {
        case 3:
            objw->bun0 = 5;
            break;
        case 2:
            SetTaniVector(objw->spd, klo->muki);
            objw->spd[0] *= 8.0f;
            objw->spd[2] *= 8.0f;
            if (zakow->flag2 & 1) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
            objw->bun0 = 9;
            zakow->ang = atan2(objw->spd[2], objw->spd[0]);
            zakow->yold = klo->posi[1] - 29.0f;
            objw->reg1 = 0;
            objw->reg2 = 8;
            zakow->timer = 0;
            break;
    }
    zakow->timer = 0;
    OkSeOnReq(objw, 3);
    objw->freg3 = 0.0f;
}

static void Fukurami_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    OBJWORK *kzd = GameGbl.kazd;
    f32 tmp;

    zakow->flag = 0;
    objw->hitram = 0;
    objw->rtw = klo->rtw;
    if (kzd->hitram != 8) {
        klo->reg0 &= ~1;
        if (!(kzd->reg1 & 1)) {
            tmp = 4.0f - zakow->timer;
            if (tmp < 1.0f) {
                tmp = 1.0f;
            }
            tmp = 2.0f;
            objw->posi[0] += (kzd->posi[0] - objw->posi[0]) / tmp;
            objw->posi[1] += (kzd->posi[1] - objw->posi[1]) / tmp;
            objw->posi[2] += (kzd->posi[2] - objw->posi[2]) / tmp;
            zakow->timer++;
        }
        if (klo->bun0 != 27 && !(objw->reg2 & 0x40)) {
            return;
        }
        kzd->hitram = 8;
    }
    klo->reg0 |= 1;
    klw->mochifuku = objw;
    zakow->timer = 0;
    objw->bun0 = 2;
    OkModelSetBlnT(objw, zakow->tekipic, OkDrawGeneralFT, OkDrawGeneralMirFT);
    OkSeOffReq(objw, 0);
    klw->mochifuku = objw;
    objw->reg0 = objw->posi[1];
    zakow->tenoff = 0.0f;
    if (klo->bun0 == 27 || (objw->reg2 & 0x40)) {
        Fukurami2_Sub(objw, zakow);
    }
}

static void Fukurami2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    f32 dy;
    f32 tmp;
    f32 ty;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR posb; // Unused vectors inferred at sp+0x10 and sp+0x40, as in okzfk00.c.
    sceVu0FVECTOR spd;
    sceVu0FVECTOR spdb;
    sceVu0FVECTOR vec;

    zakow->flag = 1;
    objw->rtw = klo->rtw;
    if (objw->reg2 & 0x40) {
        zakow->timer = 0;
        objw->bun0 = 10;
        klo->reg0 &= ~1;
        return;
    }
    if (klo->bun0 == 27) {
        s16 spflag;

        if (zakow->tekipic == 23) {
            func_002572A8();
        }
        objw->posi[0] = klo->posi[0];
        objw->posi[2] = klo->posi[2];
        objw->posi[1] = klo->posi[1] - 20.0f;
        objw->reg2 &= 0x20;
        spflag = klw->spflag & ~3;
        InitFutsuuFukurami(objw, zakow, klo, klw);
        klw->spflag = spflag;
        klo->reg0 &= ~0x20;
        return;
    }
    zakow->count += 128;
    ty = klo->posi[1] - 20.0f - 3.0f * sinf(M_PIf * zakow->count / 4096.0f);
    zakow->scale[0] = 1.0f;
    zakow->scale[1] = 1.0f;
    tmp = atan2(klo->spd[0], klo->spd[2]);
    tmp -= M_PI_4f;
    NORMRAD(tmp);
    spd[0] = sinf(tmp);
    spd[2] = cosf(tmp);
    tmp = 1.2f;
    COPYVECTOR(spdb, objw->posi);
    if (klo->spd[0] == 0.0f && klo->spd[2] == 0.0f) {
        objw->posi[1] += (ty - 0.0f - objw->posi[1]) / tmp;
    } else {
        objw->posi[0] += (klo->posi[0] - spd[0] * 40.0f - objw->posi[0]) / tmp;
        objw->posi[1] += (ty - 0.0f - objw->posi[1]) / tmp;
        objw->posi[2] += (klo->posi[2] - spd[2] * 40.0f - objw->posi[2]) / tmp;
    }

    SETVECTOR(pos, objw->posi[0], objw->posi[1] + 5.0f, objw->posi[2], 1.0f);
    SETVECTOR(spd, 0.0f, -10.0f, 0.0f, 1.0f);
    dy = RayCrsJudgzN(pos, spd) - 5.0f;
    if (dy < 20.0f) {
        zakow->tenoff = 20.0f - dy;
        if (zakow->tenoff > 5.0f) {
            zakow->tenoff = 5.0f;
        }
        dy += zakow->tenoff;
        objw->posi[1] += zakow->tenoff;
    }
    if (dy < 20.0f) {
        zakow->scale[1] *= (10.0f + dy) / 30.0f;
        zakow->scale[0] *= 1.0f + (1.0f - zakow->scale[1]);
        objw->posi[1] += dy * (1.0f - zakow->scale[1]);
        if (dy < 10.0f) {
            if (!(objw->hitram & 0x1000) && klo->spd[1] < 0.0f) {
                klo->spd[1] = 0.0f;
                objw->hitram |= 0x1000;
            }
        } else {
            objw->hitram &= ~0x1000;
        }
    } else {
        objw->hitram &= ~0x1000;
    }

    SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVECTOR(spd, spdb[0] - objw->posi[0], spdb[1] - objw->posi[1], spdb[2] - objw->posi[2], 1.0f);
    dy = RayCrsJudgzN(pos, spd);
    if (dy < 20.0f) {
        zakow->tenoff = 20.0f - dy;
        if (zakow->tenoff > 5.0f) {
            zakow->tenoff = 5.0f;
        }
        dy += zakow->tenoff;
        objw->posi[0] -= zakow->tenoff * klo->muki[0];
        objw->posi[2] -= zakow->tenoff * klo->muki[2];
    }
    if (dy < 20.0f) {
        zakow->scale[0] *= (10.0f + dy) / 30.0f;
        zakow->scale[1] *= 1.0f + (1.0f - zakow->scale[0]);
        objw->posi[0] -= klo->muki[0] * (dy * (1.0f - zakow->scale[0]));
        objw->posi[2] -= klo->muki[2] * (dy * (1.0f - zakow->scale[0]));
        if (dy < 10.0f) {
            if (!(objw->hitram & 0x2000)) {
                objw->hitram |= 0x2000;
                klo->reg0 |= 2;
            }
        } else {
            objw->hitram &= ~0x2000;
            klo->reg0 &= ~2;
        }
    } else {
        objw->hitram &= ~0x2000;
        klo->reg0 &= ~2;
    }
    if (objw->hitram & 0xFFF) {
        klo->reg0 &= ~1;
    }
}

static void Fuku_Nage_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR spd;

    zakow->flag = 1;
    if (objw->reg1 < 6) {
        objw->posi[1] += (zakow->yold - objw->posi[1]) / 2.0f;
    }
    if (++objw->reg1 >= 60) {
        objw->hitram |= 0x20;
        return;
    }
    objw->freg3 = 1.0f;
    if (objw->freg3 > 1.0f) {
        objw->freg3 = 1.0f;
    }
    SETVECTOR(pos, objw->posi[0], objw->posi[1] + objw->spd[1], objw->posi[2], 1.0f);
    SETVECTOR(spd, objw->spd[0] * 10.0f, objw->spd[1] * 10.0f, objw->spd[2] * 10.0f, 1.0f);
    if (RayCrsJudgzN(pos, spd) < 20.0f) {
        objw->hitram |= 0x20;
        return;
    }
    zakow->pad0 = 0;
    GetTaniVector(klo->posi, GameGbl.cam.posi, spd);
    spd[0] = spd[0] * 24.0f * -1.0f;
    spd[1] *= 24.0f;
    spd[2] = spd[2] * 24.0f * -1.0f;
    COPYVECTOR(objw->ang, spd);
}

static void Fuku_Nage3_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    f32 dy;
    sceVu0FVECTOR bak;
    sceVu0FVECTOR pos;
    s64 wspd;
    f32 dis;
    sceVu0FVECTOR vec;
    f32 ang0;
    f32 ang1;
    f32 ang2;
    f32 ang3;

    zakow->flag = 1;
    if (objw->reg1 < 6) {
        objw->posi[1] += (zakow->yold - objw->posi[1]) / 2.0f;
    }
    if (++objw->reg1 >= 60) {
        objw->hitram |= 0x20;
        return;
    }
    if (zakow->flag2 & 2) {
        return;
    }
    zakow->pad0 = 0;
    wspd = (zakow->flag2 & 1) ? -0x8000 : 0x8000;
    wspd += klw->mispd;
    MichiPosi(&objw->rtw, bak);
    MichiMove(&objw->rtw, wspd);
    MichiPosi(&objw->rtw, pos);
    dis = OkGetDistanceXZ(bak, pos);
    objw->spd[0] = dis * cosf(zakow->ang);
    objw->spd[2] = dis * sinf(zakow->ang);
    dy = pos[1] - objw->posi[1];
    if (dy <= 29.0f) {
        dy -= 29.0f;
        if (dy < -768.0f) {
            if (dy > -32.0f) {
                objw->spd[1] = -768.0f;
            } else {
                objw->spd[1] = 0.0f;
            }
        } else {
            objw->spd[1] = dy;
        }
    } else {
        objw->spd[1] = 0.0f;
    }

    if ((objw->reg1 & 3) || objw->reg1 > 30) {
        return;
    }
    GetMichiVec(&objw->rtw, vec);
    ang0 = atan2(objw->spd[2], objw->spd[0]);
    ang1 = atan2(vec[2], vec[0]);
    if (zakow->flag2 & 1) {
        ang1 += M_PIf;
    }
    NORMRAD(ang1);
    if (ang0 * ang1 > 0.0f) {
        ang1 -= ang0;
    } else {
        if (ang1 < 0.0f) {
            ang2 = ang1 + M_TWOPIf - ang0;
        } else {
            ang2 = ang1 - (ang0 + M_TWOPIf);
        }
        ang3 = ang1 - ang0;
        // Retail keeps ang2 for either result of the comparison.
        if (fabs(ang2) < fabs(ang3)) {
            ang1 = ang2;
        } else {
            ang1 = ang2;
        }
    }
    NORMRAD(ang1);
    if (ang1 > 0.0f && ang1 >= M_PIf / 48.0f) {
        ang1 = M_PIf / 48.0f;
    }
    if (ang1 < 0.0f && ang1 <= -M_PIf / 48.0f) {
        ang1 = -M_PIf / 48.0f;
    }
    ang0 += ang1;
    NORMRAD(ang0);
    objw->spd[0] = dis * cosf(ang0);
    objw->spd[2] = dis * sinf(ang0);
    zakow->ang = ang0;
}

static void Fuku_Nage2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR spd;

    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    zakow->flag = 1;
    if (++objw->reg1 >= zakow->nageint) {
        SETVECTOR(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
        objw->hitram |= 1;
        return;
    }
    SETVECTOR(pos, objw->posi[0], objw->posi[1] + objw->spd[1], objw->posi[2], 1.0f);
    SETVECTOR(spd, 0.0f, objw->spd[1] * 10.0f, 0.0f, 1.0f);
    if (RayCrsJudgzN(pos, spd) < 10.0f) {
        objw->hitram |= 0x20;
        objw->reg5 = 1;
    }
}

static void Fuku_Normal_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    zakow->flag = 0;
    zakow->pad0 = 1;
    if (RayCrsJudgzN(objw->posi, objw->spd) < 40.0f) {
        objw->spd[0] = 0.0f;
        objw->spd[2] = 0.0f;
        objw->spd[1] = 0.5f;
        return;
    }
    if (klo->bun0 == 27 && klw->mochifuku == objw) {
        objw->spd[1] = 0.0f;
    } else {
        objw->spd[1] += 0.5f;
    }
    if (objw->reg2 & 0x10) {
        objw->bun0 = 7;
        zakow->pad0 = 0;
        objw->spd[1] = zakow->nagespd;
        objw->spd[0] = objw->spd[2] = 0.0f;
        objw->reg1 = objw->reg3 = 0;
        objw->reg2 = 8;
        zakow->flag2 = 0;
        zakow->timer = 0;
    }
    if ((objw->hitram & 0xFFF) && klw->mochifuku == objw) {
        klw->mochifuku = NULL;
    }
    if (!zakow->pad0) {
        objw->posi[1]++;
    }
    objw->posi[0] += objw->spd[0] + klo->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2] + klo->spd[2];
}

static void BalloonDieSub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if (zakow->timer == 3) {
        OkSeOnReq(objw, 2);
    }
    if (zakow->timer >= 4) {
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
    }
    if (zakow->timer == 3 && klw->mochifuku == objw) {
        klw->mochifuku = NULL;
    }
    zakow->timer++;
}

static void Fuku_Nwait_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if (zakow->timer < 5) {
        objw->posi[0] += (klo->posi[0] - objw->posi[0]) / (5.0f - zakow->timer);
        objw->posi[1] += (klo->posi[1] - objw->posi[1]) / (5.0f - zakow->timer);
        objw->posi[2] += (klo->posi[2] - objw->posi[2]) / (5.0f - zakow->timer);
    } else {
        objw->posi[0] = klo->posi[0];
        objw->posi[1] = klo->posi[1];
        objw->posi[2] = klo->posi[2];
        InitNageFukurami(objw, zakow, klo, klw);
        zakow->timer = 0;
        return;
    }
    zakow->timer++;
}

void Z_Balloon01(OBJWORK *objw) {
    ZAKO_WORK4 *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if (objw->bun0 == 0) {
        if (LastBalloonPic == -1) {
            abSetEnemyCatch(objw);
            OkSeOnReq(objw, 0);
            OkSeOnReq(objw, 5);
        }
        LastBalloonPic = zakow->tekipic;
        zakow->pad0 = 0;
        zakow->bnd[0] = NULL;
        zakow->bnd[1] = NULL;
        zakow->bnd[2] = NULL;
        zakow->bnd[3] = NULL;
        objw->freg0 = 0.0f;
        objw->prty = 16;
        objw->option = -1;
        zakow->bomtimer = objw->reg3;
        objw->reg1 = 0;
        objw->reg2 = 0;
        objw->reg5 = 0;
        zakow->timer = 0;
        zakow->count = 0;
        objw->reg6 = 0;
        zakow->nageint = 60;
        zakow->nagespd = 8.0f;
        objw->freg7 = 0.0f;
        objw->rtw.rtn = klo->rtw.rtn;
        objw->rtw.rtp = klo->rtw.rtp;
        objw->rtw.mcn = klo->rtw.mcn;
        SETVECTOR(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
        objw->bun0 = 1;
    }
    if (objw->bun0 == 63) {
        return;
    }
    MoveSub[objw->bun0](objw, zakow);
    OkZSe(objw, zakow->tekipic);
    if (objw->bun0 == 8) {
        return;
    }
    if (!(objw->hitram & 2) && (zakow->flag || objw->bun0 == 3) && OkBalloonHitCheck3(objw, &balloon_hit2) != NULL) {
        objw->hitram |= 1;
    }
    if (objw->hitram & 0x73) {
        abSetEnemyBreak(objw);
        objw->bun0 = 8;
        LastBalloonPic = -1;
        zakow->flag = 0;
        zakow->timer = 0;
        return;
    }
    objw->reg2 &= ~1;
    if (objw->bun0 == 9) {
        if (!zakow->pad0) {
            objw->posi[0] += objw->spd[0];
            objw->posi[1] += objw->spd[1];
            objw->posi[2] += objw->spd[2];
        }
    } else if (!zakow->pad0) {
        objw->posi[0] += objw->spd[0] * objw->freg3 + objw->ang[0] * (1.0f - objw->freg3);
        objw->posi[1] += objw->spd[1] * objw->freg3 + objw->ang[1] * (1.0f - objw->freg3);
        objw->posi[2] += objw->spd[2] * objw->freg3 + objw->ang[2] * (1.0f - objw->freg3);
    }
    OkZBallonSetRot(objw);
    objw->freg5 = klw->yuka_hit;
}
