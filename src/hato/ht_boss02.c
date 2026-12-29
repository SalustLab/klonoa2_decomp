#include "ht_boss02.h"
#include "ht_bcommon.h"
#include "hoshino/h_sound.h"
#include "nakano/camera.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_clear;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjBoss02Tbl[])(OBJWORK *);
extern void (*ObjBoss02SubTbl[])(OBJWORK *);
extern void (*ObjBoss02BunsinTbl[])(OBJWORK *);

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void abSetShibukiB(sceVu0FVECTOR pos);
extern void func_00290100(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 width, f32 length, s32 mode);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern void htB2_ArmorButtobiSet(OBJWORK *objw, s32 tex);
extern OBJWORK *htB2_EffWaveAttackSet(OBJWORK *boss, OBJWORK *teff, s32 spd, s32 se_flg);
extern s32 htCalcInterPoint2RouteByY(f32 v0, f32 gravity, f32 y, f32 target);
extern void htCalcRotTarget2(sceVu0FVECTOR pos, sceVu0FVECTOR target, sceVu0FVECTOR rot);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale,
                                    s32 life, f32 spdxz);
extern s32 htDeleteHtItem(void);
extern OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius);
extern OBJWORK *htHitCheckBalloonCmnA(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius, f32 offset);
extern s32 htHitCheckPntLineRetVec(sceVu0FVECTOR pnt, sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len,
                                   f32 wid, sceVu0FVECTOR ret);
extern void htJigenControlCmn(s32 *state, s32 count);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern f32 htRotY2TargetSetMuki(OBJWORK *objw, sceVu0FVECTOR pos);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetItem(void);
extern void htSetItemCoinRouteCircle(void);
extern OBJWORK *htSetTakaEffect(void);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern void OkBalloonDie(void);
extern void OkBalloonDieM(void);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *work);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern void OkSetZBorn(OBJWORK *objw);
extern void OkSetZStatus(OBJWORK *objw, s32 status);
extern void thunk_FUN_002cabd0(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 width, f32 length);

static f32 htBoss02SubJumpSub(OBJWORK *objw);
void htBoss02Sub(OBJWORK *objw);

#define BOSS02(objw) ((htBoss02Data *)(objw)->work)

static void htSoundLeptioDamage(OBJWORK *objw) {
    switch (htGetRand() % 3) {
        case 0:
        default:
            htSoundDelayKeyON(0x4B04B004A0DA0A, objw->posi, 0, &BOSS02(objw)->voice);
            break;
        case 1:
            htSoundDelayKeyON(0x4B04B004A0DA00, objw->posi, 0, &BOSS02(objw)->voice);
            break;
        case 2:
            htSoundDelayKeyON(0x4B04B004A0DA01, objw->posi, 0, &BOSS02(objw)->voice);
            break;
    }
}

static void htDrawBoss02(OBJWORK *objw) {
    SetSfxVariationClut(BOSS02(objw)->sfx_boss, 0, 1, BOSS02(objw)->weak_clut);
    htDrawModel2(objw, BOSS02(objw)->sfx_boss, objw->posi, objw->rot, 1.0f, 4);
}

static void htDrawBoss02Dummy(OBJWORK *objw) {
    htDrawModel2(objw, BOSS02(objw)->sfx_boss, objw->posi, objw->rot, 1.0f, 4);
}

static void htDrawEff02Check(OBJWORK *objw) {
}

static void htDrawEffBoss02Shadow(OBJWORK *objw) {
    abSetShadow(objw->posi, BOSS02(objw)->sfx_boss);
}

static void htDrawEffBoss02Armor(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    s32 i, j, index;
    f32 scale;
    s32 count = 16;

    for (i = 0; i < 10; i++) {
        SETVEC(c0, BOSS02(objw)->atcol[i][0], BOSS02(objw)->atcol[i][1],
               BOSS02(objw)->atcol[i][2], BOSS02(objw)->atcol[i][3]);
        SETVEC(c1, 0, 0, 0, 0);
        scale = 60.0f;
        index = BOSS02(objw)->atpos_st[i];
        for (j = 0; j < count; j += 4) {
            abDrawFlaer(BOSS02(objw)->atpos[i][index], scale, c0, c1, -30.0f);
            scale -= 14.0f;
            index--;
            if (index < 0)
                index += count;
        }
    }
    abSetShadow(objw->posi, BOSS02(objw)->sfx_armor);
}

static void htDrawEffBoss02(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;

    SETVEC(c0, 255, 255, 255, 128);
    SETVEC(c1, 32, 32, 128, 0);
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, objw->freg0, c0, c1, -50.0f);
}

static void htDrawEffBoss02Clown(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    sceVu0FVECTOR pos, dir, target, step;
    f32 length, width;

    sceVu0CopyVector(pos, objw->posi);
    sceVu0CopyVector(target, objw->posi);
    pos[1] -= 1000.0f;
    target[1] -= 64.0f;
    length = 1100.0f;
    width = 50.0f;
    GetMichiVec(&objw->rtw, step);
    sceVu0Normalize(step, step);
    step[0] *= 1000.0f;
    step[1] *= 1000.0f;
    step[2] *= 1000.0f;
    SETVEC(c0, 255, 255, 0, 128);
    SETVEC(c1, c0[0], c0[1], c0[2], c0[3]);

    sceVu0SubVector(dir, target, pos);
    sceVu0Normalize(dir, dir);
    thunk_FUN_002cabd0(pos, dir, c0, width, length);
    func_00290100(pos, dir, c1, width, length, 1);

    length = 1500.0f;
    sceVu0AddVector(pos, pos, step);
    sceVu0SubVector(dir, target, pos);
    sceVu0Normalize(dir, dir);
    thunk_FUN_002cabd0(pos, dir, c0, width, length);
    func_00290100(pos, dir, c1, width, length, 1);

    sceVu0SubVector(pos, pos, step);
    sceVu0SubVector(pos, pos, step);
    sceVu0SubVector(dir, target, pos);
    sceVu0Normalize(dir, dir);
    thunk_FUN_002cabd0(pos, dir, c0, width, length);
    func_00290100(pos, dir, c1, width, length, 1);
    abSetShadow(objw->posi, BOSS02(objw)->sfx_boss);
}

static void htBoss02CalcColPosSet(OBJWORK *objw) {
    s32 i, j, k;
    sceVu0FVECTOR pos;
    sceVu0IVECTOR colors[8] = {
        {128, 0, 0, 128},
        {0, 128, 0, 128},
        {0, 0, 128, 128},
        {128, 128, 0, 128},
        {0, 128, 128, 128},
        {128, 0, 128, 128},
        {128, 128, 128, 128},
        {128, 0, 0, 128}
    };
    s32 count = 16;
    s32 bone = 18;

    for (i = 0; i < 10; i++, bone += 2) {
        BOSS02(objw)->atpos_st[i] = 0;
        for (j = 0; j < count; j++) {
            GetObjMatrixTrans(BOSS02(objw)->sfx_boss_armor, bone, pos);
            sceVu0CopyVector(BOSS02(objw)->atpos[i][j], pos);
        }
        BOSS02(objw)->atcol[i][0] = 0;
        BOSS02(objw)->atcol[i][1] = 0;
        BOSS02(objw)->atcol[i][2] = 0;
        BOSS02(objw)->atcol[i][3] = 0;
        k = htGetRand() & 7;
        BOSS02(objw)->attar[i][0] = colors[k][0];
        BOSS02(objw)->attar[i][1] = colors[k][1];
        BOSS02(objw)->attar[i][2] = colors[k][2];
        BOSS02(objw)->attar[i][3] = colors[k][3];
    }
}

static void htBoss02CalcColDown(OBJWORK *objw) {
    s32 i;
    // The port keeps the bone counter. The unused vector is inferred from both adjacent routines.
    sceVu0FVECTOR pos;
    s32 bone = 18;

    for (i = 0; i < 10; i++, bone += 2) {
        BOSS02(objw)->attar[i][0] = 0;
        BOSS02(objw)->attar[i][1] = 0;
        BOSS02(objw)->attar[i][2] = 0;
        BOSS02(objw)->attar[i][3] = 0;
    }
}

static void htBoss02CalcColPos(OBJWORK *objw) {
    s32 i, j, index;
    sceVu0FVECTOR pos;
    s32 count = 16;
    s32 bone = 18;

    for (i = 0; i < 10; i++, bone += 2) {
        index = BOSS02(objw)->atpos_st[i] + 1;
        if (index >= count)
            index = 0;
        BOSS02(objw)->atpos_st[i] = index;
        GetObjMatrixTrans(BOSS02(objw)->sfx_boss_armor, bone, pos);
        sceVu0CopyVector(BOSS02(objw)->atpos[i][index], pos);
        for (j = 0; j < 4; j++) {
            if (BOSS02(objw)->atcol[i][j] < BOSS02(objw)->attar[i][j])
                BOSS02(objw)->atcol[i][j] += 2;
            else if (BOSS02(objw)->atcol[i][j] > BOSS02(objw)->attar[i][j])
                BOSS02(objw)->atcol[i][j] -= 2;
        }
    }
}

static void htBoss02DrawBossArmor(OBJWORK *objw) {
    htDrawModel2(objw, BOSS02(objw)->sfx_boss_armor, objw->posi, objw->rot, 1.0f, 1);
}

static void htBoss02DrawArmor(OBJWORK *objw) {
    SFXOBJ *boss;
    SFXOBJ *armor;
    sceVu0FVECTOR pos, rot;
    // The demo has two matrix locals here. Retail reserves 0xA0 bytes before the saves.
    sceVu0FMATRIX m0, m1;
    f32 scale;

    if (BOSS02(objw)->b2_bunri == 2) {
        htBoss02DrawBossArmor(objw);
        return;
    }

    scale = 1.0f;
    boss = BOSS02(objw)->sfx_boss;
    armor = BOSS02(objw)->sfx_armor;
    if (BOSS02(objw)->b2_bunri == 0) {
        sceVu0CopyVector(rot, objw->rot);
        sceVu0CopyVector(pos, objw->posi);
    } else if (BOSS02(objw)->b2_bunri == 1) {
        sceVu0CopyVector(rot, BOSS02(objw)->b2_rot);
        sceVu0CopyVector(pos, BOSS02(objw)->b2_pos);
        scale = 0.88f;
    } else if (BOSS02(objw)->b2_bunri == 3) {
        armor = BOSS02(objw)->sfx_armor_no;
        sceVu0CopyVector(rot, objw->rot);
        sceVu0CopyVector(pos, objw->posi);
        BOSS02(objw)->b2_pos[0] = objw->posi[0];
        BOSS02(objw)->b2_pos[1] = objw->posi[1];
        BOSS02(objw)->b2_pos[2] = objw->posi[2];
    } else if (BOSS02(objw)->b2_bunri == 4) {
        armor = BOSS02(objw)->sfx_armor_no;
        sceVu0CopyVector(rot, BOSS02(objw)->b2_rot);
        sceVu0CopyVector(pos, BOSS02(objw)->b2_pos);
    }

    htDrawModel2(objw, boss, pos, rot, scale, 4);
    htDrawModel2(objw, armor, objw->posi, objw->rot, 1.0f, 1);
}

static void htDelBunsinSub(OBJWORK *objw) {
    EraseSfxObject(BOSS02(objw)->sfx_boss);
    htDeleteObjwork(objw);
}

void htDelBunsin(OBJWORK *objw) {
    if (BOSS02(objw)->flg_bunsin != 0) {
        if (BOSS02(objw)->bunsin[0] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[0]);
        if (BOSS02(objw)->bunsin[1] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[1]);
        if (BOSS02(objw)->bunsin[2] != NULL)
            htDelBunsinSub(BOSS02(objw)->bunsin[2]);

        BOSS02(objw)->flg_bunsin = 0;
        BOSS02(objw)->bunsin[0] = NULL;
        BOSS02(objw)->bunsin[1] = NULL;
        BOSS02(objw)->bunsin[2] = NULL;
    }
}

static s32 htHitCheckKlonoa(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    OBJWORK *klo = GameGbl.klonoa;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    pos[0] = objw->posi[0];
    pos[1] = 0.0f;
    pos[2] = objw->posi[2];
    sceVu0Normalize(vec, pos);
    vec[0] *= offset;
    vec[2] *= offset;
    x = klo->posi[0] - (objw->posi[0] + vec[0]);
    y = klo->posi[1] - (objw->posi[1] - height);
    z = klo->posi[2] - (objw->posi[2] + vec[2]);
    if (x * x + y * y + z * z < range * range) {
        htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
        return 1;
    }
    return 0;
}

static s32 htHitCheck2Klonoa(OBJWORK *objw, f32 range) {
    OBJWORK *klo = GameGbl.klonoa;
    f32 x, z;

    x = klo->posi[0] - objw->posi[0];
    z = klo->posi[2] - objw->posi[2];
    if (x * x + z * z > range * range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - 130.0f)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1])
        return 0;

    htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
    return 1;
}

static s32 htHitCheck3Klonoa(OBJWORK *objw, s32 range, f32 height) {
    OBJWORK *klo;
    s32 mcn, dist;
    GAME_WORK *game = &GameGbl;

    mcn = GetMichinori(&objw->rtw);
    klo = game->klonoa;
    dist = mcn - GetMichinori(&klo->rtw);
    if (dist < 0)
        dist += BOSS02(objw)->rt_leng;
    if (dist > range && dist < BOSS02(objw)->rt_leng - range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - height * 0.5f)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1] + height * 0.5f)
        return 0;

    htHuttobiKlonoa(objw, klo, BOSS02(objw)->rt_leng);
    return 1;
}

