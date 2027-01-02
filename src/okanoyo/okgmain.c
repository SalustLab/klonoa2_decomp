#include "okanoyo/okgbs.h"
#include "okanoyo/okio.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "harada/hr_main.h"
#include "harada/hr_vpa.h"
#include "nakano/dma.h"
#include "nakano/route.h"
#include <ee_vu0.h>
#include <ee_vu0_noreorder.h>

extern f32 RayCrsObj(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, u32 *hpo, sceVu0FMATRIX mat);
extern void nkObjPhInit(GIMWORK *gim);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern void OkScaleffXZ2A(OBJWORK *objw, f32 rad, f32 mult);
extern void OkScaleffXZ2AN(OBJWORK *objw, f32 rad, f32 mult);
extern f32 OkAngDef(f32 ang0, f32 ang1);

extern u32 *hmpptr;
extern u32 *hmpptr3;
extern u32 *hmpptr2;
extern u32 *hmpp0;
extern u32 *hmpp5;
extern u32 *hmpp6;
extern u32 *hmpp1;
extern u32 *hmp00;
extern u32 *hmp01;
extern u32 *hmp02;
extern u32 *hmp03;
extern u32 *hmp04;
extern u32 *hmp05;
extern u32 *vpoptr;
extern u32 *vpoptr1;
extern u32 *radr3;
extern u32 *rtp00;
extern u32 *rtp01;
extern u32 *rtp02;
extern u32 *rtp03;
extern u32 *rtp04;
extern VPOINFO okvpoinfo[32];
extern u32 *hmpp[16];
extern ROUTE *pOKRouteG[64];

void OkHpoInit(void) {
    char filename[256];

    hmpptr = FADR(ZAKODataBuffTop, 5);
    hr_hpmk_init(hmpptr);
    hmpptr3 = FADR(ZAKODataBuffTop, 6);
    hr_hpmk_init(hmpptr3);
    hmpptr2 = FADR(ZAKODataBuffTop, 7);
    hr_hpmk_init(hmpptr2);
    hmpp0 = FADR(ZAKODataBuffTop, 8);
    hr_hpmk_init(hmpp0);
    hmpp5 = FADR(ZAKODataBuffTop, 9);
    hr_hpmk_init(hmpp5);
    hmpp6 = FADR(ZAKODataBuffTop, 10);
    hr_hpmk_init(hmpp6);
    hmpp1 = FADR(ZAKODataBuffTop, 11);
    hr_hpmk_init(hmpp1);
    hmp00 = FADR(ZAKODataBuffTop, 12);
    hr_hpmk_init(hmp00);
    hmp01 = FADR(ZAKODataBuffTop, 13);
    hr_hpmk_init(hmp01);
    hmp02 = FADR(ZAKODataBuffTop, 14);
    hr_hpmk_init(hmp02);
    hmp03 = FADR(ZAKODataBuffTop, 15);
    hr_hpmk_init(hmp03);
    hmp04 = FADR(ZAKODataBuffTop, 16);
    hr_hpmk_init(hmp04);
    hmp05 = FADR(ZAKODataBuffTop, 17);
    hr_hpmk_init(hmp05);
}

void OkVpoStageInit(void) {
    s32 flg;

    nkLoadGms(FADR(ZAKODataBuffTop, 1));
    sceGsSyncPath(0, 0);
    nkLoadGms(FADR(ZAKODataBuffTop, 2));
    sceGsSyncPath(0, 0);
    vpoptr = FADR(ZAKODataBuffTop, 3);
    vpoptr1 = FADR(ZAKODataBuffTop, 4);
    OkDPGVpo = getBuff(1, sizeof(VPOINFO), NULL, &flg);
    OkDPBVpo = getBuff(1, sizeof(VPOINFO), NULL, &flg);
    DecodeVpo2(vpoptr, OkDPGVpo);
    DecodeVpo2(vpoptr1, OkDPBVpo);
}

void OkVpoAreaInit(void) {
}

void func_001CCEF8(void) {
    s32 flg;

    nkLoadGms(FADR(ZAKODataBuffTop, 1));
    sceGsSyncPath(0, 0);
    nkLoadGms(FADR(ZAKODataBuffTop, 2));
    sceGsSyncPath(0, 0);
    vpoptr = FADR(ZAKODataBuffTop, 3);
    vpoptr1 = FADR(ZAKODataBuffTop, 4);
    OkDPGVpo = getBuff(1, sizeof(VPOINFO), NULL, &flg);
    OkDPBVpo = getBuff(1, sizeof(VPOINFO), NULL, &flg);
    DecodeVpo2(vpoptr, OkDPGVpo);
    DecodeVpo2(vpoptr1, OkDPBVpo);
}

