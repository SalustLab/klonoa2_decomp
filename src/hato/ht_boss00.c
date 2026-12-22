#include "ht_boss00.h"
#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "hoshino/h_sound.h"
#include "nakano/camera.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "taka/tk_effect.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    u8 pad00[0xC];
    s32 f_game_boss;
    sceVu0FVECTOR pup_pos;
    sceVu0FVECTOR pup_rot;
    u8 pad30[8];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_boss_ed;
    u8 pad48[8];
    s32 f_pup_eff;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjBoss00Tbl[])(OBJWORK *);
extern void (*ObjBoss00SubTbl[])(OBJWORK *);
extern void (*ObjBoss00SubSubTbl[])(OBJWORK *);
extern void (*ObjBoss00HandTbl[])(OBJWORK *);

extern void abDeleteLightningB(void *eff);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void *abSetLightningB(sceVu0FVECTOR *posi_tbl, s32 len, f32 width, f32 power);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern void htAttackTopSet(sceVu0FVECTOR pos, s32 dir, s32 opt);
extern void htCalcRotTargetBoss00(sceVu0FVECTOR pos, sceVu0FVECTOR tar, sceVu0FVECTOR rot);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale,
                                    s32 life, f32 spdxz);
extern s32 htCheckTopExist(void);
extern s32 htDeleteHtItem(void);
extern void htDeleteTopALL(OBJWORK *objw);
extern void htDrawBezierAbeEffect(sceVu0FVECTOR *bez, s32 div, s32 f_abe, sceVu0FVECTOR *pos);
extern OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 wid);
extern s32 htHitCheckBalloonCmn7(sceVu0FVECTOR pos, f32 range, sceVu0FVECTOR vec);
extern s32 htHitCheckPntLineRetVec(sceVu0FVECTOR pnt, sceVu0FVECTOR pos, sceVu0FVECTOR vec,
                                   f32 len, f32 wid, sceVu0FVECTOR ret);
extern OBJWORK *htHitCheckReflect2(sceVu0FVECTOR pos, f32 range);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetItem(void);
extern void htSetItemCoinRouteCircle(void);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);
extern s32 OkChkJChild(OBJWORK *objw);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern void OkSetZBorn(OBJWORK *objw);
extern void OkSetZRest(OBJWORK *objw);

#define BOSS00(objw) ((htBoss00Data *)(objw)->work)
#define HAND00(objw) ((htBoss00HandData *)(objw)->work)

static void htBoss00Sub(OBJWORK *objw);
static void htBoss00SubSub(OBJWORK *objw);
static OBJWORK *htSetBoss00Hand(OBJWORK *boss, s32 n);
static void htHandSetAttackMode(OBJWORK *objw);
static void htBoss00HandMainSet(OBJWORK *objw, s32 opt);
static void htBoss00HandAngerSet(OBJWORK *objw, s32 opt);
static void htBoss00HandNailSet(OBJWORK *objw, s32 opt);
static void htBoss00HandPosSetSet(OBJWORK *objw, s32 opt);
static void htBoss00HandHuttobiSet(OBJWORK *objw, s32 opt);
static void htBoss00HandHuttobiReturnSet(OBJWORK *objw, s32 opt);
static void htBoss00HandHuttobiReturnSet2(OBJWORK *objw, s32 opt);
static void htBoss00HandDel(OBJWORK *objw);

static void htReviseRotXYZBoss00(OBJWORK *objw, sceVu0FVECTOR tar_rot, f32 rev) {
    s32 i;
    f32 diff;
    f32 dd;

    for (i = 0; i < 3; i++) {
        diff = tar_rot[i] - objw->rot[i];
        dd = diff < 0.0f ? diff : -diff;
        diff = diff < 0.0f ? -diff : diff;
        if (diff > rev) {
            objw->rot[i] = htRotateRot(objw->rot[i], dd * rev);
        }
    }
}

static void htReviseRotXZBoss00(OBJWORK *objw, f32 rev) {
    s32 i;

    for (i = 0; i < 3; i += 2) {
        if (objw->rot[i] == 0.0f) {
            continue;
        }
        if (objw->rot[i] > 0.0f) {
            objw->rot[i] -= rev;
            if (objw->rot[i] < 0.0f) {
                objw->rot[i] = 0.0f;
            }
        } else {
            objw->rot[i] += rev;
            if (objw->rot[i] > 0.0f) {
                objw->rot[i] = 0.0f;
            }
        }
    }
}

static void htCalcWeakReflectPos(OBJWORK *objw) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;

    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, objw->rot[2]);
    sceVu0RotMatrixX(m, m, objw->rot[0]);
    sceVu0RotMatrixY(m, m, objw->rot[1]);
    sceVu0ApplyMatrix(v, m, BOSS00(objw)->weak_offset);
    BOSS00(objw)->weak_pos[0] = objw->posi[0] + v[0];
    BOSS00(objw)->weak_pos[1] = objw->posi[1] + v[1];
    BOSS00(objw)->weak_pos[2] = objw->posi[2] + v[2];
    sceVu0ApplyMatrix(v, m, BOSS00(objw)->ref_offset);
    BOSS00(objw)->ref_pos[0] = objw->posi[0] + v[0];
    BOSS00(objw)->ref_pos[1] = objw->posi[1] + v[1];
    BOSS00(objw)->ref_pos[2] = objw->posi[2] + v[2];
}

static void htCalcEffPos(OBJWORK *objw, sceVu0FVECTOR rpos, sceVu0FVECTOR offset) {
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;

    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, objw->rot[2]);
    sceVu0RotMatrixX(m, m, objw->rot[0]);
    sceVu0RotMatrixY(m, m, objw->rot[1]);
    sceVu0ApplyMatrix(v, m, offset);
    rpos[0] = objw->posi[0] + v[0];
    rpos[1] = objw->posi[1] + v[1];
    rpos[2] = objw->posi[2] + v[2];
}

static void htBoss00SetLightning(OBJWORK *objw) {
    if (HAND00(objw)->f_bez == 0) {
        HAND00(objw)->abe_eff[0] = abSetLightningB(HAND00(objw)->bpos, 11, 16.0f, 0.5f);
        HAND00(objw)->abe_eff[1] = abSetLightningB(HAND00(objw)->bpos, 11, 4.0f, 1.5f);
        HAND00(objw)->abe_eff[2] = abSetLightningB(HAND00(objw)->bpos, 11, 4.0f, 1.5f);
        HAND00(objw)->f_bez = 1;
        htSoundSEKeyOn(0xC80C803A0D709L, objw->posi, 0, &HAND00(objw)->se_spark);
    }
}

static void htBoss00DelLightning(OBJWORK *objw) {
    if (HAND00(objw)->f_bez == 1) {
        abDeleteLightningB(HAND00(objw)->abe_eff[0]);
        abDeleteLightningB(HAND00(objw)->abe_eff[1]);
        abDeleteLightningB(HAND00(objw)->abe_eff[2]);
        HAND00(objw)->f_bez = 0;
        htSoundSEKeyOFF(&HAND00(objw)->se_spark);
    }
}

static void htCalcAtkRotTar(OBJWORK *objw) {
    f32 dir;
    f32 step;
    f32 diff;

    step = 0.000392699f;
    diff = BOSS00(objw)->atk_rot_tar - BOSS00(objw)->atk_rot;
    if (diff < step && diff > -step) {
        dir = 0.0f;
    } else if (diff < 0.0f) {
        dir = -1.0f;
    } else if (diff > 0.0f) {
        dir = 1.0f;
    }
    BOSS00(objw)->atk_rot = htRotateRot(BOSS00(objw)->atk_rot, dir * step);
    dir = BOSS00(objw)->atk_rot_tar < 0.0f ? -1.0f : 1.0f;
    BOSS00(objw)->atk_rot_tar = dir * BOSS00(objw)->atk_rot_tar_def;
}

static void htSetTkEffSmoke(OBJWORK *objw, s32 opt) {
    sceVu0IVECTOR col;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;

    if (opt) {
        SETVEC(col, 255, 255, 255, 128);
        EffectParamObj.noseSmokeType = 1;
    } else {
        SETVEC(col, 255, 64, 0, 128);
        EffectParamObj.noseSmokeType = 3;
    }
    sceVu0CopyVector(pos, BOSS00(objw)->nose2_pos);
    sceVu0SubVector(vec, BOSS00(objw)->nose3_pos, BOSS00(objw)->nose2_pos);
    sceVu0Normalize(vec, vec);
    pos[0] += vec[0] * 70.0f;
    pos[1] += vec[1] * 70.0f;
    pos[2] += vec[2] * 70.0f;
    sceVu0CopyVector(EffectParamObj.smokePos, pos);
    sceVu0CopyVector(EffectParamObj.smokeDirec, vec);
    EffectParamObj.noseSmokeLife = 24;
    EffectParamObj.noseSmoke_colR = col[0];
    EffectParamObj.noseSmoke_colG = col[1];
    EffectParamObj.noseSmoke_colB = col[2];
    EffectParamObj.noseSmoke_colA = col[3];
    TkAddEffect(18);
}

