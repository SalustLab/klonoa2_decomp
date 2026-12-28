#include "ht_bcommon.h"
#include "harada/hr_pall.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"
#include "taka/tk_effect.h"

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
} HT_GBL_BOSS;

typedef struct {
    SFXOBJ *sfx_tat;
    SFXOBJ *sfx_head;
    OBJWORK *p_pa;
    OBJWORK *bomb;
    s32 wait_attack_ready;
    s32 wait_attack_end;
    s32 wait_hit;
    s32 me_num;
    s32 life;
    s32 counter;
    s32 timer;
    s32 deb_num;
    s32 rt_spd;
    s32 rt_max;
    s32 n_mot;
    s32 f_act;
    f32 fall_g;
    f32 klo_rot_y;
    f32 tat_rot;
    f32 f_pad00;
} htZTat2Data;

typedef struct {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vec;
} htSharpSmokeData;

typedef struct {
    OBJWORK *ptat2[8];
    s32 hit_damage;
    s32 hit_max;
    s32 ss_timer;
    s32 f_smoke;
    s32 fl_jigen[4];
    htSharpSmokeData ss[8];
} htZTat2PaData;

typedef struct {
    SFXOBJ *sfx_bomb;
    SFXOBJ *sfx_pad00;
    OBJWORK *tat_pa;
    OBJWORK *tat;
    f32 flaer_range;
    f32 flaer_range_dd;
    f32 flaer_range_dd_len;
    f32 flaer_range_def;
    f32 flaer_hit_range;
    f32 fall_g;
    f32 sfx_scale;
    f32 fl_pad00;
    htSndData se_tame;
} htZTat2BombData;

#define PA(objw) ((htZTat2PaData *)(objw)->work)
#define TAT(objw) ((htZTat2Data *)(objw)->work)
#define BOMB(objw) ((htZTat2BombData *)(objw)->work)

extern HT_GBL_BOSS *ht_g_boss;
extern void (*ObjZTat2PaTbl[])(OBJWORK *);
extern void (*ObjZTat2Tbl[])(OBJWORK *);
extern void (*ObjZTat2SubTbl[])(OBJWORK *);
extern void (*ObjZTat2BombTbl[])(OBJWORK *);

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetBosshitA(sceVu0FVECTOR pos);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetEnemyBreak(OBJWORK *teki);
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern s32 htDeleteGimmCmn(void);
extern s32 htDeleteOkZako(void);
extern void htDrawModel3(OBJWORK *objw, SFXOBJ *sfx, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 scale, s32 condition, s32 lnum);
extern s32 htHitCheckBalloonCmn3NonDel(sceVu0FVECTOR pos, f32 range);
extern OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 radius);
extern void htJigenControlCmn(s32 *state, s32 count);
extern void htRestartBossLoad(OBJWORK *objw, s32 *damage);
extern f32 htRotY2TargetSetMuki(OBJWORK *objw, sceVu0FVECTOR pos);
extern void htSetDamageParaCB(HT_GBL_BOSS *gboss, s32 damage, s32 max, s32 meter);
extern void htSetDamageParaNow(HT_GBL_BOSS *gboss, s32 damage);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htSoundSEPitch(htSndData *data, s32 pitch);
extern void OkBalloonDie(void);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *work);
extern void OkSetSwitchFlag(s32 type, s32 id);

OBJWORK *htSetZTat2(sceVu0FVECTOR pos, OBJWORK *pa, s32 num);
static void htZTat2DeadEnd(OBJWORK *objw);
static void htZTat2Sub(OBJWORK *objw);
OBJWORK *htSetZTat2Bomb(sceVu0FVECTOR pos, OBJWORK *pa);
static void htZTat2BombEnd(OBJWORK *objw);

// htFVECTOR_SET
static void func_0015FEA0(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    SETVEC(vec, x, y, z, w);
}

