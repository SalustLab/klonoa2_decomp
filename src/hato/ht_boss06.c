#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "hoshino/h_sound.h"
#include "nakano/camera.h"
#include "nakano/light.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/mimesys.h"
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
extern s32 ht_g_atk_table[64];

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern s32 abGetTexIndex(s32 id);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern void htB2_CircleAttackSet(sceVu0FVECTOR pos, f32 start_len, f32 width, f32 spd, s32 timer, s32 tex, s32 div);
extern void (*ObjBoss06Tbl[])(OBJWORK *);
extern void htJigenControlCmn(s32 *fl_jigen, s32 max);
extern s32 htHitCheckBalloonCmn2(sceVu0FVECTOR me_pos, f32 range);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htBoss06MistBallDel(OBJWORK *objw);
extern f32 htCalcHeightInter2SpdY(f32 start, f32 end, f32 g, s32 count);
extern s32 htCalcInterPoint2RouteByY(f32 v0, f32 gg, f32 yy1, f32 yy0);
extern void htCalcRotTarget(sceVu0FVECTOR pos, sceVu0FVECTOR target, sceVu0FVECTOR rot);
extern f32 htCalcRotYKlonoaMuki(OBJWORK *objw);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale, s32 life, f32 spdxz);
extern s32 htDeleteZakoCmn(void);
extern void htDrawSphereNoTex(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len, s32 x_max, s32 y_max, s32 f_abe);
extern OBJWORK *htGetObjworkMem(s32 size);
extern void htHajikareKlonoa(OBJWORK *objw, OBJWORK *klonoa, s32 rt_len);
extern s32 htHitCheckKlonoaBossCmn2(sceVu0FVECTOR pos, sceVu0FVECTOR tar_pos, f32 range);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern f32 htRotateRot(f32 org, f32 dd);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern void htSetBoss06MistBall(OBJWORK *boss, s32 rt_spd, s32 offset);
extern void htSetBoss06MistBallDash(OBJWORK *boss, s32 rt_spd, s32 offset);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetItem(void);
extern void htSetItemCoinRouteCircle(void);
extern OBJWORK *htSetTakaEffect(void);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htUgoYukaChg(OBJWORK *objw, s32 opt);
extern OBJWORK *htUgoYukaSet(sceVu0FVECTOR pos, sceVu0FVECTOR rot, s32 rt_now);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);
extern void OkBalloonDieM(void);
extern void OkSetJChild(OBJWORK *objw, s32 stat, s32 rno, s32 mcn);
extern void OkSetSwitchFlag(s32 id, s32 swid);

// Sphere effect fields accessed by htBoss06SubSpirit03 and htBoss06SubSpirit04.
typedef struct {
    u8 pad00[0x10];
    sceVu0FVECTOR posi;
    u8 pad20[4];
    s32 comm;
} htBoss06Sphere;

extern s32 taka_EffCreate(s32 type);
extern htBoss06Sphere *taka_EffGetWork(s32 uid);

// Partial work layout. htSetBoss06 allocates 0x1000 bytes.
typedef struct {
    SFXOBJ *sfx_boss;
    u8 pad04[8];
    SFXOBJ *sfx_boss_last;
    u8 pad10[0x10];
    OBJWORK *yuka[4];
    sceVu0FVECTOR hit_pos;
    sceVu0FVECTOR w_pos;
    sceVu0FVECTOR c_pos;
    sceVu0FVECTOR head_pos;
    sceVu0FVECTOR eye_pos;
    sceVu0FVECTOR ag_pos;
    sceVu0FVECTOR leg_ri_pos;
    sceVu0FVECTOR leg_le_pos;
    s32 atk_pat[8][8];
    s32 atk_num;
    s32 atk_sub;
    s32 atk_st;
    s32 atk_ed;
    s32 hit_damage;
    s32 hit_max;
    s32 hit_2nd;
    s32 hit_3rd;
    s32 mot_num; // 0x1D0
    s32 mot_pre;
    s32 klo_rand;
    s32 klo_ele;
    s32 klo_ele_down;
    s32 klo_ele_down_cnt;
    s32 f_eye;
    s32 f_klo_hit;
    s32 tex_ring;
    u8 pad1F4[0xC];
    s32 rt_max;
    u8 pad204[4];
    s32 f_2damage;
    u8 pad20C[4];
    s32 rt_spd;
    s32 rt_acc;
    s32 rt_brake;
    s32 rt_around;
    f32 hit_range_2damage;
    f32 fall_g;
    f32 para_spd_v0;
    f32 y_off;
    f32 boss_hit_range;
    f32 cam_klo_ele_up;
    f32 weak_clut_st;
    f32 weak_clut;
    u8 pad240[8];
    f32 para_jump_up_g;
    f32 para_jump_do_g;
    s32 pad250;
    s32 para_rt_spd_1st;
    s32 para_rt_brake_def;
    s32 para_rt_acc_def;
    s32 para_brake_wait;
    u8 pad264[0xC];
    f32 hit_2damage_go;
    f32 mist_len;
    f32 jump_up_g;
    f32 jump_do_g;
    s32 f_next_homing;
    s32 rt_spd_1st;
    s32 rt_brake_def;
    s32 rt_acc_def;
    s32 brake_wait;
    s32 super_brake_wait;
    s32 jump_top_wait;
    s32 jump_top_wait_def;
    f32 spd_v0;
    f32 super_spd_v0;
    f32 super_jump_up_g;
    f32 super_jump_do_g;
    s32 pad2B0;
    s32 super_rt_spd_1st;
    s32 super_rt_brake_def;
    s32 super_rt_acc_def;
    s32 rt_dash_spd; // 0x2C0
    s32 rt_dash_brake_v0;
    s32 rt_dash_brake_acc;
    s32 rt_dash_around;
    s32 rt_dash_wait;
    s32 rt_dash_mist_rolling_spd;
    s32 rt_dash_mist_offset;
    s32 pad2DC;
    s32 rt_dash_mist_spd;
    s32 rt_dash_mist_brake_v0;
    s32 rt_dash_mist_brake_acc;
    s32 rt_dash_mist_around;
    f32 sp_jump_spd;
    f32 sp_jump_up_g;
    f32 sp_jump_do_g;
    s32 pad2FC;
    s32 sp_st_wait;
    s32 sp_atk_wait;
    s32 sp_ed_wait;
    s32 rt_homing_hanten_spd;
    s32 circ_timer;
    s32 circ_div;
    s32 sp_ed_mot_wait;
    s32 pad31C;
    f32 circ_len;
    f32 circ_width;
    f32 circ_spd;
    f32 circ_height;
    s32 rt_homing_spd;
    s32 rt_homing_acc;
    s32 rt_escape_spd;
    s32 wait_homing_dash;
    s32 boss_go_around;
    s32 mist_go_around;
    s32 mist_spd;
    s32 rt_homing_muki_off;
    s32 ho_mist_atk_fl;
    s32 ho_mist_atk_timer;
    s32 ho_mist_atk_muteki_time;
    s32 ho_mist_atk_nomuteki_time;
    s32 tex_mist;
    s32 tex_anm;
    s32 cam_pre_klo_spd;
    s32 f_fall_type;
    s32 f_mist_hit;
    s32 f_super_mist;
    s32 fl_yuka;
    s32 fl_head;
    s32 fl_jigen[4];
    s32 cam_set;
    s32 cam_now;
    s32 mode_now;
    s32 mode_pre;
    OBJWORK *taka_eff;
    htBoss06Sphere *taka_sph_para;
    u8 pad3A8[8];
    s32 taka_sph_uid;
    u8 pad3B4[8];
    s32 f_heart_count;
    u8 pad3C0[0xC];
    s32 d_num;
    u8 pad3D0[0x20];
    f32 df_len;
    u8 pad3F4[8];
    f32 d_mime_weight;
    s32 d_mime_a;
    s32 d_mime_b;
    u8 pad408[8];
    sceVu0FVECTOR tpos[64];
    s32 tpos_st;
    s32 n_flaer;
    s32 fl_counter;
    s32 n_dd_flaer;
    f32 flaer_dd;
    f32 flaer_len;
    f32 flaer_len_dd;
    f32 flaer_offset;
    sceVu0IVECTOR col;
    sceVu0IVECTOR tar;
    sceVu0FVECTOR jump_pos;
    htSndData se_tame;
    htDelaySetData voice; // 0x880
    f32 se_hdash_asi0;
    f32 se_hdash_asi1;
    f32 se_escape_asi0;
    f32 se_escape_asi1;
    f32 se_hrev_asi0;
    f32 se_hrev_asi1;
    f32 se_hrev_asi2;
    u8 pad8AC[4];
    f32 se_jump_asi0;
    f32 se_jump_asi1;
} htBoss06Data;

#define BOSS06(objw) ((htBoss06Data *)(objw)->work)

extern void (*ObjBoss06SubTbl[])(OBJWORK *);
extern s32 func_00127F58(sceVu0FVECTOR me, sceVu0FVECTOR tar, f32 range);
extern s32 htDeleteHtItem(void);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);

static void htBoss06Sub(OBJWORK *objw);

void htDeleteMist(void) {
    OBJWORK *mist;
    s32 index = 0;

    while ((mist = OkGetOBJWORKD(7, 5, index, &index)) != NULL)
        htBoss06MistBallDel(mist);
}

void htKuzureYukaSet(OBJWORK *objw) {
    sceVu0FVECTOR pos, rot;

    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    BOSS06(objw)->yuka[0] = htUgoYukaSet(pos, rot, 0);
    rot[1] = -M_PI_2f;
    BOSS06(objw)->yuka[1] = htUgoYukaSet(pos, rot, BOSS06(objw)->rt_max / 4);
    rot[1] = M_PIf;
    BOSS06(objw)->yuka[2] = htUgoYukaSet(pos, rot, BOSS06(objw)->rt_max / 2);
    rot[1] = M_PI_2f;
    BOSS06(objw)->yuka[3] = htUgoYukaSet(pos, rot, BOSS06(objw)->rt_max * 3 / 4);
}

static void htKuzureYukaChange(OBJWORK *objw, s32 opt) {
    htUgoYukaChg(BOSS06(objw)->yuka[0], opt);
    htUgoYukaChg(BOSS06(objw)->yuka[1], opt);
    htUgoYukaChg(BOSS06(objw)->yuka[2], opt);
    htUgoYukaChg(BOSS06(objw)->yuka[3], opt);
}

static f32 htBossSetLegs(OBJWORK *objw) {
    sceVu0FVECTOR right, left, pos;
    f32 y;

    left[1] = BOSS06(objw)->leg_le_pos[1];
    right[1] = BOSS06(objw)->leg_ri_pos[1];
    MichiPosi(&objw->rtw, pos);
    y = right[1] < left[1] ? right[1] : left[1];
    return objw->posi[1] + 40.0f - y;
}

