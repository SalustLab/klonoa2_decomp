#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
} HT_GBL_BOSS;

typedef struct {
    s32 spd[2];
    s32 next[2];
} htRtSpdData;

typedef struct {
    SFXOBJ *sfx_tat;
    SFXOBJ *sfx_tattat;
    long rt_max;
    OBJWORK *z_obake[8];
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR hit_rot;
    s32 fl_jigen[4];
    s32 hit_damage;
    s32 hit_max;
    s32 timer;
    s32 mot_num;
    s32 counter;
    s32 fly_wait;
    s32 bomb_wait;
    s32 fly_pad02;
    s32 fly_inter_def;
    s32 fly_inter;
    s32 fly_pad01;
    s32 n_obake;
    f32 fly_g;
    f32 fly_f02;
    f32 fly_f01;
    f32 fly_f00;
    s32 rt_spd;
    s32 fly_counter;
    s32 set_num;
    s32 set_sub;
    htRtSpdData rt_spd_set[4];
    f32 fall_g;
    f32 fly_dd;
    f32 fly_high;
    f32 fly_y_def;
} htZTatData;

typedef struct {
    SFXOBJ *sfx_obake;
    OBJWORK *boss;
    long rt_max;
    sceVu0FVECTOR offvec;
    s32 life;
    s32 counter;
    s32 timer;
    s32 deb_num;
    s32 rt_spd;
    s32 mot_num;
    s32 o_num;
    s32 r_pad00;
    f32 fall_g;
    f32 rot_y;
    f32 f_pad01;
    f32 f_pad00;
} htZObakeData;

#define TAT(objw) ((htZTatData *)(objw)->work)
#define OBAKE(objw) ((htZObakeData *)(objw)->work)

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjZTatTbl[])(OBJWORK *);
extern void (*ObjZTatSubSbl[])(OBJWORK *);
extern void (*ObjZObakeTbl[])(OBJWORK *);
extern void (*ObjTatBombTbl[])(OBJWORK *);