// htKtSharpSmokeSet
static void func_0015FEB8(OBJWORK *objw) {
    func_0015FEA0(PA(objw)->ss[0].pos, 155.0f, -13.0f, -375.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[0].vec, 44.0f, -264.0f, -100.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[1].pos, -147.0f, -13.0f, -350.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[1].vec, -49.0f, -403.0f, -96.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[2].pos, -354.0f, -13.0f, -151.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[2].vec, -62.0f, -413.0f, -15.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[3].pos, -353.0f, -13.0f, 151.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[3].vec, -91.0f, -405.0f, 41.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[4].pos, -152.0f, -13.0f, 367.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[4].vec, -36.0f, -314.0f, 84.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[5].pos, 147.0f, -13.0f, 356.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[5].vec, 29.0f, -322.0f, 52.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[6].pos, 360.0f, -13.0f, 147.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[6].vec, 53.0f, -322.0f, 20.0f, 0.0f);
    func_0015FEA0(PA(objw)->ss[7].pos, 360.0f, -13.0f, -147.0f, 1.0f);
    func_0015FEA0(PA(objw)->ss[7].vec, 54.0f, -322.0f, -23.0f, 0.0f);
}

// htKtSharpSmokeCheck
static void func_00160160(OBJWORK *objw) {
    s32 index[8];
    // The 0x20-byte local at sp+0x20 fits one smoke record below saved s0.
    htSharpSmokeData smoke;
    CAM_WORK *cam;
    s32 n, i, pick;

    if (!PA(objw)->f_smoke)
        return;
    PA(objw)->ss_timer--;
    if (PA(objw)->ss_timer != 0)
        return;
    PA(objw)->ss_timer = 20 + (htGetRand() & 0x3F);
    cam = &GameGbl.cam;
    n = 0;
    for (i = 0; i < 8; i++) {
        sceVu0CopyVector(smoke.pos, PA(objw)->ss[i].pos);
        sceVu0SubVector(smoke.pos, smoke.pos, cam->posi);
        if (sceVu0InnerProduct(smoke.pos, smoke.pos) > 500000.0f) {
            index[n++] = i;
        }
    }
    if (n) {
        pick = index[htGetRand() % n];
        sceVu0CopyVector(EffectParamObj.smokePos, PA(objw)->ss[pick].pos);
        sceVu0CopyVector(EffectParamObj.smokeDirec, PA(objw)->ss[pick].vec);
        TkAddEffect(17);
    }
}

void func_001602C8(void) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return;
    objw->stat0 = 7;
    objw->stat1 = 23;
    objw->bun0 = 1;
    PA(objw)->fl_jigen[0] = 1;
    PA(objw)->fl_jigen[1] = 0;
    PA(objw)->fl_jigen[2] = 0;
    PA(objw)->fl_jigen[3] = 0;
    PA(objw)->f_smoke = 0;
    PA(objw)->ss_timer = 120 + (htGetRand() & 0x3F);
    func_0015FEB8(objw);
    PA(objw)->hit_damage = 0;
    PA(objw)->hit_max = 6;
    htRestartBossLoad(objw, &PA(objw)->hit_damage);
}

void htDrawZTat2Pa(OBJWORK *objw) {
}

static void htZTat2PaPuppetWaitInit(OBJWORK *objw) {
    objw->bun0++;
}

static void htZTat2PaPuppetWait(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

static void htZTat2PaInitInit(OBJWORK *objw) {
    PA(objw)->f_smoke = 1;
    htSetDamageParaCB(ht_g_boss, PA(objw)->hit_damage, PA(objw)->hit_max, PA(objw)->hit_max);
    hrRestartBossSave(objw, PA(objw)->hit_damage);
    objw->bun0++;
}

static void htZTat2PaInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    f32 radius = 300.0f;
    f32 rot = 0.0f;
    s32 i;

    pos[1] = 100.0f;
    for (i = 0; i < 8; i++) {
        pos[0] = radius * cosf(rot);
        pos[2] = radius * sinf(rot);
        PA(objw)->ptat2[i] = htSetZTat2(pos, objw, i);
        rot = htRotateRot(rot, M_PIf / 4.0f);
    }
    objw->draw = htDrawZTat2Pa;
    objw->bun0++;
}

static void htZTat2PaZakoWaitInit(OBJWORK *objw) {
    objw->reg0 = 60;
    objw->bun0++;
}

