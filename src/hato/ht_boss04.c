#include "ht_bcommon.h"
#include "harada/hr_mapdr.h"
#include "harada/hr_pall.h"
#include "hoshino/h_sound.h"
#include "nakano/light.h"
#include "nakano/route.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "taka/tk_effect.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"
#include <math.h>

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
    s32 f_momet;
    u8 pad40[4];
    s32 f_clear;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjBoss04Tbl[])(OBJWORK *);
extern void (*ObjBoss04SubTbl[])(OBJWORK *);
extern void (*ObjBoss04Sub2Tbl[])(OBJWORK *);
extern void (*ObjBoostRingTbl[])(OBJWORK *);
extern void (*ObjAttackNutTbl[])(OBJWORK *);
extern void (*ObjAttackIceTbl[])(OBJWORK *);

extern void abDeleteKiryuA(void);
extern void abDeleteShabonA(OBJWORK *objw);
extern s32 abGetTexIndex(s32 id);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern OBJWORK *abSetBossLightA(sceVu0FVECTOR pos, f32 scale, s32 time);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void abSetExplosion(s32 exp_id, sceVu0FVECTOR pos);
extern void abSetKiryuA(void);
extern OBJWORK *abSetShabonA(sceVu0FVECTOR pos, sceVu0FVECTOR scale);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void func_00128F08(void);
extern void func_002FCB60(s32 effect);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern f32 htCalcHeightInter2SpdY(f32 start, f32 end, f32 g, s32 count);
extern s32 htCalcInterPoint2RouteByY2(f32 v0, f32 gg, f32 yy1, f32 yy0);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale,
                                    s32 life, f32 spdxz);
