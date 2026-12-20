#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "hoshino/h_game.h"
#include "hoshino/h_sound.h"
#include "nakano/light.h"
#include "nakano/route.h"
#include "nakano/sinit.h"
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
extern void (*ObjBoss03Tbl[])(OBJWORK *);
extern void (*ObjBoss03SubTbl[])(OBJWORK *);

extern void abSetBosshitA(sceVu0FVECTOR pos);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern void htB2_ArmorButtobiSet2(sceVu0FVECTOR pos, SFXOBJ *sfx, s32 mode);
extern void htB2_HomingSet(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR vec, s32 life, s32 time,
                           s32 count, f32 rot, f32 spd);
extern s32 htCalcInterPoint2RouteByY(f32 v0, f32 gg, f32 yy1, f32 yy0);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale,
                                    s32 life, f32 spdxz);
extern void htCamControl3(OBJWORK *objw, s32 no, s32 *current);
extern void htDeleteHoming(void);
extern s32 htDeleteHtItem(void);
extern s32 htDeleteOkZako(void);
extern OBJWORK *htGetObjworkMem(s32 size);
extern OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius);
extern OBJWORK *htHitCheckBalloonCmnA(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius, f32 offset);
extern OBJWORK *htHitCheckBalloonCmnB(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius, f32 offset);
extern s32 htHitCheckPntLine(sceVu0FVECTOR point, sceVu0FVECTOR pos, sceVu0FVECTOR dir, f32 len, f32 radius);
extern void htJigenControlCmn(s32 *state, s32 count);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern f32 htRotateRot(f32 org, f32 dd);
extern f32 htRotY2TargetSetMuki(OBJWORK *objw, sceVu0FVECTOR pos);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetItemCoinRoute23(void);
extern void htSetItemHeart3(sceVu0FVECTOR pos);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);
extern void OkBalloonDieM(void);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_WORK *work);
extern void OkInitBalloonHitDead2(OBJWORK *objw, ZAKO_WORK *work, s32 mode);
extern void OkSetBalloonSpdTme(OBJWORK *objw, s32 time, f32 spd);

// Partial work layout from htSetBoss03 and the two handler tables.
typedef struct {
    f32 gravity;
    f32 jump_g;
    f32 balloon_spd;
    f32 jump_spd;
    f32 hit_spd;
    f32 klo_jump_spd;
    u8 pad18[8];
    s32 rt_max;
    s32 rt_spd;
    s32 escape_spd;
    s32 damage;
    s32 hit_1st;
    s32 hit_2nd;
    u8 pad38[4];
    s32 hit_max;
    f32 hit_len;
    f32 hit_range;
    f32 weak_len;
    f32 weak_range;
    f32 weak_y;
    f32 def_offset;
    f32 def_len;
    f32 def_range;
    sceVu0FVECTOR hit_vec;
    u8 pad70[0x10];
    sceVu0FVECTOR roll_left;
    sceVu0FVECTOR roll_right;
    f32 roll_range;
    f32 roll_len;
    f32 roll_y;
    u8 padAC[0xC];
    f32 clut_rot;
    f32 clut;
    s32 mot_num;
    s32 mot_sub;
    u8 padC8[8];
    s32 tire_mode;
    s32 klo_hit;
    s32 heart_count;
    u8 padDC[4];
    s32 tire_mode_hit;
    u8 padE4[8];
    SFXOBJ *sfx_broken;
    SFXOBJ *sfx_head;
    SFXOBJ *sfx_roll;
    SFXOBJ *sfx_boss;
    SFXOBJ *sfx_sub;
    SFXOBJ *sfx_tire[6];
    u8 pad118[8];
    sceVu0FVECTOR head_rot;
    sceVu0FVECTOR tire_rot;
    s32 cam_no;
    s32 cam_current;
    s32 cam_wait;
    u8 pad14C[4];
    s32 cam_base;
    s32 cam_jump;
    s32 cam_up;
    s32 cam_down;
    s32 up_count;
    s32 down_count;
    s32 frame;
    u8 pad16C[4];
    f32 height_up[8];
    f32 height_down[8];
    s32 jigen[4];
    u8 pad1C0[8];
    s32 chase;
    s32 jump_wait;
    s32 homing_life;
    s32 homing_time;
    s32 homing_count;
    s32 homing_wait;
    f32 homing_rot;
    f32 homing_spd;
    u8 pad1E8[8];
    s32 homing2_life;
    s32 homing2_time;
    s32 homing2_count;
    s32 homing2_wait;
    f32 homing2_rot;
    f32 homing2_spd;
    u8 pad208[8];
    htSndData sound;
    htSndData roll_sound;
} htBoss03Data;

#define BOSS03(objw) ((htBoss03Data *)(objw)->work)

static void htBoss03Sub(OBJWORK *objw);

static s32 htHitCheckBossBalloon(OBJWORK *objw) {
    OBJWORK *balloon;
    sceVu0FVECTOR pos, vec;
    s32 hit;

    sceVu0CopyVector(pos, objw->posi);
    hit = 0;
    balloon = htHitCheckBalloonCmnA(pos, BOSS03(objw)->hit_vec, BOSS03(objw)->def_len,
                                     BOSS03(objw)->def_range, BOSS03(objw)->def_offset);
    if (balloon != NULL) {
        ((ZAKO_WORK *)balloon->work)->flag2 |= 2;
        // Retail uses the balloon's X coordinate for all three differences.
        vec[0] = balloon->posi[0] - objw->posi[0];
        vec[1] = balloon->posi[0] - objw->posi[1];
        vec[2] = balloon->posi[0] - objw->posi[2];
        sceVu0Normalize(vec, vec);
        balloon->spd[0] = vec[0] * 8.0f;
        balloon->spd[1] = vec[1] * 0.0f;
        balloon->spd[2] = vec[2] * 8.0f;
        htSoundSEKeyOn(0x1401406A00601L, objw->posi, 0, NULL);
    } else {
        balloon = htHitCheckBalloonCmn6(pos, BOSS03(objw)->hit_vec, BOSS03(objw)->weak_len, BOSS03(objw)->weak_range);
        if (balloon != NULL) {
            hit = objw->posi[0] < 0.0f ? 2 : 1;
            OkInitBalloonHitDead(balloon, balloon->work);
        }
    }
    sceVu0CopyVector(pos, objw->posi);
    if (htHitCheckBalloonCmnB(pos, BOSS03(objw)->hit_vec, BOSS03(objw)->def_len,
                              BOSS03(objw)->def_range, BOSS03(objw)->def_offset))
        OkBalloonDieM();
    return hit;
}

static s32 htHitCheckKlonoaBoss(OBJWORK *objw, f32 range, f32 len, f32 offset) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR vec, pos;
    f32 dy;

    // The caller passes three floats, but the test reloads the work fields.
    sceVu0CopyVector(vec, BOSS03(objw)->hit_vec);
    dy = 40.0f;
    sceVu0CopyVector(pos, objw->posi);
    pos[1] += dy;
    if (htHitCheckPntLine(klo->posi, pos, vec, BOSS03(objw)->hit_len + dy, BOSS03(objw)->hit_range) == 1) {
        htHuttobiKlonoa(objw, klo, BOSS03(objw)->rt_max);
        return 1;
    }
    return 0;
}