static s32 htHitCheck4Klonoa(OBJWORK *objw, s32 range, f32 height, f32 offset) {
    OBJWORK *klo;
    s32 mcn, dist;
    GAME_WORK *game = &GameGbl;

    mcn = GetMichinori(&objw->rtw);
    klo = game->klonoa;
    dist = mcn - GetMichinori(&klo->rtw);
    if (dist < 0)
        dist += BOSS02(objw)->rt_leng;
    if (dist > range && dist < BOSS02(objw)->rt_leng - range)
        return 0;
    if (klo->posi[1] < objw->posi[1] - height * 0.5f + offset)
        return 0;
    if (klo->posi[1] - 60.0f > objw->posi[1] + height * 0.5f + offset)
        return 0;
    return 1;
}

static void htHitCheckBossAndBunsin(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;
    sceVu0FVECTOR pos, bpos, vec;

    if (BOSS02(objw)->flg_bunsin != 0) {
        pos[0] = objw->posi[0];
        pos[1] = objw->posi[1];
        pos[2] = objw->posi[2];
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            if (bun != NULL) {
                bpos[0] = bun->posi[0];
                bpos[1] = bun->posi[1];
                bpos[2] = bun->posi[2];
                vec[0] = pos[0] - bpos[0];
                vec[1] = pos[1] - bpos[1];
                vec[2] = pos[2] - bpos[2];
                if ((f32)sqrt(sceVu0InnerProduct(vec, vec)) < 80.0) {
                    bun->bun0 = 8;
                    bun->bun1 = 0;
                    BOSS02(objw)->bunsin[i] = NULL;
                    BOSS02(objw)->flg_bunsin--;
                    htSoundSEKeyOn(0x4B04B000A0DB05, bun->posi, 0, NULL);
                }
            }
        }
    }
}

static s32 htHitCheck(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z < range * range) {
                InitObjWork(obj);
                return 1;
            }
        }
    }
    return 0;
}

static s32 htHitCheckReflect(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z < range * range) {
                ((ZAKO_WORK *)obj->work)->flag2 |= 2;
                obj->spd[0] = BOSS02(objw)->teki_vec[0] * 5.0f;
                obj->spd[1] = BOSS02(objw)->teki_vec[1] * 5.0f;
                obj->spd[2] = BOSS02(objw)->teki_vec[2] * 5.0f;
                abSetEbWaveA(obj->posi, 1.0f);
                htSoundSEKeyOn(0x1401406A00601, obj->posi, 0, NULL);
                return 1;
            }
        }
    }
    return 0;
}

static s32 htHitCheckBoss02A(OBJWORK *objw) {
    sceVu0FVECTOR vec, tmp, pnt, ret, muki;
    sceVu0FMATRIX mat;
    OBJWORK *klo = GameGbl.klonoa;
    OBJWORK *obj;
    f32 weak_len, weak_range, klo_len, klo_range;

    pnt[0] = klo->posi[0];
    pnt[1] = klo->posi[1] - 32.0f;
    pnt[2] = klo->posi[2];
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->rot[2]);
    sceVu0RotMatrixX(mat, mat, objw->rot[0]);
    sceVu0RotMatrixY(mat, mat, objw->rot[1]);
    sceVu0ApplyMatrix(vec, mat, vec);
    sceVu0CopyVector(BOSS02(objw)->hit_vec, vec);
    weak_len = BOSS02(objw)->hit_weak_len;
    weak_range = BOSS02(objw)->hit_weak_range;
    klo_len = BOSS02(objw)->hit_klo_len;
    klo_range = BOSS02(objw)->hit_klo_range;
    if (htHitCheckPntLineRetVec(pnt, objw->posi, vec, klo_len, klo_range, ret)) {
        GetMichiVec(&klo->rtw, muki);
        sceVu0Normalize(muki, muki);
        if (sceVu0InnerProduct(muki, ret) < 0.0f)
            klo->hitram |= 2;
        else
            klo->hitram |= 1;
    }
    if (htHitCheckBalloonCmnA(objw->posi, vec, weak_len, weak_range, 50.0f) != NULL)
        return 1;
    obj = htHitCheckBalloonCmn6(objw->posi, vec, klo_len, klo_range);
    if (obj != NULL) {
        // As in htHitCheckRolling2, all three differences use the balloon's X coordinate.
        tmp[0] = obj->posi[0] - objw->posi[0];
        tmp[1] = obj->posi[0] - objw->posi[1];
        tmp[2] = obj->posi[0] - objw->posi[2];
        sceVu0Normalize(tmp, tmp);
        ((ZAKO_WORK *)obj->work)->flag2 |= 2;
        obj->spd[0] *= -2.0f;
        obj->spd[1] *= -2.0f;
        obj->spd[1] -= 3.0f;
        obj->spd[2] *= -2.0f;
        abSetEbWaveA(obj->posi, 1.0f);
        return 4;
    }
    return 0;
}

static s32 htHitCheckRolling2(OBJWORK *objw, f32 range, f32 height, f32 offset) {
    s32 index = 0;
    OBJWORK *obj;
    f32 x, y, z;
    sceVu0FVECTOR pos, vec, tmp;
    OBJWORK *klo;
    s32 dist;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            pos[0] = objw->posi[0];
            pos[1] = 0.0f;
            pos[2] = objw->posi[2];
            sceVu0Normalize(vec, pos);
            vec[0] *= offset;
            vec[2] *= offset;
            x = obj->posi[0] - (objw->posi[0] + vec[0]);
            y = obj->posi[1] - (objw->posi[1] - height);
            z = obj->posi[2] - (objw->posi[2] + vec[2]);
            pos[0] = x;
            pos[1] = 0.0f;
            pos[2] = z;
            sceVu0Normalize(BOSS02(objw)->teki_vec, pos);
            if (x * x + y * y + z * z > range * range)
                continue;

            tmp[0] = objw->posi[0];
            tmp[1] = 0.0f;
            tmp[2] = objw->posi[2];
            sceVu0Normalize(pos, tmp);
            tmp[0] = obj->spd[0];
            tmp[1] = 0.0f;
            tmp[2] = obj->spd[2];
            sceVu0Normalize(vec, tmp);
            if (pos[0] * vec[0] + pos[2] * vec[2] > 0.8f) {
                dist = GetMichinori(&objw->rtw);
                klo = GameGbl.klonoa;
                dist -= GetMichinori(&klo->rtw);
                if (dist < 0)
                    dist += BOSS02(objw)->rt_leng;
                if (dist >= BOSS02(objw)->rt_leng / 4 && dist <= BOSS02(objw)->rt_leng * 3 / 4) {
                    InitObjWork(obj);
                    return 1;
                }
            }

            ((ZAKO_WORK *)obj->work)->flag2 |= 2;
            // Retail uses the X component for all three axes.
            obj->spd[0] = BOSS02(objw)->teki_vec[0] * 8.0f;
            obj->spd[1] = BOSS02(objw)->teki_vec[0] * 8.0f;
            obj->spd[2] = BOSS02(objw)->teki_vec[0] * 8.0f;
            htSoundSEKeyOn(0x1401406A00601, objw->posi, 0, NULL);
        }
    }
    return 0;
}

static s32 htHitCheckCrushMyu(OBJWORK *objw, f32 range) {
    s32 next = 0;
    s32 dist;
    OBJWORK *teki;

    while ((teki = OkGetOBJWORKD(3, 0x800, next, &next)) != NULL) {
        dist = GetMichinori(&objw->rtw) - GetMichinori(&teki->rtw);
        if (dist < 0)
            dist += BOSS02(objw)->rt_leng;
        if (dist > range && dist < BOSS02(objw)->rt_leng - range)
            continue;
        htSoundSEKeyOn(0x4B04B000A10007, teki->posi, 0, NULL);
        OkInitBalloonHitDead(teki, teki->work);
    }
    return 0;
}

void htCheckNearMyu(OBJWORK *objw, f32 range) {
    s32 index = 0;
    OBJWORK *myu;
    f32 x, y, z;

    while ((myu = OkGetOBJWORKD(3, 0x800, index, &index)) != NULL) {
        x = myu->posi[0] - objw->posi[0];
        y = myu->posi[1] - objw->posi[1];
        z = myu->posi[2] - objw->posi[2];
        if (x * x + y * y + z * z < range * range)
            OkSetZStatus(myu, 2);
    }
}

static void htBoss02SetRollingRotInit(OBJWORK *objw) {
    f32 rot;
    f32 step;

    {
        s32 mcn = GetMichinori(&objw->rtw);
        htBoss02Data *boss = BOSS02(objw);

        objw->rot[1] = 2.0f * M_PIf - (2.0f * M_PIf) * mcn / boss->rt_leng;
    }
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;

    rot = objw->rot[2];
    if (rot < 0.0f)
        rot += 2.0f * M_PIf;
    step = (M_PI_2f - rot) / 16.0f;
    if (step < 0.0f)
        step = -step;
    objw->rot[2] += step;
    if (objw->rot[2] < -M_PIf)
        objw->rot[2] += 2.0f * M_PIf;
    else if (objw->rot[2] > M_PIf)
        objw->rot[2] -= 2.0f * M_PIf;
}

static void htBoss02SetRollingRot(OBJWORK *objw, f32 step) {
    if (BOSS02(objw)->walk_spd > 0)
        objw->rot[0] -= step;
    else
        objw->rot[0] += step;
    if (objw->rot[0] < -M_PIf)
        objw->rot[0] += 2.0f * M_PIf;
    else if (objw->rot[0] > M_PIf)
        objw->rot[0] -= 2.0f * M_PIf;

    {
        s32 mcn = GetMichinori(&objw->rtw);
        htBoss02Data *boss = BOSS02(objw);

        objw->rot[1] = 2.0f * M_PIf - (2.0f * M_PIf) * mcn / boss->rt_leng;
    }
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;
    objw->rot[2] = M_PI_2f;
}

static s32 htCheckHitFlag(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;

    // Retail leaves the return value undefined for other objects.
    if (objw->stat1 == 1) {
        if (BOSS02(objw)->hit_flg == 2) {
            BOSS02(objw)->hit_flg = 0;
            BOSS02(objw)->walk_spd = 0;
            objw->bun0 = 22;
            if (BOSS02(objw)->flg_bunsin != 0) {
                for (i = 0; i < 3; i++) {
                    bun = BOSS02(objw)->bunsin[i];
                    if (bun != NULL) {
                        BOSS02(bun)->walk_spd = 0;
                        bun->bun0 = 10;
                    }
                }
            }
            return 1;
        }
        return 0;
    }
}

static void htBoss02BunsinControl(s32 mode, OBJWORK *objw) {
    if (mode == 0) {
        if (objw != NULL)
            BOSS02(objw)->fall_g = 0.07f;
    } else if (mode == 1) {
        if (objw != NULL)
            BOSS02(objw)->fall_g = 0.07f * 3.0f;
    } else if (mode == 2) {
        objw->bun1 = 23;
    }
}

static f32 htRevisedPosition(OBJWORK *objw, f32 offset) {
    sceVu0FVECTOR pos, vec, dir;

    MichiPosi(&objw->rtw, pos);
    vec[0] = pos[0];
    vec[1] = 0.0f;
    vec[2] = pos[2];
    sceVu0Normalize(dir, vec);
    dir[0] *= offset;
    dir[2] *= offset;
    objw->posi[0] = pos[0] - dir[0];
    objw->posi[2] = pos[2] - dir[2];
    return pos[1];
}

static void htBoss02Inhole(OBJWORK *objw, f32 speed) {
    s32 index = 0;
    sceVu0FVECTOR dir, vec;
    OBJWORK *obj;

    while ((obj = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (obj->bun0 == 5 || obj->bun0 == 7) {
            vec[0] = objw->posi[0] - obj->posi[0];
            vec[1] = objw->posi[1] - obj->posi[1];
            vec[2] = objw->posi[2] - obj->posi[2];
            sceVu0Normalize(dir, vec);
            obj->posi[0] += speed * dir[0];
            obj->posi[1] += speed * dir[1];
            obj->posi[2] += speed * dir[2];
        }
    }
}

static void htBoss02CheckBoss(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htHitCheck(objw, 50.0f, 30.0f, 0.0f)) {
        objw->bun0 = 14;
        if (BOSS02(objw)->flg_bunsin != 0) {
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[0]);
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[1]);
            htBoss02BunsinControl(1, BOSS02(objw)->bunsin[2]);
        }
    }

    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 30.0f;
    if (htHitCheckBalloonCmnC(pos, 40.0f))
        OkBalloonDieM();
}

static void htBoss02CheckBunsinHitFlag(OBJWORK *objw) {
    if (BOSS02(objw)->hit_flg == 2) {
        BOSS02(objw)->fall_g = 0.07f;
        if (BOSS02(objw)->flg_bunsin != 0) {
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[0]);
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[1]);
            htBoss02BunsinControl(0, BOSS02(objw)->bunsin[2]);
        }
        return;
    }
}

static void htBoss02BunsinHitCheck(OBJWORK *objw) {
    OBJWORK *boss;

    if (htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f)) {
        boss = BOSS02(objw)->bunsin[0];
        BOSS02(boss)->hit_flg = 2;
        BOSS02(boss)->heart_chk++;
    }
}

