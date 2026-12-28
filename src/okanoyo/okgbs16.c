#include "okanoyo/okgbs.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "harada/hr_mapdr.h"
#include "nakano/k_math.h"
#include "nakano/route.h"

typedef struct { // 0x30
    ZAKO_BORN zgene;
    f32 time;
    f32 rofs;
    f32 tofs;
    s16 id;
    s16 swid;
    f32 spd;
    s32 pad0;
    s64 pad1;
} GIMM_BASE16;

// Retail indexes the platform table at tekidata + 0x90 in 0x30-byte steps.
typedef struct {
    u8 unk00[0x90];
    GIMM_BASE16 *gimm_base16;
    u8 unk94[0x4C];
} TEKI_DATA;

typedef struct {
    u8 unk00[0xA];
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    u8 unk10[0x38];
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    s32 id;
    u8 unk84[0x1C];
    sceVu0FVECTOR tmp;
} BASE16_WORK;

extern TEKI_DATA tekidata;
extern u32 *hmp04;
extern f32 RayCrsObj(sceVu0FVECTOR vec0, sceVu0FVECTOR vec1, u32 *hpo, sceVu0FMATRIX mat);
extern void sceVu0Normalize(sceVu0FVECTOR dst, sceVu0FVECTOR src);
extern void sceVu0SubVector(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkGimmInit(OBJWORK *objw, s32 id, sceVu0FVECTOR scale);
extern void OkGimDel(OBJWORK *objw);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawHrVpo3(OBJWORK *objw);
extern s32 OkGetVmodelIdx(s32 p_id);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE16_WORK *zakow);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));

// OkSplGimInit
GIMWORK *func_001C7538(sceVu0FVECTOR scale, u32 *hmptr) {
    GIMWORK *gmw = GetGimWork();

    gmw->hpo = hmptr;
    SETVECTOR(gmw->scale, scale[0], scale[1], scale[2], 1.0f);
    return gmw;
}

// OkFukuramiPolyHit
f32 func_001C7590(GIMWORK *gim, sceVu0FVECTOR gpos, OBJWORK *bln) {
    f32 dy = 65535.0f;
    sceVu0FVECTOR hitpos;
    sceVu0FVECTOR vec0;
    sceVu0FVECTOR vec1;
    f32 dist;

    SETVECTOR(vec0, bln->posi[0], bln->posi[1], bln->posi[2], 1.0f);
    SETVECTOR(vec1, bln->posi[0] + bln->spd[0] * 2.0f,
              bln->posi[1] + bln->spd[1] * 2.0f, bln->posi[2] + bln->spd[2] * 2.0f, 1.0f);
    dist = RayCrsObj(vec0, vec1, gim->hpo, gim->hpo_mat);
    if (dy > dist) {
        dy = dist;
    }
    return dy;
}

// OkKzdmPolyHit
void func_001C7638(GIMWORK *gim) {
    f32 dy = 65535.0f;
    sceVu0FVECTOR hitpos;
    sceVu0FVECTOR vec0;
    sceVu0FVECTOR vec1;
    f32 dist;
    OBJWORK *kazd = GameGbl.kazd;

    if (kazd->hitram == 0) {
        SETVECTOR(vec0, kazd->posi[0], kazd->posi[1], kazd->posi[2], 1.0f);
        SETVECTOR(vec1, kazd->muki[0], kazd->muki[1], kazd->muki[2], 1.0f);
        sceVu0Normalize(vec1, vec1);
        vec1[0] *= 16.0f;
        vec1[1] *= 16.0f;
        vec1[2] *= 16.0f;
        sceVu0AddVector(vec1, vec0, vec1);
        dist = RayCrsObj(vec0, vec1, gim->hpo, gim->hpo_mat);
        if (dy > dist) {
            kazd->hitram = 2;
        }
    }
}

static void func_001C7740(OBJWORK *objw, BASE16_WORK *zakow) {
}

// OkBASE16MoveSub
static void func_001C7748(OBJWORK *objw, BASE16_WORK *zakow) {
    f32 rad = M_PIf * (objw->freg0 - objw->freg4) / objw->freg4;
    f32 rad2 = M_PIf * (objw->freg1 - objw->freg4) / objw->freg4;
    f32 dir = objw->freg5;
    f32 work;

    if (objw->freg5 == 0.0f) {
        dir = -1.0f;
    }
    NORMRAD(rad);
    NORMRAD(rad2);
    work = sinf(rad2 * dir);
    objw->reg1 = objw->reg5;
    objw->reg5 = objw->freg7 * 4096.0f * work;
    objw->reg1 = objw->reg5 - objw->reg1;
    SetMichinori(&objw->rtw, objw->reg7);
    MichiMove(&objw->rtw, objw->reg5);
    MichiPosiXZ(&objw->rtw, objw->posi);
    work = cosf(rad2 * dir);
    objw->posi[1] = objw->muki[1] - objw->freg7 * work;
    if (objw->freg5 != 0.0f) {
        if (++objw->freg0 >= objw->freg4 * 2.0f) {
            objw->freg0 = 0.0f;
        }
        if (++objw->freg1 >= objw->freg4 * 2.0f) {
            objw->freg1 = 0.0f;
        }
    }
    objw->ang[3] = rad * dir;
    NORMRAD(objw->ang[3]);
    objw->reg3 = objw->reg1;
    objw->freg3 = objw->posi[1] - objw->spd[1];
}