static void htSetTkEffSmokeB(OBJWORK *objw, s32 opt) {
    sceVu0IVECTOR col;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR offset;
    sceVu0FVECTOR org = { 0.0f, 15.0f, -90.0f, 1.0f };
    sceVu0FMATRIX m;
    f32 rot = -1.570796f;
    s32 i;

    SETVEC(col, 255, 64, 0, 128);
    EffectParamObj.noseSmokeType = 3;
    for (i = 0; i < 5; i++) {
        sceVu0UnitMatrix(m);
        sceVu0RotMatrixY(m, m, rot);
        sceVu0ApplyMatrix(offset, m, org);
        htCalcEffPos(objw, pos, offset);
        sceVu0SubVector(vec, pos, objw->posi);
        sceVu0Normalize(vec, vec);
        sceVu0CopyVector(EffectParamObj.smokePos, pos);
        sceVu0CopyVector(EffectParamObj.smokeDirec, vec);
        EffectParamObj.noseSmoke_colR = col[0];
        EffectParamObj.noseSmoke_colG = col[1];
        EffectParamObj.noseSmoke_colB = col[2];
        EffectParamObj.noseSmoke_colA = col[3];
        TkAddEffect(18);
        rot = htRotateRot(rot, 0.6283184f);
    }
}

static void htHitCheckBoss00(OBJWORK *objw) {
    sceVu0FVECTOR v;
    OBJWORK *balloon;

    if (htHitCheckBalloonCmn7(BOSS00(objw)->weak_pos, BOSS00(objw)->hit_range_weak,
                              BOSS00(objw)->ref_move_vec) != 0) {
        htSoundSEKeyOFF(&BOSS00(objw)->se_roulet);
        objw->bun0 = 8;
    } else if ((balloon = htHitCheckReflect2(BOSS00(objw)->ref_pos, BOSS00(objw)->hit_range)) != NULL) {
        htSoundSEKeyOFF(&BOSS00(objw)->se_roulet);
        abSetEbWaveA(balloon->posi, 1.0f);
        htSoundSEKeyOn(0x1401406A00601L, objw->posi, 0, NULL);
        sceVu0CopyVector(v, balloon->spd);
        v[0] *= -1.0f;
        v[1] *= -1.0f;
        v[2] *= -1.0f;
        sceVu0Normalize(BOSS00(objw)->ref_spd_vec, v);
        BOSS00(objw)->ref_spd = BOSS00(objw)->ref_spd_def;
        BOSS00(objw)->ref_grav = BOSS00(objw)->ref_grav_def;
        BOSS00(objw)->ref_move_inter = 120.0f;
        BOSS00(objw)->f_slot_stop = 1;
        BOSS00(objw)->atk_rot_tar *= -1.0f;
        BOSS00(objw)->ref_ret_count = 0;
        BOSS00(objw)->f_heart_count++;
        if (BOSS00(objw)->f_heart_count >= 7 && (htGetRand() & 1) != 0) {
            BOSS00(objw)->f_heart_count = 0;
            htSetItem();
        }
        if (BOSS00(objw)->mode_sub_sub == 0) {
            BOSS00(objw)->mode_sub_sub = 8;
        }
    }
}

static void htJigenRandom(s32 *fl_jigen, s32 max, s32 st, s32 child_max) {
    s32 tbl[16] = { 0, 1, 2, 0, 0, 1, 2, 1, 0, 1, 2, 2, 0, 1, 2, 0 };
    s32 i;

    for (i = 0; i < max; i++) {
        fl_jigen[i] = 0;
    }
    if (child_max) {
        s32 rnd = htGetRand() & 15;
        s32 index = tbl[rnd];

        index += st;
        fl_jigen[index] = 1;
    }
}

static void htJigenControlBoss00(s32 *fl_jigen, s32 max, s32 chk_st, s32 chk_max, s32 child_max) {
    s32 next;
    s32 i;
    OBJWORK *objw;
    s32 checked;
    s32 children;

    if (child_max != 0) {
        checked = 0;
        children = 0;
        next = 0;
        i = 0;
        while ((objw = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
            if (i >= chk_st) {
                if (objw->bun0 != 0 && OkChkJChild(objw) == 0) {
                    children++;
                }
                checked++;
            }
            i++;
            if (children >= child_max)
                break;
            if (checked >= chk_max)
                break;
            if (i >= max)
                break;
        }
        if (children == child_max) {
            return;
        }
    }
    next = 0;
    i = 0;
    while ((objw = OkGetOBJWORKD(3, 0x1000, next, &next)) != NULL) {
        if (fl_jigen[i] == 0) {
            OkSetZRest(objw);
        } else {
            OkSetZBorn(objw);
        }
        i++;
        if (i >= max) {
            break;
        }
    }
}

void htSetBoss00(void) {
    s32 i;
    OBJWORK *objw;
    f32 dir;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL) {
        return;
    }
    objw->stat0 = 7;
    objw->stat1 = 35;
    objw->bun0 = 1;
    objw->bun1 = 1;
    objw->prty = 1;
    ht_g_boss->f_momet = kzCheckGenju();
    objw->rtw.rtp = GetMichiAdrs(0);
    BOSS00(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, BOSS00(objw)->rt_max / 2);
    BOSS00(objw)->sfx_boss = GetSfxObjectData(860);
    SetObjClipFlag(BOSS00(objw)->sfx_boss, 0);
    // Both SetActIp calls are present at 0x134C98 and 0x134CB0.
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->posi[0] = 0.0f;
    objw->posi[1] = -100.0f;
    objw->posi[2] = 0.0f;
    objw->posi[3] = 1.0f;
    BOSS00(objw)->atk_rot_tar_def = 0.015f;
    BOSS00(objw)->y_limit = 0.0f;
    BOSS00(objw)->f_clut_anm = 0;
    BOSS00(objw)->ref_move_len = 100.0f;
    BOSS00(objw)->fly_y_def = objw->posi[1];
    BOSS00(objw)->fly_high = 50.0f;
    BOSS00(objw)->fly_dd = 0.0f;
    BOSS00(objw)->ref_move_dd = 0.0f;
    BOSS00(objw)->f_nail_spd_up_count = 0;
    BOSS00(objw)->f_heart_count = 0;
    BOSS00(objw)->fall_g = 0.4f;
    BOSS00(objw)->weak_offset[0] = 0.0f;
    BOSS00(objw)->weak_offset[1] = 10.0f;
    BOSS00(objw)->weak_offset[2] = 110.0f;
    BOSS00(objw)->hit_range_weak = 74.0f;
    BOSS00(objw)->ref_offset[0] = 0.0f;
    BOSS00(objw)->ref_offset[1] = -35.0f;
    BOSS00(objw)->ref_offset[2] = 20.0f;
    BOSS00(objw)->hit_range = 130.0f;
    BOSS00(objw)->f_hit_view = 0;
    BOSS00(objw)->f_slot_stop = 0;
    BOSS00(objw)->f_bound = 0;
    BOSS00(objw)->hit_spd_mul = 120.0f;
    BOSS00(objw)->hit_div = 10.0f;
    BOSS00(objw)->next_bound = 5;
    BOSS00(objw)->f_slot = 0;
    BOSS00(objw)->anger_wait = 30;
    BOSS00(objw)->hand_set_wait = 30;
    BOSS00(objw)->ref_spd_def = 6.5f;
    BOSS00(objw)->ref_grav_def = -0.125f;
    BOSS00(objw)->f_anger_end = 0;
    dir = (htGetRand() & 1) ? -1.0f : 1.0f;
    BOSS00(objw)->atk_dat[0].rot_tar = 0.015f;
    BOSS00(objw)->atk_dat[0].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[0].ydd = 0.03f;
    BOSS00(objw)->atk_dat[0].next_bound = 3;
    BOSS00(objw)->atk_dat[1].rot_tar = 0.015f;
    BOSS00(objw)->atk_dat[1].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[1].ydd = 0.03f;
    BOSS00(objw)->atk_dat[1].next_bound = 3;
    dir *= -1.0f;
    BOSS00(objw)->atk_dat[2].rot_tar = 0.022f;
    BOSS00(objw)->atk_dat[2].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[2].ydd = 0.03f;
    BOSS00(objw)->atk_dat[2].next_bound = 2;
    dir *= -1.0f;
    BOSS00(objw)->atk_dat[3].rot_tar = 0.04f;
    BOSS00(objw)->atk_dat[3].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[3].ydd = 0.033f;
    BOSS00(objw)->atk_dat[3].next_bound = 1;
    dir = (htGetRand() & 1) ? -1.0f : 1.0f;
    BOSS00(objw)->atk_dat[4].rot_tar = 0.011f;
    BOSS00(objw)->atk_dat[4].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[4].ydd = 0.024f;
    dir *= -1.0f;
    BOSS00(objw)->atk_dat[5].rot_tar = 0.011f;
    BOSS00(objw)->atk_dat[5].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[5].ydd = 0.024f;
    dir *= -1.0f;
    BOSS00(objw)->atk_dat[6].rot_tar = 0.015f;
    BOSS00(objw)->atk_dat[6].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[6].ydd = 0.024f;
    dir *= -1.0f;
    BOSS00(objw)->atk_dat[7].rot_tar = 0.015f;
    BOSS00(objw)->atk_dat[7].rot_st = dir * 0.001f;
    BOSS00(objw)->atk_dat[7].ydd = 0.06f;
    BOSS00(objw)->top[0] = NULL;
    BOSS00(objw)->top[1] = NULL;
    BOSS00(objw)->top[2] = NULL;
    BOSS00(objw)->top[3] = NULL;
    BOSS00(objw)->voice.count = 3;
    BOSS00(objw)->voice.inter = 10;
    BOSS00(objw)->voice.d_pitch = 0;
    BOSS00(objw)->voice.d_vol = -0.075f;
    BOSS00(objw)->hit_damage = 0;
    BOSS00(objw)->hit_2nd = 4;
    BOSS00(objw)->hit_max = 8;
    htRestartBossLoad(objw, &BOSS00(objw)->hit_damage);
    BOSS00(objw)->j_st = 0;
    BOSS00(objw)->zako_max = 0;
    for (i = 0; i < 8; i++) {
        BOSS00(objw)->fl_jigen[i] = 0;
    }
    htDeleteZakoCmn();
    if (ht_g_boss->f_boss_ed == 1) {
        objw->bun1 = 0;
        objw->bun0 = 0;
        return;
    }
    for (i = 0; i < 3; i++) {
        BOSS00(objw)->hand[i] = htSetBoss00Hand(objw, i);
    }
}

