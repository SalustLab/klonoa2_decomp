#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "hoshino/h_game.h"
#include "nakano/route.h"
#include "nakano/sinit.h"
#include "take/motsys.h"
#include "take/object.h"
#include <math.h>

typedef struct {
    u8 pad00[0x30];
    s32 restart_mode;
    u8 pad34[4];
    s32 f_meter;
    s32 f_momet;
    s32 f_boss_st;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjBoss08Tbl[])(OBJWORK *);
extern void (*ObjBoss08SubTbl[])(OBJWORK *);
extern void (*ObjBoss08SubSubTbl[])(OBJWORK *);

extern void abSetBosshitA(sceVu0FVECTOR pos);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern OBJWORK *htB7BitPaSet(OBJWORK *boss, s32 opt);
extern void htBG27ObjBGStartSet(s32 opt, s32 opt2);
extern void htBG71Scroll(OBJWORK *objw);
extern void htCalcRotTargetYXZ(sceVu0FVECTOR me_rot, sceVu0FVECTOR top_vec, sceVu0FVECTOR front_vec);
extern void htDrawSphereNoTex(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len, s32 x_max, s32 y_max, s32 f_abe);
extern s32 htHitCheckBalloonCmnPipe(sceVu0FVECTOR me_pos, f32 range);
extern s32 htHitCheckKlonoaMePipe(sceVu0FVECTOR pos, f32 range, sceVu0FVECTOR rpos);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetNemo(sceVu0FVECTOR pos, s32 opt, f32 spd, OBJWORK *boss);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern f32 htVec2RotZ(sceVu0FVECTOR vec);
extern s32 kzCheckGenju(void);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);

typedef struct {
    f32 spd;
    f32 interval;
    u8 pad08[8];
    s32 max;
    s32 opt;
    s32 next_wait;
    s32 i_pad00;
} htHurdleData;

typedef struct {
    SFXOBJ *sfx_shell;
    u8 pad04[12];
    SFXOBJ *sfx_sh[8];
    s64 rt_max;
    s64 l_pad00;
    s32 hit_damage;
    s32 hit_2nd;
    s32 hit_max;
    s32 n_parts;
    s32 rush_wait1;
    s32 rush_wait2;
    s32 f_hit_view;
    s32 wait_rush;
    f32 fall_g;
    f32 scale;
    f32 fly_dd;
    f32 jump_h;
    f32 jump_spd;
    f32 hit_range;
    u8 pad78[8];
    f32 zbal_hit_range;
    f32 hand_hit_range;
    f32 rush_tarz_offset;
    f32 hurdle_spd_mul;
    u8 pad90[0x10];
    s32 hurdle_spd_dmg[4];
    s32 f_loop;
    s32 n_mot;
    u8 padB8[8];
    f32 bg_counter1;
    f32 bg_counter2;
    f32 bg_counter3;
    f32 bg_counter4;
    f32 bg_set1;
    f32 bg_set2;
    f32 bg_set3;
    f32 bg_set4;
    s32 time_nemo_atk;
    s32 time_nemo_atk_count;
    s32 hurdle_set;
    s32 mode_subsub;
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR tar_pos;
    sceVu0FVECTOR king_pos;
    sceVu0FVECTOR king_rot;
    sceVu0FVECTOR hand_pos;
    sceVu0FVECTOR klo_pos;
    sceVu0FVECTOR jpos;
    sceVu0FVECTOR jvec;
    f32 rush_spd1;
    f32 rush_spd2;
    f32 rush_rot1;
    f32 rush_rot2;
    f32 rush_end1;
    f32 rush_end2;
    f32 len_pipe_rand;
    f32 len_z_end_del;
    f32 rush_end;
    f32 hit_spd;
    f32 hit_rot;
    f32 hit_spd_st;
    htHurdleData hd[12];
    s32 debug;
    s32 deb_sub;
    s32 deb_sub_sub;
    s32 deb_num;
    f32 deb_fz;
    u8 pad334[0x1C];
    htSndData se_rush;
    htDelaySetData voice;
} htBoss08Data;

#define BOSS08(objw) ((htBoss08Data *)(objw)->work)

static void htBoss08Sub(OBJWORK *objw);
static void htBoss08SubSub(OBJWORK *objw);

