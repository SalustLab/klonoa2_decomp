#include "ht_bcommon.h"
#include "harada/hr_mapdr.h"
#include "nakano/light.h"
#include "nakano/raycrs.h"
#include "take/motsys.h"
#include "take/object.h"
#include <math.h>

typedef struct {
    SFXOBJ *sfx_bit;
    u8 pad04[4];
    OBJWORK *boss;
    OBJWORK *o_bit;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR tar;
    u8 pad30[0x10];
    sceVu0FVECTOR acc;
    sceVu0FVECTOR back_vib_pos;
    sceVu0FVECTOR back_vib_vec;
    sceVu0FVECTOR ref_vec;
    sceVu0FVECTOR ref_pos;
    f32 fall_g;
    u8 pad94[4];
    f32 eye_clut;
    f32 eye_clut_st;
    f32 atk_rot_y;
    f32 back_vib;
    f32 ref_brake;
    u8 padAC[4];
    s32 f_atk4_muki;
    s32 atk_wait;
    s32 f_be_get;
    s32 f_se_bound;
    s32 f_reflect;
    u8 padC4[0xC];
    sceVu0FVECTOR bez[4];
    sceVu0FVECTOR bpos[20];
    void *abe_eff[3];
    u8 pad25C[4];
    htSndData se_biri2;
} htBit7Data;

typedef struct {
    SFXOBJ *sfx_king;
    OBJWORK *p_bit1;
    OBJWORK *p_bit2;
    u8 pad0C[0x44];
    sceVu0FVECTOR pos_obi1;
    sceVu0FVECTOR pos_obi2;
    u8 pad70[0x160];
    s32 alp_obi;
    u8 pad1D4[0x18];
    s32 time_beam_attack_def;
} htBoss07Data;

#define BIT(objw) ((htBit7Data *)(objw)->work)
#define BOSS07(objw) ((htBoss07Data *)(objw)->work)

extern void *abSetLightningB(sceVu0FVECTOR *posi_tbl, s32 len, f32 width, f32 power);
extern void abDeleteLightningB(void *eff);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetEnemyBreak(OBJWORK *teki);
extern void htDrawBezierAbeEffect(sceVu0FVECTOR *bez, s32 div, s32 f_abe, sceVu0FVECTOR *pos);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern OBJWORK *htHitCheckBalloonCmnD(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckKlonoaMeHajiki(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckKlonoaMePipe(sceVu0FVECTOR pos, f32 range, sceVu0FVECTOR rpos);
extern s32 htHitCheckKlonoaBossCmn3(sceVu0FVECTOR pos, sceVu0FVECTOR target, f32 range);
extern OBJWORK *htSetZBalloon(OBJWORK *zako, s32 model, s32 opt, s32 opt2);
extern void htBoss07SetAttack(OBJWORK *objw, s32 n);

static void htB7BitSub(OBJWORK *objw);
static f32 htRotKlonoa2Bit(OBJWORK *objw);
static void htCalcAttackRot(OBJWORK *objw);
static void (*ObjB7BitTbl[])(OBJWORK *);
static void (*ObjB7BitSubTbl[])(OBJWORK *);
static void (*ObjB7BitPaTbl[])(OBJWORK *);
static void (*ObjB7Bit2Tbl[])(OBJWORK *);

OBJWORK *htB7BitSet(OBJWORK *boss, sceVu0FVECTOR pos, s32 flg, OBJWORK *o_bit) {
    OBJWORK *objw;

    if (flg == 0) {
        if ((objw = BOSS07(boss)->p_bit1) != NULL)
            return objw;
    } else {
        if ((objw = BOSS07(boss)->p_bit2) != NULL)
            return objw;
    }

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return NULL;

    BIT(objw)->sfx_bit = GetSfxObjectData(920);
    SetObjClipFlag(BIT(objw)->sfx_bit, 0);
    SetActIp(BIT(objw)->sfx_bit, 1);
    objw->stat0 = 7;
    objw->stat1 = 17;
    objw->bun0 = 1;
    BIT(objw)->boss = boss;
    if (o_bit != NULL) {
        BIT(objw)->o_bit = o_bit;
        BIT(o_bit)->o_bit = objw;
    }
    objw->reg7 = flg;
    BIT(objw)->fall_g = 0.5f;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    BIT(objw)->f_be_get = 0;
    BIT(objw)->abe_eff[0] = abSetLightningB(BIT(objw)->bpos, 11, 40.0f, 0.1f);
    BIT(objw)->abe_eff[1] = abSetLightningB(BIT(objw)->bpos, 11, 2.0f, 0.5f);
    BIT(objw)->abe_eff[2] = abSetLightningB(BIT(objw)->bpos, 11, 2.0f, 0.5f);
    return objw;
}

static void func_0012FC60(OBJWORK *objw) {
    htDrawModel2(objw, BIT(objw)->sfx_bit, objw->posi, objw->rot, 1.0f, 1);
}

static void func_0012FC88(OBJWORK *objw) {
    OBJWORK *boss = BIT(objw)->boss;

    if (objw->reg7)
        htBezPointSet3(BIT(objw)->bez, BOSS07(boss)->pos_obi1, objw->posi, 100.0f, -200.0f);
    else
        htBezPointSet3(BIT(objw)->bez, BOSS07(boss)->pos_obi2, objw->posi, 100.0f, -200.0f);
    htDrawBezierAbeEffect(BIT(objw)->bez, 10, 1, BIT(objw)->bpos);
}

static void htB7BitInit(OBJWORK *objw) {
    objw->draw = func_0012FC60;
    objw->dreff = func_0012FC88;
    objw->bun0++;
    objw->bun1 = 1;
    htSoundSEKeyOn(0xC80C803A0E40EL, objw->posi, 0, &BIT(objw)->se_biri2);
}

static void htB7BitWait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htCalcRotTarget(objw->posi, klonoa->posi, objw->rot);
    htB7BitSub(objw);
}

static void htB7BitStandByInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 3;
}