static void htDrawBoss00(OBJWORK *objw) {
    f32 weak_clut;

    weak_clut = BOSS00(objw)->weak_clut;
    if (weak_clut > 1.0f) {
        weak_clut--;
        SetSfxVariationClut(BOSS00(objw)->sfx_boss, 1u, 2u, weak_clut);
    } else {
        SetSfxVariationClut(BOSS00(objw)->sfx_boss, 0u, 1u, weak_clut);
    }
    htDrawModel2(objw, BOSS00(objw)->sfx_boss, objw->posi, objw->rot, 1.0f, 1);
}

static void htDrawEffBoss00(OBJWORK *objw) {
    abSetShadow(objw->posi, BOSS00(objw)->sfx_boss);
}

static void htBoss00PupWaitInit(OBJWORK *objw) {
    objw->draw = htDrawBoss00;
    BOSS00(objw)->atk_rot_tar_def = BOSS00(objw)->atk_dat[0].rot_tar;
    BOSS00(objw)->atk_rot_tar = BOSS00(objw)->atk_dat[0].rot_st;
    BOSS00(objw)->atk_high_dd = BOSS00(objw)->atk_dat[0].ydd;
    BOSS00(objw)->next_bound = BOSS00(objw)->atk_dat[0].next_bound;
    objw->bun1 = 0;
    objw->bun0++;
}

