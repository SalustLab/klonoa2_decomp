#include "okanoyo/okzfk00.h"
#include "nakano/camera.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "okanoyo/okzmain.h"
#include "hoshino/h_gamesnd.h"
#include "take/berny.h"
#include "take/object.h"
#include "take/hotaru.h"
#include <ee_vu0.h>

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

extern f32 OkObjPolyHitB(OBJWORK *objw, sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox);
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
extern f32 _atan2(f32 y, f32 x);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern f32 OkfGetDis(f32 xdis, f32 ydis);
extern void func_00248640(OBJWORK *objw);
extern void func_0023C588(OBJWORK *objw);
extern void *abSetAuraA(OBJWORK *objw, s32 type);
extern void abSetEnemyCatch(OBJWORK *objw);
extern void OkGumScaleset(OBJWORK *objw);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern s32 klmcn;
extern void func_002572A8(void);
extern s32 OkSeClrReq(OBJWORK *objw, s32 se_no);
extern HERO_WORK *OkGetKloWork2(void);
extern OBJWORK *OkGetKloPtr(void);
extern OBJWORK *func_001E1210(OBJWORK *objw, s32 pic);
extern s32 OkGetOutIdx(OBJWORK *objw);
extern void OkSetOutFlagStatArea(s32 index, s16 stat, s32 area);
extern void OkResetMotStat(ZAKO_COMMON *zkw);
extern void func_001E15D0(OBJWORK *objw);
extern void func_002570C8(OBJWORK *objw);
extern OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *zhit);
extern void OkInitBalloon(OBJWORK *objw);
extern void func_002573D8(void);
extern void func_00257468(OBJWORK *objw);
extern void abSetJetimoA(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *zhit);
extern s32 OkHitTameZako(OBJWORK *objw);
extern void abSetEbWaveA(sceVu0FVECTOR posi, f32 scale);
extern OBJWORK *func_002484F8(OBJWORK *objw);