static void htMimeControl(OBJWORK *objw) {
    if (objw->spd[1] < 0.0f) {
        BOSS06(objw)->d_mime_weight -= 0.05f;
        if (BOSS06(objw)->d_mime_weight < 0.0f)
            BOSS06(objw)->d_mime_weight = 0.0f;
    } else {
        BOSS06(objw)->d_mime_weight += 0.05f;
        if (BOSS06(objw)->d_mime_weight > 1.0f)
            BOSS06(objw)->d_mime_weight = 1.0f;
    }
}

static s32 htHitCheckEleKlonoa(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    sceVu0FVECTOR pos, klo_pos;
    s32 hit, body;

    sceVu0CopyVector(klo_pos, klo->posi);
    BOSS06(objw)->fl_head = 0;
    hit = htHitCheckKlonoaBossCmn2(BOSS06(objw)->head_pos, klo_pos, 100.0f);
    if (hit)
        BOSS06(objw)->fl_head = 1;
    body = htHitCheckKlonoaBossCmn2(BOSS06(objw)->hit_pos, klo_pos, BOSS06(objw)->boss_hit_range);
    if (body)
        hit = body;

    sceVu0CopyVector(pos, BOSS06(objw)->hit_pos);
    if (htHitCheckBalloonCmnC(pos, BOSS06(objw)->boss_hit_range))
        OkBalloonDieM();

    BOSS06(objw)->f_2damage = 0;
    if (!BOSS06(objw)->klo_ele) {
        if (hit || BOSS06(objw)->fl_head == 1) {
            BOSS06(objw)->fl_head = 0;
            return hit;
        }
        return 0;
    }

    if (BOSS06(objw)->fl_head == 1)
        return 0;
    if (!hit)
        return 0;
    if (BOSS06(objw)->hit_range_2damage < klo->spd[1])
        return 2;
    BOSS06(objw)->f_2damage = 1;
    return 3;
}

static f32 htCalcYPos(OBJWORK *objw) {
    objw->posi[1] -= objw->spd[1];
    objw->spd[1] -= BOSS06(objw)->fall_g;
    return objw->posi[1];
}

static void htCamJump(OBJWORK *objw) {
    s32 max, dist;

    if (objw->bun0 >= 29 && objw->bun0 <= 41)
        return;
    max = BOSS06(objw)->rt_max;
    dist = GetMichinori(&objw->rtw) - GetMichinori(&GameGbl.klonoa->rtw);
    if (dist < 0)
        dist += max;

    if (objw->bun0 >= 53) {
        if (dist < max / 4 * 3 && dist > max / 4)
            BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 23, BOSS06(objw)->cam_pre_klo_spd);
        else
            BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 20, BOSS06(objw)->cam_pre_klo_spd);
    } else {
        if (dist < max / 4 * 3 && dist > max / 4)
            BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 3, BOSS06(objw)->cam_pre_klo_spd);
        else
            BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS06(objw)->cam_pre_klo_spd);
    }
}

static void htCamControl6(OBJWORK *objw) {
    OBJWORK *klo;
    s32 cam;

    if (GameGbl.cam.mode != 7) {
        klo = GameGbl.klonoa;
        cam = BOSS06(objw)->cam_set;
        if (BOSS06(objw)->cam_now != cam) {
            GameGbl.cam.mode = 10;
            SetBossCamTbl(cam);
            BOSS06(objw)->cam_now = cam;
        }
        BOSS06(objw)->cam_pre_klo_spd = GetMichinori(&klo->rtw);
    }
}

static void htSetBrakeVal(OBJWORK *objw, s32 spd, s32 brake, s32 brake_acc) {
    s32 sign = spd < 0 ? -1 : 1;

    BOSS06(objw)->rt_brake = sign * brake;
    sign = -sign;
    BOSS06(objw)->rt_acc = sign * brake_acc;
}

static f32 htSetMukiRot(OBJWORK *objw, s32 spd, f32 rev) {
    GetMichiVec(&objw->rtw, objw->muki);
    if (spd < 0) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[2] = -objw->muki[2];
    }
    return htReviseRot(objw->rot[1], atan2f(-objw->muki[0], -objw->muki[2]), rev);
}

static f32 htSetMukiRot2(OBJWORK *objw, s32 spd, f32 rev, s32 rt_off) {
    MichiMove(&objw->rtw, rt_off);
    GetMichiVec(&objw->rtw, objw->muki);
    MichiMove(&objw->rtw, -rt_off);
    objw->muki[0] = -objw->muki[0];
    objw->muki[2] = -objw->muki[2];
    return htReviseRot(objw->rot[1], atan2f(-objw->muki[0], -objw->muki[2]), rev);
}

static f32 htSetMukiRot3(OBJWORK *objw, s32 spd, f32 rev) {
    f32 rot = objw->rot[1] - (f32)spd / BOSS06(objw)->rt_max * M_TWOPIf;

    if (rot < -M_PIf)
        rot += M_TWOPIf;
    else if (rot > M_PIf)
        rot -= M_TWOPIf;
    return rot;
}

static s32 htHitCheckKlonoaBoss(OBJWORK *objw) {
    s32 hit = htHitCheckEleKlonoa(objw);
    s32 ret;

    if (hit == 2) {
        objw->bun0 = 9;
        ret = 1;
    } else if (hit == 3) {
        objw->bun0 = 9;
        ret = 1;
    } else if (hit == 1) {
        if (BOSS06(objw)->f_klo_hit == 1) {
            BOSS06(objw)->f_klo_hit = 0;
            htHuttobiKlonoa(objw, GameGbl.klonoa, BOSS06(objw)->rt_max);
        }
        ret = 0;
    } else if (hit == 4) {
        if (BOSS06(objw)->f_klo_hit == 1) {
            BOSS06(objw)->f_klo_hit = 0;
            htHajikareKlonoa(objw, GameGbl.klonoa, BOSS06(objw)->rt_max);
        }
        ret = 0;
    }
    // Retail returns the incoming s1 when none of the hit codes matched.
    return ret;
}

OBJWORK *htJigenSearch(s32 n_jigen) {
    s32 index = 0;
    s32 n = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKD(3, 0x1000, index, &index)) != NULL) {
        if (n == n_jigen)
            return objw;
        n++;
    }
    return NULL;
}

static void htBoss06AtkPatControlInit(OBJWORK *objw) {
    if (BOSS06(objw)->atk_st == 0) {
        BOSS06(objw)->atk_st = 1;
        BOSS06(objw)->atk_ed = 3;
        BOSS06(objw)->atk_num = 1;
        BOSS06(objw)->atk_sub = 0;
    } else if (BOSS06(objw)->atk_st == 1) {
        BOSS06(objw)->atk_st = 4;
        BOSS06(objw)->atk_ed = 7;
        BOSS06(objw)->atk_num = 4;
        BOSS06(objw)->atk_sub = 0;
    }
}

static void htBoss06AtkPatControl(OBJWORK *objw) {
    s32 num = BOSS06(objw)->atk_num;
    s32 sub = BOSS06(objw)->atk_sub;
    s32 pat;

    if (sub == 8) {
        BOSS06(objw)->atk_num = htGetRand() % (BOSS06(objw)->atk_ed - BOSS06(objw)->atk_st + 1) + BOSS06(objw)->atk_st;
        BOSS06(objw)->atk_sub = 0;
        num = BOSS06(objw)->atk_num;
        sub = BOSS06(objw)->atk_sub;
    }
    pat = BOSS06(objw)->atk_pat[num][sub];
    BOSS06(objw)->atk_sub++;
    switch (pat) {
        case 0:
            BOSS06(objw)->mode_pre = BOSS06(objw)->mode_now;
            BOSS06(objw)->mode_now = 1;
            objw->bun0 = 5;
            break;
        case 1:
            BOSS06(objw)->mode_pre = BOSS06(objw)->mode_now;
            BOSS06(objw)->mode_now = 2;
            objw->bun0 = 24;
            break;
        case 2:
            BOSS06(objw)->mode_pre = BOSS06(objw)->mode_now;
            BOSS06(objw)->mode_now = 3;
            objw->bun0 = 26;
            break;
    }
}

