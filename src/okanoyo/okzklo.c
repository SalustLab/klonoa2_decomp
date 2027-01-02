#include "okanoyo/okzbios.h"
#include "okanoyo/okgbs.h"
#include "nakano/route.h"
#include "gbl.h"
#include <ee_vu0.h>
#include <stdlib.h>

typedef struct {
    s32 root1;
    s32 root2;
    s16 rootno0;
    s16 dummy;
    s32 pad2;
} HERO_ROOT_HANI;

extern struct {
    u8 unk0[0x64];
    HERO_ROOT_HANI *hero_root_hani;
    u8 unk68[0x78];
} tekidata;

extern s32 D_3FC4C8;
extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *zhit);

OBJWORK *OkGetKloPtr(void) {
    return GameGbl.klonoa;
}

HERO_WORK *OkGetKloWork(void) {
    return GameGbl.klonoa->work;
}

OBJWORK *OkGetKloPtr2(void) {
    return GameGbl.klonoa;
}

HERO_WORK *OkGetKloWork2(void) {
    return GameGbl.klonoa->work;
}

OBJWORK *OkGetGimRideKlo(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    return klw->movebox == objw ? klo : NULL;
}

s32 OkGetKlorno(void) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if (klo->reg0 & 0x200)
        return GetMichiNo(klw->okuyuka->rtw.rtp);
    return GetMichiNo(klo->rtw.rtp);
}

s32 OkGetKlorno1(void) {
    OBJWORK *klo = GameGbl.klonoa;

    return GetMichiNo(klo->rtw.rtp);
}

s32 OkGetKlomcn(void) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;

    if (klo->reg0 & 0x200)
        return klw->okuyuka->rtw.mcn;
    return klo->rtw.mcn;
}

void OkKloLimGimMove(OBJWORK *objw, ZAKO_COMMON *zakow, s32 *lim0, s32 *lim1) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    RT_WRK rtw;
    s32 ofs;
    f32 y;

    ofs = klw->mispd >= 0 ? 0x10000 : -0x10000;
    rtw.rtp = klo->rtw.rtp;
    SetMichinori(&rtw, klo->rtw.mcn);
    y = MichiPosiY(&rtw);
    SetMichinori(&rtw, klo->rtw.mcn + klw->mispd + ofs);
    if (MichiPosiY(&rtw) > y + 16.0f) {
        if (*lim0 == -1)
            *lim0 = klo->rtw.mcn;
        else if (*lim1 == -1 && abs(*lim0 - klo->rtw.mcn) > 0x10000)
            *lim1 = klo->rtw.mcn;
        if (abs(*lim0 - klo->rtw.mcn) < abs(*lim1 - klo->rtw.mcn))
            SetMichinori(&klo->rtw, *lim0);
        else
            SetMichinori(&klo->rtw, *lim1);
    }
}

s32 OkChkKloScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 flag = 0;
    s32 i;
    HERO_ROOT_HANI *hani;

    if (ntbl < 0) {
        if (res0 > OkGetDistanceXZ(objw->posi, klo->posi))
            flag = 1;
    } else {
        hani = tekidata.hero_root_hani;
        hani += tbl;
        for (i = 0; i < ntbl; i++, hani++) {
            if (hani->rootno0 == OkGetKlorno() && hani->root1 * 4096 <= OkGetKlomcn() &&
                OkGetKlomcn() <= hani->root2 * 4096) {
                flag = 1;
                break;
            }
        }
    }
    return flag;
}

s32 OkGetKloDefMcn(OBJWORK *objw) {
    return GameGbl.klonoa->rtw.mcn - objw->rtw.mcn;
}

s32 OkChkKloRoute(ROUTE *rtp) {
    return rtp == GameGbl.klonoa->rtw.rtp;
}

void OkChkKloRouteYset(OBJWORK *objw, ROUTE *rtp) {
    OBJWORK *klo = GameGbl.klonoa;

    if (OkChkKloRoute(rtp))
        klo->posi[1] += objw->freg3;
}

void OkHitKloFlick(OBJWORK *objw, HITTBL2 *hit) {
    OBJWORK *klo = GameGbl.klonoa;
    s16 flag = OkZakoKLHitCheck4(objw, hit);

    if (flag) {
        if (flag == 2)
            klo->hitram |= 8;
        else
            klo->hitram |= 4;
    }
}

void OkHitKloGim(OBJWORK *objw, sceVu0FVECTOR pos, s32 type, s32 wspd) {
    GIMWORK *gmw;
    HERO_WORK *klw = GameGbl.klonoa->work;

    GetMichiVec(&objw->rtw, objw->muki);
    GetMichiRotXY(objw->muki, objw->rot);
    objw->rot[0] = 0.0f;
    gmw = (GIMWORK *)objw->gimmick;
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, objw->rot[2]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, pos);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.15f * 1.5f);
    objw->reg3 = wspd;
    if (klw->movebox == objw)
        klw->gimspd = wspd;
}

void OkSetKloRoute(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 rno = GetMichiNo(objw->rtw.rtp);

    if (rno != GetMichiNo(klo->rtw.rtp)) {
        MichiBunki1(&klo->rtw, klo->posi, objw->rtw.rtp);
        SetRouteNo(&klo->rtw, rno);
        klo->rtw.mcn = GetMichinori(&klo->rtw);
    }
}

OBJWORK *OkChkKloHit(OBJWORK *objw, HITTBL2 *zhit) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 hit = OkZakoKLHitCheck4(objw, zhit);

    if (hit) {
        OBJWORK *out = klo;
        return out;
    }
    return (OBJWORK *)hit;
}

void func_001F51D0(void) {
}

void func_001F51D8(void) {
}

void func_001F51E0(void) {
    D_3FC4C8 = OkGetKlomcn();
}