extern void abSetBosshitA(sceVu0FVECTOR pos);
extern void abSetEnemyBreak(OBJWORK *teki);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern f32 htCalcHeightInter2SpdY(f32 start, f32 end, f32 g, s32 count);
extern s32 htDeleteOkZako(void);
extern s32 htDeleteZakoCmn(void);
extern s32 htHitCheckBalloonCmn2(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckPntLine(sceVu0FVECTOR point, sceVu0FVECTOR pos, sceVu0FVECTOR dir, f32 len, f32 radius);
extern void htJigenControlCmn(s32 *state, s32 count);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern f32 htRotY2TargetSetMuki(OBJWORK *objw, sceVu0FVECTOR pos);
extern s32 htSearchKlonoa2(OBJWORK *objw, s32 spd);
extern void htSetDamageParaCB(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void OkBalloonDie(void);
extern void OkSetSwitchFlag(s32 type, s32 id);
extern OBJWORK *func_00268E40(sceVu0FVECTOR pos);
extern void func_00268FB8(OBJWORK *objw);
extern void func_00268FD0(OBJWORK *objw, f32 length);

static void htZTatSub(OBJWORK *objw);
OBJWORK *htSetZakoObake(OBJWORK *boss, s32 opt);
static void htZObakeDeadEnd(OBJWORK *objw);
void htSetTatBomb(OBJWORK *boss, s32 rt_spd);

void htSetZTat(void) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return;

    TAT(objw)->sfx_tat = GetSfxObjectData(9);
    SetObjClipFlag(TAT(objw)->sfx_tat, 0);
    SetActIp(TAT(objw)->sfx_tat, 1);
    TAT(objw)->sfx_tattat = GetSfxObjectData(12);
    SetObjClipFlag(TAT(objw)->sfx_tattat, 0);
    SetActIp(TAT(objw)->sfx_tattat, 1);
    objw->stat0 = 7;
    objw->stat1 = 21;
    objw->bun0 = 1;
    objw->prty = 1;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    objw->posi[0] = 0.0f;
    objw->posi[1] = 0.0f;
    objw->posi[2] = 0.0f;
    objw->freg0 = 0.0f;
    TAT(objw)->fall_g = 0.4f;
    TAT(objw)->fly_dd = 0.0f;
    TAT(objw)->fly_high = 100.0f;
    TAT(objw)->set_num = 3;
    TAT(objw)->fly_g = -0.05f;
    TAT(objw)->fly_inter_def = 180;

    TAT(objw)->rt_spd_set[0].spd[0] = 0x2400;
    TAT(objw)->rt_spd_set[0].spd[1] = 0x3800;
    TAT(objw)->rt_spd_set[1].spd[0] = 0x1800;
    TAT(objw)->rt_spd_set[1].spd[1] = 0x2C00;
    TAT(objw)->rt_spd_set[2].spd[0] = -TAT(objw)->rt_spd_set[0].spd[0];
    TAT(objw)->rt_spd_set[2].spd[1] = -TAT(objw)->rt_spd_set[1].spd[0];
    TAT(objw)->rt_spd_set[3].spd[0] = -TAT(objw)->rt_spd_set[0].spd[1];
    TAT(objw)->rt_spd_set[3].spd[1] = -TAT(objw)->rt_spd_set[1].spd[1];
    TAT(objw)->rt_spd_set[0].next[0] = 2;
    TAT(objw)->rt_spd_set[0].next[1] = 3;
    TAT(objw)->rt_spd_set[1].next[0] = 2;
    TAT(objw)->rt_spd_set[1].next[1] = 3;
    TAT(objw)->rt_spd_set[2].next[0] = 0;
    TAT(objw)->rt_spd_set[2].next[1] = 1;
    TAT(objw)->rt_spd_set[3].next[0] = 0;
    TAT(objw)->rt_spd_set[3].next[1] = 1;
    TAT(objw)->fl_jigen[0] = 0;
    TAT(objw)->fl_jigen[1] = 0;
    TAT(objw)->fl_jigen[2] = 0;
    TAT(objw)->fl_jigen[3] = 0;
    TAT(objw)->hit_damage = 0;
    TAT(objw)->hit_max = 3;
    htRestartBossLoad(objw, &TAT(objw)->hit_damage);
}

static void htDrawZTat(OBJWORK *objw) {
    htDrawModel2(objw, TAT(objw)->sfx_tat, objw->posi, objw->rot, 1.5f, 1);
}

static void htDrawZTatTat(OBJWORK *objw) {
    htDrawModel2(objw, TAT(objw)->sfx_tattat, objw->posi, objw->rot, 1.5f, 1);
}

static void htZTatRotSet(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 rot;
    f32 target;
    f32 next;

    if (TAT(objw)->hit_rot[1] == 0.0f) {
        rot = objw->rot[1];
        target = htRotY2TargetSetMuki(objw, klonoa->posi);
        next = htReviseRot(objw->rot[1], target, M_PIf / 64.0f);
        if (rot > -M_PI_4f && rot < M_PI_4f) {
            if (next > -M_PI_4f && next < M_PI_4f)
                objw->rot[1] = next;
        } else if (objw->rot[1] < 0.0f) {
            objw->rot[1] = htRotateRot(objw->rot[1], M_PIf / 64.0f);
        } else {
            objw->rot[1] = htRotateRot(objw->rot[1], -M_PIf / 64.0f);
        }
    } else {
        objw->rot[0] = htRotateRot(objw->rot[0], TAT(objw)->hit_rot[0]);
        objw->rot[1] = htRotateRot(objw->rot[1], TAT(objw)->hit_rot[1]);
    }
}

static void htZTatWaitInit(OBJWORK *objw) {
    OkBalloonDie();
    htDeleteZakoCmn();
    objw->bun0++;
}

static void htZTatWait(OBJWORK *objw) {
    if (hr_pt_check() != 0)
        objw->bun0++;
}

static void htZTatWait2(OBJWORK *objw) {
    if (hr_pt_check() == 0)
        objw->bun0++;
}

static void htZTatInit(OBJWORK *objw) {
    s32 i;
    OBJWORK *klonoa = GameGbl.klonoa;

    SetRouteNo(&objw->rtw, klonoa->rtw.rtn);
    TAT(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0x300000);
    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] = -250.0f;
    objw->freg1 = objw->posi[1];
    TAT(objw)->n_obake = 0;
    for (i = 0; i < 3; i++) {
        TAT(objw)->z_obake[i] = htSetZakoObake(objw, i);
        TAT(objw)->n_obake++;
    }
    TAT(objw)->fl_jigen[0] = 1;
    TAT(objw)->fl_jigen[1] = 1;
    TAT(objw)->fly_wait = 200;
    TAT(objw)->bomb_wait = 50;
    htSetDamageParaCB(ht_g_boss, TAT(objw)->hit_damage, TAT(objw)->hit_max, TAT(objw)->hit_max);
    hrRestartBossSave(objw, TAT(objw)->hit_damage);
    objw->draw = htDrawZTat;
    objw->bun0++;
}