static void htBoss00PupWait(OBJWORK *objw) {
    sceVu0FVECTOR rot; // Inferred alongside pup_pos at sp+0x10.
    sceVu0FVECTOR pos;
    f32 dy;

    htBoss00Sub(objw);
    sceVu0CopyVector(pos, ht_g_boss->pup_pos);
    sceVu0CopyVector(objw->rot, ht_g_boss->pup_rot);
    if (ht_g_boss->f_game_boss == 1) {
        objw->draw = htDrawBoss00;
    } else {
        objw->draw = NULL;
    }
    if ((ht_g_boss->f_pup_eff & 1) != 0) {
        ht_g_boss->f_pup_eff = 0;
        htSetTkEffSmoke(objw, 1);
    }
    if ((ht_g_boss->f_pup_eff & 2) != 0) {
        BOSS00(objw)->fly_dd = htRotateRot(BOSS00(objw)->fly_dd, BOSS00(objw)->atk_high_dd);
        dy = sinf(BOSS00(objw)->fly_dd);
        objw->freg0 = BOSS00(objw)->fly_high * dy;
        objw->posi[1] = pos[1] + objw->freg0;
        if (objw->posi[1] > BOSS00(objw)->y_limit) {
            objw->posi[1] = BOSS00(objw)->y_limit;
        }
    } else {
        objw->posi[1] = pos[1];
    }
    if ((ht_g_boss->f_pup_eff & 4) != 0) {
        ht_g_boss->f_pup_eff &= -5;
        objw->bun1 = 17;
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (hr_pt_check() == 0) {
        objw->bun0++;
    }
}

static void htBoss00Init(OBJWORK *objw) {
    objw->draw = htDrawBoss00;
    htSetDamagePara(ht_g_boss, BOSS00(objw)->hit_damage, BOSS00(objw)->hit_max, BOSS00(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS00(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    objw->posi[0] = 0.0f;
    objw->posi[1] = -100.0f;
    objw->posi[2] = 0.0f;
    objw->posi[3] = 1.0f;
    htBoss00HandMainSet(BOSS00(objw)->hand[0], 180);
    htBoss00HandMainSet(BOSS00(objw)->hand[1], 180);
    htBoss00HandMainSet(BOSS00(objw)->hand[2], 180);
    objw->bun0++;
}

static void htBoss00MainInit(OBJWORK *objw) {
    s32 hit_damage;

    BOSS00(objw)->j_st = 0;
    BOSS00(objw)->zako_max = 2;
    BOSS00(objw)->ref_move_len = 100.0f;
    BOSS00(objw)->fly_y_def = objw->posi[1];
    BOSS00(objw)->fly_high = 50.0f;
    BOSS00(objw)->fly_dd = 0.0f;
    BOSS00(objw)->ref_move_dd = 0.0f;
    BOSS00(objw)->atk_rot = 0.0f;
    hit_damage = BOSS00(objw)->hit_damage;
    BOSS00(objw)->atk_rot_tar_def = BOSS00(objw)->atk_dat[hit_damage].rot_tar;
    BOSS00(objw)->atk_rot_tar = BOSS00(objw)->atk_dat[hit_damage].rot_st;
    BOSS00(objw)->atk_high_dd = BOSS00(objw)->atk_dat[hit_damage].ydd;
    BOSS00(objw)->next_bound = BOSS00(objw)->atk_dat[hit_damage].next_bound;
    objw->bun1 = 1;
    objw->bun0++;
}

static void htBoss00Main(OBJWORK *objw) {
    // Five vector slots before the saved registers. Only slots 1, 2 and 4 are accessed.
    sceVu0FVECTOR pos;
    sceVu0FVECTOR grav;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR check_pos;
    f32 ref_spd;
    s32 sign;
    f32 ref_grav;
    s32 next_sign;
    f32 dist2;

    htBoss00Sub(objw);
    sceVu0CopyVector(spd, BOSS00(objw)->ref_spd_vec);
    ref_spd = BOSS00(objw)->ref_spd;
    spd[0] *= ref_spd;
    spd[1] *= ref_spd;
    spd[2] *= ref_spd;
    sign = BOSS00(objw)->ref_spd < 0.0f ? -1 : 1;
    sceVu0CopyVector(grav, objw->posi);
    sceVu0Normalize(grav, grav);
    ref_grav = BOSS00(objw)->ref_grav;
    grav[0] *= ref_grav;
    grav[1] *= ref_grav;
    grav[2] *= ref_grav;
    objw->posi[1] = BOSS00(objw)->fly_y_def + objw->freg0 + spd[1];
    if (objw->posi[1] > BOSS00(objw)->y_limit) {
        objw->posi[1] = BOSS00(objw)->y_limit;
    }
    objw->posi[0] += spd[0];
    objw->posi[2] += spd[2];
    BOSS00(objw)->ref_spd += ref_grav;
    next_sign = BOSS00(objw)->ref_spd < 0.0f ? -1 : 1;
    if (sign * next_sign < 0) {
        sceVu0CopyVector(spd, objw->posi);
        sceVu0Normalize(BOSS00(objw)->ref_spd_vec, spd);
    }
    sceVu0CopyVector(check_pos, objw->posi);
    check_pos[1] = 0.0f;
    dist2 = sceVu0InnerProduct(check_pos, check_pos);
    if (ref_spd < 0.0f && dist2 < 25.0f) {
        if (BOSS00(objw)->ref_ret_count < 5) {
            sceVu0CopyVector(spd, BOSS00(objw)->ref_spd_vec);
            spd[0] *= -1.0f;
            spd[1] *= -1.0f;
            spd[2] *= -1.0f;
            sceVu0CopyVector(BOSS00(objw)->ref_spd_vec, spd);
            BOSS00(objw)->ref_spd *= -0.8f;
            BOSS00(objw)->ref_ret_count++;
        } else {
            objw->posi[0] = 0.0f;
            objw->posi[2] = 0.0f;
            BOSS00(objw)->ref_spd_vec[0] = 0.0f;
            BOSS00(objw)->ref_spd_vec[1] = 0.0f;
            BOSS00(objw)->ref_spd_vec[2] = 0.0f;
            BOSS00(objw)->ref_spd = 0.0f;
            BOSS00(objw)->ref_grav = 0.0f;
            BOSS00(objw)->ref_ret_count = 0;
        }
    }
    if (objw->bun0 == 5) {
        BOSS00(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS00(objw)->cam_pre_klo_spd);
    } else {
        BOSS00(objw)->cam_set = htCheckKloRtMuki(objw, 10, BOSS00(objw)->cam_pre_klo_spd);
    }
    if (htCheckTopExist() != 0) {
        BOSS00(objw)->cam_set = htCheckKloRtMuki(objw, 3, BOSS00(objw)->cam_pre_klo_spd);
    }
}

static void htBoss00Main2Init(OBJWORK *objw) {
    s32 hit_damage;

    BOSS00(objw)->j_st = 3;
    BOSS00(objw)->zako_max = 2;
    htHandSetAttackMode(BOSS00(objw)->hand[0]);
    htHandSetAttackMode(BOSS00(objw)->hand[1]);
    htHandSetAttackMode(BOSS00(objw)->hand[2]);
    BOSS00(objw)->atk_rot = 0.0f;
    hit_damage = BOSS00(objw)->hit_damage;
    BOSS00(objw)->atk_rot_tar_def = BOSS00(objw)->atk_dat[hit_damage].rot_tar;
    BOSS00(objw)->atk_rot_tar = BOSS00(objw)->atk_dat[hit_damage].rot_st;
    BOSS00(objw)->atk_high_dd = BOSS00(objw)->atk_dat[hit_damage].ydd;
    BOSS00(objw)->next_bound = BOSS00(objw)->atk_dat[hit_damage].next_bound;
    objw->bun1 = 3;
    objw->bun0++;
}

static void htBoss00HitInit(OBJWORK *objw) {
    sceVu0FVECTOR v;
    s32 extra;
    s32 hit_damage;

    abSetBosshitA(BOSS00(objw)->weak_pos);
    BOSS00(objw)->hit_damage++;
    if (BOSS00(objw)->hit_damage < BOSS00(objw)->hit_max && BOSS00(objw)->hit_damage >= BOSS00(objw)->hit_2nd) {
        extra = BOSS00(objw)->f_nail_spd_up_count - 1;
        extra = (extra >= 0) * extra;
        BOSS00(objw)->hit_damage += extra;
        if (BOSS00(objw)->hit_damage >= BOSS00(objw)->hit_max - 1) {
            BOSS00(objw)->hit_damage = BOSS00(objw)->hit_max - 1;
        }
    }
    BOSS00(objw)->f_nail_spd_up_count = 0;
    htSoundSEKeyOn(0xC80C804A0D700L, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&BOSS00(objw)->se_laugh);
    htSoundSEKeyOFF(&BOSS00(objw)->se_vox3);
    // Retail indexes atk_dat before testing hit_max, even on the final hit.
    hit_damage = BOSS00(objw)->hit_damage;
    BOSS00(objw)->atk_rot_tar_def = BOSS00(objw)->atk_dat[hit_damage].rot_tar;
    BOSS00(objw)->atk_rot_tar = BOSS00(objw)->atk_dat[hit_damage].rot_st;
    BOSS00(objw)->atk_high_dd = BOSS00(objw)->atk_dat[hit_damage].ydd;
    BOSS00(objw)->next_bound = BOSS00(objw)->atk_dat[hit_damage].next_bound;
    BOSS00(objw)->n_mot = 9;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    BOSS00(objw)->mode_sub_sub = 0;
    sceVu0CopyVector(BOSS00(objw)->tmp_pos, objw->posi);
    htBoss00HandHuttobiSet(BOSS00(objw)->hand[0], 180);
    htBoss00HandHuttobiSet(BOSS00(objw)->hand[1], 180);
    htBoss00HandHuttobiSet(BOSS00(objw)->hand[2], 180);
    sceVu0CopyVector(v, BOSS00(objw)->ref_move_vec);
    v[0] *= BOSS00(objw)->hit_spd_mul;
    v[1] *= BOSS00(objw)->hit_spd_mul;
    v[2] *= BOSS00(objw)->hit_spd_mul;
    sceVu0CopyVector(objw->spd, v);
    objw->reg0 = 0;
    objw->reg1 = 10;
    objw->bun0 += 2;
    BOSS00(objw)->cam_set = 7;
    if (BOSS00(objw)->hit_damage >= BOSS00(objw)->hit_max) {
        objw->bun0 = 23;
    } else if (BOSS00(objw)->hit_damage == BOSS00(objw)->hit_2nd ||
               BOSS00(objw)->hit_damage == BOSS00(objw)->hit_max - 1) {
        BOSS00(objw)->f_slot = 1;
        BOSS00(objw)->cam_set = 8;
        BOSS00(objw)->j_st = 0;
        BOSS00(objw)->zako_max = 0;
        htDeleteZakoCmn();
        htDeleteTopALL(objw);
    } else if (BOSS00(objw)->hit_damage >= BOSS00(objw)->hit_2nd) {
        BOSS00(objw)->f_slot = 1;
    }
}

static void htBoss00HitBeforeWait(OBJWORK *objw) {
    if (objw->reg1-- == 0) {
        objw->bun0++;
    }
}

static void htBoss00Hit(OBJWORK *objw) {
    sceVu0FVECTOR vec; // Inferred from the 0x10 local area and htBoss00HitInit.
    f32 x;
    f32 z;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->rot[1] = htRotateRot(objw->rot[1], 0.0785398f);
    x = objw->posi[0];
    z = objw->posi[2];
    if (x * x + z * z > 1960000.0f) {
        objw->bun0++;
    }
    objw->reg0++;
}

static void htBoss00HitAfterWait(OBJWORK *objw) {
    abSetEbWaveA(objw->posi, 3.0f);
    htSoundSEKeyOn(0xC80C804A0D704L, objw->posi, 0, NULL);
    objw->bun0++;
}

static void htBoss00HitReturnInit(OBJWORK *objw) {
    f32 hit_div;
    f32 rate;

    hit_div = BOSS00(objw)->hit_div;
    objw->reg0 *= (s32)hit_div;
    rate = 1.0f / (f32)objw->reg0;
    if (BOSS00(objw)->hit_damage < BOSS00(objw)->hit_2nd) {
        BOSS00(objw)->f_2nd_return = 0;
        objw->spd[0] /= -hit_div;
        objw->spd[2] /= -hit_div;
    } else {
        BOSS00(objw)->f_2nd_return = 1;
        objw->bun1 = 0;
        BOSS00(objw)->ref_spd_vec[0] = 0.0f;
        BOSS00(objw)->ref_spd_vec[1] = 0.0f;
        BOSS00(objw)->ref_spd_vec[2] = 0.0f;
        BOSS00(objw)->ref_spd = 0.0f;
        BOSS00(objw)->ref_grav = 0.0f;
        BOSS00(objw)->ref_ret_count = 0;
        objw->spd[0] = (0.0f - objw->posi[0]) * rate;
        objw->spd[2] = (0.0f - objw->posi[2]) * rate;
        BOSS00(objw)->tmp_pos[0] = 0.0f;
        BOSS00(objw)->tmp_pos[2] = 0.0f;
    }
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], BOSS00(objw)->fly_y_def, BOSS00(objw)->fall_g, objw->reg0);
    objw->freg1 = 12.566368f / (f32)objw->reg0;
    objw->freg2 = 6.283184f / (f32)objw->reg0;
    objw->freg4 = 0.0f;
    objw->bun0++;
}

static void htBoss00HitReturn(OBJWORK *objw) {
    sceVu0FVECTOR v;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot; // Inferred third vector after the direction and smoke position.
    OBJWORK *klonoa;
    f32 org;
    f32 dir;

    klonoa = GameGbl.klonoa;
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += BOSS00(objw)->fall_g;
    objw->rot[0] = htRotateRot(objw->rot[0], objw->freg1);
    if (BOSS00(objw)->f_2nd_return == 1) {
        sceVu0SubVector(v, klonoa->posi, objw->posi);
        v[1] = 0.0f;
        sceVu0Normalize(v, v);
        org = htVec2RotY(v);
        org = htRotateRot(org, 1.0471973f);
        objw->freg4 = htRotateRot(objw->freg4, objw->freg2);
        org -= objw->freg4;
        org = org < 0.0f ? -org : org;
        if (org > 0.3141592f) {
            objw->rot[1] = htRotateRot(objw->rot[1], objw->freg2);
        }
    } else {
        objw->rot[1] = htRotateRot(objw->rot[1], objw->freg2);
    }
    if (objw->reg0-- != 0) {
        return;
    }
    sceVu0CopyVector(pos, objw->posi);
    pos[1] += 50.0f;
    htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 8.0f);
    htCallAbEffectSmokeCirc(objw, pos, 8, -2.0f, 4.0f, 60, 4.0f);
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->rot[0] = 0.0f;
    sceVu0CopyVector(objw->posi, BOSS00(objw)->tmp_pos);
    objw->posi[1] = BOSS00(objw)->fly_y_def;
    BOSS00(objw)->ref_move_len = 100.0f;
    BOSS00(objw)->fly_high = 50.0f;
    BOSS00(objw)->fly_dd = 0.0f;
    BOSS00(objw)->ref_move_dd = 0.0f;
    if (BOSS00(objw)->f_slot == 0) {
        objw->reg0 = 350;
        dir = BOSS00(objw)->atk_rot_tar < 0.0f ? -1.0f : 1.0f;
        objw->freg3 = BOSS00(objw)->atk_rot_tar_def;
        BOSS00(objw)->atk_rot_tar_def = 0.15f;
        BOSS00(objw)->atk_rot_tar = dir * BOSS00(objw)->atk_rot_tar_def;
        BOSS00(objw)->atk_rot = BOSS00(objw)->atk_rot_tar;
        BOSS00(objw)->f_slot = 1;
        objw->bun0++;
        BOSS00(objw)->f_slot_stop = 0;
        BOSS00(objw)->cam_set = 6;
        htSoundSEKeyOn(0x3203206A0D70CL, objw->posi, 0, NULL);
        htSoundSEKeyOn(0xC80C81DA0D70EL, objw->posi, 0, &BOSS00(objw)->se_roulet);
    } else {
        objw->bun0 += 2;
    }
    if (BOSS00(objw)->f_2nd_return == 1) {
        sceVu0SubVector(v, klonoa->posi, objw->posi);
        v[1] = 0.0f;
        sceVu0Normalize(v, v);
        org = htVec2RotY(v);
        BOSS00(objw)->f_2nd_return = 1;
        objw->freg6 = htRotateRot(org, 1.0471973f);
        if (BOSS00(objw)->f_anger_end == 1) {
            htBoss00HandHuttobiReturnSet2(BOSS00(objw)->hand[0], 60);
            htBoss00HandHuttobiReturnSet2(BOSS00(objw)->hand[1], 60);
            htBoss00HandHuttobiReturnSet2(BOSS00(objw)->hand[2], 60);
        } else {
            htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[0], 60);
            htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[1], 60);
            htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[2], 60);
        }
    } else {
        htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[0], 60);
        htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[1], 60);
        htBoss00HandHuttobiReturnSet(BOSS00(objw)->hand[2], 60);
    }
}