static void htBoss06RandomMichiSet(OBJWORK *objw, f32 tar_py) {
    s32 michi;
    sceVu0FVECTOR pos;

    michi = GetMichinori(&GameGbl.klonoa->rtw) + BOSS06(objw)->rt_max / 2;
    if (michi > BOSS06(objw)->rt_max)
        michi -= BOSS06(objw)->rt_max;
    SetMichinori(&objw->rtw, michi);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

void htDrawBoss06(OBJWORK *objw) {
    SFXOBJ *sfx = BOSS06(objw)->sfx_boss;
    sceVu0FMATRIX normal, light;

    SetObjCondition(sfx, 1);
    SetBaseMatrix(sfx, objw->rot, objw->posi, 1);
    SetObjPause(sfx, GameGbl.pause_flag);
    nkSetLightNo(normal, light, 0, objw->posi);
    SetObjNormalLight(sfx, normal);
    SetObjLightColor(sfx, light);
    if (objw->bun0 >= 9 && objw->bun0 <= 13)
        MimeSet(sfx, BOSS06(objw)->d_mime_a, BOSS06(objw)->d_mime_b, BOSS06(objw)->d_mime_weight);
    SetSfxVariationClut(sfx, 0, 1, BOSS06(objw)->weak_clut);
    ModelDraw(sfx);
}

static void htDrawEff06Def(OBJWORK *objw) {
    abSetShadow(objw->posi, BOSS06(objw)->sfx_boss);
}

static void htDrawEff06Check(OBJWORK *objw) {
    htDrawSphereNoTex(BOSS06(objw)->c_pos, objw->rot, 50.0f, 10, 10, 1);
}

void htDrawEff06(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    s32 i, index;
    f32 len;

    SETVEC(c0, BOSS06(objw)->col[0], BOSS06(objw)->col[1], BOSS06(objw)->col[2], BOSS06(objw)->col[3]);
    SETVEC(c1, 0, 0, 0, 0);
    len = BOSS06(objw)->flaer_len;
    index = BOSS06(objw)->tpos_st;
    for (i = 0; i < BOSS06(objw)->n_flaer; i += BOSS06(objw)->n_dd_flaer) {
        abDrawFlaer(BOSS06(objw)->tpos[index], len, c0, c1, BOSS06(objw)->flaer_offset);
        len += BOSS06(objw)->flaer_dd;
        index--;
        if (index < 0)
            index += 64;
    }
    abSetShadow(objw->posi, BOSS06(objw)->sfx_boss);
}

static void func_0014CB08(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    s32 i, index;
    f32 len;

    SETVEC(c0, BOSS06(objw)->col[0], BOSS06(objw)->col[1], BOSS06(objw)->col[2], BOSS06(objw)->col[3]);
    SETVEC(c1, 0, 0, 0, 0);
    len = 50.0f;
    index = BOSS06(objw)->tpos_st;
    for (i = 0; i < BOSS06(objw)->n_flaer; i += 2) {
        abDrawFlaer(BOSS06(objw)->tpos[index], len, c0, c1, -250.0f);
        len -= 8.0f;
        index--;
        if (index < 0)
            index += 64;
    }
    abSetShadow(objw->posi, BOSS06(objw)->sfx_boss);
}

void htSetBoss06(void) {
    OBJWORK *objw;
    s32 i, j, num;

    objw = htGetObjworkMem(0x1000);
    if (!objw)
        return;

    BOSS06(objw)->sfx_boss = GetSfxObjectData(0x388);
    SetObjClipFlag(BOSS06(objw)->sfx_boss, 0);
    SetActIp(BOSS06(objw)->sfx_boss, 1);
    BOSS06(objw)->sfx_boss_last = GetSfxObjectData(0x38A);
    SetObjClipFlag(BOSS06(objw)->sfx_boss_last, 0);
    SetActIp(BOSS06(objw)->sfx_boss_last, 1);
    BOSS06(objw)->tex_mist = abGetTexIndex(0x86);
    objw->stat0 = 7;
    objw->stat1 = 4;
    objw->bun0 = 1;
    ht_g_boss->f_momet = kzCheckGenju();

    SetRouteNo(&objw->rtw, 0);
    BOSS06(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, BOSS06(objw)->rt_max / 2);
    BOSS06(objw)->f_heart_count = 0;
    BOSS06(objw)->d_num = 1;
    BOSS06(objw)->df_len = 10.0f;
    BOSS06(objw)->d_mime_a = 1;
    BOSS06(objw)->d_mime_b = 2;
    BOSS06(objw)->d_mime_weight = 0.5f;
    BOSS06(objw)->fl_yuka = 1;
    BOSS06(objw)->taka_eff = htSetTakaEffect();
    BOSS06(objw)->f_klo_hit = 1;
    BOSS06(objw)->jump_top_wait_def = 30;
    BOSS06(objw)->f_fall_type = 1;
    BOSS06(objw)->cam_klo_ele_up = -8.0f;
    BOSS06(objw)->f_eye = 0;
    BOSS06(objw)->tex_anm = 0;
    BOSS06(objw)->y_off = -240.0f;
    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] += BOSS06(objw)->y_off;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;

    BOSS06(objw)->boss_hit_range = 130.0f;
    BOSS06(objw)->atk_st = 0;
    BOSS06(objw)->atk_ed = 0;
    BOSS06(objw)->hit_range_2damage = -15.5f;
    BOSS06(objw)->hit_2damage_go = -3.0f;
    BOSS06(objw)->spd_v0 = 27.5f;
    BOSS06(objw)->jump_up_g = 0.5f;
    BOSS06(objw)->jump_do_g = 1.5f;
    BOSS06(objw)->rt_spd_1st = 0x5000;
    BOSS06(objw)->rt_acc_def = 0x700;
    BOSS06(objw)->rt_brake_def = 0x9000;
    BOSS06(objw)->brake_wait = 0;
    BOSS06(objw)->super_spd_v0 = 50.0f;
    BOSS06(objw)->super_jump_up_g = 1.0f;
    BOSS06(objw)->super_jump_do_g = 1.5f;
    BOSS06(objw)->super_rt_spd_1st = 0x5000;
    BOSS06(objw)->super_rt_acc_def = 0x600;
    BOSS06(objw)->super_rt_brake_def = 0x8000;
    BOSS06(objw)->super_brake_wait = 0;
    BOSS06(objw)->para_spd_v0 = BOSS06(objw)->spd_v0;
    BOSS06(objw)->para_jump_up_g = BOSS06(objw)->jump_up_g;
    BOSS06(objw)->para_jump_do_g = BOSS06(objw)->jump_do_g;
    BOSS06(objw)->para_rt_spd_1st = BOSS06(objw)->rt_spd_1st;
    BOSS06(objw)->para_rt_brake_def = BOSS06(objw)->rt_brake_def;
    BOSS06(objw)->para_rt_acc_def = BOSS06(objw)->rt_acc_def;
    BOSS06(objw)->para_brake_wait = BOSS06(objw)->brake_wait;

    BOSS06(objw)->rt_homing_spd = 0x8000;
    BOSS06(objw)->rt_escape_spd = 0x1E00;
    BOSS06(objw)->rt_homing_acc = 0xB0;
    BOSS06(objw)->wait_homing_dash = 0;
    BOSS06(objw)->boss_go_around = 4;
    BOSS06(objw)->mist_go_around = 12;
    BOSS06(objw)->rt_homing_muki_off = 0x84000;
    BOSS06(objw)->rt_homing_hanten_spd = 0x7000;
    BOSS06(objw)->mist_spd = 0x9000;
    BOSS06(objw)->rt_dash_spd = 0x6000;
    BOSS06(objw)->rt_dash_brake_v0 = 0x6000;
    BOSS06(objw)->rt_dash_brake_acc = 0x100;
    BOSS06(objw)->rt_dash_around = 8;
    BOSS06(objw)->rt_dash_wait = 60;
    BOSS06(objw)->rt_dash_mist_spd = 0x6000;
    BOSS06(objw)->rt_dash_mist_rolling_spd = 0x9000;
    BOSS06(objw)->rt_dash_mist_brake_v0 = 0x6000;
    BOSS06(objw)->rt_dash_mist_brake_acc = 0x100;
    BOSS06(objw)->rt_dash_mist_around = 8;
    BOSS06(objw)->rt_dash_mist_offset = 0x1A4000;
    BOSS06(objw)->ho_mist_atk_fl = 1;
    BOSS06(objw)->ho_mist_atk_timer = 60;
    BOSS06(objw)->ho_mist_atk_muteki_time = 150;
    BOSS06(objw)->ho_mist_atk_nomuteki_time = 150;

    BOSS06(objw)->sp_jump_spd = 23.0f;
    BOSS06(objw)->sp_jump_up_g = 0.7f;
    BOSS06(objw)->sp_jump_do_g = 1.0125f;
    BOSS06(objw)->sp_st_wait = 60;
    BOSS06(objw)->sp_atk_wait = 600;
    BOSS06(objw)->sp_ed_wait = 10;
    BOSS06(objw)->sp_ed_mot_wait = 60;
    BOSS06(objw)->circ_timer = 130;
    BOSS06(objw)->circ_div = 24;
    BOSS06(objw)->circ_len = 10.0f;
    BOSS06(objw)->circ_width = 50.0f;
    BOSS06(objw)->circ_spd = 3.0f;
    BOSS06(objw)->circ_height = -8.0f;
    BOSS06(objw)->mist_len = 30.0f;

    num = 0;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++)
            BOSS06(objw)->atk_pat[i][j] = ht_g_atk_table[num++];
    }

    BOSS06(objw)->voice.count = 4;
    BOSS06(objw)->voice.inter = 5;
    BOSS06(objw)->voice.d_pitch = -60;
    BOSS06(objw)->voice.d_vol = -0.0125f;
    BOSS06(objw)->se_hdash_asi0 = 18.0f;
    BOSS06(objw)->se_hdash_asi1 = 64.0f;
    BOSS06(objw)->se_escape_asi0 = 47.0f;
    BOSS06(objw)->se_escape_asi1 = 129.0f;
    BOSS06(objw)->se_hrev_asi0 = 5.0f;
    BOSS06(objw)->se_hrev_asi1 = 30.0f;
    BOSS06(objw)->se_hrev_asi2 = 65.0f;
    BOSS06(objw)->se_jump_asi0 = 20.0f;
    BOSS06(objw)->se_jump_asi1 = 0.0f;

    htKuzureYukaSet(objw);
    BOSS06(objw)->hit_damage = 0;
    BOSS06(objw)->hit_max = 10;
    BOSS06(objw)->hit_2nd = 5;
    BOSS06(objw)->hit_3rd = 8;
    htRestartBossLoad(objw, &BOSS06(objw)->hit_damage);
}

static void htBoss06PuppetWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss06PuppetWait(OBJWORK *objw) {
    if (hr_pt_check() == 0)
        objw->bun0++;
}