void OkGrtInit(void) {
    radr3 = FADR(ZAKODataBuffTop, 18);
    rtp00 = FADR(ZAKODataBuffTop, 19);
    rtp01 = FADR(ZAKODataBuffTop, 20);
    rtp02 = FADR(ZAKODataBuffTop, 21);
    rtp03 = FADR(ZAKODataBuffTop, 22);
    rtp04 = FADR(ZAKODataBuffTop, 23);
}

s32 OkInitMichiG(u32 *top) {
    s32 i;
    s32 rdatcnt;
    u32 *p = top;

    rdatcnt = *p++;
    for (i = 0; i < 64; i++)
        pOKRouteG[i] = NULL;
    for (i = 0; i < rdatcnt; i++)
        pOKRouteG[i] = (ROUTE *)((u8 *)top + *p++);
    pOKRouteG[i] = NULL;
    return rdatcnt;
}

void OkCopyVpoinfo(VPOINFO *buf, VPOINFO *org) {
    s32 *b = (s32 *)buf;
    s32 *o = (s32 *)org;
    s32 i;

    for (i = 0; i < sizeof(VPOINFO) / sizeof(s32); i++, b++, o++)
        *b = *o;
}

void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale) {
    GIMWORK *gmw;

    if (!objw->gimmick) {
        objw->gimmick = (u32 *)GetGimWork();
        gmw = (GIMWORK *)objw->gimmick;
        switch (id) {
            case 0:
            default:
                gmw->hpo = hmpp0;
                OkCopyVpoinfo(&gmw->vpo, &okvpoinfo[id]);
                break;
            case 1:
                gmw->hpo = hmpp6;
                break;
        }
        gmw->scale[0] = scale[0];
        gmw->scale[1] = scale[1];
        gmw->scale[2] = scale[2];
        gmw->scale[3] = 1.0f;
        nkObjPhInit((GIMWORK *)objw->gimmick);
    }
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
}

u32 *unk_FUN_001cd180(s32 id) {
    switch (id) {
        case 512:
        case 513:
        case 514:
        case 515:
        case 517:
        case 518:
        case 519:
        case 520:
        case 521:
        case 522:
        case 523:
        case 524:
        case 525:
        case 526:
        case 527:
        case 548:
        case 2188:
        case 2190:
        case 2191:
        case 2224:
        case 2225:
        case 2226:
        case 2227:
            return hmpp5;
        case 544:
        case 545:
        case 546:
        case 547:
            return hmpp0;
    }
}