extern void htCamControl3(OBJWORK *objw, s32 no, s32 *current);
extern s32 htDeleteHtItem(void);
extern s32 htDeleteZakoCmn(void);
extern s32 *htGetWorkMem(s32 size);
extern void htHeartMoveForStage24(f32 len);
extern s32 htHitCheckBalloonCmn3(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckKlonoaMe2(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckKlonoaMe3(sceVu0FVECTOR pos, sceVu0FVECTOR size);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern OBJWORK *htSetBoardMyuPa(OBJWORK *boss);
extern void htSetDamagePara(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSetItemCoinRoute24(f32 dz1, f32 dz2);
extern void htSetItemHeart2(sceVu0FVECTOR pos);
extern void htSoundDelayKeyON(s64 sound, sceVu0FVECTOR pos, s32 reserve, htDelaySetData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htSoundSEVolDirect(s32 id, f32 vol);
extern s32 kzCheckGenju(void);
extern void kzGenjuRetrySelectOn(void);
extern void kzVisionClearOn(void);
extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern void TkRemoveEffect(s32 effect);

// Partial retail work layout. The distance limits are at +0xE4/+0xE8, and the
// delayed voice parameters at +0x1A0 extend past the end of the demo structure.
typedef struct {
    SFXOBJ *sfx_egg;
    SFXOBJ *sfx_eggb;
    SFXOBJ *sfx_papo;
    SFXOBJ *sfx_now;
    SFXOBJ *sfx_nuts;
    u8 pad14[4];
    s32 egg_tex;
    s32 f_bmyu_go;
    sceVu0FVECTOR dpos;
    sceVu0FVECTOR rpos;
    sceVu0FVECTOR acc;
    sceVu0FVECTOR nuts_pos;
    sceVu0FVECTOR nuts_dpos;
    sceVu0FVECTOR eggb_dpos;
    s32 hit_damage;
    s32 hit_max;
    s32 hit_2nd;
    s32 hit_dir;
    s32 rt_max;
    s32 rt_spd;
    s32 rt_acc;
    s32 rt_brake;
    s32 n_mot;
    s32 pre_mot;
    s32 f_loop;
    s32 f_atk_wait;
    s32 cam_now;
    s32 cam_set;
    s32 klo_kasoku_lvl;
    s32 f_loop_eff;
    s32 f_ring;
    s32 f_nuts;
    s32 tex_ice;
    s32 ice_aa;
    f32 fall_g;
    f32 egg_scale;
    f32 egg_hit_range;
    f32 klo_fix_dis;
    f32 pol_hit_range;
    f32 klo_dis_near;
    f32 klo_dis_far;
    u8 padEC[4];
    f32 acc_z_def1;
    f32 acc_z_def2;
    f32 acc_z_def3;
    f32 acc_z_def4;
    f32 b_offset;
    f32 nut_len;
    f32 atk_wait;
    f32 f_ice_scr;
    f32 weak_clut;
    f32 weak_clut_st;
    f32 ring_line2_int1;
    f32 ring_line2_int2;
    u8 pad120[0xC];
    s32 deb_time;
    s32 deb_num;
    u8 pad134[0xC];
    f32 klo_kasoku[4];
    f32 klo_km_time[4];
    htSndData se_glide;
    htSndData se_klo_glide;
    htDelaySetData voice;
} htBoss04Data;

#define BOSS04(objw) ((htBoss04Data *)(objw)->work)
#define HERO(objw) ((HERO_WORK *)(objw)->work)

static void htDeleteHtObject(void);
static void htBoss04Sub(OBJWORK *objw);
static void htBoss04Sub2(OBJWORK *objw);
static s32 htSetBoostRing(OBJWORK *boss, s32 flg, s32 max, s32 time, f32 offset, s32 f_up);
static s32 htSetAttackNut(OBJWORK *boss, s32 flg, s32 max, s32 time, f32 offset, s32 f_jmp);
static s32 htSetAttackIce(OBJWORK *boss, f32 offset, s32 *exist);

// The two transforms in htVpoMatSet follow the target vector.
typedef struct {
    sceVu0FVECTOR tar;
    sceVu0FMATRIX mat;
    sceVu0FMATRIX mat2;
    VPOINFO *vpo;
    VPOINFO *vpok1;
    VPOINFO *vpok2;
    u8 pad9C[4];
    f32 sck1;
    f32 sck2;
} htBoss04NutsData;

#define NUTS(objw) ((htBoss04NutsData *)(objw)->work)

// The renderer in ht_bdraw.c takes the grid at the start of each icicle block.
typedef struct {
    f32 height[30][8];
    s32 x_max, y_max;
    f32 width, depth;
} htIceGrid;

typedef struct {
    htIceGrid grid;
    s32 exist[8];
} htIcicleData;

extern void func_0012E030(sceVu0FVECTOR center, s32 tex, htIceGrid *grid, s32 mode,
                          sceVu0IVECTOR color, f32 scale, f32 angle);

static void htKloKasokuOff(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->kasokuLvL = 0;
    HERO(klonoa)->kasokuMTime = 0.0f;
    abDeleteKiryuA();
}

static void htKloKasokuDown(OBJWORK *objw, OBJWORK *boss) {
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 n;

    if (HERO(klonoa)->kasokuLvL != 0) {
        HERO(klonoa)->kasokuLvL--;
        n = HERO(klonoa)->kasokuLvL;
        HERO(klonoa)->kasokuMTime = BOSS04(boss)->klo_km_time[n];
        if (HERO(klonoa)->kasokuLvL < 2)
            abDeleteKiryuA();
    }
}

void htBoss04KlonoaControlInit(OBJWORK *boss) {
    OBJWORK *klonoa = GameGbl.klonoa;
    HERO_WORK *herow = HERO(klonoa);
    s32 n;

    herow->kasokuLvL++;
    if (herow->kasokuLvL > 3)
        herow->kasokuLvL = 3;
    n = HERO(klonoa)->kasokuLvL;
    HERO(klonoa)->kasokuMTime = BOSS04(boss)->klo_km_time[n];
    if (HERO(klonoa)->kasokuLvL >= 2)
        abSetKiryuA();
}

void htBoss04KlonoaControlMain(sceVu0FVECTOR kspd) {
    OBJWORK *boss;
    HERO_WORK *herow;
    s32 n;
    s32 num = 0;

    boss = OkGetOBJWORKD(7, 10, num, &num);
    if (boss == NULL)
        return;
    herow = HERO(GameGbl.klonoa);
    if (herow->kasokuMTime > 0.0f) {
        n = herow->kasokuLvL;
        if (n != 0)
            kspd[2] += BOSS04(boss)->klo_kasoku[n];
        herow->kasokuMTime--;
    } else if (herow->kasokuLvL > 0) {
        herow->kasokuLvL--;
        abDeleteKiryuA();
        n = herow->kasokuLvL;
        if (n != 0)
            herow->kasokuMTime = 30.0f;
    }
}

static f32 htCalcPointScale(sceVu0FVECTOR opos, sceVu0FVECTOR tpos, sceVu0FVECTOR dpos,
                            sceVu0FVECTOR rpos, f32 border) {
    f32 tt;
    f32 scale;
    OBJWORK *klonoa = GameGbl.klonoa;

    tt = opos[2] - klonoa->posi[2];
    dpos[0] = opos[0] + tpos[0] - rpos[0];
    dpos[1] = opos[1] + tpos[1] - rpos[1];
    if (tt > border) {
        dpos[2] = klonoa->posi[2] + tpos[2] - rpos[2] + border;
        tt -= border;
        if (tt < 7000.0f)
            scale = 1.0f - tt / 10000.0f;
        else
            scale = 0.3f;
    } else {
        scale = 1.0f;
        dpos[2] = opos[2] + tpos[2] - rpos[2];
    }
    return scale;
}

static void htBoss04SetBoostRingHard(OBJWORK *objw) {
    s32 i, ring, flg, n, up, nut_st, f_jmp;
    s32 exist[5];
    f32 inter;

    flg = 0;
    ring = htGetRand() % 5;
    f_jmp = htGetRand() % 2;
    inter = BOSS04(objw)->ring_line2_int2;
    htSetBoostRing(objw, ring, 5, 800, -inter * 0.5f + inter * flg, f_jmp);
    flg = (flg + 1) & 1;
    nut_st = ring;
    n = 1;
    if (ring - 1 >= 0) {
        nut_st = ring - 1;
        n++;
    }
    if (ring + 1 < 5)
        n++;
    up = nut_st + htGetRand() % n;
    for (i = 0; i < 5; i++) {
        exist[i] = 0;
        if (i == up)
            exist[i] = 1;
        else
            exist[i] = 2;
    }
    htSetAttackIce(objw, -inter * 0.5f + inter * flg, exist);
}

static void htBoss04SetBoostRingHard2(OBJWORK *objw) {
    s32 i, ring, nut_st, flg, n;
    s32 exist[5];
    f32 inter;

    flg = 1;
    ring = htGetRand() % 5;
    inter = BOSS04(objw)->ring_line2_int1;
    htSetBoostRing(objw, ring, 5, 800, -inter * 0.5f + inter * flg, 0);
    flg = (flg + 1) & 1;
    nut_st = ring;
    n = 1;
    if (ring - 1 >= 0) {
        nut_st = ring - 1;
        n++;
    }
    if (ring + 1 < 5)
        n++;
    for (i = 0; i < 5; i++)
        exist[i] = 0;

    switch (htGetRand() % 3) {
        case 0:
            for (i = nut_st; i < nut_st + n; i++)
                exist[i] = 1;
            break;
        case 1:
            exist[ring] = 2;
            break;
        case 2:
            for (i = nut_st; i < nut_st + n; i++) {
                if (i == ring)
                    exist[i] = 2;
                else
                    exist[i] = 1;
            }
            break;
    }
    htSetAttackIce(objw, -inter * 0.5f + inter * flg, exist);
}

static void htBoss04SetBoostRingEasy(OBJWORK *objw) {
    s32 i, ring, nut, f_up;
    s32 exist[5];

    for (i = 0; i < 5; i++)
        exist[i] = 0;
    ring = htGetRand() % 5;
    f_up = htGetRand() % 2;
    htSetBoostRing(objw, ring, 5, 800, 0.0f, f_up);
    nut = ring - 1;
    if (nut >= 0)
        exist[nut] = 2;
    nut = ring + 1;
    if (nut < 5)
        exist[nut] = 2;
    htSetAttackIce(objw, 0.0f, exist);
}

static void htBoss04SetNutsHard(OBJWORK *objw) {
    s32 i;
    s32 nut[5];
    s32 chk = 0;

    for (i = 0; i < 5; i++) {
        nut[i] = htGetRand() % 2;
        chk += nut[i];
    }
    if (chk == 0 || chk == 5) {
        i = htGetRand() % 5;
        nut[i] = (nut[i] + 1) & 1;
    }
    for (i = 0; i < 5; i++)
        htSetAttackNut(objw, i, 5, 800, -250.0f + 500.0f * nut[i], 0);
}

static void htBoss04SetNutsEasy(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 i;
    s32 chk;
    s32 flg = htGetRand() % 5;

    for (i = 0; i < 5; i++) {
        if (i == flg) {
            if (HERO(klonoa)->kasokuLvL < 2)
                chk = htGetRand() % 2;
            else
                chk = 0;
            if (chk)
                htSetAttackNut(objw, i, 5, 800, 0.0f, 1);
        } else {
            htSetAttackNut(objw, i, 5, 800, 0.0f, 0);
        }
    }
}

static void htHitCheckKlonoaBoss04(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR size;
    s32 hit = 0;

    size[0] = 350.0f;
    size[1] = 800.0f;
    size[2] = 800.0f;
    pos[0] = -300.0f;
    pos[1] = objw->posi[1];
    pos[2] = objw->posi[2];
    if (htHitCheckKlonoaMe3(pos, size)) {
        BOSS04(objw)->hit_dir = 2;
        objw->bun0 = 20;
        hit = 1;
    }
    if (!hit) {
        pos[0] = 300.0f;
        pos[1] = objw->posi[1];
        pos[2] = objw->posi[2];
        // Unlike the left hit, this one does not suppress the centre test.
        if (htHitCheckKlonoaMe3(pos, size)) {
            BOSS04(objw)->hit_dir = 3;
            objw->bun0 = 20;
        }
    }
    if (!hit) {
        pos[0] = 0.0f;
        pos[1] = objw->posi[1];
        pos[2] = objw->posi[2];
        if (htHitCheckKlonoaMe3(pos, size)) {
            BOSS04(objw)->hit_dir = 1;
            objw->bun0 = 20;
        }
    }
}

static void htHitCheckKlonoa2Boss04(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
    s32 hit = 0;
    f32 range = BOSS04(objw)->pol_hit_range;

    sceVu0CopyVector(pos, objw->posi);
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    if (!hit) {
        pos[0] = 200.0f;
        if (htHitCheckBalloonCmn3(pos, range)) {
            BOSS04(objw)->hit_dir = 3;
            objw->bun0 = 23;
            hit = 1;
        }
    }
    if (!hit) {
        pos[0] = -200.0f;
        if (htHitCheckBalloonCmn3(pos, range)) {
            BOSS04(objw)->hit_dir = 2;
            objw->bun0 = 23;
            hit = 1;
        }
    }
}

void htSetBoss04(void) {
    OBJWORK *objw = htGetObjworkMem(0x400);

    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 10;
    objw->bun0 = 1;
    objw->prty = 1;
    ht_g_boss->f_momet = kzCheckGenju();
    objw->rtw.rtp = GetMichiAdrs(0);
    BOSS04(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    MichiPosi(&objw->rtw, objw->posi);

    BOSS04(objw)->sfx_egg = GetSfxObjectData(914);
    SetObjClipFlag(BOSS04(objw)->sfx_egg, 0);
    SetActIp(BOSS04(objw)->sfx_egg, 1);
    BOSS04(objw)->sfx_papo = GetSfxObjectData(915);
    SetObjClipFlag(BOSS04(objw)->sfx_papo, 0);
    SetActIp(BOSS04(objw)->sfx_papo, 1);
    BOSS04(objw)->sfx_nuts = GetSfxObjectData(916);
    SetObjClipFlag(BOSS04(objw)->sfx_nuts, 0);
    SetActIp(BOSS04(objw)->sfx_nuts, 2);
    BOSS04(objw)->sfx_eggb = GetSfxObjectData(918);
    SetObjClipFlag(BOSS04(objw)->sfx_eggb, 0);
    SetActIp(BOSS04(objw)->sfx_eggb, 1);
    BOSS04(objw)->tex_ice = abGetTexIndex(135);
    htDeleteZakoCmn();

    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BOSS04(objw)->egg_hit_range = 80.0f;
    BOSS04(objw)->egg_scale = 1.0f;
    BOSS04(objw)->klo_fix_dis = 3000.0f;
    BOSS04(objw)->klo_dis_near = 3000.0f;
    BOSS04(objw)->klo_dis_far = 4000.0f;
    BOSS04(objw)->acc_z_def1 = 0.0625f;
    BOSS04(objw)->acc_z_def2 = -0.25f;
    BOSS04(objw)->acc_z_def3 = -0.75f;
    BOSS04(objw)->b_offset = 0.0f;
    BOSS04(objw)->nut_len = 1600.0f;
    BOSS04(objw)->fall_g = 0.5f;
    BOSS04(objw)->weak_clut_st = 0.0f;
    BOSS04(objw)->weak_clut = 0.0f;
    BOSS04(objw)->ring_line2_int1 = 800.0f;
    BOSS04(objw)->ring_line2_int2 = 1000.0f;
    BOSS04(objw)->rpos[0] = 0.0f;
    BOSS04(objw)->rpos[1] = 300.0f;
    BOSS04(objw)->rpos[2] = 0.0f;
    objw->bun1 = 2;
    objw->reg0 = 0;
    BOSS04(objw)->voice.count = 4;
    BOSS04(objw)->voice.inter = 6;
    BOSS04(objw)->voice.d_pitch = 400;
    BOSS04(objw)->voice.d_vol = -0.0125f;
    BOSS04(objw)->hit_damage = 0;
    BOSS04(objw)->hit_2nd = 3;
    BOSS04(objw)->hit_max = 8;
    htRestartBossLoad(objw, &BOSS04(objw)->hit_damage);
    TkRemoveEffect(25);
}

static void htDrawBoss04Egg(OBJWORK *objw) {
    BOSS04(objw)->egg_tex = BOSS04(objw)->hit_damage < 4 ? BOSS04(objw)->hit_damage : 3;
    SetSfxVariationGms(BOSS04(objw)->sfx_now, BOSS04(objw)->egg_tex);
    SetSfxVariationClut(BOSS04(objw)->sfx_now, 0, 1, BOSS04(objw)->weak_clut);
    htDrawModel2(objw, BOSS04(objw)->sfx_now, BOSS04(objw)->dpos, objw->rot, BOSS04(objw)->egg_scale, 2);
}

static void htDrawBoss04EggBroken(OBJWORK *objw) {
    htDrawModel2(objw, BOSS04(objw)->sfx_now, BOSS04(objw)->dpos, objw->rot, BOSS04(objw)->egg_scale, 1);
    htDrawModel2(objw, BOSS04(objw)->sfx_eggb, BOSS04(objw)->eggb_dpos, objw->rot, 1.0f, 1);
}

static void htDrawBoss04Polonte(OBJWORK *objw) {
    SetSfxVariationClut(BOSS04(objw)->sfx_now, 0, 1, BOSS04(objw)->weak_clut);
    htDrawModel2(objw, BOSS04(objw)->sfx_now, BOSS04(objw)->dpos, objw->rot, BOSS04(objw)->egg_scale, 1);
}

static void htDrawEffBoss04(OBJWORK *objw) {
    abSetShadow(BOSS04(objw)->dpos, BOSS04(objw)->sfx_now);
}

static void htBoss04PuppetWaitInit(OBJWORK *objw) {
    HERO(GameGbl.klonoa)->gimm_flag |= 0x2000;
    objw->bun0++;
}

static void htBoss04PuppetWait(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htBoss04Init(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->gimm_flag |= 0x2000;
    htSetDamagePara(ht_g_boss, BOSS04(objw)->hit_damage, BOSS04(objw)->hit_max, BOSS04(objw)->hit_2nd);
    hrRestartBossSave(objw, BOSS04(objw)->hit_damage);
    objw->posi[2] = klonoa->posi[2] + 2000.0f;
    objw->spd[2] = 10.0f;
    BOSS04(objw)->sfx_now = BOSS04(objw)->sfx_egg;
    objw->draw = htDrawBoss04Egg;
    objw->dreff = htDrawEffBoss04;
    objw->bun0++;
}

static void htBoss04StartInit(OBJWORK *objw) {
    OBJWORK *klonoa;

    htSetItemCoinRoute24(500.0f, 500.0f);
    klonoa = GameGbl.klonoa;
    HERO(klonoa)->gimm_flag |= 0x2000;
    objw->spd[1] = 10.0f;
    objw->posi[1] = -2000.0f;
    objw->posi[2] = klonoa->posi[2] + 3000.0f;
    BOSS04(objw)->n_mot = 5;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->bun0++;
}

static void htBoss04Start(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->posi[1] = pos[1];
        htSoundSEKeyOn(0xC80C80CA0DF04L, objw->posi, 0, NULL);
        sceVu0CopyVector(pos, objw->posi);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 16.0f);
        objw->bun0++;
    }
}

static void htBoss04StartEnd(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now))
        objw->bun0++;
}

static void htBoss04MainInitPara(OBJWORK *objw) {
    BOSS04(objw)->klo_kasoku[0] = 0.3f;
    BOSS04(objw)->klo_kasoku[1] = 0.25f;
    BOSS04(objw)->klo_kasoku[2] = 0.35f;
    BOSS04(objw)->klo_kasoku[3] = 0.8f;
    BOSS04(objw)->klo_km_time[0] = 120.0f;
    BOSS04(objw)->klo_km_time[1] = 420.0f;
    BOSS04(objw)->klo_km_time[2] = 360.0f;
    BOSS04(objw)->klo_km_time[3] = 800.0f;
    BOSS04(objw)->nut_len = 2300.0f;
    BOSS04(objw)->n_mot = 2;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->bun0++;
}

static void htBoss04MainInit(OBJWORK *objw) {
    HERO(GameGbl.klonoa)->gimm_flag |= 0x2000;
    objw->draw = htDrawBoss04Egg;
    objw->bun1 = 2;
    objw->reg0 = 1;
    objw->reg1 = 8;
    BOSS04(objw)->sfx_now = BOSS04(objw)->sfx_egg;
    BOSS04(objw)->rpos[0] = 0.0f;
    BOSS04(objw)->rpos[1] = 300.0f;
    BOSS04(objw)->rpos[2] = 0.0f;
    objw->ang[0] = 0.0f;
    objw->ang[1] = 0.0f;
    objw->ang[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    objw->freg0 = objw->posi[2];
    BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
    objw->bun0++;
}

static void htBoss04Main(OBJWORK *objw) {
    OBJWORK *klonoa;

    GetObjMatrixTrans(BOSS04(objw)->sfx_now, BOSS04(objw)->deb_num, BOSS04(objw)->nuts_pos);
    klonoa = GameGbl.klonoa;
    htBoss04Sub(objw);
    htBoss04Sub2(objw);
    switch (HERO(klonoa)->kasokuLvL) {
        default:
            BOSS04(objw)->klo_dis_far = 8000.0f;
            BOSS04(objw)->klo_dis_near = 6000.0f;
            break;
        case 1:
            BOSS04(objw)->klo_dis_far = 6000.0f;
            BOSS04(objw)->klo_dis_near = 4000.0f;
            break;
        case 2:
            BOSS04(objw)->klo_dis_far = 4000.0f;
            BOSS04(objw)->klo_dis_near = 2000.0f;
            break;
        case 3:
            BOSS04(objw)->klo_dis_far = 2000.0f;
            BOSS04(objw)->klo_dis_near = 0.0f;
            break;
    }
    htHitCheckKlonoaBoss04(objw);
}

static void htBoss04PuppetWait2Init(OBJWORK *objw) {
    objw->draw = NULL;
    objw->dreff = NULL;
    OkSetSwitchFlag(4, 0);
    TkRemoveEffect(25);
    BOSS04(objw)->f_loop_eff = 0;
    ht_g_boss->f_meter = 0;
    objw->bun0++;
}

static void htBoss04PuppetWait2(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htBoss04Main2InitPara(OBJWORK *objw) {
    OBJWORK *klonoa;

    hrRestartBossSave(objw, BOSS04(objw)->hit_damage);
    klonoa = GameGbl.klonoa;
    ht_g_boss->f_meter = 1;
    BOSS04(objw)->hit_damage = BOSS04(objw)->hit_2nd;
    BOSS04(objw)->klo_kasoku[0] = 0.3f;
    BOSS04(objw)->klo_kasoku[1] = 0.25f;
    BOSS04(objw)->klo_kasoku[2] = 0.35f;
    BOSS04(objw)->klo_kasoku[3] = 0.75f;
    BOSS04(objw)->klo_km_time[0] = 120.0f;
    BOSS04(objw)->klo_km_time[1] = 420.0f;
    BOSS04(objw)->klo_km_time[2] = 360.0f;
    BOSS04(objw)->klo_km_time[3] = 1000.0f;
    BOSS04(objw)->nut_len = 2300.0f;
    objw->draw = htDrawBoss04Polonte;
    objw->dreff = htDrawEffBoss04;
    BOSS04(objw)->sfx_now = BOSS04(objw)->sfx_papo;
    objw->ang[0] = 0.0f;
    objw->ang[1] = 0.0f;
    objw->ang[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    HERO(klonoa)->gimm_flag &= ~0x2000;
    objw->bun0++;
}

static void htBoss04Start2Init(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htSetItemCoinRoute24(500.0f, 500.0f);
    objw->spd[1] = 10.0f;
    objw->posi[1] = -2000.0f;
    objw->posi[2] = klonoa->posi[2] + 3000.0f;
    BOSS04(objw)->n_mot = 5;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->bun0++;
}

static void htBoss04Start2(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->posi[1] = pos[1];
        htSoundSEKeyOn(0xC80C80CA0DF04L, objw->posi, 0, NULL);
        sceVu0CopyVector(pos, objw->posi);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 16.0f);
        objw->bun0++;
    }
}

static void htBoss04Start2End(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now))
        objw->bun0++;
}

static void htBoss04Main2Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->bun1 = 4;
    objw->reg0 = 8;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1];
    BOSS04(objw)->rpos[0] = 0.0f;
    BOSS04(objw)->rpos[1] = 300.0f;
    BOSS04(objw)->rpos[2] = 0.0f;
    BOSS04(objw)->pol_hit_range = 500.0f;
    objw->freg0 = objw->posi[2];
    BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
    BOSS04(objw)->klo_kasoku_lvl = 333;
    BOSS04(objw)->n_mot = 2;
    SetActIp(BOSS04(objw)->sfx_papo, BOSS04(objw)->n_mot);
    objw->bun0++;
}