static void htBoss06Init(OBJWORK *objw) {
    objw->draw = htDrawBoss06;
    objw->dreff = htDrawEff06Def;
    BOSS06(objw)->fl_jigen[2] = 1;
    htSetDamagePara(ht_g_boss, BOSS06(objw)->hit_damage, BOSS06(objw)->hit_max, BOSS06(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS06(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    objw->bun0++;
}

static void htBoss06FirstAttack(OBJWORK *objw) {
    htDeleteMist();
    htBoss06AtkPatControl(objw);
}

static void htBoss06MainInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun0++;
    objw->bun1 = 1;
    objw->spd[1] = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
    objw->posi[2] = pos[2];
    BOSS06(objw)->para_spd_v0 = BOSS06(objw)->spd_v0;
    BOSS06(objw)->para_jump_up_g = BOSS06(objw)->jump_up_g;
    BOSS06(objw)->para_jump_do_g = BOSS06(objw)->jump_do_g;
    BOSS06(objw)->para_rt_spd_1st = BOSS06(objw)->rt_spd_1st;
    BOSS06(objw)->para_rt_brake_def = BOSS06(objw)->rt_brake_def;
    BOSS06(objw)->para_rt_acc_def = BOSS06(objw)->rt_acc_def;
    BOSS06(objw)->para_brake_wait = BOSS06(objw)->brake_wait;
    htDeleteMist();
}

static void htBoss06Main(OBJWORK *objw) {
    htBoss06Sub(objw);
    htHitCheckKlonoaBoss(objw);
    htCamJump(objw);
}

static void htBoss06ReturnJumpInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 michi;
    f32 inter;

    michi = GetMichinori(&GameGbl.klonoa->rtw);
    michi += BOSS06(objw)->rt_max / 4 + htGetRand() % 10 * (BOSS06(objw)->rt_max / 2) / 10;
    if (michi > BOSS06(objw)->rt_max)
        michi -= BOSS06(objw)->rt_max;
    SetMichinori(&objw->rtw, michi);
    MichiPosi(&objw->rtw, pos);
    BOSS06(objw)->fall_g = 0.4f;
    inter = 120.0f;
    objw->spd[1] = -htCalcHeightInter2SpdY(objw->posi[1], pos[1] + BOSS06(objw)->y_off, BOSS06(objw)->fall_g, inter);
    objw->spd[0] = (pos[0] - objw->posi[0]) / inter;
    objw->spd[2] = (pos[2] - objw->posi[2]) / inter;
    objw->bun0++;
    objw->bun1 = 60;
    BOSS06(objw)->mot_num = 9;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
}

static void htBoss06ReturnJump(OBJWORK *objw) {
    htBoss06Sub(objw);
    htHitCheckKlonoaBoss(objw);
    if (BOSS06(objw)->cam_set != 6)
        htCamJump(objw);
}

static void htBoss06HitInit(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;

    htSoundSEKeyOn(0xC80C804A0E20DL, objw->posi, 0, NULL);
    BOSS06(objw)->hit_damage++;
    BOSS06(objw)->y_off = -130.0f;
    objw->freg0 = objw->posi[0] - klo->posi[0];
    objw->freg1 = objw->posi[1] - klo->posi[1];
    objw->freg2 = objw->posi[2] - klo->posi[2];
    BOSS06(objw)->d_mime_a = 1;
    BOSS06(objw)->d_mime_b = 2;
    BOSS06(objw)->d_mime_weight = 0.0f;
    htBoss06AtkPatControlInit(objw);
    BOSS06(objw)->mot_num = 13;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    abSetBosshitA(BOSS06(objw)->hit_pos);
    if (objw->bun0 < 42)
        htSoundDelayKeyON(0xC80C804A0E103L, objw->posi, 0, &BOSS06(objw)->voice);
    else
        htSoundDelayKeyON(0xC80C804A0E108L, objw->posi, 0, &BOSS06(objw)->voice);
    objw->bun0++;
}

static void htBoss06HitPrePre(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    f32 abs_val;

    objw->posi[0] = klo->posi[0] + objw->freg0;
    objw->posi[1] = klo->posi[1] + objw->freg1;
    objw->posi[2] = klo->posi[2] + objw->freg2;

    // Retail tests both bounds with AND on all three axes.
    abs_val = objw->freg0 < 0.0f ? 2.0f : -2.0f;
    if (objw->freg0 < -5.0f && objw->freg0 > 5.0f)
        objw->freg0 = abs_val + objw->freg0;
    abs_val = objw->freg1 < 0.0f ? 2.0f : -2.0f;
    if (objw->freg1 < -5.0f && objw->freg1 > 5.0f)
        objw->freg1 = abs_val + objw->freg1;
    abs_val = objw->freg2 < 0.0f ? 2.0f : -2.0f;
    if (objw->freg2 < -5.0f && objw->freg2 > 5.0f)
        objw->freg2 = abs_val + objw->freg2;

    if (klo->spd[1] > BOSS06(objw)->hit_2damage_go && BOSS06(objw)->mode_now != 2 && BOSS06(objw)->f_2damage == 1) {
        if (objw->bun0 < 42)
            htSoundDelayKeyON(0xC80C804A0E103L, objw->posi, 0, &BOSS06(objw)->voice);
        else
            htSoundDelayKeyON(0xC80C804A0E108L, objw->posi, 0, &BOSS06(objw)->voice);
        BOSS06(objw)->mot_num = 14;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        BOSS06(objw)->f_2damage = 2;
    }
    if (klo->spd[1] > -1.0f)
        objw->bun0++;
    BOSS06(objw)->d_mime_weight += 0.05f;
    if (BOSS06(objw)->d_mime_weight > 1.0f)
        BOSS06(objw)->d_mime_weight = 1.0f;
}

static void htBoss06HitPre(OBJWORK *objw) {
    s32 michi, inter;
    sceVu0FVECTOR pos;

    // Only the faster second hit adds damage.
    if (BOSS06(objw)->f_2damage == 0) {
        objw->spd[1] = 15.0f;
    } else if (objw->spd[1] < -5.0f) {
        objw->spd[1] = 20.0f;
        BOSS06(objw)->hit_damage++;
        abSetBosshitA(BOSS06(objw)->hit_pos);
        htSoundSEKeyOn(0xC80C804A0E20DL, objw->posi, 0, NULL);
        BOSS06(objw)->d_mime_a = 1;
        BOSS06(objw)->d_mime_b = 3;
        BOSS06(objw)->d_mime_weight = 0.5f;
    } else {
        objw->spd[1] = 15.0f;
    }

    BOSS06(objw)->f_next_homing = 0;
    if (BOSS06(objw)->hit_damage >= BOSS06(objw)->hit_2nd && BOSS06(objw)->hit_damage < BOSS06(objw)->hit_3rd)
        BOSS06(objw)->f_next_homing = 1;
    BOSS06(objw)->fall_g = 0.4f;
    if (BOSS06(objw)->f_next_homing == 1) {
        michi = GetMichinori(&objw->rtw) + BOSS06(objw)->rt_max / 2;
    } else {
        michi = GetMichinori(&objw->rtw);
        michi += BOSS06(objw)->rt_max / 4 + htGetRand() % 10 * (BOSS06(objw)->rt_max / 2) / 10;
        if (michi > BOSS06(objw)->rt_max)
            michi -= BOSS06(objw)->rt_max;
    }
    SetMichinori(&objw->rtw, michi);
    MichiPosi(&objw->rtw, pos);
    inter = htCalcInterPoint2RouteByY(objw->spd[1], BOSS06(objw)->fall_g, objw->posi[1], pos[1]);
    objw->spd[0] = (pos[0] - objw->posi[0]) / inter;
    objw->spd[2] = (pos[2] - objw->posi[2]) / inter;
    if (!BOSS06(objw)->f_2damage)
        objw->freg0 = M_PIf * 3.0f / inter;
    else
        objw->freg0 = M_PIf * 5.0f / inter;
    objw->bun0++;
    if (objw->bun0 < 42)
        htSoundDelayKeyON(0xC80C804A0E102L, objw->posi, 0, &BOSS06(objw)->voice);
    else
        htSoundDelayKeyON(0xC80C804A0E109L, objw->posi, 0, &BOSS06(objw)->voice);
}

static void htBoss06Hit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htMimeControl(objw);
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->rot[0] = htRotateRot(objw->rot[0], objw->freg0);
    MichiPosi(&objw->rtw, pos);
    if (htCalcYPos(objw) > pos[1] + BOSS06(objw)->y_off) {
        htSoundSEKeyOn(0xC80C804A0E207L, objw->posi, 0, NULL);
        htCallAbEffectSmokeCirc(objw, pos, 8, -0.5f, 4.0f, 80, 6.0f);
        htCallAbEffectSmokeCirc(objw, pos, 16, -0.5f, 4.0f, 60, 8.0f);
        objw->bun0++;
        BOSS06(objw)->y_off = -50.0f;
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
        htCallAbEffectSmokeCirc(objw, objw->posi, 32, -0.5f, 4.0f, 60, 8.0f);
        objw->rot[0] = 0.0f;
        objw->rot[2] = 0.0f;
        BOSS06(objw)->mot_num = 20;
        SetAct(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->reg0 = 30;
        if (BOSS06(objw)->f_next_homing == 1) {
            htKuzureYukaChange(objw, 0);
            objw->bun0 = 14;
        }
        if (BOSS06(objw)->mode_now == 3) {
            BOSS06(objw)->fl_jigen[0] = 0;
            BOSS06(objw)->fl_jigen[1] = 0;
            BOSS06(objw)->fl_jigen[2] = 1;
            BOSS06(objw)->fl_jigen[3] = 0;
            htDeleteZakoCmn();
        }
        if (BOSS06(objw)->hit_damage >= BOSS06(objw)->hit_max)
            objw->bun0 = 55;
    }
}

static void htBoss06HitWait(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        BOSS06(objw)->f_2damage = 0;
        objw->bun0 = 15;
    }
}

static void htBoss06HitWait2(OBJWORK *objw) {
    BOSS06(objw)->mot_num++;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    BOSS06(objw)->f_2damage = 0;
    objw->bun0 = 22;
}

static void htBoss06ReturnInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss06Return00(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
    }
    htHitCheckKlonoaBoss(objw);
}

static void htBoss06Return01(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
        MichiPosi(&objw->rtw, pos);
        BOSS06(objw)->y_off = -80.0f;
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
    }
    htHitCheckKlonoaBoss(objw);
}

static void htBoss06Return02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num = 33;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
    }
    if (GetActCnt(BOSS06(objw)->sfx_boss) == BOSS06(objw)->se_jump_asi0)
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
    if (BOSS06(objw)->hit_damage >= BOSS06(objw)->hit_max)
        objw->bun0 = 55;
    htHitCheckKlonoaBoss(objw);
}

static void htBoss06GawInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    BOSS06(objw)->y_off = -280.0f;
    objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
    BOSS06(objw)->mot_num = 33;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    objw->bun0++;
}

static void htBoss06Gaw00(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
    }
    htHitCheckKlonoaBoss(objw);
}

static void htBoss06Gaw01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        if (BOSS06(objw)->mode_now == 5)
            objw->bun0 = 53;
        else
            objw->bun0 = 4;
    }
    htHitCheckKlonoaBoss(objw);
}

static void htBoss06FallingInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    pos[0] = objw->posi[0];
    pos[1] = 0.0f;
    pos[2] = objw->posi[2];
    sceVu0Normalize(objw->spd, pos);
    objw->spd[0] *= 7.0f;
    objw->spd[2] *= 7.0f;
    objw->spd[1] = 10.0f;
    BOSS06(objw)->cam_set = 53;
    objw->bun0++;
}

static void htBoss06Falling(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    if (htCalcYPos(objw) > 3000.0f)
        objw->bun0 = 28;
}

static void htBoss06DashAttackInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    BOSS06(objw)->rt_spd = BOSS06(objw)->rt_dash_spd;
    BOSS06(objw)->rt_brake = BOSS06(objw)->rt_dash_brake_v0;
    BOSS06(objw)->rt_acc = BOSS06(objw)->rt_dash_brake_acc;
    BOSS06(objw)->rt_around = BOSS06(objw)->rt_max / 4 * BOSS06(objw)->rt_dash_around;
    BOSS06(objw)->y_off = -275.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
    objw->posi[2] = pos[2];
    objw->spd[1] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    objw->bun0++;
    objw->bun1 = 16;
    BOSS06(objw)->mot_num = 15;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    BOSS06(objw)->mist_len = 30.0f;
}