static s32 htHitCheckKlonoaBossRolling(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    OBJWORK *balloon;
    sceVu0FVECTOR pos;
    s32 hit, index;

    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= BOSS03(objw)->roll_y;
    if (BOSS03(objw)->klo_hit == 0) {
        hit = htHitCheckPntLine(klo->posi, pos, BOSS03(objw)->roll_left,
                                BOSS03(objw)->roll_len, BOSS03(objw)->roll_range);
        if (hit == 1) {
            htHuttobiKlonoa(objw, klo, BOSS03(objw)->rt_max);
            BOSS03(objw)->klo_hit = hit;
        } else if ((hit = htHitCheckPntLine(klo->posi, pos, BOSS03(objw)->roll_right,
                                            BOSS03(objw)->roll_len, BOSS03(objw)->roll_range)) == 1) {
            htHuttobiKlonoa(objw, klo, BOSS03(objw)->rt_max);
            BOSS03(objw)->klo_hit = hit;
        }
    }
    index = 0;
    while ((balloon = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (balloon->bun0 == 5 || balloon->bun0 == 7) {
            if (htHitCheckPntLine(balloon->posi, pos, BOSS03(objw)->roll_left,
                                  BOSS03(objw)->roll_len, BOSS03(objw)->roll_range + 30.0f) == 1)
                OkInitBalloonHitDead2(balloon, balloon->work, 0);
            else if (htHitCheckPntLine(balloon->posi, pos, BOSS03(objw)->roll_right,
                                       BOSS03(objw)->roll_len, BOSS03(objw)->roll_range + 30.0f) == 1)
                OkInitBalloonHitDead2(balloon, balloon->work, 0);
        }
    }
    return 0;
}

static void htDrawEff03(OBJWORK *objw) {
    abSetShadow(objw->posi, BOSS03(objw)->sfx_boss);
}

static void htDrawTire(SFXOBJ *sfx, sceVu0FVECTOR pos, sceVu0FVECTOR rot, sceVu0FMATRIX normal, sceVu0FMATRIX color) {
    sceVu0FVECTOR scale;

    SetObjCondition(sfx, 1);
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    scale[2] = 1.0f;
    SetObjScale(sfx, scale);
    SetBaseMatrix(sfx, rot, pos, 1);
    nkSetLightNo(normal, color, 0, pos);
    SetObjNormalLight(sfx, normal);
    SetObjLightColor(sfx, color);
    ModelDraw(sfx);
}

static void htDrawBoss03(OBJWORK *objw) {
    SFXOBJ *boss, *head, *sub, *roll;
    sceVu0FMATRIX normal, color;
    sceVu0FVECTOR pos, tire;

    boss = BOSS03(objw)->sfx_boss;
    SetObjCondition(boss, 1);
    SetBaseMatrix(boss, objw->rot, objw->posi, 1);
    nkSetLightNo(normal, color, 0, objw->posi);
    SetObjNormalLight(boss, normal);
    SetObjLightColor(boss, color);
    SetObjPause(boss, GameGbl.pause_flag);
    ModelDraw(boss);

    head = BOSS03(objw)->sfx_head;
    SetSfxVariationGms(head, (BOSS03(objw)->frame >> 4) & 7);
    SetSfxVariationClut(head, 0, 1, BOSS03(objw)->clut);
    SetObjCondition(head, 1);
    SetBaseMatrix(head, BOSS03(objw)->head_rot, objw->posi, 1);
    nkSetLightNo(normal, color, 0, objw->posi);
    SetObjNormalLight(head, normal);
    SetObjLightColor(head, color);
    SetObjPause(head, GameGbl.pause_flag);
    ModelDraw(head);

    sub = BOSS03(objw)->sfx_sub;
    SetObjCondition(sub, 1);
    SetBaseMatrix(sub, objw->rot, objw->posi, 1);
    nkSetLightNo(normal, color, 0, objw->posi);
    SetObjNormalLight(sub, normal);
    SetObjLightColor(sub, color);
    SetObjPause(sub, GameGbl.pause_flag);
    SetSfxVariationClut(sub, 0, 1, BOSS03(objw)->clut);
    ModelDraw(sub);

    if (BOSS03(objw)->tire_mode == 1) {
        roll = BOSS03(objw)->sfx_roll;
        pos[0] = objw->posi[0];
        pos[1] = objw->posi[1] - 50.0f;
        pos[2] = objw->posi[2] + 20.0f;
        SetObjCondition(roll, 1);
        SetBaseMatrix(roll, BOSS03(objw)->tire_rot, pos, 1);
        nkSetLightNo(normal, color, 0, objw->posi);
        SetObjNormalLight(roll, normal);
        SetObjLightColor(roll, color);
        SetObjPause(roll, GameGbl.pause_flag);
        ModelDraw(roll);
    } else if (BOSS03(objw)->tire_mode == 3) {
        tire[0] = objw->posi[0];
        tire[1] = objw->posi[1] - 50.0f;
        tire[2] = objw->posi[2] + 20.0f;
        tire[0] += 225.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[0], tire, BOSS03(objw)->tire_rot, normal, color);
        tire[0] += 160.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[1], tire, BOSS03(objw)->tire_rot, normal, color);
        tire[0] += 160.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[2], tire, BOSS03(objw)->tire_rot, normal, color);
        tire[0] = objw->posi[0] - 225.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[3], tire, BOSS03(objw)->tire_rot, normal, color);
        tire[0] -= 160.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[4], tire, BOSS03(objw)->tire_rot, normal, color);
        tire[0] -= 160.0f;
        htDrawTire(BOSS03(objw)->sfx_tire[5], tire, BOSS03(objw)->tire_rot, normal, color);
    }
}

static void htDrawBoss03Broken(OBJWORK *objw) {
    htDrawModel2(objw, BOSS03(objw)->sfx_broken, objw->posi, objw->rot, 1.0f, 1);
}

static void htBalloonChange(f32 spd) {
    OBJWORK *balloon;
    s32 index = 0;

    while ((balloon = OkGetOBJWORKD(2, 0, index, &index)) != NULL) {
        if (balloon->bun0 == 7) {
            OkSetBalloonSpdTme(balloon, 500, spd);
            if (balloon->posi[1] > 0.0f)
                OkInitBalloonHitDead2(balloon, balloon->work, 0);
        }
    }
}

static void htTrampolinePrtyChange(void) {
    OBJWORK *objw;
    s32 index = 0;

    while ((objw = OkGetOBJWORKD(3, 0x2000, index, &index)) != NULL)
        objw->prty = 0;
}

static f32 htCalcPosiY(OBJWORK *objw) {
    objw->posi[1] -= objw->spd[1];
    objw->spd[1] -= BOSS03(objw)->gravity;
    return objw->posi[1];
}

static void htBoss03RtMove(OBJWORK *objw) {
    s32 spd = BOSS03(objw)->rt_spd;

    if (spd > 0) {
        s32 now = GetMichinori(&objw->rtw);
        htBoss03Data *boss = BOSS03(objw);
        s32 margin = 0xC0000;

        if (boss->rt_max - (now + margin) < spd) {
            SetMichinori(&objw->rtw, boss->rt_max - margin);
            BOSS03(objw)->rt_spd = -BOSS03(objw)->rt_spd;
        } else {
            MichiMove(&objw->rtw, spd);
        }
    } else {
        if (GetMichinori(&objw->rtw) - 0xC0000 < -spd) {
            SetMichinori(&objw->rtw, 0xC0000);
            BOSS03(objw)->rt_spd = -BOSS03(objw)->rt_spd;
        } else {
            MichiMove(&objw->rtw, spd);
        }
    }
}