static void htBoss00HitEndWait(OBJWORK *objw) {
    objw->rot[1] = htRotateRot(objw->rot[1], BOSS00(objw)->atk_rot);
    if (objw->reg0-- == 0) {
        objw->bun0++;
    } else if (BOSS00(objw)->f_slot_stop == 1) {
        BOSS00(objw)->f_slot_stop = 0;
        objw->bun0++;
    }
    if (objw->reg0 % 40 == 0) {
        htSoundSEKeyOn(0x3203206A0D70CL, objw->posi, 0, NULL);
    }
}

static void htBoss00HitEndWait2Init(OBJWORK *objw) {
    f32 dir;
    f32 rate;

    dir = BOSS00(objw)->atk_rot_tar < 0.0f ? -1.0f : 1.0f;
    BOSS00(objw)->atk_rot_tar_def = objw->freg3;
    BOSS00(objw)->atk_rot_tar = dir * BOSS00(objw)->atk_rot_tar_def;
    objw->reg0 = 60;
    BOSS00(objw)->f_slot = 0;
    htSoundSEKeyOFF(&BOSS00(objw)->se_roulet);
    if (BOSS00(objw)->f_2nd_return == 1) {
        rate = 1.0f / (f32)objw->reg0;
        objw->freg6 -= objw->rot[1];
        objw->freg6 *= rate;
    }
    objw->bun0++;
}

static void htBoss00HitEndWait2(OBJWORK *objw) {
    if (BOSS00(objw)->f_2nd_return == 1) {
        objw->rot[1] = htRotateRot(objw->rot[1], objw->freg6);
    }
    if (objw->reg0-- == 0) {
        objw->bun0++;
    }
}

static void htBoss00HitEnd(OBJWORK *objw) {
    objw->bun1 = 1;
    if (BOSS00(objw)->hit_damage < BOSS00(objw)->hit_2nd) {
        BOSS00(objw)->j_st = 0;
        BOSS00(objw)->zako_max = 2;
        objw->bun0 = 5;
    } else if (BOSS00(objw)->hit_damage == BOSS00(objw)->hit_max - 1) {
        objw->bun0 = 19;
    } else if (BOSS00(objw)->f_anger_end == 0) {
        objw->bun0 = 18;
    } else {
        BOSS00(objw)->j_st = 3;
        BOSS00(objw)->zako_max = 2;
        objw->bun0 = 21;
    }
}

static void htBoss00Init2(OBJWORK *objw) {
    objw->draw = htDrawBoss00;
    htSetDamagePara(ht_g_boss, BOSS00(objw)->hit_damage, BOSS00(objw)->hit_max, BOSS00(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS00(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    htBoss00HandMainSet(BOSS00(objw)->hand[0], 3);
    htBoss00HandMainSet(BOSS00(objw)->hand[1], 3);
    htBoss00HandMainSet(BOSS00(objw)->hand[2], 3);
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->posi[0] = 0.0f;
    objw->posi[1] = BOSS00(objw)->fly_y_def;
    objw->posi[2] = 0.0f;
    objw->posi[3] = 1.0f;
    objw->bun0++;
    BOSS00(objw)->j_st = 3;
}

static void htBoss00AngerInit(OBJWORK *objw) {
    htDeleteTopALL(objw);
    BOSS00(objw)->f_clut_anm = 1;
    BOSS00(objw)->cam_set = 8;
    objw->bun1 = 4;
    objw->bun0++;
}

static void htBoss00Anger(OBJWORK *objw) {
    htBoss00Sub(objw);
}

static void htBoss00HitReturn2Init(OBJWORK *objw) {
    objw->bun1 = 13;
    objw->bun0++;
}

static void htBoss00HitReturn2(OBJWORK *objw) {
    htBoss00Sub(objw);
}

static void htBoss00ExplosionInit(OBJWORK *objw) {
    BOSS00(objw)->j_st = 0;
    BOSS00(objw)->zako_max = 0;
    htDeleteZakoCmn();
    htDeleteHtItem();
    objw->dreff = NULL;
    BOSS00(objw)->cam_set = 13;
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 500.0f, objw->reg0);
    objw->bun0++;
    if (GameGbl.kloLife[0] != 0) {
        ht_g_boss->f_boss_ed = 1;
    }
}

static void htBoss00ExplosionBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        htBoss00HandDel(BOSS00(objw)->hand[0]);
        htBoss00HandDel(BOSS00(objw)->hand[1]);
        htBoss00HandDel(BOSS00(objw)->hand[2]);
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss00Explosion(OBJWORK *objw) {
    s32 interval;

    interval = 60;
    if (objw->reg0++ % interval == 0) {
        abSetExplosion(-1, objw->posi);
        if (objw->reg0 > 240) {
            objw->draw = NULL;
            objw->dreff = NULL;
            objw->bun0++;
            objw->reg0 = 280;
            kzVisionClearOn();
            ht_g_boss->f_meter = 0;
        }
    }
}

static void htBoss00ExplosionEndInit(OBJWORK *objw) {
    if (objw->reg0 == 120) {
        hSndFadeOutAll(120);
    }
    if (ht_g_boss->f_momet == 0 && objw->reg0 == 60) {
        nkSetFilterObj(3, 65, 0);
    }
    if (objw->reg0-- == 0) {
        objw->bun0++;
    }
}

static void htBoss00ExplosionEnd(OBJWORK *objw) {
    if (ht_g_boss->f_momet == 1) {
        kzGenjuRetrySelectOn();
    } else {
        OkSetSwitchFlag(4, 0);
    }
    objw->bun0++;
}

static void htCamControl0(OBJWORK *objw) {
    OBJWORK *klonoa;
    s32 cam_set;

    if (GameGbl.cam.mode != 7) {
        klonoa = GameGbl.klonoa;
        cam_set = BOSS00(objw)->cam_set;
        if (BOSS00(objw)->cam_now != cam_set) {
            GameGbl.cam.mode = 10;
            SetBossCamTbl(cam_set);
            BOSS00(objw)->cam_now = cam_set;
        }
        BOSS00(objw)->cam_pre_klo_spd = GetMichinori(&klonoa->rtw);
    }
}

void htBoss00(OBJWORK *objw) {
    GetObjMatrixTrans(BOSS00(objw)->sfx_boss, 3, BOSS00(objw)->nose1_pos);
    GetObjMatrixTrans(BOSS00(objw)->sfx_boss, 4, BOSS00(objw)->nose2_pos);
    GetObjMatrixTrans(BOSS00(objw)->sfx_boss, 5, BOSS00(objw)->nose3_pos);
    htCalcAtkRotTar(objw);
    ObjBoss00Tbl[objw->bun0](objw);
    BOSS00(objw)->weak_clut_st = htRotateRot(BOSS00(objw)->weak_clut_st, 0.1570796f);
    BOSS00(objw)->weak_clut = (sinf(BOSS00(objw)->weak_clut_st) + 1.0f) * 0.85f;
    htCalcWeakReflectPos(objw);
    htHitCheckBoss00(objw);
    htJigenRandom(BOSS00(objw)->fl_jigen, 8, BOSS00(objw)->j_st, BOSS00(objw)->zako_max);
    htJigenControlBoss00(BOSS00(objw)->fl_jigen, 8, BOSS00(objw)->j_st, 3, BOSS00(objw)->zako_max);
    htCamControl0(objw);
    htSetDamageParaNow(ht_g_boss, BOSS00(objw)->hit_damage);
}

static void htBoss00SubFly00(OBJWORK *objw) {
    f32 dy;

    BOSS00(objw)->fly_dd = htRotateRot(BOSS00(objw)->fly_dd, BOSS00(objw)->atk_high_dd);
    dy = sinf(BOSS00(objw)->fly_dd);
    objw->freg0 = BOSS00(objw)->fly_high * dy;
    objw->rot[1] = htRotateRot(objw->rot[1], BOSS00(objw)->atk_rot);
    if (BOSS00(objw)->f_bound == 0) {
        if (dy < -0.95f) {
            BOSS00(objw)->f_bound = 1;
        }
    } else if (dy > 0.95f) {
        BOSS00(objw)->f_bound = 0;
        BOSS00(objw)->n_bound++;
        if (BOSS00(objw)->n_bound > BOSS00(objw)->next_bound) {
            BOSS00(objw)->mode_sub_sub = 1;
            BOSS00(objw)->n_bound = 0;
        }
    }
    htBoss00SubSub(objw);
}

static void htBoss00SubFly10(OBJWORK *objw) {
    f32 dy;

    BOSS00(objw)->fly_dd = htRotateRot(BOSS00(objw)->fly_dd, BOSS00(objw)->atk_high_dd);
    dy = sinf(BOSS00(objw)->fly_dd);
    objw->freg0 = BOSS00(objw)->fly_high * dy;
    objw->rot[1] = htRotateRot(objw->rot[1], BOSS00(objw)->atk_rot);
    if (BOSS00(objw)->f_bound == 0) {
        if (dy < -0.95f) {
            BOSS00(objw)->f_bound = 1;
        }
    } else if (dy > 0.95f) {
        BOSS00(objw)->f_bound = 0;
        BOSS00(objw)->n_bound++;
    }
    htBoss00SubSub(objw);
}

static void htBoss00SubAttack00(OBJWORK *objw) {
    htSoundSEKeyOFF(&BOSS00(objw)->se_laugh);
    htSoundSEKeyOFF(&BOSS00(objw)->se_vox3);
    BOSS00(objw)->n_mot = 6;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    htSoundSEKeyOn(0xFFFFFFFF84A0D703L, objw->posi, 0, NULL);
    BOSS00(objw)->mode_sub_sub++;
}

static void htBoss00SubAttack01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        BOSS00(objw)->mode_sub_sub++;
    }
}

