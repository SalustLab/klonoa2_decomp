#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "hoshino/h_sound.h"
#include "nakano/camera.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"
#include <math.h>

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_clear;
} HT_GBL_BOSS;

typedef struct {
    u8 pad00[0x10];
    sceVu0FVECTOR posi;
} htBoss07HitBit;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjBoss07Tbl[])(OBJWORK *);
extern void (*ObjBoss07SubTbl[])(OBJWORK *);
extern void (*ObjBoss07Sub2Tbl[])(OBJWORK *, s32);

extern void abDrawLaserA3(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color,
                          f32 wid, f32 len, s32 flare, f32 priority);
extern s32 abGetTexIndex(s32 id);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void func_0012B0F8(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len, s32 x_max, s32 y_max, s32 f_abe, f32 col);
extern void func_0012B978(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len,
                          f32 wid, s32 *tex, s32 div, s32 f_abe, s32 alpha);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern OBJWORK *htB7BitSet(OBJWORK *boss, sceVu0FVECTOR pos, s32 flg, OBJWORK *other);
extern s32 htB7BitSetAttack(OBJWORK *objw, s32 n, s32 opt);
extern void htB7BitSetDel(OBJWORK *objw);
extern void htB7BitSetDel2(OBJWORK *objw);
extern void htBG27SetRotY(OBJWORK *objw, s32 rt_spd, s32 rt_max);
extern void htBG27SetRotYDef(OBJWORK *objw);
extern s32 htDeleteHtItem(void);
extern s32 htDeleteHtKingAttack(void);
extern void htDeleteKlonoaMochiBit(void);
extern s32 htDeleteZakoCmn(void);
extern void htDrawObi2(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len,
                       f32 wid, s32 *tex, s32 div, s32 f_abe, s32 blend);
extern void htDrawObi3(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len,
                       f32 wid, s32 *tex, s32 div, s32 f_abe, s32 blend);
extern void htDrawObi4(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len,
                       f32 wid, s32 *tex, s32 div, s32 f_abe, s32 blend);
extern OBJWORK *htHitCheckBalloonCmn4(sceVu0FVECTOR pos, f32 range);
extern void htHitCheckBeamBit(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 wid);
extern s32 htHitCheckPntLineRetVec(sceVu0FVECTOR pnt, sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len,
                                   f32 wid, sceVu0FVECTOR ret);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern void htRotTrans(sceVu0FVECTOR dst, sceVu0FMATRIX mat, sceVu0FVECTOR src);
extern f32 htRotY2TargetSetMuki(OBJWORK *objw, sceVu0FVECTOR pos);
extern OBJWORK *htSetBG27ObjBG(sceVu0FVECTOR pos, s32 opt);
extern s32 htSetBitBalloonAttack(OBJWORK *objw);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetItem(void);
extern void htSetItemCoinRouteCircle(void);
extern void htSetKingAttackBeam3(sceVu0FVECTOR pos, sceVu0FVECTOR tar, f32 len, f32 wid);
extern OBJWORK *htSetTakaEffect(void);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 htZakoBalloonBitDead(OBJWORK *objw);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern void SetKlonoaMode(s32 mode, s32 imuki);
extern s32 taka_EffCreate(s32 type);
extern htBoss07HitBit *taka_EffGetWork(s32 uid);

typedef struct {
    sceVu0FVECTOR pos;
    s32 mode;
    s32 sub;
    s32 dmg;
    s32 hit;
    s32 time_down;
    s32 f_down;
    s32 f_next_me;
    s32 time_wait;
    f32 len;
    f32 wid;
    f32 fort_scale;
    f32 f_pad00;
} htBeamData;

// Retail requests 0x400 from htGetObjworkMem, but reads the blend fields
// at +0x400 through +0x40C and writes deb_num2 at +0x41C.
typedef struct {
    SFXOBJ *sfx_king;
    OBJWORK *p_bit1;
    OBJWORK *p_bit2;
    OBJWORK *bg_asiba;
    SFXOBJ *sfx_fort[4];
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR king_rot;
    sceVu0FVECTOR obi_rot;
    sceVu0FVECTOR pos_obi1;
    sceVu0FVECTOR pos_obi2;
    sceVu0FVECTOR beamA_rot;
    sceVu0FVECTOR beamB_rot;
    sceVu0IVECTOR beam_col;
    htBeamData beam[4];
    f32 len_obi;
    f32 beam_wid_max;
    f32 len_pad01;
    f32 len_sph;
    f32 len_beamA;
    f32 len_beamA1;
    f32 len_beamA2;
    f32 len_beamA3;
    f32 len_beamB;
    f32 len_beamB1;
    f32 len_beamB2;
    f32 len_beamB3;
    s32 alp_obi;
    s32 beam_on;
    s32 flg_beam_down;
    s32 time_beam_down;
    s32 time_beam_attack;
    s32 now_beam;
    s32 time_bit_atk_wait;
    s32 time_beam_attack_def;
    s32 time_beam_down_def;
    s32 n_mot;
    s32 f_se_bariref;
    s32 f_se_bariref_bef;
    s32 hit_damage;
    s32 hit_max;
    s32 hit_2nd;
    s32 hit_dir;
    s32 rt_max;
    s32 rt_spd;
    s32 rt_acc;
    s32 rt_brake;
    f32 fall_g;
    f32 fort_clut_st;
    f32 fort_clut;
    f32 belt_wid;
    s32 cam_set;
    s32 cam_now;
    s32 cam_pre_klo_spd;
    s32 cam_time_rt_rot;
    f32 hit_range_fort;
    f32 sph_col;
    u8 pad248[8];
    s32 f_last_attack;
    u8 pad254[12];
    s32 king_atk_wait;
    s32 king_atk_wait_para;
    s32 king_atk_hit_beam_cnt;
    s32 heart_counter;
    sceVu0FVECTOR beam_tar;
    f32 beam_rot_y;
    f32 beam_rot_y_def;
    s32 klo_rt_carry;
    s32 klo_rt_carry_def;
    u8 pad290[0x10];
    s32 tex_obi[4];
    s32 tex_beamobi[4];
    s32 tex_beamobi2[2];
    s32 tex_beamobi3[2];
    s32 tex_beamobi4[2];
    s32 tex_beamobi5[2];
    f32 bit_wave_atk_spd;
    f32 fort_scale;
    u8 pad2E8[8];
    OBJWORK *taka_eff;
    u8 pad2F4[12];
    htDelaySetData voice;
    htSndData se_fort[4];
    htSndData se_beam2_mode;
    htSndData se_ido2;
    u8 pad3D0[0x30];
    s32 deb_tex2_a;
    s32 deb_tex2_b;
    s32 deb_tex2_c;
    s32 deb_tex2_d;
    u8 pad410[12];
    s32 deb_num2;
} htBoss07Data;

#define BOSS07(objw) ((htBoss07Data *)(objw)->work)

static void htBoss07Sub(OBJWORK *objw);
static void htBoss07Sub2(OBJWORK *objw, s32 n);

static void htCamControl7(OBJWORK *objw, s32 rt_carry) {
    OBJWORK *klonoa;
    s32 cam;

    if (GameGbl.cam.mode != 7) {
        klonoa = GameGbl.klonoa;
        cam = BOSS07(objw)->cam_set;
        if (BOSS07(objw)->cam_now != cam) {
            GameGbl.cam.mode = 10;
            SetBossCamTbl(cam);
            BOSS07(objw)->cam_now = cam;
        }
        BOSS07(objw)->cam_pre_klo_spd = GetMichinori(&klonoa->rtw) - rt_carry;
    }
}