static void htRotSetBoss08(OBJWORK *objw, sceVu0FVECTOR tar) {
    sceVu0FVECTOR top_vec;
    sceVu0FVECTOR front_vec;
    sceVu0FVECTOR me_rot;
    f32 div;

    top_vec[0] = 0.0f - objw->posi[0];
    top_vec[1] = 0.0f - objw->posi[1];
    top_vec[2] = 0.0f;
    front_vec[0] = tar[0] - objw->posi[0];
    front_vec[1] = tar[1] - objw->posi[1];
    front_vec[2] = tar[2] - objw->posi[2];
    htCalcRotTargetYXZ(me_rot, top_vec, front_vec);
    div = 0.03141592f;
    objw->rot[0] = htReviseRot(objw->rot[0], me_rot[0], div);
    objw->rot[1] = htReviseRot(objw->rot[1], me_rot[1], div);
    objw->rot[2] = htReviseRot(objw->rot[2], me_rot[2], div);
}

void htSetBoss08(void) {
    OBJWORK *objw;
    s32 i;

    objw = htGetObjworkMem(0x1000);
    if (objw == NULL)
        return;

    objw->stat0 = 7;
    objw->stat1 = 19;
    objw->bun0 = 1;
    objw->bun1 = 0;
    BOSS08(objw)->mode_subsub = 0;
    objw->prty = 1;
    ht_g_boss->f_momet = kzCheckGenju();

    BOSS08(objw)->sfx_shell = GetSfxObjectData(922);
    SetObjClipFlag(BOSS08(objw)->sfx_shell, 0);
    SetActIp(BOSS08(objw)->sfx_shell, 1);
    i = 0;
    BOSS08(objw)->sfx_sh[i] = GetSfxObjectData(859);
    SetObjClipFlag(BOSS08(objw)->sfx_sh[i], 0);
    SetActIp(BOSS08(objw)->sfx_sh[i], 1);
    i++;
    BOSS08(objw)->sfx_sh[i] = GetSfxObjectData(858);
    SetObjClipFlag(BOSS08(objw)->sfx_sh[i], 0);
    SetActIp(BOSS08(objw)->sfx_sh[i], 1);
    i++;
    BOSS08(objw)->sfx_sh[i] = GetSfxObjectData(857);
    SetObjClipFlag(BOSS08(objw)->sfx_sh[i], 0);
    SetActIp(BOSS08(objw)->sfx_sh[i], 1);
    i++;
    BOSS08(objw)->sfx_sh[i] = GetSfxObjectData(856);
    SetObjClipFlag(BOSS08(objw)->sfx_sh[i], 0);
    SetActIp(BOSS08(objw)->sfx_sh[i], 1);
    i++;
    BOSS08(objw)->sfx_sh[i] = GetSfxObjectData(855);
    SetObjClipFlag(BOSS08(objw)->sfx_sh[i], 0);
    SetActIp(BOSS08(objw)->sfx_sh[i], 1);

    objw->rtw.rtp = GetMichiAdrs(0);
    BOSS08(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);

    BOSS08(objw)->hit_range = 2.0f;
    BOSS08(objw)->zbal_hit_range = 130.0f;
    BOSS08(objw)->hand_hit_range = 60.0f;
    BOSS08(objw)->len_pipe_rand = 230.0f;
    BOSS08(objw)->fall_g = 0.5f;
    BOSS08(objw)->fly_dd = 0.0f;
    BOSS08(objw)->jump_h = BOSS08(objw)->len_pipe_rand;
    BOSS08(objw)->deb_fz = 1000.0f;
    BOSS08(objw)->hit_rot = 0.06283184f;
    BOSS08(objw)->hit_spd_st = 5.0f;
    BOSS08(objw)->hit_spd = 20.0f;
    BOSS08(objw)->rush_spd1 = -4.0f;
    BOSS08(objw)->rush_rot1 = 0.032f;
    BOSS08(objw)->rush_wait1 = 240;
    BOSS08(objw)->rush_end1 = 500.0f;
    BOSS08(objw)->rush_spd2 = -19.0f;
    BOSS08(objw)->rush_rot2 = 0.08f;
    BOSS08(objw)->rush_wait2 = 60;
    BOSS08(objw)->rush_end2 = 100.0f;
    BOSS08(objw)->rush_end = 100.0f;
    BOSS08(objw)->rush_tarz_offset = -300.0f;
    BOSS08(objw)->n_parts = 5;
    BOSS08(objw)->bg_counter1 = 0.0f;
    BOSS08(objw)->bg_counter2 = 0.0f;
    BOSS08(objw)->bg_counter3 = 0.0f;
    BOSS08(objw)->bg_set1 = 40.0f;
    BOSS08(objw)->bg_set2 = 500.0f;
    BOSS08(objw)->bg_set3 = 3850.0f;
    BOSS08(objw)->time_nemo_atk = 200;
    BOSS08(objw)->hurdle_spd_mul = 1.0f;
    BOSS08(objw)->hurdle_spd_dmg[0] = 0;
    BOSS08(objw)->hurdle_spd_dmg[1] = 2;
    BOSS08(objw)->hurdle_spd_dmg[2] = 4;
    BOSS08(objw)->hurdle_spd_dmg[3] = 6;

    i = 0;
    BOSS08(objw)->hd[i].spd = 1.0f;
    BOSS08(objw)->hd[i].interval = 250.0f;
    BOSS08(objw)->hd[i].max = 10;
    BOSS08(objw)->hd[i].opt = 5;
    BOSS08(objw)->hd[i].next_wait = 350;
    i++;
    BOSS08(objw)->hd[i].spd = 1.2f;
    BOSS08(objw)->hd[i].interval = 150.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 350;
    i++;
    BOSS08(objw)->hd[i].spd = 1.2f;
    BOSS08(objw)->hd[i].interval = 150.0f;
    BOSS08(objw)->hd[i].max = 21;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 450;
    i++;
    BOSS08(objw)->hd[i].spd = 1.2f;
    BOSS08(objw)->hd[i].interval = 150.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 14;
    BOSS08(objw)->hd[i].next_wait = 350;
    i++;
    BOSS08(objw)->hd[i].spd = 1.5f;
    BOSS08(objw)->hd[i].interval = 200.0f;
    BOSS08(objw)->hd[i].max = 10;
    BOSS08(objw)->hd[i].opt = 4;
    BOSS08(objw)->hd[i].next_wait = 300;
    i++;
    BOSS08(objw)->hd[i].spd = 1.5f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 300;
    i++;
    BOSS08(objw)->hd[i].spd = 1.5f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 21;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 380;
    i++;
    BOSS08(objw)->hd[i].spd = 1.5f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 14;
    BOSS08(objw)->hd[i].next_wait = 300;
    i++;
    BOSS08(objw)->hd[i].spd = 2.0f;
    BOSS08(objw)->hd[i].interval = 200.0f;
    BOSS08(objw)->hd[i].max = 10;
    BOSS08(objw)->hd[i].opt = 3;
    BOSS08(objw)->hd[i].next_wait = 300;
    i++;
    BOSS08(objw)->hd[i].spd = 2.0f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 300;
    i++;
    BOSS08(objw)->hd[i].spd = 2.0f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 21;
    BOSS08(objw)->hd[i].opt = 7;
    BOSS08(objw)->hd[i].next_wait = 380;
    i++;
    BOSS08(objw)->hd[i].spd = 2.0f;
    BOSS08(objw)->hd[i].interval = 120.0f;
    BOSS08(objw)->hd[i].max = 14;
    BOSS08(objw)->hd[i].opt = 14;
    BOSS08(objw)->hd[i].next_wait = 300;

    BOSS08(objw)->voice.count = 3;
    BOSS08(objw)->voice.inter = 7;
    BOSS08(objw)->voice.d_pitch = -400;
    BOSS08(objw)->voice.d_vol = -0.0125f;
    BOSS08(objw)->hit_damage = 0;
    BOSS08(objw)->hit_2nd = 6;
    BOSS08(objw)->hit_max = 6;

    MichiPosi(&objw->rtw, objw->posi);
    htDeleteZakoCmn();
    htBG27ObjBGStartSet(2, 1);
}