static void htBoss00SubAttack02(OBJWORK *objw) {
    sceVu0FVECTOR v;

    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        sceVu0CopyVector(v, objw->posi);
        objw->posi[1] -= 300.0f;
        htAttackTopSet(v, 1, 0);
        htAttackTopSet(v, -1, 0);
        htSoundSEKeyOn(0x3206406A0D70BL, objw->posi, 0, NULL);
        objw->reg0 = 60;
        BOSS00(objw)->mode_sub_sub++;
    }
}

static void htBoss00SubAttack03(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        BOSS00(objw)->mode_sub_sub++;
    }
}

static void htBoss00SubAttack04(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        BOSS00(objw)->mode_sub_sub++;
    }
}

static void htBoss00SubAttack05(OBJWORK *objw) {
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    BOSS00(objw)->mode_sub_sub = 0;
}

static void htBoss00SubWarai00(OBJWORK *objw) {
    BOSS00(objw)->n_mot = 15;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    htSoundSEKeyOn(0xFFFFFFFF85A0D707L, objw->posi, 0, &BOSS00(objw)->se_laugh);
    htSoundSEKeyOn(0xC80C805A0D70DL, objw->posi, 0, &BOSS00(objw)->se_vox3);
    objw->reg0 = 120;
    BOSS00(objw)->mode_sub_sub++;
}

static void htBoss00SubWarai01(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS00(objw)->mode_sub_sub++;
    }
}

static void htBoss00SubWarai02(OBJWORK *objw) {
    BOSS00(objw)->n_mot = 2;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    BOSS00(objw)->mode_sub_sub = 0;
    htSoundSEKeyOFF(&BOSS00(objw)->se_laugh);
    htSoundSEKeyOFF(&BOSS00(objw)->se_vox3);
}

static void htBoss00SubAnger00(OBJWORK *objw) {
    htBoss00HandAngerSet(BOSS00(objw)->hand[0], BOSS00(objw)->anger_wait);
    htBoss00HandAngerSet(BOSS00(objw)->hand[1], BOSS00(objw)->anger_wait);
    htBoss00HandAngerSet(BOSS00(objw)->hand[2], BOSS00(objw)->anger_wait);
    BOSS00(objw)->n_mot = 3;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->bun1++;
}

static void htBoss00SubAnger01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        htSoundSEKeyOn(0xC80C804A0D705L, objw->posi, 0, NULL);
        if (BOSS00(objw)->hit_damage == BOSS00(objw)->hit_max - 1) {
            htSetTkEffSmoke(objw, 0);
            htSetTkEffSmokeB(objw, 0);
        } else {
            htSetTkEffSmoke(objw, 1);
        }
        objw->reg0 = BOSS00(objw)->anger_wait;
        objw->bun1++;
    }
}

static void htBoss00SubAnger02(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss00SubAnger03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot = 13;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss00SubAnger04(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->cam_set = 9;
        htBoss00HandNailSet(BOSS00(objw)->hand[0], 0);
        htBoss00HandNailSet(BOSS00(objw)->hand[1], 0);
        htBoss00HandNailSet(BOSS00(objw)->hand[2], 0);
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        htSoundDelayKeyON(0xC80C804A0D706L, objw->posi, 0, &BOSS00(objw)->voice);
        objw->bun1++;
    }
}

static void htBoss00SubAnger05(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot = 2;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        BOSS00(objw)->f_anger_end = 1;
        objw->bun1++;
    }
}

static void htBoss00SubHandSet00(OBJWORK *objw) {
    htBoss00HandPosSetSet(BOSS00(objw)->hand[0], BOSS00(objw)->hand_set_wait);
    htBoss00HandPosSetSet(BOSS00(objw)->hand[1], BOSS00(objw)->hand_set_wait);
    htBoss00HandPosSetSet(BOSS00(objw)->hand[2], BOSS00(objw)->hand_set_wait);
    objw->reg0 = 40;
    objw->bun1++;
}

static void htBoss00SubHandSet01(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->bun1++;
    }
}

static void htBoss00SubHandSet02(OBJWORK *objw) {
    objw->bun0 = 6;
}

static void htBoss00SubHitRet00(OBJWORK *objw) {
    htBoss00HandPosSetSet(BOSS00(objw)->hand[0], BOSS00(objw)->hand_set_wait);
    htBoss00HandPosSetSet(BOSS00(objw)->hand[1], BOSS00(objw)->hand_set_wait);
    htBoss00HandPosSetSet(BOSS00(objw)->hand[2], BOSS00(objw)->hand_set_wait);
    objw->reg0 = 40;
    objw->bun1++;
}

static void htBoss00SubHitRet01(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->bun1++;
    }
}

static void htBoss00SubHitRet02(OBJWORK *objw) {
    objw->bun0 = 6;
}

static void htBoss00SubPupAnger00(OBJWORK *objw) {
    BOSS00(objw)->n_mot = 13;
    SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
    objw->bun1++;
}

static void htBoss00SubPupAnger01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot++;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        htSoundDelayKeyON(0xC80C804A0D706L, objw->posi, 0, &BOSS00(objw)->voice);
        objw->bun1++;
    }
}

static void htBoss00SubPupAnger02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS00(objw)->sfx_boss) != 0) {
        BOSS00(objw)->n_mot = 2;
        SetActIp(BOSS00(objw)->sfx_boss, BOSS00(objw)->n_mot);
        objw->bun1 = 0;
    }
}

static void htBoss00Sub(OBJWORK *objw) {
    ObjBoss00SubTbl[objw->bun1](objw);
}

static void htBoss00SubSub(OBJWORK *objw) {
    ObjBoss00SubSubTbl[BOSS00(objw)->mode_sub_sub](objw);
}

static void htCalcHandPos(OBJWORK *objw, sceVu0FVECTOR apos, sceVu0FVECTOR arot, sceVu0FVECTOR pos, sceVu0FVECTOR off_org) {
    sceVu0FVECTOR offset; // Inferred first vector. The rotated offset starts at sp+0x10.
    sceVu0FVECTOR v;
    sceVu0FMATRIX m;

    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, arot[2]);
    sceVu0RotMatrixX(m, m, arot[0]);
    sceVu0RotMatrixY(m, m, arot[1]);
    sceVu0ApplyMatrix(v, m, off_org);
    pos[0] = apos[0] + v[0];
    pos[1] = apos[1] + v[1];
    pos[2] = apos[2] + v[2];
}

static OBJWORK *htSetBoss00Hand(OBJWORK *boss, s32 n) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL) {
        return NULL;
    }
    objw->stat0 = 7;
    objw->stat1 = 36;
    objw->bun0 = 1;
    HAND00(objw)->boss = boss;
    HAND00(objw)->me_num = n;
    HAND00(objw)->sfx_hand = GetSfxObjectData(861);
    SetObjClipFlag(HAND00(objw)->sfx_hand, 0);
    SetActIp(HAND00(objw)->sfx_hand, 1);
    HAND00(objw)->fall_g = 0.4f;
    HAND00(objw)->mvec[0] = 0.0f;
    HAND00(objw)->mvec[1] = 1.0f;
    HAND00(objw)->mvec[2] = 0.0f;
    HAND00(objw)->hit_range_len = 150.0f;
    HAND00(objw)->hit_range_wid = 22.0f;
    HAND00(objw)->ref_high = 5.0f;
    switch (n) {
    case 0:
        HAND00(objw)->offset1[0] = 0.0f;
        HAND00(objw)->offset1[1] = -65.0f;
        HAND00(objw)->offset1[2] = -115.0f;
        HAND00(objw)->offset2[0] = 0.0f;
        HAND00(objw)->offset2[1] = -50.0f;
        HAND00(objw)->offset2[2] = -225.0f;
        break;
    case 1:
        HAND00(objw)->offset1[0] = 100.0f;
        HAND00(objw)->offset1[1] = -65.0f;
        HAND00(objw)->offset1[2] = 55.0f;
        HAND00(objw)->offset2[0] = 190.0f;
        HAND00(objw)->offset2[1] = -50.0f;
        HAND00(objw)->offset2[2] = 120.0f;
        break;
    case 2:
        HAND00(objw)->offset1[0] = -100.0f;
        HAND00(objw)->offset1[1] = -65.0f;
        HAND00(objw)->offset1[2] = 55.0f;
        HAND00(objw)->offset2[0] = -190.0f;
        HAND00(objw)->offset2[1] = -50.0f;
        HAND00(objw)->offset2[2] = 120.0f;
        break;
    }
    objw->freg0 = 1.0f;
    HAND00(objw)->f_bez = 0;
    return objw;
}