static void htBoss06DashAttack(OBJWORK *objw) {
    htBoss06Sub(objw);
    htHitCheckKlonoaBoss(objw);
    BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 7, BOSS06(objw)->cam_pre_klo_spd);
}

static void htBoss06SpiritAttackInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 index, michi;
    OBJWORK *jigen;

    michi = GetMichinori(&objw->rtw);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->posi[1] = htBossSetLegs(objw);
    BOSS06(objw)->mot_num = 35;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    objw->bun0++;
    objw->bun1 = 26;
    BOSS06(objw)->fl_jigen[0] = 1;
    BOSS06(objw)->fl_jigen[1] = 1;
    BOSS06(objw)->fl_jigen[2] = 0;
    BOSS06(objw)->fl_jigen[3] = 0;
    index = 0;
    while ((jigen = OkGetOBJWORKD(3, 0x1000, index, &index)) != NULL)
        OkSetJChild(jigen, 0x804, 0, michi >> 12);
    htDeleteZakoCmn();
}

static void htBoss06SpiritAttack(OBJWORK *objw) {
    htBoss06Sub(objw);
    if (htHitCheckKlonoaBoss(objw) == 1) {
        htSoundSEKeyOFF(&BOSS06(objw)->se_tame);
        if (BOSS06(objw)->taka_sph_para)
            BOSS06(objw)->taka_sph_para->comm = 1;
    }
}

static void htCalcAttackRotBoss06(OBJWORK *objw, f32 sign_muki) {
    sceVu0FMATRIX mat;
    sceVu0FVECTOR pos, rot;
    f32 angle;

    sceVu0CopyVector(pos, objw->posi);
    pos[1] = 0.0f;
    angle = sign_muki < 0.0f ? -M_PI_2f : M_PI_2f;
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, angle);
    htRotTrans(pos, mat, pos);
    sceVu0Normalize(pos, pos);
    pos[0] *= 100.0f;
    pos[1] *= 100.0f;
    pos[2] *= 100.0f;
    sceVu0AddVector(pos, pos, objw->posi);
    htCalcRotTarget(objw->posi, pos, rot);
    objw->rot[1] = rot[1];
}

static void htBoss06Init2(OBJWORK *objw) {
    f32 sign_muki;

    hrRestartBossSave(objw, BOSS06(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    BOSS06(objw)->fall_g = 0.4f;
    objw->draw = htDrawBoss06;
    objw->dreff = htDrawEff06Def;
    BOSS06(objw)->fl_jigen[0] = 0;
    BOSS06(objw)->fl_jigen[1] = 0;
    BOSS06(objw)->fl_jigen[2] = 0;
    BOSS06(objw)->fl_jigen[3] = 1;
    htDeleteZakoCmn();
    htDeleteMist();
    htKuzureYukaChange(objw, 0);
    BOSS06(objw)->mode_now = 4;
    BOSS06(objw)->mode_pre = BOSS06(objw)->mode_now;
    BOSS06(objw)->cam_set = 54;
    sign_muki = htCalcRotYKlonoaMuki(objw);
    htCalcAttackRotBoss06(objw, sign_muki);
    objw->freg1 = sign_muki;
    objw->bun0++;
}

static void htBoss06HomingSetInit(OBJWORK *objw) {
    s32 michi;

    michi = GetMichinori(&GameGbl.klonoa->rtw);
    michi += BOSS06(objw)->rt_max / 4 + htGetRand() % 10 * (BOSS06(objw)->rt_max / 2) / 10;
    if (michi > BOSS06(objw)->rt_max)
        michi -= BOSS06(objw)->rt_max;
    SetMichinori(&objw->rtw, michi);
    MichiPosi(&objw->rtw, objw->posi);
    objw->freg0 = htBossSetLegs(objw);
    objw->posi[1] = 2000.0f;
    objw->spd[1] = 40.0f;
    objw->rot[0] = M_PIf;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    objw->reg0 = 100;
    objw->bun0++;
}

static void htBoss06HomingSetWait(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS06(objw)->mot_num = 30;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
    }
    htCalcAttackRotBoss06(objw, objw->freg1);
}

static void htBoss06HomingSet(OBJWORK *objw) {
    objw->freg0 = htBossSetLegs(objw);
    htCalcYPos(objw);
    if (objw->posi[1] < 400.0f) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
    }
}

static void htBoss06HomingSet2(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
        objw->bun0++;
    }
}

static void htBoss06HomingSet3(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss))
        objw->bun0++;
}

static void htBoss06HomingDashInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun0++;
    objw->bun1 = 36;
    objw->posi[1] = htBossSetLegs(objw);
    objw->rot[0] = M_PIf;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    BOSS06(objw)->rt_spd = htSearchKlonoa(objw, BOSS06(objw)->rt_homing_spd, BOSS06(objw)->rt_max);
    htSetBoss06MistBall(objw, BOSS06(objw)->rt_spd, 0);
    BOSS06(objw)->f_mist_hit = 0;
}

static void htBoss06HomingDash(OBJWORK *objw) {
    s32 i;
    objw->posi[1] = htBossSetLegs(objw);
    htBoss06Sub(objw);
    for (i = 0; i < 4; i++) {
        if (func_00127F58(objw->posi, BOSS06(objw)->yuka[i]->posi, 230.0f) == 1)
            objw->bun0 = 38;
    }
    BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 16, BOSS06(objw)->cam_pre_klo_spd);
}

static void htBoss06HomingEscapeInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun1 = 41;
}

static void htBoss06HomingHitInit(OBJWORK *objw) {
    if (GameGbl.kloLife[0]) {
        abSetBosshitA(BOSS06(objw)->hit_pos);
        htSoundDelayKeyON(0xC80C804A0E103L, objw->posi, 0, &BOSS06(objw)->voice);
        htSoundSEKeyOn(0xC80C804A0E20DL, objw->posi, 0, NULL);
        BOSS06(objw)->hit_damage++;
    }
    htDeleteMist();
    objw->spd[1] = -10.0f;
    objw->reg0 = 100;
    objw->bun0++;
    if (BOSS06(objw)->hit_damage >= BOSS06(objw)->hit_3rd)
        BOSS06(objw)->cam_set = 55;
    else
        BOSS06(objw)->cam_set = 19;
    BOSS06(objw)->mot_num = 28;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
}

static void htBoss06HomingHit(OBJWORK *objw) {
    htCalcYPos(objw);
    if (htCalcYPos(objw) > 1000.0f) {
        if (BOSS06(objw)->hit_damage >= BOSS06(objw)->hit_3rd) {
            BOSS06(objw)->fl_jigen[0] = 0;
            BOSS06(objw)->fl_jigen[1] = 0;
            BOSS06(objw)->fl_jigen[2] = 1;
            BOSS06(objw)->fl_jigen[3] = 0;
            htDeleteZakoCmn();
            htDeleteMist();
            objw->bun0 = 42;
            BOSS06(objw)->mode_pre = BOSS06(objw)->mode_now;
            BOSS06(objw)->mode_now = 5;
        } else {
            objw->bun0 = 29;
        }
    }
}

static void htBoss06HomingReturnInit(OBJWORK *objw) {
    BOSS06(objw)->fall_g = 0.4f;
    objw->spd[1] = 30.0f;
    htBoss06RandomMichiSet(objw, 400.0f);
    BOSS06(objw)->mot_num = 29;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    objw->bun0++;
    objw->bun1 = 64;
}

static void htBoss06HomingReturn(OBJWORK *objw) {
    htBoss06Sub(objw);
}

static void htBoss06CalcColPos(OBJWORK *objw, sceVu0FVECTOR pos) {
    s32 i;
    s32 index = BOSS06(objw)->tpos_st + 1;

    if (index >= 64)
        index = 0;
    BOSS06(objw)->tpos_st = index;
    sceVu0CopyVector(BOSS06(objw)->tpos[index], pos);
    for (i = 0; i < 4; i++) {
        if (BOSS06(objw)->col[i] < BOSS06(objw)->tar[i]) {
            BOSS06(objw)->col[i] += 2;
            if (BOSS06(objw)->col[i] > 255)
                BOSS06(objw)->col[i] = 255;
        } else if (BOSS06(objw)->col[i] > BOSS06(objw)->tar[i]) {
            BOSS06(objw)->col[i] -= 2;
            if (BOSS06(objw)->col[i] < 0)
                BOSS06(objw)->col[i] = 0;
        }
    }

    BOSS06(objw)->fl_counter++;
    if (BOSS06(objw)->fl_counter == 120) {
        SETVEC(BOSS06(objw)->tar, 0, 0, 64, 128);
    } else if (BOSS06(objw)->fl_counter > 240) {
        BOSS06(objw)->fl_counter = 0;
        SETVEC(BOSS06(objw)->tar, 64, 0, 0, 128);
    }
}

static void htBoss063rdAttackSetInit(OBJWORK *objw) {
    s32 i;

    objw->draw = htDrawBoss06;
    objw->dreff = htDrawEff06;
    BOSS06(objw)->flaer_dd = -2.0f;
    BOSS06(objw)->n_flaer = 64;
    BOSS06(objw)->n_dd_flaer = 2;
    BOSS06(objw)->flaer_len = 50.0f;
    BOSS06(objw)->flaer_len_dd = 4.0f;
    BOSS06(objw)->flaer_offset = -250.0f;
    BOSS06(objw)->fl_counter = 0;
    BOSS06(objw)->f_eye = 1;
    SETVEC(BOSS06(objw)->col, 0, 0, 0, 0);
    SETVEC(BOSS06(objw)->tar, 128, 0, 0, 128);
    BOSS06(objw)->tpos_st = 0;
    for (i = 0; i < 64; i++)
        sceVu0CopyVector(BOSS06(objw)->tpos[i], objw->posi);
    BOSS06(objw)->fl_jigen[0] = 0;
    BOSS06(objw)->fl_jigen[1] = 0;
    BOSS06(objw)->fl_jigen[2] = 0;
    BOSS06(objw)->fl_jigen[3] = 0;
    htDeleteZakoCmn();
    htSoundSEKeyOn(0xC80C804A0E205L, objw->posi, 0, NULL);
    objw->bun0++;
}