static void htReviseRotXZ(OBJWORK *objw, f32 step) {
    s32 i;

    for (i = 0; i < 3; i += 2) {
        if (objw->rot[i] == 0.0f)
            continue;
        if (objw->rot[i] > 0.0f) {
            objw->rot[i] -= step;
            if (objw->rot[i] < 0.0f)
                objw->rot[i] = 0.0f;
        } else {
            objw->rot[i] += step;
            if (objw->rot[i] > 0.0f)
                objw->rot[i] = 0.0f;
        }
    }
}

static void htChaseKlonoa(OBJWORK *objw) {
    s32 time, now, target;

    time = htCalcInterPoint2RouteByY(BOSS03(objw)->jump_spd, BOSS03(objw)->gravity, objw->posi[1], objw->posi[1]);
    now = GetMichinori(&objw->rtw);
    target = GetMichinori(&GameGbl.klonoa->rtw);
    target -= now;
    BOSS03(objw)->rt_spd = target / time;
}

static void htEscapeKlonoa(OBJWORK *objw) {
    s32 now, target;

    now = GetMichinori(&objw->rtw);
    target = GetMichinori(&GameGbl.klonoa->rtw);
    if (target - now < 0)
        BOSS03(objw)->rt_spd = -BOSS03(objw)->escape_spd;
    else
        BOSS03(objw)->rt_spd = BOSS03(objw)->escape_spd;
}

static void htShootHoming(OBJWORK *objw) {
    sceVu0FVECTOR vec, delta, pos;
    f32 sn, cs;

    GetMichiVec(&objw->rtw, vec);
    sn = sinf(-objw->rot[1]);
    cs = cosf(-objw->rot[1]);

    delta[0] = 90.0f;
    delta[1] = -10.0f;
    delta[2] = -140.0f;
    pos[0] = cs * delta[0] + objw->posi[0] - sn * delta[2];
    pos[1] = objw->posi[1] + delta[1];
    pos[2] = sn * delta[0] + objw->posi[2] + cs * delta[2];
    htB2_HomingSet(objw, pos, vec, 600, 40, 30, 0.05f, 6.0f);

    delta[0] = -90.0f;
    delta[1] = -10.0f;
    delta[2] = -140.0f;
    pos[0] = cs * delta[0] + objw->posi[0] - sn * delta[2];
    pos[1] = objw->posi[1] + delta[1];
    pos[2] = sn * delta[0] + objw->posi[2] + cs * delta[2];
    htB2_HomingSet(objw, pos, vec, 600, 40, 5, 0.5f, 2.0f);
}

void htSetBoss03(void) {
    OBJWORK *objw;
    s32 i;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return;

    BOSS03(objw)->sfx_boss = GetSfxObjectData(0x3A6);
    SetObjClipFlag(BOSS03(objw)->sfx_boss, 0);
    SetActIp(BOSS03(objw)->sfx_boss, 1);
    BOSS03(objw)->sfx_head = GetSfxObjectData(0x3A7);
    SetObjClipFlag(BOSS03(objw)->sfx_head, 0);
    SetActIp(BOSS03(objw)->sfx_head, 1);
    BOSS03(objw)->sfx_sub = GetSfxObjectData(0x387);
    SetObjClipFlag(BOSS03(objw)->sfx_sub, 0);
    SetActIp(BOSS03(objw)->sfx_sub, 1);
    BOSS03(objw)->sfx_roll = GetSfxObjectData(0x384);
    SetObjClipFlag(BOSS03(objw)->sfx_roll, 0);
    SetActIp(BOSS03(objw)->sfx_roll, 1);
    for (i = 0; i < 6; i++) {
        BOSS03(objw)->sfx_tire[i] = GetSfxObjectData(0x386);
        SetObjClipFlag(BOSS03(objw)->sfx_tire[i], 0);
        SetActIp(BOSS03(objw)->sfx_tire[i], 1);
        SetObjOutlineOff(BOSS03(objw)->sfx_tire[i]);
    }
    BOSS03(objw)->sfx_broken = GetSfxObjectData(0x12);
    SetObjClipFlag(BOSS03(objw)->sfx_broken, 0);
    SetActIp(BOSS03(objw)->sfx_broken, 1);
    SetObjOutlineOff(BOSS03(objw)->sfx_boss);
    SetObjOutlineOff(BOSS03(objw)->sfx_head);
    SetObjOutlineOff(BOSS03(objw)->sfx_sub);
    SetObjOutlineOff(BOSS03(objw)->sfx_roll);

    objw->stat0 = 7;
    objw->stat1 = 3;
    objw->bun0 = 1;
    objw->prty = 1;
    ht_g_boss->f_momet = kzCheckGenju();
    SetRouteNo(&objw->rtw, 0);
    BOSS03(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, BOSS03(objw)->rt_max / 2);
    BOSS03(objw)->heart_count = 0;
    BOSS03(objw)->clut_rot = 0.0f;
    BOSS03(objw)->clut = 0.0f;
    BOSS03(objw)->frame = 0;

    BOSS03(objw)->homing_life = 600;
    BOSS03(objw)->homing_time = 40;
    BOSS03(objw)->homing_count = 30;
    BOSS03(objw)->homing_rot = 0.05f;
    BOSS03(objw)->homing_spd = 6.0f;
    BOSS03(objw)->homing_wait = 120;
    BOSS03(objw)->homing2_life = 600;
    BOSS03(objw)->homing2_time = 40;
    BOSS03(objw)->homing2_count = 30;
    BOSS03(objw)->homing2_rot = 0.05f;
    BOSS03(objw)->homing2_spd = 6.0f;
    BOSS03(objw)->homing2_wait = 300;
    BOSS03(objw)->cam_wait = 60;

    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] -= 105.0f;
    BOSS03(objw)->cam_no = 0;
    BOSS03(objw)->balloon_spd = 20.0f;
    BOSS03(objw)->jump_g = 0.4f;
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    BOSS03(objw)->jump_spd = 28.0f;
    objw->spd[1] = BOSS03(objw)->jump_spd;
    BOSS03(objw)->rt_spd = 0x1000;
    BOSS03(objw)->jump_wait = 60;
    BOSS03(objw)->chase = 0;

    BOSS03(objw)->hit_len = 100.0f;
    BOSS03(objw)->hit_range = 100.0f;
    BOSS03(objw)->weak_len = 200.0f;
    BOSS03(objw)->weak_range = 130.0f;
    BOSS03(objw)->weak_y = 0.0f;
    BOSS03(objw)->def_len = 150.0f;
    BOSS03(objw)->def_range = 140.0f;
    BOSS03(objw)->def_offset = 100.0f;
    BOSS03(objw)->roll_left[0] = -1.0f;
    BOSS03(objw)->roll_left[1] = 0.0f;
    BOSS03(objw)->roll_left[2] = 0.0f;
    BOSS03(objw)->roll_right[0] = 1.0f;
    BOSS03(objw)->roll_right[1] = 0.0f;
    BOSS03(objw)->roll_right[2] = 0.0f;
    BOSS03(objw)->roll_range = 160.0f;
    BOSS03(objw)->roll_len = 700.0f;
    BOSS03(objw)->roll_y = 0.0f;

    BOSS03(objw)->cam_up = 2;
    BOSS03(objw)->cam_down = 7;
    BOSS03(objw)->up_count = 5;
    BOSS03(objw)->down_count = 5;
    BOSS03(objw)->height_up[0] = -400.0f;
    BOSS03(objw)->height_up[1] = -600.0f;
    BOSS03(objw)->height_up[2] = -1000.0f;
    BOSS03(objw)->height_up[3] = -1300.0f;
    BOSS03(objw)->height_up[4] = -1600.0f;
    BOSS03(objw)->height_up[5] = -1900.0f;
    BOSS03(objw)->height_up[6] = -2200.0f;
    BOSS03(objw)->height_up[7] = -2500.0f;
    BOSS03(objw)->height_down[0] = -2500.0f;
    BOSS03(objw)->height_down[1] = -2200.0f;
    BOSS03(objw)->height_down[2] = -1900.0f;
    BOSS03(objw)->height_down[3] = -1600.0f;
    BOSS03(objw)->height_down[4] = -1300.0f;
    BOSS03(objw)->height_down[5] = -1000.0f;
    BOSS03(objw)->height_down[6] = -700.0f;
    BOSS03(objw)->height_down[7] = -400.0f;

    BOSS03(objw)->jigen[0] = 0;
    BOSS03(objw)->jigen[1] = 0;
    BOSS03(objw)->jigen[2] = 0;
    BOSS03(objw)->jigen[3] = 0;
    BOSS03(objw)->klo_jump_spd = 11.0f;
    BOSS03(objw)->damage = 0;
    BOSS03(objw)->hit_1st = 2;
    BOSS03(objw)->hit_2nd = 5;
    BOSS03(objw)->hit_max = 8;
    htRestartBossLoad(objw, &BOSS03(objw)->damage);
}