static void htZTat2PaZakoWait(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        PA(objw)->fl_jigen[1] = 1;
        PA(objw)->fl_jigen[2] = 1;
        PA(objw)->fl_jigen[3] = 1;
        objw->bun0++;
    }
}

static void htZTat2PaMain(OBJWORK *objw) {
    s32 tbl[32] = {
        0, 0, 0, 0, 0, 0, 0, 7,
        1, 1, 1, 1, 1, 1, 1, 6,
        2, 2, 2, 2, 2, 2, 5, 5,
        3, 3, 3, 3, 4, 4, 4, 4
    };
    s32 count = 3;
    s32 num;
    OBJWORK *tat;

    while (count) {
        count--;
        num = tbl[htGetRand() & 0x1F];
        tat = PA(objw)->ptat2[num];
        if (tat != NULL && !TAT(tat)->f_act) {
            if (htGetRand() & 3)
                TAT(tat)->f_act |= 2;
            else
                TAT(tat)->f_act |= 1;
            count = 0;
        }
    }
    objw->bun0++;
}

static void htZTat2PaWait2Init(OBJWORK *objw) {
    objw->reg0 = htGetRand() % 20 + 5;
    objw->bun0++;
}

static void htZTat2PaWait2(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0 = 7;
    if (PA(objw)->hit_damage >= PA(objw)->hit_max)
        objw->bun0 = 10;
}

static void htZTat2PaPuppetWait2Init(OBJWORK *objw) {
    s32 i;

    PA(objw)->fl_jigen[0] = 1;
    PA(objw)->fl_jigen[1] = 0;
    PA(objw)->fl_jigen[2] = 0;
    PA(objw)->fl_jigen[3] = 0;
    OkBalloonDie();
    htDeleteOkZako();
    for (i = 0; i < 8; i++)
        PA(objw)->ptat2[i]->bun0 = 8;
    objw->draw = NULL;
    objw->dreff = NULL;
    objw->reg0 = 120;
    objw->bun0++;
}

static void htZTat2PaPuppetWait2A(OBJWORK *objw) {
    s32 count = 8;
    s32 i;
    OBJWORK *tat;

    for (i = 0; i < 8; i++) {
        tat = PA(objw)->ptat2[i];
        if (tat != NULL && tat->posi[1] > 100.0f)
            count--;
    }
    if (count == 0) {
        for (i = 0; i < 8; i++) {
            tat = PA(objw)->ptat2[i];
            if (tat != NULL)
                htZTat2DeadEnd(tat);
        }
        PA(objw)->f_smoke = 0;
        objw->reg0 = 60;
        objw->bun0++;
    }
}