static void htSetBeamMode(OBJWORK *objw, s32 n, s32 mode) {
    if (BOSS07(objw)->beam[n].mode != 15)
        BOSS07(objw)->beam[n].mode = mode;
}

static void htSetBeamMode2(OBJWORK *objw, s32 n, s32 mode) {
    BOSS07(objw)->beam[n].mode = mode;
}

static void htSetBeamDown(OBJWORK *objw, s32 n) {
    htSetBeamMode(objw, n, 6);
}

static void htSetCarryRot(OBJWORK *objw) {
    s32 carry;
    f32 rot;
    s32 i;
    s32 count = 0;
    s32 damage = 0;
    s32 sign;
    f32 dir;

    // The port keeps this tally. Retail retains the loop and uses hit_damage below.
    for (i = 0; i < 4; i++) {
        damage += BOSS07(objw)->beam[i].dmg;
        if (BOSS07(objw)->beam[i].dmg != 0)
            count++;
    }
    damage = BOSS07(objw)->hit_damage;
    if (damage <= 2) {
        carry = 0;
        BOSS07(objw)->cam_set = 8;
        BOSS07(objw)->cam_time_rt_rot = 180;
        rot = 0.008f;
    } else if (damage <= 4) {
        carry = 0;
        rot = 0.012f;
        BOSS07(objw)->cam_set = 8;
        BOSS07(objw)->cam_time_rt_rot = 180;
    } else if (damage <= 8) {
        carry = 0;
        rot = 0.016f;
    } else if (damage <= 16) {
        carry = 0;
        rot = 0.024f;
    }
    sign = htGetRand() % 2 != 0 ? -1 : 1;
    dir = htGetRand() % 2 != 0 ? -1.0f : 1.0f;
    BOSS07(objw)->klo_rt_carry_def = sign * carry;
    BOSS07(objw)->beam_rot_y_def = dir * rot;
}

static void htCheckCarryRot(OBJWORK *objw) {
    s32 carry = BOSS07(objw)->klo_rt_carry;
    f32 rot = BOSS07(objw)->beam_rot_y;
    s32 target = BOSS07(objw)->klo_rt_carry_def;
    f32 target_rot = BOSS07(objw)->beam_rot_y_def;
    s32 step;
    f32 diff;
    f32 delta;

    if (target - carry < 0)
        step = -32;
    else if (target - carry == 0)
        step = 0;
    else
        step = 32;
    BOSS07(objw)->klo_rt_carry += step;
    diff = target_rot - rot;
    if (diff < 0.0f)
        diff = -diff;
    delta = diff < 0.0003141592f ? 0.0f : target_rot - rot < 0.0f ? -0.0003141592f : 0.0003141592f;
    BOSS07(objw)->beam_rot_y += delta;
}

static void htBossBeamPos(OBJWORK *objw) {
    sceVu0FMATRIX lmat;
    sceVu0FVECTOR pos1;
    sceVu0FVECTOR pos2;
    f32 len;

    if (objw->bun0 > 19)
        return;

    len = BOSS07(objw)->len_obi;
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, BOSS07(objw)->obi_rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, BOSS07(objw)->obi_rot[2]);
    sceVu0RotMatrixX(lmat, lmat, BOSS07(objw)->obi_rot[0]);
    sceVu0TransMatrix(lmat, lmat, objw->posi);
    pos1[0] = 0.0f;
    pos1[1] = 0.0f;
    pos1[2] = len;
    pos1[3] = 1.0f;
    pos2[0] = 0.0f;
    pos2[1] = 0.0f;
    pos2[2] = -len;
    pos2[3] = 1.0f;
    htRotTrans(BOSS07(objw)->pos_obi1, lmat, pos1);
    htRotTrans(BOSS07(objw)->pos_obi2, lmat, pos2);

    len = BOSS07(objw)->len_beamA3;
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, BOSS07(objw)->beamA_rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, BOSS07(objw)->beamA_rot[2]);
    sceVu0RotMatrixX(lmat, lmat, BOSS07(objw)->beamA_rot[0]);
    sceVu0TransMatrix(lmat, lmat, objw->posi);
    pos1[0] = 0.0f;
    pos1[1] = 0.0f;
    pos1[2] = len;
    pos1[3] = 1.0f;
    pos2[0] = 0.0f;
    pos2[1] = 0.0f;
    pos2[2] = -len;
    pos2[3] = 1.0f;
    htRotTrans(BOSS07(objw)->beam[0].pos, lmat, pos1);
    htRotTrans(BOSS07(objw)->beam[1].pos, lmat, pos2);

    len = BOSS07(objw)->len_beamB3;
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, BOSS07(objw)->beamB_rot[1]);
    sceVu0RotMatrixZ(lmat, lmat, BOSS07(objw)->beamB_rot[2]);
    sceVu0RotMatrixX(lmat, lmat, BOSS07(objw)->beamB_rot[0]);
    sceVu0TransMatrix(lmat, lmat, objw->posi);
    pos1[0] = 0.0f;
    pos1[1] = 0.0f;
    pos1[2] = len;
    pos1[3] = 1.0f;
    pos2[0] = 0.0f;
    pos2[1] = 0.0f;
    pos2[2] = -len;
    pos2[3] = 1.0f;
    htRotTrans(BOSS07(objw)->beam[2].pos, lmat, pos1);
    htRotTrans(BOSS07(objw)->beam[3].pos, lmat, pos2);
}

static void htHitCheckBeamFortressBalloon(OBJWORK *objw) {
    s32 i;
    OBJWORK *teki;

    if (BOSS07(objw)->beam_on == 0)
        return;
    for (i = 0; i < 4; i++) {
        teki = htHitCheckBalloonCmn4(BOSS07(objw)->beam[i].pos, BOSS07(objw)->hit_range_fort);
        if (teki != NULL && BOSS07(objw)->beam[i].dmg != 0 && htSetBitBalloonAttack(teki)) {
            abSetBosshitA(BOSS07(objw)->beam[i].pos);
            BOSS07(objw)->beam[i].dmg--;
            BOSS07(objw)->hit_damage++;
            htSetCarryRot(objw);
            if (BOSS07(objw)->beam[i].dmg == 0) {
                htSetBeamMode(objw, i, 15);
                htSetBeamDown(objw, i);
            } else if (BOSS07(objw)->beam[i].f_down == 1) {
                htSetBeamMode(objw, i, 1);
            } else {
                htSetBeamMode(objw, i, 6);
            }
            htSoundSEKeyOn(0xC80C804A0E402L, objw->posi, 0, NULL);
            htSoundDelayKeyON(0xC80C804A0E503L, objw->posi, 0, &BOSS07(objw)->voice);
            BOSS07(objw)->n_mot = 9;
            SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        }
    }
}