static void htBoss03PuppetWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss03PuppetWait(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htBoss03Init(OBJWORK *objw) {
    objw->draw = htDrawBoss03;
    objw->dreff = htDrawEff03;
    BOSS03(objw)->jigen[0] = 1;
    BOSS03(objw)->jigen[1] = 1;
    BOSS03(objw)->jigen[2] = 1;
    BOSS03(objw)->jigen[3] = 1;
    htSoundSEKeyOn(0x2BC01A0DD01L, objw->posi, 0, &BOSS03(objw)->sound);
    htSetDamagePara(ht_g_boss, BOSS03(objw)->damage, BOSS03(objw)->hit_max, BOSS03(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS03(objw)->damage);
    htSetItemCoinRoute23();
    objw->bun0++;
}

static void htBoss03MainInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 1;
    objw->spd[1] = 0.0f;
    BOSS03(objw)->jump_g = 0.4f;
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    BOSS03(objw)->jump_spd = 28.0f;
    objw->spd[1] = BOSS03(objw)->jump_spd;
    BOSS03(objw)->rt_spd = 0x1000;
    BOSS03(objw)->jump_wait = 60;
    BOSS03(objw)->chase = 0;
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetActIp(BOSS03(objw)->sfx_sub, 2);
    BOSS03(objw)->tire_mode = 0;
}

static void htBoss03Main(OBJWORK *objw) {
    f32 target;
    s32 hit;

    htBoss03Sub(objw);
    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], target, M_PIf / 800.0f);
    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf / 400.0f);
    htReviseRotXZ(objw, M_PIf / 70.0f);
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    hit = htHitCheckBossBalloon(objw);
    if (hit) {
        objw->bun0 = 23;
        if (hit == 1)
            BOSS03(objw)->rt_spd = -0x10000;
        else
            BOSS03(objw)->rt_spd = 0x10000;
    }
}

static void htBoss03HomingAttackSetInit(OBJWORK *objw) {
    objw->spd[1] = 25.0f;
    BOSS03(objw)->gravity = 0.4f;
    objw->bun0++;
}

static void htBoss03HomingAttackSet(OBJWORK *objw) {
    objw->posi[1] -= objw->spd[1];
    objw->spd[1] -= BOSS03(objw)->gravity;
    htReviseRotXZ(objw, M_PIf / 35.0f);
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    if (objw->posi[1] < -650.0f)
        objw->bun0++;
}

static void htBoss03HomingAttackInit(OBJWORK *objw) {
    objw->posi[1] = -650.0f;
    objw->freg0 = -640.0f;
    objw->spd[1] = -5.0f;
    BOSS03(objw)->gravity = 0.1f;
    BOSS03(objw)->rt_spd = 0x2000;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[1] = objw->rot[1];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    BOSS03(objw)->tire_mode = 0;
    SetActIp(BOSS03(objw)->sfx_boss, 15);
    objw->bun0++;
    objw->bun1 = 9;
}

static void htBoss03HomingAttack(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 target, rot;
    s32 hit;

    htBoss03RtMove(objw);
    objw->posi[1] -= objw->spd[1];
    if (objw->posi[1] < objw->freg0)
        objw->spd[1] -= BOSS03(objw)->gravity;
    else
        objw->spd[1] += BOSS03(objw)->gravity;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    rot = htReviseRot(objw->rot[1], target, M_PIf / 400.0f);
    if (rot > -M_PI_4f && rot < M_PI_4f)
        objw->rot[1] = rot;
    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf / 100.0f);
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    htBoss03Sub(objw);
    hit = htHitCheckBossBalloon(objw);
    if (hit) {
        objw->bun0 = 25;
        if (hit == 1)
            BOSS03(objw)->rt_spd = -0x10000;
        else
            BOSS03(objw)->rt_spd = 0x10000;
    }
}

static void htBoss03Init2(OBJWORK *objw) {
    hrRestartBossSave(objw, BOSS03(objw)->damage);
    htSetItemCoinRoute23();
    BOSS03(objw)->damage = BOSS03(objw)->hit_2nd;
    objw->draw = htDrawBoss03;
    objw->dreff = htDrawEff03;
    htSoundSEKeyOn(0x2BC01A0DD01L, objw->posi, 0, &BOSS03(objw)->sound);
    BOSS03(objw)->jigen[0] = 1;
    BOSS03(objw)->jigen[1] = 1;
    BOSS03(objw)->jigen[2] = 1;
    BOSS03(objw)->jigen[3] = 1;
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetActIp(BOSS03(objw)->sfx_sub, 2);
    objw->bun0++;
}

static void htBoss03RollingAttackSetInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 time, inv;

    BOSS03(objw)->gravity = 0.4f;
    objw->reg0 = 120;
    time = objw->reg0;
    inv = 1.0f / time;
    pos[0] = 0.0f;
    pos[1] = -400.0f;
    pos[2] = 700.0f;
    objw->spd[0] = (pos[0] - objw->posi[0]) * inv;
    objw->spd[2] = (pos[2] - objw->posi[2]) * inv;
    objw->spd[1] = (pos[1] - objw->posi[1]) * inv - BOSS03(objw)->gravity * 0.5f * time;
    objw->bun0++;
}