void OkGimPolyScale(OBJWORK *objw, sceVu0FVECTOR scale, s32 tekipic) {
    switch (tekipic) {
        case 2160:
        case 2180:
        case 2183:
        case 2187:
        case 2199:
            scale[0] = 1.0f;
            scale[1] = 1.0f;
            scale[2] = 1.0f;
            scale[3] = 1.0f;
            break;
        case 2171:
        case 2172:
        case 2173:
        case 2174:
        case 2175:
            scale[0] = 0.5f;
            scale[1] = 0.5f;
            scale[2] = 0.5f;
            scale[3] = 1.0f;
            break;
        case 562:
            scale[0] = 0.4f;
            scale[1] = 0.15f;
            scale[2] = 0.4f;
            scale[3] = 1.0f;
            break;
        case 563:
            scale[0] = 0.8f;
            scale[1] = 0.15f;
            scale[2] = 0.8f;
            scale[3] = 1.0f;
            break;
        case 2144:
        case 2145:
        case 2146:
        case 2147:
        case 2150:
        case 2208:
            scale[0] = 1.0f;
            scale[1] = 0.2f;
            scale[2] = 1.0f;
            scale[3] = 1.0f;
            break;
        case 2151:
        case 2152:
        case 2153:
        case 2168:
        case 2181:
        case 2182:
        case 2202:
        case 2203:
        case 2204:
            scale[0] = 0.5f;
            scale[1] = 0.2f;
            scale[2] = 0.5f;
            scale[3] = 1.0f;
            break;
        case 2211:
            scale[0] = 1.0f;
            scale[1] = 0.15f;
            scale[2] = 1.0f;
            scale[3] = 1.0f;
            break;
        case 2154:
        case 2194:
            scale[0] = 2.0f;
            scale[1] = 0.5f;
            scale[2] = 2.0f;
            scale[3] = 1.0f;
            break;
        case 2161:
        case 2198:
            scale[0] = 1.2f;
            scale[1] = 0.5f;
            scale[2] = 1.2f;
            scale[3] = 1.0f;
            break;
        case 512:
        case 513:
        case 514:
        case 515:
        case 518:
        case 522:
        case 524:
        case 525:
        case 526:
        case 527:
        case 2224:
        case 2225:
        case 2226:
        case 2227:
            scale[0] = 0.2f;
            scale[1] = 1.0f;
            scale[2] = 1.0f;
            scale[3] = 1.0f;
            break;
        case 523:
            scale[0] = 0.05f;
            scale[1] = 1.0f;
            scale[2] = 0.5f;
            scale[3] = 1.0f;
            break;
        case 519:
            scale[0] = 0.05f;
            scale[1] = 0.4f;
            scale[2] = 0.5f;
            scale[3] = 1.0f;
            break;
        case 517:
        case 520:
        case 521:
        case 2188:
        case 2190:
            scale[0] = 0.2f;
            scale[1] = 2.0f;
            scale[2] = 1.5f;
            scale[3] = 1.0f;
            break;
        case 548:
            scale[0] = 0.3f;
            scale[1] = 4.0f;
            scale[2] = 4.0f;
            scale[3] = 1.0f;
            break;
        case 2191:
            scale[0] = 0.2f;
            scale[1] = 5.0f;
            scale[2] = 1.5f;
            scale[3] = 1.0f;
            break;
        case 545:
        case 546:
        case 547:
            scale[0] = 2.5f;
            scale[1] = 0.2f;
            scale[2] = 2.5f;
            scale[3] = 1.0f;
            break;
        case 544:
            scale[0] = 1.75f;
            scale[1] = 0.2f;
            scale[2] = 1.75f;
            scale[3] = 1.0f;
            break;
    }
}

void OkGimInitX(OBJWORK *objw, s32 tekipic) {
    GIMWORK *gmw;

    if (!objw->gimmick) {
        objw->gimmick = (u32 *)GetGimWork();
        gmw = (GIMWORK *)objw->gimmick;
        switch (tekipic) {
            case 2160:
            case 2180:
            case 2183:
            case 2187:
            case 2199:
                gmw->hpo = hmpp6;
                break;
            case 544:
            case 545:
            case 546:
            case 547:
            case 562:
            case 563:
            case 2144:
            case 2145:
            case 2146:
            case 2147:
            case 2150:
            case 2151:
            case 2152:
            case 2153:
            case 2154:
            case 2161:
            case 2168:
            case 2181:
            case 2182:
            case 2194:
            case 2198:
            case 2202:
            case 2203:
            case 2204:
            case 2208:
            case 2211:
                gmw->hpo = hmpp0;
                break;
            case 512:
            case 513:
            case 514:
            case 515:
            case 518:
            case 519:
            case 522:
            case 523:
            case 524:
            case 525:
            case 526:
            case 527:
            case 2171:
            case 2172:
            case 2173:
            case 2174:
            case 2175:
            case 2191:
            case 2224:
            case 2225:
            case 2226:
            case 2227:
                gmw->hpo = hmpp5;
                break;
            case 517:
            case 520:
            case 521:
            case 548:
            case 2188:
            case 2190:
                gmw->hpo = hmpptr2;
                break;
            case 90:
                break;
        }
        OkGimPolyScale(objw, gmw->scale, tekipic);
        nkObjPhInit((GIMWORK *)objw->gimmick);
    }
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
}

f32 OkObjPolyHit(OBJWORK *objw, sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox) {
    f32 min = 65535.0f;
    OBJWORK *obj = SysGbl.objwork;
    OBJWORK *hit = NULL;
    GIMWORK *gmw;
    s32 i;
    f32 dist;
    f32 radius;
    sceVu0FVECTOR v;

    for (i = 0; i < SysGbl.n_objw; i++, obj++) {
        if (!obj->gimmick)
            continue;
        gmw = (GIMWORK *)obj->gimmick;
        if (gmw->ph_dist != 0.0f) {
            sceVu0SubVector(v, obj->posi, objw->posi);
            ee_square_noreorder(v, v);
            radius = ee_sqrt(v[0] + v[1] + v[2]);
            if (radius > gmw->ph_dist + 48.0f)
                continue;
        }
        dist = RayCrsObj(vec0, vec1, gmw->hpo, gmw->hpo_mat);
        if (dist < min) {
            min = dist;
            hit = obj;
        }
    }
    *movebox = hit;
    return min;
}

