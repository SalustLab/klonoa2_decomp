#include "ht_bcommon.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"
#include <math.h>

typedef struct {
    SFXOBJ *sfx_nemo;
    OBJWORK *boss;
    s32 hit_damage;
    s32 rt_max;
    f32 fall_g;
    f32 me_spd;
    f32 eye_clut;
    f32 eye_clut_st;
    f32 eff_st;
    u8 pad24[12];
    htSndData se_araware;
} htNemoData;

typedef struct {
    u8 pad00[0x40];
    s32 hit_damage;
    s32 hit_2nd;
    s32 hit_max;
    u8 pad4c[0x140];
    f32 len_z_end_del;
} htBoss08Data;

#define NEMO(objw) ((htNemoData *)(objw)->work)
#define BOSS08(objw) ((htBoss08Data *)(objw)->work)

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void htCalcRotTargetYXZ(sceVu0FVECTOR me_rot, sceVu0FVECTOR top_vec, sceVu0FVECTOR front_vec);
extern s32 htHitCheckKlonoaMePipe(sceVu0FVECTOR pos, f32 range, sceVu0FVECTOR rpos);
extern s32 htHitCheckKlonoaBossCmn3(sceVu0FVECTOR pos, sceVu0FVECTOR target, f32 range);
extern OBJWORK *htSetZBalloon(OBJWORK *zako, s32 model, s32 opt, s32 opt2);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);

void htSetNemo(sceVu0FVECTOR pos, s32 opt, f32 spd, OBJWORK *boss) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw == NULL)
        return;

    objw->stat0 = 7;
    objw->stat1 = 28;
    objw->bun0 = 1;
    NEMO(objw)->sfx_nemo = GetSfxObjectData(0x39B);
    SetObjClipFlag(NEMO(objw)->sfx_nemo, 0);
    SetActIp(NEMO(objw)->sfx_nemo, 1);
    objw->rtw.rtp = GetMichiAdrs(0);
    NEMO(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);
    NEMO(objw)->hit_damage = 0;
    NEMO(objw)->fall_g = 0.5f;
    NEMO(objw)->me_spd = spd;
    NEMO(objw)->boss = boss;
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1];
    objw->posi[2] = pos[2];
}

static void htDrawNemo(OBJWORK *objw) {
    SetSfxVariationClut(NEMO(objw)->sfx_nemo, 0, 1, NEMO(objw)->eye_clut);
    htDrawModel2(objw, NEMO(objw)->sfx_nemo, objw->posi, objw->rot, 2.0f, 1);
}

static void htDrawEffNemo(OBJWORK *objw) {
    sceVu0IVECTOR c0, c1;
    f32 scale;

    SETVEC(c0, 255, 0, 0, 128);
    SETVEC(c1, 0, 0, 0, 0);
    objw->posi[3] = 1.0f;
    scale = sinf(NEMO(objw)->eff_st) * 70.0f + 40.0f;
    abDrawFlaer(objw->posi, scale, c0, c1, -100.0f);
}

static void htNemoInit(OBJWORK *objw) {
    objw->draw = htDrawNemo;
    objw->dreff = htDrawEffNemo;
    SetActIp(NEMO(objw)->sfx_nemo, 2);
    objw->bun0++;
    htSoundSEKeyOn(0xC80C821A0E406, objw->posi, 0, &NEMO(objw)->se_araware);
}

static void htNemoMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;
    OBJWORK *boss = NEMO(objw)->boss;
    sceVu0FVECTOR top_vec, front_vec, rpos;

    objw->spd[2] = -(klo->spd[2] * NEMO(objw)->me_spd);
    objw->posi[2] += objw->spd[2];
    if (objw->posi[2] < klo->posi[2] - 2000.0f)
        objw->bun0 = 3;
    if (BOSS08(boss)->hit_damage >= BOSS08(boss)->hit_max &&
        objw->posi[2] < klo->posi[2] + BOSS08(boss)->len_z_end_del)
        objw->bun0 = 4;

    htHitCheckKlonoaMePipe(objw->posi, 30.0f, rpos);
    if (kazd->hitram == 0 && !(kazd->reg1 & 2) && htHitCheckKlonoaBossCmn3(kazd->posi, objw->posi, 200.0f)) {
        htSetZBalloon(objw, 1, 2, 0);
        objw->bun0 = 3;
    }

    top_vec[0] = 0.0f - objw->posi[0];
    top_vec[1] = 0.0f - objw->posi[1];
    top_vec[2] = 0.0f;
    front_vec[0] = klo->posi[0] - objw->posi[0];
    front_vec[1] = klo->posi[1] - objw->posi[1];
    front_vec[2] = klo->posi[2] - objw->posi[2];
    htCalcRotTargetYXZ(objw->rot, top_vec, front_vec);
    NEMO(objw)->eye_clut_st = htRotateRot(NEMO(objw)->eye_clut_st, M_PIf / 40.0f);
    NEMO(objw)->eye_clut = (sinf(NEMO(objw)->eye_clut_st) + 1.0f) * 0.5f;
    NEMO(objw)->eff_st = htRotateRot(NEMO(objw)->eff_st, M_PIf / 40.0f);
}

static void htNemoEnd(OBJWORK *objw) {
    htSoundSEKeyOFF(&NEMO(objw)->se_araware);
    EraseSfxObject(NEMO(objw)->sfx_nemo);
    htDeleteObjwork(objw);
}

static void htNemoEnd2(OBJWORK *objw) {
    abSetEnemyBreak(objw);
    htSoundSEKeyOFF(&NEMO(objw)->se_araware);
    EraseSfxObject(NEMO(objw)->sfx_nemo);
    htDeleteObjwork(objw);
}

static void htNemoNull(OBJWORK *objw) {
}

void (*ObjNemoTbl[])(OBJWORK *) = {
    htNemoNull,
    htNemoInit,
    htNemoMain,
    htNemoEnd,
    htNemoEnd2
};

void htNemo(OBJWORK *objw) {
    ObjNemoTbl[objw->bun0](objw);
}