static void htDelBoss02(OBJWORK *objw) {
    EraseSfxObject(BOSS02(objw)->sfx_boss);
    EraseSfxObject(BOSS02(objw)->sfx_boss_armor);
    EraseSfxObject(BOSS02(objw)->sfx_armor);
    EraseSfxObject(BOSS02(objw)->sfx_armor_no);
    EraseSfxObject(BOSS02(objw)->sfx_anchor);
    EraseSfxObject(BOSS02(objw)->sfx_chain);
    htDeleteObjwork(objw);
}

void htSetBoss02(void) {
    s32 length;
    OBJWORK *objw = htGetObjworkMem(0x1000);

    if (objw == NULL)
        return;

    BOSS02(objw)->sfx_boss = GetSfxObjectData(927);
    SetObjClipFlag(BOSS02(objw)->sfx_boss, 0);
    SetActIp(BOSS02(objw)->sfx_boss, 1);
    BOSS02(objw)->sfx_boss_armor = GetSfxObjectData(928);
    SetObjClipFlag(BOSS02(objw)->sfx_boss_armor, 0);
    SetActIp(BOSS02(objw)->sfx_boss_armor, 1);
    BOSS02(objw)->sfx_armor = GetSfxObjectData(933);
    SetObjClipFlag(BOSS02(objw)->sfx_armor, 0);
    SetActIp(BOSS02(objw)->sfx_armor, 1);
    BOSS02(objw)->sfx_armor_no = GetSfxObjectData(929);
    SetObjClipFlag(BOSS02(objw)->sfx_armor_no, 0);
    SetActIp(BOSS02(objw)->sfx_armor_no, 1);

    objw->stat0 = 7;
    objw->stat1 = 1;
    objw->bun0 = 1;
    ht_g_boss->f_momet = kzCheckGenju();
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
    length = GetRouteLength(objw->rtw.rtp);
    length <<= 12;
    BOSS02(objw)->rt_leng = length;
    BOSS02(objw)->weak_clut_st = 0.0f;
    BOSS02(objw)->weak_clut = 0.0f;
    BOSS02(objw)->hit_weak_len = 100.0f;
    BOSS02(objw)->hit_weak_range = 100.0f;
    BOSS02(objw)->hit_klo_len = 200.0f;
    BOSS02(objw)->hit_klo_range = 200.0f;
    BOSS02(objw)->rolling_spd[0] = 0x3800;
    BOSS02(objw)->rolling_spd[1] = 0x4800;
    BOSS02(objw)->rolling_spd[2] = 0x6000;
    BOSS02(objw)->rolling_spd[3] = 0x9000;
    BOSS02(objw)->rolling_spd[4] = 0xC000;
    BOSS02(objw)->rolling_spd[5] = 0xF000;
    BOSS02(objw)->rolling_spd[6] = 0x13000;
    BOSS02(objw)->rolling_spd[7] = 0x16000;
    BOSS02(objw)->wave_prob[0] = 0;
    BOSS02(objw)->wave_prob[1] = 4;
    BOSS02(objw)->wave_prob[2] = 6;
    BOSS02(objw)->wave_prob[3] = 8;
    BOSS02(objw)->myu_crush = 1;
    BOSS02(objw)->fall_g = 0.07f;
    BOSS02(objw)->hit_damage = 0;
    BOSS02(objw)->hit_2nd = 7;
    BOSS02(objw)->hit_max = 10;
    htRestartBossLoad(objw, &BOSS02(objw)->hit_damage);
    BOSS02(objw)->cam_now = 100;
    BOSS02(objw)->taka_eff = htSetTakaEffect();
    BOSS02(objw)->deb_korogari_len = 0x70000;
    BOSS02(objw)->heart_chk = 0;
    BOSS02(objw)->fl_jigen[0] = 0;
    BOSS02(objw)->fl_jigen[1] = 0;
    BOSS02(objw)->fl_jigen[2] = 0;
    BOSS02(objw)->fl_jigen[3] = 0;
    BOSS02(objw)->voice.count = 3;
    BOSS02(objw)->voice.inter = 20;
    BOSS02(objw)->voice.d_pitch = 200;
    BOSS02(objw)->voice.d_vol = -0.2f;
}

static void htBoss02InitWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss02InitWait(OBJWORK *objw) {
    htSetDamagePara(ht_g_boss, BOSS02(objw)->hit_damage, BOSS02(objw)->hit_max, BOSS02(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS02(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    objw->bun0++;
}

static void htBoss02Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun1 = 0;
    objw->draw = htDrawBoss02;
    objw->reg0 = 0;
    BOSS02(objw)->flg_bunsin = 0;
    BOSS02(objw)->bunsin[0] = NULL;
    BOSS02(objw)->bunsin[1] = NULL;
    BOSS02(objw)->bunsin[2] = NULL;
    BOSS02(objw)->hit_flg = 0;
    objw->spd[1] = 0.0f;
    BOSS02(objw)->n_rolling = 0;
    objw->reg0 = 200;
    BOSS02(objw)->mot_num = 9;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    objw->posi[0] = 0.0f;
    objw->posi[1] = 0.0f;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height = -pos[1];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->cam_set = 0;
    objw->bun0++;
}

static void htBoss02RocketWait(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0++;
        objw->spd[1] = 8.0f;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        BOSS02(objw)->cam_set = 3;
        htSoundDelayKeyON(0x4B04B004A0DA08, objw->posi, 0, &BOSS02(objw)->voice);
        htSoundSEKeyOn(0x4B04B000A0DB04, objw->posi, 0, NULL);
    }
}

static void htBoss02Rocket(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (objw->posi[1] < -400.0f) {
        objw->bun0++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        objw->reg0 = 60;
    }
    objw->rot[1] = htRotateRot(objw->rot[1], M_PIf / 100.0f);
    htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f);
}

static void htBoss02RocketStop(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss02CreateDummy(OBJWORK *objw) {
    s32 now, rt_leng, set_leng;
    f32 inter;
    sceVu0FVECTOR pos;
    OBJWORK *bun;

    rt_leng = BOSS02(objw)->rt_leng;
    now = (htGetRand() & 31) * rt_leng / 32;
    SetMichinori(&objw->rtw, now);
    MichiPosi(&objw->rtw, pos);

    set_leng = now + rt_leng / 2;
    if (set_leng > rt_leng)
        set_leng -= rt_leng;
    bun = htBoss02BunsinSet(objw, set_leng);
    if (bun != NULL)
        BOSS02(objw)->bunsin[0] = bun;

    set_leng = now + rt_leng / 4;
    if (set_leng > rt_leng)
        set_leng -= rt_leng;
    bun = htBoss02BunsinSet(objw, set_leng);
    if (bun != NULL)
        BOSS02(objw)->bunsin[1] = bun;

    set_leng = now + rt_leng * 3 / 4;
    if (set_leng > rt_leng)
        set_leng -= rt_leng;
    bun = htBoss02BunsinSet(objw, set_leng);
    if (bun != NULL)
        BOSS02(objw)->bunsin[2] = bun;

    BOSS02(objw)->flg_bunsin = 3;
    BOSS02(objw)->mot_num = 11;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    objw->spd[1] = 3.0f;
    objw->reg0 = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
    inter = 1.0f / objw->reg0;
    objw->spd[0] = (pos[0] - objw->posi[0]) * inter;
    objw->spd[2] = (pos[2] - objw->posi[2]) * inter;
    objw->freg4 = M_PIf / 60.0f;
    htSoundDelayKeyON(0x4B04B004A0DA09, objw->posi, 0, &BOSS02(objw)->voice);
    htSoundSEKeyOn(0x4B04B004A0DB01, objw->posi, 0, NULL);
    objw->bun0++;
}

static void htBoss02SetDummy(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    objw->rot[1] = htRotateRot(objw->rot[1], objw->freg4);
}

static void htBoss02SetDummy2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]) < 54) {
        objw->bun0++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    objw->rot[1] = htRotateRot(objw->rot[1], objw->freg4);
}

static void htBoss02SetDummyEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun0++;
        objw->spd[1] = 0.0f;
        BOSS02(objw)->jump_v0 = 4.5f;
        BOSS02(objw)->now_height = 0.0f;
        MichiPosi(&objw->rtw, pos);
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->posi[2] = pos[2];
        htSoundSEKeyOn(0x4B04B00CA0DB0A, objw->posi, 0, NULL);
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        if (objw->stat1 == 1)
            htCallAbEffectSmokeCirc(objw, pos, 10, -0.5f, 1.5f, 60, 2.0f);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    objw->rot[1] = htRotateRot(objw->rot[1], objw->freg4);
}

static void htBoss02SetDummyEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0++;
        BOSS02(objw)->mot_num = 2;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02MainInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun0++;
    objw->bun1 = 1;
    objw->spd[1] = 0.0f;
    BOSS02(objw)->jump_v0 = 4.5f;
    BOSS02(objw)->now_height = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
    BOSS02(objw)->mot_num = 2;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->fl_jigen[0] = 1;
    BOSS02(objw)->fl_jigen[1] = 1;
    BOSS02(objw)->fl_jigen[2] = 0;
    BOSS02(objw)->fl_jigen[3] = 0;
}

static void htBoss02Main(OBJWORK *objw) {
    htBoss02Sub(objw);
    htBoss02CheckBunsinHitFlag(objw);
    htBoss02CheckBoss(objw);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    if (BOSS02(objw)->heart_chk >= 3 && BOSS02(objw)->heart_flg == 0 && (htGetRand() & 1)) {
        BOSS02(objw)->heart_flg = 1;
        BOSS02(objw)->heart_chk = 0;
        htSetItem();
    }
}

static void htBoss02InitHit(OBJWORK *objw) {
    s32 i, sign, num;
    OBJWORK *bun, *klo;
    f32 inner;
    sceVu0FVECTOR pos, tmp, vec, muki;

    objw->bun0++;
    abSetBosshitA(objw->posi);
    htSoundLeptioDamage(objw);
    htSoundSEKeyOn(0xC80C805A0DB0E, objw->posi, 0, NULL);
    if (BOSS02(objw)->n_rolling == 0) {
        BOSS02(objw)->mot_num = 7;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    } else {
        BOSS02(objw)->mot_num = 15;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    BOSS02(objw)->num_bound = 0;
    BOSS02(objw)->n_rolling++;
    objw->spd[1] = 4.0f;
    BOSS02(objw)->fall_g = 0.28f;
    BOSS02(objw)->walk_total = 0;
    BOSS02(objw)->hit_damage++;
    objw->freg7 = 50.0f;
    if (BOSS02(objw)->hit_damage >= BOSS02(objw)->hit_2nd) {
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            if (bun != NULL) {
                bun->bun0 = 8;
                bun->bun1 = 0;
                BOSS02(objw)->bunsin[i] = NULL;
                BOSS02(objw)->flg_bunsin--;
            }
        }
        BOSS02(objw)->cam_set = 8;
    } else {
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 5, BOSS02(objw)->cam_pre_klo_spd);
    }

    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(vec, tmp);
    GetMichiVec(&objw->rtw, muki);
    inner = muki[0] * vec[0] + muki[1] * vec[1] + muki[2] * vec[2];
    sign = inner > 0.0f ? -1 : 1;
    num = BOSS02(objw)->n_rolling;
    BOSS02(objw)->walk_spd = BOSS02(objw)->rolling_spd[num - 1] * 3 / 4 * sign;
    MichiPosi(&objw->rtw, pos);
    objw->reg0 = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
}

static void htBoss02BurstHit(OBJWORK *objw) {
    s32 speed;

    htBoss02SetRollingRotInit(objw);
    speed = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, speed);
    speed = abs(speed);
    BOSS02(objw)->walk_total += speed;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    if (BOSS02(objw)->hit_damage >= BOSS02(objw)->hit_2nd) {
        objw->freg7 += 3.0f;
        if (objw->posi[1] > -50.0f)
            objw->bun0++;
    } else if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun0++;
        BOSS02(objw)->now_height = 0.0f;
    }
    objw->posi[1] = htRevisedPosition(objw, objw->freg7) - 30.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 5, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02RollingInit(OBJWORK *objw) {
    s32 num, sign;
    sceVu0FVECTOR pos;
    f32 x, z;

    BOSS02(objw)->fall_g = 0.07f;
    objw->spd[1] = 5.0f / (BOSS02(objw)->num_bound + 2.0f);
    BOSS02(objw)->mot_num = 8;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    num = BOSS02(objw)->n_rolling;
    sign = BOSS02(objw)->walk_spd > 0 ? 1 : -1;
    BOSS02(objw)->walk_spd = BOSS02(objw)->rolling_spd[num - 1];
    BOSS02(objw)->walk_spd *= sign;
    if (BOSS02(objw)->hit_damage >= BOSS02(objw)->hit_2nd) {
        objw->bun0++;
        objw->freg5 = BOSS02(objw)->now_height;
        BOSS02(objw)->walk_spd += BOSS02(objw)->walk_spd;
        MichiPosi(&objw->rtw, pos);
        x = pos[0];
        z = pos[2];
        objw->freg6 = sqrt(x * x + z * z);
        BOSS02(objw)->cam_set = 9;
    }
    {
        sceVu0FVECTOR pos;

        MichiPosi(&objw->rtw, pos);
        htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 1.5f, 60, 2.0f);
    }
    BOSS02(objw)->rt_se_walk = 0;
    BOSS02(objw)->se_flg_brake = 0;
    objw->reg0 = 0;
    objw->bun0++;
}