static void htB7BitAttackInit(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
    objw->bun0++;
    objw->bun1 = 5;
}

static void htB7BitAttack(OBJWORK *objw) {
    htB7BitSub(objw);
}

static void htB7BitAttack2Init(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
    objw->bun0++;
    objw->bun1 = 12;
}

static void htB7BitAttack2(OBJWORK *objw) {
    htB7BitSub(objw);
}

static void htB7BitAttack3Init(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
    objw->bun0++;
    objw->bun1 = 20;
}

static void htB7BitAttack3(OBJWORK *objw) {
    htB7BitSub(objw);
}

static void htB7BitAttack4Init(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
    objw->bun0++;
    objw->bun1 = 28;
}

static void htB7BitAttack4(OBJWORK *objw) {
    htB7BitSub(objw);
}

static void htB7BitAttack5Init(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
    objw->bun0++;
    objw->bun1 = 36;
}

static void htB7BitAttack5(OBJWORK *objw) {
    htB7BitSub(objw);
}

static void htB7BitDelInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htB7BitDel(OBJWORK *objw) {
    OBJWORK *boss = BIT(objw)->boss;

    if (objw->reg7 == 0)
        BOSS07(boss)->p_bit1 = NULL;
    else
        BOSS07(boss)->p_bit2 = NULL;
    htSoundSEKeyOFF(&BIT(objw)->se_biri2);
    abDeleteLightningB(BIT(objw)->abe_eff[0]);
    abDeleteLightningB(BIT(objw)->abe_eff[1]);
    abDeleteLightningB(BIT(objw)->abe_eff[2]);
    EraseSfxObject(BIT(objw)->sfx_bit);
    htDeleteObjwork(objw);
}

static void htB7BitSubAttackBackWaitInit(OBJWORK *objw) {
    sceVu0FVECTOR v;

    BIT(objw)->back_vib = 0.0f;
    sceVu0CopyVector(BIT(objw)->back_vib_pos, objw->posi);
    v[0] = objw->posi[0];
    v[1] = 0.0f;
    v[2] = objw->posi[2];
    sceVu0Normalize(v, v);
    sceVu0CopyVector(BIT(objw)->back_vib_vec, v);
    objw->reg1 = objw->reg0 / 2;
    objw->reg0 = objw->reg1;
    objw->bun0++;
}

static void htB7BitSubAttackBackWait(OBJWORK *objw) {
    if (objw->reg1-- == 0)
        objw->bun0++;
}

static void htB7BitSubAttackBackWait2(OBJWORK *objw) {
    sceVu0FVECTOR v;
    f32 len;

    sceVu0CopyVector(v, BIT(objw)->back_vib_vec);
    BIT(objw)->back_vib = htRotateRot(BIT(objw)->back_vib, 0.5235987f);
    len = 5.0f * sinf(BIT(objw)->back_vib);
    v[0] *= len;
    v[1] *= len;
    v[2] *= len;
    sceVu0AddVector(objw->posi, BIT(objw)->back_vib_pos, v);
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htB7BitSubAttackBackInit(OBJWORK *objw) {
    // The demo names tar at sp+0. Retail still reserves the vector below s0.
    sceVu0FVECTOR tar;
    f32 inter = 60.0f;

    sceVu0CopyVector(BIT(objw)->tar, objw->posi);
    objw->reg0 = 0;
    objw->reg1 = (s32)inter;
    objw->freg0 = inter;
    objw->bun0++;
    htSoundSEKeyOn(0xC80C804A0E401L, objw->posi, 0, NULL);
}

static void htB7BitSubAttackBack(OBJWORK *objw) {
    f32 t = (f32)objw->reg0 / objw->freg0;
    f32 y = 200.0f * sinf(3.141592f * t);

    objw->posi[0] = BIT(objw)->tar[0] + (BIT(objw)->tmp[0] - BIT(objw)->tar[0]) * t;
    objw->posi[1] = BIT(objw)->tar[1] + (BIT(objw)->tmp[1] - BIT(objw)->tar[1]) * t - y;
    objw->posi[2] = BIT(objw)->tar[2] + (BIT(objw)->tmp[2] - BIT(objw)->tar[2]) * t;
    if (objw->reg0++ > objw->reg1) {
        objw->posi[0] = BIT(objw)->tmp[0];
        objw->posi[1] = BIT(objw)->tmp[1];
        objw->posi[2] = BIT(objw)->tmp[2];
        objw->bun0 = 3;
    }
}

static void htB7BitReflectInit(OBJWORK *objw) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 rot;
    f32 div;

    sceVu0CopyVector(v, klonoa->posi);
    v[1] = -40.0f;
    rot = htRotKlonoa2Bit(objw);
    rot = rot < 0.0f ? 1.0f : -1.0f;
    rot *= 0.392699f;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, rot);
    htRotTrans(BIT(objw)->ref_pos, m, v);
    BIT(objw)->ref_brake = 0.1f;
    objw->reg0 = 30;
    div = 1.0f / objw->reg0;
    objw->spd[0] = (BIT(objw)->ref_pos[0] - objw->posi[0]) * div;
    objw->spd[2] = (BIT(objw)->ref_pos[2] - objw->posi[2]) * div;
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], v[1], BIT(objw)->fall_g, objw->reg0);
    BIT(objw)->f_reflect = 1;
    objw->bun0++;
}