static void htBoss04Main2(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss04Sub(objw);
    htBoss04Sub2(objw);
    switch (HERO(klonoa)->kasokuLvL) {
        default:
            BOSS04(objw)->cam_set = 0;
            BOSS04(objw)->klo_dis_far = 8000.0f;
            BOSS04(objw)->klo_dis_near = 7000.0f;
            break;
        case 1:
            BOSS04(objw)->cam_set = 0;
            BOSS04(objw)->klo_dis_far = 5500.0f;
            BOSS04(objw)->klo_dis_near = 5000.0f;
            break;
        case 2:
            BOSS04(objw)->cam_set = 0;
            BOSS04(objw)->klo_dis_far = 4500.0f;
            BOSS04(objw)->klo_dis_near = 3000.0f;
            break;
        case 3:
            BOSS04(objw)->cam_set = 1;
            BOSS04(objw)->klo_dis_far = 1200.0f;
            BOSS04(objw)->klo_dis_near = 700.0f;
            break;
    }
    htHitCheckKlonoa2Boss04(objw);
}

static void htBoss04Main3Init(OBJWORK *objw) {
    BOSS04(objw)->n_mot = 2;
    SetActIp(BOSS04(objw)->sfx_papo, BOSS04(objw)->n_mot);
    objw->bun0++;
}

static void htBoss04Main3(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    htBoss04Sub(objw);
    if (HERO(klonoa)->kasokuLvL != 3)
        objw->bun0 = 16;
    htHitCheckKlonoa2Boss04(objw);
}

static void htBoss04HitInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    abSetBosshitA(objw->posi);
    BOSS04(objw)->hit_damage++;
    htSoundSEVolDirect(htSoundSEKeyOn(0xC80C80CA0DF0EL, objw->posi, 0, NULL), 0.6f);
    htSoundSEKeyOn((s32)0x8CA0DF0C, objw->posi, 0, NULL);
    htKloKasokuOff(objw);
    objw->spd[2] = klonoa->spd[2] * 2.0f;
    BOSS04(objw)->acc[2] = 0.0f;
    BOSS04(objw)->n_mot = 9;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    if (BOSS04(objw)->hit_dir == 1) {
        objw->spd[1] = -30.0f;
        objw->freg3 = 0.104719736f;
        objw->bun0 += 2;
    } else {
        if (BOSS04(objw)->hit_dir == 2)
            objw->freg3 = 0.104719736f;
        else
            objw->freg3 = -0.104719736f;
        objw->bun0++;
    }
    if (BOSS04(objw)->hit_damage >= BOSS04(objw)->hit_2nd)
        objw->bun0 = 32;
    objw->reg0 = 0;
}