static void htDrawBoss08(OBJWORK *objw) {
    s32 i;

    htDrawModel2(objw, BOSS08(objw)->sfx_shell, objw->posi, objw->rot, 1.0f, 1);
    if (BOSS08(objw)->n_parts != 0) {
        for (i = 0; i < BOSS08(objw)->n_parts; i++)
            htDrawModel2(objw, BOSS08(objw)->sfx_sh[i], objw->posi, objw->rot, 1.0f, 1);
    }
}

static void htDrawEffBoss08(OBJWORK *objw) {
    if (BOSS08(objw)->f_hit_view) {
        htDrawSphereNoTex(objw->posi, objw->rot, BOSS08(objw)->hit_range, 8, 8, 1);
        htDrawSphereNoTex(objw->posi, objw->rot, BOSS08(objw)->zbal_hit_range, 8, 8, 1);
        htDrawSphereNoTex(BOSS08(objw)->hand_pos, objw->rot, BOSS08(objw)->hand_hit_range, 8, 8, 1);
        htDrawSphereNoTex(BOSS08(objw)->klo_pos, objw->rot, BOSS08(objw)->hit_range, 8, 8, 1);
    }
}

static void htBoss08PuppetWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss08PuppetWait(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htBoss08Init(OBJWORK *objw) {
    objw->draw = htDrawBoss08;
    objw->dreff = htDrawEffBoss08;
    GameGbl.cam.mode = 1;
    htSetDamagePara(ht_g_boss, BOSS08(objw)->hit_damage, BOSS08(objw)->hit_max, BOSS08(objw)->hit_2nd);
    BOSS08(objw)->time_nemo_atk_count = 0;
    objw->reg0 = 60;
    SetActIp(BOSS08(objw)->sfx_shell, 3);
    objw->freg0 = 0.0f;
    objw->bun0++;
}

static void htBoss08MainInit(OBJWORK *objw) {
    objw->freg3 = 0.01570796f;
    objw->freg1 = htGetRand() % 2 ? -objw->freg3 : objw->freg3;
    objw->freg2 = 0.0f;
    BOSS08(objw)->jump_h = BOSS08(objw)->len_pipe_rand;
    objw->bun0++;
}

static void htBoss08Main(OBJWORK *objw) {
    // Retail keeps one vector-sized slot. The demo names tvec, fvec and svec.
    sceVu0FVECTOR tvec;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 fly = 20.0f * sinf(BOSS08(objw)->fly_dd);
    f32 h = BOSS08(objw)->jump_h;
    f32 c = cosf(objw->freg0);
    f32 s = sinf(objw->freg0);

    objw->posi[0] = h * c + c * fly;
    objw->posi[1] = h * s + s * fly;
    objw->posi[2] = klonoa->posi[2] + BOSS08(objw)->deb_fz;
    BOSS08(objw)->fly_dd = htRotateRot(BOSS08(objw)->fly_dd, 0.03141592f);
    objw->freg0 = htRotateRot(objw->freg0, objw->freg1);
    if (objw->freg2 != 0.0f) {
        if (objw->freg1 < -objw->freg3) {
            objw->freg2 = 0.0f;
            objw->freg1 = -objw->freg3;
        } else if (objw->freg1 > objw->freg3) {
            objw->freg2 = 0.0f;
            objw->freg1 = objw->freg3;
        }
        objw->freg1 += objw->freg2;
    } else if (htGetRand() % 100 == 0) {
        if (objw->freg1 < 0.0f)
            objw->freg2 = objw->freg3 / 32.0f;
        else
            objw->freg2 = -(objw->freg3 / 32.0f);
    }
    htRotSetBoss08(objw, klonoa->posi);
    if (((HERO_WORK *)klonoa->work)->mochifuku != NULL) {
        if (htGetRand() % 2)
            objw->bun0 = 6;
        else
            objw->bun0 = 8;
    }
}

static void htBoss08RushInit(OBJWORK *objw) {
    f32 dir;

    sceVu0CopyVector(BOSS08(objw)->tpos, objw->posi);
    objw->freg0 = 0.0f;
    dir = htGetRand() % 2 ? -1.0f : 1.0f;
    objw->freg1 = dir * BOSS08(objw)->rush_rot1;
    objw->spd[2] = BOSS08(objw)->rush_spd1;
    htSoundDelayKeyON(0xC80C804A0E506L, objw->posi, 0, &BOSS08(objw)->voice);
    objw->bun1 = 1;
    objw->bun0++;
}

static void htBoss08Rush(OBJWORK *objw) {
    // Rush and Rush2 place tar at sp+0x50. Rush and SubHit rotate with mat at
    // sp+0x10. The leading vector and the unused matrix in Rush2 are inferred.
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR tar;
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss08Sub(objw);
    objw->freg0 = htRotateRot(objw->freg0, objw->freg1);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->freg1);
    htRotTrans(objw->posi, mat, objw->posi);
    tar[0] = klonoa->posi[0];
    tar[1] = klonoa->posi[1];
    tar[2] = klonoa->posi[2] + BOSS08(objw)->rush_tarz_offset;
    htRotSetBoss08(objw, tar);
}