static void htBoss03RollingAttackSet(OBJWORK *objw) {
    htReviseRotXZ(objw, M_PIf / 70.0f);
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS03(objw)->gravity;
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss03RollingAttackInit(OBJWORK *objw) {
    SetMichinori(&objw->rtw, BOSS03(objw)->rt_max / 2);
    objw->posi[0] = 0.0f;
    objw->posi[1] = -400.0f;
    objw->posi[2] = 700.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[1] = objw->rot[1];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    BOSS03(objw)->tire_rot[0] = 0.0f;
    BOSS03(objw)->tire_rot[1] = 0.0f;
    BOSS03(objw)->tire_rot[2] = 0.0f;
    htDeleteHoming();
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetAct(BOSS03(objw)->sfx_roll, 2);
    objw->bun0++;
    objw->reg0 = 50;
    htSoundSEKeyOn(0x4B04B004A0DD00L, objw->posi, 0, NULL);
    BOSS03(objw)->tire_mode = 1;
    BOSS03(objw)->klo_hit = 0;
}

static void htBoss03RollingAttackWait(OBJWORK *objw) {
    sceVu0FVECTOR vec, delta;

    // The sound ID is sign-extended from 32 bits in retail.
    if (objw->reg0-- == 0)
        htSoundSEKeyOn((s32)0x84A0DD0C, objw->posi, 0, NULL);
    if (htCheckActEnd(BOSS03(objw)->sfx_roll)) {
        objw->bun0++;
        delta[0] = 0.0f - objw->posi[0];
        delta[1] = -105.0f - objw->posi[1];
        delta[2] = 0.0f - objw->posi[2];
        sceVu0Normalize(vec, delta);
        vec[1] *= 3.0f;
        vec[2] *= 3.0f;
        objw->spd[1] = vec[1];
        objw->spd[2] = vec[2];
        BOSS03(objw)->gravity = 0.4f;
        SetActIp(BOSS03(objw)->sfx_roll, 1);
        BOSS03(objw)->cam_base = 0;
        objw->reg0 = BOSS03(objw)->cam_wait;
        htSoundSEKeyOn(0x4B04B009A0DD0BL, objw->posi, 0, &BOSS03(objw)->roll_sound);
    }
}

static void htBoss03RollingAttack(OBJWORK *objw) {
    f32 target;

    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf / 400.0f);
    if (objw->reg0-- == 0)
        BOSS03(objw)->cam_base = 1;
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    BOSS03(objw)->tire_rot[0] = htRotateRot(BOSS03(objw)->tire_rot[0], M_PIf / 100.0f);
    if (objw->posi[2] < -500.0f) {
        objw->bun0 = 16;
        BOSS03(objw)->cam_base = 0;
    }
    if (htHitCheckBossBalloon(objw)) {
        BOSS03(objw)->tire_mode = 3;
        objw->bun0 = 27;
        if ((htGetRand() & 1) == 0)
            BOSS03(objw)->rt_spd = -0x10000;
        else
            BOSS03(objw)->rt_spd = 0x10000;
    }
    htHitCheckKlonoaBossRolling(objw);
}

static void htBoss03Rolling2JumpHomingInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 time, inv;

    objw->bun0++;
    objw->spd[1] = 0.0f;
    BOSS03(objw)->jump_g = 0.4f;
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    BOSS03(objw)->chase = 1;
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetActIp(BOSS03(objw)->sfx_sub, 2);
    objw->reg0 = 120;
    time = objw->reg0;
    inv = 1.0f / time;
    objw->posi[1] = -600.0f;
    pos[0] = 0.0f;
    pos[1] = -400.0f;
    pos[2] = 700.0f;
    objw->spd[0] = (pos[0] - objw->posi[0]) * inv;
    objw->spd[2] = (pos[2] - objw->posi[2]) * inv;
    objw->spd[1] = (pos[1] - objw->posi[1]) * inv - BOSS03(objw)->gravity * 0.5f * time;
    BOSS03(objw)->tire_mode = 0;
    BOSS03(objw)->cam_no = 0;
    htSoundSEKeyOFF(&BOSS03(objw)->roll_sound);
}

static void htBoss03Rolling2JumpHoming(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 target;

    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf * 0.015f);
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS03(objw)->gravity;
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    if (objw->reg0-- == 0) {
        htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        objw->bun0++;
        sceVu0CopyVector(pos, objw->posi);
        pos[1] += 60.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 8.0f);
    }
}

static void htBoss03Rolling2JumpHoming2Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 time, inv;

    objw->bun0++;
    objw->spd[1] = 0.0f;
    BOSS03(objw)->jump_g = 0.4f;
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    BOSS03(objw)->chase = 1;
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetActIp(BOSS03(objw)->sfx_sub, 2);
    objw->reg1 = 60;
    objw->reg0 = 120;
    time = objw->reg0;
    inv = 1.0f / time;
    SetMichinori(&objw->rtw, BOSS03(objw)->rt_max / 2);
    MichiPosi(&objw->rtw, pos);
    pos[1] -= 105.0f;
    objw->spd[0] = (pos[0] - objw->posi[0]) * inv;
    objw->spd[2] = (pos[2] - objw->posi[2]) * inv;
    objw->spd[1] = (pos[1] - objw->posi[1]) * inv - BOSS03(objw)->gravity * 0.5f * time;
    BOSS03(objw)->tire_mode = 0;
}

static void htBoss03Rolling2JumpHomingWait(OBJWORK *objw) {
    f32 target;
    s32 hit;

    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf * 0.015f);
    if (objw->reg1-- == 0)
        objw->bun0++;
    hit = htHitCheckBossBalloon(objw);
    if (hit) {
        objw->bun0 = 29;
        if (hit == 1)
            BOSS03(objw)->rt_spd = -0x10000;
        else
            BOSS03(objw)->rt_spd = 0x10000;
    }
}

static void htBoss03JumpHomingAttackInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 17;
    objw->spd[1] = 0.0f;
    BOSS03(objw)->jump_g = 0.4f;
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    BOSS03(objw)->jump_spd = 28.0f;
    objw->spd[1] = BOSS03(objw)->jump_spd;
    BOSS03(objw)->balloon_spd = 20.0f;
    BOSS03(objw)->rt_spd = 0x1000;
    BOSS03(objw)->jump_wait = 60;
    BOSS03(objw)->chase = 1;
    SetActIp(BOSS03(objw)->sfx_boss, 2);
    SetActIp(BOSS03(objw)->sfx_sub, 2);
    BOSS03(objw)->escape_spd = 0x3000;
    htEscapeKlonoa(objw);
    objw->reg0 = 0;
    BOSS03(objw)->tire_mode = 0;
}

static void htBoss03JumpHomingAttack(OBJWORK *objw) {
    s32 hit;

    htBoss03Sub(objw);
    htReviseRotXZ(objw, M_PIf / 70.0f);
    BOSS03(objw)->head_rot[0] = objw->rot[0];
    BOSS03(objw)->head_rot[2] = objw->rot[2];
    hit = htHitCheckBossBalloon(objw);
    if (hit) {
        objw->bun0 = 29;
        if (hit == 1)
            BOSS03(objw)->rt_spd = -0x10000;
        else
            BOSS03(objw)->rt_spd = 0x10000;
    }
}

static void htBoss03Hit0Init(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 25;
    BOSS03(objw)->gravity = 3.2f;
    objw->rot[1] = 0.0f;
    BOSS03(objw)->head_rot[1] = 0.0f;
    objw->spd[1] = -20.0f;
    BOSS03(objw)->hit_spd = 10.0f;
    BOSS03(objw)->damage++;
    SetActIp(BOSS03(objw)->sfx_boss, 8);
    SetActIp(BOSS03(objw)->sfx_sub, 8);
    abSetBosshitA(objw->posi);
    htSoundSEKeyOn(0xC80C804A0DD0DL, objw->posi, 0, NULL);
}