static void htBoss04Hit_LR(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 rot, dd;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    objw->rot[1] += objw->freg3;
    if (objw->rot[1] < -3.141592f)
        objw->rot[1] += 6.283184f;
    else if (objw->rot[1] > 3.141592f)
        objw->rot[1] -= 6.283184f;
    if (objw->posi[2] > klonoa->posi[2] + 4000.0f) {
        rot = objw->rot[1];
        if (rot < 0.0f)
            rot = -rot;
        dd = objw->freg3;
        if (dd < 0.0f)
            dd = -dd;
        if (rot < dd) {
            objw->rot[1] = 0.0f;
            objw->bun0 = 26;
        }
    }
    if (BOSS04(objw)->n_mot == 9 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04Hit_Center(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1] + BOSS04(objw)->b_offset) {
        objw->bun0 = 26;
        objw->posi[1] = pos[1];
        htSoundSEKeyOn(0xC80C80CA0DF04L, objw->posi, 0, NULL);
        sceVu0CopyVector(pos, BOSS04(objw)->dpos);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 16.0f);
    }
    objw->rot[0] += objw->freg3;
    if (objw->rot[0] < -3.141592f)
        objw->rot[0] += 6.283184f;
    else if (objw->rot[0] > 3.141592f)
        objw->rot[0] -= 6.283184f;
    if (BOSS04(objw)->n_mot == 9 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04Hit2Init(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    abSetBosshitA(objw->posi);
    htSoundSEKeyOn(0xC80C80CA0DF0EL, objw->posi, 0, NULL);
    htSoundDelayKeyON(0xC80C80CA0DF0BL, objw->posi, 0, &BOSS04(objw)->voice);
    BOSS04(objw)->hit_damage++;
    if (BOSS04(objw)->hit_damage >= BOSS04(objw)->hit_max) {
        BOSS04(objw)->hit_dir = 1;
        func_00128F08();
    }
    BOSS04(objw)->n_mot = 12;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    if (BOSS04(objw)->hit_dir == 1) {
        objw->spd[2] = klonoa->spd[2] * 2.0f;
        BOSS04(objw)->acc[2] = 0.0f;
        objw->spd[1] = -30.0f;
        objw->freg3 = 0.104719736f;
        objw->bun0 += 2;
    } else {
        if (BOSS04(objw)->hit_dir == 2)
            objw->freg3 = 0.104719736f;
        else
            objw->freg3 = -0.104719736f;
        objw->bun0++;
    }
}

static void htBoss04Hit2_LR(OBJWORK *objw) {
    f32 rot, dd;

    htBoss04Sub(objw);
    objw->rot[1] += objw->freg3;
    if (objw->rot[1] < -3.141592f)
        objw->rot[1] += 6.283184f;
    else if (objw->rot[1] > 3.141592f)
        objw->rot[1] -= 6.283184f;
    rot = objw->rot[1];
    if (rot < 0.0f)
        rot = -rot;
    dd = objw->freg3;
    if (dd < 0.0f)
        dd = -dd;
    if (rot < dd) {
        objw->rot[1] = 0.0f;
        if (!BOSS04(objw)->f_bmyu_go) {
            objw->reg0 = 16;
            objw->bun0 = 17;
        } else {
            objw->bun0 = 18;
        }
    }
    if (BOSS04(objw)->n_mot == 12 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04Hit2_Center(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1] + BOSS04(objw)->b_offset) {
        objw->bun0 = 35;
        objw->posi[1] = pos[1];
        htSoundSEKeyOn(0xC80C80CA0DF04L, objw->posi, 0, NULL);
    }
    objw->rot[0] += objw->freg3;
    if (objw->rot[0] < -3.141592f)
        objw->rot[0] += 6.283184f;
    else if (objw->rot[0] > 3.141592f)
        objw->rot[0] -= 6.283184f;
    if (BOSS04(objw)->n_mot == 12 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04HitSlowInit(OBJWORK *objw) {
    objw->ang[0] = 0.0f;
    objw->ang[1] = 0.0f;
    objw->ang[2] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    objw->bun0 += 2;
}

static void htBoss04HitSlow(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 before, after;

    before = objw->spd[2] < 0.0f ? -1 : 1;
    htBoss04Sub(objw);
    after = objw->spd[2] < 0.0f ? -1 : 1;
    if (objw->posi[2] - klonoa->posi[2] > 6000.0f)
        objw->bun0++;
    else if (before * after < 0)
        objw->bun0++;
}

static void htBoss04HitJumpInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 len = objw->posi[2] - klonoa->posi[2];
    s32 inter;

    MichiPosi(&objw->rtw, pos);
    objw->spd[1] = -30.0f;
    inter = htCalcInterPoint2RouteByY2(objw->spd[1], BOSS04(objw)->fall_g * 2.0f, objw->posi[1], pos[1]);
    objw->spd[2] = (3000.0f - len) / inter;
    BOSS04(objw)->n_mot = 3;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->bun0++;
    objw->reg0 = 0;
}

static void htBoss04HitJump00(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->bun0++;
        htSoundSEKeyOn(0xC80C80CA0DF03L, objw->posi, 0, NULL);
    }
}

static void htBoss04HitJump01(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 before, after;

    objw->posi[2] += objw->spd[2] + klonoa->spd[2];
    before = objw->posi[1] < 0.0f ? -1 : 1;
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g * 2.0f;
    after = objw->posi[1] < 0.0f ? -1 : 1;
    if (before * after < 0) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1] + BOSS04(objw)->b_offset) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        htSoundSEKeyOn(0xC80C80CA0DF04L, objw->posi, 0, NULL);
        objw->spd[2] = -20.0f;
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->posi[1] = pos[1];
        sceVu0CopyVector(pos, objw->posi);
        pos[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, pos, 32, -0.5f, 4.0f, 60, 16.0f);
        objw->bun0++;
    }
}

static void htBoss04HitJump02(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[2] += objw->spd[2] + klonoa->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    MichiPosi(&objw->rtw, pos);
    if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->spd[2] = klonoa->spd[2];
        objw->bun0 = objw->reg1;
    }
}

static void htBoss04FirstEndInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->spd[2] = klonoa->spd[2] * 1.1f;
    objw->spd[1] = -30.0f;
    objw->freg3 = 0.104719736f;
    objw->bun0++;
    htDeleteHtObject();
    htDeleteHtItem();
    objw->reg0 = 0;
}

static void htBoss04FirstEndJump(OBJWORK *objw) {
    sceVu0FVECTOR pos, smoke;

    objw->posi[2] += objw->spd[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BOSS04(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1] + BOSS04(objw)->b_offset) {
        objw->spd[1] = -40.0f;
        objw->spd[2] = 30.0f;
        objw->posi[1] = pos[1];
        BOSS04(objw)->sfx_now = BOSS04(objw)->sfx_papo;
        BOSS04(objw)->eggb_dpos[0] = objw->posi[0];
        BOSS04(objw)->eggb_dpos[1] = objw->posi[1];
        BOSS04(objw)->eggb_dpos[2] = objw->posi[2];
        SetActIp(BOSS04(objw)->sfx_eggb, 2);
        BOSS04(objw)->n_mot = 4;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->draw = htDrawBoss04EggBroken;
        htSoundSEKeyOn(0xC80C80CA0DF01L, objw->posi, 0, NULL);
        sceVu0CopyVector(smoke, objw->posi);
        smoke[1] -= 20.0f;
        htCallAbEffectSmokeCirc(objw, smoke, 16, -0.5f, 4.0f, 60, 16.0f);
        htCallAbEffectSmokeCirc(objw, smoke, 16, -2.0f, 4.0f, 60, 8.0f);
        objw->bun0++;
    }
    objw->rot[0] += objw->freg3;
    if (objw->rot[0] < -3.141592f)
        objw->rot[0] += 6.283184f;
    else if (objw->rot[0] > 3.141592f)
        objw->rot[0] -= 6.283184f;
    if (BOSS04(objw)->n_mot == 9 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04FirstEnd(OBJWORK *objw) {
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (htCheckActEnd(BOSS04(objw)->sfx_eggb))
        objw->bun0 = 10;
}

static void htEndKloCheck(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (objw->posi[2] - klonoa->posi[2] < 1500.0f)
        klonoa->posi[2] = objw->posi[2] - 1500.0f;
}

static void htBoss04GameEndInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->kasokuLvL = 0;
    HERO(klonoa)->kasokuMTime = 0.0f;
    BOSS04(objw)->n_mot = 15;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->reg0 = 180;
    abSetBossLightA(objw->posi, 500.0f, objw->reg0);
    htDeleteHtObject();
    htDeleteHtItem();
    objw->reg3 = 0;
    objw->bun0++;
    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 20.0f;
    htCallAbEffectSmokeCirc(objw, pos, 16, -0.5f, 4.0f, 60, 16.0f);
    htCallAbEffectSmokeCirc(objw, pos, 16, -2.0f, 4.0f, 60, 8.0f);
    if (GameGbl.kloLife[0])
        ht_g_boss->f_clear = 1;
}

static void htBoss04GameEndBefore(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss04GameEnd(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 time = 60;

    if (objw->reg0++ % time == 0) {
        abSetExplosion(-1, objw->posi);
        sceVu0CopyVector(pos, klonoa->posi);
        pos[2] += 500.0f;
        htSoundSEKeyOn(0x12C12C02A00500L, pos, 0, NULL);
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

static void htBoss04GameEnd2(OBJWORK *objw) {
    if (objw->reg0 == 120)
        hSndFadeOutAll(120);
    if (!ht_g_boss->f_momet && objw->reg0 == 140)
        TkAddEffect(38);
    if (objw->reg0-- == 0) {
        objw->reg0 = 0;
        objw->bun0++;
    }
}

static void htBoss04GameEnd3(OBJWORK *objw) {
    TkRemoveEffect(38);
    if (ht_g_boss->f_momet == 1)
        kzGenjuRetrySelectOn();
    else
        OkSetSwitchFlag(4, 1);
    TkRemoveEffect(25);
    BOSS04(objw)->f_loop_eff = 0;
    objw->bun0++;
}

static void htBoss04GameEnd4(OBJWORK *objw) {
}

static void htBoss04Null(OBJWORK *objw) {
}

static void htBalloonReverse(OBJWORK *boss) {
    s32 num = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKD(2, 1, num, &num)) != NULL) {
        if (objw->bun0 == 5 || objw->bun0 == 7)
            objw->posi[2] -= 68000.0f;
    }
}

void htBoss04(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    OBJWORK *klonoa = GameGbl.klonoa;

    ObjBoss04Tbl[objw->bun0](objw);
    if (!BOSS04(objw)->f_loop_eff && klonoa->posi[2] > 32500.0f) {
        EffectParamObj.eggWarpDeg = 32.0f;
        EffectParamObj.eggWarpSpeed = 18.4f;
        EffectParamObj.isDestroy = 0;
        TkAddEffect(25);
        BOSS04(objw)->f_loop_eff = 1;
    }
    BOSS04(objw)->f_loop = 0;
    if (klonoa->posi[2] > 33000.0f) {
        BOSS04(objw)->f_loop = 1;
        objw->posi[2] -= 68000.0f;
        objw->freg0 -= 68000.0f;
        klonoa->posi[2] -= 68000.0f;
        htBalloonReverse(objw);
        htHeartMoveForStage24(68000.0f);
        if (BOSS04(objw)->f_loop_eff == 1) {
            BOSS04(objw)->f_loop_eff = 0;
            EffectParamObj.isDestroy = 1;
            func_002FCB60(25);
        }
    }
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixZ(mat, mat, objw->rot[2]);
    sceVu0RotMatrixX(mat, mat, objw->rot[0]);
    sceVu0RotMatrixY(mat, mat, objw->rot[1]);
    sceVu0ApplyMatrix(objw->ang, mat, BOSS04(objw)->rpos);
    BOSS04(objw)->egg_scale = htCalcPointScale(objw->posi, objw->ang, BOSS04(objw)->dpos, BOSS04(objw)->rpos, 3500.0f);
    htCamControl3(objw, BOSS04(objw)->cam_set, &BOSS04(objw)->cam_now);
    BOSS04(objw)->weak_clut_st = htRotateRot(BOSS04(objw)->weak_clut_st, 0.078539804f);
    BOSS04(objw)->weak_clut = (sinf(BOSS04(objw)->weak_clut_st) + 1.0f) * 0.5f;
    htSetDamageParaNow(ht_g_boss, BOSS04(objw)->hit_damage);
}

static void htBoss04SubNormal(OBJWORK *objw) {
}

static void htBoss04SubAccel(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 spd;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    spd = objw->spd[2] - klonoa->spd[2];
    if (objw->posi[2] - klonoa->posi[2] > BOSS04(objw)->klo_dis_far) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def2;
        objw->bun1++;
    } else if (spd < -3.0f) {
        if (HERO(klonoa)->kasokuLvL < 3)
            BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1 * 2.0f;
    } else if (spd > 10.0f) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def2;
        objw->bun1++;
    }
}