static void htBoss02Rolling(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 rt_leng = BOSS02(objw)->rt_leng;
    s32 spd;

    objw->reg0++;
    if (BOSS02(objw)->num_bound < 10 && BOSS02(objw)->n_rolling == 1) {
        if (BOSS02(objw)->now_height < 0.0f) {
            objw->spd[1] -= BOSS02(objw)->fall_g;
        } else {
                BOSS02(objw)->now_height = 0.0f;
            objw->spd[1] = 5.0f / (BOSS02(objw)->num_bound + 2.0f);
            BOSS02(objw)->num_bound++;
            htSoundSEKeyOn(0xC80C802A0DB00, objw->posi, 0, NULL);
            MichiPosi(&objw->rtw, pos);
            htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 1.5f, 60, 2.0f);
        }
        BOSS02(objw)->now_height -= objw->spd[1];
    } else {
        BOSS02(objw)->now_height = 0.0f;
        if (objw->reg0 % 8 == 0) {
                MichiPosi(&objw->rtw, pos);
            htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 1.5f, 60, 1.0f);
        }
        if (BOSS02(objw)->rt_se_walk > BOSS02(objw)->deb_korogari_len) {
            BOSS02(objw)->rt_se_walk = 0;
            htSoundSEKeyOn(0x4B04B000A0DB09, objw->posi, 0, NULL);
        }
    }
    if (BOSS02(objw)->walk_total > rt_leng * 2) {
        if (BOSS02(objw)->se_flg_brake == 0) {
            htSoundSEKeyOn(0x4B04B000A0DB02, objw->posi, 0, NULL);
            BOSS02(objw)->se_flg_brake = 1;
        }
        BOSS02(objw)->walk_spd -= BOSS02(objw)->walk_spd / 20;
        objw->rot[0] = -M_PI_2f;
    }
    spd = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, spd);
    spd = abs(spd);
    BOSS02(objw)->walk_total += spd;
    BOSS02(objw)->rt_se_walk += spd;
    objw->posi[1] = htRevisedPosition(objw, objw->freg7) - 30.0f + BOSS02(objw)->now_height;
    htBoss02SetRollingRot(objw, M_PIf / 50.0f);
    if (spd < 256)
        objw->bun0 = 19;
    if (htHitCheck(objw, 50.0f, 0.0f, objw->freg7))
        objw->bun0 = 14;
    htHitCheck3Klonoa(objw, 0x22000, 30.0f);
    htHitCheckBossAndBunsin(objw);
    htCheckNearMyu(objw, 150.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 5, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02Rolling3(OBJWORK *objw) {
    s32 spd;

    if (BOSS02(objw)->num_bound < 5 && BOSS02(objw)->n_rolling == 1) {
        if (BOSS02(objw)->now_height < objw->freg5) {
            objw->spd[1] -= BOSS02(objw)->fall_g;
        } else {
            BOSS02(objw)->now_height = objw->freg5;
            objw->spd[1] = 5.0f / (BOSS02(objw)->num_bound + 2.0f);
            BOSS02(objw)->num_bound++;
            htSoundSEKeyOn(0xC80C802A0DB00, objw->posi, 0, NULL);
            if (BOSS02(objw)->se_flg_brake == 0) {
                htSoundDelayKeyON(0x4B04B004A0DA0A, objw->posi, 0, &BOSS02(objw)->voice);
                BOSS02(objw)->se_flg_brake = 1;
            }
        }
        BOSS02(objw)->now_height -= objw->spd[1];
    } else {
        BOSS02(objw)->now_height = objw->freg5;
        if (BOSS02(objw)->rt_se_walk > BOSS02(objw)->deb_korogari_len) {
            BOSS02(objw)->rt_se_walk = 0;
            htSoundSEKeyOn(0x4B04B000A0DB09, objw->posi, 0, NULL);
        }
    }
    if (objw->freg6 - objw->freg7 < 5.0f) {
        BOSS02(objw)->walk_spd -= BOSS02(objw)->walk_spd / 20;
        objw->rot[0] = -M_PI_2f;
    }
    spd = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, spd);
    spd = abs(spd);
    BOSS02(objw)->walk_total += spd;
    BOSS02(objw)->rt_se_walk += spd;
    objw->posi[1] = htRevisedPosition(objw, objw->freg7) - 30.0f + BOSS02(objw)->now_height;
    htBoss02SetRollingRot(objw, M_PIf / 50.0f);
    if (spd < 256)
        objw->bun0 = 27;
    objw->freg7 += 0.3f;
    htHitCheckReflect(objw, 50.0f + objw->reg7, 0.0f, objw->freg7);
}

static void htBoss02InitStarting(OBJWORK *objw) {
    f32 div;
    sceVu0FVECTOR pos;

    div = (f32)GetMichinori(&objw->rtw) / BOSS02(objw)->rt_leng;
    div -= 0.25f;
    if (div < 1.0f)
        div++;
    if (div >= 0.0f && div < 0.5f)
        objw->rot[1] = -2.0f * div * M_PIf;
    else
        objw->rot[1] = 2.0f * (1.0f - div) * M_PIf;
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS02(objw)->n_rolling = 0;
    BOSS02(objw)->mot_num = 18;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1];
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    objw->bun0++;
}

static void htBoss02WaitStarting(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 frame, end;

    frame = (s32)GetActCnt(BOSS02(objw)->sfx_boss);
    end = (s32)GetActEndCnt(BOSS02(objw)->sfx_boss);
    if (frame == end - 51.0f) {
        htSoundDelayKeyON(0x4B04B004A0DA07, objw->posi, 0, &BOSS02(objw)->voice);
        objw->bun0++;
        MichiPosi(&objw->rtw, pos);
        objw->posi[1] = pos[1];
        BOSS02(objw)->now_height = 0.0f;
        BOSS02(objw)->tar_pos[0] = objw->posi[0];
        BOSS02(objw)->tar_pos[1] = 0.0f;
        BOSS02(objw)->tar_pos[2] = objw->posi[2];
        objw->spd[1] = 2.4f;
        BOSS02(objw)->fall_g = 0.14f;
        objw->reg0 = 51;
    }
    htBoss02CheckBoss(objw);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02MoveStarting(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] -= BOSS02(objw)->tar_pos[0] / objw->reg0;
    objw->posi[2] -= BOSS02(objw)->tar_pos[2] / objw->reg0;
    MichiPosi(&objw->rtw, pos);
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height;
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0 = 3;
        objw->posi[0] = 0.0f;
        objw->posi[1] = 0.0f;
        objw->posi[2] = 0.0f;
        objw->spd[1] = 0.0f;
        BOSS02(objw)->fall_g = 0.07f;
        BOSS02(objw)->now_height = 0.0f;
    }
}

static void htBoss02ClownInit(OBJWORK *objw) {
    sceVu0FVECTOR pos, tmp;
    OBJWORK *klo;

    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    BOSS02(objw)->mot_num = 23;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    objw->bun0++;
    objw->bun1 = 6;
    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(objw->muki, tmp);
    objw->freg7 = atan2f(-objw->muki[0], -objw->muki[2]);
    htSoundDelayKeyON(0x4B04B004A0DA06, objw->posi, 0, &BOSS02(objw)->voice);
}

static void htBoss02Clown(OBJWORK *objw) {
    htBoss02Sub(objw);
    BOSS02(objw)->weak_clut_st = htRotateRot(BOSS02(objw)->weak_clut_st, M_PIf / 20.0f);
    BOSS02(objw)->weak_clut = (sinf(BOSS02(objw)->weak_clut_st) + 1.0f) * 0.5f;
    if (htHitCheck(objw, 50.0f, 30.0f, 0.0f)) {
        BOSS02(objw)->weak_clut_st = 0.0f;
        BOSS02(objw)->weak_clut = 0.0f;
        objw->bun0 = 14;
        if (BOSS02(objw)->flg_bunsin != 0) {
            htBoss02BunsinControl(2, BOSS02(objw)->bunsin[0]);
            htBoss02BunsinControl(2, BOSS02(objw)->bunsin[1]);
            htBoss02BunsinControl(2, BOSS02(objw)->bunsin[2]);
        }
    }
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
}

static void htBoss02ClownWait(OBJWORK *objw) {
}

static void htBoss02ShuffleInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 i, sign;
    OBJWORK *bun;

    BOSS02(objw)->weak_clut_st = 0.0f;
    BOSS02(objw)->weak_clut = 0.0f;
    BOSS02(objw)->heart_flg = 0;
    objw->bun0++;
    objw->bun1 = 29;
    BOSS02(objw)->mot_num = 31;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    sign = htGetRand() % 2 == 0 ? -1 : 1;
    BOSS02(objw)->walk_spd = sign * ((htGetRand() % 5 + 2) << 13);
    objw->reg0 = 180;
    if (BOSS02(objw)->flg_bunsin != 0) {
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            bun->reg0 = objw->reg0;
            BOSS02(bun)->walk_spd = BOSS02(objw)->walk_spd;
        }
    }
    BOSS02(objw)->cam_set = 4;
    htSoundDelayKeyON(0xC80C804A0DA0B, objw->posi, 0, &BOSS02(objw)->voice);
}

static void htBoss02Shuffle(OBJWORK *objw) {
    htBoss02Sub(objw);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
    htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f);
}

static void htBoss02FirstEndInit(OBJWORK *objw) {
    sceVu0FVECTOR pos, tmp;
    f32 div;
    OBJWORK *klo;

    objw->bun0++;
    div = (f32)GetMichinori(&objw->rtw) / BOSS02(objw)->rt_leng;
    div -= 0.25f;
    if (div < 1.0f)
        div++;
    if (div >= 0.0f && div < 0.5f)
        objw->rot[1] = -2.0f * div * M_PIf;
    else
        objw->rot[1] = 2.0f * (1.0f - div) * M_PIf;
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = 0.0f;
    objw->posi[2] = 0.0f;
    BOSS02(objw)->fall_g = 0.07f;
    objw->spd[1] = 5.2f;
    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(objw->muki, tmp);
    objw->freg7 = atan2f(-objw->muki[0], -objw->muki[2]);
    BOSS02(objw)->mot_num = 18;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    htSoundDelayKeyON(0x4B04B004A0DA08, objw->posi, 0, &BOSS02(objw)->voice);
}

static void htBoss02FirstEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height - 30.0f;
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0 = 29;
        BOSS02(objw)->fall_g = 0.07f;
        BOSS02(objw)->now_height = 0.0f;
        BOSS02(objw)->mot_num = 32;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02Init2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    hrRestartBossSave(objw, BOSS02(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    BOSS02(objw)->hit_damage = BOSS02(objw)->hit_2nd;
    objw->bun0++;
    objw->bun1 = 0;
    objw->draw = htDrawBoss02;
    objw->reg0 = 0;
    BOSS02(objw)->b2_bunri = 0;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = 0.0f;
    objw->posi[1] = pos[1] - 120.0f;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS02(objw)->now_height = 0.0f;
    objw->spd[1] = 0.0f;
    BOSS02(objw)->fall_g = 0.07f;
    BOSS02(objw)->walk_spd = 0;
    BOSS02(objw)->jump_v0 = 0.0f;
    BOSS02(objw)->mot_num = 32;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->cam_set = 10;
    BOSS02(objw)->fl_jigen[0] = 0;
    BOSS02(objw)->fl_jigen[1] = 0;
    BOSS02(objw)->fl_jigen[2] = 0;
    BOSS02(objw)->fl_jigen[3] = 0;
    OkBalloonDie();
    htDeleteZakoCmn();
}

void htBoss02ComeonArmorWait(OBJWORK *objw) {
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
    if (GetActCnt(BOSS02(objw)->sfx_boss) == 150.0f)
        objw->bun0++;
}

void htBoss02ComeonArmorInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    BOSS02(objw)->b2_bunri = 4;
    objw->draw = htBoss02DrawArmor;
    BOSS02(objw)->jump_v0 = 0.0f;
    BOSS02(objw)->now_height = -300.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = 0.0f;
    objw->posi[1] = pos[1] - 120.0f + BOSS02(objw)->now_height;
    objw->posi[2] = 0.0f;
    BOSS02(objw)->b2_pos[0] = 0.0f;
    BOSS02(objw)->b2_pos[1] = pos[1] - 120.0f;
    BOSS02(objw)->b2_pos[2] = 0.0f;
    BOSS02(objw)->b2_rot[0] = objw->rot[0];
    BOSS02(objw)->b2_rot[1] = objw->rot[1];
    BOSS02(objw)->b2_rot[2] = objw->rot[2];
    objw->bun0++;
    htSoundDelayKeyON(0x4B04B004A0DA09, objw->posi, 0, &BOSS02(objw)->voice);
}

void htBoss02ComeonArmor(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS02(objw)->walk_spd);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    if (BOSS02(objw)->now_height > 0.0f) {
        BOSS02(objw)->now_height = 0.0f;
        objw->spd[1] = 0.0f;
        objw->reg0 = 5;
        objw->bun0++;
    }
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 120.0f + BOSS02(objw)->now_height;
}

void htBoss02ComeonArmorEnd(OBJWORK *objw) {
    objw->bun0++;
    BOSS02(objw)->b2_bunri = 2;
    BOSS02(objw)->mot_num = 24;
    SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
}