static void htB7BitReflect(OBJWORK *objw) {
    sceVu0AddVector(objw->posi, objw->posi, objw->spd);
    objw->spd[1] += BIT(objw)->fall_g;
    htCalcAttackRot(objw);
    if (objw->reg0-- == 0) {
        sceVu0CopyVector(objw->posi, BIT(objw)->ref_pos);
        objw->reg0 = BIT(objw)->atk_wait;
        objw->bun0 = 17;
    }
}

static void htB7BitNull(OBJWORK *objw) {
}

static void htCalcAttackRot(OBJWORK *objw) {
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;
    f32 ry;

    sceVu0CopyVector(v, objw->posi);
    ry = objw->freg0 < 0.0f ? -1.570796f : 1.570796f;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, ry);
    htRotTrans(v, m, v);
    sceVu0Normalize(v, v);
    v[0] *= 100.0f;
    v[1] *= 100.0f;
    v[2] *= 100.0f;
    sceVu0AddVector(v, v, objw->posi);
    htCalcRotTarget(objw->posi, v, objw->rot);
}

static void htB7BitSubStartInit(OBJWORK *objw) {
    f32 inter = 50.0f;

    objw->reg0 = (s32)inter;
    if (objw->reg7) {
        objw->spd[0] = 500.0f / inter;
        objw->spd[1] = -150.0f / inter;
    } else {
        objw->spd[0] = -500.0f / inter;
        objw->spd[1] = -150.0f / inter;
    }
    objw->bun1++;
}

static void htB7BitSubStart(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    if (objw->reg0-- == 0)
        objw->bun1++;
}

static void htB7BitSubStandByInit(OBJWORK *objw) {
    objw->freg0 = 1.0f;
    objw->spd[1] = objw->freg0;
    BIT(objw)->acc[1] = -0.1f;
    BIT(objw)->tmp[1] = objw->posi[1];
    objw->bun1++;
    BIT(objw)->tmp[0] = objw->posi[0];
    BIT(objw)->tmp[1] = objw->posi[1];
    BIT(objw)->tmp[2] = objw->posi[2];
}

static void htB7BitSubStandBy(OBJWORK *objw) {
    f32 sign1, sign2;

    sign1 = objw->posi[1] - BIT(objw)->tmp[1] < 0.0f ? -1.0f : 1.0f;
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BIT(objw)->acc[1];
    if (objw->spd[1] > objw->freg0)
        objw->spd[1] = objw->freg0;
    if (objw->spd[1] < -objw->freg0)
        objw->spd[1] = -objw->freg0;
    sign2 = objw->posi[1] - BIT(objw)->tmp[1] < 0.0f ? -1.0f : 1.0f;
    if (sign1 * sign2 < 0.0f)
        BIT(objw)->acc[1] *= -1.0f;
}

static void htB7BitSubAttackReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR tar;
    f32 inter;

    sceVu0SubVector(tar, objw->posi, klonoa->posi);
    sceVu0Normalize(tar, tar);
    tar[0] = tar[0] * 50.0f + objw->posi[0];
    tar[1] = tar[1] * 50.0f + objw->posi[1] - 200.0f;
    tar[2] = tar[2] * 50.0f + objw->posi[2];
    inter = 20.0f;
    objw->spd[0] = (tar[0] - objw->posi[0]) / inter;
    objw->spd[1] = (tar[1] - objw->posi[1]) / inter;
    objw->spd[2] = (tar[2] - objw->posi[2]) / inter;
    objw->reg0 = (s32)inter;
    objw->bun1++;
}

static void htB7BitSubAttackReady(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (objw->reg0-- == 0)
        objw->bun1++;
}

static void htB7BitSubAttackInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR tar;
    f32 inter;

    BIT(objw)->f_se_bound = 0;
    tar[0] = klonoa->posi[0];
    tar[1] = klonoa->posi[1] - 50.0f;
    tar[2] = klonoa->posi[2];
    sceVu0SubVector(tar, tar, objw->posi);
    inter = 40.0f;
    objw->spd[0] = tar[0] / inter;
    objw->spd[1] = tar[1] / inter;
    objw->spd[2] = tar[2] / inter;
    objw->reg0 = (s32)inter;
    objw->bun1++;
}

static void htB7BitSubAttack(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (objw->reg0-- == 0) {
        objw->reg0 = BIT(objw)->atk_wait;
        objw->bun0 = 17;
    }
    if (!BIT(objw)->f_se_bound && objw->posi[1] > -64.0f) {
        BIT(objw)->f_se_bound = 1;
        htSoundSEKeyOn(0xC80C804A0E40BL, objw->posi, 0, NULL);
    }
}

static void htB7BitSubAttackWait(OBJWORK *objw) {
    // Retail reserves 0x10. The vector is inferred from the demo's AttackInit and AttackBackInit.
    sceVu0FVECTOR tar;

    if (objw->reg0-- == 0)
        objw->bun1++;
}