static void htZTatStartInit(OBJWORK *objw) {
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], -300.0f, TAT(objw)->fall_g, 60);
    TAT(objw)->rt_spd = 0x7ECC;
    objw->reg0 = 40;
    objw->spd[1] = -120.0f / objw->reg0 - 0.5f * TAT(objw)->fall_g * objw->reg0;
    TAT(objw)->rt_spd = 0x140000 / objw->reg0;
    objw->bun0++;
}

static void htZTatStart(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    MichiMove(&objw->rtw, TAT(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    htZTatRotSet(objw);
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htZTatMainInit(OBJWORK *objw) {
    TAT(objw)->mot_num = 2;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->mot_num);
    TAT(objw)->fly_y_def = objw->posi[1];
    TAT(objw)->fly_high = 50.0f;
    TAT(objw)->fly_dd = 0.0f;
    objw->bun1 = 1;
    objw->bun0++;
}

static void htZTatMain(OBJWORK *objw) {
    htZTatSub(objw);
    if (htHitCheckBalloonCmn2(objw->posi, 50.0f))
        objw->bun0 = 9;
    htHitCheckKlonoaMe(objw->posi, 50.0f);
    htZTatRotSet(objw);
}

static void htZTatHitMeInit(OBJWORK *objw) {
    OBJWORK *obake[8];
    OBJWORK *zako;
    s32 i;
    s32 num = 0;

    for (i = 0; i < TAT(objw)->n_obake; i++) {
        zako = TAT(objw)->z_obake[i];
        if (zako != NULL) {
            obake[num] = zako;
            num++;
        } else {
            obake[num] = NULL;
        }
    }
    // Retail does not guard against an empty list.
    i = htGetRand() % num;
    zako = obake[i];
    zako->bun0 = 3;
    objw->bun0++;
}

static void htZTatHitInit(OBJWORK *objw) {
    TAT(objw)->hit_damage++;
    sceVu0CopyVector(TAT(objw)->tpos, objw->posi);
    objw->freg5 = 2.0f;
    objw->freg6 = 0.0f;
    SetActIp(TAT(objw)->sfx_tat, 7);
    TAT(objw)->hit_rot[1] = M_PIf / 30.0f;
    htSoundSEKeyOn(0xC80C804A0960BL, objw->posi, 0, NULL);
    objw->bun0++;
    if (TAT(objw)->hit_damage >= TAT(objw)->hit_max)
        objw->bun0 = 13;
}

static void htZTatHit(OBJWORK *objw) {
    objw->posi[1] += objw->freg5;
    objw->freg6 += objw->freg5;
    objw->freg5 += TAT(objw)->fall_g;
    if (objw->freg6 > 100.0f) {
        objw->freg5 = -1.5f;
        objw->bun0++;
    }
    htZTatRotSet(objw);
}

static void htZTatHit2(OBJWORK *objw) {
    objw->posi[1] += objw->freg5;
    objw->freg6 += objw->freg5;
    if (objw->posi[1] < TAT(objw)->tpos[1]) {
        TAT(objw)->hit_rot[1] = 0.0f;
        sceVu0CopyVector(objw->posi, TAT(objw)->tpos);
        SetActIp(TAT(objw)->sfx_tat, 2);
        objw->bun0 = 8;
    }
    htZTatRotSet(objw);
}

static void htZTatDeadInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 i;
    s32 inter;
    s32 mcn;
    f32 rate;

    for (i = 0; i < 8; i++)
        htZObakeDeadEnd(TAT(objw)->z_obake[i]);
    TAT(objw)->hit_rot[0] = M_PIf / 70.0f;
    TAT(objw)->hit_rot[1] = M_PIf / 30.0f;
    SetActIp(TAT(objw)->sfx_tat, 7);
    MichiPosi(&objw->rtw, pos);
    objw->freg0 = pos[1] - 25.0f;
    TAT(objw)->fall_g *= 0.3f;
    inter = 120;
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], pos[1], TAT(objw)->fall_g, inter);
    mcn = GetMichinori(&objw->rtw);
    mcn = 0x3A0000 - mcn;
    TAT(objw)->rt_spd = mcn / inter;
    rate = 1.0f / inter;
    TAT(objw)->hit_rot[0] = (M_PIf - objw->rot[0]) * rate;
    TAT(objw)->hit_rot[1] = (M_PI_2f - objw->rot[1]) * rate;
    TAT(objw)->hit_rot[2] = (-M_PI_4f - objw->rot[2]) * rate;
    TAT(objw)->fl_jigen[0] = 0;
    TAT(objw)->fl_jigen[1] = 0;
    TAT(objw)->fl_jigen[2] = 0;
    TAT(objw)->fl_jigen[3] = 0;
    OkBalloonDie();
    htDeleteOkZako();
    objw->bun0 += 2;
}