static void htBoss03Hit1Init(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 27;
    BOSS03(objw)->gravity = 3.2f;
    objw->rot[1] = 0.0f;
    BOSS03(objw)->head_rot[1] = 0.0f;
    objw->spd[1] = -20.0f;
    BOSS03(objw)->hit_spd = 10.0f;
    BOSS03(objw)->damage++;
    SetActIp(BOSS03(objw)->sfx_boss, 8);
    SetActIp(BOSS03(objw)->sfx_sub, 8);
    abSetBosshitA(objw->posi);
    htSoundSEKeyOn(0xC80C804A0DD0DL, objw->posi, 0, NULL);
}

static void htBoss03Hit2Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htSoundSEKeyOFF(&BOSS03(objw)->roll_sound);
    BOSS03(objw)->damage++;
    BOSS03(objw)->cam_base = 0;
    pos[0] = objw->posi[0] + 250.0f;
    pos[1] = objw->posi[1] - 50.0f;
    pos[2] = objw->posi[2] + 20.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[0], BOSS03(objw)->tire_mode_hit);
    pos[0] += 100.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[1], BOSS03(objw)->tire_mode_hit);
    pos[0] += 100.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[2], BOSS03(objw)->tire_mode_hit);
    pos[0] = objw->posi[0] - 250.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[3], BOSS03(objw)->tire_mode_hit);
    pos[0] -= 100.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[4], BOSS03(objw)->tire_mode_hit);
    pos[0] -= 100.0f;
    htB2_ArmorButtobiSet2(pos, BOSS03(objw)->sfx_tire[5], BOSS03(objw)->tire_mode_hit);
    BOSS03(objw)->tire_mode = 0;
    abSetBosshitA(objw->posi);
    htSoundSEKeyOn(0xC80C804A0DD0DL, objw->posi, 0, NULL);
    if (BOSS03(objw)->damage >= BOSS03(objw)->hit_max) {
        objw->bun0 = 31;
    } else {
        objw->bun0++;
        objw->bun1 = 29;
        objw->spd[1] = -20.0f;
        BOSS03(objw)->gravity = 3.2f;
        objw->rot[1] = 0.0f;
        BOSS03(objw)->head_rot[1] = 0.0f;
        objw->spd[1] = -20.0f;
        BOSS03(objw)->hit_spd = 10.0f;
        SetActIp(BOSS03(objw)->sfx_boss, 8);
        SetActIp(BOSS03(objw)->sfx_sub, 8);
    }
}

static void htBoss03Hit3Init(OBJWORK *objw) {
    abSetBosshitA(objw->posi);
    htSoundSEKeyOn(0xC80C804A0DD0DL, objw->posi, 0, NULL);
    BOSS03(objw)->damage++;
    if (BOSS03(objw)->damage >= BOSS03(objw)->hit_max) {
        objw->bun0 = 31;
    } else {
        objw->bun0++;
        objw->bun1 = 31;
        objw->spd[1] = -20.0f;
        BOSS03(objw)->gravity = 3.2f;
        objw->rot[1] = 0.0f;
        BOSS03(objw)->head_rot[1] = 0.0f;
        objw->spd[1] = -20.0f;
        BOSS03(objw)->hit_spd = 10.0f;
        SetActIp(BOSS03(objw)->sfx_boss, 8);
        SetActIp(BOSS03(objw)->sfx_sub, 8);
    }
}

static void htBoss03Hit(OBJWORK *objw) {
    htBoss03Sub(objw);
    sceVu0CopyVector(BOSS03(objw)->head_rot, objw->rot);
}

static void htBoss03ExplosionInit(OBJWORK *objw) {
    objw->reg0 = 0;
    BOSS03(objw)->gravity = 3.2f;
    objw->spd[1] = -20.0f;
    htDeleteHoming();
    BOSS03(objw)->jigen[0] = 0;
    BOSS03(objw)->jigen[1] = 0;
    BOSS03(objw)->jigen[2] = 0;
    BOSS03(objw)->jigen[3] = 0;
    htDeleteOkZako();
    htDeleteHtItem();
    htSoundSEKeyOFF(&BOSS03(objw)->sound);
    objw->bun0++;
    if (GameGbl.kloLife[0])
        ht_g_boss->f_clear = 1;
}

static void htBoss03ExplosionBeforeA(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] < pos[1] - 105.0f) {
        htCalcPosiY(objw);
    } else {
        objw->reg0 = 180;
        abSetBossLightA(objw->posi, 500.0f, 180);
        htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        objw->bun0++;
    }
}

static void htBoss03ExplosionBeforeB(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss03Explosion(OBJWORK *objw) {
    s32 interval = 60;

    if (objw->reg0++ % interval == 0) {
        abSetExplosion(-1, objw->posi);
        if (objw->reg0 > 240) {
            objw->freg0 = 500.0f;
            objw->draw = htDrawBoss03Broken;
            MichiPosi(&objw->rtw, objw->posi);
            objw->posi[1] -= 60.0f;
            objw->bun0++;
            objw->reg0 = 280;
            kzVisionClearOn();
            ht_g_boss->f_meter = 0;
        }
    }
}

static void htBoss03ExplosionEndInit(OBJWORK *objw) {
    if (ht_g_boss->f_momet == 1) {
        if (objw->reg0 == 120)
            hSndFadeOutAll(120);
    } else if (objw->reg0 == 118) {
        hGameAreaEnd(0x1701);
        nkSetFilterObj(3, 118, 0);
    }
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss03ExplosionEnd(OBJWORK *objw) {
    if (ht_g_boss->f_momet == 1)
        kzGenjuRetrySelectOn();
    else
        nkChangeArea2(0x1701, 0, 0, 0, 0.0f);
    objw->draw = NULL;
    objw->dreff = NULL;
    objw->bun0++;
}

static void htCamControlNow(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR pos;
    s32 i, j, cam;

    if (((HERO_WORK *)klo->work)->gimm_flag & 0x100) {
        BOSS03(objw)->cam_jump = 1;
        ((HERO_WORK *)klo->work)->jumpspd_limit = BOSS03(objw)->klo_jump_spd;
        BOSS03(objw)->heart_count++;
        if (BOSS03(objw)->heart_count > 10 && (htGetRand() & 3)) {
            BOSS03(objw)->heart_count = 0;
            pos[0] = 0.0f;
            pos[1] = -40.0f;
            pos[2] = -35.0f;
            htSetItemHeart3(pos);
        }
    }
    if (BOSS03(objw)->cam_jump == 1) {
        if (klo->spd[1] < 0.0f) {
            cam = BOSS03(objw)->cam_up;
            for (i = 0; i < BOSS03(objw)->up_count; i++) {
                if (klo->posi[1] < BOSS03(objw)->height_up[i])
                    cam++;
            }
        } else {
            cam = BOSS03(objw)->cam_down - 1;
            j = 8;
            for (i = 0; i < BOSS03(objw)->down_count; i++) {
                j--;
                if (klo->posi[1] > BOSS03(objw)->height_down[j])
                    cam++;
            }
        }
        BOSS03(objw)->cam_no = cam;
    }
    if (((HERO_WORK *)klo->work)->yuka_hit) {
        BOSS03(objw)->cam_jump = 0;
        ((HERO_WORK *)klo->work)->jumpspd_limit = 8.0f;
        if (BOSS03(objw)->cam_base == 1)
            BOSS03(objw)->cam_no = 1;
        else
            BOSS03(objw)->cam_no = 0;
    }
}

void htBoss03(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;

    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->rot[2]);
    sceVu0RotMatrixX(mat, mat, objw->rot[0]);
    sceVu0RotMatrixY(mat, mat, objw->rot[1]);
    sceVu0ApplyMatrix(BOSS03(objw)->hit_vec, mat, vec);

    ObjBoss03Tbl[objw->bun0](objw);
    if (BOSS03(objw)->damage < BOSS03(objw)->hit_max)
        htHitCheckKlonoaBoss(objw, BOSS03(objw)->hit_range, BOSS03(objw)->hit_len, 0.0f);
    htCamControlNow(objw);
    htCamControl3(objw, BOSS03(objw)->cam_no, &BOSS03(objw)->cam_current);
    htJigenControlCmn(BOSS03(objw)->jigen, 4);
    htSetDamageParaNow(ht_g_boss, BOSS03(objw)->damage);
    BOSS03(objw)->clut_rot = htRotateRot(BOSS03(objw)->clut_rot, M_PIf / 80.0f);
    BOSS03(objw)->clut = (sinf(BOSS03(objw)->clut_rot) + 1.0f) * 0.5f;
    BOSS03(objw)->frame++;
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    htTrampolinePrtyChange();
    htBalloonChange(BOSS03(objw)->balloon_spd);
}

static void htBoss03SubJump00(OBJWORK *objw) {
    BOSS03(objw)->mot_num = 3;
    SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    BOSS03(objw)->mot_sub = 3;
    SetActIp(BOSS03(objw)->sfx_sub, BOSS03(objw)->mot_sub);
    htSoundSEKeyOn(0xC80C806A0DD0AL, objw->posi, 0, NULL);
    objw->bun1++;
}

static void htBoss03SubJump01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        BOSS03(objw)->mot_sub++;
        SetActIp(BOSS03(objw)->sfx_sub, BOSS03(objw)->mot_sub);
    }
}