static f32 htRotKlonoa2Bit(OBJWORK *objw) {
    sceVu0FVECTOR v1, v2;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 rot1, rot2;

    sceVu0CopyVector(v1, klonoa->posi);
    v1[1] = 0.0f;
    sceVu0Normalize(v1, v1);
    sceVu0CopyVector(v2, objw->posi);
    v2[1] = 0.0f;
    sceVu0Normalize(v2, v2);
    rot1 = htVec2RotY(v1);
    rot2 = htVec2RotY(v2);
    return htRotateRot(rot1 - rot2, 0.0f);
}

static void htB7BitSubAttack2ReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR v;
    f32 x, z, len, inter;

    x = klonoa->posi[0];
    z = klonoa->posi[2];
    len = sqrtf(x * x + z * z);
    sceVu0CopyVector(v, objw->posi);
    v[1] = 0.0f;
    sceVu0Normalize(v, v);
    x = len * v[0] - objw->posi[0];
    z = len * v[2] - objw->posi[2];
    inter = 30.0f;
    objw->spd[0] = x / inter;
    objw->spd[2] = z / inter;
    objw->reg0 = (s32)inter;
    objw->spd[1] = 0.0f;
    objw->bun1++;
}

static void htB7BitSubAttack2Ready(OBJWORK *objw) {
    sceVu0FVECTOR v1, v2;
    s32 count;

    sceVu0CopyVector(v1, objw->posi);
    v1[1] += 30.0f;
    count = 2;
    if (objw->reg0) {
        objw->reg0--;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        count--;
    }

    sceVu0CopyVector(v2, v1);
    v2[1] += objw->spd[1];
    if (RayCrsJudgzNL(v1, v2) == 65535.0f) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += BIT(objw)->fall_g;
    } else {
        count--;
    }
    if (count == 0) {
        objw->reg0 = 30;
        objw->bun1++;
    }
}

static void htB7BitSubAttack2Init(OBJWORK *objw) {
    f32 rot = htRotKlonoa2Bit(objw);
    f32 len = rot < 0.0f ? -rot : rot;

    if (len < 0.785398f)
        objw->reg0 = 60;
    else if (len < 1.570796f)
        objw->reg0 = 90;
    else if (len < 2.356194f)
        objw->reg0 = 120;
    else
        objw->reg0 = 150;
    objw->freg0 = rot / (objw->reg0 / 2);
    objw->bun1++;
}

static void htB7BitSubAttack2(OBJWORK *objw) {
    sceVu0FMATRIX m;
    f32 rot = htRotKlonoa2Bit(objw);

    if (rot * objw->freg0 < 0.0f)
        objw->freg0 *= 0.95f;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, objw->freg0);
    htRotTrans(objw->posi, m, objw->posi);
    if (objw->reg0-- == 0) {
        objw->reg0 = BIT(objw)->atk_wait;
        objw->bun0 = 17;
    }
    htCalcAttackRot(objw);
}

static void htB7BitSubAttack3ReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR v;
    f32 x, z, len, inter;

    x = klonoa->posi[0];
    z = klonoa->posi[2];
    len = sqrtf(x * x + z * z);
    sceVu0CopyVector(v, objw->posi);
    v[1] = 0.0f;
    sceVu0Normalize(v, v);
    x = len * v[0] - objw->posi[0];
    z = len * v[2] - objw->posi[2];
    inter = 30.0f;
    objw->spd[0] = x / inter;
    objw->spd[2] = z / inter;
    objw->reg0 = (s32)inter;
    objw->spd[1] = 0.0f;
    objw->bun1++;
}

static void htB7BitSubAttack3Ready(OBJWORK *objw) {
    sceVu0FVECTOR v1, v2;
    s32 count;

    sceVu0CopyVector(v1, objw->posi);
    v1[1] += 80.0f;
    count = 2;
    if (objw->reg0) {
        objw->reg0--;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        count--;
    }

    sceVu0CopyVector(v2, v1);
    v2[1] += objw->spd[1];
    if (RayCrsJudgzNL(v1, v2) == 65535.0f) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += BIT(objw)->fall_g;
    } else {
        count--;
    }
    if (count == 0) {
        objw->reg0 = 30;
        objw->bun1++;
    }
}

static void htB7BitSubAttack3Init(OBJWORK *objw) {
    f32 rot = htRotKlonoa2Bit(objw);

    objw->reg0 = 600 + htGetRand() % 300;
    objw->freg0 = rot / (objw->reg0 / 2);
    objw->freg1 = 0.0f;
    sceVu0CopyVector(BIT(objw)->tar, objw->posi);
    objw->bun1++;
}

static void htB7BitSubAttack3(OBJWORK *objw) {
    sceVu0FMATRIX m;
    // The 0x10 between m and the saved s0 suggests a local vector as in htCalcAttackRot.
    sceVu0FVECTOR v;
    f32 y;
    f32 rot = htRotKlonoa2Bit(objw);

    if (rot * objw->freg0 < 0.0f)
        objw->freg0 *= 0.95f;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, objw->freg0);
    htRotTrans(BIT(objw)->tar, m, BIT(objw)->tar);
    y = 65.0f * sinf(objw->freg1);
    objw->posi[0] = BIT(objw)->tar[0];
    objw->posi[1] = BIT(objw)->tar[1] + y;
    objw->posi[2] = BIT(objw)->tar[2];
    objw->freg1 = htRotateRot(objw->freg1, 0.0785398f);
    if (objw->reg0-- == 0) {
        objw->reg0 = BIT(objw)->atk_wait;
        objw->bun0 = 17;
    }
    htCalcAttackRot(objw);
}