static void htBoss08Rush2Init(OBJWORK *objw) {
    sceVu0CopyVector(BOSS08(objw)->tpos, objw->posi);
    objw->freg0 = 0.0f;
    objw->freg1 = BOSS08(objw)->rush_rot2;
    objw->spd[2] = BOSS08(objw)->rush_spd2;
    htSoundDelayKeyON(0xC80C804A0E506L, objw->posi, 0, &BOSS08(objw)->voice);
    objw->bun1 = 9;
    objw->bun0++;
}

static void htBoss08Rush2(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;
    sceVu0FVECTOR tar;
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss08Sub(objw);
    tar[0] = klonoa->posi[0];
    tar[1] = klonoa->posi[1];
    tar[2] = klonoa->posi[2] + BOSS08(objw)->rush_tarz_offset;
    htRotSetBoss08(objw, tar);
}

static void htBoss08RushReturnInit(OBJWORK *objw) {
    sceVu0FVECTOR vec;

    sceVu0CopyVector(BOSS08(objw)->jpos, objw->posi);
    sceVu0CopyVector(vec, objw->posi);
    sceVu0Normalize(BOSS08(objw)->jvec, vec);
    objw->freg1 = BOSS08(objw)->hit_rot;
    objw->spd[2] = BOSS08(objw)->hit_spd_st * 3.0f;
    BOSS08(objw)->jump_spd = -20.0f;
    objw->bun0++;
}