// G_Base16
void func_001C7998(OBJWORK *objw) {
    static void (*MoveSub[])(OBJWORK *, BASE16_WORK *) = {
        NULL, func_001C7740, func_001C7748
    };
    GIMM_BASE16 *gimv = &tekidata.gimm_base16[objw->option];
    BASE16_WORK *zakow = objw->work;
    GIMWORK *gmw;
    GIMWORK *gmw2;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR ang;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    f32 ry;
    f32 rz;
    OBJWORK *klo;
    OBJWORK *bln;
    s32 next;

    if (objw->bun0 == 0) {
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        COPYVECTOR(objw->muki, objw->posi);
        COPYVECTOR(objw->rot, objw->posi);
        zakow->flag2 = -1;
        objw->prty = 129;
        SETVECTOR(scale, 1.0f, 1.0f, 1.0f, 1.0f);
        OkGimmInit(objw, 0, scale);
        SETVECTOR(scale, 1.0f, 1.0f, 1.0f, 1.0f);
        objw->reg2 = (s32)func_001C7538(scale, hmp04);

        GetMichiVec(&objw->rtw, spd);
        objw->ang[1] = _atan2(spd[0], spd[2]);
        NORMRAD(objw->ang[1]);
        objw->ang[3] = 0.0f;
        objw->muki[0] -= cosf(-objw->ang[1]) * 50.0f;
        objw->muki[2] -= sinf(-objw->ang[1]) * 50.0f;
        OkVModelSet(objw, zakow->tekipic, OkDrawHrVpo3, NULL);
        switch (GameGbl.vision) {
            case 0x902:
                objw->bun1 = OkGetVmodelIdx(2155);
                break;
            case 0x904:
                objw->bun1 = OkGetVmodelIdx(2162);
                break;
            case 0x905:
                objw->bun1 = OkGetVmodelIdx(2169);
                break;
            case 0x906:
                objw->bun1 = OkGetVmodelIdx(2164);
                break;
            case 0x907:
                objw->bun1 = OkGetVmodelIdx(2166);
                break;
            case 0xF00:
                objw->bun1 = OkGetVmodelIdx(2177);
                break;
            case 0xF02:
                objw->bun1 = OkGetVmodelIdx(2195);
                break;
            case 0xF04:
                objw->bun1 = OkGetVmodelIdx(2200);
                break;
        }
        gmw2 = (GIMWORK *)objw->reg2;
        switch (zakow->tekipic) {
            case 2156:
            case 2163:
            case 2191:
            case 2192:
            case 2193:
            case 2196:
                objw->freg7 = 200.0f;
                objw->reg4 = 200;
                break;
            default:
                objw->freg7 = 150.0f;
                objw->reg4 = 150;
                gmw2->scale[0] = 2.0f / 3.0f;
                gmw2->scale[1] = 2.0f / 3.0f;
                break;
        }
        gmw2->scale[2] = 1.0f;
        objw->freg2 = 0.0f;
        zakow->id = gimv->id;
        objw->freg0 = gimv->rofs;
        objw->freg1 = gimv->tofs;
        objw->freg4 = gimv->time;
        objw->freg5 = gimv->spd;
        objw->bun0 = 2;
        gmw = (GIMWORK *)objw->gimmick;
        gmw->scale[0] = 1.0f;
        gmw->scale[1] = 0.1f;
        gmw->scale[2] = 0.8f;
    }
    gmw = (GIMWORK *)objw->gimmick;
    gmw2 = (GIMWORK *)objw->reg2;
    sceVu0CopyVector(zakow->tmp, objw->posi);
    objw->freg3 = 0.0f;
    objw->reg3 = 0;
    objw->spd[1] = objw->posi[1];
    MoveSub[objw->bun0](objw, zakow);

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixX(gmw->hpo_mat, gmw->hpo_mat, objw->ang[0]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->ang[1]);
    objw->posi[3] = 1.0f;
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
    sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);

    sceVu0UnitMatrix(gmw2->hpo_mat);
    ry = objw->ang[1] + M_PI_2f;
    NORMRAD(ry);
    rz = -objw->ang[3];
    NORMRAD(rz);
    sceVu0RotMatrixZ(gmw2->hpo_mat, gmw2->hpo_mat, rz);
    sceVu0RotMatrixY(gmw2->hpo_mat, gmw2->hpo_mat, ry);
    sceVu0TransMatrix(gmw2->hpo_mat, gmw2->hpo_mat, objw->muki);
    sceVu0ScaleVectorXYZ(gmw2->hpo_mat[0], gmw2->hpo_mat[0], gmw2->scale[0]);
    sceVu0ScaleVectorXYZ(gmw2->hpo_mat[1], gmw2->hpo_mat[1], gmw2->scale[1]);
    sceVu0ScaleVectorXYZ(gmw2->hpo_mat[2], gmw2->hpo_mat[2], gmw2->scale[2]);

    if ((klo = OkGetGimRideKlo(objw)) != NULL) {
        ((HERO_WORK *)klo->work)->gimspd = objw->reg3;
    }
    next = 0;
    while ((bln = OkGetOBJWORKD(2, 0, next, &next)) != NULL) {
        if (bln->bun0 == 5 && func_001C7590((GIMWORK *)objw->reg2, objw->muki, bln) < 20.0f) {
            bln->hitram |= 1;
        }
    }
    func_001C7638((GIMWORK *)objw->reg2);
    sceVu0SubVector(zakow->tmp, zakow->tmp, objw->posi);
    sceVu0ScaleVectorXYZ(zakow->tmp, zakow->tmp, -1.0f);
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    if (zakow->flag2 != -1) {
        objw->posi[1] = objw->muki[1];
    }
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        if (objw->reg2 != 0) {
            freemem((void *)objw->reg2);
            objw->reg2 = 0;
        }
        OkKillObj(objw, OkGimDel);
    }
}