static void htBoss04SubBrake(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 spd;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    spd = objw->spd[2] - klonoa->spd[2];
    if (objw->posi[2] - klonoa->posi[2] < BOSS04(objw)->klo_dis_near) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->bun1--;
    } else if (spd < -5.0f) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->bun1--;
    }
}

static void htBoss04SubAccel2(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 spd, len;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    spd = objw->spd[2] - klonoa->spd[2];
    len = objw->posi[2] - klonoa->posi[2];
    if (len > BOSS04(objw)->klo_dis_far) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def2;
        objw->bun1++;
    } else if (len < 1000.0f) {
        objw->spd[2] = klonoa->spd[2] + 3.0f;
    } else if (spd < -1.5f) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1 * 2.0f;
    } else if (spd > 10.0f) {
        if (HERO(klonoa)->kasokuLvL > 2)
            BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def3;
        else
            BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def2;
        objw->bun1++;
    }
}

static void htBoss04SubBrake2(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 spd;

    objw->posi[2] += objw->spd[2];
    objw->spd[2] += BOSS04(objw)->acc[2];
    spd = objw->spd[2] - klonoa->spd[2];
    if (objw->posi[2] - klonoa->posi[2] < BOSS04(objw)->klo_dis_near) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->bun1--;
    } else if (spd < -5.0f) {
        BOSS04(objw)->acc[2] = BOSS04(objw)->acc_z_def1;
        objw->bun1--;
    }
}

static void htBoss04SubNull(OBJWORK *objw) {
}

static void htBoss04Sub(OBJWORK *objw) {
    ObjBoss04SubTbl[objw->bun1](objw);
}

static void htBoss04Sub2Atk3RingInitAfterHit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f)
        BOSS04(objw)->atk_wait = 0.0f;
    else
        BOSS04(objw)->atk_wait = 0.5f;
    BOSS04(objw)->f_atk_wait = 1;
    BOSS04(objw)->f_ring = 1;
    objw->freg0 = objw->posi[2] - BOSS04(objw)->nut_len * 0.5f;
    objw->reg0 += 2;
}

static void htBoss04Sub2Atk3RingInit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f) {
        BOSS04(objw)->atk_wait = 0.0f;
    } else {
        BOSS04(objw)->atk_wait = 0.5f;
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    BOSS04(objw)->f_atk_wait = 0;
    BOSS04(objw)->f_ring = 0;
    objw->reg0++;
}

static void htBoss04Sub2Atk3RingWait(OBJWORK *objw) {
    OBJWORK *klonoa;
    f32 len;

    BOSS04(objw)->deb_time++;
    klonoa = GameGbl.klonoa;
    if (objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len) {
        objw->freg0 = objw->posi[2];
        objw->reg0++;
    }
    if (!BOSS04(objw)->f_atk_wait && objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len * BOSS04(objw)->atk_wait) {
        len = objw->posi[2] - klonoa->posi[2];
        if (len < 10000.0f && len > 1500.0f) {
            BOSS04(objw)->f_ring = 1;
            BOSS04(objw)->n_mot = 7;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
            SetActSpeed(BOSS04(objw)->sfx_now, 2.0f);
        }
        BOSS04(objw)->f_atk_wait = 1;
    }
    if (BOSS04(objw)->n_mot == 7) {
        if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
            BOSS04(objw)->n_mot++;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
            htSoundSEKeyOn(0xC80C80CA0DF05L, objw->posi, 0, NULL);
        }
    } else if (BOSS04(objw)->n_mot == 8 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04Sub2Atk3RingSet(OBJWORK *objw) {
    OBJWORK *klonoa;

    BOSS04(objw)->deb_time = 0;
    klonoa = GameGbl.klonoa;
    objw->reg0++;
    if (!BOSS04(objw)->f_ring)
        return;
    BOSS04(objw)->f_ring = 0;
    if (objw->posi[2] - klonoa->posi[2] > 10000.0f)
        return;
    if (HERO(klonoa)->kasokuLvL <= 2)
        htBoss04SetBoostRingEasy(objw);
}

static void htBoss04Sub2Atk3NutsInit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f) {
        BOSS04(objw)->atk_wait = 0.0f;
    } else {
        BOSS04(objw)->atk_wait = 0.5f;
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    BOSS04(objw)->f_atk_wait = 0;
    BOSS04(objw)->f_nuts = 0;
    objw->reg0++;
}

static void htBoss04Sub2Atk3NutsWait(OBJWORK *objw) {
    OBJWORK *klonoa;
    f32 len;

    BOSS04(objw)->deb_time++;
    klonoa = GameGbl.klonoa;
    if (objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len) {
        objw->freg0 = objw->posi[2];
        objw->reg0++;
    }
    if (!BOSS04(objw)->f_atk_wait && objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len * BOSS04(objw)->atk_wait) {
        len = objw->posi[2] - klonoa->posi[2];
        if (len < 10000.0f && len > 1500.0f) {
            BOSS04(objw)->f_nuts = 1;
            BOSS04(objw)->n_mot = 7;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        }
        BOSS04(objw)->f_atk_wait = 1;
    }
    if (BOSS04(objw)->n_mot == 7) {
        if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
            BOSS04(objw)->n_mot++;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
            htSoundSEKeyOn(0xC80C80CA0DF05L, objw->posi, 0, NULL);
        }
    } else if (BOSS04(objw)->n_mot == 8 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
}

static void htBoss04Sub2Atk3NutsSet(OBJWORK *objw) {
    OBJWORK *klonoa;

    objw->reg0 = 2;
    BOSS04(objw)->deb_time = 0;
    klonoa = GameGbl.klonoa;
    if (!BOSS04(objw)->f_nuts)
        return;
    BOSS04(objw)->f_nuts = 0;
    if (HERO(klonoa)->kasokuLvL <= 2) {
        if (htGetRand() % 100 < 5)
            htBoss04SetNutsHard(objw);
        else
            htBoss04SetNutsEasy(objw);
    }
}

static void htBoss04Sub2Atk4RingInitAfterHit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f)
        BOSS04(objw)->atk_wait = 0.0f;
    else
        BOSS04(objw)->atk_wait = 0.5f;
    BOSS04(objw)->f_atk_wait = 1;
    BOSS04(objw)->f_ring = 1;
    objw->freg0 = objw->posi[2] + BOSS04(objw)->nut_len * 0.5f;
    objw->reg0 += 2;
}

static void htBoss04Sub2Atk4RingInit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f) {
        BOSS04(objw)->atk_wait = 0.0f;
    } else {
        BOSS04(objw)->atk_wait = 0.5f;
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    BOSS04(objw)->f_atk_wait = 0;
    objw->reg0++;
}