static void htDrawBoss00Hand(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss;
    f32 weak_clut;

    boss = HAND00(objw)->boss;
    weak_clut = HAND00(objw)->weak_clut;
    if (weak_clut > 1.0f) {
        weak_clut--;
        SetSfxVariationClut(HAND00(objw)->sfx_hand, 1u, 2u, weak_clut);
    } else {
        SetSfxVariationClut(HAND00(objw)->sfx_hand, 0u, 1u, weak_clut);
    }
    htDrawModel2(objw, HAND00(objw)->sfx_hand, objw->posi, objw->rot, 1.0f, 1);
    if (HAND00(objw)->f_bez == 1) {
        htCalcHandPos(objw, boss->posi, boss->rot, pos, HAND00(objw)->offset1);
        htBezPointSet3(HAND00(objw)->bez, objw->posi, pos, 20.0f, -40.0f);
        htDrawBezierAbeEffect(HAND00(objw)->bez, 10, 1, HAND00(objw)->bpos);
    }
}

static void htDrawEffBoss00Hand(OBJWORK *objw) {
    abSetShadow(objw->posi, HAND00(objw)->sfx_hand);
}

static void htHandSetAttackMode(OBJWORK *objw) {
    objw->bun0 = 5;
    SetActIp(HAND00(objw)->sfx_hand, 2);
}

static void htBoss00HandPupWait(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    OBJWORK *boss;

    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, boss->posi, boss->rot, objw->posi, HAND00(objw)->offset1);
    // Retail sets only Y before subtracting this vector.
    pos[1] = -200.0f;
    sceVu0SubVector(vec, objw->posi, pos);
    sceVu0Normalize(vec, vec);
    vec[0] *= 1000.0f;
    vec[1] *= 1000.0f;
    vec[2] *= 1000.0f;
    htCalcRotTarget(objw->posi, vec, objw->rot);
    if (ht_g_boss->f_game_boss == 1) {
        objw->draw = htDrawBoss00Hand;
    } else {
        objw->draw = NULL;
    }
}

static void htBoss00HandMainSet(OBJWORK *objw, s32 opt) {
    objw->bun0 = 2;
}

static void htBoss00HandInit(OBJWORK *objw) {
    objw->draw = htDrawBoss00Hand;
    objw->dreff = htDrawEffBoss00Hand;
    objw->bun0++;
}

static void htBoss00HandMainInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss00HandMain(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    OBJWORK *boss;

    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, boss->posi, boss->rot, objw->posi, HAND00(objw)->offset1);
    // Retail sets only Y before subtracting this vector.
    pos[1] = -200.0f;
    sceVu0SubVector(vec, objw->posi, pos);
    sceVu0Normalize(vec, vec);
    vec[0] *= 1000.0f;
    vec[1] *= 1000.0f;
    vec[2] *= 1000.0f;
    htCalcRotTarget(objw->posi, vec, objw->rot);
}

static void htBoss00HandMain2Init(OBJWORK *objw) {
    BOSS00(HAND00(objw)->boss)->f_nail_spd_up_count = 0;
    HAND00(objw)->axis_pos[0] = 0.0f;
    HAND00(objw)->axis_pos[1] = 0.0f;
    HAND00(objw)->axis_pos[2] = 0.0f;
    objw->bun0++;
}

static void htBoss00HandMain2(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    OBJWORK *klonoa;
    OBJWORK *boss;
    sceVu0FVECTOR klo_pos;
    OBJWORK *balloon;
    f32 dir;

    klonoa = GameGbl.klonoa;
    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, HAND00(objw)->axis_pos, boss->rot, objw->posi, HAND00(objw)->offset2);
    sceVu0CopyVector(pos, boss->posi);
    pos[1] *= objw->freg0;
    sceVu0SubVector(vec, objw->posi, pos);
    sceVu0Normalize(vec, vec);
    vec[0] *= 1000.0f;
    vec[1] *= 1000.0f;
    vec[2] *= 1000.0f;
    htCalcRotTargetBoss00(objw->posi, vec, objw->rot);
    {
        sceVu0FVECTOR rvec;
        sceVu0FVECTOR spd;

        sceVu0CopyVector(klo_pos, klonoa->posi);
        klo_pos[1] -= 32.0f;
        if (htHitCheckPntLineRetVec(klo_pos, objw->posi, vec, HAND00(objw)->hit_range_len,
                                    HAND00(objw)->hit_range_wid, rvec) == 1) {
            GetMichiVec(&klonoa->rtw, spd);
            sceVu0Normalize(spd, spd);
            if (sceVu0InnerProduct(spd, rvec) < 0.0f) {
                klonoa->hitram |= 2;
            } else {
                klonoa->hitram |= 1;
            }
        }
    }
    if (HAND00(objw)->ref_wait == 0) {
        sceVu0FVECTOR balloon_vec;
        sceVu0FVECTOR hand_vec;

        if ((balloon = htHitCheckBalloonCmn6(objw->posi, vec, HAND00(objw)->hit_range_len,
                                             HAND00(objw)->hit_range_wid)) == NULL) {
            return;
        }
        ((ZAKO_WORK *)balloon->work)->flag2 |= 2;
        // All three loads use balloon X at 0x137D78, 0x137D88 and 0x137D98.
        vec[0] = balloon->posi[0] - objw->posi[0];
        vec[1] = balloon->posi[0] - objw->posi[1];
        vec[2] = balloon->posi[0] - objw->posi[2];
        sceVu0Normalize(vec, vec);
        sceVu0Normalize(balloon_vec, balloon->spd);
        sceVu0SubVector(hand_vec, objw->posi, HAND00(objw)->last_pos);
        sceVu0Normalize(hand_vec, hand_vec);
        if (sceVu0InnerProduct(hand_vec, balloon_vec) < 0.0f) {
            dir = BOSS00(boss)->atk_rot_tar < 0.0f ? 1.0f : -1.0f;
            BOSS00(boss)->atk_rot = 0.00785398f * dir;
            BOSS00(boss)->atk_rot_tar_def = 0.00785398f;
            BOSS00(boss)->atk_rot_tar = dir * BOSS00(boss)->atk_rot_tar_def;
            BOSS00(boss)->f_nail_spd_up_count = 0;
        } else {
            BOSS00(boss)->atk_rot_tar_def *= 1.5f;
            BOSS00(boss)->f_nail_spd_up_count++;
            if ((htGetRand() & 1) != 0) {
                htSetItem();
            }
        }
        HAND00(objw)->ref_wait = 60;
        balloon->spd[0] = -2.0f * vec[0];
        balloon->spd[1] = -5.0f;
        balloon->spd[2] = -2.0f * vec[2];
        abSetEbWaveA(balloon->posi, 1.0f);
        htSoundSEKeyOn(0x1401406A00601L, objw->posi, 0, NULL);
    } else {
        HAND00(objw)->ref_wait--;
    }
}

static void htBoss00HandAngerSet(OBJWORK *objw, s32 opt) {
    objw->bun0 = 7;
    objw->freg0 = 0.66f;
    HAND00(objw)->time_anger = opt;
}

static void htBoss00HandAngerInit(OBJWORK *objw) {
    s32 i;
    sceVu0FVECTOR origin;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR target;
    sceVu0FVECTOR rot; // Inferred fifth vector before the saves at sp+0x50.
    OBJWORK *boss;
    f32 rate;

    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, boss->posi, boss->rot, pos, HAND00(objw)->offset1);
    sceVu0CopyVector(target, pos);
    rate = 1.0f / (f32)HAND00(objw)->time_anger;
    pos[0] *= 1.5f;
    pos[1] *= 1.5f;
    pos[2] *= 1.5f;
    sceVu0SubVector(objw->spd, pos, objw->posi);
    objw->spd[0] *= rate;
    objw->spd[1] *= rate;
    objw->spd[2] *= rate;
    target[1] = 60.0f;
    origin[0] = boss->posi[0];
    origin[1] = target[1] + HAND00(objw)->mukiy;
    origin[2] = boss->posi[2];
    sceVu0SubVector(vec, target, origin);
    sceVu0Normalize(vec, vec);
    vec[0] *= 2000.0f;
    vec[1] *= 2000.0f;
    vec[2] *= 2000.0f;
    sceVu0CopyVector(HAND00(objw)->tvec, vec);
    // The four-iteration loop survives at 0x1380B8..0x1380D8.
    for (i = 0; i < 4; i++) {
    }
    htBoss00SetLightning(objw);
    objw->bun0++;
}

static void htBoss00HandAnger(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    htCalcRotTargetBoss00(objw->posi, HAND00(objw)->tvec, objw->rot);
    if (--HAND00(objw)->time_anger == -1) {
        objw->bun0++;
    }
}

static void htBoss00HandNailSet(OBJWORK *objw, s32 opt) {
    objw->bun0 = 10;
    HAND00(objw)->time_anger = opt;
}

static void htBoss00HandNailInit(OBJWORK *objw) {
    SetActIp(HAND00(objw)->sfx_hand, 2);
    objw->bun0++;
}

static void htBoss00HandPosSetSet(OBJWORK *objw, s32 opt) {
    OBJWORK *boss;

    boss = HAND00(objw)->boss;
    objw->bun0 = 12;
    HAND00(objw)->time_anger = opt;
    if (BOSS00(boss)->hit_damage >= BOSS00(boss)->hit_2nd) {
        htBoss00SetLightning(objw);
    }
}