static void htZTatDead(OBJWORK *objw) {
}

static void htZTatDeadWait(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 mcn;

    MichiMove(&objw->rtw, TAT(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    if (objw->spd[1] > 10.0f)
        objw->spd[1] = 10.0f;
    objw->rot[0] = htRotateRot(objw->rot[0], TAT(objw)->hit_rot[0]);
    objw->rot[1] = htRotateRot(objw->rot[1], TAT(objw)->hit_rot[1]);
    objw->rot[2] = htRotateRot(objw->rot[2], TAT(objw)->hit_rot[2]);
    if (objw->spd[1] > 0.0f && objw->posi[1] > objw->freg0) {
        objw->spd[1] *= -0.8f;
        objw->posi[1] = objw->freg0;
        mcn = GetMichinori(&objw->rtw);
        mcn = 0x3A0000 - mcn;
        mcn = abs(mcn);
        if (mcn < 0x60000)
            objw->bun0++;
    }
}

static void htZTatDeadEnd(OBJWORK *objw) {
    ht_g_boss->f_meter = 0;
    objw->bun0++;
    htSoundSEKeyOn(0xC80C804A09603L, objw->posi, 0, NULL);
    objw->draw = NULL;
    objw->dreff = NULL;
    if (GameGbl.kloLife[0])
        OkSetSwitchFlag(4, 0);
    else
        objw->bun0 = 0;
}

static void htZTatDeadEndWait(OBJWORK *objw) {
    if (hr_pt_check()) {
        objw->reg0 = 240;
        objw->bun0++;
    }
}

static void htZTatDeadEndWait2(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htZTatDeadEndTatEscInit(OBJWORK *objw) {
    objw->draw = htDrawZTatTat;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    SetMichinori(&objw->rtw, 0x450000);
    MichiPosi(&objw->rtw, objw->posi);
    SetActIp(TAT(objw)->sfx_tattat, 8);
    objw->bun0++;
}

static void htZTatDeadEndTatEsc00(OBJWORK *objw) {
    if (GetMichinori(&GameGbl.klonoa->rtw) > 0x2E0000) {
        objw->reg0 = 40;
        SetActIp(TAT(objw)->sfx_tattat, 14);
        objw->bun0++;
    }
}

static void htZTatDeadEndTatEsc01(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        OkSetSwitchFlag(4, 8);
        TAT(objw)->rt_spd = 0x3000;
        objw->spd[1] = -3.0f;
        SetActIp(TAT(objw)->sfx_tattat, 8);
        objw->bun0++;
    }
}

static void htZTatDeadEndTatEsc02(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    // Retail reads the stack slot at 0x0015F108 before MichiPosi fills it.
    if (objw->posi[1] > pos[1])
        objw->spd[1] = -3.0f;
    if (GetMichinori(&objw->rtw) < 0x600000)
        MichiMove(&objw->rtw, TAT(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    if (GetMichinori(&klonoa->rtw) > 0x4C0000)
        objw->bun0++;
}

static void htZTatDeadEndTatEsc03(OBJWORK *objw) {
    objw->bun0++;
    hrRestartBossSave(objw, TAT(objw)->hit_damage);
}

static void htZTatDeadEndTatEsc04(OBJWORK *objw) {
}

static void htZTatDeadEndTatEsc05(OBJWORK *objw) {
}

static void htZTatNull(OBJWORK *objw) {
}

void htZTat(OBJWORK *objw) {
    ObjZTatTbl[objw->bun0](objw);
    htJigenControlCmn(TAT(objw)->fl_jigen, 4);
    htSetDamageParaNow(ht_g_boss, TAT(objw)->hit_damage);
}

static void htZTatSubFly00(OBJWORK *objw) {
    s32 num;
    s32 sub;

    TAT(objw)->fly_counter = TAT(objw)->fly_wait;
    TAT(objw)->mot_num = 2;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->mot_num);
    TAT(objw)->fly_inter = TAT(objw)->fly_inter_def;
    num = TAT(objw)->set_num;
    sub = htGetRand() % 2;
    TAT(objw)->set_sub = sub;
    TAT(objw)->rt_spd = TAT(objw)->rt_spd_set[num].spd[sub];
    TAT(objw)->set_num = TAT(objw)->rt_spd_set[num].next[sub];
    objw->reg0 = htGetRand() & 0xF;
    objw->reg1 = TAT(objw)->bomb_wait + (htGetRand() & 0xF);
    objw->reg2 = 0x1000 + ((htGetRand() & 0x7F) << 4);
    objw->reg3 = 0x2000 + ((htGetRand() & 0x7F) << 4);
    objw->bun1++;
}

static void htZTatSubFly01(OBJWORK *objw) {
    f32 sn;
    f32 dy;

    TAT(objw)->fly_dd = htRotateRot(TAT(objw)->fly_dd, M_PIf / 120.0f);
    sn = sinf(TAT(objw)->fly_dd);
    dy = TAT(objw)->fly_high * sn;
    objw->posi[1] = TAT(objw)->fly_y_def + dy;
    if (TAT(objw)->fly_counter) {
        TAT(objw)->fly_counter--;
    } else if (sn < -0.9f) {
        objw->bun1++;
    }

    objw->reg0--;
    objw->reg1--;
    if (objw->reg0 == 0) {
        SetActIp(TAT(objw)->sfx_tat, 7);
        htSetTatBomb(objw, objw->reg2);
    }
    if (objw->reg1 == 0) {
        SetActIp(TAT(objw)->sfx_tat, 7);
        htSetTatBomb(objw, objw->reg3);
    }
}

static void htZTatSubFly02(OBJWORK *objw) {
    objw->freg0 = objw->posi[1];
    objw->freg1 = TAT(objw)->fly_g;
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], objw->posi[1], objw->freg1, TAT(objw)->fly_inter);
    SetActIp(TAT(objw)->sfx_tat, 3);
    objw->bun1++;
}

static void htZTatSubFly03(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, TAT(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += objw->freg1;
    if (--TAT(objw)->fly_inter == -1)
        objw->bun1 = 1;
}

static void htZTatSubNull(OBJWORK *objw) {
}

static void htZTatSub(OBJWORK *objw) {
    ObjZTatSubSbl[objw->bun1](objw);
}

OBJWORK *htSetZakoObake(OBJWORK *boss, s32 opt) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return NULL;

    OBAKE(objw)->sfx_obake = GetSfxObjectData(703);
    SetObjClipFlag(OBAKE(objw)->sfx_obake, 0);
    SetActIp(OBAKE(objw)->sfx_obake, 1);
    objw->stat0 = 7;
    objw->stat1 = 25;
    objw->bun0 = 1;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    OBAKE(objw)->boss = boss;
    OBAKE(objw)->o_num = opt;
    OBAKE(objw)->rot_y = 0.0f;
    switch (opt) {
        case 0:
            OBAKE(objw)->offvec[0] = 0.0f;
            OBAKE(objw)->offvec[1] = -100.0f;
            OBAKE(objw)->offvec[2] = 0.0f;
            break;
        case 1:
            OBAKE(objw)->offvec[0] = 50.0f;
            OBAKE(objw)->offvec[1] = -50.0f;
            OBAKE(objw)->offvec[2] = 0.0f;
            break;
        case 2:
            OBAKE(objw)->offvec[0] = -50.0f;
            OBAKE(objw)->offvec[1] = -50.0f;
            OBAKE(objw)->offvec[2] = 0.0f;
            break;
        case 3:
            OBAKE(objw)->offvec[0] = 0.0f;
            OBAKE(objw)->offvec[1] = -50.0f;
            OBAKE(objw)->offvec[2] = 50.0f;
            break;
        case 4:
            OBAKE(objw)->offvec[0] = 0.0f;
            OBAKE(objw)->offvec[1] = -50.0f;
            OBAKE(objw)->offvec[2] = -50.0f;
            break;
    }
    OBAKE(objw)->fall_g = 0.4f;
    OBAKE(objw)->life = 3;
    return objw;
}

static void htDrawZObake(OBJWORK *objw) {
    htDrawModel2(objw, OBAKE(objw)->sfx_obake, objw->posi, objw->rot, 1.5f, 1);
}

static void htZObakeInit(OBJWORK *objw) {
    SetActIp(OBAKE(objw)->sfx_obake, 2);
    objw->draw = htDrawZObake;
    objw->bun0++;
}

static void htZObakeMain(OBJWORK *objw) {
    sceVu0FMATRIX lmat;
    sceVu0FVECTOR tvec;
    OBJWORK *boss = OBAKE(objw)->boss;
    f32 rot;

    rot = htRotateRot(boss->rot[1], OBAKE(objw)->rot_y);
    sceVu0UnitMatrix(lmat);
    sceVu0RotMatrixY(lmat, lmat, rot);
    sceVu0ApplyMatrix(tvec, lmat, OBAKE(objw)->offvec);
    objw->posi[0] = boss->posi[0] + tvec[0];
    objw->posi[1] = boss->posi[1] + tvec[1];
    objw->posi[2] = boss->posi[2] + tvec[2];
    sceVu0CopyVector(objw->rot, boss->rot);
    OBAKE(objw)->rot_y = htRotateRot(OBAKE(objw)->rot_y, M_PIf / 80.0f);
    if (htHitCheckBalloonCmn2(objw->posi, 50.0f)) {
        objw->bun0 = 3;
        boss->bun0 = 10;
    }
}

static void htZObakeDeadInit(OBJWORK *objw) {
    abSetBosshitA(objw->posi);
    objw->bun0++;
}

static void htZObakeDead(OBJWORK *objw) {
    objw->reg0 = 1;
    objw->bun0++;
}

static void htZObakeDeadWait(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htZObakeDeadEnd(OBJWORK *objw) {
    s32 num;
    OBJWORK *boss;

    if (objw != NULL) {
        boss = OBAKE(objw)->boss;
        num = OBAKE(objw)->o_num;
        TAT(boss)->z_obake[num] = NULL;
        abSetEnemyBreak(objw);
        EraseSfxObject(OBAKE(objw)->sfx_obake);
        htDeleteObjwork(objw);
    }
}

static void htZObakeNull(OBJWORK *objw) {
}

void htZObake(OBJWORK *objw) {
    ObjZObakeTbl[objw->bun0](objw);
}

void htSetTatBomb(OBJWORK *boss, s32 rt_spd) {
    OBJWORK *objw;
    OBJWORK *klonoa;
    s32 mcn;

    objw = htGetObjworkMem(0);
    if (objw == NULL)
        return;

    objw->reg7 = (s32)GetSfxObjectData(147);
    SetObjClipFlag((SFXOBJ *)objw->reg7, 0);
    SetActIp((SFXOBJ *)objw->reg7, 1);
    objw->stat0 = 7;
    objw->stat1 = 33;
    objw->bun0 = 1;
    objw->freg5 = 0.0f;
    objw->freg7 = 0.1f;
    objw->reg2 = 0;
    SetRouteNo(&objw->rtw, boss->rtw.rtn);
    objw->reg6 = (s32)boss;
    objw->reg5 = 0;
    klonoa = GameGbl.klonoa;
    objw->reg3 = GetMichinori(&klonoa->rtw);
    objw->reg1 = rt_spd;
    mcn = GetMichinori(&boss->rtw);
    SetMichinori(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, objw->posi);
    objw->posi[1] = boss->posi[1];
}

static void htDrawTatBomb(OBJWORK *objw) {
    htDrawModel2(objw, (SFXOBJ *)objw->reg7, objw->posi, objw->rot, 2.0f, 1);
}

static void func_0015FAA8(OBJWORK *objw) {
}

static void func_0015FAB0(OBJWORK *objw) {
    objw->reg4 = htSearchKlonoa2(objw, objw->reg1);
    objw->draw = htDrawTatBomb;
    htSoundSEKeyOn(0xC80C804A0960DL, objw->posi, 0, NULL);
    objw->bun0++;
}

static void func_0015FB20(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 mcn;

    mcn = GetMichinori(&objw->rtw);
    if (mcn < 0x175000)
        objw->reg4 *= -1;
    else if (mcn > 0x4C0000)
        objw->reg4 *= -1;

    MichiMove(&objw->rtw, objw->reg4);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += objw->freg7;
    if (objw->posi[1] > pos[1] && objw->spd[1] > 0.0f) {
        objw->reg5++;
        objw->spd[1] *= -0.5f;
        if (objw->reg5 >= 2)
            objw->bun0 = 3;
    }
}

static void func_0015FC20(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    sceVu0IVECTOR color;
    OBJWORK *fire;

    objw->draw = NULL;
    objw->reg0 = 40;
    // Retail still writes both locals before creating the fire effect.
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    color[0] = 128;
    color[1] = 0;
    color[2] = 0;
    color[3] = 128;
    fire = func_00268E40(objw->posi);
    if (fire != NULL) {
        objw->reg2 = (s32)fire;
        func_00268FD0(fire, 200.0f);
    }
    objw->freg5 = 40.0f;
    abSetEnemyBreak(objw);
    htSoundSEKeyOn(0xC80C804A0960CL, objw->posi, 0, NULL);
    objw->bun0++;
}

static void func_0015FCE0(OBJWORK *objw) {
    sceVu0FVECTOR line_vec;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR pnt;
    f32 len;
    f32 hit_wid;
    OBJWORK *klonoa;

    len = objw->freg5;
    objw->freg5 += 4.0f;
    hit_wid = 40.0f;
    klonoa = GameGbl.klonoa;
    pnt[0] = klonoa->posi[0];
    pnt[1] = klonoa->posi[1] - 50.0f;
    pnt[2] = klonoa->posi[2];
    line_vec[0] = 0.0f;
    line_vec[1] = -1.0f;
    line_vec[2] = 0.0f;
    if (htHitCheckPntLine(pnt, objw->posi, line_vec, len, hit_wid) == 1) {
        GetMichiVec(&klonoa->rtw, spd);
        sceVu0Normalize(spd, spd);
        sceVu0Normalize(line_vec, line_vec);
        if (sceVu0InnerProduct(spd, line_vec) < 0.0f)
            klonoa->hitram |= 2;
        else
            klonoa->hitram |= 1;
    }
    if (objw->reg0-- == 0)
        objw->bun0 = 5;
}

static void func_0015FE00(OBJWORK *objw) {
    if (objw->reg2)
        func_00268FB8((OBJWORK *)objw->reg2);
    EraseSfxObject((SFXOBJ *)objw->reg7);
    htDeleteObjwork(objw);
}

static void func_0015FE40(OBJWORK *objw) {
}

void func_0015FE48(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg6;

    if (TAT(boss)->hit_damage >= TAT(boss)->hit_max)
        objw->bun0 = 5;
    ObjTatBombTbl[objw->bun0](objw);
}

void (*ObjZTatTbl[])(OBJWORK *) = {
    htZTatNull,
    htZTatWaitInit,
    htZTatWait,
    htZTatWait2,
    htZTatInit,
    htZTatStartInit,
    htZTatStart,
    htZTatMainInit,
    htZTatMain,
    htZTatHitMeInit,
    htZTatHitInit,
    htZTatHit,
    htZTatHit2,
    htZTatDeadInit,
    htZTatDead,
    htZTatDeadWait,
    htZTatDeadEnd,
    htZTatDeadEndWait,
    htZTatDeadEndWait2,
    htZTatDeadEndTatEscInit,
    htZTatDeadEndTatEsc00,
    htZTatDeadEndTatEsc01,
    htZTatDeadEndTatEsc02,
    htZTatDeadEndTatEsc03,
    htZTatDeadEndTatEsc04,
};

void (*ObjZTatSubSbl[])(OBJWORK *) = {
    htZTatSubNull,
    htZTatSubFly00,
    htZTatSubFly01,
    htZTatSubFly02,
    htZTatSubFly03,
};

void (*ObjZObakeTbl[])(OBJWORK *) = {
    htZObakeNull,
    htZObakeInit,
    htZObakeMain,
    htZObakeDeadInit,
    htZObakeDead,
    htZObakeDeadWait,
    htZObakeDeadEnd,
};

void (*ObjTatBombTbl[])(OBJWORK *) = {
    func_0015FE40,
    func_0015FAB0,
    func_0015FB20,
    func_0015FC20,
    func_0015FCE0,
    func_0015FE00,
};