static void htBoss08RushReturn(OBJWORK *objw) {
    // The vector is inferred from the same local area in RushReturnInit.
    sceVu0FVECTOR vec;
    f32 h = BOSS08(objw)->jump_h;
    f32 c = cosf(objw->freg0);
    f32 s = sinf(objw->freg0);

    objw->posi[0] = h * c;
    objw->posi[1] = h * s;
    objw->posi[2] += objw->spd[2];
    BOSS08(objw)->jump_h += BOSS08(objw)->jump_spd;
    BOSS08(objw)->jump_spd += BOSS08(objw)->fall_g;
    if (BOSS08(objw)->jump_h > BOSS08(objw)->len_pipe_rand) {
        BOSS08(objw)->jump_h = BOSS08(objw)->len_pipe_rand;
        objw->spd[2] = BOSS08(objw)->hit_spd;
        objw->bun0++;
    }
}

static void htBoss08RushReturnEnd(OBJWORK *objw) {
    objw->bun0 = 4;
}

static void htBoss08SetNemoInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htBoss08SetNemo(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss08Sub(objw);
    htRotSetBoss08(objw, klonoa->posi);
}

static void htBoss08HitInit(OBJWORK *objw) {
    htSoundSEKeyOFF(&BOSS08(objw)->se_rush);
    objw->freg0 = 0.0f;
    objw->freg1 = BOSS08(objw)->hit_rot;
    objw->spd[2] = BOSS08(objw)->hit_spd_st;
    BOSS08(objw)->jump_spd = -15.0f;
    BOSS08(objw)->hit_damage++;
    htSoundSEKeyOn(0xC80C804A0E402L, objw->posi, 0, NULL);
    abSetBosshitA(objw->posi);
    objw->bun1 = 17;
    objw->bun0++;
}

static void htBoss08Hit(OBJWORK *objw) {
    // Inferred from the 0x40-byte local area and the rotation in SubHit.
    sceVu0FMATRIX mat;
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss08Sub(objw);
    htRotSetBoss08(objw, klonoa->posi);
}

static void htBoss08ExplosionInit(OBJWORK *objw) {
    htDeleteZakoCmn();
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 500.0f, objw->reg0);
    BOSS08(objw)->len_z_end_del = 500.0f;
    objw->bun1 = 0;
    BOSS08(objw)->mode_subsub = 0;
    objw->bun0++;
}

static void htBoss08ExplosionBefore(OBJWORK *objw) {
    BOSS08(objw)->len_z_end_del += 30.0f;
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        if (GameGbl.kloLife[0] != 0)
            objw->bun0++;
    }
}