void htBoss02ComeonArmorEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0++;
        BOSS02(objw)->mot_num++;
        SetActIp(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOn(0xFFFFFFFF84A0DB06, objw->posi, 0, NULL);
    }
}

void htBoss02ComeonArmorEnd3(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0 = 43;
        objw->freg7 = 0.0f;
        BOSS02(objw)->cam_set = 11;
    }
}

void htBoss02Main2Select(OBJWORK *objw) {
    s32 dist, index;
    OBJWORK *klo;

    if (BOSS02(objw)->num_bound == 0) {
        dist = GetMichinori(&objw->rtw);
        klo = GameGbl.klonoa;
        dist -= GetMichinori(&klo->rtw);
        if (dist < 0)
            dist += BOSS02(objw)->rt_leng;
        if (dist > BOSS02(objw)->rt_leng / 2)
            dist -= BOSS02(objw)->rt_leng;
        dist = abs(dist);
        index = dist / (BOSS02(objw)->rt_leng / 8);
        if (htGetRand() % 10 < BOSS02(objw)->wave_prob[index]) {
            objw->bun0 = 53;
            BOSS02(objw)->num_bound = 1;
        } else {
            objw->bun0 = 37;
        }
    } else {
        objw->bun0 = 37;
    }
}

void htBoss02Main2Init(OBJWORK *objw) {
    s32 sign, dist;
    sceVu0FVECTOR pos;
    OBJWORK *klo = GameGbl.klonoa;

    BOSS02(objw)->b2_bunri = 2;
    objw->bun0++;
    objw->bun1 = 41;
    objw->spd[1] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    dist = GetMichinori(&objw->rtw) - GetMichinori(&klo->rtw);
    if (dist < 0)
        dist += BOSS02(objw)->rt_leng;
    BOSS02(objw)->num_bound = 0;
    BOSS02(objw)->jump_v0 = 4.5f;
    BOSS02(objw)->now_height = 0.0f;
    if (htGetRand() % 10 < 7) {
        sign = dist > BOSS02(objw)->rt_leng / 2 ? 1 : -1;
    } else {
        sign = htGetRand() % 30;
        if (sign > 20)
            sign = -1;
        else
            sign = 1;
    }
    BOSS02(objw)->walk_spd = sign * 4096;
    objw->freg7 = sign * M_PIf / 30.0f;
    if (sign < 0)
        BOSS02(objw)->mot_num = 14;
    else
        BOSS02(objw)->mot_num = 4;
    SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
    BOSS02(objw)->fl_jigen[0] = 1;
    BOSS02(objw)->fl_jigen[1] = 1;
    BOSS02(objw)->fl_jigen[2] = 1;
    BOSS02(objw)->fl_jigen[3] = 1;
    htBoss02CalcColPosSet(objw);
    objw->dreff = htDrawEffBoss02Armor;
}

void htBoss02Main2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02Sub(objw);
    if (objw->bun1 > 43 && objw->bun1 < 50) {
        htHitCheckReflect(objw, 80.0f, 65.0f, 0.0f);
        htHitCheck2Klonoa(objw, 180.0f);
    } else {
        if (htHitCheckReflect(objw, 80.0f, 65.0f, 0.0f)) {
            BOSS02(objw)->b2_bunri = 0;
            objw->bun0 = 39;
            htSoundSEKeyOFF(&BOSS02(objw)->se_jump_atk);
        }
        htHitCheck2Klonoa(objw, 80.0f);
    }
    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 30.0f;
    if (htHitCheckBalloonCmnC(pos, 50.0f))
        OkBalloonDieM();
    htBoss02CalcColPos(objw);
}

static void htBoss02InitHit2(OBJWORK *objw) {
    s32 sign;
    f32 inner;
    OBJWORK *klo;
    sceVu0FVECTOR pos, tmp, vec, muki;

    objw->bun0++;
    htSoundLeptioDamage(objw);
    htSoundSEKeyOn(0x1401406A00601, objw->posi, 0, NULL);
    objw->spd[1] = 5.0f;
    BOSS02(objw)->fall_g = 0.14f;
    BOSS02(objw)->num_bound = 0;
    BOSS02(objw)->walk_total = 0;
    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(vec, tmp);
    GetMichiVec(&objw->rtw, muki);
    inner = muki[0] * vec[0] + muki[1] * vec[1] + muki[2] * vec[2];
    sign = inner > 0.0f ? -1 : 1;
    BOSS02(objw)->walk_spd = sign * 4096;
    MichiPosi(&objw->rtw, pos);
    objw->reg0 = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
    objw->freg0 = 0.0f;
    objw->freg1 = 90.0f / objw->reg0;
    BOSS02(objw)->mot_num = 8;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->heart_flg = 0;
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 19, BOSS02(objw)->cam_pre_klo_spd);
    abSetEbWaveA(objw->posi, 1.0f);
}

static void htBoss02BurstHit2(OBJWORK *objw) {
    s32 speed;
    sceVu0FVECTOR pos;
    f32 y;

    htBoss02SetRollingRotInit(objw);
    speed = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, speed);
    speed = abs(speed);
    BOSS02(objw)->walk_total += speed;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    MichiPosi(&objw->rtw, pos);
    if (BOSS02(objw)->now_height > 0.0f)
        objw->bun0++;
    y = htRevisedPosition(objw, 80.0f);
    objw->freg0 += objw->freg1;
    objw->posi[1] = y + BOSS02(objw)->now_height - objw->freg0;
    BOSS02(objw)->b2_pos[0] = pos[0];
    BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
    BOSS02(objw)->b2_pos[2] = pos[2];
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 19, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02Rolling2Leptio(OBJWORK *objw) {
    s32 rt_leng = BOSS02(objw)->rt_leng;
    f32 offset_y, offset;
    sceVu0FVECTOR muki, pos;

    objw->reg0++;
    if (BOSS02(objw)->mot_num == 8) {
        GetMichiVec(&objw->rtw, objw->muki);
        muki[0] = objw->muki[0];
        muki[1] = objw->muki[1];
        muki[2] = objw->muki[2];
        if (BOSS02(objw)->walk_spd < 0) {
            objw->muki[0] *= -1.0f;
            objw->muki[2] *= -1.0f;
        }
        BOSS02(objw)->b2_rot[1] = atan2f(-objw->muki[0], -objw->muki[2]);
        BOSS02(objw)->b2_rot[2] = 0.0f;
        BOSS02(objw)->b2_rot[0] += M_PIf / 40.0f;
        if (BOSS02(objw)->b2_rot[0] < -M_PIf)
            BOSS02(objw)->b2_rot[0] += 2.0f * M_PIf;
        else if (BOSS02(objw)->b2_rot[0] > M_PIf)
            BOSS02(objw)->b2_rot[0] -= 2.0f * M_PIf;

        offset_y = cosf(BOSS02(objw)->b2_rot[0]);
        offset_y *= 40.0f;
        offset = sinf(BOSS02(objw)->b2_rot[0]);
        if (BOSS02(objw)->walk_spd < 0)
            offset *= 40.0f;
        else
            offset *= -40.0f;
        muki[0] *= offset;
        muki[2] *= offset;
        MichiPosi(&objw->rtw, pos);
        BOSS02(objw)->b2_pos[0] = pos[0] + muki[0];
        BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 90.0f + offset_y;
        BOSS02(objw)->b2_pos[2] = pos[2] + muki[2];
        if (BOSS02(objw)->walk_total > rt_leng && BOSS02(objw)->b2_rot[0] < M_PIf / 30.0f &&
            BOSS02(objw)->b2_rot[0] > -M_PIf / 30.0f) {
            BOSS02(objw)->mot_num = 28;
            SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        }
    } else if (BOSS02(objw)->mot_num == 28) {
        if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
            BOSS02(objw)->mot_num = 29;
            SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        }
        // Retail still scales the uninitialised local at 0x0013DBF8 and 0x0013DC04.
        offset = sinf(BOSS02(objw)->b2_rot[0]);
        if (BOSS02(objw)->walk_spd < 0)
            offset *= 40.0f;
        else
            offset *= -40.0f;
        muki[0] *= offset;
        muki[2] *= offset;
        MichiPosi(&objw->rtw, pos);
        BOSS02(objw)->b2_pos[0] = pos[0];
        BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
        BOSS02(objw)->b2_pos[2] = pos[2];
    } else {
        MichiPosi(&objw->rtw, pos);
        BOSS02(objw)->b2_pos[0] = pos[0];
        BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
        BOSS02(objw)->b2_pos[2] = pos[2];
        GetMichiVec(&objw->rtw, objw->muki);
        if (BOSS02(objw)->walk_spd < 0) {
            objw->muki[0] *= -1.0f;
            objw->muki[2] *= -1.0f;
        }
        BOSS02(objw)->b2_rot[1] = atan2f(-objw->muki[0], -objw->muki[2]);
        BOSS02(objw)->b2_rot[0] = 0.0f;
        BOSS02(objw)->b2_rot[2] = 0.0f;
    }
}

static void htBoss02RollingInit2(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 sign;

    objw->bun0++;
    objw->bun1 = 52;
    objw->reg0 = 0;
    BOSS02(objw)->fall_g = 0.07f;
    objw->spd[1] = 5.0f / (BOSS02(objw)->num_bound + 2.0f);
    BOSS02(objw)->now_height = 0.0f;
    BOSS02(objw)->mot_num = 29;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    sign = BOSS02(objw)->walk_spd > 0 ? 1 : -1;
    BOSS02(objw)->walk_spd = 8192;
    BOSS02(objw)->walk_spd *= sign;
    BOSS02(objw)->mot_num = 8;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->mot_sub = 1;
    SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    BOSS02(objw)->rt_se_walk = 0;
    objw->freg0 = 0.0f;
    MichiPosi(&objw->rtw, pos);
    htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 3.0f, 60, 2.0f);
    BOSS02(objw)->se_flg_brake = 0;
}