static void htHitCheckBeamKlonoa(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0FVECTOR m_vec;
    sceVu0FVECTOR rvec;
    sceVu0FVECTOR klo_pos;
    OBJWORK *klonoa;
    f32 len = 400.0f;
    f32 wid = 30.0f;
    s32 i;

    klonoa = GameGbl.klonoa;
    klo_pos[0] = klonoa->posi[0];
    klo_pos[1] = klonoa->posi[1] - 32.0f;
    klo_pos[2] = klonoa->posi[2];
    if (BOSS07(objw)->beam_on == 0)
        return;
    for (i = 0; i < 4; i++) {
        if (!BOSS07(objw)->beam[i].hit || !BOSS07(objw)->beam[i].dmg)
            continue;
        sceVu0SubVector(vec, BOSS07(objw)->beam[i].pos, objw->posi);
        if (htHitCheckPntLineRetVec(klo_pos, BOSS07(objw)->beam[i].pos, vec, len, wid, rvec) == 1) {
            GetMichiVec(&klonoa->rtw, m_vec);
            sceVu0Normalize(m_vec, m_vec);
            if (sceVu0InnerProduct(m_vec, rvec) < 0.0f)
                klonoa->hitram |= 2;
            else
                klonoa->hitram |= 1;
        }
        htHitCheckBeamBit(objw, BOSS07(objw)->beam[i].pos, vec, len, 80.0f);
    }
}