static void htBoss08Explosion(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 time = 60;

    if (objw->reg0++ % time == 0) {
        abSetExplosion(-1, objw->posi);
        htSoundSEKeyOn(0x12C12C02A00500L, klonoa->posi, 0, NULL);
        if (objw->reg0 > 240) {
            objw->draw = NULL;
            objw->dreff = NULL;
            objw->bun0++;
            objw->reg0 = 280;
            ht_g_boss->f_meter = 0;
        }
    }
}

static void htBoss08Explosion2(OBJWORK *objw) {
    if (objw->reg0 == 118) {
        hGameAreaEnd(0x1B00);
        nkSetFilterObj(3, 118, 0);
    }
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss08ExplosionEndInit(OBJWORK *objw) {
    ht_g_boss->restart_mode = 0;
    ht_g_boss->f_boss_st = 0;
    nkChangeArea2(0x1B00, 0, 0, 0, 0.0f);
    objw->draw = NULL;
    objw->dreff = NULL;
    objw->bun0++;
}

static void htBoss08ExplosionEnd(OBJWORK *objw) {
}

static void htBoss08Null(OBJWORK *objw) {
}

void htBoss08(OBJWORK *objw) {
    GameGbl.klonoa->posi[2] = 100.0f;
    GetObjMatrixTrans(BOSS08(objw)->sfx_shell, 14, BOSS08(objw)->hand_pos);
    ObjBoss08Tbl[objw->bun0](objw);
    htBoss08SubSub(objw);
    if (htHitCheckBalloonCmnPipe(objw->posi, BOSS08(objw)->zbal_hit_range))
        objw->bun0 = 15;
    htHitCheckKlonoaMePipe(objw->posi, BOSS08(objw)->hit_range, BOSS08(objw)->klo_pos);
    htHitCheckKlonoaMePipe(BOSS08(objw)->hand_pos, BOSS08(objw)->hand_hit_range, BOSS08(objw)->klo_pos);
    htBG71Scroll(objw);
    htSetDamageParaNow(ht_g_boss, BOSS08(objw)->hit_damage);
}

static void htBoss08SubRushInit(OBJWORK *objw) {
    BOSS08(objw)->n_mot = 7;
    SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
    objw->bun1++;
}

static void htBoss08SubMotionNextSE_NEMO(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        htSoundSEKeyOn(0xC80C804A0E40CL, objw->posi, 0, NULL);
        BOSS08(objw)->n_mot++;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        htSetNemo(BOSS08(objw)->hand_pos, 0, 1.0f, objw);
        objw->bun1++;
    }
}