static void htB7BitSubAttack4ReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR v;
    f32 x, z, len, inter;

    x = klonoa->posi[0];
    z = klonoa->posi[2];
    len = sqrtf(x * x + z * z);
    sceVu0CopyVector(v, objw->posi);
    v[1] = 0.0f;
    sceVu0Normalize(v, v);
    x = len * v[0] - objw->posi[0];
    z = len * v[2] - objw->posi[2];
    inter = 30.0f;
    objw->spd[0] = x / inter;
    objw->spd[2] = z / inter;
    objw->reg0 = (s32)inter;
    objw->spd[1] = 0.0f;
    objw->bun1++;
}

static void htB7BitSubAttack4Ready(OBJWORK *objw) {
    sceVu0FVECTOR v1, v2;
    s32 count;

    sceVu0CopyVector(v1, objw->posi);
    v1[1] += 30.0f;
    count = 2;
    if (objw->reg0) {
        objw->reg0--;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        count--;
    }

    sceVu0CopyVector(v2, v1);
    v2[1] += objw->spd[1];
    if (RayCrsJudgzNL(v1, v2) == 65535.0f) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += BIT(objw)->fall_g;
    } else {
        count--;
    }
    if (count == 0) {
        objw->reg0 = 30;
        objw->bun1++;
    }
}

static void htB7BitSubAttack4Init(OBJWORK *objw) {
    objw->reg0 = 200 + htGetRand() % 200;
    if (BIT(objw)->f_atk4_muki)
        objw->freg0 = 0.03141592f;
    else
        objw->freg0 = -0.03141592f;
    objw->bun1++;
}

static void htB7BitSubAttack4(OBJWORK *objw) {
    sceVu0FMATRIX m;

    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, objw->freg0);
    htRotTrans(objw->posi, m, objw->posi);
    if (objw->reg0-- == 0) {
        objw->reg0 = BIT(objw)->atk_wait;
        objw->bun0 = 17;
    }
    htCalcAttackRot(objw);
}

static void htB7BitSubAttack5ReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR v;
    f32 x, z, len, inter;

    x = klonoa->posi[0];
    z = klonoa->posi[2];
    len = sqrtf(x * x + z * z);
    sceVu0CopyVector(v, objw->posi);
    v[1] = 0.0f;
    sceVu0Normalize(v, v);
    x = len * v[0] - objw->posi[0];
    z = len * v[2] - objw->posi[2];
    inter = 30.0f;
    objw->spd[0] = x / inter;
    objw->spd[2] = z / inter;
    objw->reg0 = (s32)inter;
    objw->spd[1] = 0.0f;
    objw->bun1++;
}

static void htB7BitSubAttack5Ready(OBJWORK *objw) {
    sceVu0FVECTOR v1, v2;
    s32 count;

    sceVu0CopyVector(v1, objw->posi);
    v1[1] += 10.0f;
    count = 2;
    if (objw->reg0) {
        objw->reg0--;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        count--;
    }

    sceVu0CopyVector(v2, v1);
    v2[1] += objw->spd[1];
    if (RayCrsJudgzNL(v1, v2) == 65535.0f) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += BIT(objw)->fall_g;
    } else {
        count--;
    }
    if (count == 0) {
        htSoundSEKeyOn(0xC80C804A0E40BL, objw->posi, 0, NULL);
        objw->reg0 = 30;
        objw->bun1++;
    }
}

static void htB7BitSubAttack5Init(OBJWORK *objw) {
    objw->reg0 = 500 + htGetRand() % 300;
    if (BIT(objw)->f_atk4_muki)
        objw->freg0 = 0.006283184f;
    else
        objw->freg0 = -0.006283184f;
    objw->spd[1] = -10.0f;
    objw->freg3 = objw->posi[1];
    objw->bun1++;
}

static void htB7BitSubAttack5(OBJWORK *objw) {
    sceVu0FMATRIX m;

    sceVu0UnitMatrix(m);
    sceVu0RotMatrixY(m, m, objw->freg0);
    htRotTrans(objw->posi, m, objw->posi);
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BIT(objw)->fall_g;
    objw->reg0--;
    if (objw->posi[1] > objw->freg3) {
        htSoundSEKeyOn(0xC80C804A0E40BL, objw->posi, 0, NULL);
        objw->posi[1] = objw->freg3;
        objw->spd[1] = -10.0f;
        if (objw->reg0 < 0) {
            objw->reg0 = BIT(objw)->atk_wait;
            objw->bun0 = 17;
        }
    }
    htCalcAttackRot(objw);
}

static void htB7BitSubNull(OBJWORK *objw) {
}

static void htB7BitSub(OBJWORK *objw) {
    ObjB7BitSubTbl[objw->bun1](objw);
}

static void htCheckBitMuki2Kazedama(OBJWORK *objw, sceVu0FVECTOR bvec) {
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;

    v[0] = 0.0f;
    v[1] = -1.0f;
    v[2] = 0.0f;
    v[3] = 1.0f;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, objw->rot[2]);
    sceVu0RotMatrixX(m, m, objw->rot[0]);
    sceVu0RotMatrixY(m, m, objw->rot[1]);
    sceVu0ApplyMatrix(bvec, m, v);
}