static void htZTat2PaPuppetWait2B(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htZTat2PaPuppetWait2C(OBJWORK *objw) {
    ht_g_boss->f_meter = 0;
    OkSetSwitchFlag(4, 0);
    objw->bun0++;
}

static void htZTat2PaPuppetWait2D(OBJWORK *objw) {
    if (hr_pt_check()) {
        htDeleteGimmCmn();
        objw->bun0++;
    }
}

static void htZTat2PaPuppetWait2E(OBJWORK *objw) {
    if (!hr_pt_check())
        objw->bun0++;
}

// These retail handlers return immediately.
void htZTat2PaPuppetWait2F(OBJWORK *objw) {
}

void htZTat2PaNull(OBJWORK *objw) {
}

void htZTat2Pa(OBJWORK *objw) {
    ObjZTat2PaTbl[objw->bun0](objw);
    func_00160160(objw);
    htSetDamageParaNow(ht_g_boss, PA(objw)->hit_damage);
    htJigenControlCmn(PA(objw)->fl_jigen, 4);
}

OBJWORK *htSetZTat2(sceVu0FVECTOR pos, OBJWORK *pa, s32 num) {
    OBJWORK *objw;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return NULL;

    TAT(objw)->sfx_tat = GetSfxObjectData(11);
    SetObjClipFlag(TAT(objw)->sfx_tat, 0);
    SetActIp(TAT(objw)->sfx_tat, 1);
    TAT(objw)->sfx_head = GetSfxObjectData(15);
    SetObjClipFlag(TAT(objw)->sfx_head, 0);
    SetActIp(TAT(objw)->sfx_head, 1);
    objw->stat0 = 7;
    objw->stat1 = 22;
    objw->bun0 = 1;
    objw->rtw.rtp = GetMichiAdrs(klonoa->rtw.rtn);
    TAT(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, TAT(objw)->rt_max / 2);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    objw->freg0 = 0.0f;
    TAT(objw)->fall_g = 0.4f;
    TAT(objw)->life = 3;
    TAT(objw)->p_pa = pa;
    TAT(objw)->me_num = num;
    TAT(objw)->wait_attack_ready = 240;
    TAT(objw)->wait_attack_end = 60;
    return objw;
}

static void htDrawZTat2(OBJWORK *objw) {
    htDrawModel3(objw, TAT(objw)->sfx_tat, objw->posi, objw->rot, 1.0f, 1, 1);
}

static void htDrawZTat2H(OBJWORK *objw) {
    htDrawModel3(objw, TAT(objw)->sfx_head, objw->posi, objw->rot, 1.0f, 1, 1);
}

void htDrawEffZTat2(OBJWORK *objw) {
}

static void htZTat2Init(OBJWORK *objw) {
    objw->draw = htDrawZTat2;
    objw->dreff = htDrawEffZTat2;
    objw->bun0++;
}

static void htZTat2WaitInit(OBJWORK *objw) {
    TAT(objw)->f_act = 0;
    TAT(objw)->n_mot = 3;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
    objw->bun0++;
    objw->draw = htDrawZTat2H;
}

static void htZTat2Wait(OBJWORK *objw) {
    if (TAT(objw)->f_act) {
        objw->draw = htDrawZTat2;
        objw->bun0++;
    }
}

static void htZTat2MainInit(OBJWORK *objw) {
    TAT(objw)->n_mot = 8;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
    objw->freg0 = objw->posi[1];
    objw->spd[1] = -12.0f;
    objw->bun1 = 1;
    objw->bun0++;
    if (TAT(objw)->f_act & 2)
        objw->bun1 = 8;
    htSoundSEKeyOn(0x6406406A0A607L, objw->posi, 0, NULL);
}

static void htZTat2Main(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    OBJWORK *balloon;

    htZTat2Sub(objw);
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    balloon = htHitCheckBalloonCmn6(objw->posi, vec, 180.0f, 50.0f);
    if (balloon != NULL) {
        OkInitBalloonHitDead(balloon, balloon->work);
        objw->bun0 = 6;
    }
}

static void htZTat2HitInit(OBJWORK *objw) {
    OBJWORK *pa = TAT(objw)->p_pa;

    PA(pa)->hit_damage++;
    if (TAT(objw)->bomb != NULL) {
        TAT(objw)->bomb->bun0 = 7;
        TAT(objw)->bomb = NULL;
    }
    abSetBosshitA(objw->posi);
    TAT(objw)->n_mot = 6;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
    htSoundSEKeyOn(0xC80C804A0A600L, objw->posi, 0, NULL);
    objw->reg0 = 180;
    objw->bun1 = 9;
    objw->bun0++;
}

static void htZTat2Hit(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    OBJWORK *balloon;

    htZTat2Sub(objw);
    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    balloon = htHitCheckBalloonCmn6(objw->posi, vec, 180.0f, 50.0f);
    if (balloon != NULL) {
        balloon->spd[0] = -balloon->spd[0];
        balloon->spd[1] = -balloon->spd[1];
        balloon->spd[2] = -balloon->spd[2];
        abSetEbWaveA(balloon->posi, 1.0f);
    }
}

static void htZTat2DeadInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    objw->spd[1] = 0.0f;
    if (TAT(objw)->bomb != NULL)
        htZTat2BombEnd(TAT(objw)->bomb);
    MichiPosi(&objw->rtw, pos);
    objw->freg0 = 100.0f;
    objw->bun0++;
}

static void htZTat2Dead(OBJWORK *objw) {
    if (objw->posi[1] > objw->freg0)
        return;
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
}