f32 OkObjPolyHitB(OBJWORK *objw, sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox) {
    f32 maxdist = 65535.0f;
    f32 min;
    OBJWORK *obj;
    OBJWORK *hit = NULL;
    GIMWORK *gmw;
    s32 i;
    f32 dist;
    f32 radius;
    sceVu0FVECTOR v;

    min = maxdist;
    obj = SysGbl.objwork;
    for (i = 0; i < SysGbl.n_objw; i++, obj++) {
        if (!obj->gimmick)
            continue;
        gmw = (GIMWORK *)obj->gimmick;
        if (gmw->ph_dist != 0.0f) {
            if (objw->posi[1] + 20.0f < obj->posi[1])
                continue;
            sceVu0SubVector(v, obj->posi, objw->posi);
            ee_square_noreorder(v, v);
            radius = ee_sqrt(v[0] + v[1] + v[2]);
            if (radius > gmw->ph_dist + 48.0f)
                continue;
        }
        dist = RayCrsObj(vec0, vec1, gmw->hpo, gmw->hpo_mat);
        if (dist < min) {
            min = dist;
            hit = obj;
        }
    }
    *movebox = hit;
    return min;
}

f32 OkObjPolyHit2(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, OBJWORK **movebox) {
    f32 min = 65535.0f;
    OBJWORK *obj = SysGbl.objwork;
    OBJWORK *hit = NULL;
    GIMWORK *gmw;
    s32 i;
    f32 dist;
    f32 radius;
    sceVu0FVECTOR v;

    for (i = 0; i < SysGbl.n_objw; i++, obj++) {
        if (!obj->gimmick)
            continue;
        gmw = (GIMWORK *)obj->gimmick;
        if (gmw->ph_dist != 0.0f) {
            sceVu0SubVector(v, obj->posi, vec0);
            ee_square_noreorder(v, v);
            radius = ee_sqrt(v[0] + v[1] + v[2]);
            if (radius > gmw->ph_dist + 48.0f)
                continue;
        }
        dist = RayCrsObj(vec0, vec1, gmw->hpo, gmw->hpo_mat);
        if (dist < min) {
            min = dist;
            hit = obj;
        }
    }
    *movebox = hit;
    return min;
}

void OkPolHitInit(OBJWORK *objw, s32 id) {
    GIMWORK *gmw;

    // Retail uses the incoming s2 at 0x001CDD4C without assigning gmw.
    OkGimInitX(objw, id);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
}

void OkGimInit(OBJWORK *objw, s32 type) {
    GIMWORK *gmw;
    sceVu0FVECTOR muki;

    if (!objw->gimmick) {
        objw->gimmick = (u32 *)GetGimWork();
        gmw = (GIMWORK *)objw->gimmick;
        gmw->hpo = hmpp[type];
        nkObjPhInit((GIMWORK *)objw->gimmick);
    } else {
        gmw = (GIMWORK *)objw->gimmick;
    }
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;

    GetMichiVec(&objw->rtw, muki);
    GetMichiRotXY(muki, objw->rot);
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, 0.0f);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.15f * 1.5f);
}

void gimInit(OBJWORK *objw, void *ptr) {
    GIMWORK *gmw;
    f32 scale;
    sceVu0FVECTOR muki;

    objw->gimmick = (u32 *)GetGimWork();
    gmw = (GIMWORK *)objw->gimmick;
    gmw->hpo = hmpptr2;
    nkObjPhInit((GIMWORK *)objw->gimmick);
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;

    GetMichiVec(&objw->rtw, muki);
    GetMichiRotXY(muki, objw->rot);
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, 0.0f);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    scale = 1.0f;
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], scale);
    if (GameGbl.vision == 0x400)
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], scale * 1.2f);
    else
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], scale);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], scale);
}