static void htBit2BitHitCheck(OBJWORK *objw) {
    sceVu0FVECTOR v;
    OBJWORK *balloon;

    if (objw->bun0 >= 22)
        return;
    if (objw->bun0 == 15 || objw->bun0 == 16)
        return;
    if ((balloon = htHitCheckBalloonCmnD(objw->posi, 50.0f)) != NULL) {
        abSetEbWaveA(objw->posi, 2.0f);
        sceVu0SubVector(v, objw->posi, balloon->posi);
        sceVu0Normalize(v, v);
        sceVu0CopyVector(BIT(objw)->ref_vec, v);
        htSoundSEKeyOn(0xC80C804A0E40DL, objw->posi, 0, NULL);
        objw->bun0 = 15;
    }
}

void htB7Bit(OBJWORK *objw) {
    sceVu0FVECTOR bvec, v;
    OBJWORK *boss = BIT(objw)->boss;
    OBJWORK *kazd;
    OBJWORK *p_bit;

    if (BIT(objw)->f_reflect == 1)
        htHitCheckKlonoaMeHajiki(objw->posi, 20.0f);
    else
        htHitCheckKlonoaMe(objw->posi, 20.0f);

    kazd = GameGbl.kazd;
    if (BIT(objw)->f_be_get == 0 && kazd->hitram == 0 && !(kazd->reg1 & 2) &&
        htHitCheckKlonoaBossCmn3(kazd->posi, objw->posi, 60.0f)) {
        htCheckBitMuki2Kazedama(objw, bvec);
        sceVu0Normalize(v, kazd->muki);
        if (sceVu0InnerProduct(v, bvec) < 0.0f) {
            kazd->hitram = 2;
            abSetEbWaveA(objw->posi, 2.0f);
            sceVu0CopyVector(BIT(objw)->ref_vec, v);
            htSoundSEKeyOn(0xC80C804A0E40DL, objw->posi, 0, NULL);
            objw->bun0 = 15;
        } else {
            BIT(objw)->f_be_get = 1;
            if (objw->reg7 == 0) {
                if ((p_bit = BOSS07(boss)->p_bit2) != NULL)
                    BIT(p_bit)->f_be_get = 1;
            } else {
                if ((p_bit = BOSS07(boss)->p_bit1) != NULL)
                    BIT(p_bit)->f_be_get = 1;
            }
            objw->bun0 = 22;
            htSetZBalloon(objw, 0, 1, BOSS07(boss)->time_beam_attack_def);
            if (BOSS07(boss)->alp_obi)
                htBoss07SetAttack(boss, 1);
        }
    }

    htBit2BitHitCheck(objw);
    BIT(objw)->eye_clut_st = htRotateRot(BIT(objw)->eye_clut_st, 0.0785398f);
    BIT(objw)->eye_clut = (sinf(BIT(objw)->eye_clut_st) + 1.0f) * 0.5f;
    BIT(objw)->atk_rot_y = htRotateRot(BIT(objw)->atk_rot_y, 0.052359868f);
    ObjB7BitTbl[objw->bun0](objw);
}

s32 htB7BitCheckWait(OBJWORK *objw) {
    if (objw->bun0 == 2) {
        if (objw->bun1 == 4)
            return 0;
        return 1;
    }
    return 1;
}

s32 htB7BitSetAttack(OBJWORK *objw, s32 n, s32 opt) {
    if (objw == NULL)
        return 0;
    if (objw->bun0 > 4)
        return 0;

    BIT(objw)->f_be_get = 0;
    BIT(objw)->f_reflect = 0;
    switch (n) {
        case 0:
        case 1:
            objw->bun0 = 5;
            BIT(objw)->atk_wait = 90;
            break;
        case 2:
        case 3:
        case 4:
            objw->bun0 = 7;
            BIT(objw)->atk_wait = 90;
            break;
        case 5:
            objw->bun0 = 9;
            BIT(objw)->atk_wait = 90;
            break;
        case 6:
            objw->bun0 = 11;
            BIT(objw)->f_atk4_muki = opt;
            BIT(objw)->atk_wait = 240;
            break;
        case 7:
        case 8:
        case 9:
            objw->bun0 = 13;
            BIT(objw)->f_atk4_muki = opt;
            BIT(objw)->atk_wait = 200;
            break;
        default:
            objw->bun0 = 7;
            BIT(objw)->atk_wait = 90;
            break;
    }
    return 1;
}

void htB7BitSetDel(OBJWORK *objw) {
}

void htB7BitSetDel2(OBJWORK *objw) {
    if (objw != NULL)
        objw->bun0 = 22;
}

typedef struct {
    f32 spd;
    f32 interval;
    u8 pad08[8];
    s32 max;
    s32 opt;
    u8 pad18[8];
} htHurdleData;

typedef struct {
    u8 pad00[0x40];
    s32 hit_damage;
    u8 pad44[4];
    s32 hit_max;
    u8 pad4C[0x40];
    f32 hurdle_spd_mul;
    u8 pad90[0xFC];
    f32 len_z_end_del;
    u8 pad190[0x10];
    htHurdleData hd[12];
} htBoss08Data;

typedef struct {
    SFXOBJ *sfx_bit;
    VPOINFO *vpo;
    OBJWORK *boss;
    OBJWORK *pa;
    u8 pad10[0x80];
    f32 fall_g;
    f32 me_spd;
} htBit2Data;

#define BIT2(objw) ((htBit2Data *)(objw)->work)
#define BOSS08(objw) ((htBoss08Data *)(objw)->work)

extern void htSetNemo(sceVu0FVECTOR pos, s32 opt, f32 spd, OBJWORK *boss);
OBJWORK *htB7Bit2Set(OBJWORK *pa, sceVu0FVECTOR pos, s32 opt, f32 spd);