static void htZTat2DeadWait(OBJWORK *objw) {
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htZTat2DeadEnd(OBJWORK *objw) {
    OBJWORK *pa = TAT(objw)->p_pa;
    s32 num = TAT(objw)->me_num;

    PA(pa)->ptat2[num] = NULL;
    EraseSfxObject(TAT(objw)->sfx_tat);
    htDeleteObjwork(objw);
}

void htZTat2Null(OBJWORK *objw) {
}

void htZTat2(OBJWORK *objw) {
    TAT(objw)->klo_rot_y = htRotY2TargetSetMuki(objw, GameGbl.klonoa->posi);
    objw->rot[1] = htRotateRot(TAT(objw)->klo_rot_y, TAT(objw)->tat_rot);
    ObjZTat2Tbl[objw->bun0](objw);
}

static void htZTat2SubAttack00(OBJWORK *objw) {
    s32 before;
    s32 after;

    objw->posi[1] += objw->spd[1];
    before = objw->spd[1] < 0.0f ? -1 : 1;
    objw->spd[1] += TAT(objw)->fall_g;
    after = objw->spd[1] < 0.0f ? -1 : 1;
    if (before * after < 0)
        objw->bun1++;
}

static void htZTat2SubAttack01(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    TAT(objw)->n_mot = 2;
    SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
    sceVu0CopyVector(pos, objw->posi);
    pos[1] -= 150.0f;
    TAT(objw)->bomb = htSetZTat2Bomb(pos, TAT(objw)->p_pa);
    objw->bun1++;
}

static void htZTat2SubAttack02(OBJWORK *objw) {
    if (htCheckActEnd(TAT(objw)->sfx_tat)) {
        TAT(objw)->n_mot++;
        SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
        objw->reg0 = TAT(objw)->wait_attack_ready + (htGetRand() & 0x1F);
        objw->bun1++;
    }
}

static void htZTat2SubAttack03(OBJWORK *objw) {
    if (objw->reg0-- == 0) {
        TAT(objw)->n_mot++;
        SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
        objw->reg0 = TAT(objw)->wait_attack_end;
        objw->bun1++;
    }
}

static void htZTat2SubAttack04(OBJWORK *objw) {
    if (GetActCnt(TAT(objw)->sfx_tat) == 35.0f && TAT(objw)->bomb != NULL) {
        TAT(objw)->bomb->bun0 = 4;
        TAT(objw)->bomb = NULL;
    }
    if (htCheckActEnd(TAT(objw)->sfx_tat)) {
        TAT(objw)->n_mot++;
        SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
        objw->bun1++;
    }
}

static void htZTat2SubAttack05(OBJWORK *objw) {
    if (htCheckActEnd(TAT(objw)->sfx_tat)) {
        TAT(objw)->n_mot = 3;
        SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
        objw->bun1++;
    }
}

static void htZTat2SubAttackEnd(OBJWORK *objw) {
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    if (objw->posi[1] > objw->freg0) {
        objw->posi[1] = objw->freg0;
        objw->bun1 = 0;
        objw->bun0 = 2;
    }
}

static void htZTat2SubHit00(OBJWORK *objw) {
    if (htCheckActEnd(TAT(objw)->sfx_tat)) {
        TAT(objw)->n_mot++;
        SetActIp(TAT(objw)->sfx_tat, TAT(objw)->n_mot);
        htSoundSEKeyOn(0xC80C806A0A60DL, objw->posi, 0, NULL);
        objw->bun1++;
    }
}

static void htZTat2SubHit01(OBJWORK *objw) {
    TAT(objw)->tat_rot = htRotateRot(TAT(objw)->tat_rot, M_PIf / 40.0f);
    if (objw->reg0-- == 0)
        objw->bun1++;
}

static void htZTat2SubHit02(OBJWORK *objw) {
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    TAT(objw)->tat_rot = htRotateRot(TAT(objw)->tat_rot, M_PIf / 40.0f);
    if (objw->posi[1] > objw->freg0) {
        objw->posi[1] = objw->freg0;
        objw->bun1++;
    }
}

static void htZTat2SubHit03(OBJWORK *objw) {
    TAT(objw)->tat_rot = htRotateRot(TAT(objw)->tat_rot, M_PIf / 40.0f);
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += TAT(objw)->fall_g;
    if (objw->posi[1] > objw->freg0) {
        TAT(objw)->tat_rot = 0.0f;
        objw->posi[1] = objw->freg0;
        objw->bun1 = 0;
        objw->bun0 = 2;
    }
}

void htZTat2SubNull(OBJWORK *objw) {
}

static void htZTat2Sub(OBJWORK *objw) {
    ObjZTat2SubTbl[objw->bun1](objw);
}

OBJWORK *htSetZTat2Bomb(sceVu0FVECTOR pos, OBJWORK *pa) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL)
        return NULL;

    objw->stat0 = 7;
    objw->stat1 = 37;
    objw->bun0 = 1;
    BOMB(objw)->sfx_bomb = GetSfxObjectData(147);
    SetObjClipFlag(BOMB(objw)->sfx_bomb, 0);
    SetActIp(BOMB(objw)->sfx_bomb, 1);
    sceVu0CopyVector(objw->posi, pos);
    BOMB(objw)->flaer_range_def = 30.0f;
    BOMB(objw)->flaer_range = BOMB(objw)->flaer_range_def;
    BOMB(objw)->flaer_range_dd = 0.0f;
    BOMB(objw)->flaer_range_dd_len = 10.0f;
    BOMB(objw)->flaer_hit_range = 35.0f;
    BOMB(objw)->fall_g = 0.4f;
    BOMB(objw)->sfx_scale = 0.01f;
    BOMB(objw)->tat_pa = pa;
    return objw;
}