static void htBoss04Sub2Atk4RingWait(OBJWORK *objw) {
    OBJWORK *klonoa;
    f32 len;

    BOSS04(objw)->deb_time++;
    klonoa = GameGbl.klonoa;
    if (objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len) {
        objw->freg0 = objw->posi[2];
        objw->reg0++;
    }
    if (!BOSS04(objw)->f_atk_wait && objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len * BOSS04(objw)->atk_wait) {
        len = objw->posi[2] - klonoa->posi[2];
        if (len < 10000.0f && len > 1500.0f) {
            BOSS04(objw)->f_ring = 1;
            BOSS04(objw)->n_mot = 7;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        }
        BOSS04(objw)->f_atk_wait = 1;
    }
    if (BOSS04(objw)->n_mot == 7) {
        if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
            BOSS04(objw)->n_mot++;
            htSoundSEKeyOn(0xC80C80CA0DF05L, objw->posi, 0, NULL);
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        }
    } else if (BOSS04(objw)->n_mot == 8 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    if (HERO(klonoa)->kasokuLvL > 2) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0 = 15;
    }
}

static void htBoss04Sub2Atk4RingSet(OBJWORK *objw) {
    OBJWORK *klonoa;

    BOSS04(objw)->deb_time = 0;
    klonoa = GameGbl.klonoa;
    objw->reg0++;
    if (!BOSS04(objw)->f_ring)
        return;
    BOSS04(objw)->f_ring = 0;
    if (HERO(klonoa)->kasokuLvL > 2) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0 = 15;
    } else if (htGetRand() % 10 < 5) {
        htBoss04SetBoostRingHard(objw);
    } else {
        htBoss04SetBoostRingHard2(objw);
    }
}

static void htBoss04Sub2Atk4NutsInit(OBJWORK *objw) {
    if (objw->spd[2] > 15.0f) {
        BOSS04(objw)->atk_wait = 0.0f;
    } else {
        BOSS04(objw)->atk_wait = 0.5f;
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    BOSS04(objw)->f_atk_wait = 0;
    objw->reg0++;
}

static void htBoss04Sub2Atk4NutsWait(OBJWORK *objw) {
    OBJWORK *klonoa;
    f32 len;

    BOSS04(objw)->deb_time++;
    klonoa = GameGbl.klonoa;
    if (objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len) {
        objw->freg0 = objw->posi[2];
        objw->reg0++;
    }
    if (!BOSS04(objw)->f_atk_wait && objw->posi[2] - objw->freg0 > BOSS04(objw)->nut_len * BOSS04(objw)->atk_wait) {
        len = objw->posi[2] - klonoa->posi[2];
        if (len < 10000.0f && len > 1500.0f) {
            BOSS04(objw)->f_nuts = 1;
            BOSS04(objw)->n_mot = 9;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        }
        BOSS04(objw)->f_atk_wait = 1;
    }
    if (BOSS04(objw)->n_mot == 9) {
        if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
            BOSS04(objw)->n_mot++;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
            htSoundSEKeyOn(0xC80C80CA0DF05L, objw->posi, 0, NULL);
        }
    } else if (BOSS04(objw)->n_mot == 10) {
        if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
            BOSS04(objw)->n_mot++;
            SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        }
    } else if (BOSS04(objw)->n_mot == 11 && htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    }
    if (HERO(klonoa)->kasokuLvL > 2) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0 = 15;
    }
}

static void htBoss04Sub2Atk4NutsSet(OBJWORK *objw) {
    OBJWORK *klonoa;

    BOSS04(objw)->deb_time = 0;
    klonoa = GameGbl.klonoa;
    objw->reg0 = 9;
    if (!BOSS04(objw)->f_nuts)
        return;
    BOSS04(objw)->f_nuts = 0;
    if (HERO(klonoa)->kasokuLvL > 2) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0 = 15;
    } else if (htGetRand() % 100 < 30) {
        htBoss04SetNutsHard(objw);
    } else {
        htBoss04SetNutsEasy(objw);
    }
}

static void htBoss04Sub2Atk4BMyu00(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    BOSS04(objw)->f_bmyu_go = 0;
    if (objw->posi[2] < klonoa->posi[2] + 1500.0f) {
        BOSS04(objw)->f_ring = 0;
        BOSS04(objw)->f_nuts = 0;
        BOSS04(objw)->n_mot = 9;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0 += 2;
    } else if (HERO(klonoa)->kasokuLvL < 3) {
        objw->reg0 = 9;
    }
}

static void htBoss04Sub2Atk4BMyu01(OBJWORK *objw) {
    BOSS04(objw)->f_bmyu_go = 0;
    BOSS04(objw)->f_ring = 0;
    BOSS04(objw)->f_nuts = 0;
    BOSS04(objw)->n_mot = 9;
    SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
    objw->reg0++;
}

static void htBoss04Sub2Atk4BMyu02(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        htSoundSEKeyOn(0xC80C80CA0DF05L, objw->posi, 0, NULL);
        objw->reg0++;
    }
}

static void htBoss04Sub2Atk4BMyu03(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot++;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        htSetBoardMyuPa(objw);
        BOSS04(objw)->f_bmyu_go = 1;
        objw->reg0++;
    }
}

static void htBoss04Sub2Atk4BMyu04(OBJWORK *objw) {
    if (htCheckActEnd(BOSS04(objw)->sfx_now)) {
        BOSS04(objw)->n_mot = 2;
        SetActIp(BOSS04(objw)->sfx_now, BOSS04(objw)->n_mot);
        objw->reg0++;
    }
}

static void htBoss04Sub2Atk4BMyu05(OBJWORK *objw) {
    if (HERO(GameGbl.klonoa)->kasokuLvL < 3)
        objw->reg0 = 9;
}

static void htBoss04Sub2Null(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] + BOSS04(objw)->b_offset;
}

static void htBoss04Sub2(OBJWORK *objw) {
    ObjBoss04Sub2Tbl[objw->reg0](objw);
}

static s32 htCheckLen(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 tt = objw->posi[2] - klonoa->posi[2];

    if (tt < -200.0f)
        return 1;
    if (tt > 15000.0f)
        return 1;
    return 0;
}

static s32 htSetBoostRing(OBJWORK *boss, s32 flg, s32 max, s32 time, f32 offset, s32 f_up) {
    OBJWORK *objw;
    sceVu0FVECTOR pos;
    f32 ff;

    objw = htGetObjworkMem(0);
    // The failure branch at 0x14A684 skips the result assignment. All three callers ignore it.
    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 11;
    objw->bun0 = 1;
    objw->reg6 = (s32)GetSfxObjectData(919);
    SetObjClipFlag((SFXOBJ *)objw->reg6, 0);
    SetActIp((SFXOBJ *)objw->reg6, 1);
    objw->rtw.rtp = GetMichiAdrs(0);
    objw->reg5 = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    objw->reg0 = time;
    objw->reg7 = (s32)boss;
    objw->freg4 = 0.069813155f;
    objw->freg5 = 1.0f;
    objw->freg6 = 80.0f;
    objw->freg7 = BOSS04(boss)->fall_g;
    ff = 1000.0f / (max + 1);
    flg++;
    objw->posi[0] = -500.0f + flg * ff;
    objw->posi[2] = boss->posi[2] + offset + -500.0f;
    objw->ang[0] = 0.0f;
    objw->ang[1] = 0.0f;
    objw->ang[2] = 0.0f;
    MichiPosi(&objw->rtw, pos);
    objw->freg0 = pos[1] - objw->freg6 + 30.0f - f_up * 70.0f;
    objw->posi[1] = pos[1] + objw->freg6;
    return (s32)objw;
}

static void htDrawBoostRing(OBJWORK *objw) {
    htDrawModel2(objw, (SFXOBJ *)objw->reg6, objw->posi, objw->rot, objw->freg5, 1);
}

static void htDrawEffBoostRing(OBJWORK *objw) {
    abSetShadow(objw->muki, (SFXOBJ *)objw->reg6);
}

static void htBoostRingNull(OBJWORK *objw) {
}

static void htBoostRingInit(OBJWORK *objw) {
    sceVu0FVECTOR scale, rpos;
    OBJWORK *bubble;

    objw->bun0++;
    objw->draw = htDrawBoostRing;
    objw->dreff = htDrawEffBoostRing;
    scale[0] = 100.0f;
    scale[1] = 100.0f;
    scale[2] = 100.0f;
    bubble = abSetShabonA(objw->posi, scale);
    if (bubble == NULL)
        objw->reg4 = 0;
    else
        objw->reg4 = (s32)bubble;
    SetActIp((SFXOBJ *)objw->reg6, 2);
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->rot, objw->muki, rpos, 3000.0f);
}

static void htBoostRingMain(OBJWORK *objw) {
    sceVu0FVECTOR rpos;
    OBJWORK *bubble;
    f32 now_y, tar_y;

    objw->rot[1] += objw->freg4;
    if (objw->rot[1] > 0.785398f || objw->rot[1] < -0.785398f)
        objw->freg4 *= -1.0;
    tar_y = objw->freg0;
    now_y = objw->posi[1];
    if (now_y > tar_y) {
        now_y -= 4.0f;
        if (now_y <= tar_y) {
            now_y = tar_y;
            objw->posi[1] = now_y;
        }
        objw->posi[1] = now_y;
    }
    if (htHitCheckKlonoaMe2(objw->posi, objw->freg6)) {
        htBoss04KlonoaControlInit((OBJWORK *)objw->reg7);
        htSoundSEKeyOn(0xC80C81CA0DF08L, objw->posi, 0, NULL);
        objw->bun0 = 3;
    } else if (htCheckLen(objw)) {
        objw->bun0 = 3;
    }
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->rot, objw->muki, rpos, 3000.0f);
    bubble = (OBJWORK *)objw->reg4;
    if (bubble != NULL)
        sceVu0CopyVector(bubble->posi, objw->posi);
}