OBJWORK *htB7BitPaSet(OBJWORK *boss, s32 opt) {
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;
    OBJWORK *objw;
    OBJWORK *klonoa;
    f32 rz;

    // 0x131DF8 branches straight to the epilogue. The caller at 0x157A64 ignores v0.
    if (BOSS08(boss)->hit_damage >= BOSS08(boss)->hit_max)
        return;
    objw = htGetObjworkMem(0);
    if (objw == NULL)
        return NULL;

    objw->stat0 = 7;
    objw->stat1 = 30;
    switch (opt) {
        case 0:
        case 4:
        case 8:
            objw->bun0 = 2;
            break;
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
        case 9:
        case 10:
        case 11:
            objw->bun0 = 3;
            break;
    }

    klonoa = GameGbl.klonoa;
    sceVu0CopyVector(v, klonoa->posi);
    v[2] = 0.0f;
    sceVu0Normalize(v, v);
    objw->posi[0] = v[0] * 300.0f;
    objw->posi[1] = v[1] * 300.0f;
    objw->posi[2] = 4000.0f;
    rz = 0.392699f * (htGetRand() & 15) - 3.141592f;
    rz = htRotateRot(rz, 0.0f);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, rz);
    htRotTrans(objw->posi, m, objw->posi);

    objw->reg0 = 0;
    objw->reg1 = 0;
    objw->reg2 = BOSS08(boss)->hd[opt].opt;
    objw->reg6 = (s32)boss;
    objw->reg7 = BOSS08(boss)->hd[opt].max;
    objw->freg0 = 0.0f;
    objw->freg1 = htGetRand() % 2 != 0 ? -0.09817475f : 0.09817475f;
    objw->freg2 = BOSS08(boss)->hd[opt].interval;
    objw->freg7 = BOSS08(boss)->hd[opt].spd * BOSS08(boss)->hurdle_spd_mul;
    return objw;
}

static void htB7BitPaInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htB7BitPaMain(OBJWORK *objw) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 n, rz;
    s32 i;

    objw->freg0 += klonoa->spd[2];
    if (objw->freg0 > objw->freg2) {
        if (objw->reg0 < objw->reg7) {
            n = htGetRand() % 32;
            for (i = 0; i < objw->reg2; i++) {
                n = htGetRand() & 15;
                rz = 0.1963495f * n - 1.570796f;
                sceVu0UnitMatrix(m);
                sceVu0RotMatrixZ(m, m, rz);
                htRotTrans(v, m, objw->posi);
                htB7Bit2Set(objw, v, 0, objw->freg7);
                n += 10.0f;
            }
        } else {
            n = htGetRand() & 15;
            rz = 0.1963495f * n - 1.570796f;
            rz = htRotateRot(rz, 0.0f);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, rz);
            htRotTrans(v, m, objw->posi);
            htSetNemo(v, 0, objw->freg7, (OBJWORK *)objw->reg6);
            objw->bun0 = 4;
        }
        objw->reg0++;
        objw->freg0 = 0.0f;
    }
}

static void htB7BitPaMain2(OBJWORK *objw) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 rz;

    objw->freg0 += klonoa->spd[2];
    if (objw->freg0 > objw->freg2) {
        if (objw->reg1 % objw->reg2 == 0)
            objw->freg1 = -objw->freg1;
        rz = objw->freg1 * (htGetRand() % 3);
        sceVu0UnitMatrix(m);
        sceVu0RotMatrixZ(m, m, rz);
        htRotTrans(objw->posi, m, objw->posi);

        if (objw->reg0 < objw->reg7) {
            objw->reg1++;
            rz = htRotateRot(0.392699f, 0.0f);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, rz);
            htRotTrans(v, m, objw->posi);
            htB7Bit2Set(objw, v, 0, objw->freg7);
            rz = htRotateRot(-rz, 0.0f);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, rz);
            htRotTrans(v, m, objw->posi);
            htB7Bit2Set(objw, v, 0, objw->freg7);
        } else {
            objw->reg1++;
            rz = htRotateRot(0.392699f, 0.0f);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, rz);
            htRotTrans(v, m, objw->posi);
            htB7Bit2Set(objw, v, 0, objw->freg7);
            rz = htRotateRot(-rz, 0.0f);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, rz);
            htRotTrans(v, m, objw->posi);
            htB7Bit2Set(objw, v, 0, objw->freg7);
            htSetNemo(objw->posi, 0, objw->freg7, (OBJWORK *)objw->reg6);
            objw->bun0 = 4;
        }
        objw->reg0++;
        objw->freg0 = 0.0f;
    }
}

static void htB7BitPaEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

static void htB7BitPaNull(OBJWORK *objw) {
}

void htB7BitPa(OBJWORK *objw) {
    ObjB7BitPaTbl[objw->bun0](objw);
}

OBJWORK *htB7Bit2Set(OBJWORK *pa, sceVu0FVECTOR pos, s32 opt, f32 spd) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return NULL;
    objw->stat0 = 7;
    objw->stat1 = 29;
    objw->bun0 = 1;
    BIT2(objw)->sfx_bit = GetSfxObjectData(920);
    SetObjClipFlag(BIT2(objw)->sfx_bit, 0);
    SetActIp(BIT2(objw)->sfx_bit, 1);
    BIT2(objw)->vpo = hrget_vpoinfo(4);
    BIT2(objw)->pa = pa;
    BIT2(objw)->boss = (OBJWORK *)pa->reg6;
    BIT2(objw)->fall_g = 0.5f;
    BIT2(objw)->me_spd = spd;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    return objw;
}