static void htBoss063rdAttackSet0(OBJWORK *objw) {
    if (BOSS06(objw)->flaer_len > 1000.0f) {
        BOSS06(objw)->flaer_len_dd *= -1.5f;
        objw->rot[0] = 0.0f;
        BOSS06(objw)->mot_num = 21;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
    BOSS06(objw)->flaer_len += BOSS06(objw)->flaer_len_dd;
    if (BOSS06(objw)->flaer_len_dd < 0.0f) {
        if (BOSS06(objw)->flaer_len < 500.0f) {
            BOSS06(objw)->flaer_len_dd = 0.0f;
            objw->bun0++;
        }
        if (BOSS06(objw)->mot_num != 22 && htCheckActEnd(BOSS06(objw)->sfx_boss)) {
            htSoundSEKeyOn(0xC80C80CA0E20FL, objw->posi, 0, NULL);
            BOSS06(objw)->mot_num++;
            SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        }
    }
}

static void htBoss063rdAttackSet1(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss063rdAttackSet2(OBJWORK *objw) {
    objw->spd[1] = 40.0f;
    BOSS06(objw)->cam_set = 56;
    objw->spd[0] = (0.0f - objw->posi[0]) / 60.0f;
    objw->spd[2] = (0.0f - objw->posi[2]) / 60.0f;
    objw->reg0 = 60;
    objw->bun0++;
    htSoundDelayKeyON(0xC80C804A0E104L, objw->posi, 0, &BOSS06(objw)->voice);
}

static void htBoss063rdAttackSet3(OBJWORK *objw) {
    if (objw->reg0) {
        objw->reg0--;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        objw->posi[0] = 0.0f;
        objw->posi[2] = 0.0f;
    }
    if (htCalcYPos(objw) > 0.0f && objw->spd[1] < 0.0f) {
        BOSS06(objw)->mot_num = 23;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0++;
    }
}

static void htBoss063rdAttackSet4(OBJWORK *objw) {
    SETVEC(BOSS06(objw)->tar, 256, 256, 256, 128);
    BOSS06(objw)->flaer_len_dd = 3.5f;
    objw->reg0 = 80;
    objw->bun0++;
    htSoundSEKeyOn(0xC80C80CA0E20EL, objw->posi, 0, NULL);
}

static void htBoss063rdAttackSet5(OBJWORK *objw) {
    BOSS06(objw)->flaer_len += BOSS06(objw)->flaer_len_dd;
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss063rdAttackSet6(OBJWORK *objw) {
    BOSS06(objw)->sfx_boss = BOSS06(objw)->sfx_boss_last;
    BOSS06(objw)->mot_num = 33;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    BOSS06(objw)->y_off = -240.0f;
    objw->posi[1] = BOSS06(objw)->y_off;
    SETVEC(BOSS06(objw)->tar, 0, 0, 0, 0);
    BOSS06(objw)->flaer_len_dd = -20.0f;
    objw->reg0 = 120;
    objw->bun0++;
    htKuzureYukaChange(objw, 1);
}

static void htBoss063rdAttackSet7(OBJWORK *objw) {
    BOSS06(objw)->flaer_len += BOSS06(objw)->flaer_len_dd;
    if (BOSS06(objw)->flaer_len < 0.0f) {
        BOSS06(objw)->flaer_len = 0.0f;
        BOSS06(objw)->flaer_len_dd = 0.0f;
        objw->dreff = htDrawEff06Def;
    }
    if (objw->reg0-- == 0)
        objw->bun0 = 51;
    if (BOSS06(objw)->mot_num != 2 && htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        if (BOSS06(objw)->mot_num == 34)
            BOSS06(objw)->mot_num = 2;
        else
            BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
}

static void htBoss06SuperJumpSetInit(OBJWORK *objw) {
    // Inferred from SuperJumpInit. This setup stores the route point in work.
    sceVu0FVECTOR pos;

    objw->draw = htDrawBoss06;
    objw->dreff = htDrawEff06Def;
    objw->bun0++;
    objw->bun1 = 46;
    objw->spd[1] = 0.0f;
    BOSS06(objw)->y_off = -240.0f;
    MichiPosi(&objw->rtw, BOSS06(objw)->jump_pos);
    objw->freg0 = 0.0f;
    htDeleteMist();
    BOSS06(objw)->para_spd_v0 = BOSS06(objw)->super_spd_v0 * 0.5f;
    BOSS06(objw)->para_jump_up_g = BOSS06(objw)->super_jump_up_g;
    BOSS06(objw)->para_jump_do_g = BOSS06(objw)->super_jump_do_g;
    BOSS06(objw)->para_rt_spd_1st = BOSS06(objw)->super_rt_spd_1st / 10;
    BOSS06(objw)->para_rt_brake_def = BOSS06(objw)->super_rt_brake_def / 10;
    BOSS06(objw)->para_rt_acc_def = BOSS06(objw)->super_rt_acc_def / 10;
    BOSS06(objw)->para_brake_wait = BOSS06(objw)->super_brake_wait / 10;
    BOSS06(objw)->f_eye = 2;
    BOSS06(objw)->flaer_dd = -2.0f;
    BOSS06(objw)->n_flaer = 32;
    BOSS06(objw)->n_dd_flaer = 1;
    BOSS06(objw)->flaer_len = 50.0f;
    BOSS06(objw)->flaer_len_dd = -1.0f;
    BOSS06(objw)->flaer_offset = -50.0f;
    BOSS06(objw)->fl_counter = 0;
    SETVEC(BOSS06(objw)->tar, 128, 0, 0, 128);
}

static void htBoss06SuperJumpSet(OBJWORK *objw) {
    htBoss06Sub(objw);
    htHitCheckKlonoaBoss(objw);
    htCamJump(objw);
    objw->freg0 += 0.01f;
    objw->posi[0] = BOSS06(objw)->jump_pos[0] * objw->freg0;
    objw->posi[2] = BOSS06(objw)->jump_pos[2] * objw->freg0;
    if (objw->freg0 > 1.0f)
        objw->freg0 = 1.0f;
    if (objw->bun1 == 46)
        objw->bun0 = 53;
}

static void htBoss06SuperJumpInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->draw = htDrawBoss06;
    objw->dreff = htDrawEff06;
    objw->bun0++;
    objw->bun1 = 46;
    objw->spd[1] = 0.0f;
    BOSS06(objw)->y_off = -240.0f;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
    objw->posi[2] = pos[2];
    objw->rot[0] = 0.0f;
    objw->rot[2] = 0.0f;
    htDeleteMist();
    BOSS06(objw)->fl_jigen[0] = 0;
    BOSS06(objw)->fl_jigen[1] = 0;
    BOSS06(objw)->fl_jigen[2] = 1;
    BOSS06(objw)->fl_jigen[3] = 0;
    BOSS06(objw)->para_spd_v0 = BOSS06(objw)->super_spd_v0;
    BOSS06(objw)->para_jump_up_g = BOSS06(objw)->super_jump_up_g;
    BOSS06(objw)->para_jump_do_g = BOSS06(objw)->super_jump_do_g;
    BOSS06(objw)->para_rt_spd_1st = BOSS06(objw)->super_rt_spd_1st;
    BOSS06(objw)->para_rt_brake_def = BOSS06(objw)->super_rt_brake_def;
    BOSS06(objw)->para_rt_acc_def = BOSS06(objw)->super_rt_acc_def;
    BOSS06(objw)->para_brake_wait = BOSS06(objw)->super_brake_wait;
}

static void htBoss06SuperJump(OBJWORK *objw) {
    htBoss06Sub(objw);
    htHitCheckKlonoaBoss(objw);
    htCamJump(objw);
}

static void htBoss06ExplosionInit(OBJWORK *objw) {
    htSoundDelayKeyON(0xC80C804A0E105L, objw->posi, 0, &BOSS06(objw)->voice);
    BOSS06(objw)->fl_jigen[0] = 0;
    BOSS06(objw)->fl_jigen[1] = 0;
    BOSS06(objw)->fl_jigen[2] = 0;
    BOSS06(objw)->fl_jigen[3] = 0;
    htDeleteZakoCmn();
    htDeleteHtItem();
    BOSS06(objw)->cam_set = 57;
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 500.0f, objw->reg0);
    objw->bun1 = 0;
    objw->bun0++;
    if (GameGbl.kloLife[0])
        ht_g_boss->f_clear = 1;
}

static void htBoss06ExplosionBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss06Explosion(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 interval = 60;

    if (objw->reg0++ % interval == 0) {
        abSetExplosion(-1, objw->posi);
        htSoundSEKeyOn(0x12C12C02A00500L, klo->posi, 0, NULL);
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

static void htBoss06ExplosionEndInit(OBJWORK *objw) {
    if (objw->reg0 == 120)
        hSndFadeOutAll(120);
    if (!ht_g_boss->f_momet && objw->reg0 == 60)
        nkSetFilterObj(3, 65, 0);
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss06ExplosionEnd(OBJWORK *objw) {
    if (ht_g_boss->f_momet == 1) {
        kzGenjuRetrySelectOn();
    } else {
        htKuzureYukaChange(objw, 1);
        OkSetSwitchFlag(4, 0);
    }
    objw->draw = NULL;
    objw->dreff = NULL;
    objw->bun0++;
}

static void htBoss06ExplosionEnd2(OBJWORK *objw) {
}

static void htBoss06Null(OBJWORK *objw) {
}

static void htJumpDownCam(OBJWORK *objw) {
    s32 base, cam, count;

    if (objw->bun0 == 27 || objw->bun0 == 25)
        return;
    base = objw->bun0 >= 53 ? 46 : 33;
    count = BOSS06(objw)->klo_ele_down_cnt;
    if (count < 10)
        cam = 0;
    else if (count < 20)
        cam = 1;
    else if (count < 30)
        cam = 2;
    else if (count < 40)
        cam = 3;
    else if (count < 50)
        cam = 4;
    else if (count < 60)
        cam = 5;
    else
        cam = 6;
    BOSS06(objw)->cam_set = base + cam;
}

static void htJumpUpCam(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 base, cam;
    f32 speed;

    if (objw->bun0 == 27 || objw->bun0 == 25)
        return;
    base = objw->bun0 >= 53 ? 40 : 27;
    speed = klo->spd[1];
    if (speed < -13.0f)
        cam = 0;
    else if (speed < -10.0f)
        cam = 1;
    else if (speed < -8.0f)
        cam = 2;
    else if (speed < -5.0f)
        cam = 3;
    else if (speed < -2.5f)
        cam = 4;
    else
        cam = 5;
    BOSS06(objw)->cam_set = base + cam;
}

static void htKlonoaEleCam(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;

    if (!(((HERO_WORK *)klo->work)->gimm_flag & 8)) {
        if (BOSS06(objw)->klo_ele == 1) {
            BOSS06(objw)->klo_ele = 0;
            BOSS06(objw)->klo_ele_down = 1;
            BOSS06(objw)->klo_ele_down_cnt = 0;
            BOSS06(objw)->f_heart_count++;
            if (BOSS06(objw)->f_heart_count >= 7 && (htGetRand() & 3)) {
                BOSS06(objw)->f_heart_count = 0;
                htSetItem();
            }
        }
        if (BOSS06(objw)->klo_ele_down == 1) {
            htJumpDownCam(objw);
            BOSS06(objw)->klo_ele_down_cnt++;
            if (!BOSS06(objw)->klo_rand && ((HERO_WORK *)klo->work)->yuka_hit) {
                BOSS06(objw)->f_klo_hit = 1;
                BOSS06(objw)->klo_ele_down = 0;
                htCamJump(objw);
            }
        }
    } else {
        BOSS06(objw)->klo_ele = 1;
        htJumpUpCam(objw);
    }
    BOSS06(objw)->klo_rand = ((HERO_WORK *)klo->work)->yuka_hit;
    if (BOSS06(objw)->klo_rand)
        BOSS06(objw)->f_klo_hit = 1;
}

void htBoss06(OBJWORK *objw) {
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 3, BOSS06(objw)->hit_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 0, BOSS06(objw)->w_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 18, BOSS06(objw)->head_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 20, BOSS06(objw)->ag_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 13, BOSS06(objw)->leg_ri_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 9, BOSS06(objw)->leg_le_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, 19, BOSS06(objw)->eye_pos);
    GetObjMatrixTrans(BOSS06(objw)->sfx_boss, BOSS06(objw)->d_num, BOSS06(objw)->c_pos);
    ObjBoss06Tbl[objw->bun0](objw);
    htJigenControlCmn(BOSS06(objw)->fl_jigen, 4);
    htKlonoaEleCam(objw);
    htCamControl6(objw);
    if (objw->bun0 >= 55)
        return;
    htHitCheckBalloonCmn2(BOSS06(objw)->hit_pos, 100.0f);
    htSetDamageParaNow(ht_g_boss, BOSS06(objw)->hit_damage);
    BOSS06(objw)->weak_clut_st = htRotateRot(BOSS06(objw)->weak_clut_st, 0.0785398f);
    BOSS06(objw)->weak_clut = (sinf(BOSS06(objw)->weak_clut_st) + 1.0f) * 0.5f;
    BOSS06(objw)->tex_anm++;
    switch (BOSS06(objw)->f_eye) {
        case 1:
            htBoss06CalcColPos(objw, objw->posi);
            break;
        case 2:
            htBoss06CalcColPos(objw, BOSS06(objw)->eye_pos);
            break;
    }
}

static void htBoss06SubJump00(OBJWORK *objw) {
    BOSS06(objw)->fall_g = BOSS06(objw)->para_jump_up_g;
    objw->spd[1] = BOSS06(objw)->para_spd_v0;
    BOSS06(objw)->rt_spd = htSearchKlonoa(objw, BOSS06(objw)->para_rt_spd_1st, BOSS06(objw)->rt_max);
    htSetBrakeVal(objw, BOSS06(objw)->rt_spd, BOSS06(objw)->para_rt_brake_def, BOSS06(objw)->para_rt_acc_def);
    if (BOSS06(objw)->mode_pre == 1 || BOSS06(objw)->mode_pre == 5) {
        BOSS06(objw)->mot_num = 4;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1 += 2;
    } else {
        BOSS06(objw)->mot_num = 3;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        htSoundSEKeyOn(0xC80C804A0E200L, objw->posi, 0, NULL);
        objw->bun1++;
    }
}

static void htBoss06SubJump04(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    htCalcYPos(objw);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        objw->bun1++;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.00785398f);
}

static void htBoss06SubJump05(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 before, after;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    before = objw->spd[1] < 0.0f ? -1 : 1;
    htCalcYPos(objw);
    after = objw->spd[1] < 0.0f ? -1 : 1;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (before * after < 0) {
        objw->bun1++;
        BOSS06(objw)->fall_g = BOSS06(objw)->para_jump_do_g;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        BOSS06(objw)->jump_top_wait = BOSS06(objw)->jump_top_wait_def;
        if (BOSS06(objw)->f_fall_type)
            objw->bun1++;
    }
    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.00785398f);
}

static void htBoss06SubJump05Wait(OBJWORK *objw) {
    if (--BOSS06(objw)->jump_top_wait == -1)
        objw->bun1++;
}

static void htBoss06SubJump06(OBJWORK *objw) {
    sceVu0FVECTOR pos, smoke;
    f32 legs;

    if (BOSS06(objw)->f_fall_type)
        MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    htCalcYPos(objw);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    legs = htBossSetLegs(objw);
    if (objw->posi[1] > legs) {
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
        BOSS06(objw)->rt_spd = BOSS06(objw)->rt_brake;
        objw->bun1++;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        if (objw->bun0 == 1)
            htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
        else
            htSoundSEKeyOn(0xC80C804A0E203L, objw->posi, 0, NULL);
        sceVu0CopyVector(smoke, BOSS06(objw)->leg_ri_pos);
        smoke[1] += 40.0f;
        htCallAbEffectSmokeCirc(objw, smoke, 12, -0.5f, 2.5f, 60, 2.0f);
        sceVu0CopyVector(smoke, BOSS06(objw)->leg_le_pos);
        smoke[1] += 40.0f;
        htCallAbEffectSmokeCirc(objw, smoke, 12, -0.5f, 2.5f, 60, 2.0f);
    }
    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.00785398f);
    if (BOSS06(objw)->mot_num != 42) {
        if (BOSS06(objw)->fl_head == 1)
            SetActIp(BOSS06(objw)->sfx_boss, 42);
    } else if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
}

static void htBoss06SubJump07(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 before, after;

    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.01570796f);
    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    before = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    BOSS06(objw)->rt_spd += BOSS06(objw)->rt_acc;
    after = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    if (before * after <= 0) {
        objw->bun1++;
        objw->reg0 = BOSS06(objw)->para_brake_wait;
    }
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
}