static void htBoss03SubJump02(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        BOSS03(objw)->mot_sub++;
        SetActIp(BOSS03(objw)->sfx_sub, BOSS03(objw)->mot_sub);
    }
    htBoss03RtMove(objw);
    htCalcPosiY(objw);
    MichiPosi(&objw->rtw, pos);
    if (BOSS03(objw)->chase)
        htChaseKlonoa(objw);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubJump03(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss03RtMove(objw);
    htCalcPosiY(objw);
    MichiPosi(&objw->rtw, pos);
    if (BOSS03(objw)->chase)
        htChaseKlonoa(objw);
    if (objw->posi[1] > -300.0f) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        BOSS03(objw)->mot_sub++;
        SetActIp(BOSS03(objw)->sfx_sub, BOSS03(objw)->mot_sub);
        objw->reg0 = 30;
        objw->spd[1] = 0.0f;
        htSoundSEKeyOn(0x4B04B000A0DD02L, objw->posi, 0, NULL);
        pos[1] -= 40.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 8.0f);
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubJump04(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun1++;
}

static void htBoss03SubJump05(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        objw->bun1++;
        objw->reg0 = BOSS03(objw)->jump_wait;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        BOSS03(objw)->mot_sub++;
        SetActIp(BOSS03(objw)->sfx_sub, BOSS03(objw)->mot_sub);
        htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 3.0f, 60, 4.0f);
    }
    if (BOSS03(objw)->chase)
        htChaseKlonoa(objw);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubJump06(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss))
        objw->bun1++;
}

static void htBoss03SubJump07(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
        objw->spd[1] = BOSS03(objw)->jump_spd;
        if (!BOSS03(objw)->chase) {
            if (htGetRand() % 100 < 50)
                BOSS03(objw)->rt_spd = 0x3000;
            else
                BOSS03(objw)->rt_spd = -0x3000;
        }
        objw->bun1 = 1;
    }
}

static void htBoss03SubHoming00(OBJWORK *objw) {
    objw->reg0 = BOSS03(objw)->homing_wait;
    objw->bun1++;
}

static void htBoss03SubHoming01(OBJWORK *objw) {
    if (GameGbl.klonoa->posi[1] > -300.0f && objw->reg0-- == 0)
        objw->bun1++;
}

static void htBoss03SubHoming02(OBJWORK *objw) {
    BOSS03(objw)->mot_num = 10;
    SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    objw->bun1++;
    htSoundSEKeyOn(0xC806406A0DD05L, objw->posi, 0, NULL);
}

static void htBoss03SubHoming03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    }
}

static void htBoss03SubHoming04(OBJWORK *objw) {
    objw->reg7 = 60;
    objw->bun1++;
    BOSS03(objw)->mot_num++;
    SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
}

static void htBoss03SubHoming05(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        htShootHoming(objw);
    }
}

static void htBoss03SubHoming06(OBJWORK *objw) {
    if (objw->reg7-- == 0) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        htSoundSEKeyOn(0xC806406A0DD06L, objw->posi, 0, NULL);
    }
}

static void htBoss03SubHoming07(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1 = 9;
        SetActIp(BOSS03(objw)->sfx_boss, 15);
        SetActIp(BOSS03(objw)->sfx_sub, 10);
    }
}

static void htBoss03SubJumpHomingMove(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 target;

    htBoss03RtMove(objw);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    objw->rot[1] = htReviseRot(objw->rot[1], target, M_PIf / 400.0f);
}

static void htBoss03SubJumpHoming00(OBJWORK *objw) {
    BOSS03(objw)->gravity = BOSS03(objw)->jump_g;
    objw->spd[1] = BOSS03(objw)->jump_spd;
    htEscapeKlonoa(objw);
    objw->bun1++;
    htSoundSEKeyOn(0xC80C806A0DD0AL, objw->posi, 0, NULL);
}

static void htBoss03SubJumpHoming01(OBJWORK *objw) {
    s32 before, after;

    htBoss03SubJumpHomingMove(objw);
    before = objw->spd[1] < 0.0f ? -1 : 1;
    htCalcPosiY(objw);
    after = objw->spd[1] < 0.0f ? -1 : 1;
    if (before * after < 0) {
        objw->bun1++;
        BOSS03(objw)->mot_num = 10;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    }
}

static void htBoss03SubJumpHoming02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    }
    htCalcPosiY(objw);
    htBoss03SubJumpHomingMove(objw);
}

static void htBoss03SubJumpHoming03(OBJWORK *objw) {
    objw->reg7 = 60;
    objw->bun1++;
    BOSS03(objw)->mot_num++;
    SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    htCalcPosiY(objw);
    htBoss03SubJumpHomingMove(objw);
}

static void htBoss03SubJumpHoming04(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
        htShootHoming(objw);
    }
    htCalcPosiY(objw);
    htBoss03SubJumpHomingMove(objw);
}

static void htBoss03SubJumpHoming05(OBJWORK *objw) {
    if (htCheckActEnd(BOSS03(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS03(objw)->mot_num++;
        SetActIp(BOSS03(objw)->sfx_boss, BOSS03(objw)->mot_num);
    }
    htCalcPosiY(objw);
    htBoss03SubJumpHomingMove(objw);
}

static void htBoss03SubJumpHoming06(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htBoss03SubJumpHomingMove(objw);
    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        objw->bun1++;
        objw->reg0 = BOSS03(objw)->jump_wait;
        htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 3.0f, 60, 4.0f);
    }
}

static void htBoss03SubJumpHoming07(OBJWORK *objw) {
    f32 target = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);

    BOSS03(objw)->head_rot[1] = htReviseRot(BOSS03(objw)->head_rot[1], target, M_PIf * 0.015f);
    if (objw->reg0-- == 0)
        objw->bun1 = 17;
}