static void func_00132510(OBJWORK *objw) {
    htDrawModel2(objw, BIT2(objw)->sfx_bit, objw->posi, objw->rot, 1.0f, 4);
}

static void htDrawEffB7Bit2(OBJWORK *objw) {
}

static void htDrawVpoBit(OBJWORK *objw) {
    sceVu0FMATRIX m, nlm, lcm;

    nkSetLightNo(nlm, lcm, 0, objw->posi);
    hrDrawVpoLt(nlm, lcm);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, objw->rot[2]);
    sceVu0RotMatrixX(m, m, objw->rot[0]);
    sceVu0RotMatrixY(m, m, objw->rot[1]);
    sceVu0TransMatrix(m, m, objw->posi);
    sceVu0ScaleVectorXYZ(m[0], m[0], 1.0f);
    sceVu0ScaleVectorXYZ(m[1], m[1], 1.0f);
    sceVu0ScaleVectorXYZ(m[2], m[2], 1.0f);
    sceVu0MulMatrix(m, GameGbl.wsm, m);
    hrDrawVpoi(m, BIT2(objw)->vpo, 0);
}

static void htB7Bit2Init(OBJWORK *objw) {
    objw->draw = htDrawVpoBit;
    SetActIp(BIT2(objw)->sfx_bit, 1);
    objw->bun0++;
}

static void htB7Bit2Main(OBJWORK *objw) {
    sceVu0FVECTOR rpos;
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *boss = BIT2(objw)->boss;

    objw->spd[2] = -(klonoa->spd[2] * BIT2(objw)->me_spd);
    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] < klonoa->posi[2] - 400.0f)
        objw->bun0 = 3;
    if (BOSS08(boss)->hit_damage >= BOSS08(boss)->hit_max &&
        objw->posi[2] < klonoa->posi[2] + BOSS08(boss)->len_z_end_del)
        objw->bun0 = 4;
    htHitCheckKlonoaMePipe(objw->posi, 27.0f, rpos);
    htCalcRotTarget(objw->posi, klonoa->posi, objw->rot);
}

static void htB7Bit2End(OBJWORK *objw) {
    EraseSfxObject(BIT2(objw)->sfx_bit);
    htDeleteObjwork(objw);
}

static void htB7Bit2End2(OBJWORK *objw) {
    abSetEnemyBreak(objw);
    EraseSfxObject(BIT2(objw)->sfx_bit);
    htDeleteObjwork(objw);
}

static void htB7Bit2Null(OBJWORK *objw) {
}

void htB7Bit2(OBJWORK *objw) {
    ObjB7Bit2Tbl[objw->bun0](objw);
}

static void (*ObjB7BitTbl[])(OBJWORK *) = {
    htB7BitNull,
    htB7BitInit,
    htB7BitWait,
    htB7BitStandByInit,
    htB7BitWait,
    htB7BitAttackInit,
    htB7BitAttack,
    htB7BitAttack2Init,
    htB7BitAttack2,
    htB7BitAttack3Init,
    htB7BitAttack3,
    htB7BitAttack4Init,
    htB7BitAttack4,
    htB7BitAttack5Init,
    htB7BitAttack5,
    htB7BitReflectInit,
    htB7BitReflect,
    htB7BitSubAttackBackWaitInit,
    htB7BitSubAttackBackWait,
    htB7BitSubAttackBackWait2,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack,
    htB7BitDelInit,
    htB7BitDel
};

static void (*ObjB7BitSubTbl[])(OBJWORK *) = {
    htB7BitSubNull,
    htB7BitSubStartInit,
    htB7BitSubStart,
    htB7BitSubStandByInit,
    htB7BitSubStandBy,
    htB7BitSubAttackReadyInit,
    htB7BitSubAttackReady,
    htB7BitSubAttackInit,
    htB7BitSubAttack,
    htB7BitSubAttackWait,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack,
    htB7BitSubAttack2ReadyInit,
    htB7BitSubAttack2Ready,
    htB7BitSubAttackWait,
    htB7BitSubAttack2Init,
    htB7BitSubAttack2,
    htB7BitSubAttackWait,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack,
    htB7BitSubAttack3ReadyInit,
    htB7BitSubAttack3Ready,
    htB7BitSubAttackWait,
    htB7BitSubAttack3Init,
    htB7BitSubAttack3,
    htB7BitSubAttackWait,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack,
    htB7BitSubAttack4ReadyInit,
    htB7BitSubAttack4Ready,
    htB7BitSubAttackWait,
    htB7BitSubAttack4Init,
    htB7BitSubAttack4,
    htB7BitSubAttackWait,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack,
    htB7BitSubAttack5ReadyInit,
    htB7BitSubAttack5Ready,
    htB7BitSubAttackWait,
    htB7BitSubAttack5Init,
    htB7BitSubAttack5,
    htB7BitSubAttackWait,
    htB7BitSubAttackBackInit,
    htB7BitSubAttackBack
};

static void (*ObjB7BitPaTbl[])(OBJWORK *) = {
    htB7BitPaNull,
    htB7BitPaInit,
    htB7BitPaMain,
    htB7BitPaMain2,
    htB7BitPaEnd
};

static void (*ObjB7Bit2Tbl[])(OBJWORK *) = {
    htB7Bit2Null,
    htB7Bit2Init,
    htB7Bit2Main,
    htB7Bit2End,
    htB7Bit2End2
};