static void htBoss08SubMotionNextSE(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        htSoundSEKeyOn(0xC80C804A0E40CL, objw->posi, 0, NULL);
        BOSS08(objw)->n_mot++;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss08SubMotionNext(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        BOSS08(objw)->n_mot++;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss08SubMotionWait(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        BOSS08(objw)->n_mot = 3;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss08SubRushSE(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C804A0E403L, objw->posi, 0, &BOSS08(objw)->se_rush);
    objw->bun1++;
}

static void htBoss08SubRush(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] < klonoa->posi[2] + BOSS08(objw)->rush_end1) {
        BOSS08(objw)->wait_rush = BOSS08(objw)->rush_wait1;
        htSoundSEKeyOFF(&BOSS08(objw)->se_rush);
        BOSS08(objw)->n_mot = 10;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss08SubRushWait(OBJWORK *objw) {
    if (BOSS08(objw)->n_mot == 10 && htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        htSoundSEKeyOn(0xC80C804A0E40CL, objw->posi, 0, NULL);
        BOSS08(objw)->n_mot++;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
    }
    if (--BOSS08(objw)->wait_rush == -1)
        objw->bun1++;
}

static void htBoss08SubRushEnd(OBJWORK *objw) {
    objw->bun0 = 10;
}

static void htBoss08SubRush2Init(OBJWORK *objw) {
    sceVu0FVECTOR klo_vec;
    sceVu0FVECTOR me_vec;
    f32 dir;

    // Retail passes sp and sp+0x10 without first filling either vector.
    htVec2RotZ(klo_vec);
    htVec2RotZ(me_vec);
    dir = htGetRand() % 2 ? -1.0f : 1.0f;
    objw->freg1 = dir * objw->freg1;
    BOSS08(objw)->n_mot = 4;
    SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
    objw->bun1++;
}

static void htBoss08SubRush2KloFront(OBJWORK *objw) {
    sceVu0FVECTOR klo_vec;
    sceVu0FVECTOR me_vec;
    sceVu0FMATRIX mat;
    OBJWORK *klonoa = GameGbl.klonoa;

    sceVu0CopyVector(klo_vec, klonoa->posi);
    klo_vec[2] = 0.0f;
    sceVu0Normalize(klo_vec, klo_vec);
    sceVu0CopyVector(me_vec, objw->posi);
    me_vec[2] = 0.0f;
    sceVu0Normalize(me_vec, me_vec);
    if (sceVu0InnerProduct(klo_vec, me_vec) < 0.95f) {
        objw->freg0 = htRotateRot(objw->freg0, objw->freg1);
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixZ(mat, mat, objw->freg1);
        htRotTrans(objw->posi, mat, objw->posi);
    } else {
        htSoundSEKeyOn(0xC80C804A0E403L, objw->posi, 0, &BOSS08(objw)->se_rush);
        objw->bun1++;
    }
}

static void htBoss08SubRush2(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] < klonoa->posi[2] + BOSS08(objw)->rush_end2) {
        BOSS08(objw)->wait_rush = BOSS08(objw)->rush_wait2;
        htSoundSEKeyOFF(&BOSS08(objw)->se_rush);
        BOSS08(objw)->n_mot = 10;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss08SubRush2Wait(OBJWORK *objw) {
    if (BOSS08(objw)->n_mot == 10 && htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        htSoundSEKeyOn(0xC80C804A0E40CL, objw->posi, 0, NULL);
        BOSS08(objw)->n_mot++;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
    }
    if (--BOSS08(objw)->wait_rush == -1)
        objw->bun1++;
}

static void htBoss08SubRush2End(OBJWORK *objw) {
    objw->bun0 = 10;
}

static void htBoss08SubHitInit(OBJWORK *objw) {
    sceVu0FVECTOR vec;

    sceVu0CopyVector(BOSS08(objw)->jpos, objw->posi);
    sceVu0CopyVector(vec, objw->posi);
    sceVu0Normalize(BOSS08(objw)->jvec, vec);
    BOSS08(objw)->n_mot = 12;
    SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
    objw->bun1++;
}

static void htBoss08SubHitHuttobi(OBJWORK *objw) {
    // SubHitInit and RushReturn use the same 0x10-byte local area.
    sceVu0FVECTOR vec;
    f32 h = BOSS08(objw)->jump_h;
    f32 c = cosf(objw->freg0);
    f32 s = sinf(objw->freg0);

    objw->posi[0] = h * c;
    objw->posi[1] = h * s;
    objw->posi[2] += objw->spd[2];
    BOSS08(objw)->jump_h += BOSS08(objw)->jump_spd;
    BOSS08(objw)->jump_spd += BOSS08(objw)->fall_g;
    if (BOSS08(objw)->jump_h > BOSS08(objw)->len_pipe_rand) {
        if (BOSS08(objw)->n_parts != 0)
            BOSS08(objw)->n_parts--;
        BOSS08(objw)->jump_h = BOSS08(objw)->len_pipe_rand;
        objw->spd[2] = BOSS08(objw)->hit_spd;
        objw->bun1++;
        htSoundSEKeyOn(0xC80C804A0E507L, objw->posi, 0, NULL);
        if (BOSS08(objw)->hit_damage >= BOSS08(objw)->hit_max) {
            objw->bun0 = 17;
            objw->bun1 = 0;
        }
    }
}

static void htBoss08SubHit(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->freg0 = htRotateRot(objw->freg0, objw->freg1);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->freg1);
    htRotTrans(objw->posi, mat, objw->posi);
    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] > klonoa->posi[2] + 5000.0f)
        objw->bun1++;
}

static void htBoss08SubHitEnd(OBJWORK *objw) {
    SetActIp(BOSS08(objw)->sfx_shell, 3);
    objw->bun0 = 4;
}

static void htBoss08SubNull(OBJWORK *objw) {
}

static void htBoss08Sub(OBJWORK *objw) {
    ObjBoss08SubTbl[objw->bun1](objw);
}