static void htBoostRingEnd(OBJWORK *objw) {
    if (objw->reg4)
        abDeleteShabonA((OBJWORK *)objw->reg4);
    EraseSfxObject((SFXOBJ *)objw->reg6);
    htDeleteObjwork(objw);
}

void htBoostRing(OBJWORK *objw) {
    if (BOSS04((OBJWORK *)objw->reg7)->f_loop)
        objw->posi[2] -= 68000.0f;
    ObjBoostRingTbl[objw->bun0](objw);
}

static s32 htSetAttackNut(OBJWORK *boss, s32 flg, s32 max, s32 time, f32 offset, s32 f_jmp) {
    OBJWORK *objw;
    sceVu0FVECTOR pos;
    f32 ff;
    s32 dir;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return 0;
    objw->stat0 = 7;
    objw->stat1 = 12;
    objw->bun0 = 1;
    objw->rtw.rtp = GetMichiAdrs(0);
    objw->reg5 = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    objw->reg0 = time;
    objw->reg2 = 0;
    objw->reg7 = (s32)boss;
    dir = SysGbl.irqc & 1 ? 1 : -1;
    objw->reg4 = flg * dir;
    objw->freg5 = 1.0f;
    objw->freg6 = 80.0f;
    objw->freg7 = BOSS04(boss)->fall_g * 2.0f;
    ff = 1000.0f / (max + 1);
    flg++;
    NUTS(objw)->tar[0] = -500.0f + flg * ff;
    NUTS(objw)->tar[2] = boss->posi[2] + offset + -500.0f;
    htGetRand(); // Retail advances the generator but discards this result.
    MichiPosi(&objw->rtw, pos);
    NUTS(objw)->tar[1] = pos[1] - objw->freg6 + f_jmp * 100.0f;
    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1] - 600.0f;
    objw->posi[2] = boss->posi[2];
    objw->ang[0] = 0.0f;
    objw->ang[1] = 0.0f;
    objw->ang[2] = 0.0f;
    NUTS(objw)->vpo = hrget_vpoinfo(0);
    NUTS(objw)->vpok1 = hrget_vpoinfo(1);
    NUTS(objw)->vpok2 = hrget_vpoinfo(2);
    NUTS(objw)->sck1 = 0.0f;
    NUTS(objw)->sck2 = 0.0f;
    return (s32)objw;
}

static void htDrawAttackNutVpo2(OBJWORK *objw) {
    sceVu0FMATRIX m, m2, nlm, lcm;

    nkSetLightNo(nlm, lcm, 0, objw->posi);
    hrDrawVpoLt(nlm, lcm);
    sceVu0MulMatrix(m, GameGbl.wsm, NUTS(objw)->mat);
    hrDrawVpoi(m, NUTS(objw)->vpok1, 0);
    sceVu0MulMatrix(m2, GameGbl.wsm, NUTS(objw)->mat2);
    hrDrawVpoi(m2, NUTS(objw)->vpok2, 0);
}

static void htDrawEffAttackNut(OBJWORK *objw) {
}

static void htAttackNutNull(OBJWORK *objw) {
}

static void htVpoMatSet(OBJWORK *objw) {
    f32 scale1 = objw->freg5 * NUTS(objw)->sck1;
    f32 scale2 = objw->freg5 * NUTS(objw)->sck2;

    sceVu0UnitMatrix(NUTS(objw)->mat);
    sceVu0RotMatrixZ(NUTS(objw)->mat, NUTS(objw)->mat, objw->rot[2]);
    sceVu0RotMatrixX(NUTS(objw)->mat, NUTS(objw)->mat, objw->rot[0]);
    sceVu0RotMatrixY(NUTS(objw)->mat, NUTS(objw)->mat, objw->rot[1]);
    sceVu0TransMatrix(NUTS(objw)->mat, NUTS(objw)->mat, objw->muki);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat[0], NUTS(objw)->mat[0], scale1);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat[1], NUTS(objw)->mat[1], scale1);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat[2], NUTS(objw)->mat[2], scale1);

    sceVu0UnitMatrix(NUTS(objw)->mat2);
    sceVu0RotMatrixZ(NUTS(objw)->mat2, NUTS(objw)->mat2, objw->rot[2]);
    sceVu0RotMatrixX(NUTS(objw)->mat2, NUTS(objw)->mat2, objw->rot[0]);
    sceVu0RotMatrixY(NUTS(objw)->mat2, NUTS(objw)->mat2, objw->rot[1]);
    sceVu0TransMatrix(NUTS(objw)->mat2, NUTS(objw)->mat2, objw->muki);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat2[0], NUTS(objw)->mat2[0], scale2);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat2[1], NUTS(objw)->mat2[1], scale2);
    sceVu0ScaleVectorXYZ(NUTS(objw)->mat2[2], NUTS(objw)->mat2[2], scale2);
}

static void htAttackNutJumpInit(OBJWORK *objw) {
    sceVu0FVECTOR pos, rpos;
    s32 inter;

    objw->draw = htDrawAttackNutVpo2;
    objw->dreff = htDrawEffAttackNut;
    MichiPosi(&objw->rtw, pos);
    inter = 50 + objw->reg4 * 2;
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], NUTS(objw)->tar[1], objw->freg7, inter);
    objw->spd[0] = (NUTS(objw)->tar[0] - objw->posi[0]) / inter;
    objw->spd[2] = (NUTS(objw)->tar[2] - objw->posi[2]) / inter;
    objw->bun0++;
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->ang, objw->muki, rpos, 3000.0f);
    htVpoMatSet(objw);
}

static void htAttackNutJump(OBJWORK *objw) {
    sceVu0FVECTOR pos, rpos;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += objw->freg7;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > NUTS(objw)->tar[1]) {
        sceVu0CopyVector(objw->posi, NUTS(objw)->tar);
        htSoundSEKeyOn(0x1900640EA0DF00L, objw->posi, 0, NULL);
        objw->bun0 = 3;
    }
    if (htCheckLen(objw))
        objw->bun0 = 6;
    if (objw->posi[2] - klonoa->posi[2] < 1000.0f)
        objw->bun0 = 6;
    NUTS(objw)->sck1 += 0.005f;
    NUTS(objw)->sck2 += 0.003f;
    if (NUTS(objw)->sck1 > 0.15f)
        NUTS(objw)->sck1 = 0.15f;
    if (NUTS(objw)->sck2 > 0.15f)
        NUTS(objw)->sck2 = 0.15f;
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->ang, objw->muki, rpos, 3000.0f);
    htVpoMatSet(objw);
}

static void htAttackNutInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa; // The port also reads this before the life check.
    s32 life;
    sceVu0FVECTOR pos, rpos;

    objw->bun0 += 2;
    NUTS(objw)->sck1 = 0.15f;
    NUTS(objw)->sck2 = 0.15f;
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->ang, objw->muki, rpos, 3000.0f);
    htVpoMatSet(objw);
    life = GameGbl.kloLife[0];
    if (life == 2) {
        if ((htGetRand() & 0x1F) == 0) {
            sceVu0CopyVector(pos, objw->posi);
            pos[1] = -40.0f;
            htSetItemHeart2(pos);
            objw->bun0 = 6;
        }
    } else if (life == 1) {
        if ((htGetRand() & 0xF) == 0) {
            sceVu0CopyVector(pos, objw->posi);
            pos[1] = -40.0f;
            htSetItemHeart2(pos);
            objw->bun0 = 6;
        }
    }
    sceVu0CopyVector(pos, objw->muki);
    pos[1] = -5.0f;
    htCallAbEffectSmokeCirc(objw, pos, 6, -0.5f, 3.0f, 60, 4.0f);
}

static void htAttackNutMotWait(OBJWORK *objw) {
    sceVu0FVECTOR rpos;

    NUTS(objw)->sck2 += 0.01f;
    if (NUTS(objw)->sck2 > 0.15f) {
        NUTS(objw)->sck2 = 0.15f;
        objw->bun0++;
    }
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->ang, objw->muki, rpos, 3000.0f);
    htVpoMatSet(objw);
}

static void htAttackNutMain(OBJWORK *objw) {
    sceVu0FVECTOR rpos;

    objw->rot[1] = htRotateRot(objw->rot[1], 0.06283184f);
    if (objw->reg2 == 0 && htHitCheckKlonoaMe(objw->posi, objw->freg6)) {
        htKloKasokuDown(objw, (OBJWORK *)objw->reg7);
        htSoundSEKeyOn(0xC80C80CA0DF07L, objw->posi, 0, NULL);
        objw->reg2 = 1;
    }
    if (htCheckLen(objw))
        objw->bun0 = 6;
    rpos[0] = 0.0f;
    rpos[1] = 0.0f;
    rpos[2] = 0.0f;
    objw->freg5 = htCalcPointScale(objw->posi, objw->ang, objw->muki, rpos, 3000.0f);
    htVpoMatSet(objw);
}

static void htAttackNutEnd(OBJWORK *objw) {
    abSetEnemyBreak(objw);
    htDeleteObjwork(objw);
}

void htAttackNut(OBJWORK *objw) {
    if (BOSS04((OBJWORK *)objw->reg7)->f_loop) {
        objw->posi[2] -= 68000.0f;
        NUTS(objw)->tar[2] -= 68000.0f;
    }
    ObjAttackNutTbl[objw->bun0](objw);
}