static void htBoss00HandPosSetInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss;
    f32 rate;

    boss = HAND00(objw)->boss;
    HAND00(objw)->axis_pos[0] = 0.0f;
    HAND00(objw)->axis_pos[1] = 0.0f;
    HAND00(objw)->axis_pos[2] = 0.0f;
    htCalcHandPos(objw, HAND00(objw)->axis_pos, boss->rot, pos, HAND00(objw)->offset2);
    rate = 1.0f / (f32)HAND00(objw)->time_anger;
    objw->spd[0] = (pos[0] - objw->posi[0]) * rate;
    objw->spd[1] = (pos[1] - objw->posi[1]) * rate;
    objw->spd[2] = (pos[2] - objw->posi[2]) * rate;
    objw->bun0++;
}

static void htBoss00HandPosSet(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    OBJWORK *boss;

    boss = HAND00(objw)->boss;
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    sceVu0CopyVector(pos, boss->posi);
    pos[1] *= objw->freg0;
    sceVu0SubVector(vec, objw->posi, pos);
    sceVu0Normalize(vec, vec);
    vec[0] *= 1000.0f;
    vec[1] *= 1000.0f;
    vec[2] *= 1000.0f;
    htCalcRotTargetBoss00(objw->posi, vec, objw->rot);
    if (--HAND00(objw)->time_anger == -1) {
        objw->bun0++;
    }
}

static void htBoss00HandHuttobiSet(OBJWORK *objw, s32 opt) {
    objw->bun0 = 15;
    HAND00(objw)->time_huttobi = opt;
}

static void htBoss00HandHuttobiInit(OBJWORK *objw) {
    sceVu0FVECTOR v;

    sceVu0CopyVector(v, objw->posi);
    sceVu0Normalize(v, v);
    v[0] *= 12.0f;
    v[1] *= 12.0f;
    v[2] *= 12.0f;
    sceVu0CopyVector(objw->spd, v);
    objw->bun0++;
    htBoss00DelLightning(objw);
}

static void htBoss00HandHuttobi(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += HAND00(objw)->fall_g;
    objw->rot[0] = htRotateRot(objw->rot[0], 0.0785398f);
    objw->rot[1] = htRotateRot(objw->rot[1], 0.06283184f);
    if (--HAND00(objw)->time_huttobi == -1) {
        objw->bun0++;
    }
}

static void htBoss00HandHuttobiReturnSet(OBJWORK *objw, s32 opt) {
    objw->bun0 = 18;
    HAND00(objw)->time_huttobi = opt;
}

static void htBoss00HandHuttobiReturnInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec; // Both return initialisers reserve two vector slots.
    OBJWORK *boss;
    f32 rate;

    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, boss->posi, boss->rot, pos, HAND00(objw)->offset1);
    objw->posi[0] = pos[0] * 6.0f;
    objw->posi[1] = pos[1] * 6.0f;
    objw->posi[2] = pos[2] * 6.0f;
    rate = 1.0f / (f32)HAND00(objw)->time_huttobi;
    objw->spd[0] = (pos[0] - objw->posi[0]) * rate;
    objw->spd[1] = (pos[1] - objw->posi[1]) * rate;
    objw->spd[2] = (pos[2] - objw->posi[2]) * rate;
    objw->bun0++;
}

static void htBoss00HandHuttobiReturn(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (--HAND00(objw)->time_huttobi == -1) {
        htSoundSEKeyOn(0xC80C804A0D702L, objw->posi, 0, NULL);
        objw->bun0 = 3;
    }
}

static void htBoss00HandHuttobiReturnSet2(OBJWORK *objw, s32 opt) {
    objw->bun0 = 18;
    HAND00(objw)->time_huttobi = opt;
}

static void htBoss00HandHuttobiReturn2Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec; // Both return initialisers reserve two vector slots.
    OBJWORK *boss;
    f32 rate;

    boss = HAND00(objw)->boss;
    htCalcHandPos(objw, boss->posi, boss->rot, pos, HAND00(objw)->offset2);
    objw->posi[0] = pos[0] * 6.0f;
    objw->posi[1] = pos[1] * 6.0f;
    objw->posi[2] = pos[2] * 6.0f;
    rate = 1.0f / (f32)HAND00(objw)->time_huttobi;
    objw->spd[0] = (pos[0] - objw->posi[0]) * rate;
    objw->spd[1] = (pos[1] - objw->posi[1]) * rate;
    objw->spd[2] = (pos[2] - objw->posi[2]) * rate;
    objw->bun0++;
}

static void htBoss00HandHuttobiReturn2(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (--HAND00(objw)->time_huttobi == -1) {
        objw->bun0 = 5;
    }
}

static void htBoss00HandDel(OBJWORK *objw) {
    htBoss00DelLightning(objw);
    abSetEnemyBreak(objw);
    EraseSfxObject(HAND00(objw)->sfx_hand);
    htDeleteObjwork(objw);
}

void htBoss00Hand(OBJWORK *objw) {
    if (BOSS00(HAND00(objw)->boss)->f_clut_anm == 1) {
        HAND00(objw)->weak_clut_st = htRotateRot(HAND00(objw)->weak_clut_st, 0.0785398f);
        HAND00(objw)->weak_clut = sinf(HAND00(objw)->weak_clut_st) + 1.0f;
    }
    sceVu0CopyVector(HAND00(objw)->last_pos, objw->posi);
    ObjBoss00HandTbl[objw->bun0](objw);
}

// Retail dispatch entries whose handlers only return.
extern void htBoss00Null(OBJWORK *objw);
extern void htBoss00ExplosionEnd2(OBJWORK *objw);
extern void htBoss00SubNull(OBJWORK *objw);
extern void htBoss00SubFly01(OBJWORK *objw);
extern void htBoss00SubHitRet03(OBJWORK *objw);
extern void htBoss00SubPupAnger03(OBJWORK *objw);
extern void htBoss00SubAttack06(OBJWORK *objw);
extern void htBoss00HandNull(OBJWORK *objw);
extern void htBoss00HandAngerEnd(OBJWORK *objw);
extern void htBoss00HandNail(OBJWORK *objw);
extern void htBoss00HandPosSetEnd(OBJWORK *objw);
extern void htBoss00HandHuttobiWait(OBJWORK *objw);

void (*ObjBoss00Tbl[])(OBJWORK *) = {
    htBoss00Null,
    htBoss00PupWaitInit,
    htBoss00PupWait,
    htBoss00Init,
    htBoss00MainInit,
    htBoss00Main,
    htBoss00Main2Init,
    htBoss00Main,
    htBoss00HitInit,
    htBoss00HitBeforeWait,
    htBoss00Hit,
    htBoss00HitAfterWait,
    htBoss00HitReturnInit,
    htBoss00HitReturn,
    htBoss00HitEndWait,
    htBoss00HitEndWait2Init,
    htBoss00HitEndWait2,
    htBoss00HitEnd,
    htBoss00Init2,
    htBoss00AngerInit,
    htBoss00Anger,
    htBoss00HitReturn2Init,
    htBoss00HitReturn2,
    htBoss00ExplosionInit,
    htBoss00ExplosionBefore,
    htBoss00Explosion,
    htBoss00ExplosionEndInit,
    htBoss00ExplosionEnd,
    htBoss00ExplosionEnd2
};

void (*ObjBoss00SubTbl[])(OBJWORK *) = {
    htBoss00SubNull,
    htBoss00SubFly00,
    htBoss00SubFly01,
    htBoss00SubFly10,
    htBoss00SubAnger00,
    htBoss00SubAnger01,
    htBoss00SubAnger02,
    htBoss00SubAnger03,
    htBoss00SubAnger04,
    htBoss00SubAnger05,
    htBoss00SubHandSet00,
    htBoss00SubHandSet01,
    htBoss00SubHandSet02,
    htBoss00SubHitRet00,
    htBoss00SubHitRet01,
    htBoss00SubHitRet02,
    htBoss00SubHitRet03,
    htBoss00SubPupAnger00,
    htBoss00SubPupAnger01,
    htBoss00SubPupAnger02,
    htBoss00SubPupAnger03
};

void (*ObjBoss00SubSubTbl[])(OBJWORK *) = {
    htBoss00SubNull,
    htBoss00SubAttack00,
    htBoss00SubAttack01,
    htBoss00SubAttack02,
    htBoss00SubAttack03,
    htBoss00SubAttack04,
    htBoss00SubAttack05,
    htBoss00SubAttack06,
    htBoss00SubWarai00,
    htBoss00SubWarai01,
    htBoss00SubWarai02
};

void (*ObjBoss00HandTbl[])(OBJWORK *) = {
    htBoss00HandNull,
    htBoss00HandPupWait,
    htBoss00HandInit,
    htBoss00HandMainInit,
    htBoss00HandMain,
    htBoss00HandMain2Init,
    htBoss00HandMain2,
    htBoss00HandAngerInit,
    htBoss00HandAnger,
    htBoss00HandAngerEnd,
    htBoss00HandNailInit,
    htBoss00HandNail,
    htBoss00HandPosSetInit,
    htBoss00HandPosSet,
    htBoss00HandPosSetEnd,
    htBoss00HandHuttobiInit,
    htBoss00HandHuttobi,
    htBoss00HandHuttobiWait,
    htBoss00HandHuttobiReturnInit,
    htBoss00HandHuttobiReturn,
    htBoss00HandDel
};