static void htBoss02Rolling2(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 rt_leng = BOSS02(objw)->rt_leng;
    s32 spd;

    BOSS02(objw)->b2_bunri = 1;
    if (BOSS02(objw)->num_bound < 10) {
        if (BOSS02(objw)->now_height < 0.0f) {
            objw->spd[1] -= BOSS02(objw)->fall_g;
        } else {
            BOSS02(objw)->now_height = 0.0f;
            objw->spd[1] = 5.0f / (BOSS02(objw)->num_bound + 2.0f);
            BOSS02(objw)->num_bound++;
            htSoundSEKeyOn(0xC80C800A0DB0C, objw->posi, 0, NULL);
            MichiPosi(&objw->rtw, pos);
            htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 3.0f, 60, 2.0f);
        }
        BOSS02(objw)->now_height -= objw->spd[1];
        if (BOSS02(objw)->num_bound == 10)
            htSoundSEKeyOn(0xC80C801A0DB0D, objw->posi, 0, &BOSS02(objw)->se_rolling2);
    } else if (objw->reg0 % 12 == 0) {
        MichiPosi(&objw->rtw, pos);
        htCallAbEffectSmokeCirc(objw, pos, 5, -0.5f, 3.0f, 60, 1.0f);
    }

    spd = BOSS02(objw)->walk_spd;
    MichiMove(&objw->rtw, spd);
    spd = abs(spd);
    BOSS02(objw)->walk_total += spd;
    BOSS02(objw)->rt_se_walk += spd;
    objw->posi[1] = htRevisedPosition(objw, 80.0f) - 90.0f + BOSS02(objw)->now_height;
    htBoss02Rolling2Leptio(objw);
    if (BOSS02(objw)->walk_total > rt_leng + rt_leng / 2) {
        sceVu0FVECTOR vec;
        sceVu0FMATRIX mat;

        if (BOSS02(objw)->se_flg_brake == 0) {
            htSoundSEKeyOn(0x4B04B000A0DB02, objw->posi, 0, NULL);
            BOSS02(objw)->se_flg_brake = 1;
        }
        BOSS02(objw)->walk_spd -= BOSS02(objw)->walk_spd / 40;
        GetMichinori(&objw->rtw);
        MichiPosi(&objw->rtw, pos);
        sceVu0SubVector(vec, objw->posi, pos);
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, objw->freg0);
        htRotTrans(vec, mat, vec);
        pos[1] = objw->posi[1];
        objw->posi[0] = pos[0] + vec[0];
        objw->posi[2] = pos[2] + vec[2];
        htCalcRotTarget2(objw->posi, pos, objw->rot);
        objw->rot[2] = 0.0f;
        if (BOSS02(objw)->walk_spd > 0)
            objw->freg0 = htRotateRot(objw->freg0, -M_PIf / 20.0f);
        else
            objw->freg0 = htRotateRot(objw->freg0, M_PIf / 20.0f);
    } else {
        htBoss02SetRollingRot(objw, M_PIf / 100.0f);
    }

    if (spd < 2048) {
        objw->bun0 = 43;
        objw->freg7 = 40.0f;
        BOSS02(objw)->b2_bunri = 0;
        htSoundSEKeyOFF(&BOSS02(objw)->se_rolling2);
    }
    if (htHitCheckRolling2(objw, 110.0f, 0.0f, 60.0f)) {
        if (BOSS02(objw)->hit_damage >= BOSS02(objw)->hit_max - 1)
            objw->bun0 = 56;
        else
            objw->bun0 = 47;
        htSoundDelayKeyON(0x4B04B004A0DA04, objw->posi, 0, &BOSS02(objw)->voice);
        htSoundSEKeyOn(0xC80C805A0DB0E, objw->posi, 0, NULL);
        htSoundSEKeyOFF(&BOSS02(objw)->se_rolling2);
    }
    htHitCheck3Klonoa(objw, 0x50000, 80.0f);
    if (BOSS02(objw)->heart_flg == 0 && htHitCheck4Klonoa(objw, 0x30000, 50.0f, -120.0f) &&
        (htGetRand() & 1)) {
        BOSS02(objw)->heart_flg = 1;
        htSetItem();
    }
    if (BOSS02(objw)->myu_crush != 0)
        htHitCheckCrushMyu(objw, 327680.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 19, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02StandUpInit(OBJWORK *objw) {
    s32 rt_leng = BOSS02(objw)->rt_leng;
    s32 spd;
    sceVu0FVECTOR pos;

    objw->bun0++;
    spd = htGetRand() % rt_leng;
    MichiMove(&objw->rtw, spd);
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->tar_pos[0] = pos[0] - objw->posi[0];
    BOSS02(objw)->tar_pos[2] = pos[2] - objw->posi[2];
    BOSS02(objw)->now_height = objw->posi[1] - pos[1] + objw->freg7;
    objw->spd[1] = 7.0f + BOSS02(objw)->now_height / 100.0f;
    BOSS02(objw)->fall_g = 0.07f;
    objw->reg0 = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
    BOSS02(objw)->b2_bunri = 2;
    BOSS02(objw)->mot_num = 28;
    SetActIp(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    BOSS02(objw)->cam_set = 22;
    htSoundDelayKeyON(0x4B04B004A0DA02, objw->posi, 0, &BOSS02(objw)->voice);
}

static void htBoss02StandUp(OBJWORK *objw) {
    s32 sign1, sign2, i;
    sceVu0FVECTOR pos;

    objw->posi[0] += BOSS02(objw)->tar_pos[0] / objw->reg0;
    objw->posi[2] += BOSS02(objw)->tar_pos[2] / objw->reg0;
    sign1 = objw->spd[1] < 0.0f ? -1 : 1;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    sign2 = objw->spd[1] < 0.0f ? -1 : 1;
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height - objw->freg7;
    for (i = 0; i < 3; i++) {
        if (objw->rot[i] == 0.0f)
            continue;
        if (objw->rot[i] > 0.0f) {
            objw->rot[i] -= M_PIf / 70.0f;
            if (objw->rot[i] < 0.0f)
                objw->rot[i] = 0.0f;
        } else {
            objw->rot[i] += M_PIf / 70.0f;
            if (objw->rot[i] > 0.0f)
                objw->rot[i] = 0.0f;
        }
    }
    if (sign1 * sign2 < 0) {
        objw->bun0++;
        objw->rot[0] = 0.0f;
        objw->rot[1] = 0.0f;
        objw->rot[2] = 0.0f;
        BOSS02(objw)->mot_num = 28;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
    htHitCheckReflect(objw, 80.0f, 65.0f, 0.0f);
}

static void htBoss02StandUp2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += BOSS02(objw)->tar_pos[0] / objw->reg0;
    objw->posi[2] += BOSS02(objw)->tar_pos[2] / objw->reg0;
    objw->spd[1] -= BOSS02(objw)->fall_g;
    BOSS02(objw)->now_height -= objw->spd[1];
    if (objw->freg7 > 0.0f)
        objw->freg7--;
    else
        objw->freg7 = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height - objw->freg7;
    if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun0++;
        MichiPosi(&objw->rtw, pos);
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        objw->spd[1] = 0.0f;
        BOSS02(objw)->now_height = 0.0f;
        BOSS02(objw)->fall_g = 0.07f;
        BOSS02(objw)->mot_num = 30;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
        htSoundSEKeyOn(0xC80C800A0DB0C, objw->posi, 0, NULL);
    }
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    htHitCheck2Klonoa(objw, 80.0f);
}

static void htBoss02StandUp3(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor))
        objw->bun0 = 36;
    // Retail checks twice, at 0x0013E914 and 0x0013E948.
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    htHitCheck2Klonoa(objw, 80.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htRotSetLeptio(OBJWORK *objw) {
    sceVu0FVECTOR trans, pos;
    sceVu0FMATRIX mat;

    objw->rot[0] -= M_PIf / 60.0f;
    if (objw->rot[0] < -M_PIf)
        objw->rot[0] += 2.0f * M_PIf;
    else if (objw->rot[0] > M_PIf)
        objw->rot[0] -= 2.0f * M_PIf;
    SETVEC(trans, 0.0f, 70.0f, 0.0f, 1.0f);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->rot[2]);
    sceVu0RotMatrixX(mat, mat, objw->rot[0]);
    sceVu0RotMatrixY(mat, mat, objw->rot[1]);
    sceVu0ApplyMatrix(pos, mat, trans);
    objw->posi[0] = BOSS02(objw)->tpos[0] + pos[0];
    objw->posi[1] = BOSS02(objw)->tpos[1] + pos[1];
    objw->posi[2] = BOSS02(objw)->tpos[2] + pos[2];
}

static void htBoss02ButtobiInit(OBJWORK *objw) {
    s32 i;
    sceVu0FVECTOR spd, vec, dir;

    objw->bun0++;
    BOSS02(objw)->fall_g = 0.07f;
    vec[0] = objw->posi[0];
    vec[1] = 0.0f;
    vec[2] = objw->posi[2];
    sceVu0Normalize(spd, vec);
    objw->spd[0] = spd[0] * 2.0f;
    objw->spd[2] = spd[2] * 2.0f;
    objw->spd[1] = 5.0f;
    BOSS02(objw)->height = 0.0f;
    BOSS02(objw)->hit_damage++;
    BOSS02(objw)->mot_num = 30;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->b2_bunri = 3;
    for (i = 0; i < 20; i++)
        htB2_ArmorButtobiSet(objw, 0);
    for (i = 0; i < 10; i++)
        htB2_ArmorButtobiSet(objw, 1);
    abSetBosshitA(objw->posi);
    BOSS02(objw)->cam_set = 25;

    dir[0] = 0.0f - objw->posi[0];
    dir[1] = 0.0f;
    dir[2] = 0.0f - objw->posi[2];
    sceVu0Normalize(dir, dir);
    objw->rot[1] = htVec2RotY(dir);
    objw->rot[0] = -M_PI_2f;
    objw->rot[2] = 0.0f;
    BOSS02(objw)->tpos[0] = objw->posi[0];
    BOSS02(objw)->tpos[1] = objw->posi[1];
    BOSS02(objw)->tpos[2] = objw->posi[2];
}

static void htBoss02ButtobiSub(OBJWORK *objw, sceVu0FVECTOR pos) {
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    BOSS02(objw)->tpos[1] = pos[1] - 90.0f + BOSS02(objw)->now_height;
    BOSS02(objw)->tpos[0] += objw->spd[0];
    BOSS02(objw)->tpos[2] += objw->spd[2];
}

static void htBoss02Buttobi(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02ButtobiSub(objw, pos);
    htRotSetLeptio(objw);
    BOSS02(objw)->b2_pos[0] = objw->posi[0];
    BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
    BOSS02(objw)->b2_pos[2] = objw->posi[2];
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun0++;
        BOSS02(objw)->mot_num = 1;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02Buttobi2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02ButtobiSub(objw, pos);
    if (BOSS02(objw)->now_height > 180.0f) {
        abSetShibukiB(BOSS02(objw)->tpos);
        htSoundSEKeyOn(0x6406402A08900, objw->posi, 0, NULL);
        objw->bun0++;
    }
    htRotSetLeptio(objw);
    BOSS02(objw)->b2_pos[0] = objw->posi[0];
    BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
    BOSS02(objw)->b2_pos[2] = objw->posi[2];
}

static void htBoss02Buttobi3(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02ButtobiSub(objw, pos);
    if (BOSS02(objw)->now_height > 500.0f) {
        BOSS02(objw)->height = 0.0f;
        objw->spd[0] = 0.0f;
        objw->spd[1] = 0.0f;
        objw->spd[2] = 0.0f;
        BOSS02(objw)->fall_g = 0.07f;
        objw->freg7 = 90.0f;
        objw->bun0 = 51;
    }
    htRotSetLeptio(objw);
    BOSS02(objw)->b2_pos[0] = objw->posi[0];
    BOSS02(objw)->b2_pos[1] = pos[1] + BOSS02(objw)->now_height - 40.0f;
    BOSS02(objw)->b2_pos[2] = objw->posi[2];
}

static void htBoss02ReturnInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->spd[1] = 10.0f;
    BOSS02(objw)->walk_spd = 0;
    BOSS02(objw)->now_height = 500.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = 0.0f;
    objw->posi[1] = pos[1] + BOSS02(objw)->now_height;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS02(objw)->b2_bunri = 3;
    objw->bun0++;
    objw->bun1 = 36;
    BOSS02(objw)->cam_set = 18;
}

static void htBoss02Return(OBJWORK *objw) {
    htBoss02Sub(objw);
    htHitCheckReflect(objw, 80.0f, 65.0f, 0.0f);
}

static void htBoss02WaveAttackInit(OBJWORK *objw) {
    objw->spd[1] = 8.0f;
    BOSS02(objw)->walk_spd = 0;
    objw->bun0++;
    htHitCheck2Klonoa(objw, 80.0f);
    BOSS02(objw)->cam_set = 23;
    htSoundSEKeyOn(0x4B04B000A0DB04, objw->posi, 0, NULL);
    htSoundDelayKeyON(0x4B04B004A0DA03, objw->posi, 0, &BOSS02(objw)->voice);
}

static void htBoss02WaveAttack(OBJWORK *objw) {
    f32 sign1, sign2;
    sceVu0FVECTOR pos;

    sign1 = objw->spd[1] < 0.0f ? -1.0f : 1.0f;
    if (htBoss02SubJumpSub(objw) > 0.0f) {
        MichiPosi(&objw->rtw, pos);
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        objw->spd[1] = 0.0f;
        BOSS02(objw)->now_height = 0.0f;
        objw->reg0 = 120;
        htB2_EffWaveAttackSet(objw, BOSS02(objw)->taka_eff, 0x5000, 1);
        htB2_EffWaveAttackSet(objw, BOSS02(objw)->taka_eff, -0x5000, 1);
        htSoundSEKeyOn(0xC80C800A0DB0C, objw->posi, 0, NULL);
        objw->bun0++;
    }
    sign2 = objw->spd[1] < 0.0f ? -1.0f : 1.0f;
    if (sign1 * sign2 < 0.0f) {
        BOSS02(objw)->fall_g = 0.56f;
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    }
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    htHitCheck2Klonoa(objw, 80.0f);
}

static void htBoss02WaveAttackEnd(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS02(objw)->fall_g = 0.07f;
        objw->bun0 = 36;
    }
    if (htHitCheck(objw, 80.0f, 65.0f, 0.0f)) {
        BOSS02(objw)->b2_bunri = 0;
        objw->bun0 = 39;
    }
    htHitCheck2Klonoa(objw, 80.0f);
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02ExplosionInit(OBJWORK *objw) {
    objw->bun0++;
    BOSS02(objw)->hit_damage++;
    BOSS02(objw)->fl_jigen[0] = 0;
    BOSS02(objw)->fl_jigen[1] = 0;
    BOSS02(objw)->fl_jigen[2] = 0;
    BOSS02(objw)->fl_jigen[3] = 0;
    htDeleteZakoCmn();
    htDeleteHtItem();
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 500.0f, objw->reg0);
    htDelBunsin(objw);
    BOSS02(objw)->cam_set = 0;
    htSoundDelayKeyON(0x4B04B004A0DA05, objw->posi, 0, &BOSS02(objw)->voice);
    if (GameGbl.kloLife[0] != 0)
        ht_g_boss->f_clear = 1;
}

static void htBoss02ExplosionBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss02Explosion(OBJWORK *objw) {
    s32 interval = 60;

    if (objw->reg0++ % interval == 0) {
        abSetExplosion(-1, objw->posi);
        if (objw->reg0 > 240) {
            objw->freg0 = 300.0f;
            objw->draw = NULL;
            objw->bun0++;
            objw->reg0 = 280;
            kzVisionClearOn();
            ht_g_boss->f_meter = 0;
        }
    }
}