void htSetBoss07(void) {
    OBJWORK *objw;
    s32 i;
    sceVu0FVECTOR pos;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 16;
    objw->bun0 = 1;
    objw->prty = 1;
    ht_g_boss->f_momet = kzCheckGenju();
    objw->rtw.rtp = GetMichiAdrs(0);
    BOSS07(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    MichiPosi(&objw->rtw, objw->posi);
    BOSS07(objw)->sfx_king = GetSfxObjectData(370);
    SetObjClipFlag(BOSS07(objw)->sfx_king, 0);
    SetActIp(BOSS07(objw)->sfx_king, 1);
    for (i = 0; i < 4; i++) {
        BOSS07(objw)->sfx_fort[i] = GetSfxObjectData(921);
        SetObjClipFlag(BOSS07(objw)->sfx_fort[i], 0);
        SetActIp(BOSS07(objw)->sfx_fort[i], 1);
    }
    BOSS07(objw)->beam_col[0] = 96;
    BOSS07(objw)->beam_col[1] = 128;
    BOSS07(objw)->beam_col[2] = 0;
    BOSS07(objw)->beam_col[3] = 128;
    BOSS07(objw)->beam_wid_max = 10.0f;
    BOSS07(objw)->tex_obi[0] = abGetTexIndex(136);
    BOSS07(objw)->tex_obi[1] = abGetTexIndex(137);
    BOSS07(objw)->tex_obi[2] = abGetTexIndex(138);
    BOSS07(objw)->tex_obi[3] = abGetTexIndex(139);
    BOSS07(objw)->tex_beamobi[0] = abGetTexIndex(140);
    BOSS07(objw)->tex_beamobi[1] = abGetTexIndex(141);
    BOSS07(objw)->tex_beamobi[2] = abGetTexIndex(142);
    BOSS07(objw)->tex_beamobi[3] = abGetTexIndex(143);
    BOSS07(objw)->tex_beamobi2[0] = abGetTexIndex(144);
    BOSS07(objw)->tex_beamobi2[1] = abGetTexIndex(145);
    BOSS07(objw)->tex_beamobi3[0] = abGetTexIndex(146);
    BOSS07(objw)->tex_beamobi3[1] = abGetTexIndex(147);
    BOSS07(objw)->tex_beamobi4[0] = abGetTexIndex(148);
    BOSS07(objw)->taka_eff = htSetTakaEffect();
    BOSS07(objw)->fort_scale = 1.75f;
    BOSS07(objw)->hit_range_fort = 90.0f;
    BOSS07(objw)->f_se_bariref = 0;
    BOSS07(objw)->f_se_bariref_bef = 0;
    BOSS07(objw)->heart_counter = 0;
    BOSS07(objw)->sph_col = 0.0f;
    BOSS07(objw)->f_last_attack = 0;
    BOSS07(objw)->hit_damage = 0;
    BOSS07(objw)->hit_2nd = 0;
    BOSS07(objw)->hit_max = 14;
    for (i = 0; i < 4; i++)
        BOSS07(objw)->beam[i].dmg = 2;
    htRestartBossLoad(objw, &BOSS07(objw)->hit_damage);
    htDeleteZakoCmn();
    BOSS07(objw)->voice.count = 5;
    BOSS07(objw)->voice.inter = 9;
    BOSS07(objw)->voice.d_pitch = 0;
    BOSS07(objw)->voice.d_vol = -0.1375f;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    pos[3] = 1.0f;
    BOSS07(objw)->bg_asiba = htSetBG27ObjBG(pos, 0);
    if (ht_g_boss->f_clear == 1) {
        objw->bun1 = 0;
        objw->bun0 = 0;
    }
}

static void htDrawBoss07(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    s32 i;
    s32 dmg;
    s32 clut;

    pos[0] = objw->posi[0];
    pos[1] = objw->posi[1] + 90.0f;
    pos[2] = objw->posi[2];
    htDrawModel2(objw, BOSS07(objw)->sfx_king, pos, objw->rot, 2.0f, 2);
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    for (i = 0; i < 4; i++) {
        dmg = BOSS07(objw)->beam[i].dmg;
        if (dmg != 0) {
            clut = dmg == 1 ? 2 : 0;
            htDrawModel2(objw, BOSS07(objw)->sfx_fort[i], BOSS07(objw)->beam[i].pos, objw->rot,
                         BOSS07(objw)->fort_scale, 1);
            SetSfxVariationClut(BOSS07(objw)->sfx_fort[i], clut, clut + 1, BOSS07(objw)->fort_clut);
        }
    }
}

static void htDrawEffBoss07(OBJWORK *objw) {
    // Demo locals place rot at sp+0. Retail uses sp+0x10 for the laser direction.
    sceVu0FVECTOR rot;
    s32 alpha2;
    s32 i;
    sceVu0FVECTOR vec;

    alpha2 = BOSS07(objw)->deb_tex2_a | (BOSS07(objw)->deb_tex2_b << 2) |
             (BOSS07(objw)->deb_tex2_c << 4) | (BOSS07(objw)->deb_tex2_d << 6);
    htDrawObi2(objw->posi, BOSS07(objw)->beamA_rot, BOSS07(objw)->len_beamA,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi, 24, 1, alpha2);
    htDrawObi2(objw->posi, BOSS07(objw)->beamB_rot, BOSS07(objw)->len_beamB,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi, 24, 1, alpha2);
    htDrawObi3(objw->posi, BOSS07(objw)->beamA_rot, BOSS07(objw)->len_beamA1,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi2, 12, 1, alpha2);
    htDrawObi3(objw->posi, BOSS07(objw)->beamA_rot, BOSS07(objw)->len_beamA2,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi3, 12, 1, alpha2);
    htDrawObi4(objw->posi, BOSS07(objw)->beamA_rot, BOSS07(objw)->len_beamA3,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi4, 8, 1, alpha2);
    htDrawObi3(objw->posi, BOSS07(objw)->beamB_rot, BOSS07(objw)->len_beamB1,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi2, 12, 1, alpha2);
    htDrawObi3(objw->posi, BOSS07(objw)->beamB_rot, BOSS07(objw)->len_beamB2,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi3, 12, 1, alpha2);
    htDrawObi4(objw->posi, BOSS07(objw)->beamB_rot, BOSS07(objw)->len_beamB3,
               BOSS07(objw)->belt_wid, BOSS07(objw)->tex_beamobi4, 8, 1, alpha2);
    if (BOSS07(objw)->alp_obi != 0)
        func_0012B978(objw->posi, BOSS07(objw)->obi_rot, BOSS07(objw)->len_obi,
                      BOSS07(objw)->belt_wid, BOSS07(objw)->tex_obi, 24, 1, BOSS07(objw)->alp_obi);
    func_0012B0F8(objw->posi, objw->rot, BOSS07(objw)->len_sph, 16, 12, 1, BOSS07(objw)->sph_col);
    if (BOSS07(objw)->beam_on == 0)
        return;
    for (i = 0; i < 4; i++) {
        if (BOSS07(objw)->beam[i].dmg != 0) {
            vec[0] = BOSS07(objw)->beam[i].pos[0] - objw->posi[0];
            vec[1] = BOSS07(objw)->beam[i].pos[1] - objw->posi[1];
            vec[2] = BOSS07(objw)->beam[i].pos[2] - objw->posi[2];
            sceVu0Normalize(vec, vec);
            abDrawLaserA3(BOSS07(objw)->beam[i].pos, vec, BOSS07(objw)->beam_col,
                          BOSS07(objw)->beam[i].wid, BOSS07(objw)->beam[i].len, 1, 0.0f);
        }
    }
}

static void htDrawBoss07King(OBJWORK *objw) {
    htDrawModel2(objw, BOSS07(objw)->sfx_king, objw->posi, objw->rot, 2.0f, 2);
}

static void htDrawEffBoss07King(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    sceVu0IVECTOR col;
    // Inferred from htDrawEffKingAttackBeam, which has the same 0x40-byte gap after col.
    sceVu0FMATRIX mat;

    col[0] = 96;
    col[1] = 128;
    col[2] = 0;
    col[3] = 128;
    vec[0] = 1.0f;
    vec[1] = 0.0f;
    vec[2] = 0.0f;
    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 50.0f;
    abDrawLaserA3(pos, vec, col, BOSS07(objw)->beam_wid_max, 400.0f, 1, 0.0f);
}

static s32 htKingBitAttack(OBJWORK *objw) {
    s32 ret = 0;
    OBJWORK *bit1;
    OBJWORK *bit2;
    s32 mode;
    s32 n;
    s32 opt;

    objw->reg0++;
    if (objw->reg0 > BOSS07(objw)->time_bit_atk_wait) {
        objw->reg0 = 0;
        bit1 = BOSS07(objw)->p_bit1;
        bit2 = BOSS07(objw)->p_bit2;
        mode = htGetRand() & 3;
        n = htGetRand() % 10;
        opt = htGetRand() & 1;
        switch (mode) {
            case 0:
                ret = htB7BitSetAttack(bit1, n, 0);
                break;
            case 1:
                ret = htB7BitSetAttack(bit2, n, 0);
                break;
            case 2:
                n = htGetRand() % 8 + 2;
                ret = htB7BitSetAttack(bit1, n, opt);
                ret += htB7BitSetAttack(bit2, n, opt);
                break;
            case 3:
                n = htGetRand() % 8 + 2;
                ret = htB7BitSetAttack(bit1, n, opt);
                n = htGetRand() % 8 + 2;
                opt = htGetRand() & 1;
                ret += htB7BitSetAttack(bit2, n, opt);
                break;
        }
    }
    return ret;
}

static void htBoss07PuppetWaitInit(OBJWORK *objw) {
    objw->bun0++;
    objw->bun0++;
}

static void htBoss07PuppetWait(OBJWORK *objw) {
    if (hr_pt_check())
        objw->bun0++;
}

static void htBoss07PuppetWait2(OBJWORK *objw) {
    if (!hr_pt_check()) {
        SetKlonoaMode(1, 3);
        objw->bun0++;
    }
}

static void htBoss07Init(OBJWORK *objw) {
    objw->draw = htDrawBoss07;
    objw->dreff = htDrawEffBoss07;
    objw->posi[0] = 0.0f;
    objw->posi[1] = -100.0f;
    objw->posi[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS07(objw)->alp_obi = 128;
    BOSS07(objw)->belt_wid = 40.0f;
    BOSS07(objw)->time_bit_atk_wait = 200;
    BOSS07(objw)->time_beam_attack_def = 800;
    BOSS07(objw)->time_beam_down = 300;
    BOSS07(objw)->deb_num2 = 10;
    BOSS07(objw)->obi_rot[0] = 0.0f;
    BOSS07(objw)->obi_rot[1] = 0.0f;
    BOSS07(objw)->obi_rot[2] = 0.785398f;
    BOSS07(objw)->beamA_rot[0] = 0.392699f;
    BOSS07(objw)->beamA_rot[1] = 0.0f;
    BOSS07(objw)->beamA_rot[2] = 0.0f;
    BOSS07(objw)->beamB_rot[0] = -0.392699f;
    BOSS07(objw)->beamB_rot[1] = 0.0f;
    BOSS07(objw)->beamB_rot[2] = 0.0f;
    BOSS07(objw)->len_sph = 240.0f;
    BOSS07(objw)->len_obi = 280.0f;
    BOSS07(objw)->len_beamA = 260.0f;
    BOSS07(objw)->len_beamA1 = BOSS07(objw)->len_beamA;
    BOSS07(objw)->len_beamA2 = BOSS07(objw)->len_beamA;
    BOSS07(objw)->len_beamA3 = BOSS07(objw)->len_beamA;
    BOSS07(objw)->len_beamB = 260.0f;
    BOSS07(objw)->len_beamB1 = BOSS07(objw)->len_beamB;
    BOSS07(objw)->len_beamB2 = BOSS07(objw)->len_beamB;
    BOSS07(objw)->len_beamB3 = BOSS07(objw)->len_beamB;
    BOSS07(objw)->klo_rt_carry_def = 0;
    BOSS07(objw)->beam_rot_y_def = 0.008f;
    BOSS07(objw)->bit_wave_atk_spd = 60.0f;
    BOSS07(objw)->fort_clut_st = 0.0f;
    BOSS07(objw)->fort_clut = 0.0f;
    BOSS07(objw)->fall_g = 0.5f;
    htSetDamagePara(ht_g_boss, BOSS07(objw)->hit_damage, BOSS07(objw)->hit_max, BOSS07(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS07(objw)->hit_damage);
    htSetItemCoinRouteCircle();
    BOSS07(objw)->beamA_rot[0] = 0.1963495f;
    BOSS07(objw)->beamA_rot[1] = 0.0f;
    BOSS07(objw)->beamA_rot[2] = 0.0f;
    BOSS07(objw)->beamB_rot[0] = -0.1963495f;
    BOSS07(objw)->beamB_rot[1] = 1.570796f;
    BOSS07(objw)->beamB_rot[2] = 0.0f;
    objw->bun0++;
}

static void htBoss07MainInit(OBJWORK *objw) {
    htSetCarryRot(objw);
    BOSS07(objw)->cam_set = 6;
    BOSS07(objw)->p_bit1 = htB7BitSet(objw, objw->posi, 0, NULL);
    BOSS07(objw)->p_bit2 = htB7BitSet(objw, objw->posi, 1, BOSS07(objw)->p_bit1);
    htSoundDelayKeyON(0xC80C804A0E500L, objw->posi, 0, &BOSS07(objw)->voice);
    BOSS07(objw)->n_mot = 11;
    SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    objw->bun0++;
}

static void htBoss07MotionNext(OBJWORK *objw) {
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        objw->bun0++;
    }
}

static void htBoss07MainWait(OBJWORK *objw) {
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot = 16;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        objw->reg0 = BOSS07(objw)->time_bit_atk_wait - 30;
        if (objw->reg0 < 30)
            objw->reg0 = 30;
        objw->bun0++;
    }
}

static void htBoss07Main(OBJWORK *objw) {
    BOSS07(objw)->obi_rot[1] = htRotateRot(BOSS07(objw)->obi_rot[1], 0.00785398f);
    BOSS07(objw)->obi_rot[2] = htRotateRot(BOSS07(objw)->obi_rot[2], 0.00392699f);
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (htKingBitAttack(objw)) {
        htSoundDelayKeyON(0xC80C804A0E501L, objw->posi, 0, &BOSS07(objw)->voice);
        BOSS07(objw)->n_mot = 2;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
    if ((BOSS07(objw)->n_mot == 2 || BOSS07(objw)->n_mot == 3 || BOSS07(objw)->n_mot == 4) &&
        htCheckActEnd(BOSS07(objw)->sfx_king)) {
        if (BOSS07(objw)->n_mot == 4)
            BOSS07(objw)->n_mot = 16;
        else
            BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
    BOSS07(objw)->cam_set = htCheckKloRtMuki(objw, 0, BOSS07(objw)->cam_pre_klo_spd);
}

static void htBoss07AttackBeamInit(OBJWORK *objw) {
    s32 i;

    for (i = 0; i < 4; i++) {
        htSetBeamMode(objw, i, 1);
        BOSS07(objw)->beam[i].len = 5.0f;
        BOSS07(objw)->beam[i].wid = 5.0f;
    }
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    htB7BitSetDel(BOSS07(objw)->p_bit1);
    htB7BitSetDel(BOSS07(objw)->p_bit2);
    BOSS07(objw)->beam_on = 1;
    for (i = 0; i < 4; i++)
        htSoundSEKeyOn(0x6406403A0E405L, objw->posi, 0, &BOSS07(objw)->se_fort[i]);
    BOSS07(objw)->time_beam_attack = BOSS07(objw)->time_beam_attack_def;
    BOSS07(objw)->n_mot = 6;
    SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    BOSS07(objw)->cam_set = 7;
    objw->reg0 = 0;
    objw->bun1 = 1;
    objw->bun0++;
}

static void htHitCheckB(OBJWORK *objw) {
    OBJWORK *teki;
    htBoss07HitBit *eff;

    BOSS07(objw)->f_se_bariref_bef = BOSS07(objw)->f_se_bariref;
    BOSS07(objw)->f_se_bariref = 0;
    teki = htHitCheckBalloonCmn4(objw->posi, BOSS07(objw)->len_sph);
    if (teki != NULL) {
        eff = taka_EffGetWork(taka_EffCreate(5));
        sceVu0CopyVector(eff->posi, teki->posi);
        BOSS07(objw)->f_se_bariref = 1;
        if (BOSS07(objw)->f_se_bariref_bef == 0) {
            BOSS07(objw)->heart_counter++;
            if (BOSS07(objw)->heart_counter >= 7 && (htGetRand() & 3)) {
                BOSS07(objw)->heart_counter = 0;
                htSetItem();
            }
            htSoundSEKeyOn(0xC80C804A0E40AL, objw->posi, 0, NULL);
        }
    }
}

static void htBoss07AttackBeamReady(OBJWORK *objw) {
    htBoss07Sub(objw);
    htBoss07Sub2(objw, 0);
    htBoss07Sub2(objw, 1);
    htBoss07Sub2(objw, 2);
    htBoss07Sub2(objw, 3);
    htHitCheckB(objw);
    htHitCheckBeamFortressBalloon(objw);
    if (BOSS07(objw)->n_mot == 6 && htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
    if (BOSS07(objw)->len_beamA1 < BOSS07(objw)->len_beamA + 10.0f)
        BOSS07(objw)->len_beamA1 += 2.0f;
    if (BOSS07(objw)->len_beamA2 < BOSS07(objw)->len_beamA + 20.0f)
        BOSS07(objw)->len_beamA2 += 2.0f;
    if (BOSS07(objw)->len_beamA3 < BOSS07(objw)->len_beamA + 30.0f)
        BOSS07(objw)->len_beamA3 += 2.0f;
    if (BOSS07(objw)->len_beamB1 < BOSS07(objw)->len_beamB + 10.0f)
        BOSS07(objw)->len_beamB1 += 2.0f;
    if (BOSS07(objw)->len_beamB2 < BOSS07(objw)->len_beamB + 20.0f)
        BOSS07(objw)->len_beamB2 += 2.0f;
    if (BOSS07(objw)->len_beamB3 < BOSS07(objw)->len_beamB + 30.0f)
        BOSS07(objw)->len_beamB3 += 2.0f;
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->time_beam_attack--;
}

static void htBoss07AttackBeamReadyEnd(OBJWORK *objw) {
    htSetCarryRot(objw);
    htHitCheckBeamFortressBalloon(objw);
    objw->bun0++;
    htSoundDelayKeyON(0xC80C804A0E502L, objw->posi, 0, &BOSS07(objw)->voice);
}

static void htBoss07AttackBeam(OBJWORK *objw) {
    s32 i;
    s32 total;

    htBoss07Sub2(objw, 0);
    htBoss07Sub2(objw, 1);
    htBoss07Sub2(objw, 2);
    htBoss07Sub2(objw, 3);
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (htKingBitAttack(objw)) {
        htSoundDelayKeyON(0xC80C804A0E501L, objw->posi, 0, &BOSS07(objw)->voice);
        BOSS07(objw)->n_mot = 2;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
    if ((BOSS07(objw)->n_mot == 2 || BOSS07(objw)->n_mot == 3 || BOSS07(objw)->n_mot == 4) &&
        htCheckActEnd(BOSS07(objw)->sfx_king)) {
        if (BOSS07(objw)->n_mot == 4)
            BOSS07(objw)->n_mot = 7;
        else
            BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (--BOSS07(objw)->time_beam_attack == -1)
        objw->bun0++;
    if (BOSS07(objw)->cam_time_rt_rot == 0)
        BOSS07(objw)->cam_set = htCheckKloRtMuki(objw, 3, BOSS07(objw)->cam_pre_klo_spd);
    else
        BOSS07(objw)->cam_time_rt_rot--;
    htHitCheckBeamKlonoa(objw);
    htHitCheckBeamFortressBalloon(objw);
    htHitCheckB(objw);
    total = 0;
    for (i = 0; i < 4; i++)
        total += BOSS07(objw)->beam[i].dmg;
    if (total == 0) {
        if (BOSS07(objw)->f_last_attack == 1)
            objw->bun0 = 26;
        else
            objw->bun0 = 16;
    }
    if (BOSS07(objw)->n_mot != 7 && htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot = 7;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
}

static void htBoss07AttackBeamEndInit(OBJWORK *objw) {
    s32 i;

    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    for (i = 0; i < 4; i++)
        htSetBeamMode(objw, i, 12);
    BOSS07(objw)->n_mot = 8;
    SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    objw->bun0++;
}

static void htBoss07AttackBeamEnd1(OBJWORK *objw) {
    s32 count;
    s32 i;

    htBoss07Sub2(objw, 0);
    htBoss07Sub2(objw, 1);
    htBoss07Sub2(objw, 2);
    htBoss07Sub2(objw, 3);
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    if (BOSS07(objw)->len_beamA1 > BOSS07(objw)->len_beamA)
        BOSS07(objw)->len_beamA1 -= 2.0f;
    if (BOSS07(objw)->len_beamA2 > BOSS07(objw)->len_beamA)
        BOSS07(objw)->len_beamA2 -= 2.0f;
    if (BOSS07(objw)->len_beamA3 > BOSS07(objw)->len_beamA)
        BOSS07(objw)->len_beamA3 -= 2.0f;
    if (BOSS07(objw)->len_beamB1 > BOSS07(objw)->len_beamB)
        BOSS07(objw)->len_beamB1 -= 2.0f;
    if (BOSS07(objw)->len_beamB2 > BOSS07(objw)->len_beamB)
        BOSS07(objw)->len_beamB2 -= 2.0f;
    if (BOSS07(objw)->len_beamB3 > BOSS07(objw)->len_beamB)
        BOSS07(objw)->len_beamB3 -= 2.0f;
    count = 4;
    for (i = 0; i < 4; i++) {
        if (BOSS07(objw)->beam[i].mode == 14 || BOSS07(objw)->beam[i].mode == 15)
            count--;
    }
    if (count == 0) {
        BOSS07(objw)->beam_on = 0;
        for (i = 0; i < 4; i++)
            htSoundSEKeyOFF(&BOSS07(objw)->se_fort[i]);
        objw->bun1 = 3;
        objw->bun0++;
    }
    if (BOSS07(objw)->n_mot == 8 && htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot = 16;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    }
}

static void htBoss07AttackBeamEnd2(OBJWORK *objw) {
    BOSS07(objw)->beamA_rot[1] = htRotateRot(BOSS07(objw)->beamA_rot[1], BOSS07(objw)->beam_rot_y);
    BOSS07(objw)->beamB_rot[1] = htRotateRot(BOSS07(objw)->beamB_rot[1], BOSS07(objw)->beam_rot_y);
    htBoss07Sub(objw);
}

static void htBoss07AttackBeam2ReadyInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htB7BitSetDel2(BOSS07(objw)->p_bit1);
    htB7BitSetDel2(BOSS07(objw)->p_bit2);
    htDeleteKlonoaMochiBit();
    BOSS07(objw)->f_last_attack = 1;
    objw->reg0 = 300;
    BOSS07(objw)->beam_col[0] = 192;
    BOSS07(objw)->beam_col[1] = 0;
    BOSS07(objw)->beam_col[2] = 0;
    BOSS07(objw)->beam_col[3] = 128;
    BOSS07(objw)->beam[0].dmg = 3;
    BOSS07(objw)->beam[1].dmg = 3;
    BOSS07(objw)->beam_wid_max = 25.0f;
    abSetBossLightA(objw->posi, 1000.0f, objw->reg0);
    htSoundSEKeyOn(0xC80C80DA0E308L, klonoa->posi, 0, &BOSS07(objw)->se_beam2_mode);
    htSoundSEKeyOn(0xC80C805A0E407L, klonoa->posi, 0, &BOSS07(objw)->se_ido2);
    htSoundDelayKeyON(0xC80C804A0E504L, objw->posi, 0, &BOSS07(objw)->voice);
    BOSS07(objw)->fort_scale = 0.0f;
    htSetBeamMode2(objw, 0, 14);
    htSetBeamMode2(objw, 1, 14);
    objw->bun0++;
}

static void htBoss07AttackBeam2Ready(OBJWORK *objw) {
    BOSS07(objw)->sph_col += 0.0033333334f;
    if (BOSS07(objw)->sph_col > 1.0f)
        BOSS07(objw)->sph_col = 1.0f;
    BOSS07(objw)->fort_scale += 0.0058333334f;
    if (BOSS07(objw)->fort_scale > 1.75f)
        BOSS07(objw)->fort_scale = 1.75f;
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss07AttackBeam2ReadyEnd(OBJWORK *objw) {
    BOSS07(objw)->sph_col = 1.0f;
    BOSS07(objw)->fort_scale = 1.75f;
    objw->bun0 = 13;
    htSoundSEKeyOFF(&BOSS07(objw)->se_beam2_mode);
    htSoundSEKeyOFF(&BOSS07(objw)->se_ido2);
}

static void htKingHitCheck(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *teki;

    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 40.0f;
    if (BOSS07(objw)->hit_damage < BOSS07(objw)->hit_max) {
        teki = htHitCheckBalloonCmn4(pos, 60.0f);
        if (teki != NULL && htSetBitBalloonAttack(teki))
            objw->bun1 = 17;
    }
}

static void htBoss07KingInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *mochifuku;
    s32 i;

    objw->draw = htDrawBoss07King;
    objw->dreff = NULL;
    htB7BitSetDel(BOSS07(objw)->p_bit1);
    htB7BitSetDel(BOSS07(objw)->p_bit2);
    mochifuku = ((HERO_WORK *)klonoa->work)->mochifuku;
    if (mochifuku != NULL)
        htZakoBalloonBitDead(mochifuku);
    BOSS07(objw)->king_atk_hit_beam_cnt = 0;
    objw->posi[0] = 0.0f;
    objw->posi[1] = 30.0f;
    objw->posi[2] = 0.0f;
    sceVu0CopyVector(BOSS07(objw)->pos_obi1, objw->posi);
    sceVu0CopyVector(BOSS07(objw)->pos_obi2, objw->posi);
    BOSS07(objw)->beam_on = 0;
    for (i = 0; i < 4; i++)
        htSoundSEKeyOFF(&BOSS07(objw)->se_fort[i]);
    BOSS07(objw)->king_atk_wait_para = 4;
    SetActIp(BOSS07(objw)->sfx_king, 16);
    objw->bun0++;
}

static void htBoss07KingStartInit(OBJWORK *objw) {
    BOSS07(objw)->king_atk_wait = 300;
    objw->bun1 = 5;
    objw->bun0++;
}

static void htBoss07KingStart(OBJWORK *objw) {
    BOSS07(objw)->cam_set = 8;
    objw->bun0++;
}

static void htBoss07Main2Init(OBJWORK *objw) {
    BOSS07(objw)->p_bit1 = htB7BitSet(objw, objw->posi, 0, NULL);
    BOSS07(objw)->p_bit2 = htB7BitSet(objw, objw->posi, 1, BOSS07(objw)->p_bit1);
    objw->bun0++;
}

static void htBoss07Main2(OBJWORK *objw) {
    htBoss07Sub(objw);
    htKingBitAttack(objw);
    htKingHitCheck(objw);
}

static void htBoss07Main2AInit(OBJWORK *objw) {
    htB7BitSetDel(BOSS07(objw)->p_bit1);
    htB7BitSetDel(BOSS07(objw)->p_bit2);
    objw->reg0 = BOSS07(objw)->time_bit_atk_wait - 30;
    if (objw->reg0 < 30)
        objw->reg0 = 30;
    BOSS07(objw)->time_beam_attack = BOSS07(objw)->time_beam_attack_def;
    objw->bun0++;
}

static void htBoss07Main2A(OBJWORK *objw) {
    htBoss07Sub(objw);
    htKingHitCheck(objw);
    if (--BOSS07(objw)->time_beam_attack == -1)
        objw->bun0 = 22;
}

static void htBoss07ExplosionInit(OBJWORK *objw) {
    s32 i;

    htB7BitSetDel2(BOSS07(objw)->p_bit1);
    htB7BitSetDel2(BOSS07(objw)->p_bit2);
    BOSS07(objw)->p_bit1 = NULL;
    BOSS07(objw)->p_bit2 = NULL;
    htDeleteHtKingAttack();
    htDeleteHtItem();
    BOSS07(objw)->beam_on = 0;
    for (i = 0; i < 4; i++)
        htSoundSEKeyOFF(&BOSS07(objw)->se_fort[i]);
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 1500.0f, objw->reg0);
    objw->bun0++;
    if (GameGbl.kloLife[0])
        ht_g_boss->f_clear = 1;
}

static void htBoss07ExplosionBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0 && GameGbl.kloLife[0]) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss07Explosion(OBJWORK *objw) {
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
            kzVisionClearOn();
            ht_g_boss->f_meter = 0;
        }
    }
}

static void htBoss07Explosion2(OBJWORK *objw) {
    if (objw->reg0 == 120)
        hSndFadeOutAll(120);
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htBoss07ExplosionEndInit(OBJWORK *objw) {
    BOSS07(objw)->klo_rt_carry = 0;
    BOSS07(objw)->klo_rt_carry_def = 0;
    BOSS07(objw)->bg_asiba->rot[1] = 0.0f;
    htBG27SetRotYDef(BOSS07(objw)->bg_asiba);
    if (ht_g_boss->f_momet == 1)
        kzGenjuRetrySelectOn();
    else
        OkSetSwitchFlag(4, 0);
    objw->draw = NULL;
    objw->dreff = NULL;
    objw->bun0++;
}

static void htBoss07ExplosionEnd(OBJWORK *objw) {
}

static void htBoss07Null(OBJWORK *objw) {
}

void htBoss07(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa;

    htBossBeamPos(objw);
    ObjBoss07Tbl[objw->bun0](objw);
    klonoa = GameGbl.klonoa;
    if (((HERO_WORK *)klonoa->work)->yuka_hit != 0) {
        MichiMove(&klonoa->rtw, BOSS07(objw)->klo_rt_carry);
        MichiPosi(&klonoa->rtw, pos);
        klonoa->posi[0] = pos[0];
        klonoa->posi[2] = pos[2];
    }
    htBG27SetRotY(BOSS07(objw)->bg_asiba, BOSS07(objw)->klo_rt_carry, BOSS07(objw)->rt_max);
    htCamControl7(objw, BOSS07(objw)->klo_rt_carry);
    htCheckCarryRot(objw);
    BOSS07(objw)->fort_clut_st = htRotateRot(BOSS07(objw)->fort_clut_st, 0.1570796f);
    BOSS07(objw)->fort_clut = (sinf(BOSS07(objw)->fort_clut_st) + 1.0f) * 0.5f;
    htSetDamageParaNow(ht_g_boss, BOSS07(objw)->hit_damage);
}

static void htBoss07SubObiFadeOutInit(OBJWORK *objw) {
    objw->bun1++;
}

static void htBoss07SubObiFadeOut(OBJWORK *objw) {
    s32 i;

    if (--BOSS07(objw)->alp_obi == -1) {
        BOSS07(objw)->alp_obi = 0;
        BOSS07(objw)->beam_on = 1;
        for (i = 0; i < 4; i++)
            htSoundSEKeyOn(0x6406403A0E405L, objw->posi, 0, &BOSS07(objw)->se_fort[i]);
        objw->bun0++;
    }
}

static void htBoss07SubObiFadeInInit(OBJWORK *objw) {
    objw->bun1++;
}

static void htBoss07SubObiFadeIn(OBJWORK *objw) {
    if (++BOSS07(objw)->alp_obi == 129) {
        BOSS07(objw)->alp_obi = 128;
        objw->bun0 = 5;
    }
}

static void htBoss07SubKingWait00(OBJWORK *objw) {
    BOSS07(objw)->king_atk_wait = BOSS07(objw)->king_atk_wait_para + (htGetRand() & 0x1F);
    objw->bun1++;
}

static void htBoss07SubKingWait01(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 target = htRotY2TargetSetMuki(objw, klonoa->posi);

    objw->rot[1] = htReviseRot(objw->rot[1], target, 0.049087375f);
    if (--BOSS07(objw)->king_atk_wait == -1)
        objw->bun1 = 13;
}

static void htBoss07SubKingWait02(OBJWORK *objw) {
}

static void htBoss07SubKingWait03(OBJWORK *objw) {
}

static void htBoss07SubKingBitAttack00(OBJWORK *objw) {
}

static void htBoss07SubKingBitAttack01(OBJWORK *objw) {
}

static void htBoss07SubKingBitAttack02(OBJWORK *objw) {
}

static void htBoss07SubKingBitAttack03(OBJWORK *objw) {
}

static void htBoss07SubKingBeamAttack00(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    BOSS07(objw)->n_mot = 13;
    SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    sceVu0CopyVector(BOSS07(objw)->beam_tar, klonoa->posi);
    objw->bun1++;
}

static void htBoss07SubKingBeamAttack01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        objw->bun1++;
        objw->reg4 = 90;
        htSetKingAttackBeam3(objw->posi, BOSS07(objw)->beam_tar, 400.0f, 20.0f);
        htSoundDelayKeyON(0xC80C804A0E504L, objw->posi, 0, &BOSS07(objw)->voice);
    }
}

static void htBoss07SubKingBeamAttack02(OBJWORK *objw) {
    if (objw->reg4-- == 0) {
        BOSS07(objw)->n_mot++;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBoss07SubKingBeamAttack03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot = 16;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        objw->bun1 = 5;
    }
}

static void htBoss07SubKingHit00(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    BOSS07(objw)->king_atk_hit_beam_cnt++;
    BOSS07(objw)->king_atk_hit_beam_cnt &= 1;
    if (BOSS07(objw)->king_atk_hit_beam_cnt == 0) {
        sceVu0CopyVector(BOSS07(objw)->beam_tar, klonoa->posi);
        htSetKingAttackBeam3(objw->posi, BOSS07(objw)->beam_tar, 400.0f, 20.0f);
        htSoundDelayKeyON(0xC80C804A0E504L, objw->posi, 0, &BOSS07(objw)->voice);
    }
    BOSS07(objw)->hit_damage++;
    abSetBosshitA(objw->posi);
    BOSS07(objw)->n_mot = 10;
    SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
    htSoundSEKeyOn(0xC80C804A0E402L, objw->posi, 0, NULL);
    objw->bun1++;
}

static void htBoss07SubKingHit01(OBJWORK *objw) {
    if (htCheckActEnd(BOSS07(objw)->sfx_king)) {
        BOSS07(objw)->n_mot = 16;
        SetActIp(BOSS07(objw)->sfx_king, BOSS07(objw)->n_mot);
        if (BOSS07(objw)->hit_damage >= BOSS07(objw)->hit_max) {
            objw->bun0 = 26;
            objw->bun1 = 0;
        } else {
            objw->bun1 = 5;
        }
    }
}

static void htBoss07SubKingHit02(OBJWORK *objw) {
}

static void htBoss07SubKingHit03(OBJWORK *objw) {
}

static void htBoss07SubNull(OBJWORK *objw) {
}

static void htBoss07Sub(OBJWORK *objw) {
    ObjBoss07SubTbl[objw->bun1](objw);
}

static void htBoss07Sub2BeamFadeInInit(OBJWORK *objw, s32 n) {
    if (BOSS07(objw)->beam[n].dmg == 0)
        htSetBeamMode(objw, n, 15);
    else
        BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamFadeIn1(OBJWORK *objw, s32 n) {
    if (BOSS07(objw)->beam[n].len > 400.0f)
        BOSS07(objw)->beam[n].mode++;
    else
        BOSS07(objw)->beam[n].len += 5.0f;
}

static void htBoss07Sub2BeamFadeIn2(OBJWORK *objw, s32 n) {
    if (BOSS07(objw)->beam[n].wid > BOSS07(objw)->beam_wid_max)
        BOSS07(objw)->beam[n].mode++;
    else
        BOSS07(objw)->beam[n].wid += 1.0f;
}

static void htBoss07Sub2BeamFadeIn3(OBJWORK *objw, s32 n) {
    BOSS07(objw)->beam[n].hit = 1;
    BOSS07(objw)->beam[n].f_down = 0;
    htSoundSEKeyOFF(&BOSS07(objw)->se_fort[n]);
    BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamAttack(OBJWORK *objw, s32 n) {
}

static void htBoss07Sub2BeamDownInit(OBJWORK *objw, s32 n) {
    BOSS07(objw)->beam[n].hit = 0;
    BOSS07(objw)->beam[n].f_down = 1;
    htSoundSEKeyOn(0x6406403A0E405L, objw->posi, 0, &BOSS07(objw)->se_fort[n]);
    BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamDown1(OBJWORK *objw, s32 n) {
    s32 count = 2;

    if (BOSS07(objw)->beam[n].len > 10.0f)
        BOSS07(objw)->beam[n].len -= 5.0f;
    else
        count--;
    if (BOSS07(objw)->beam[n].wid > 1.0f)
        BOSS07(objw)->beam[n].wid -= 1.0f;
    else
        count--;
    if (count == 0) {
        BOSS07(objw)->beam[n].time_down = BOSS07(objw)->time_beam_down;
        BOSS07(objw)->beam[n].mode++;
    }
}

static void htBoss07Sub2BeamDown2(OBJWORK *objw, s32 n) {
    if (--BOSS07(objw)->beam[n].time_down == -1)
        BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamDown3(OBJWORK *objw, s32 n) {
    BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamDown4(OBJWORK *objw, s32 n) {
    s32 count = 2;

    if (BOSS07(objw)->beam[n].len < 400.0f)
        BOSS07(objw)->beam[n].len += 5.0f;
    else
        count--;
    if (BOSS07(objw)->beam[n].wid < BOSS07(objw)->beam_wid_max)
        BOSS07(objw)->beam[n].wid += 1.0f;
    else
        count--;
    if (count == 0) {
        BOSS07(objw)->beam[n].hit = 1;
        BOSS07(objw)->beam[n].f_down = 0;
        htSoundSEKeyOFF(&BOSS07(objw)->se_fort[n]);
        BOSS07(objw)->beam[n].mode++;
    }
}

static void htBoss07Sub2BeamDownEnd(OBJWORK *objw, s32 n) {
    htSetBeamMode(objw, n, 1);
}

static void htBoss07Sub2BeamFadeOut1(OBJWORK *objw, s32 n) {
    if (BOSS07(objw)->beam[n].len > 5.0f)
        BOSS07(objw)->beam[n].len -= 8.0f;
    else
        BOSS07(objw)->beam[n].mode++;
}

static void htBoss07Sub2BeamFadeOut2(OBJWORK *objw, s32 n) {
    if (BOSS07(objw)->beam[n].wid > 1.0f) {
        BOSS07(objw)->beam[n].wid -= 3.0f;
    } else {
        BOSS07(objw)->beam[n].hit = 0;
        BOSS07(objw)->beam[n].mode++;
    }
}

static void htBoss07Sub2BeamFadeOutEnd(OBJWORK *objw, s32 n) {
}

static void htBoss07Sub2BeamBroken(OBJWORK *objw, s32 n) {
}

static void htBoss07Sub2Null(OBJWORK *objw, s32 n) {
}

static void htBoss07Sub2(OBJWORK *objw, s32 n) {
    ObjBoss07Sub2Tbl[BOSS07(objw)->beam[n].mode](objw, n);
}

void htBoss07SetAttack(OBJWORK *objw, s32 n) {
    objw->bun0 = 9;
}

void (*ObjBoss07Tbl[])(OBJWORK *) = {
    htBoss07Null,
    htBoss07PuppetWaitInit,
    htBoss07PuppetWait,
    htBoss07PuppetWait2,
    htBoss07Init,
    htBoss07MainInit,
    htBoss07MotionNext,
    htBoss07MainWait,
    htBoss07Main,
    htBoss07AttackBeamInit,
    htBoss07AttackBeamReady,
    htBoss07AttackBeamReadyEnd,
    htBoss07AttackBeam,
    htBoss07AttackBeamEndInit,
    htBoss07AttackBeamEnd1,
    htBoss07AttackBeamEnd2,
    htBoss07AttackBeam2ReadyInit,
    htBoss07AttackBeam2Ready,
    htBoss07AttackBeam2ReadyEnd,
    htBoss07KingInit,
    htBoss07KingStartInit,
    htBoss07KingStart,
    htBoss07Main2Init,
    htBoss07Main2,
    htBoss07Main2AInit,
    htBoss07Main2A,
    htBoss07ExplosionInit,
    htBoss07ExplosionBefore,
    htBoss07Explosion,
    htBoss07Explosion2,
    htBoss07ExplosionEndInit,
    htBoss07ExplosionEnd
};

void (*ObjBoss07SubTbl[])(OBJWORK *) = {
    htBoss07SubNull,
    htBoss07SubObiFadeOutInit,
    htBoss07SubObiFadeOut,
    htBoss07SubObiFadeInInit,
    htBoss07SubObiFadeIn,
    htBoss07SubKingWait00,
    htBoss07SubKingWait01,
    htBoss07SubKingWait02,
    htBoss07SubKingWait03,
    htBoss07SubKingBitAttack00,
    htBoss07SubKingBitAttack01,
    htBoss07SubKingBitAttack02,
    htBoss07SubKingBitAttack03,
    htBoss07SubKingBeamAttack00,
    htBoss07SubKingBeamAttack01,
    htBoss07SubKingBeamAttack02,
    htBoss07SubKingBeamAttack03,
    htBoss07SubKingHit00,
    htBoss07SubKingHit01,
    htBoss07SubKingHit02,
    htBoss07SubKingHit03
};

void (*ObjBoss07Sub2Tbl[])(OBJWORK *, s32) = {
    htBoss07Sub2Null,
    htBoss07Sub2BeamFadeInInit,
    htBoss07Sub2BeamFadeIn1,
    htBoss07Sub2BeamFadeIn2,
    htBoss07Sub2BeamFadeIn3,
    htBoss07Sub2BeamAttack,
    htBoss07Sub2BeamDownInit,
    htBoss07Sub2BeamDown1,
    htBoss07Sub2BeamDown2,
    htBoss07Sub2BeamDown3,
    htBoss07Sub2BeamDown4,
    htBoss07Sub2BeamDownEnd,
    htBoss07Sub2BeamFadeOut1,
    htBoss07Sub2BeamFadeOut2,
    htBoss07Sub2BeamFadeOutEnd,
    htBoss07Sub2BeamBroken
};
