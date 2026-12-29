#include "okanoyo/okzwk.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okbman.h"
#include "okanoyo/okzdraw.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
#include "okanoyo/mchip00.h"
#include "hoshino/h_gamesnd.h"
#include "take/berny.h"
#include "take/ndhit.h"
#include "take/object.h"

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

extern void OkItemChildSet(OBJWORK *org, ITEM_SUB00 *imov, s32 max);
extern void OkSetOutFlagStat(OBJWORK *objw, s16 flag);
extern OBJWORK *OkGetKloPtr(void);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *zhit);
extern OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *zhit);
extern s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *zhit);
extern void OkInitBalloonHitDead2(OBJWORK *objw, ZAKO_COMMON *zakow, OBJWORK *bln);
extern void OkInitBalloon(OBJWORK *objw);
// Like okzfl00.c, both retail calls pass an extra argument.
extern void EraseHotaruLight();
extern void abSetItemptclB(sceVu0FVECTOR pos, s32 type);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void gimInit2(OBJWORK *objw, void *ptr);

void OkRikriCancel(OBJWORK *objw, OBJWORK *bln) {
    if (((ZAKO_COMMON *)bln->work)->tekipic == 36) {
        bln->hitram &= ~0x80;
        bln->hitram |= 1;
    }
}

s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom) {
    OBJWORK *kazd;
    OBJWORK *bln = NULL;
    HITTBL2 *hittbl;
    HITTBL2 hit;
    HITTBL2 hit2;
    OBJWORK *klo = OkGetKloPtr();
    HERO_WORK *klw = klo->work;
    s16 hitflag;
    sceVu0FVECTOR v;
    sceVu0FVECTOR dir;
    f32 dot;
    s32 dp = OkDebDPcnt;

    if (zakow->tekipic == 227) {
        OkZakoPoseCheck(((ZAKO_BORN *)zakom)->bake, ((ZAKO_BORN *)zakom)->nbake, objw, zakow);
        OkPoseZako1(objw, zakow->flag2);
        return 1;
    }
    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize;
    if (zakow->gspd < 0.0f) {
        hit.yoff = -hit.yoff;
        hit.ysize = -hit.ysize;
    }
    if (zakow->tekipic == 29 || zakow->tekipic == 47) {
        hit2.len = hit.len + 4.0f;
        hit2.ysize = hit.ysize + 2.0f;
        hit2.yoff = hit.yoff;
    } else {
        hit2.len = hit.len;
        hit2.ysize = hit.ysize;
        hit2.yoff = hit.yoff;
    }

    if (objw->hitram & 0x20) {
        OkInitBalloonHitDead2(objw, zakow, bln);
        return -1;
    }
    if ((bln = OkBalloonHitCheck3(objw, &hit2)) != NULL)
        objw->hitram |= 1;
    if (objw->hitram & 1) {
        if (bln != NULL) {
            v[0] = bln->spd[0];
            v[1] = bln->spd[1];
            v[2] = bln->spd[2];
            v[3] = 1.0f;
            sceVu0Normalize(v, v);
            dir[0] = -sinf(objw->rot[1]);
            dir[1] = 0.0f;
            dir[2] = -cosf(objw->rot[1]);
            dir[3] = 0.0f;
            dot = sceVu0InnerProduct(v, dir);
        }
        switch (zakow->tekipic) {
            default:
                OkInitBalloonHitDead2(objw, zakow, bln);
                return -1;
            case 37:
            case 38:
                if (((ZAKO_COMMON *)bln->work)->tekipic != 36)
                    hSeKeyOn(0xC806402A0A802, objw->posi, 0);
                OkInitBalloonHitDead2(objw, zakow, bln);
                return -1;
            case 52:
                if (!(zakow->flag & 0x20)) {
                    OkFurorLightSetCount = 60;
                    if (OkFurorLightPtr != NULL)
                        EraseHotaruLight(OkFurorLightPtr, 2);
                    OkFurorLightPtr = zakow->prt;
                    OkInitBalloon(objw);
                    return -1;
                }
                break;
            case 22:
            case 30:
                if (dot > 0.0f || bln->bun0 == 7) {
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    return -1;
                }
                if (objw->stat1 == 0x800) {
                    if (klo->rtw.mcn - zakow->michinori < 0)
                        objw->reg1 = 1;
                    else
                        objw->reg1 = -1;
                    objw->bun0 = 7;
                    objw->reg5 = 0x3C00;
                } else if (objw->reg3 != 0)
                    break;
                objw->reg3 = 30;
                objw->hitram &= ~1;
                if (zakow->tekipic == 22)
                    OkSeOnReq(objw, 24);
                else
                    OkSeOnReq(objw, 25);
                OkRikriCancel(objw, bln);
                break;
            case 45:
                if (dot > 0.0f || bln->bun0 == 7) {
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    return -1;
                }
                if (objw->reg3 == 0) {
                    objw->reg3 = 30;
                    objw->hitram &= ~1;
                    OkRikriCancel(objw, bln);
                }
                break;
            case 20:
            case 21:
            case 31:
            case 32:
                OkSetChip(objw, zakow->tekipic);
                switch (zakow->tekipic) {
                    case 20:
                        OkSeOnReq(objw, 18);
                        zakow->tekipic = 1;
                        break;
                    case 21:
                        OkSeOnReq(objw, 18);
                        zakow->tekipic = 20;
                        break;
                    case 31:
                        OkSeOnReq(objw, 19);
                        zakow->tekipic = 29;
                        break;
                    case 32:
                        OkSeOnReq(objw, 19);
                        zakow->tekipic = 31;
                        break;
                }
                zakow->flag = 0;
                objw->pad0 = 0;
                EraseSfxObject(((tOBJECT2 *)objw->_hOp)->pSfx);
                EraseSfxObject(((tOBJECT2 *)objw->_hOp)->pMir);
                freemem(objw->_hOp);
                objw->_hOp = NULL;
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                objw->hitram &= ~1;
                if (objw->stat1 == 0x800 && objw->bun0 == 1) {
                    ZMOTSET(zakow, 1);
                    objw->bun0 = 7;
                    if (klo->rtw.mcn - zakow->michinori < 0)
                        objw->reg1 = 1;
                    else
                        objw->reg1 = -1;
                    objw->reg5 = 0x2C00;
                }
                if (objw->stat1 == 0x800 && objw->bun0 == 6)
                    ZMOTSET(zakow, 240);
                OkRikriCancel(objw, bln);
                break;
            case 27:
                if (bln == NULL) {
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    return -1;
                }
                if (bln->bun0 == 7) {
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    return -1;
                }
                OkSeOnReq(objw, 16);
                objw->hitram &= ~1;
                OkRikriCancel(objw, bln);
                break;
            case 35:
                if (bln == NULL) {
                    if (objw->sflag != 1) {
                        ITEM_SUB00 imov;
                        if (objw->reg6 != -1 && !(objw->reg6 & 0x6000))
                            imov.type = 1;
                        else
                            imov.type = 0;
                        imov.out = 256;
                        imov.o_time = 60;
                        OkItemChildSet(objw, &imov, 5);
                    }
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    OkSetOutFlagStat(objw, 4);
                    return -1;
                }
                if (bln->bun0 == 7) {
                    if (objw->sflag != 1) {
                        ITEM_SUB00 imov;
                        if (objw->reg6 != -1 && !(objw->reg6 & 0x6000))
                            imov.type = 1;
                        else
                            imov.type = 0;
                        imov.out = 256;
                        imov.o_time = 60;
                        OkItemChildSet(objw, &imov, 5);
                        OkSetOutFlagStat(objw, 4);
                    }
                    OkInitBalloonHitDead2(objw, zakow, bln);
                    return -1;
                }
                OkSeOnReq(objw, 16);
                objw->hitram &= ~1;
                break;
            case 23:
                if (zakow->tekipic == 23 && (klw->gimm_flag & 4))
                    klw->gimm_flag &= ~4;
                OkInitBalloonHitDead2(objw, zakow, bln);
                return -1;
            case 29:
            case 47:
                if (objw->sflag != 1) {
                    ITEM_SUB00 imov;
                    imov.out = 256;
                    imov.o_time = 60;
                    if (objw->stat1 == 0x800) {
                        imov.type = 1;
                        OkItemChildSet(objw, &imov, 5);
                        OkSetOutFlagStat(objw, 4);
                    } else {
                        imov.type = 0;
                        OkItemChildSet(objw, &imov, 5);
                        OkSetOutFlagStat(objw, 4);
                    }
                }
                OkInitBalloonHitDead2(objw, zakow, bln);
                return -1;
            case 9:
            case 28:
            case 39:
            case 40:
            case 41:
            case 42:
            case 48:
            case 53:
            case 54:
            case 58:
            case 72:
            case 74:
            case 76:
            case 78:
            case 80:
            case 81:
            case 82:
            case 83:
            case 84:
            case 86:
            case 89:
            case 90:
            case 97:
            case 295:
            case 296:
                break;
        }
    }

    if ((kazd = OkZakoKAZDHitCheck2(objw, &hit2)) != NULL) {
        sceVu0Normalize(v, kazd->muki);
        dir[0] = -sinf(objw->rot[1]);
        dir[1] = 0.0f;
        dir[2] = -cosf(objw->rot[1]);
        dir[3] = 0.0f;
        dot = sceVu0InnerProduct(v, dir);
        switch (zakow->tekipic) {
            default:
                if (!(zakow->flag & 0x20)) {
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    return -1;
                }
                kazd->hitram = 2;
                break;
            case 52:
                if (!(zakow->flag & 0x20)) {
                    OkFurorLightSetCount = 60;
                    kazd->hitram = 2;
                    if (OkFurorLightPtr != NULL)
                        EraseHotaruLight(OkFurorLightPtr, 2);
                    OkFurorLightPtr = zakow->prt;
                    OkInitBalloon(objw);
                    return -1;
                }
                kazd->hitram = 2;
                break;
            case 11:
            case 17:
            case 18:
                klw->gimm_flag |= 0x8000;
                if (!(zakow->flag & 0x20)) {
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    return -1;
                }
                kazd->hitram = 2;
                break;
            case 19:
                if (!(zakow->flag & 0x20)) {
                    klw->gimm_flag |= 0x118000;
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    return -1;
                }
                kazd->hitram = 2;
                break;
            case 40:
                OkBossFlag = 1;
                kazd->hitram = 1;
                OkInitBalloon(objw);
                klw->gimm_flag |= 0x18000;
                break;
            case 56:
                if (!(zakow->flag & 0x20) && kazd->hitram != 2) {
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    if (objw->reg5) {
                        EraseBernyFire((OBJWORK *)objw->reg5);
                        objw->reg5 = 0;
                    }
                    return -1;
                }
                kazd->hitram = 2;
                break;
            case 22:
            case 30:
                if (dot > 0.0f) {
                    OkSetChip(objw, zakow->tekipic);
                    if (zakow->tekipic == 30)
                        OkSetChip(objw, 22);
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    return -1;
                }
                if (objw->stat1 == 0x800) {
                    ZMOTSET(zakow, 14);
                    objw->bun0 = 7;
                    if (klo->rtw.mcn - zakow->michinori < 0)
                        objw->reg1 = 1;
                    else
                        objw->reg1 = -1;
                    objw->reg5 = 0x3C00;
                    kazd->hitram = 2;
                } else if (objw->reg3 != 0)
                    break;
                objw->reg3 = 30;
                if (zakow->tekipic == 30)
                    OkSeOnReq(objw, 25);
                else
                    OkSeOnReq(objw, 24);
                SetNdhit(objw->posi);
                return 1;
            case 45:
                if (dot > 0.0f) {
                    OkSetChip(objw, zakow->tekipic);
                    kazd->hitram = 1;
                    OkInitBalloon(objw);
                    return -1;
                }
                if (objw->reg3 == 0) {
                    objw->reg3 = 30;
                    OkSeOnReq(objw, 24);
                    kazd->hitram = 2;
                    SetNdhit(objw->posi);
                    return 1;
                }
                break;
            case 20:
            case 21:
            case 31:
            case 32:
                if (zakow->tekipic == 20 || zakow->tekipic == 21)
                    OkSeOnReq(objw, 20);
                else
                    OkSeOnReq(objw, 21);
                kazd->hitram = 2;
                SetNdhit(objw->posi);
                return 1;
            case 29:
            case 47:
                if (objw->stat1 == 0x800) {
                    objw->stat = 0;
                    OkSeOnReq(objw, 23);
                    if (objw->draw != OkDrawGeneralFT) {
                        OkModelSetBlnT(objw, zakow->tekipic, OkDrawGeneralFT, OkDrawGeneralMirFT);
                        objw->draw = OkDrawGeneralFT;
                    }
                    objw->bun0 = 13;
                    zakow->timer = -1;
                    kazd->hitram = 2;
                    gimInit2(objw, NULL);
                    objw->freg0 = 60.0f;
                    objw->freg2 = 1.570796f;
                    return 1;
                }
                break;
            case 9:
            case 27:
            case 28:
            case 35:
            case 39:
            case 42:
                OkSeOnReq(objw, 16);
                kazd->hitram = 2;
                SetNdhit(objw->posi);
                return 1;
            case 41:
            case 48:
            case 53:
            case 54:
            case 58:
            case 72:
            case 74:
            case 76:
            case 78:
            case 80:
            case 81:
            case 82:
            case 83:
            case 84:
            case 89:
            case 90:
            case 97:
            case 295:
            case 296:
                break;
        }
    }

    if ((hitflag = OkZakoKLHitCheck4(objw, &hit)) != 0)
        klo->hitram |= hitflag;
    if (zakow->tekipic == 29 && objw->draw == OkDrawGeneralFT)
        klo->hitram &= ~hitflag;
    if (zakow->tekipic == 47 && objw->draw == OkDrawGeneralFT)
        klo->hitram &= ~hitflag;
    if (klo->hitram & hitflag) {
        switch (zakow->tekipic) {
            case 41:
                if (klw->mochifuku != NULL) {
                    ZAKO_WORK *zkw = klw->mochifuku->work;
                    if ((zkw->tekipic == 18 || zkw->tekipic == 17) && (klo->reg0 & 1))
                        klo->hitram &= ~hitflag;
                    else if (klo->hitram & 1)
                        klo->hitram = 4;
                    else
                        klo->hitram = 8;
                } else if (klo->hitram & 1)
                    klo->hitram = 4;
                else
                    klo->hitram = 8;
                break;
            case 85:
            case 89:
            case 90:
                klo->hitram &= ~hitflag;
                break;
            case 295:
                abSetItemptclB(objw->posi, 2);
                hSeKeyOn(0x4B04B01CA00302, objw->posi, 0);
                OkDebDPcnt++;
                OkDebDPStcnt++;
                if ((dp < 100 && OkDebDPcnt >= 100) || (dp < 200 && OkDebDPcnt >= 200)) {
                    hSeKeyOn(0x4B04B01CA00306, objw->posi, 0);
                    GameGbl.kloZanki[0]++;
                }
                OkKillObj(objw, NULL);
                klo->hitram &= ~hitflag;
                return -1;
            case 296:
                abSetItemptclB(objw->posi, 4);
                hSeKeyOn(0x4B04B01CA00305, objw->posi, 0);
                OkDebDPcnt += 5;
                OkDebDPStcnt += 5;
                if ((dp < 100 && OkDebDPcnt >= 100) || (dp < 200 && OkDebDPcnt >= 200)) {
                    hSeKeyOn(0x4B04B01CA00306, objw->posi, 0);
                    GameGbl.kloZanki[0]++;
                }
                OkKillObj(objw, NULL);
                klo->hitram &= ~hitflag;
                return -1;
            case 54:
                klo->hitram &= ~3;
                klo->hitram |= 0x200;
                // Retail branches straight to the epilogue without setting a return value.
                return;
        }
    }
    OkZakoPoseCheck(((ZAKO_BORN *)zakom)->bake, ((ZAKO_BORN *)zakom)->nbake, objw, zakow);
    switch (objw->stat1) {
        case 0x800:
        default:
            if (objw->bun0 != 2 && objw->bun0 != 4)
                OkPoseZako1(objw, zakow->flag2);
            break;
        case 0x803:
            if (objw->bun0 == 5)
                OkPoseZako1(objw, zakow->flag2);
            break;
        case 0x804:
            if (objw->bun0 == 4)
                OkPoseZako1(objw, zakow->flag2);
            break;
        case 0x805:
            if (objw->bun0 == 1 || objw->bun0 == 5)
                OkPoseZako1(objw, zakow->flag2);
            break;
        case 0x80C:
            if (objw->bun0 != 4)
                OkPoseZako1(objw, zakow->flag2);
            // fall through
        case 0x80D:
            if (objw->bun0 == 2 || objw->bun0 == 1)
                OkPoseZako1(objw, zakow->flag2);
            break;
        case 0x801:
        case 0x802:
        case 0x808:
        case 0x80B:
            OkPoseZako1(objw, zakow->flag2);
            break;
    }
    if (OkDisappearChk(objw) == -1) {
        OkKillObj(objw, NULL);
        return -1;
    }
    return 1;
}

s32 OkAbeEffBupHit(sceVu0FVECTOR pos, HITTBL2 *hit) {
    OBJWORK *obj;
    s32 next = 0;

    while ((obj = OkGetOBJWORKD(6, 13, next, &next)) != NULL) {
        if (OkGetDistanceXYZ(pos, obj->posi) < 100.0f)
            return 1;
    }
    return 0;
}