static void htBoss02Explosion2(OBJWORK *objw) {
    if (objw->reg0 == 120)
        hSndFadeOutAll(120);
    if (objw->freg0 > 50.0f)
        objw->freg0 -= 1.5f;
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss02ExplosionEndInit(OBJWORK *objw) {
    if (ht_g_boss->f_momet == 1)
        kzGenjuRetrySelectOn();
    else
        OkSetSwitchFlag(4, 0);
    objw->dreff = NULL;
    objw->bun0++;
}

static void htBoss02ExplosionEnd(OBJWORK *objw) {
}

static void htBoss02Null(OBJWORK *objw) {
}

void htCamControl2(OBJWORK *objw) {
    OBJWORK *klo;
    s32 cam;

    if (GameGbl.cam.mode == 7)
        return;
    klo = GameGbl.klonoa;
    cam = BOSS02(objw)->cam_set;
    if (BOSS02(objw)->cam_now != cam) {
        GameGbl.cam.mode = 10;
        SetBossCamTbl(cam);
        BOSS02(objw)->cam_now = cam;
    }
    BOSS02(objw)->cam_pre_klo_spd = GetMichinori(&klo->rtw);
}

void htBoss02(OBJWORK *objw) {
    GetObjMatrixTrans(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->d_num, BOSS02(objw)->c_pos);
    ObjBoss02Tbl[objw->bun0](objw);
    if (objw->bun0 == 38)
        objw->dreff = htDrawEffBoss02Armor;
    else if (objw->bun0 == 23)
        objw->dreff = htDrawEffBoss02Clown;
    else if (objw->bun0 == 17)
        objw->dreff = NULL;
    else if (objw->bun0 == 42)
        objw->dreff = NULL;
    else if (objw->bun0 > 60)
        objw->dreff = NULL;
    else if (objw->bun0 > 58)
        objw->dreff = htDrawEffBoss02;
    else
        objw->dreff = htDrawEffBoss02Shadow;
    htCamControl2(objw);
    htJigenControlCmn(BOSS02(objw)->fl_jigen, 4);
    htSetDamageParaNow(ht_g_boss, BOSS02(objw)->hit_damage);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
}

static void htBoss02SubNull(OBJWORK *objw) {
}

static void htBoss02ControlSpd(OBJWORK *objw) {
    OBJWORK *bun;
    s32 i;

    if (BOSS02(objw)->flg_bunsin != 0) {
        if (htGetRand() % 100 > 25)
            BOSS02(objw)->walk_spd = 4096;
        else
            BOSS02(objw)->walk_spd = -4096;
        for (i = 0; i < 3; i++) {
            bun = BOSS02(objw)->bunsin[i];
            BOSS02(bun)->walk_spd = BOSS02(objw)->walk_spd;
        }
    }
}

static void htBoss02SubRotSub(OBJWORK *objw) {
    if (objw->stat1 == 1) {
        objw->rot[1] -= M_PIf / 20.0f;
        if (objw->rot[1] < -M_PIf)
            objw->rot[1] += 2.0f * M_PIf;
        else if (objw->rot[1] > M_PIf)
            objw->rot[1] -= 2.0f * M_PIf;
    } else {
        objw->rot[1] += M_PIf / 100.0f;
        if (objw->rot[1] < -M_PIf)
            objw->rot[1] += 2.0f * M_PIf;
        else if (objw->rot[1] > M_PIf)
            objw->rot[1] -= 2.0f * M_PIf;
    }
}

static void htBoss02SubRot2Sub(OBJWORK *objw, f32 rot) {
    objw->rot[1] += rot;
    if (objw->rot[1] < -M_PIf)
        objw->rot[1] += 2.0f * M_PIf;
    else if (objw->rot[1] > M_PIf)
        objw->rot[1] -= 2.0f * M_PIf;
}

static f32 htBoss02SubJumpSub(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS02(objw)->walk_spd);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
    return BOSS02(objw)->now_height;
}

static void htBoss02SubJumpSet(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->spd[1] = BOSS02(objw)->jump_v0;
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        htBoss02ControlSpd(objw);
        htSoundSEKeyOn(0xC80C802A0DB07, objw->posi, 0, NULL);
    }
}

static void htBoss02SubJumpSet2(OBJWORK *objw) {
    htCheckHitFlag(objw);
    htBoss02SubJumpSub(objw);
    htBoss02SubRotSub(objw);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubJumpNow(OBJWORK *objw) {
    htCheckHitFlag(objw);
    htBoss02SubJumpSub(objw);
    htBoss02SubRotSub(objw);
    if (objw->spd[1] < 0.0f && BOSS02(objw)->now_height > -260.0f) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubJumpEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htCheckHitFlag(objw);
    htBoss02SubJumpSub(objw);
    htBoss02SubRotSub(objw);
    if (BOSS02(objw)->now_height > 0.0f) {
        htSoundSEKeyOn(0x4B04B00CA0DB0A, objw->posi, 0, NULL);
        BOSS02(objw)->now_height = 0.0f;
        objw->spd[1] = 0.0f;
        MichiPosi(&objw->rtw, pos);
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        if (objw->stat1 == 1)
            htCallAbEffectSmokeCirc(objw, pos, 10, -0.5f, 1.5f, 60, 2.0f);
    }
}

static void htBoss02SubJumpEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        if (objw->stat1 == 1)
            objw->bun0 = 12;
        else
            objw->bun0 = 5;
    }
    htCheckHitFlag(objw);
}

static void htBoss02SubClownBunsinNext(OBJWORK *objw) {
    s32 i;
    OBJWORK *bun;

    for (i = 0; i < 3; i++) {
        bun = BOSS02(objw)->bunsin[i];
        bun->bun1++;
    }
}

static void htBoss02SubClownBossSet(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun1 += 3;
        objw->reg0 = 5;
        objw->reg1 = 5;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClownBossSet2(OBJWORK *objw) {
    sceVu0FVECTOR pos, tmp;
    OBJWORK *klo;

    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(objw->muki, tmp);
    objw->freg7 = atan2f(-objw->muki[0], -objw->muki[2]);
    htBoss02SubJumpSub(objw);
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        objw->bun1 += 2;
        objw->reg0 = 12;
        objw->reg1 = 2;
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClownBossSet3(OBJWORK *objw) {
    sceVu0FVECTOR pos, tmp;
    OBJWORK *klo;

    klo = GameGbl.klonoa;
    tmp[0] = klo->posi[0] - objw->posi[0];
    tmp[1] = 0.0f;
    tmp[2] = klo->posi[2] - objw->posi[2];
    sceVu0Normalize(objw->muki, tmp);
    objw->freg7 = atan2f(-objw->muki[0], -objw->muki[2]);
    htBoss02SubJumpSub(objw);
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        objw->bun1++;
        objw->reg0 = 15;
        objw->reg1 = 2;
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClownBoss(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htCheckActEnd(BOSS02(objw)->sfx_boss) && objw->reg0-- == 0) {
        objw->bun1++;
        MichiPosi(&objw->rtw, pos);
        objw->posi[1] = pos[1];
        htBoss02SubClownBunsinNext(objw);
        objw->reg0 = objw->reg1;
    }
}

static void htBoss02SubClownBossEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss) && objw->reg0-- == 0) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubClownBossEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        BOSS02(objw)->fall_g = 0.07f;
        objw->bun0 = 25;
    }
}

static void htBoss02SubClownSet(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun1++;
        objw->reg0 = 3;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (GetActCnt(BOSS02(objw)->sfx_boss) > 56.0f)
        objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClown(OBJWORK *objw) {
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClownEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun1++;
    BOSS02(objw)->mot_num++;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1];
}

static void htBoss02SubClownEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        BOSS02(objw)->fall_g = 0.07f;
        objw->bun0 = 13;
    }
}

static void htBoss02SubClownWait(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1])
        return;
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = pos[2];
}

static void htBoss02SubClownStandSet(OBJWORK *objw) {
    OBJWORK *target;
    sceVu0FVECTOR pos;

    htBoss02SubJumpSub(objw);
    target = BOSS02(objw)->bunsin[0];
    objw->freg7 = htRotY2TargetSetMuki(objw, target->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
    // Retail compares against the local vector before writing it (0x00140270).
    if (htCheckActEnd(BOSS02(objw)->sfx_boss) || objw->posi[1] > pos[1]) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubClownStand(OBJWORK *objw) {
    OBJWORK *target;
    sceVu0FVECTOR pos;

    htBoss02SubJumpSub(objw);
    target = BOSS02(objw)->bunsin[0];
    objw->freg7 = htRotY2TargetSetMuki(objw, target->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        objw->posi[1] = pos[1];
        objw->spd[1] = 0.0f;
        BOSS02(objw)->now_height = 0.0f;
        MichiPosi(&objw->rtw, pos);
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubClownStandWait(OBJWORK *objw) {
    OBJWORK *target;

    target = BOSS02(objw)->bunsin[0];
    objw->freg7 = htRotY2TargetSetMuki(objw, target->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS02(objw)->mot_num--;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubClownStandWait2(OBJWORK *objw) {
    OBJWORK *target;

    target = BOSS02(objw)->bunsin[0];
    objw->freg7 = htRotY2TargetSetMuki(objw, target->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClownStandWait3(OBJWORK *objw) {
    BOSS02(objw)->fall_g = 0.07f;
    objw->bun0 = 13;
}

static void htBoss02SubShuffleSet(OBJWORK *objw) {
    objw->bun1++;
    objw->spd[1] = 4.5f;
    objw->freg0 = 1.0f;
    BOSS02(objw)->now_height = 0.0f;
}

static void htBoss02SubShuffleSet2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = objw->freg0 * pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = objw->freg0 * pos[2];
    objw->freg0 -= 0.01f;
    if (objw->freg0 < 0.3f) {
        objw->freg0 = 0.3f;
        objw->bun1++;
    }
}

static void htBoss02SubShuffle(OBJWORK *objw) {
    f32 inter;
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS02(objw)->walk_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = objw->freg0 * pos[0];
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    objw->posi[2] = objw->freg0 * pos[2];
    if (objw->reg0 < 40)
        BOSS02(objw)->walk_spd -= BOSS02(objw)->walk_spd / 4;
    if (objw->reg0-- == 0) {
        objw->bun1++;
        objw->spd[1] = 3.0f;
        inter = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
        objw->reg0 = inter;
        BOSS02(objw)->tar_pos[0] = (pos[0] - objw->posi[0]) / inter;
        BOSS02(objw)->tar_pos[2] = (pos[2] - objw->posi[2]) / inter;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (BOSS02(objw)->walk_spd < 0) {
        objw->muki[0] *= -1.0f;
        objw->muki[2] *= -1.0f;
    }
    objw->rot[1] = atan2f(-objw->muki[0], -objw->muki[2]);
}

static void htBoss02SubShuffleEnd(OBJWORK *objw) {
    objw->bun1++;
    BOSS02(objw)->mot_num = 11;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02SubShuffleEnd2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += BOSS02(objw)->tar_pos[0];
    objw->posi[2] += BOSS02(objw)->tar_pos[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]) < 54) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        BOSS02(objw)->mot_num++;
        SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
}

static void htBoss02SubShuffleEnd3(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += BOSS02(objw)->tar_pos[0];
    objw->posi[2] += BOSS02(objw)->tar_pos[2];
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun1++;
        BOSS02(objw)->now_height = 0.0f;
        objw->spd[1] = 0.0f;
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->posi[2] = pos[2];
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    }
    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubShuffleEnd4(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        if (objw->stat1 == 1)
            objw->bun0 = 12;
        else
            objw->bun0 = 5;
    }

    if (objw->stat1 == 1) {
        htBoss02CheckBunsinHitFlag(objw);
        htBoss02CheckBoss(objw);
        htCheckHitFlag(objw);
    } else {
        htBoss02BunsinHitCheck(objw);
    }
}

static void htBoss02SubReturnJump(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (objw->spd[1] < 0.0f)
        objw->bun1++;
}

static void htBoss02SubReturnFall(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    BOSS02(objw)->now_height -= objw->spd[1];
    objw->spd[1] -= BOSS02(objw)->fall_g;
    objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
    if (objw->posi[1] > -200.0f) {
        objw->bun1++;
        objw->posi[0] = 0.0f;
        objw->posi[1] = pos[1] - 0.0f + BOSS02(objw)->now_height;
        objw->posi[2] = 0.0f;
        BOSS02(objw)->b2_bunri = 2;
        BOSS02(objw)->mot_num = 24;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubReturnRand(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOn(0xFFFFFFFF84A0DB06, objw->posi, 0, NULL);
    }
}

static void htBoss02SubReturnEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubReturnEnd2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun0 = 43;
        BOSS02(objw)->cam_set = 24;
    }
}

static void htBoss02SubJump2Set0(OBJWORK *objw) {
    objw->spd[1] = BOSS02(objw)->jump_v0;
    objw->bun1++;
    htSoundSEKeyOn(0xFFFFFFFF85A0DB08, objw->posi, 0, &BOSS02(objw)->se_jump_atk);
}

static void htBoss02SubJump2Set1(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubJump2Set2(OBJWORK *objw) {
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
}

static void htBoss02SubJump2Set3(OBJWORK *objw) {
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 12, BOSS02(objw)->cam_pre_klo_spd);
    }
}

static void htBoss02SubJump2Set4(OBJWORK *objw) {
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 12, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set5(OBJWORK *objw) {
    htBoss02SubJumpSub(objw);
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 15, BOSS02(objw)->cam_pre_klo_spd);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 12, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set6(OBJWORK *objw) {
    htBoss02SubJumpSub(objw);
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 15, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set7(OBJWORK *objw) {
    htBoss02SubJumpSub(objw);
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (objw->spd[1] < 0.0f) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 15, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set8(OBJWORK *objw) {
    htBoss02SubJumpSub(objw);
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOFF(&BOSS02(objw)->se_jump_atk);
        htSoundSEKeyOn(0xC80C800A0DB0F, objw->posi, 0, NULL);
        htBoss02CalcColDown(objw);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set9(OBJWORK *objw) {
    htBoss02SubJumpSub(objw);
    htBoss02SubRot2Sub(objw, objw->freg7);
    if (BOSS02(objw)->now_height > 0.0f) {
        objw->bun1++;
        BOSS02(objw)->mot_num++;
        SetAct(BOSS02(objw)->sfx_boss_armor, BOSS02(objw)->mot_num);
        htSoundSEKeyOn(0xFFFFFFFF84A0DB03, objw->posi, 0, NULL);
    }
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubJump2Set10(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss_armor))
        objw->bun0 = 36;
    BOSS02(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS02(objw)->cam_pre_klo_spd);
}

static void htBoss02SubRolling0(OBJWORK *objw) {
    if (BOSS02(objw)->walk_total > 0) {
        objw->bun1++;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling1(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_armor)) {
        objw->bun1++;
        objw->reg0 = 200;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling2(OBJWORK *objw) {
    sceVu0FVECTOR dir, pos;
    OBJWORK *hole;

    pos[0] = objw->posi[0];
    pos[1] = 0.0f;
    pos[2] = objw->posi[2];
    sceVu0Normalize(dir, pos);
    hole = BOSS02(objw)->jigen_hole;
    hole->posi[0] = objw->posi[0] + dir[0] * 200.0f;
    hole->posi[1] = objw->posi[1];
    hole->posi[2] = objw->posi[2] + dir[2] * 200.0f;
    if (objw->reg0-- == 0) {
        OkSetZBorn(hole);
        objw->bun1++;
        BOSS02(objw)->mot_sub++;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
    }
}

static void htBoss02SubRolling3(OBJWORK *objw) {
    OBJWORK *hole;

    if (htCheckActEnd(BOSS02(objw)->sfx_armor)) {
        objw->bun1++;
        BOSS02(objw)->mot_sub = 1;
        SetAct(BOSS02(objw)->sfx_armor, BOSS02(objw)->mot_sub);
        hole = BOSS02(objw)->jigen_hole;
        hole->posi[0] = BOSS02(objw)->jigen_pos[0];
        hole->posi[1] = BOSS02(objw)->jigen_pos[1];
        hole->posi[2] = BOSS02(objw)->jigen_pos[2];
    }
}

static void htBoss02SubRolling4(OBJWORK *objw) {
}

static void htBoss02SubClown2BossSet(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02SubJumpSub(objw);
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        objw->bun1++;
        objw->reg0 = 5;
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        BOSS02(objw)->walk_spd = 0;
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClown2Boss(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02SubJumpSub(objw);
    if (objw->posi[1] > -65.0f) {
        if (objw->reg0 == 1)
            htBoss02SubClownBunsinNext(objw);
        if (objw->reg0-- == 0) {
            objw->bun1++;
            BOSS02(objw)->mot_num++;
            SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
        } else {
            objw->spd[1] = 2.5f;
            MichiPosi(&objw->rtw, pos);
            objw->posi[0] = pos[0];
            objw->posi[1] = pos[1];
            objw->posi[2] = pos[2];
        }
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 30.0f);
}

static void htBoss02SubClown2BossEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        BOSS02(objw)->fall_g = 0.07f;
        objw->bun0 = 25;
    }
}

static void htBoss02SubClown2Set(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss02SubJumpSub(objw);
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        objw->posi[0] = pos[0];
        objw->posi[1] = pos[1];
        objw->posi[2] = pos[2];
        objw->bun1++;
        objw->reg0 = 90;
    }
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 150.0f);
}

static void htBoss02SubClown2(OBJWORK *objw) {
    objw->rot[1] = htReviseRot(objw->rot[1], objw->freg7, M_PIf / 60.0f);
}

static void htBoss02SubClown2End(OBJWORK *objw) {
    objw->bun1++;
    BOSS02(objw)->mot_num++;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02SubClown2End2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS02(objw)->sfx_boss)) {
        BOSS02(objw)->fall_g = 0.07f;
        objw->bun0 = 13;
    }
}

void htBoss02Sub(OBJWORK *objw) {
    ObjBoss02SubTbl[objw->bun1](objw);
}

OBJWORK *htBoss02BunsinSet(OBJWORK *boss, s32 michi) {
    OBJWORK *objw;
    sceVu0FVECTOR pos;

    objw = htGetObjworkMem(0x1000);
    if (objw == NULL)
        return NULL;
    BOSS02(objw)->sfx_boss = GetSfxObjectData(927);
    SetObjClipFlag(BOSS02(objw)->sfx_boss, 0);
    SetActIp(BOSS02(objw)->sfx_boss, 1);
    BOSS02(objw)->mot_num = 1;
    objw->stat0 = 7;
    objw->stat1 = 2;
    objw->bun0 = 0;
    BOSS02(objw)->bunsin[0] = boss;
    BOSS02(objw)->rt_leng = BOSS02(boss)->rt_leng;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, michi);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1];
    objw->posi[2] = boss->posi[2];
    BOSS02(objw)->fall_g = 0.07f;
    objw->freg0 = BOSS02(boss)->now_height;
    BOSS02(objw)->tar_pos[0] = pos[0];
    BOSS02(objw)->tar_pos[1] = pos[1];
    BOSS02(objw)->tar_pos[2] = pos[2];
    return objw;
}

static void htBoss02BunsinInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 inter;

    objw->bun0++;
    objw->bun1 = 0;
    objw->draw = htDrawBoss02Dummy;
    objw->dreff = htDrawEffBoss02Shadow;
    BOSS02(objw)->hit_damage = 0;
    BOSS02(objw)->fall_g = 0.07f;
    BOSS02(objw)->n_rolling = 0;
    BOSS02(objw)->mot_num = 11;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    BOSS02(objw)->now_height = objw->freg0;
    BOSS02(objw)->flg_bunsin = 0;
    MichiPosi(&objw->rtw, pos);
    objw->spd[1] = 3.0f;
    objw->reg0 = htCalcInterPoint2RouteByY(objw->spd[1], BOSS02(objw)->fall_g, objw->posi[1], pos[1]);
    inter = 1.0f / objw->reg0;
    objw->spd[0] = (BOSS02(objw)->tar_pos[0] - objw->posi[0]) * inter;
    objw->spd[2] = (BOSS02(objw)->tar_pos[2] - objw->posi[2]) * inter;
    objw->freg4 = 0.0f;
}