static void func_001E91B0(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fukurami2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Normal_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nage_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonRiseSub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void Fuku_Nage2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonDieSub(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonRiseSubX0(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonRiseSubX1(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonRiseSubX2(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void func_001ECAC0(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonTAME(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void func_001ED238(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void func_001ED5C8(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonPoyo(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void BalloonPoyo2(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void func_001EDA68(OBJWORK *objw, ZAKO_WORK4 *zakow);
static void func_001EDB28(OBJWORK *objw, ZAKO_WORK4 *zakow);
void func_001ECF50(OBJWORK *objw);

HITTBL2 balloon_hit = { 15.0f, 15.0f, 30.0f, 0.0f };
// Z_Balloon00 dispatches through this table at 0x003959E0.
static void (*MoveSub[])(OBJWORK *, ZAKO_WORK4 *) = {
    NULL,
    func_001E91B0,
    Fukurami2_Sub,
    Fuku_Normal_Sub,
    NULL,
    Fuku_Nage_Sub,
    BalloonRiseSub,
    Fuku_Nage2_Sub,
    BalloonDieSub,
    BalloonRiseSubX0,
    BalloonRiseSubX1,
    BalloonRiseSubX2,
    func_001ECAC0,
    BalloonTAME,
    func_001ED238,
    func_001ED5C8,
    NULL,
    BalloonPoyo,
    BalloonPoyo2,
    func_001EDA68,
    func_001EDB28,
};

f32 RikriCnt = 0.0f;
s32 OkReBalloon = 0;
s32 BuppyCnt = 0;
s32 bnd[4] = {};
s32 LastBalloonBnd = 0;
OBJWORK *LastFuror = NULL;
s32 OkReFuror = 0;
s32 LastFurorBnd = 0;
sceVu0FVECTOR klortvec = {};

void OkLastBalloonPicClr(void) {
    LastBalloonPic = -1;
}

void Z_BalloonXX(OBJWORK *objw) {
    HERO_WORK *klw = OkGetKloWork2();
    OBJWORK *klo = OkGetKloPtr();
    OBJWORK *mochi;
    OBJWORK *zak;
    ZAKO_WORK4 *zakow;
    s32 i;

    switch (objw->bun0) {
        case 0:
            objw->bun0 = 1;
            break;
        case 1:
            objw->bun0 = 2;
            break;
        case 2:
            OkFurorLightPtr = NULL;
            if (LastFuror != (OBJWORK *)-1) {
                OkReFuror = 1;
                func_001E1210(NULL, 52);
            }
            if (LastBalloonPic != -1) {
                OkReBalloon = 1;
                func_001E1210(NULL, LastBalloonPic);
                klo->reg0 |= 1;
                objw->bun0++;
            } else {
                objw->bun0 += 2;
            }
            break;
        case 3:
            objw->bun0 = 4;
            break;
        case 4:
            objw->bun0 = 5;
            break;
        case 5:
            objw->bun0 = 6;
            break;
        case 6:
            objw->bun0 = 7;
            break;
        case 7:
            if (GameGbl.wipe.outtime != 64 && !(GameGbl.flag & 0x20)) {
                break;
            }
            if (LastFuror != (OBJWORK *)-1) {
                OkFurorLightCount += 4;
            }
            mochi = klw->mochifuku;
            i = 0;
            while ((zak = OkGetOBJWORKD(2, 0, i, &i)) != NULL) {
                if ((!(klo->reg0 & 1) || zak != mochi) && LastFuror != zak) {
                    OkReSetOutFlagStatArea(zak->pad0 & 0xFF, 2, (zak->pad0 >> 8) & 0xFF);
                    zak->hitram = 1;
                }
            }
            objw->bun0 = 8;
            if (!mochi || !(klo->reg0 & 1)) {
                break;
            }
            switch (mochi->bun0) {
                case 1:
                case 2:
                    break;
                default:
                    return;
            }
            zakow = mochi->work;
            LastBalloonPic = zakow->tekipic;
            switch (zakow->tekipic) {
                case 36:
                    RikriCnt = 0.0f;
                    for (i = 0; i < 4; i++) {
                        if (zakow->bnd[i]) {
                            bnd[i] = (s32)zakow->bnd[i];
                            RikriCnt++;
                        }
                    }
                    if (mochi->sflag == 0) {
                        LastBalloonBnd = OkGetOutIdx(mochi) | ((GameGbl.vision & 0xFF) << 8);
                        OkSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
                    }
                    break;
                case 37:
                case 38:
                    BuppyCnt = zakow->bomtimer;
                    if (mochi->sflag == 0) {
                        LastBalloonBnd = OkGetOutIdx(mochi) | ((GameGbl.vision & 0xFF) << 8);
                        OkSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
                    }
                    break;
                case 23:
                    if (mochi->sflag == 0) {
                        LastBalloonBnd = OkGetOutIdx(mochi) | ((GameGbl.vision & 0xFF) << 8);
                        OkSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
                    }
                    break;
            }
            break;
        case 8:
            break;
    }
}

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

static void func_001E8C10(OBJWORK *objw, ZAKO_WORK4 *zakow, OBJWORK *klo, HERO_WORK *klw) {
    sceVu0FVECTOR vec;

    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    zakow->flag = 0;
    klo->reg0 &= ~1;
    klw->spflag = 0;
    COPYVECTOR(objw->ang, klo->muki);
    switch (objw->live) {
        case 1:
            objw->bun0 = 6;
            break;
        case 3:
            objw->bun0 = 9;
            break;
        default:
            objw->bun0 = 3;
            break;
    }
    zakow->count = 0;
    GetMichiVec(&objw->rtw, vec);
    sceVu0Normalize(vec, vec);
    sceVu0CopyVector(klortvec, vec);
}

static void func_001E8CC8(OBJWORK *objw, ZAKO_WORK4 *zakow, OBJWORK *klo, HERO_WORK *klw) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR rot;
    sceVu0FMATRIX m;

    klo->reg0 &= ~1;
    zakow->flag2 = klw->buki_muki;
    objw->reg3 = 0;
    klo->reg0 &= ~2;
    if (klw->buki_muki & 2) {
        if (klo->reg0 & 0x200) {
            GetMichiVec(&klo->rtw, vec);
            GetMichiRotXY(vec, rot);
            NORMRAD(rot[1]);
            rot[1] += klw->okuyuka->rot[1];
            NORMRAD(rot[1]);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixY(m, m, rot[1]);
            sceVu0ApplyMatrix(vec, m, vec);
            sceVu0Normalize(objw->spd, vec);
            if (klw->buki_muki & 1) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
            if (GameGbl.vision == 0xB10) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
            objw->spd[0] += klw->okuyuka->spd[0] / 12.0f;
            objw->spd[2] += klw->okuyuka->spd[2] / 12.0f;
        } else {
            GetTaniVector(objw->posi, GameGbl.cam.posi, objw->spd);
            if (klw->buki_muki & 1) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
        }
        objw->spd[0] *= 12.0f;
        objw->spd[1] *= 12.0f;
        objw->spd[2] *= 12.0f;
    } else {
        if (klo->reg0 & 0x200) {
            GetMichiVec(&klo->rtw, vec);
            GetMichiRotXY(vec, rot);
            rot[1] += M_PI_2f;
            NORMRAD(rot[1]);
            rot[1] += klw->okuyuka->rot[1];
            NORMRAD(rot[1]);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixY(m, m, rot[1]);
            sceVu0ApplyMatrix(vec, m, vec);
            sceVu0Normalize(objw->spd, vec);
            zakow->flag2 |= 2;
            if (!(klw->buki_muki & 1)) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
            if (GameGbl.vision == 0xB10) {
                objw->spd[0] = -objw->spd[0];
                objw->spd[2] = -objw->spd[2];
            }
            objw->spd[0] += klw->okuyuka->spd[0] / 8.0f;
            objw->spd[2] += klw->okuyuka->spd[2] / 8.0f;
        } else {
            SetTaniVector(objw->spd, klo->muki);
        }
        objw->spd[0] *= 8.0f;
        objw->spd[1] *= 8.0f;
        objw->spd[2] *= 8.0f;
    }
    zakow->scale[0] = 1.0f;
    zakow->scale[1] = 1.0f;
    zakow->scale[2] = 1.0f;
    zakow->ang = atan2(objw->spd[2], objw->spd[0]);
    zakow->yold = klo->posi[1] - 29.0f * zakow->g;
    objw->reg1 = 0;
    objw->reg2 = 8;
    zakow->timer = 0;
    objw->bun0 = 5;
    zakow->timer = 0;
    OkSeOnReq(objw, 3);
    switch (zakow->tekipic) {
        case 11:
            OkSeOffReq(objw, 17);
            break;
        case 36:
            OkSeOffReq(objw, 22);
            break;
    }
}

static void func_001E91B0(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    OBJWORK *kzd = GameGbl.kazd;
    f32 tmp;
    s32 i;

    if (klw->gimm_flag & 0x800) {
        zakow->g = -1.0f;
    } else {
        zakow->g = 1.0f;
    }
    klo->reg0 &= ~2;
    zakow->flag = 0;
    objw->hitram = 0;
    objw->reg3 = 0;
    objw->rtw = klo->rtw;
    zakow->scale[0] = 1.0f;
    zakow->scale[1] = 1.0f;
    zakow->scale[2] = 1.0f;
    if (kzd->hitram != 8) {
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
        if (klo->bun0 != 27 && !(objw->reg2 & 0x40) && zakow->tekipic != 52) {
            return;
        }
        kzd->hitram = 8;
    }
    if (zakow->tekipic == 52) {
        zakow->timer = 0;
        objw->bun0 = 19;
        OkResetMotStat((ZAKO_COMMON *)zakow);
        OkModelSetBlnT(objw, zakow->tekipic, NULL, NULL);
        klo->reg0 &= ~1;
        if (OkReFuror == 1) {
            func_001E15D0(objw);
            OkFurorLightPtr = zakow->prt;
            SetHotaruLightMode(OkFurorLightPtr, 3);
            OkReFuror = -1;
            return;
        }
        if (LastFurorBnd != -1 && LastFurorBnd != (OkGetOutIdx(objw) | ((GameGbl.vision & 0xFF) << 8))) {
            OkReSetOutFlagStatArea(LastFurorBnd & 0xFF, 2, (LastFurorBnd >> 8) & 0xFF);
        }
        LastFurorBnd = OkGetOutIdx(LastFuror) | ((GameGbl.vision & 0xFF) << 8);
        OkSetOutFlagStatArea(LastFurorBnd & 0xFF, 2, (LastFurorBnd >> 8) & 0xFF);
        objw->pad0 = LastFurorBnd;
        objw->sflag = 0;
        return;
    }
    klo->reg0 |= 1;
    OkModelSetBlnT(objw, zakow->tekipic, OkDrawGeneralFT, OkDrawGeneralMirFT);
    OkSeOffReq(objw, 0);
    zakow->timer = 0;
    objw->bun0 = 2;
    if (klo->bun0 == 38 && (zakow->tekipic == 11 || zakow->tekipic == 18 || zakow->tekipic == 17)) {
        objw->hitram |= 1;
        klw->mochifuku = NULL;
        klo->reg0 &= ~1;
        return;
    }
    klw->mochifuku = objw;
    objw->reg0 = objw->posi[1];
    zakow->tenoff = 0.0f;
    switch (zakow->tekipic) {
        case 19:
            objw->live = 3;
            klo->reg0 &= ~0x20;
            objw->posi[0] = klo->posi[0];
            objw->posi[1] = klo->posi[1] - 75.0f * zakow->g;
            objw->posi[2] = klo->posi[2];
            objw->spd[1] = 0.0f;
            objw->prty = 0;
            if (objw->posi[1] < objw->reg0 - 2830.0f) {
                objw->hitram = 1;
            }
            klw->gimm_flag |= 0x10000;
            klw->spflag |= 1;
            break;
        case 17:
        case 18:
            objw->live = 2;
            klo->reg0 &= ~0x20;
            klw->spflag |= 1;
            break;
        case 11:
            OkSeOnReq(objw, 17);
            objw->live = 1;
            klo->reg0 &= ~0x20;
            klw->spflag |= 1;
            break;
    }
    if (OkReBalloon == 1) {
        objw->pad0 = LastBalloonBnd;
        OkReBalloon = -1;
        LastBalloonPic = -1;
        switch (zakow->tekipic) {
            case 36:
                objw->freg7 = RikriCnt;
                if (objw->freg7 != 0.0f) {
                    if (objw->freg7 == 1.0f) {
                        OkSeOnReqOnly(objw, 22);
                        abSetAuraA(objw, 3);
                        SetSfxVariationClut(((tOBJECT2 *)objw->_hOp)->pSfx, 0, 0, 1.0f);
                    } else if (objw->freg7 == 2.0f) {
                        OkSeOnReqOnly(objw, 22);
                        OkSePitReq(objw, 22, 400, 0);
                        abSetAuraA(objw, 4);
                        SetSfxVariationClut(((tOBJECT2 *)objw->_hOp)->pSfx, 1, 1, 1.0f);
                    } else {
                        OkSeOnReqOnly(objw, 22);
                        OkSePitReq(objw, 22, 800, 0);
                        abSetAuraA(objw, 5);
                        SetSfxVariationClut(((tOBJECT2 *)objw->_hOp)->pSfx, 2, 2, 1.0f);
                    }
                }
                for (i = 0; i < (s32)RikriCnt; i++) {
                    zakow->bnd[i] = (OBJWORK *)bnd[i];
                }
                objw->freg2 = 30.0f;
                if (objw->freg7 != 0.0f) {
                    objw->dreff = func_001ECF50;
                }
                objw->sflag = 1;
                break;
            case 23:
                objw->sflag = 1;
                func_002570C8(objw);
                break;
            case 37:
            case 38:
                objw->sflag = 1;
                zakow->bomtimer = BuppyCnt;
                break;
        }
    }
    if (klo->bun0 == 27 || (objw->reg2 & 0x40)) {
        Fukurami2_Sub(objw, zakow);
    }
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

f32 OkBlnHitCore(OBJWORK *objw, sceVu0FVECTOR p0, sceVu0FVECTOR spd, f32 ofs, s32 *flg) {
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR norm;
    u32 col;
    OBJWORK *movebox;
    f32 dy;
    f32 ty;

    sceVu0Normalize(norm, spd);
    sceVu0ScaleVectorXYZ(vec, norm, ofs);
    sceVu0SubVector(p1, p0, vec);
    sceVu0ScaleVectorXYZ(vec, spd, 8.0f);
    sceVu0AddVector(p2, p0, vec);
    dy = RayCrsJudgzNLcol(p1, p2, &col, tmp);
    ty = OkObjPolyHitB(objw, p1, p2, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    if (dy == 65535.0f) {
        return 65535.0f;
    }
    if (dy - ofs < 20.0f) {
        *flg |= 1;
    }
    return dy - ofs;
}

f32 OkBlnHitCoreKT(OBJWORK *objw, sceVu0FVECTOR p0, sceVu0FVECTOR spd, f32 ofs, s32 *flg) {
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR norm;
    u32 col;
    OBJWORK *movebox;
    f32 dy;
    f32 ty;

    sceVu0Normalize(norm, spd);
    sceVu0ScaleVectorXYZ(vec, norm, ofs);
    sceVu0SubVector(p1, p0, vec);
    sceVu0AddVector(p2, p0, vec);
    dy = RayCrsJudgzNLcol(p1, p2, &col, tmp);
    ty = OkObjPolyHit(objw, p1, p2, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    if (dy == 65535.0f) {
        return 65535.0f;
    }
    if (dy - ofs < 20.0f) {
        *flg |= 1;
    }
    return dy - ofs;
}

// The four hit checks share the p1, vec and ofs stack offsets. tmp and p2 are inferred.
void OkBlnTenHit(OBJWORK *objw, OBJWORK *klo, sceVu0FVECTOR p0, sceVu0FVECTOR spd, s32 *flg) {
    ZAKO_WORK4 *zakow = objw->work;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR ofs;
    f32 dy;
    f32 ty;

    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    sceVu0ScaleVector(ofs, vec, 10.0f);
    sceVu0AddVector(p1, p0, ofs);
    dy = OkBlnHitCore(objw, p1, spd, 40.0f, flg);
    sceVu0SubVector(p1, p0, ofs);
    ty = OkBlnHitCore(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    if (*flg) {
        if (dy < 5.0f) {
            dy = 5.0f;
            if (!(objw->hitram & 0x1000) && klo->spd[1] < 0.0f) {
                klo->spd[1] = 0.01f;
                objw->hitram |= 0x1000;
            } else {
                objw->hitram &= ~0x1000;
            }
            zakow->scale[1] *= dy / 15.0f;
            zakow->scale[0] *= 1.0f + (1.0f - zakow->scale[1]);
            objw->posi[1] += 20.0f - dy - 5.0f * zakow->scale[1];
            return;
        }
        if (dy < 15.0f) {
            zakow->scale[1] *= dy / 15.0f;
            zakow->scale[0] *= 1.0f + (1.0f - zakow->scale[1]);
            objw->posi[1] += 20.0f - dy - 5.0f * zakow->scale[1];
        } else if (dy < 20.0f) {
            objw->posi[1] += 20.0f - dy;
        }
    }
}

void func_001EA310(OBJWORK *objw, OBJWORK *klo, sceVu0FVECTOR p0, sceVu0FVECTOR spd, s32 *flg) {
    ZAKO_WORK4 *zakow = objw->work;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR ofs;
    f32 dy;
    f32 d;

    SETVECTOR(vec, 0.0f, 1.0f, 0.0f, 1.0f);
    sceVu0ScaleVector(ofs, vec, 15.0f);
    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    sceVu0SubVector(p1, p0, ofs);
    dy = OkBlnHitCore(objw, p1, spd, 60.0f, flg);
    if (*flg) {
        if (dy < 5.0f) {
            dy = 5.0f;
            if (!(objw->hitram & 0x2000)) {
                objw->hitram |= 0x2000;
                klo->reg0 |= 2;
            }
            zakow->scale[0] *= dy / 15.0f;
            zakow->scale[1] *= 1.0f + (1.0f - zakow->scale[0]);
            d = 20.0f - dy - 5.0f * zakow->scale[1];
            objw->posi[0] -= vec[0] * d;
            objw->posi[2] -= vec[2] * d;
            return;
        }
        if (dy < 15.0f) {
            zakow->scale[0] *= dy / 15.0f;
            zakow->scale[1] *= 1.0f + (1.0f - zakow->scale[0]);
            d = 20.0f - dy - 5.0f * zakow->scale[1];
            objw->posi[0] -= vec[0] * d;
            objw->posi[2] -= vec[2] * d;
        } else if (dy < 20.0f) {
            d = 20.0f - dy;
            objw->posi[0] -= vec[0] * d;
            objw->posi[2] -= vec[2] * d;
        }
    }
    objw->hitram &= ~0x2000;
    klo->reg0 &= ~2;
}

void OkBlnKabHitKT(OBJWORK *objw, OBJWORK *klo_, sceVu0FVECTOR p0, sceVu0FVECTOR spd, s32 *flg) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR ofs;
    f32 dy;
    f32 ty;

    objw->hitram &= ~0x1000;
    SETVECTOR(vec, 0.0f, 1.0f, 0.0f, 1.0f);
    sceVu0ScaleVector(ofs, vec, 15.0f);
    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    dy = OkBlnHitCoreKT(objw, p0, spd, 60.0f, flg);
    sceVu0AddVector(p1, p0, ofs);
    ty = OkBlnHitCoreKT(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    sceVu0AddVector(p1, p1, ofs);
    ty = OkBlnHitCoreKT(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    sceVu0AddVector(p1, p1, ofs);
    ty = OkBlnHitCoreKT(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    sceVu0AddVector(p1, p1, ofs);
    ty = OkBlnHitCoreKT(objw, p1, spd, 20.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    SETVECTOR(vec, 0.0f, 1.0f, 0.0f, 1.0f);
    sceVu0ScaleVector(ofs, vec, 10.0f);
    sceVu0AddVector(p1, p1, ofs);
    ty = OkBlnHitCoreKT(objw, p1, spd, 20.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    if (*flg && !(dy < 0.0f) && dy < 20.0f) {
        objw->hitram |= 0x2000;
        objw->reg3 = 0;
        klw->mispd = 0;
        return;
    }
    objw->hitram &= ~0x2000;
}

void OkBlnTenHitKT(OBJWORK *objw, OBJWORK *klo, sceVu0FVECTOR p0, sceVu0FVECTOR spd, s32 *flg) {
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR ofs;
    f32 dy;
    f32 ty;

    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    sceVu0ScaleVector(ofs, vec, 12.0f);
    dy = OkBlnHitCore(objw, p0, spd, 40.0f, flg);
    sceVu0AddVector(p1, p0, ofs);
    ty = OkBlnHitCore(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    sceVu0SubVector(p1, p0, ofs);
    ty = OkBlnHitCore(objw, p1, spd, 40.0f, flg);
    if (dy > ty) {
        dy = ty;
    }
    if (*flg && dy < 20.0f) {
        objw->hitram |= 0x1000;
        klo->posi[1] = klposb[1];
        return;
    }
    objw->hitram &= ~0x1000;
}

static void Fukurami2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OKDEBDATAEX *debp = okDebData.debp;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    f32 ty;
    f32 tmp;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR bak; // Unused vectors inferred from the stack gaps before vec and tmp1.
    sceVu0FVECTOR vec;
    sceVu0FVECTOR p1;
    sceVu0FVECTOR p2;
    sceVu0FVECTOR tmp1;
    s32 kabflg;
    s32 tenflg;

    if (GameGbl.kloLife[0] == 0) {
        objw->hitram |= 1;
        return;
    }
    if (klw->gimm_flag & 0x800) {
        zakow->g = -1.0f;
    } else {
        zakow->g = 1.0f;
    }
    zakow->flag = 1;
    if (klo->reg0 & 0x200) {
        objw->rtw = klw->okuyuka->rtw;
    } else {
        objw->rtw = klo->rtw;
    }
    if (objw->reg2 & 0x40) {
        func_001E8CC8(objw, zakow, klo, klw);
        klw->gimm_flag |= 0x8000;
        return;
    }
    if (klo->bun0 == 27) {
        s16 spflag;

        if (zakow->tekipic == 23) {
            func_002572A8();
            OkSeOnReq(objw, 17);
        }
        objw->posi[0] = klo->posi[0];
        objw->posi[2] = klo->posi[2];
        objw->posi[1] = klo->posi[1] - 75.0f * zakow->g;
        objw->reg2 &= 0x20;
        spflag = klw->spflag & ~3;
        func_001E8C10(objw, zakow, klo, klw);
        klw->spflag = spflag;
        klo->reg0 &= ~0x20;
        return;
    }
    zakow->count += 128;
    ty = klo->posi[1] - 75.0f * zakow->g - 3.0f * sinf(M_PIf * zakow->count / 4096.0f);
    tmp = 2.0f;
    if (objw->live == 1 || objw->live == 2) {
        tmp = 1.0f;
    }
    if (okCwork.DirectCam >= 1 && okCwork.DirectCam <= 8) {
        tmp = 1.0f;
    }
    zakow->scale[0] = 1.0f;
    zakow->scale[1] = 1.0f;
    sceVu0CopyVector(spd, objw->posi);
    objw->posi[0] += (klo->posi[0] - objw->posi[0]) / tmp;
    objw->posi[1] += (ty - objw->posi[1]) / tmp;
    objw->posi[2] += (klo->posi[2] - objw->posi[2]) / tmp;
    spd[0] = objw->posi[0] - spd[0];
    spd[1] = objw->posi[1] - spd[1];
    spd[2] = objw->posi[2] - spd[2];
    GetMichiVec(&objw->rtw, vec);
    tenflg = 0;
    kabflg = 0;
    sceVu0CopyVector(pos, objw->posi);
    SETVECTOR(vec, klo->muki[0], 0.0f, klo->muki[2], 1.0f);
    sceVu0Normalize(vec, vec);
    if (GameGbl.vision == 0x600 || GameGbl.vision == 0x602 || GameGbl.vision == 0xB01) {
        if (klw->Muki == 0) {
            sceVu0CopyVector(klortvec, vec);
        } else {
            sceVu0CopyVector(vec, klortvec);
        }
    }
    kabflg = 0;
    if ((klw->spflag & 1) && !klw->yuka_hit) {
        sceVu0CopyVector(tmp1, spd);
        tmp1[1] = 0.0f;
        OkBlnKabHitKT(objw, klo, objw->posi, tmp1, &kabflg);
        tmp1[0] = 0.0f;
        tmp1[1] = -1.0f;
        tmp1[2] = 0.0f;
        if (objw->hitram & 0x2000) {
            s32 mcn = GetMichinori(&klo->rtw);
            SetMichinori(&klo->rtw, mcn);
            MichiMove(&klo->rtw, -objw->reg3);
            MichiPosiXZ(&klo->rtw, klo->posi);
            objw->reg3 = 0;
        }
        OkBlnTenHitKT(objw, klo, objw->posi, tmp1, &tenflg);
    } else {
        s32 rev = 0;

        if (GameGbl.vision == 0x901) {
            rev = 1;
        }
        if (objw == klw->mochifuku && (objw->hitram & 0x1000)) {
            klw->gimm_flag &= ~0x8000;
            objw->hitram &= ~0x1000;
        }
        if (rev == 1) {
            spd[0] = spd[2] = 0.0f;
            if (spd[1] == 0.0f) {
                spd[1] = -1.0f;
            }
            spd[1] *= zakow->g;
            if (kabflg == 0) {
                OkBlnTenHit(objw, klo, objw->posi, spd, &tenflg);
            }
            if (objw->hitram & 0x1000) {
                klo->posi[1] = klposb[1];
            }
            SETVECTOR(pos, klo->posi[0], klo->posi[1] - 75.0f * zakow->g, klo->posi[2], 1.0f);
        }
        if (tenflg == 0) {
            func_001E9AE8(objw, klo, pos, vec, -10.0f, 1.0f, 0, &kabflg);
            if (tenflg == 0 && kabflg == 0) {
                func_001E9AE8(objw, klo, pos, vec, -10.0f, -1.0f, 2, &kabflg);
            }
        }
        if ((objw->hitram & 0x2000) && (klo->reg0 & 2)) {
            s32 mcn = GetMichinori(&klo->rtw);
            MichiMove(&klo->rtw, klmcn - mcn);
            MichiPosiXZ(&klo->rtw, klo->posi);
        }
        if (rev != 1) {
            spd[0] = spd[2] = 0.0f;
            if (spd[1] == 0.0f) {
                spd[1] = -1.0f;
            }
            if (kabflg == 0) {
                OkBlnTenHit(objw, klo, objw->posi, spd, &tenflg);
            }
            if (objw->hitram & 0x1000) {
                klo->posi[1] = klposb[1];
                OkSeOnReq(objw, 4);
            }
        }
        if (objw->hitram & 0x1000) {
            klw->gimm_flag |= 0x8000;
            OkSeOnReq(objw, 4);
        }
        if (!(tenflg & 2)) {
            OkSeClrReq(objw, 4);
        }
    }
    if (objw->live == 1) {
        if (objw->posi[1] < objw->reg0 - 283) {
            objw->hitram = 1;
        }
        if (tenflg) {
            objw->hitram = 1;
        }
    }
    if (objw->live == 3) {
        objw->bun0 = 9;
        objw->spd[1] = 0.0f;
        objw->prty = 0;
        if (objw->posi[1] < objw->reg0 - 2830.0f) {
            objw->hitram = 1;
        }
    }
    if (objw->live == 2) {
        if (zakow->tekipic == 18) {
            if (objw->posi[1] < objw->reg0 - debp->zak_com.tetton2_ypmax) {
                objw->hitram = 1;
            }
            if (objw->reg1 > debp->zak_com.tetton2_count) {
                objw->hitram = 1;
            }
            if (objw->reg1 > debp->zak_com.tetton2_count - 120) {
                OkTObjScaleffXZ(((tOBJECT2 *)objw->_hOp)->pSfx, objw->freg4, 0.5f);
                objw->freg4 += M_PIf / 16.0f;
            }
        } else {
            if (objw->posi[1] < objw->reg0 - debp->zak_com.tetton2_ypmax - 256) {
                objw->hitram = 1;
            }
            if (objw->reg1 > 1200) {
                objw->hitram = 1;
            }
            if (objw->reg1 > 1080) {
                OkTObjScaleffXZ(((tOBJECT2 *)objw->_hOp)->pSfx, objw->freg4, 0.5f);
                objw->freg4 += M_PIf / 16.0f;
            }
        }
        objw->reg1++;
    }
    if (objw->hitram & 0xFFF) {
        klo->reg0 &= ~1;
    }
}

static void Fuku_Nage_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    f32 dy;
    f32 ty;
    f32 by;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR next;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR bak;
    sceVu0FVECTOR dst;
    sceVu0FVECTOR vec;
    u32 col;
    OBJWORK *movebox;
    s64 wspd;
    f32 dis;
    f32 ang0;
    f32 ang1;

    zakow->flag = 1;
    if (objw == klw->mochifuku) {
        klw->gimm_flag &= ~0x8000;
    }
    zakow->scale[1] = 1.0f;
    zakow->scale[0] = 1.0f;
    zakow->scale[2] = 1.0f;
    if (zakow->tekipic == 23 && (klw->gimm_flag & 4)) {
        klw->gimm_flag &= ~4;
    }
    if (objw->reg1 < 6) {
        objw->posi[1] += (zakow->yold - objw->posi[1]) / 2.0f;
    }
    switch (zakow->tekipic) {
        case 36:
        case 37:
        case 38:
            if (++objw->reg1 >= 84) {
                objw->hitram |= 0x20;
                return;
            }
            break;
        default:
            if (++objw->reg1 >= 60) {
                objw->hitram |= 0x20;
                return;
            }
            break;
    }

    SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVECTOR(spd, objw->spd[0] * 4.0f, objw->spd[1] * 4.0f, objw->spd[2] * 4.0f, 1.0f);
    sceVu0AddVector(next, objw->posi, spd);
    dy = RayCrsJudgzNLcol(pos, next, &col, norm);
    by = dy;
    ty = OkObjPolyHit(objw, pos, next, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    if (dy == 65535.0f) {
        SETVECTOR(pos, objw->posi[0], objw->posi[1] + 20.0f, objw->posi[2], 1.0f);
        sceVu0AddVector(next, objw->posi, spd);
        dy = RayCrsJudgzNLcol(pos, next, &col, norm);
        ty = OkObjPolyHit(objw, pos, next, &movebox);
        if (ty < dy) {
            dy = ty;
        }
        if (dy == 65535.0f) {
            SETVECTOR(pos, objw->posi[0], objw->posi[1] - 20.0f, objw->posi[2], 1.0f);
            sceVu0AddVector(next, objw->posi, spd);
            dy = RayCrsJudgzNLcol(pos, next, &col, norm);
            ty = OkObjPolyHit(objw, pos, next, &movebox);
            if (ty < dy) {
                dy = ty;
            }
        }
    }
    if (objw->live == 4) {
        if (dy <= 20.0f) {
            sceVu0CopyVector(bak, objw->spd);
            bak[3] = 1.0f;
            sceVu0Normalize(bak, bak);
            objw->spd[0] = 0.0f;
            objw->spd[1] = 0.0f;
            objw->spd[2] = 0.0f;
            SETVECTOR(zakow->hitpos, pos[0] + bak[0] * dy, pos[1], pos[2] + bak[2] * dy, 1.0f);
            SETVECTOR(zakow->bakpos, pos[0], pos[1], pos[2], 1.0f);
            objw->bun0 = 17;
            zakow->timer = 0;
            OkSeOnReq(objw, 16);
            return;
        }
    } else if (dy < 20.0f) {
        if (ty > by) {
            switch ((s32)col) {
                case 0xFF:
                case 0x8000:
                case 0x800000:
                case 0xFF0000:
                case 0xFFFF00:
                case 0xFFFFFF:
                    objw->hitram |= 0x20;
                    return;
            }
        } else {
            objw->hitram |= 0x20;
            return;
        }
    }
    if (zakow->flag2 & 2) {
        return;
    }
    wspd = (zakow->flag2 & 1) ? -0x8000 : 0x8000;
    MichiPosi(&objw->rtw, bak);
    MichiMove(&objw->rtw, wspd);
    MichiPosi(&objw->rtw, dst);
    dis = OkGetDistanceXZ(bak, dst);
    objw->spd[0] = dis * cosf(zakow->ang);
    objw->spd[2] = dis * sinf(zakow->ang);
    dy = (dst[1] - objw->posi[1]) * zakow->g;
    if (dy <= 29.0f * zakow->g) {
        dy -= 29.0f * zakow->g;
        if (dy < -48.0f * zakow->g) {
            if (dy > -8.0f * zakow->g) {
                objw->spd[1] = -48.0f * zakow->g;
            } else {
                objw->spd[1] = 0.0f;
            }
        } else {
            objw->spd[1] = dy;
        }
    } else {
        objw->spd[1] = 0.0f;
    }
    if (!(objw->reg1 & 3) && objw->reg1 <= 30) {
        GetMichiVec(&objw->rtw, vec);
        ang0 = _atan2(objw->spd[2], objw->spd[0]);
        ang1 = _atan2(vec[2], vec[0]);
        if (zakow->flag2 & 1) {
            ang1 += M_PIf;
        }
        NORMRAD(ang1);
        ang1 = OkAngDef(ang0, ang1);
        if (ang1 > 0.0f && ang1 >= M_PIf / 24.0f) {
            ang1 = M_PIf / 24.0f;
        }
        if (ang1 < 0.0f && ang1 <= -M_PIf / 24.0f) {
            ang1 = -M_PIf / 24.0f;
        }
        ang0 += ang1;
        NORMRAD(ang0);
        objw->spd[0] = dis * cosf(ang0);
        objw->spd[2] = dis * sinf(ang0);
        zakow->ang = ang0;
    }
}

static void Fuku_Nage2_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    f32 dy;
    f32 ty;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR next;
    sceVu0FVECTOR norm;
    u32 col;
    OBJWORK *movebox = NULL;

    objw->spd[1] = zakow->nagespd * zakow->g;
    zakow->flag = 1;
    zakow->scale[1] = 1.0f;
    zakow->scale[0] = 1.0f;
    zakow->scale[2] = 1.0f;
    switch (zakow->tekipic) {
        case 36:
        case 37:
        case 38:
            if (++objw->reg1 >= 84) {
                SETVECTOR(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
                objw->hitram |= 1;
                return;
            }
            break;
        default:
            if (++objw->reg1 >= zakow->nageint) {
                SETVECTOR(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
                objw->hitram |= 1;
                return;
            }
            break;
    }
    SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVECTOR(spd, objw->spd[0] * 4.0f, objw->spd[1] * 4.0f, objw->spd[2] * 4.0f, 1.0f);
    sceVu0AddVector(next, objw->posi, spd);
    dy = RayCrsJudgzNLcol(pos, next, &col, norm);
    if (dy <= 20.0f) {
        switch ((s32)col) {
            case 0xFF:
            case 0x8000:
            case 0x800000:
            case 0xFF0000:
            case 0xFFFF00:
                objw->hitram |= 0x20;
                return;
        }
    }
    ty = OkObjPolyHit(objw, pos, next, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    if (objw->live == 4 && dy <= 20.0f) {
        objw->spd[1] = 0.0f;
        SETVECTOR(zakow->hitpos, pos[0], pos[1] + dy, pos[2], 1.0f);
        SETVECTOR(zakow->bakpos, pos[0], pos[1], pos[2], 1.0f);
        objw->bun0 = 18;
        OkSeOnReq(objw, 16);
        zakow->timer = 0;
        objw->reg3 = (s32)movebox;
    } else if (dy < 10.0f) {
        if (objw->live == 4) {
            objw->posi[1] = objw->posi[1] + dy - 10.0f;
            COPYVECTOR(objw->ang, objw->posi);
            objw->reg1 = zakow->bomtimer;
            objw->bun0 = 3;
            zakow->pad0 = 1;
        } else {
            objw->hitram |= 0x20;
            objw->reg5 = 1;
        }
    }
}

static void Fuku_Normal_Sub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    OBJWORK *kazd;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR norm;
    sceVu0FVECTOR next;
    sceVu0FVECTOR vec;
    u32 col;
    OBJWORK *movebox = NULL;
    f32 dy;
    f32 ty;

    zakow->flag = 0;
    zakow->pad0 = 1;
    SETVECTOR(pos, objw->posi[0] + klo->muki[0] * 5.0f, objw->posi[1], objw->posi[2] + klo->muki[0] * 5.0f, 1.0f);
    SETVECTOR(spd, klo->muki[0] * 10.0f, 0.0f, klo->muki[2] * 10.0f, 1.0f);
    dy = RayCrsJudgzN(pos, spd);
    if (dy < 20.0f && objw == klw->mochifuku) {
        klo->reg0 |= 2;
    }
    SETVECTOR(pos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    sceVu0AddVector(spd, pos, objw->spd);
    SETVECTOR(vec, 0.0f, 60.0f * zakow->g, 0.0f, 1.0f);
    sceVu0AddVector(next, objw->posi, vec);
    dy = RayCrsJudgzNLcol(objw->posi, next, &col, norm);
    if (dy <= 40.0f) {
        switch ((s32)col) {
            case 0xFF:
            case 0x8000:
            case 0x800000:
            case 0xFF0000:
            case 0xFFFF00:
                objw->hitram |= 0x20;
                return;
        }
    }
    ty = OkObjPolyHit(objw, pos, spd, &movebox);
    if (ty < dy) {
        dy = ty;
    }
    if (movebox) {
        objw->reg3 = (s32)movebox;
    }
    if (objw->reg3) {
        if (((OBJWORK *)objw->reg3)->stat1 == 0x200E) {
            GIMM_COMMON *gmw = ((OBJWORK *)objw->reg3)->work;

            objw->posi[0] += gmw->tmp[0];
            objw->posi[2] += gmw->tmp[2];
            objw->posi[1] += gmw->tmp[1];
            zakow->bakpos[1] += gmw->tmp[1];
            zakow->hitpos[1] += gmw->tmp[1];
        } else {
            objw->posi[1] += ((OBJWORK *)objw->reg3)->spd[1];
        }
    }
    if (dy < 40.0f) {
        if ((kazd = OkZakoKAZDHitCheck2(objw, &balloon_hit)) != NULL) {
            if (objw->live == 4 && zakow->bomtimer > 1 && !(objw->hitram & 1)) {
                if (!(zakow->flag & 0x20)) {
                    OkInitBalloon(objw);
                    kazd->hitram = 1;
                    objw->bun0 = 1;
                    zakow->pad0 = 0;
                }
            } else {
                objw->hitram = 1;
            }
            return;
        }
        if (zakow->tekipic != 23) {
            objw->spd[0] = 0.0f;
            objw->spd[2] = 0.0f;
            if (objw->live != 4) {
                objw->spd[1] = 0.5f * zakow->g;
                if (zakow->count > 60) {
                    objw->hitram = 1;
                } else {
                    zakow->count++;
                }
            }
            zakow->scale[0] = 1.0f;
            zakow->scale[1] = 1.0f;
            zakow->scale[2] = 1.0f;
            return;
        }
        objw->spd[1] += 0.5f * zakow->g;
    } else if (klo->bun0 == 27 && klw->mochifuku == objw) {
        objw->spd[1] = 0.0f;
    } else if (objw->live == 4) {
        zakow->flag = 1;
        if ((objw->spd[1] < 32.0f && zakow->g > 0.0f) || (objw->spd[1] > -32.0f && zakow->g < 0.0f)) {
            objw->spd[1] += 0.75f * zakow->g;
        } else {
            objw->spd[1] = 32.0f * zakow->g;
        }
    } else {
        objw->spd[1] += 0.5f * zakow->g;
    }
    switch (objw->live) {
        case 1:
        case 2:
        case 3:
        case 4:
            break;
        default:
            if (klo->bun0 == 10) {
                objw->hitram = 1;
                if (zakow->tekipic == 23) {
                    OkSeOffReq(objw, 17);
                    func_002573D8();
                    klw->gimm_flag &= ~0xC;
                }
                return;
            }
            if (zakow->tekipic != 23 && zakow->timer > 30) {
                objw->bun0 = 7;
                zakow->pad0 = 0;
                objw->spd[1] = zakow->nagespd * zakow->g;
                objw->spd[0] = objw->spd[2] = 0.0f;
                objw->reg1 = objw->reg3 = 0;
                objw->reg2 = 8;
                zakow->flag2 = 0;
                zakow->timer = 0;
                return;
            }
            zakow->timer++;
            break;
    }
    if (objw->reg2 & 0x10) {
        if (zakow->tekipic == 23) {
            if (klo->hitram & 3) {
                objw->hitram = 1;
                OkSeOffReq(objw, 17);
                return;
            }
            func_00257468(objw);
            OkSeOffReq(objw, 17);
            OkSeOnReq(objw, 18);
            objw->bun0 = 13;
            zakow->timer = 0;
        } else {
            if (klo->hitram & 3) {
                objw->hitram = 1;
                return;
            }
            objw->bun0 = 7;
            zakow->pad0 = 0;
            objw->spd[1] = zakow->nagespd * zakow->g;
            objw->spd[0] = objw->spd[2] = 0.0f;
            objw->reg1 = objw->reg3 = 0;
            objw->reg2 = 8;
            zakow->flag2 = 0;
            zakow->timer = 0;
        }
    }
    if (klo->bun0 == 41 || (klw->gimm_flag & 0x10)) {
        objw->bun0 = 7;
        zakow->pad0 = 0;
        objw->spd[1] = zakow->nagespd * zakow->g;
        objw->spd[0] = objw->spd[2] = 0.0f;
        objw->reg1 = objw->reg3 = 0;
        objw->reg2 = 8;
        zakow->flag2 = 0;
        zakow->timer = 0;
        if (klw->mochifuku == objw) {
            klw->mochifuku = NULL;
        }
    }
    if (zakow->pad0 == 0) {
        objw->posi[1]++;
    }
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
}

static void BalloonPoyo(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    zakow->flag = 1;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    objw->posi[0] = zakow->bakpos[0] + cosf(zakow->ang) * sinf(M_PIf * zakow->timer / 12.0f) * 5.0f;
    objw->posi[2] = zakow->bakpos[2] + sinf(zakow->ang) * sinf(M_PIf * zakow->timer / 12.0f) * 5.0f;
    if (objw->reg3) {
        if (((OBJWORK *)objw->reg3)->stat1 == 0x200E) {
            GIMM_COMMON *gmw = ((OBJWORK *)objw->reg3)->work;

            objw->posi[0] += gmw->tmp[0];
            objw->posi[2] += gmw->tmp[2];
            objw->posi[1] += gmw->tmp[1];
            zakow->bakpos[1] += gmw->tmp[1];
            zakow->hitpos[1] += gmw->tmp[1];
        } else {
            objw->posi[1] += ((OBJWORK *)objw->reg3)->spd[1];
        }
    }
    zakow->scale[0] = OkGetDistanceXZ(objw->posi, zakow->hitpos) / 20.0f;
    zakow->scale[1] = 1.0f + (1.0f - zakow->scale[0]);
    if (zakow->timer > 12.0f) {
        objw->reg1 = zakow->bomtimer;
        objw->bun0 = 3;
        objw->posi[0] = zakow->bakpos[0];
        objw->posi[2] = zakow->bakpos[2];
    }
    zakow->timer++;
}

static void BalloonPoyo2(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    zakow->flag = 1;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    objw->posi[1] = zakow->bakpos[1] + sinf(M_PIf * zakow->timer / 18.0f) * 5.0f;
    if (objw->reg3) {
        if (((OBJWORK *)objw->reg3)->stat1 == 0x200E) {
            GIMM_COMMON *gmw = ((OBJWORK *)objw->reg3)->work;

            objw->posi[0] += gmw->tmp[0];
            objw->posi[2] += gmw->tmp[2];
            objw->posi[1] += gmw->tmp[1];
            zakow->bakpos[1] += gmw->tmp[1];
            zakow->hitpos[1] += gmw->tmp[1];
        } else {
            objw->posi[1] += ((OBJWORK *)objw->reg3)->spd[1];
        }
    }
    zakow->scale[1] = (zakow->hitpos[1] - objw->posi[1]) / 20.0f;
    zakow->scale[0] = 1.0f + (1.0f - zakow->scale[1]);
    if (zakow->timer > 18.0f) {
        objw->reg1 = zakow->bomtimer;
        objw->bun0 = 3;
        objw->posi[1] = zakow->bakpos[1];
        zakow->scale[1] = 1.0f;
        zakow->scale[0] = 1.0f;
    }
    zakow->timer++;
}

static void BalloonRiseSub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR spd; // Inferred second vector at sp+0x10. Only vec is accessed.
    OBJWORK *klo = GameGbl.klonoa;

    objw->rtw.rtp = klo->rtw.rtp;
    objw->rtw.mcn = klo->rtw.mcn;
    objw->rtw.rtp = klo->rtw.rtp;
    objw->rtw.mcn = klo->rtw.mcn;
    zakow->flag = 1;
    objw->spd[1] -= 0.125;
    vec[0] = objw->posi[0];
    vec[1] = objw->posi[1] - 10.0f;
    vec[2] = objw->posi[2];
    GetMichiVec(&objw->rtw, vec);
    objw->reg1++;
}

static void BalloonRiseSubX0(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->rtw = klo->rtw;
    zakow->flag = 1;
    objw->spd[3] = cosf(M_PIf * objw->reg1 / 90.0f) * 0.3f;
    objw->spd[1] -= objw->spd[3];
    objw->posi[0] = klo->posi[0];
    objw->posi[2] = klo->posi[2];
    objw->posi[1] += objw->spd[1];
    if (objw->reg1 == 0) {
        okCwork.DirectCam = 11;
    } else {
        okCwork.DirectCam = 12;
    }
    if (objw->reg1 == 0) {
        OkSeOnReq(objw, 18);
        OkSePitReq(objw, 18, 0, 1);
    }
    if (objw->reg1 == 90) {
        objw->bun0++;
        objw->reg1 = 0;
    }
    objw->reg1++;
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

static void func_001ECAC0(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;

    objw->rtw.rtp = klo->rtw.rtp;
    objw->rtw.mcn = klo->rtw.mcn;
    objw->spd[3] = objw->spd[1] / 32.0f;
    objw->spd[1] -= objw->spd[3];
    objw->posi[1] += objw->spd[1];
    objw->posi[0] = klo->posi[0];
    objw->posi[2] = klo->posi[2];
    if (objw->reg1 >= 105) {
        OkTObjScaleffXZ(((tOBJECT2 *)objw->_hOp)->pSfx, objw->freg4, 0.25f);
        objw->freg4 += M_PI_8f;
    }
    if (objw->reg1 == 105) {
        OkSeOffReq(objw, 20);
        OkSeOnReq(objw, 22);
    }
    if (objw->reg1 == 180) {
        OkSeOffReq(objw, 22);
        objw->hitram = 1;
        objw->reg1 = 0;
        klo->reg0 &= ~1;
        okCwork.DirectCam = 16;
        hSeKeyOn(0xC80C80CA20112, klo->posi, 0);
    }
    objw->reg1++;
}

static void BalloonDieSub(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    s32 i;

    if (objw->live == 4) {
        objw->hitram |= 0x100;
        if (objw->sflag) {
            OkReSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
        }
        OkOnikInovol(objw, zakow->timer);
        func_00248640(objw);
        zakow->timer++;
        return;
    }
    if (zakow->timer == 3) {
        OkSeOnReq(objw, 2);
    }
    if (zakow->timer >= 4) {
        for (i = 0; i < 4; i++) {
            if (zakow->bnd[i]) {
                OkReSetOutFlagStatArea((s32)zakow->bnd[i] & 0xFF, 2, ((s32)zakow->bnd[i] >> 8) & 0xFF);
            }
        }
        switch (zakow->tekipic) {
            case 11:
            case 17:
            case 18:
                klw->gimm_flag &= ~0x8000;
                break;
            case 36:
                if (objw->freg7 > 0.0f) {
                    func_0023C588(objw);
                }
            case 37:
            case 38:
                if (objw->sflag) {
                    OkReSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
                }
                break;
            case 19:
                klo->reg0 &= ~1;
                klw->gimm_flag &= ~0x118000;
                okCwork.DirectCam = 16;
                abDeleteJetimoA(objw);
                OkSeOffReq(objw, 20);
                OkSeOffReq(objw, 22);
                break;
            case 23:
                klw->gimm_flag &= ~4;
                func_00257638(objw);
                func_00257148(objw);
                if (objw->sflag) {
                    OkReSetOutFlagStatArea(LastBalloonBnd & 0xFF, 2, (LastBalloonBnd >> 8) & 0xFF);
                }
                break;
        }
        OkOutFlagDieSet(objw->htblid);
        OkFreeOBJWORK(objw);
    }
    if (zakow->timer == 3 && klw->mochifuku == objw) {
        klw->mochifuku = NULL;
        klo->reg0 &= ~1;
    }
    zakow->timer++;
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

void DrawOinkTest(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    s32 red;
    f32 r;
    ZAKO_WORK4 *zakow = objw->work;
    f32 time = zakow->bomtimer;
    sceVu0FVECTOR pos;

    red = zakow->bomtimer / 900 * 255;
    SETVECTOR(c0, 255, 255, 255, 128);
    SETVECTOR(c1, 255, 0, red, 0);
    COPYVECTOR(pos, objw->posi);
    if (zakow->bomtimer < 240) {
        r = sinf(M_PIf / (time / 1920.0f)) * 20.0f;
        abDrawFlaer(pos, 20.0f + r, c0, c1, -30.0f);
    } else {
        abDrawFlaer(pos, 20.0f, c0, c1, -30.0f);
    }
}

void DrawTest2(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    s32 alpha = objw->reg1;

    SETVECTOR(c0, 255, 255, 255, alpha);
    SETVECTOR(c1, 255, 255, 0, 0);
    abDrawFlaer(objw->posi, objw->freg2, c0, c1, -30.0f);
}

void RikriTest(OBJWORK *objw, f32 rad, f32 r, s32 timer, f32 div, s32 alpha) {
    ZAKO_WORK4 *zakow = objw->work;
    s32 i;
    sceVu0FVECTOR tmp; // Demo local at sp+0x00. Retail retains only the angle calculations.

    NORMRAD(rad);
    for (i = 0; i < 4; i++) {
        if (zakow->bnd[i]) {
            NORMRAD(rad);
        }
    }
}

static void func_001ED238(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    sceVu0FVECTOR tmp;
    f32 rad;
    f32 r;
    s32 i;
    SFXOBJ *pSfx = ((tOBJECT2 *)objw->_hOp)->pSfx;

    if (zakow->timer == 0) {
        objw->dreff = func_001ECF50;
        objw->freg3 = 0.0f;
        objw->spd[0] = objw->spd[1] = objw->spd[2] = objw->freg3;
        if (objw->freg7 == 1.0f) {
            func_0023C588(objw);
        } else if (objw->freg7 == 2.0f) {
            func_0023C588(objw);
        } else {
            func_0023C588(objw);
        }
        objw->freg7++;
        zakow->flag = 0;
        objw->hitram &= ~0x80;
        // Both four-slot loops survive in retail, with no work left in their bodies.
        for (i = 0; i < 4; i++) {
            (void)zakow->bnd[i];
        }
        OkSeOnReq(objw, 20);
        abSetEnemyCatch(objw);
    }
    if (zakow->timer >= 59) {
        OkSeOffReq(objw, 20);
    }
    if (zakow->timer >= 60) {
        COPYVECTOR(objw->ang, objw->posi);
        zakow->timer = 0;
        objw->bun0 = 15;
        objw->ang[3] = 1.0f;
        OkSeOnReq(objw, 21);
        if (objw->freg7 == 1.0f) {
            abSetAuraA(objw, 3);
            SetSfxVariationClut(pSfx, 0, 0, 1.0f);
        } else if (objw->freg7 == 2.0f) {
            abSetAuraA(objw, 4);
            SetSfxVariationClut(pSfx, 1, 1, 1.0f);
        } else {
            abSetAuraA(objw, 5);
            SetSfxVariationClut(pSfx, 2, 2, 1.0f);
        }
        return;
    }
    rad = M_TWOPIf * zakow->timer / 30.0f;
    NORMRAD(rad);
    r = 300.0f;
    objw->freg2 = zakow->timer / 2;
    tmp[1] = objw->posi[1] + sinf(rad) * r;
    tmp[0] = objw->posi[0] + cosf(GameGbl.cam.ang[1]) * (cosf(rad) * r);
    tmp[2] = objw->posi[2] + sinf(GameGbl.cam.ang[1]) * (cosf(rad) * r);
    OkhobjScaleSet(objw, (120 - zakow->timer) / 120.0f);
    objw->freg1 = rad;
    RikriTest(objw, rad, 120.0f, zakow->timer / 4, 16.0f, 128);
    for (i = 0; i < 4; i++) {
        (void)zakow->bnd[i];
    }
    zakow->timer++;
}

static void func_001ED5C8(OBJWORK *objw, ZAKO_WORK4 *zakow) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    f32 itp = zakow->timer / 60.0f;
    OBJWORK *kazd = GameGbl.kazd;
    sceVu0FVECTOR tmp;
    f32 r2;
    s32 a;

    sinf(M_PIf * zakow->timer / 60.0f); // Retail discards the result at 0x001ED644.
    r2 = 200.0f - objw->ang[3];
    objw->ang[3] *= 1.095f;
    if (r2 < 0.0f) {
        r2 = 0.0f;
    }
    COPYVECTOR(tmp, klo->posi);
    tmp[1] -= 75.0f;
    tmp[1] -= cosf(M_PIf * zakow->timer / 30.0f / 2.0f) * r2;
    tmp[0] -= sinf(klo->rot[1]) * r2;
    tmp[2] -= cosf(klo->rot[1]) * r2;
    objw->posi[0] = objw->ang[0] * (1.0f - itp) + tmp[0] * itp;
    objw->posi[1] = objw->ang[1] * (1.0f - itp) + tmp[1] * itp;
    objw->posi[2] = objw->ang[2] * (1.0f - itp) + tmp[2] * itp;
    if (zakow->timer >= 60) {
        zakow->timer = 60;
        if (klo->bun0 == 27) {
            return;
        }
        if (klw->mochifuku && klw->mochifuku != objw && (klo->reg0 & 1)) {
            ZAKO_WORK4 *zw = klw->mochifuku->work;

            switch (zw->tekipic) {
                case 19:
                    klw->mochifuku->hitram = 1;
                    break;
                case 37:
                case 38:
                    klw->mochifuku->hitram = 1;
                    klw->mochifuku->bun0 = 8;
                    func_00248640(klw->mochifuku);
                    OkOutFlagDieSet(klw->mochifuku->htblid);
                    BalloonDieSub(klw->mochifuku, zw);
                    abSetEnemyBreak(klw->mochifuku);
                    break;
                case 36:
                    klw->mochifuku->bun0 = 8;
                    klw->mochifuku->hitram = 1;
                    OkOutFlagDieSet(klw->mochifuku->htblid);
                    abSetEnemyBreak(klw->mochifuku);
                    func_0023C588(klw->mochifuku);
                    break;
                case 68:
                case 69:
                    OkGumScaleset(klw->mochifuku);
                default:
                    OkInitBalloonHitDead(klw->mochifuku, klw->mochifuku->work);
                    break;
            }
        }
        if (klw->gimm_flag && (klw->gimm_flag & 0x700101)) {
            objw->hitram |= 1;
            return;
        }
        OkSeOffReq(objw, 21);
        OkSeOnReqOnly(objw, 22);
        if (objw->freg7 != 1.0f) {
            if (objw->freg7 == 2.0f) {
                OkSePitReq(objw, 22, 400, 0);
            } else {
                OkSePitReq(objw, 22, 800, 0);
            }
        }
        objw->bun0 = 2;
        klo->reg0 |= 1;
        klw->mochifuku = objw;
        klo->reg0 &= ~0x140;
        kazd->hitram &= ~0x10;
        klw->spflag &= ~1;
        klw->gimm_flag &= ~0x8000;
        switch (klo->bun0) {
            case 40:
            case 14:
                klo->bun0 = 15;
                break;
        }
        zakow->timer = 0;
        zakow->flag = 1;
    } else {
        zakow->timer++;
        objw->freg1 += M_PIf / 30.0f;
        r2 = 240 / zakow->timer;
        a = 128 * (60 - zakow->timer) / 60;
        RikriTest(objw, objw->freg1, r2, 60, 8.0f, a);
    }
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

void Z_Balloon00(OBJWORK *objw) {
    ZAKO_WORK4 *zakow = objw->work;
    OBJWORK *hero = GameGbl.klonoa;
    HERO_WORK *herow = hero->work;
    OBJWORK *klo = GameGbl.klonoa;
    s32 i;
    sceVu0FVECTOR next;

    if (GameGbl.kloLife[0] == 0 || (hero->hitram & 0x300)) {
        if (herow->mochifuku == objw && (herow->spflag & 1)) {
            herow->spflag &= ~1;
        }
        herow->mochifuku = NULL;
        hero->reg0 &= ~1;
        objw->stat0 = 0;
        if (zakow->tekipic == 19) {
            klo->reg0 &= ~1;
            herow->gimm_flag &= ~0x118000;
            okCwork.DirectCam = 16;
            abDeleteJetimoA(objw);
            OkSeOffReq(objw, 20);
            OkSeOffReq(objw, 22);
        }
        return;
    }
    if (objw->bun0 == 0) {
        for (i = 0; i < 4; i++) {
            zakow->seno[i] = 0;
        }
        if (LastBalloonPic == -1 && zakow->tekipic != 52) {
            abSetEnemyCatch(objw);
            OkSeOnReq(objw, 0);
            OkSeOnReq(objw, 5);
        }
        if (zakow->tekipic == 52) {
            LastFuror = objw;
        }
        objw->pad0 = OkGetOutIdx(objw) | ((GameGbl.vision & 0xFF) << 8);
        objw->sflag = 0;
        zakow->pad0 = 0;
        for (i = 0; i < 4; i++) {
            zakow->bnd[i] = NULL;
        }
        for (i = 0; i < 4; i++) {
            zakow->idx[i] = -1;
        }
        objw->freg0 = 0.0f;
        objw->prty = 16;
        objw->live = -1;
        zakow->bomtimer = objw->stat;
        objw->reg1 = 0;
        objw->reg2 = 0;
        objw->reg5 = 0;
        objw->freg7 = 0.0f;
        zakow->timer = 0;
        zakow->count = 0;
        objw->reg6 = 0;
        zakow->nageint = 60;
        zakow->nagespd = 8.0f;
        objw->rtw.rtp = hero->rtw.rtp;
        objw->rtw.mcn = hero->rtw.mcn;
        switch (zakow->tekipic) {
            case 37:
                objw->dreff = DrawOinkTest;
                objw->live = 4;
                zakow->bomtimer = 900;
                break;
            case 38:
                objw->dreff = DrawOinkTest;
                objw->live = 4;
                zakow->bomtimer = objw->stat;
                break;
            case 23:
                OkSeOnReq(objw, 19);
                herow->gimm_flag |= 4;
                break;
            case 19:
                abSetJetimoA(objw);
                break;
            case 36:
                objw->prty = 15;
                break;
        }
        objw->bun0 = 1;
    }
    if (objw->bun0 == 63 && !(objw->hitram & 0x20)) {
        return;
    }
    MoveSub[objw->bun0](objw, zakow);
    OkZSe(objw, zakow->tekipic);
    if (objw->bun0 == 8 || objw->bun0 == 13) {
        return;
    }
    if (GameGbl.kloLife[0] == 0 || (klo->hitram & 0x300)) {
        objw->hitram |= 1;
    }
    if (!(objw->hitram & 2) && (zakow->flag || objw->bun0 == 3)) {
        OBJWORK *zak = OkBalloonHitCheck3(objw, &balloon_hit);

        if (zak != NULL) {
            ZAKO_WORK4 *zw = zak->work;

            if (zakow->tekipic != 36) {
                if (zw->tekipic == 36 && OkHitTameZako(objw)) {
                    zak->hitram |= 0x80;
                    objw->bun0 = 63;
                    if (objw->live == 4) {
                        func_00248640(objw);
                    }
                    objw->live = 0;
                    if (objw->bun0 == 2) {
                        GameGbl.klonoa->reg0 &= ~1;
                    }
                    abSetEbWaveA(objw->posi, 1.0f);
                    i = 0;
                    do {
                        if (zw->bnd[i] == NULL) {
                            zw->bnd[i] = (OBJWORK *)objw->pad0;
                            OkSetOutFlagStat(objw, 2);
                            break;
                        }
                    } while (++i < 4);
                    objw->bun0 = 8;
                } else {
                    objw->hitram |= 1;
                }
            }
            if (objw->live == 4) {
                if (((ZAKO_WORK4 *)zak->work)->tekipic != 36) {
                    if (zakow->bomtimer > 0) {
                        zakow->bomtimer--;
                    }
                    if (zakow->bomtimer == 0 && objw->bun0 != 1) {
                        objw->hitram = 1;
                        if (objw->bun0 == 2) {
                            GameGbl.klonoa->reg0 &= ~1;
                        }
                    }
                } else {
                    s32 j;

                    func_00248640(objw);
                    objw->bun0 = 63;
                    objw->live = 0;
                    if (objw->bun0 == 2) {
                        GameGbl.klonoa->reg0 &= ~1;
                    }
                    abSetEbWaveA(objw->posi, 1.0f);
                    j = 0;
                    do {
                        if (zw->bnd[j] == NULL) {
                            zw->bnd[j] = (OBJWORK *)objw->pad0;
                            OkSetOutFlagStat(objw, 2);
                            break;
                        }
                    } while (++j < 4);
                    objw->bun0 = 8;
                    return;
                }
            }
        }
    }
    if (objw->live == 4) {
        if (zakow->bomtimer > 0) {
            zakow->bomtimer--;
        }
        if (zakow->bomtimer == 60) {
            func_002484F8(objw);
            OkSeOnReq(objw, 17);
        }
        if (zakow->bomtimer == 0) {
            func_00248640(objw);
            if (objw->bun0 != 1) {
                objw->hitram = 1;
                if (objw->bun0 == 2) {
                    GameGbl.klonoa->reg0 &= ~1;
                }
            }
        }
    }
    if (zakow->tekipic == 36 && (objw->hitram & 0x80)) {
        if (objw->freg7 >= 4.0f) {
            objw->bun0 = 8;
            zakow->flag = 0;
            zakow->timer = 0;
            return;
        }
        objw->bun0 = 14;
        objw->hitram = 0;
        OkSeOffReq(objw, 22);
    }
    if (zakow->tekipic == 36 && objw->bun0 != 14 && objw->bun0 != 15) {
        OkhObjScaleUp((tOBJECT2 *)objw->_hOp, 1.0f, 8.0f);
    }
    if (objw->hitram & 0x73) {
        if (zakow->tekipic != 52) {
            abSetEnemyBreak(objw);
        }
        if (objw->live == 4) {
            abSetBuppyA(objw->posi);
            OkSeOnReq(objw, 18);
        }
        if (zakow->tekipic == 37 || zakow->tekipic == 38) {
            func_00248640(objw);
        }
        objw->bun0 = 8;
        zakow->flag = 0;
        zakow->timer = 0;
        return;
    }
    if (objw->live == 3) {
        sceVu0FVECTOR p1;
        sceVu0FVECTOR p2;
        sceVu0FVECTOR norm;
        sceVu0FVECTOR spd;
        sceVu0FVECTOR vec;
        u32 col;
        f32 dy;
        f32 ty;

        SETVECTOR(spd, objw->spd[0] * 20.0f, objw->spd[1] * 20.0f, objw->spd[2] * 20.0f, 1.0f);
        SETVECTOR(vec, klo->muki[0] * 20.0f, 0.0f, klo->muki[2] * 20.0f, 1.0f);
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0SubVector(p1, p1, spd);
        dy = RayCrsJudgzNLcol(p1, p2, &col, norm);
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0AddVector(p2, p2, vec);
        sceVu0SubVector(p1, p1, spd);
        sceVu0AddVector(p1, p1, vec);
        ty = RayCrsJudgzNLcol(p1, p2, &col, norm);
        if (ty < dy) {
            dy = ty;
        }
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0SubVector(p2, p2, vec);
        sceVu0SubVector(p1, p1, spd);
        sceVu0SubVector(p1, p1, vec);
        ty = RayCrsJudgzNLcol(p1, p2, &col, norm);
        if (ty < dy) {
            dy = ty;
        }
        klo->reg0 &= ~2;
        if (dy != 65535.0f) {
            klo->reg0 |= 2;
        }
        SETVECTOR(spd, 0.0f, objw->spd[1] * 10.0f, 0.0f, 1.0f);
        SETVECTOR(vec, klo->muki[0] * 10.0f, 0.0f, klo->muki[2] * 10.0f, 1.0f);
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0SubVector(p1, p1, spd);
        dy = RayCrsJudgzNLcol(p1, p2, &col, norm);
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0AddVector(p2, p2, vec);
        sceVu0SubVector(p1, p1, spd);
        sceVu0AddVector(p1, p1, vec);
        ty = RayCrsJudgzNLcol(p1, p2, &col, norm);
        if (ty < dy) {
            dy = ty;
        }
        sceVu0CopyVector(p1, objw->posi);
        sceVu0AddVector(p2, p1, spd);
        sceVu0SubVector(p2, p2, vec);
        sceVu0SubVector(p1, p1, spd);
        sceVu0SubVector(p1, p1, vec);
        ty = RayCrsJudgzNLcol(p1, p2, &col, norm);
        if (ty < dy) {
            dy = ty;
        }
        if (dy != 65535.0f) {
            klo->reg0 &= ~2;
            objw->reg1 = 0;
            objw->bun0 = 8;
            hero->reg0 &= ~1;
            herow->gimm_flag &= ~0x118000;
            okCwork.DirectCam = 16;
            zakow->flag = 0;
            zakow->timer = 0;
            return;
        }
    }
    objw->reg2 &= ~1;
    if (objw->live != 3 && zakow->pad0 == 0) {
        objw->posi[0] += objw->spd[0];
        objw->posi[1] += objw->spd[1];
        objw->posi[2] += objw->spd[2];
    }
    switch (zakow->tekipic) {
        case 19:
            OkZBallonJSetRot(objw);
            break;
        case 17:
        case 18:
            OkZBallonKSetRot(objw);
            break;
        case 37:
            OkZBallonOSetRot(objw);
            break;
        case 11:
            break;
        default:
            OkZBallonSetRot(objw);
            break;
    }
    if (zakow->g < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
    if (herow->mochifuku && herow->yuka_hit && herow->mochifuku->reg3 &&
        herow->mochifuku->live == 2 && herow->yuka_hit != objw->freg5) {
        herow->mochifuku->reg3 = herow->mispd;
        herow->mochifuku->reg4 = 0;
    }
    objw->freg5 = herow->yuka_hit;
}

void Hero_Hakobare_OkSub(OBJWORK *objw, HERO_WORK *herow) {
    sceVu0IVECTOR vi0;
    sceVu0FVECTOR vf0;
    OKDEBDATAEX *debp = okDebData.debp;
    s32 mcnspd = debp->zak_com.tetton2_mcspd;
    s32 mcnmax = debp->zak_com.tetton2_mcmax;
    OBJWORK *mochi;

    vi0[0] = debp->zak_com.tetton2_upspd;
    vi0[1] = debp->zak_com.tetton2_upmax;
    vi0[2] = debp->zak_com.tetton2_dwspd;
    vi0[3] = debp->zak_com.tetton2_dwmax;
    ee_itof12(vf0, vi0);
    mochi = herow->mochifuku;
    if (mochi != NULL) {
        switch (mochi->live) {
            case 2: {
                OBJWORK *zak;
                ZAKO_WORK *zakow;
                // Collision vectors inferred from sp+0x20..0x4F before i, as in Fukurami2_Sub.
                sceVu0FVECTOR vec;
                sceVu0FVECTOR p1;
                sceVu0FVECTOR p2;
                s32 i;
                f32 xdis, ydis;
                f32 dis, dis2;

                herow->miexspd = 0;
                CamSetFlwFlag(0);
                if (mochi->freg7 != 0.0f) {
                    herow->mispd = mochi->reg3;
                    mochi->freg7--;
                    goto end_move;
                }

                i = 0;
                while ((zak = OkGetOBJWORKD(3, 0x802, i, &i)) != NULL) {
                    zakow = zak->work;
                    if (zakow->tekipic != 41) {
                        continue;
                    }
                    xdis = (GetMichinori(&zak->rtw) - GetMichinori(&objw->rtw)) / 4096.0f;
                    ydis = zak->posi[1] - (objw->posi[1] - 40.0f);
                    dis = OkfGetDis(xdis, ydis);
                    ydis = zak->posi[1] - objw->posi[1];
                    dis2 = OkfGetDis(xdis, ydis);
                    if (dis2 < dis) {
                        dis = dis2;
                    }
                    if (dis < 30.0f) {
                        mochi->spd[1] = -mochi->spd[1];
                        herow->mispd = -herow->mispd;
                        herow->mispd = -mochi->reg3;
                        herow->miexspd = -herow->miexspd;
                        objw->spd[1] = -objw->spd[1];
                        if (herow->mispd > 0) {
                            mochi->reg3 = mcnmax;
                        } else {
                            mochi->reg3 = -mcnmax;
                        }
                        herow->mispd = mochi->reg3;
                        mochi->freg7 = 4.0f;
                        zakow->motno = 0x80000021;
                        goto end_move;
                    }
                    xdis = (GetMichinori(&zak->rtw) - GetMichinori(&mochi->rtw)) / 4096.0f;
                    ydis = zak->posi[1] - (mochi->posi[1] - 40.0f);
                    dis = OkfGetDis(xdis, ydis);
                    if (dis < 30.0f) {
                        mochi->spd[1] = -mochi->spd[1];
                        herow->mispd = -mochi->reg3;
                        objw->spd[1] = -objw->spd[1];
                        if (herow->mispd > 0) {
                            mochi->reg3 = mcnmax;
                        } else {
                            mochi->reg3 = -mcnmax;
                        }
                        herow->mispd = mochi->reg3;
                        mochi->freg7 = 4.0f;
                        zakow->motno = 0x80000021;
                        goto end_move;
                    }
                }
                if (mochi->freg5 != 0.0f || (objw->reg0 & 3) == 3) {
                    mochi->reg3 = herow->mispd;
                    mochi->reg4 = 0;
                } else if (mochi->hitram & 0x2000) {
                    objw->spd[0] = 0.0f;
                    objw->spd[2] = 0.0f;
                    mochi->reg4 = 0;
                    herow->miexspd = 0;
                    herow->mispd = 0;
                } else {
                    if (herow->mispd != 0) {
                        if (herow->trg & GameGbl.k_jump_button) {
                            if (herow->mispd > 0) {
                                mochi->reg4 = mcnspd;
                            } else if (herow->mispd < 0) {
                                mochi->reg4 = -mcnspd;
                            }
                        }
                        mochi->reg3 += mochi->reg4;
                        if (mochi->reg4 > 0) {
                            mochi->reg4 -= 16;
                            if (mochi->reg4 < 0) {
                                mochi->reg4 = 0;
                            }
                        }
                        if (mochi->reg4 < 0) {
                            mochi->reg4 += 16;
                            if (mochi->reg4 > 0) {
                                mochi->reg4 = 0;
                            }
                        }
                    }
                    if (mochi->reg3 > mcnmax) {
                        mochi->reg3 = mcnmax;
                    }
                    if (mochi->reg3 < -mcnmax) {
                        mochi->reg3 = -mcnmax;
                    }
                    if (herow->miexspd != 0) {
                        herow->mispd = herow->miexspd;
                    } else {
                        herow->mispd = mochi->reg3 + herow->miexspd;
                    }
                }
                if (mochi->hitram & 0x1000) {
                    objw->spd[1] = vf0[0];
                    mochi->spd[1] = 0.0f;
                } else {
                    if (herow->trg & GameGbl.k_jump_button) {
                        mochi->spd[1] = vf0[0];
                    }
                    objw->spd[1] -= mochi->spd[1];
                    if (objw->spd[1] < -vf0[1]) {
                        objw->spd[1] = -vf0[1];
                    }
                    mochi->spd[1] -= 0.5f;
                    if (mochi->spd[1] < 0.0) {
                        mochi->spd[1] = 0.0f;
                    }
                    objw->spd[1] += vf0[2];
                    if (objw->spd[1] > vf0[3]) {
                        objw->spd[1] = vf0[3];
                    }
                }
                break;
            }
            case 3:
                herow->miexspd = 0;
                if (mochi->bun0 == 12) {
                    herow->mispd /= 2;
                }
                objw->spd[1] = mochi->spd[1] - mochi->spd[3];
                break;
            default:
                herow->miexspd = 0;
                objw->spd[1] += -0.125f;
                if (objw->spd[1] < 0.0f) {
                    if (objw->spd[1] < -2.75f) {
                        objw->spd[1] = -2.749f;
                    }
                } else if (objw->spd[1] > 2.908203125f) {
                    objw->spd[1] = 2.908203125f;
                }
                if (mochi->hitram & 0x1000) {
                    objw->spd[1] = 0.05f;
                }
                break;
        }
    }
end_move:
    if (!(herow->spflag & 1)) {
        if (objw->bun0 != 12 && objw->bun0 != 34) {
            objw->spd[1] = 1.0f;
            objw->bun0 = 2;
            herow->gimm_flag &= 0x8000;
        }
    } else if (!(objw->reg0 & 1) && objw->bun0 != 12 && objw->bun0 != 34) {
        objw->bun0 = 2;
        objw->spd[1] = 1.0f;
        herow->spflag &= -2;
        herow->gimm_flag &= 0x8000;
    }
}