static void htBoss06SubJump08(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump09(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump10(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        objw->spd[1] = 20.0f;
        objw->bun1++;
    }
}

static void htBoss06SubJump11(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 spd;

    spd = htSearchKlonoa(objw, 1, BOSS06(objw)->rt_max);
    objw->rot[1] = htSetMukiRot(objw, spd, 0.1570796f);
    htCalcYPos(objw);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (objw->posi[1] > pos[1] + BOSS06(objw)->y_off) {
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
        objw->spd[1] = 0.0f;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubJump12(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss))
        objw->bun0 = 4;
}

static void htBoss06SubJump13(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num = 3;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0 = 4;
    }
}

static void htBoss06SubDash00(OBJWORK *objw) {
    BOSS06(objw)->rt_spd = htSearchKlonoa(objw, BOSS06(objw)->rt_dash_spd, BOSS06(objw)->rt_max);
    htSetBrakeVal(objw, BOSS06(objw)->rt_spd, 0, BOSS06(objw)->rt_dash_brake_acc);
    htSetBoss06MistBallDash(objw, BOSS06(objw)->rt_spd, BOSS06(objw)->rt_dash_mist_offset);
    objw->reg0 = 0;
    objw->bun1 += 3;
}

static void htBoss06SubDash01(OBJWORK *objw) {
    BOSS06(objw)->mot_num = 33;
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    htSoundDelayKeyON(0xC80C804A0E100L, objw->posi, 0, &BOSS06(objw)->voice);
    objw->bun1++;
}

static void htBoss06SubDash02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubDash03(OBJWORK *objw) {
    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.06283184f);
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1 += 2;
    }
}

static void htBoss06SubDash04(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubDash05(OBJWORK *objw) {
    sceVu0FVECTOR pos, smoke;
    s32 spd;
    f32 frame;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    spd = BOSS06(objw)->rt_spd;
    objw->reg0 += spd < 0 ? -spd : spd;
    if (objw->reg0 > BOSS06(objw)->rt_around) {
        if (BOSS06(objw)->mot_num == 43)
            BOSS06(objw)->mot_num = BOSS06(objw)->mot_pre;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
    objw->rot[1] = htSetMukiRot3(objw, BOSS06(objw)->rt_spd, 0.06283184f);
    if (BOSS06(objw)->mot_num == 16) {
        frame = GetActCnt(BOSS06(objw)->sfx_boss);
        if (frame == 27.0f || frame == 95.0f) {
            htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
            if (frame == 27.0f) {
                sceVu0CopyVector(smoke, BOSS06(objw)->leg_le_pos);
                smoke[1] += 40.0f;
                htCallAbEffectSmokeCirc(objw, smoke, 12, -0.5f, 2.5f, 60, 2.0f);
            }
            if (frame == 95.0f) {
                sceVu0CopyVector(smoke, BOSS06(objw)->leg_ri_pos);
                smoke[1] += 40.0f;
                htCallAbEffectSmokeCirc(objw, smoke, 12, -0.5f, 2.5f, 60, 2.0f);
            }
        }
    }
    if (BOSS06(objw)->mot_num != 43) {
        if (BOSS06(objw)->fl_head == 1) {
            BOSS06(objw)->mot_pre = BOSS06(objw)->mot_num;
            BOSS06(objw)->mot_num = 43;
            SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        }
    } else if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num = BOSS06(objw)->mot_pre;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
}

static void htBoss06SubDash06(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        objw->reg0 = 0;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
    objw->rot[1] = htSetMukiRot3(objw, BOSS06(objw)->rt_spd, 0.06283184f);
}

static void htBoss06SubDash07(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 before, after;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->reg0++;
    if ((objw->reg0 & 7) == 0) {
        htCallAbEffectSmokeCirc(objw, BOSS06(objw)->leg_ri_pos, 5, -0.5f, 2.5f, 60, 3.0f);
        htCallAbEffectSmokeCirc(objw, BOSS06(objw)->leg_le_pos, 5, -0.5f, 2.5f, 60, 3.0f);
    }
    before = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    BOSS06(objw)->rt_spd += BOSS06(objw)->rt_acc;
    after = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    if (before * after <= 0) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
        htDeleteMist();
    }
    objw->rot[1] = htSetMukiRot3(objw, BOSS06(objw)->rt_spd, 0.01570796f);
}

static void htBoss06SubDash08(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss))
        objw->bun0 = 4;
}

static void htBoss06SubDash09(OBJWORK *objw) {
}

static void htBoss06SubSpirit00(OBJWORK *objw) {
    BOSS06(objw)->fall_g = BOSS06(objw)->sp_jump_up_g;
    objw->spd[1] = BOSS06(objw)->sp_jump_spd;
    objw->reg0 = BOSS06(objw)->sp_st_wait;
    objw->bun1++;
    BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 10, BOSS06(objw)->cam_pre_klo_spd);
}

static void htBoss06SubSpirit01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        htSoundSEKeyOn(0xC80C804A0E200L, objw->posi, 0, NULL);
        objw->bun1++;
    }
}