static void htBoss02BunsinMain(OBJWORK *objw) {
    htBoss02Sub(objw);
    htBoss02BunsinHitCheck(objw);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
}

static void htBoss02BunsinHit(OBJWORK *objw) {
}

static void htBoss02BunsinBurstInit(OBJWORK *objw) {
    f32 dd, tt;
    sceVu0FVECTOR vec, len;

    len[0] = objw->posi[0];
    len[1] = 0.0f;
    len[2] = objw->posi[2];
    sceVu0Normalize(vec, len);
    BOSS02(objw)->fall_g = 0.28f;
    objw->spd[0] = vec[0] * 6.0f;
    objw->spd[2] = vec[2] * 6.0f;
    objw->reg0 = 84;
    tt = objw->reg0;
    dd = 1.0f / tt;
    objw->spd[1] = (200.0f - objw->posi[1]) * dd - 0.5f * BOSS02(objw)->fall_g * tt;
    objw->bun0++;
    BOSS02(objw)->mot_num = 17;
    SetAct(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    abSetEbWaveA(objw->posi, 1.0f);
}

static void htBoss02BunsinBurst(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += BOSS02(objw)->fall_g;
    if (htCheckActEnd(BOSS02(objw)->sfx_boss))
        htDelBunsinSub(objw);
}

static void htBoss02BunsinClownInit(OBJWORK *objw) {
    OBJWORK *target;

    BOSS02(objw)->mot_num = 20;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
    objw->bun0++;
    objw->bun1 = 15;
    target = BOSS02(objw)->bunsin[0];
    objw->freg7 = htRotY2TargetSetMuki(objw, target->posi);
}

static void htBoss02BunsinClown(OBJWORK *objw) {
    htBoss02Sub(objw);
    htHitCheckReflect(objw, 50.0f, 30.0f, 0.0f);
    htHitCheckKlonoa(objw, 30.0f, 15.0f, 0.0f);
}

static void htBoss02BunsinShuffleInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 29;
    objw->reg0 = 0;
    BOSS02(objw)->mot_num = 31;
    SetActIp(BOSS02(objw)->sfx_boss, BOSS02(objw)->mot_num);
}

static void htBoss02BunsinShuffleWait(OBJWORK *objw) {
    if (objw->reg0 != 0)
        objw->bun0++;
}

void htBoss02Bunsin(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 30.0f;
    if (htHitCheckBalloonCmnC(pos, 40.0f))
        OkBalloonDieM();
    ObjBoss02BunsinTbl[objw->bun0](objw);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
}

void (*ObjBoss02Tbl[])(OBJWORK *) = {
    htBoss02Null,
    htBoss02InitWaitInit,
    htBoss02InitWait,
    htBoss02Init,
    htBoss02RocketWait,
    htBoss02Rocket,
    htBoss02RocketStop,
    htBoss02CreateDummy,
    htBoss02SetDummy,
    htBoss02SetDummy2,
    htBoss02SetDummyEnd,
    htBoss02SetDummyEnd2,
    htBoss02MainInit,
    htBoss02Main,
    htBoss02InitHit,
    htBoss02BurstHit,
    htBoss02RollingInit,
    htBoss02Rolling,
    htBoss02Rolling3,
    htBoss02InitStarting,
    htBoss02WaitStarting,
    htBoss02MoveStarting,
    htBoss02ClownInit,
    htBoss02Clown,
    htBoss02ClownWait,
    htBoss02ShuffleInit,
    htBoss02Shuffle,
    htBoss02FirstEndInit,
    htBoss02FirstEnd,
    htBoss02Init2,
    htBoss02ComeonArmorWait,
    htBoss02ComeonArmorInit,
    htBoss02ComeonArmor,
    htBoss02ComeonArmorEnd,
    htBoss02ComeonArmorEnd2,
    htBoss02ComeonArmorEnd3,
    htBoss02Main2Select,
    htBoss02Main2Init,
    htBoss02Main2,
    htBoss02InitHit2,
    htBoss02BurstHit2,
    htBoss02RollingInit2,
    htBoss02Rolling2,
    htBoss02StandUpInit,
    htBoss02StandUp,
    htBoss02StandUp2,
    htBoss02StandUp3,
    htBoss02ButtobiInit,
    htBoss02Buttobi,
    htBoss02Buttobi2,
    htBoss02Buttobi3,
    htBoss02ReturnInit,
    htBoss02Return,
    htBoss02WaveAttackInit,
    htBoss02WaveAttack,
    htBoss02WaveAttackEnd,
    htBoss02ExplosionInit,
    htBoss02ExplosionBefore,
    htBoss02Explosion,
    htBoss02Explosion2,
    htBoss02ExplosionEndInit,
    htBoss02ExplosionEnd
};

void (*ObjBoss02SubTbl[])(OBJWORK *) = {
    htBoss02SubNull,
    htBoss02SubJumpSet,
    htBoss02SubJumpSet2,
    htBoss02SubJumpNow,
    htBoss02SubJumpEnd,
    htBoss02SubJumpEnd2,
    htBoss02SubClown2BossSet,
    htBoss02SubClown2Boss,
    htBoss02SubClown2BossEnd,
    htBoss02SubClownBossSet,
    htBoss02SubClownBossSet2,
    htBoss02SubClownBossSet3,
    htBoss02SubClownBoss,
    htBoss02SubClownBossEnd,
    htBoss02SubClownBossEnd2,
    htBoss02SubClown2Set,
    htBoss02SubClown2,
    htBoss02SubClown2End,
    htBoss02SubClown2End2,
    htBoss02SubClownSet,
    htBoss02SubClown,
    htBoss02SubClownEnd,
    htBoss02SubClownEnd2,
    htBoss02SubClownWait,
    htBoss02SubClownStandSet,
    htBoss02SubClownStand,
    htBoss02SubClownStandWait,
    htBoss02SubClownStandWait2,
    htBoss02SubClownStandWait3,
    htBoss02SubShuffleSet,
    htBoss02SubShuffleSet2,
    htBoss02SubShuffle,
    htBoss02SubShuffleEnd,
    htBoss02SubShuffleEnd2,
    htBoss02SubShuffleEnd3,
    htBoss02SubShuffleEnd4,
    htBoss02SubReturnJump,
    htBoss02SubReturnFall,
    htBoss02SubReturnRand,
    htBoss02SubReturnEnd,
    htBoss02SubReturnEnd2,
    htBoss02SubJump2Set0,
    htBoss02SubJump2Set1,
    htBoss02SubJump2Set2,
    htBoss02SubJump2Set3,
    htBoss02SubJump2Set4,
    htBoss02SubJump2Set5,
    htBoss02SubJump2Set6,
    htBoss02SubJump2Set7,
    htBoss02SubJump2Set8,
    htBoss02SubJump2Set9,
    htBoss02SubJump2Set10,
    htBoss02SubRolling0,
    htBoss02SubRolling1,
    htBoss02SubRolling2,
    htBoss02SubRolling3,
    htBoss02SubRolling4
};

void (*ObjBoss02BunsinTbl[])(OBJWORK *) = {
    htBoss02BunsinInit,
    htBoss02SetDummy,
    htBoss02SetDummy2,
    htBoss02SetDummyEnd,
    htBoss02SetDummyEnd2,
    htBoss02MainInit,
    htBoss02BunsinMain,
    htBoss02BunsinHit,
    htBoss02BunsinBurstInit,
    htBoss02BunsinBurst,
    htBoss02BunsinClownInit,
    htBoss02BunsinClown,
    htBoss02ClownWait,
    htBoss02BunsinShuffleInit,
    htBoss02BunsinShuffleWait,
    htBoss02Shuffle
};