static s32 htHitRouteMove(OBJWORK *objw) {
    s32 spd = BOSS03(objw)->rt_spd;
    s32 stop = 0;
    s32 now, margin;
    htBoss03Data *boss;

    if (spd > 0) {
        objw->rot[2] = htRotateRot(objw->rot[2], M_PIf / 100.0f);
        now = GetMichinori(&objw->rtw);
        boss = BOSS03(objw);
        margin = 0xC0000;
        if (boss->rt_max - (now + margin) < spd)
            stop = 1;
        else
            MichiMove(&objw->rtw, spd);
    } else {
        objw->rot[2] = htRotateRot(objw->rot[2], -M_PIf / 100.0f);
        if (GetMichinori(&objw->rtw) - 0xC0000 < -spd)
            stop = 1;
        else
            MichiMove(&objw->rtw, spd);
    }
    return stop;
}

static void htBoss03SubHit00(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 stop;

    stop = htHitRouteMove(objw);
    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        if (!stop) {
            BOSS03(objw)->gravity = 0.4f;
            objw->spd[1] = BOSS03(objw)->hit_spd;
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        } else {
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            objw->reg0 = BOSS03(objw)->jump_wait;
            objw->bun1++;
            SetActIp(BOSS03(objw)->sfx_boss, 2);
            SetActIp(BOSS03(objw)->sfx_sub, 2);
        }
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubHit01(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        if (BOSS03(objw)->damage < BOSS03(objw)->hit_1st) {
            objw->bun0 = 4;
            SetActIp(BOSS03(objw)->sfx_boss, 9);
            SetActIp(BOSS03(objw)->sfx_sub, 9);
        } else {
            objw->bun0 = 6;
        }
    }
}

static void htBoss03SubHit10(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 stop;

    stop = htHitRouteMove(objw);
    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        if (!stop) {
            BOSS03(objw)->gravity = 0.4f;
            objw->spd[1] = BOSS03(objw)->hit_spd;
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        } else {
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            objw->reg0 = BOSS03(objw)->jump_wait;
            objw->bun1++;
            SetActIp(BOSS03(objw)->sfx_boss, 2);
            SetActIp(BOSS03(objw)->sfx_sub, 2);
        }
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubHit11(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        if (BOSS03(objw)->damage < BOSS03(objw)->hit_2nd) {
            objw->bun0 = 6;
            SetActIp(BOSS03(objw)->sfx_boss, 9);
            SetActIp(BOSS03(objw)->sfx_sub, 9);
        } else {
            objw->bun0 = 10;
        }
    }
}

static void htBoss03SubHit20(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 stop;

    stop = htHitRouteMove(objw);
    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        if (!stop) {
            BOSS03(objw)->gravity = 0.4f;
            objw->spd[1] = BOSS03(objw)->hit_spd;
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        } else {
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            objw->reg0 = BOSS03(objw)->jump_wait;
            objw->bun1++;
            SetActIp(BOSS03(objw)->sfx_boss, 2);
            SetActIp(BOSS03(objw)->sfx_sub, 2);
        }
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubHit21(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->bun0 = 21;
        SetActIp(BOSS03(objw)->sfx_boss, 9);
        SetActIp(BOSS03(objw)->sfx_sub, 9);
    }
}

static void htBoss03SubHit30(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 stop;

    stop = htHitRouteMove(objw);
    MichiPosi(&objw->rtw, pos);
    if (htCalcPosiY(objw) > pos[1] - 105.0f) {
        if (!stop) {
            BOSS03(objw)->gravity = 0.4f;
            objw->spd[1] = BOSS03(objw)->hit_spd;
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            htSoundSEKeyOn(0x640C806A0DD09L, objw->posi, 0, NULL);
        } else {
            pos[1] -= 40.0f;
            htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 60, 4.0f);
            objw->reg0 = BOSS03(objw)->jump_wait;
            objw->bun1++;
            SetActIp(BOSS03(objw)->sfx_boss, 2);
            SetActIp(BOSS03(objw)->sfx_sub, 2);
        }
    }
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss03SubHit31(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->bun0 = 11;
        SetActIp(BOSS03(objw)->sfx_boss, 9);
        SetActIp(BOSS03(objw)->sfx_sub, 9);
    }
}

static void htBoss03Sub(OBJWORK *objw) {
    ObjBoss03SubTbl[objw->bun1](objw);
}

// These three retail states return immediately. Their definitions remain open.
extern void htBoss03Null(OBJWORK *objw);
extern void htBoss03ExplosionEnd2(OBJWORK *objw);
extern void htBoss03SubNull(OBJWORK *objw);

void (*ObjBoss03Tbl[])(OBJWORK *) = {
    htBoss03Null,
    htBoss03PuppetWaitInit,
    htBoss03PuppetWait,
    htBoss03Init,
    htBoss03MainInit,
    htBoss03Main,
    htBoss03HomingAttackSetInit,
    htBoss03HomingAttackSet,
    htBoss03HomingAttackInit,
    htBoss03HomingAttack,
    htBoss03Init2,
    htBoss03RollingAttackSetInit,
    htBoss03RollingAttackSet,
    htBoss03RollingAttackInit,
    htBoss03RollingAttackWait,
    htBoss03RollingAttack,
    htBoss03Rolling2JumpHomingInit,
    htBoss03Rolling2JumpHoming,
    htBoss03Rolling2JumpHoming2Init,
    htBoss03Rolling2JumpHoming,
    htBoss03Rolling2JumpHomingWait,
    htBoss03JumpHomingAttackInit,
    htBoss03JumpHomingAttack,
    htBoss03Hit0Init,
    htBoss03Hit,
    htBoss03Hit1Init,
    htBoss03Hit,
    htBoss03Hit2Init,
    htBoss03Hit,
    htBoss03Hit3Init,
    htBoss03Hit,
    htBoss03ExplosionInit,
    htBoss03ExplosionBeforeA,
    htBoss03ExplosionBeforeB,
    htBoss03Explosion,
    htBoss03ExplosionEndInit,
    htBoss03ExplosionEnd,
    htBoss03ExplosionEnd2,
};

// 33 handler pointers followed by a zero word before the next aligned table.
void (*ObjBoss03SubTbl[])(OBJWORK *) = {
    htBoss03SubNull,
    htBoss03SubJump00,
    htBoss03SubJump01,
    htBoss03SubJump02,
    htBoss03SubJump03,
    htBoss03SubJump04,
    htBoss03SubJump05,
    htBoss03SubJump06,
    htBoss03SubJump07,
    htBoss03SubHoming00,
    htBoss03SubHoming01,
    htBoss03SubHoming02,
    htBoss03SubHoming03,
    htBoss03SubHoming04,
    htBoss03SubHoming05,
    htBoss03SubHoming06,
    htBoss03SubHoming07,
    htBoss03SubJumpHoming00,
    htBoss03SubJumpHoming01,
    htBoss03SubJumpHoming02,
    htBoss03SubJumpHoming03,
    htBoss03SubJumpHoming04,
    htBoss03SubJumpHoming05,
    htBoss03SubJumpHoming06,
    htBoss03SubJumpHoming07,
    htBoss03SubHit00,
    htBoss03SubHit01,
    htBoss03SubHit10,
    htBoss03SubHit11,
    htBoss03SubHit20,
    htBoss03SubHit21,
    htBoss03SubHit30,
    htBoss03SubHit31,
};