void gimInit2(OBJWORK *objw, void *ptr) {
    GIMWORK *gmw;
    f32 scale;
    sceVu0FVECTOR muki;
    f32 rot;
    ZAKO_WORK *zakow = objw->work;
    sceVu0FVECTOR pos;

    if (!objw->gimmick)
        objw->gimmick = (u32 *)GetGimWork();
    gmw = (GIMWORK *)objw->gimmick;
    gmw->hpo = hmpptr3;
    nkObjPhInit((GIMWORK *)objw->gimmick);
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, 0.0f);
    rot = objw->rot[1] - M_PI_2f;
    NORMRAD(rot);
    pos[0] = objw->posi[0];
    pos[1] = objw->posi[1];
    pos[2] = objw->posi[2];
    pos[3] = objw->posi[3];
    pos[1] -= 40.0f;
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, rot);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, pos);
    scale = 0.6f;
    objw->freg6 = scale;
    scale = 1.2f;
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], scale);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], scale);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], scale);
    objw->freg2 = 0.0f;
    objw->ang[1] = OkBallonDefScale(zakow->tekipic);
    objw->ang[2] = objw->ang[0] = objw->ang[1] * scale;
    objw->ang[2] = objw->ang[0] = objw->ang[1] = OkBallonDefScale(zakow->tekipic) * scale;
}

void gimLoop1(OBJWORK *objw) {
    OBJWORK *klo = OkGetGimRideKlo(objw);
    f32 rad;

    if (klo && objw->freg2 == 0.0f)
        objw->freg2 = 1.0f;
    if (objw->freg2 != 0.0f) {
        if (klo) {
            rad = objw->freg2 * M_TWOPIf;
            OkScaleffXZ2AN(objw, rad / 30.0f, -0.01f);
        } else {
            // Retail passes f20 at 0x001CE20C without setting rad on this path.
            OkScaleffXZ2A(objw, rad, -0.01f);
        }
    }
    if (objw->freg2 >= 30.0f)
        objw->freg2 = 0.0f;
    if (objw->freg2 != 0.0f)
        objw->freg2++;
}

void gimLoop2(OBJWORK *objw) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR pos;

    if (objw->rtw.rtp) {
        GetMichiRotXY(objw->muki, rot);
        rot[1] += M_PI_2f;
    } else {
        rot[1] = objw->rot[1] + M_PI_2f;
    }
    NORMRAD(rot[1]);
    pos[0] = objw->posi[0];
    pos[1] = objw->posi[1];
    pos[2] = objw->posi[2];
    pos[3] = objw->posi[3];
    pos[1] -= 40.0f;

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, pos);
    scale[0] = objw->ang[0] * objw->freg6;
    scale[1] = objw->ang[1] * objw->freg6;
    scale[2] = objw->ang[2] * objw->freg6;
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], scale[0]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], scale[1]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], scale[2]);
}

void gimLoop3(OBJWORK *objw) {
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.0f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.0f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.0f);
}

void OkgimInit(OBJWORK *objw, s32 type) {
    GIMWORK *gmw;
    sceVu0FVECTOR muki;

    if (!objw->gimmick) {
        objw->gimmick = (u32 *)GetGimWork();
        gmw = (GIMWORK *)objw->gimmick;
        gmw->hpo = hmpptr;
        nkObjPhInit((GIMWORK *)objw->gimmick);
    } else {
        gmw = (GIMWORK *)objw->gimmick;
    }
    objw->prty = 0x81;
    objw->reg3 = 0;
    objw->freg3 = 0.0f;

    GetMichiVec(&objw->rtw, muki);
    GetMichiRotXY(muki, objw->rot);
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, 0.0f);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.15f * 1.5f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.15f * 1.5f);
}

void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 type, s32 wspd) {
    GIMWORK *gmw;
    HERO_WORK *klw = GameGbl.klonoa->work;
    sceVu0FVECTOR rot;

    GetMichiVec(&objw->rtw, objw->muki);
    GetMichiRotXY(objw->muki, rot);
    objw->rot[1] = OkAngDef(objw->rot[1], rot[1]) / 16.0f;
    gmw = (GIMWORK *)objw->gimmick;
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, 0.0f);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, pos);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], 0.15f * 1.5f * 1.1f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], 0.15f * 1.5f * 1.1f);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], 0.15f * 1.5f * 1.1f);

    objw->reg3 = wspd;
    objw->freg3 = objw->spd[1];
    if (klw->movebox == objw)
        klw->gimspd = wspd;
}