static void htBoss06SubSpirit02(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 before, after;

    before = objw->spd[1] < 0.0f ? -1 : 1;
    htCalcYPos(objw);
    after = objw->spd[1] < 0.0f ? -1 : 1;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (before * after < 0) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubSpirit03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        objw->reg0 = BOSS06(objw)->sp_atk_wait;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
        BOSS06(objw)->taka_sph_uid = taka_EffCreate(2);
        BOSS06(objw)->taka_sph_para = taka_EffGetWork(BOSS06(objw)->taka_sph_uid);
        sceVu0CopyVector(BOSS06(objw)->taka_sph_para->posi, objw->posi);
        htSoundSEKeyOn(0xC80C805A0E209L, objw->posi, 0, &BOSS06(objw)->se_tame);
    }
}

static void htBoss06SubSpirit04(OBJWORK *objw) {
    if ((objw->reg0 & 0x7F) == 0)
        htSoundDelayKeyON(0xC80C804A0E107L, objw->posi, 0, &BOSS06(objw)->voice);
    if (objw->reg0-- == 0) {
        objw->bun1++;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        BOSS06(objw)->taka_sph_para->comm = 1;
        htSoundDelayKeyON(0xC80C804A0E101L, objw->posi, 0, &BOSS06(objw)->voice);
        htSoundSEKeyOFF(&BOSS06(objw)->se_tame);
    }
}

static void htBoss06SubSpirit05(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 count;

    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        MichiPosi(&objw->rtw, pos);
        BOSS06(objw)->fall_g = BOSS06(objw)->sp_jump_do_g;
        count = htCalcInterPoint2RouteByY(objw->spd[1], BOSS06(objw)->fall_g, objw->posi[1], pos[1] + BOSS06(objw)->y_off);
        objw->spd[0] = (0.0f - objw->posi[0]) / count;
        objw->spd[2] = (0.0f - objw->posi[2]) / count;
        objw->bun1++;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        htSoundSEKeyOn(0xC80C804A0E205L, objw->posi, 0, NULL);
    }
}

static void htBoss06SubSpirit06(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    htCalcYPos(objw);
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1] + BOSS06(objw)->y_off) {
        objw->posi[0] = 0.0f;
        objw->posi[2] = 0.0f;
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
        objw->reg0 = BOSS06(objw)->sp_ed_wait;
        objw->bun1++;
        htSoundDelayKeyON(0xC80C804A0E102L, objw->posi, 0, &BOSS06(objw)->voice);
        BOSS06(objw)->cam_set = htCheckKloRtMuki(objw, 13, BOSS06(objw)->cam_pre_klo_spd);
        htSoundSEKeyOn(0xC80C804A0E204L, objw->posi, 0, NULL);
    }
}

static void htBoss06SubSpirit07(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    if (objw->reg0-- == 0) {
        objw->bun1++;
        objw->reg0 = BOSS06(objw)->sp_ed_mot_wait;
        pos[0] = 0.0f;
        pos[1] = BOSS06(objw)->circ_height;
        pos[2] = 0.0f;
        htB2_CircleAttackSet(pos, BOSS06(objw)->circ_len, BOSS06(objw)->circ_width, BOSS06(objw)->circ_spd,
                             BOSS06(objw)->circ_timer, BOSS06(objw)->tex_ring, BOSS06(objw)->circ_div);
        htSoundSEKeyOn(0xC80C804A0E208L, objw->posi, 0, NULL);
    }
}

static void htBoss06SubSpirit08(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubSpirit09(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->f_super_mist = 0;
        objw->bun0 = 7;
        BOSS06(objw)->fl_jigen[0] = 0;
        BOSS06(objw)->fl_jigen[1] = 0;
        BOSS06(objw)->fl_jigen[2] = 1;
        BOSS06(objw)->fl_jigen[3] = 0;
        htDeleteZakoCmn();
    }
}

static void htBoss06SubHomingDash00(OBJWORK *objw) {
    s32 sign;

    BOSS06(objw)->rt_spd = htSearchKlonoa(objw, BOSS06(objw)->rt_homing_spd, BOSS06(objw)->rt_max);
    htSetBrakeVal(objw, BOSS06(objw)->rt_spd, 0, BOSS06(objw)->rt_homing_acc);
    if (BOSS06(objw)->rt_spd < 0)
        BOSS06(objw)->mot_num = 26;
    else
        BOSS06(objw)->mot_num = 24;
    SetAct(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    sign = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    objw->rot[1] = htSetMukiRot2(objw, BOSS06(objw)->rt_spd, 0.1570796f, BOSS06(objw)->rt_homing_muki_off * sign);
    objw->bun1++;
}

static void htBoss06SubHomingDash01(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 sign, dir;
    f32 frame;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    sign = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    dir = htSearchKlonoa(objw, 1, BOSS06(objw)->rt_max);
    if (BOSS06(objw)->rt_spd * dir < 0)
        objw->bun1++;
    objw->rot[1] = htSetMukiRot2(objw, BOSS06(objw)->rt_spd, 0.1570796f, BOSS06(objw)->rt_homing_muki_off * sign);
    frame = GetActCnt(BOSS06(objw)->sfx_boss);
    if (frame == BOSS06(objw)->se_hdash_asi0 || frame == BOSS06(objw)->se_hdash_asi1)
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
}

static void htBoss06SubHomingDash02(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 sign;
    f32 frame;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    sign = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    BOSS06(objw)->rt_spd += BOSS06(objw)->rt_acc;
    if (sign * BOSS06(objw)->rt_spd < BOSS06(objw)->rt_homing_hanten_spd) {
        objw->bun1++;
        if (BOSS06(objw)->mot_num == 24)
            BOSS06(objw)->mot_num = 44;
        else
            BOSS06(objw)->mot_num = 45;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    }
    objw->rot[1] = htSetMukiRot2(objw, BOSS06(objw)->rt_spd, 0.1570796f, BOSS06(objw)->rt_homing_muki_off * sign);
    frame = GetActCnt(BOSS06(objw)->sfx_boss);
    if (frame == BOSS06(objw)->se_hdash_asi0 || frame == BOSS06(objw)->se_hdash_asi1)
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
}

static void htBoss06SubHomingDash03(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 sign, before, after;
    f32 frame;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    sign = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    before = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    BOSS06(objw)->rt_spd += BOSS06(objw)->rt_acc;
    after = BOSS06(objw)->rt_spd < 0 ? -1 : 1;
    if (before * after <= 0)
        BOSS06(objw)->rt_acc = 0;
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        objw->bun1++;
        objw->reg0 = BOSS06(objw)->wait_homing_dash;
    }
    frame = GetActCnt(BOSS06(objw)->sfx_boss);
    if (frame == BOSS06(objw)->se_hrev_asi0 || frame == BOSS06(objw)->se_hrev_asi1 || frame == BOSS06(objw)->se_hrev_asi2)
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
    objw->rot[1] = htSetMukiRot2(objw, BOSS06(objw)->rt_spd, 0.1570796f, BOSS06(objw)->rt_homing_muki_off * sign);
}

static void htBoss06SubHomingDash04(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun1 = 36;
}

static void htBoss06SubHomingEscape00(OBJWORK *objw) {
    if (BOSS06(objw)->rt_spd < 0) {
        BOSS06(objw)->rt_spd = -BOSS06(objw)->rt_escape_spd;
        BOSS06(objw)->mot_num = 27;
    } else {
        BOSS06(objw)->rt_spd = BOSS06(objw)->rt_escape_spd;
        BOSS06(objw)->mot_num = 25;
    }
    SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
    objw->reg0 = 0;
    objw->bun1++;
}

static void htBoss06SubHomingEscape01(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 spd;
    f32 frame;

    MichiMove(&objw->rtw, BOSS06(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    spd = BOSS06(objw)->rt_spd < 0 ? -BOSS06(objw)->rt_spd : BOSS06(objw)->rt_spd;
    objw->reg0 += spd;
    if (objw->reg0 > BOSS06(objw)->boss_go_around * (BOSS06(objw)->rt_max / 4))
        objw->bun1++;
    objw->rot[1] = htSetMukiRot3(objw, BOSS06(objw)->rt_spd, 0.1570796f);
    frame = GetActCnt(BOSS06(objw)->sfx_boss);
    if (frame == BOSS06(objw)->se_escape_asi0 || frame == BOSS06(objw)->se_escape_asi1)
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
}

static void htBoss06SubHomingEscape02(OBJWORK *objw) {
    objw->bun0 = 34;
}

static void htBoss06SubHomingEscape03(OBJWORK *objw) {
}

static void htBoss06SubHomingEscape04(OBJWORK *objw) {
}

static void htBoss06SubSuperJump12(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss))
        objw->bun0 = 53;
}

static void htBoss06SubReturnJump00(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubReturnJump01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        htSoundSEKeyOn(0xC80C804A0E200L, objw->posi, 0, NULL);
        htSoundDelayKeyON(0xC80C804A0E101L, objw->posi, 0, &BOSS06(objw)->voice);
        BOSS06(objw)->rt_spd = htSearchKlonoa(objw, BOSS06(objw)->para_rt_spd_1st, BOSS06(objw)->rt_max);
        objw->bun1++;
    }
}

static void htBoss06SubReturnJump02(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    if (objw->spd[1] < 0.0f)
        objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.1570796f);
    MichiPosi(&objw->rtw, pos);
    if (htCalcYPos(objw) > pos[1] + BOSS06(objw)->y_off) {
        objw->posi[1] = pos[1] + BOSS06(objw)->y_off;
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        htSoundSEKeyOn(0xC80C804A0E201L, objw->posi, 0, NULL);
        objw->bun1++;
    }
}

static void htBoss06SubReturnJump03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss))
        objw->bun0 = 4;
}

static void htBoss06SubHomingReturn00(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubHomingReturn01(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->rot[1] = htSetMukiRot(objw, BOSS06(objw)->rt_spd, 0.1570796f);
    MichiPosi(&objw->rtw, pos);
    if (htCalcYPos(objw) < 450.0f) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubHomingReturn02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun1++;
    }
}

static void htBoss06SubHomingReturn03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS06(objw)->sfx_boss)) {
        BOSS06(objw)->mot_num++;
        SetActIp(BOSS06(objw)->sfx_boss, BOSS06(objw)->mot_num);
        objw->bun0 = 34;
    }
}

static void htBoss06SubHomingReturn04(OBJWORK *objw) {
}

static void htBoss06SubNull(OBJWORK *objw) {
}

static void htBoss06Sub(OBJWORK *objw) {
    ObjBoss06SubTbl[objw->bun1](objw);
}