static s32 htSetAttackIce(OBJWORK *boss, f32 offset, s32 *exist) {
    OBJWORK *objw;
    s32 i;
    s32 *p_mem;
    htIcicleData *ice, *c_ice;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return 0;
    p_mem = htGetWorkMem(0x400);
    if (p_mem == NULL) {
        htDeleteObjwork(objw);
        return 0;
    }
    objw->stat0 = 7;
    objw->stat1 = 15;
    objw->bun0 = 1;
    objw->rtw.rtp = GetMichiAdrs(0);
    objw->reg5 = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    objw->reg2 = 0;
    objw->reg3 = 2;
    objw->reg4 = 60;
    objw->reg6 = (s32)p_mem;
    objw->reg7 = (s32)boss;
    objw->freg6 = 80.0f;
    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1] + 10.0f;
    objw->posi[2] = boss->posi[2] + offset + -500.0f;
    ice = objw->work;
    c_ice = (htIcicleData *)objw->reg6;
    ice->grid.width = 800.0f;
    ice->grid.depth = 200.0f;
    ice->grid.x_max = 30;
    ice->grid.y_max = 8;
    c_ice->grid.width = 800.0f;
    c_ice->grid.depth = 100.0f;
    c_ice->grid.x_max = 30;
    c_ice->grid.y_max = 8;
    for (i = 0; i < 5; i++) {
        ice->exist[i] = exist[i];
        c_ice->exist[i] = exist[i];
    }
    htSoundSEKeyOn(0xC80C824A0DF06L, objw->posi, 0, NULL);
    return (s32)objw;
}

static void htDrawAttackIce(OBJWORK *objw) {
}

static void htDrawEffAttackIce(OBJWORK *objw) {
    sceVu0IVECTOR color;
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *boss;

    if (objw->posi[2] - klonoa->posi[2] > 4000.0f)
        return;
    boss = (OBJWORK *)objw->reg7;
    color[0] = 160;
    color[1] = 160;
    color[2] = 224;
    color[3] = 32;
    func_0012E030(objw->posi, BOSS04(boss)->tex_ice, objw->work, 1, color, 0.5f, BOSS04(boss)->f_ice_scr);
    color[0] = objw->reg4 * 2;
    color[1] = 128;
    color[2] = 128;
    color[3] = 64;
    func_0012E030(objw->posi, BOSS04(boss)->tex_ice, objw->work, 1, color, 1.0f, BOSS04(boss)->f_ice_scr);
}

static void htSetIcicleHeight(htIcicleData *ice) {
    s32 i, j, k;
    s32 n5st, n5ed, n5;

    for (j = 0; j < ice->grid.y_max; j++) {
        for (i = 0; i < ice->grid.x_max; i++)
            ice->grid.height[i][j] = 20.0f;
    }
    n5 = ice->grid.x_max / 5;
    n5st = 0;
    n5ed = n5;
    for (k = 0; k < 5; k++) {
        for (j = 1; j < ice->grid.y_max - 1; j++) {
            for (i = n5st + 1; i < n5ed; i++) {
                switch (ice->exist[k]) {
                    case 1:
                        ice->grid.height[i][j] = -(f32)(htGetRand() % 1000) / 12.0f;
                        break;
                    case 2:
                        ice->grid.height[i][j] = -(f32)(htGetRand() % 1000) / 5.0f;
                        break;
                }
            }
        }
        n5st += n5;
        n5ed += n5;
    }
}

static s32 htGrowIcicleHeight(htIcicleData *ice, htIcicleData *c_ice) {
    s32 i, j;
    f32 now_y, go_y;
    s32 count = 0;

    for (j = 0; j < ice->grid.y_max; j++) {
        for (i = 0; i < ice->grid.x_max; i++) {
            now_y = ice->grid.height[i][j];
            go_y = c_ice->grid.height[i][j];
            if (now_y > go_y) {
                now_y += 0.1f * go_y;
                if (now_y < go_y)
                    now_y = go_y;
                else
                    count++;
                ice->grid.height[i][j] = now_y;
            } else if (now_y < go_y) {
                now_y += 0.1f * go_y;
                if (now_y > go_y)
                    now_y = go_y;
                else
                    count++;
                ice->grid.height[i][j] = now_y;
            }
        }
    }
    return count;
}

static void htAttackIceNull(OBJWORK *objw) {
}

static void htAttackIceInit(OBJWORK *objw) {
    objw->bun0++;
    objw->draw = htDrawAttackIce;
    objw->dreff = htDrawEffAttackIce;
    htSetIcicleHeight((htIcicleData *)objw->reg6);
    objw->reg1 = 0;
}

static void htAttackIceMain(OBJWORK *objw) {
    s32 i;
    // The unused rpos at sp+0x10 is inferred from the paired vectors in htAttackNutJump.
    sceVu0FVECTOR pos, rpos;
    htIcicleData *ice, *c_ice;
    OBJWORK *klonoa = GameGbl.klonoa;
    s32 count;

    ice = objw->work;
    c_ice = (htIcicleData *)objw->reg6;
    objw->reg4 += objw->reg3;
    if (objw->reg4 > 80 || objw->reg4 < 40)
        objw->reg3 *= -1;
    count = htGrowIcicleHeight(ice, c_ice);
    if (objw->reg2 == 0 && count == 0) {
        for (i = 0; i < 5; i++) {
            if (ice->exist[i]) {
                pos[0] = -500.0f + 1000.0f * (i + 1) / 6.0f;
                pos[2] = objw->posi[2];
                if (ice->exist[i] == 1)
                    pos[1] = objw->posi[1] - objw->freg6 + 100.0f;
                else
                    pos[1] = objw->posi[1] - objw->freg6;
                if (htHitCheckKlonoaMe(pos, objw->freg6)) {
                    htKloKasokuDown(objw, (OBJWORK *)objw->reg7);
                    htSoundSEKeyOn(0xC80C80CA0DF07L, objw->posi, 0, NULL);
                    objw->reg2 = 1;
                }
            }
        }
    }
    if (htCheckLen(objw))
        objw->bun0 = 3;
}

static void htAttackIceEnd(OBJWORK *objw) {
    freemem((void *)objw->reg6);
    htDeleteObjwork(objw);
}

void htAttackIce(OBJWORK *objw) {
    if (BOSS04((OBJWORK *)objw->reg7)->f_loop)
        objw->posi[2] -= 68000.0f;
    ObjAttackIceTbl[objw->bun0](objw);
}

static void htDeleteHtObject(void) {
    s32 num = 0;
    OBJWORK *objw;

    while ((objw = OkGetOBJWORKS(7, num, &num)) != NULL) {
        switch (objw->stat1) {
            case 11:
                htBoostRingEnd(objw);
                break;
            case 12:
                htAttackNutEnd(objw);
                break;
            case 15:
                htAttackIceEnd(objw);
                break;
        }
    }
}

void (*ObjBoss04Tbl[])(OBJWORK *) = {
    htBoss04Null,
    htBoss04PuppetWaitInit,
    htBoss04PuppetWait,
    htBoss04Init,
    htBoss04StartInit,
    htBoss04Start,
    htBoss04StartEnd,
    htBoss04MainInitPara,
    htBoss04MainInit,
    htBoss04Main,
    htBoss04PuppetWait2Init,
    htBoss04PuppetWait2,
    htBoss04Main2InitPara,
    htBoss04Start2Init,
    htBoss04Start2,
    htBoss04Start2End,
    htBoss04Main2Init,
    htBoss04Main2,
    htBoss04Main3Init,
    htBoss04Main3,
    htBoss04HitInit,
    htBoss04Hit_LR,
    htBoss04Hit_Center,
    htBoss04Hit2Init,
    htBoss04Hit2_LR,
    htBoss04Hit2_Center,
    htBoss04HitSlowInit,
    htBoss04HitSlow,
    htBoss04HitJumpInit,
    htBoss04HitJump00,
    htBoss04HitJump01,
    htBoss04HitJump02,
    htBoss04FirstEndInit,
    htBoss04FirstEndJump,
    htBoss04FirstEnd,
    htBoss04GameEndInit,
    htBoss04GameEndBefore,
    htBoss04GameEnd,
    htBoss04GameEnd2,
    htBoss04GameEnd3,
    htBoss04GameEnd4,
};

void (*ObjBoss04SubTbl[])(OBJWORK *) = {
    htBoss04SubNull,
    htBoss04SubNormal,
    htBoss04SubAccel,
    htBoss04SubBrake,
    htBoss04SubAccel2,
    htBoss04SubBrake2,
};

void (*ObjBoss04Sub2Tbl[])(OBJWORK *) = {
    htBoss04Sub2Null,
    htBoss04Sub2Atk3RingInitAfterHit,
    htBoss04Sub2Atk3RingInit,
    htBoss04Sub2Atk3RingWait,
    htBoss04Sub2Atk3RingSet,
    htBoss04Sub2Atk3NutsInit,
    htBoss04Sub2Atk3NutsWait,
    htBoss04Sub2Atk3NutsSet,
    htBoss04Sub2Atk4RingInitAfterHit,
    htBoss04Sub2Atk4RingInit,
    htBoss04Sub2Atk4RingWait,
    htBoss04Sub2Atk4RingSet,
    htBoss04Sub2Atk4NutsInit,
    htBoss04Sub2Atk4NutsWait,
    htBoss04Sub2Atk4NutsSet,
    htBoss04Sub2Atk4BMyu00,
    htBoss04Sub2Atk4BMyu01,
    htBoss04Sub2Atk4BMyu02,
    htBoss04Sub2Atk4BMyu03,
    htBoss04Sub2Atk4BMyu04,
    htBoss04Sub2Atk4BMyu05,
};

void (*ObjBoostRingTbl[])(OBJWORK *) = {
    htBoostRingNull,
    htBoostRingInit,
    htBoostRingMain,
    htBoostRingEnd,
};

void (*ObjAttackNutTbl[])(OBJWORK *) = {
    htAttackNutNull,
    htAttackNutJumpInit,
    htAttackNutJump,
    htAttackNutInit,
    htAttackNutMotWait,
    htAttackNutMain,
    htAttackNutEnd,
};

void (*ObjAttackIceTbl[])(OBJWORK *) = {
    htAttackIceNull,
    htAttackIceInit,
    htAttackIceMain,
    htAttackIceEnd,
};