static void htDrawZTat2Bomb(OBJWORK *objw) {
    htDrawModel2(objw, BOMB(objw)->sfx_bomb, objw->posi, objw->rot, BOMB(objw)->sfx_scale, 8);
}

static void htDrawEffZTat2Bomb(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;

    c0[0] = 255;
    c0[1] = 255;
    c0[2] = 64;
    c0[3] = 128;
    c1[0] = 0;
    c1[1] = 0;
    c1[2] = 0;
    c1[3] = 64;
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, BOMB(objw)->sfx_scale * 0.5f * BOMB(objw)->flaer_range, c0, c1, -60.0f);
}

static void htZTat2BombInit(OBJWORK *objw) {
    objw->draw = htDrawZTat2Bomb;
    objw->dreff = htDrawEffZTat2Bomb;
    objw->bun0++;
}

static void htZTat2BombMainInit(OBJWORK *objw) {
    htSoundSEKeyOn(0x6406407A0A603L, objw->posi, 0, &BOMB(objw)->se_tame);
    objw->reg1 = -500;
    htSoundSEPitch(&BOMB(objw)->se_tame, objw->reg1);
    objw->reg0 = 300;
    objw->bun0++;
}

static void htZTat2BombMain(OBJWORK *objw) {
    f32 dd = BOMB(objw)->flaer_range_dd;
    f32 range;

    dd = htRotateRot(dd, M_PIf / 20.0f);
    BOMB(objw)->flaer_range_dd = dd;
    range = BOMB(objw)->flaer_range_dd_len * sinf(dd);
    BOMB(objw)->flaer_range = range + BOMB(objw)->flaer_range_def;
    objw->reg1 += 4;
    htSoundSEPitch(&BOMB(objw)->se_tame, objw->reg1);
    BOMB(objw)->sfx_scale += 1.0f / 60.0f;
    if (BOMB(objw)->sfx_scale > 3.0f)
        BOMB(objw)->sfx_scale = 3.0f;
}

static void htZTat2BombAttackInit(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    OBJWORK *klonoa = GameGbl.klonoa;

    vec[0] = klonoa->posi[0] - objw->posi[0];
    vec[1] = 0.0f;
    vec[2] = klonoa->posi[2] - objw->posi[2];
    sceVu0Normalize(vec, vec);
    vec[0] *= 4.0f;
    vec[2] *= 4.0f;
    vec[1] = 0.0f;
    sceVu0CopyVector(objw->spd, vec);
    htSoundSEKeyOn(0xC80C806A0A606L, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&BOMB(objw)->se_tame);
    objw->bun0++;
}