static void htBoss08SubSubSetNemoInit(OBJWORK *objw) {
    if (((HERO_WORK *)GameGbl.klonoa->work)->mochifuku == NULL) {
        htSoundDelayKeyON(0xC80C804A0E505L, objw->posi, 0, &BOSS08(objw)->voice);
        BOSS08(objw)->n_mot = 10;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        BOSS08(objw)->mode_subsub++;
    } else {
        BOSS08(objw)->mode_subsub = 4;
    }
}

static void htBoss08SubSubMotionNext(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        BOSS08(objw)->n_mot++;
        htSoundSEKeyOn(0xC80C804A0E40CL, objw->posi, 0, NULL);
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        BOSS08(objw)->mode_subsub++;
    }
}

static void htBoss08SubSubMotionWait(OBJWORK *objw) {
    if (htCheckActEnd(BOSS08(objw)->sfx_shell)) {
        BOSS08(objw)->n_mot = 3;
        SetActIp(BOSS08(objw)->sfx_shell, BOSS08(objw)->n_mot);
        BOSS08(objw)->mode_subsub++;
    }
}

static void htBoss08SubSubSetNemo(OBJWORK *objw) {
    s32 base;
    s32 opt;

    if (BOSS08(objw)->hit_damage < BOSS08(objw)->hit_max) {
        base = BOSS08(objw)->hit_damage / 2 * 4;
        opt = htGetRand() & 3;
        opt += base;
        htB7BitPaSet(objw, opt);
        BOSS08(objw)->hurdle_set = opt;
        BOSS08(objw)->mode_subsub++;
    }
}

static void htBoss08SubSubSetNemoEnd(OBJWORK *objw) {
    s32 i = BOSS08(objw)->hurdle_set;

    BOSS08(objw)->time_nemo_atk = BOSS08(objw)->hd[i].next_wait;
    BOSS08(objw)->mode_subsub = 0;
}

static void htBoss08SubSubNull(OBJWORK *objw) {
}

static void htBoss08SubSub(OBJWORK *objw) {
    if (objw->bun0 >= 3) {
        ObjBoss08SubSubTbl[BOSS08(objw)->mode_subsub](objw);
        if (BOSS08(objw)->time_nemo_atk_count > BOSS08(objw)->time_nemo_atk) {
            BOSS08(objw)->mode_subsub = 1;
            BOSS08(objw)->time_nemo_atk_count = 0;
        } else {
            BOSS08(objw)->time_nemo_atk_count++;
        }
    }
}

void (*ObjBoss08Tbl[])(OBJWORK *) = {
    htBoss08Null,
    htBoss08PuppetWaitInit,
    htBoss08PuppetWait,
    htBoss08Init,
    htBoss08MainInit,
    htBoss08Main,
    htBoss08RushInit,
    htBoss08Rush,
    htBoss08Rush2Init,
    htBoss08Rush2,
    htBoss08RushReturnInit,
    htBoss08RushReturn,
    htBoss08RushReturnEnd,
    htBoss08SetNemoInit,
    htBoss08SetNemo,
    htBoss08HitInit,
    htBoss08Hit,
    htBoss08ExplosionInit,
    htBoss08ExplosionBefore,
    htBoss08Explosion,
    htBoss08Explosion2,
    htBoss08ExplosionEndInit,
    htBoss08ExplosionEnd
};

void (*ObjBoss08SubTbl[])(OBJWORK *) = {
    htBoss08SubNull,
    htBoss08SubRushInit,
    htBoss08SubMotionNextSE_NEMO,
    htBoss08SubMotionNext,
    htBoss08SubMotionWait,
    htBoss08SubRushSE,
    htBoss08SubRush,
    htBoss08SubRushWait,
    htBoss08SubRushEnd,
    htBoss08SubRush2Init,
    htBoss08SubMotionNextSE,
    htBoss08SubMotionNext,
    htBoss08SubMotionWait,
    htBoss08SubRush2KloFront,
    htBoss08SubRush2,
    htBoss08SubRush2Wait,
    htBoss08SubRush2End,
    htBoss08SubHitInit,
    htBoss08SubHitHuttobi,
    htBoss08SubHit,
    htBoss08SubHitEnd
};

void (*ObjBoss08SubSubTbl[])(OBJWORK *) = {
    htBoss08SubSubNull,
    htBoss08SubSubSetNemoInit,
    htBoss08SubSubMotionNext,
    htBoss08SubSubMotionWait,
    htBoss08SubSubSetNemo,
    htBoss08SubSubSetNemoEnd
};