static void htZTat2BombAttackBefore(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += BOMB(objw)->fall_g;
    if (objw->posi[1] > -100.0f) {
        objw->spd[1] = 0.0f;
        objw->posi[1] = -100.0f;
        objw->reg0 = 120;
        objw->bun0++;
    }
}

static void htZTat2BombAttack(OBJWORK *objw) {
    OBJWORK *pa = BOMB(objw)->tat_pa;

    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (objw->reg0-- == 0)
        objw->bun0 = 7;
    if (PA(pa)->hit_damage < PA(pa)->hit_max) {
        htHitCheckKlonoaMe(objw->posi, BOMB(objw)->flaer_hit_range);
        if (htHitCheckBalloonCmn3NonDel(objw->posi, 80.0f)) {
            abSetEnemyBreak(objw);
            objw->bun0 = 9;
        }
    } else {
        objw->bun0 = 9;
    }
}

static void htZTat2BombEndInit(OBJWORK *objw) {
    objw->reg0 = 120;
    objw->bun0++;
}

static void htZTat2BombEndWait(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    BOMB(objw)->sfx_scale -= 0.03f;
    if (BOMB(objw)->sfx_scale < 0.001f)
        BOMB(objw)->sfx_scale = 0.001f;
    if (objw->reg0-- == 0)
        objw->bun0++;
}

static void htZTat2BombEnd(OBJWORK *objw) {
    htSoundSEKeyOFF(&BOMB(objw)->se_tame);
    if (BOMB(objw)->sfx_bomb != NULL)
        EraseSfxObject(BOMB(objw)->sfx_bomb);
    htDeleteObjwork(objw);
}

void htZTat2BombNull(OBJWORK *objw) {
}

void htZTat2Bomb(OBJWORK *objw) {
    ObjZTat2BombTbl[objw->bun0](objw);
}

void (*ObjZTat2PaTbl[])(OBJWORK *) = {
    htZTat2PaNull,
    htZTat2PaPuppetWaitInit,
    htZTat2PaPuppetWait,
    htZTat2PaInitInit,
    htZTat2PaInit,
    htZTat2PaZakoWaitInit,
    htZTat2PaZakoWait,
    htZTat2PaMain,
    htZTat2PaWait2Init,
    htZTat2PaWait2,
    htZTat2PaPuppetWait2Init,
    htZTat2PaPuppetWait2A,
    htZTat2PaPuppetWait2B,
    htZTat2PaPuppetWait2C,
    htZTat2PaPuppetWait2D,
    htZTat2PaPuppetWait2E,
    htZTat2PaPuppetWait2F,
};

void (*ObjZTat2Tbl[])(OBJWORK *) = {
    htZTat2Null,
    htZTat2Init,
    htZTat2WaitInit,
    htZTat2Wait,
    htZTat2MainInit,
    htZTat2Main,
    htZTat2HitInit,
    htZTat2Hit,
    htZTat2DeadInit,
    htZTat2Dead,
    htZTat2DeadWait,
    htZTat2DeadEnd,
};

void (*ObjZTat2SubTbl[])(OBJWORK *) = {
    htZTat2SubNull,
    htZTat2SubAttack00,
    htZTat2SubAttack01,
    htZTat2SubAttack02,
    htZTat2SubAttack03,
    htZTat2SubAttack04,
    htZTat2SubAttack05,
    htZTat2SubAttackEnd,
    htZTat2SubAttackEnd,
    htZTat2SubHit00,
    htZTat2SubHit01,
    htZTat2SubHit02,
    htZTat2SubHit03,
};

void (*ObjZTat2BombTbl[])(OBJWORK *) = {
    htZTat2BombNull,
    htZTat2BombInit,
    htZTat2BombMainInit,
    htZTat2BombMain,
    htZTat2BombAttackInit,
    htZTat2BombAttackBefore,
    htZTat2BombAttack,
    htZTat2BombEndInit,
    htZTat2BombEndWait,
    htZTat2BombEnd,
};
