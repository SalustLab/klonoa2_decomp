#include "ht_bcommon.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/object.h"

// Only the bachi effect fields accessed by the balloon are known.
typedef struct {
    u8 pad00[0x10];
    sceVu0FVECTOR posi;
    sceVu0FVECTOR vec;
    s32 comm;
} htBachiWork;

typedef struct {
    SFXOBJ *sfx;
    u8 pad04[0xC];
    sceVu0FVECTOR scale;
    s32 hitram;
    s32 flag;
    s32 flag2;
    s32 pad0;
    s32 timer;
    s32 count;
    s32 bomtimer;
    s32 i2_pad01;
    s32 nageint;
    s32 nagespd;
    s32 model_opt;
    s32 n_pad01;
    OBJWORK *bnd[4];
    s32 idx[4];
    f32 g;
    f32 tenoff;
    f32 angy;
    f32 yold;
    sceVu0FVECTOR tpos;
    s32 ret_inter;
    s32 ret_inter_st;
    s32 bit_life;
    s32 f_attack;
    s32 model;
    s32 h_opt;
    s32 h_bun0_main;
    s32 f_taka_eff_bachi;
    s32 f_bez;
    s32 f_shoot_jump2;
    u8 padB8[8];
    f32 eye_clut;
    f32 eye_clut_st;
    u8 padC8[8];
    sceVu0FVECTOR eff_vec;
    htBachiWork *taka_bachi;
    u8 padE4[4];
    s32 taka_bachi_uid;
    u8 padEC[4];
    sceVu0FVECTOR bez[4];
    sceVu0FVECTOR bpos[20];
    void *abe_eff[3];
    u8 pad27C[4];
    htSndData se_biri;
    htSndData se_hibana;
    htSndData se_nage;
} htZBalData;

#define ZBAL(objw) ((htZBalData *)(objw)->work)
#define HERO(objw) ((HERO_WORK *)(objw)->work)

extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern s32 taka_EffCreate(s32 id);
extern htBachiWork *taka_EffGetWork(s32 uid);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void abSetEnemyCatch(OBJWORK *objw);
extern void *abSetLightningB(sceVu0FVECTOR *posi_tbl, s32 len, f32 width, f32 power);
extern void abDeleteLightningB(void *lightning);
extern void (*ObjZakoBalloonTbl[])(OBJWORK *);
extern void (*ObjZakoBalSubTbl[])(OBJWORK *);

extern void htBezPointSet3(sceVu0FVECTOR *bez, sceVu0FVECTOR sta, sceVu0FVECTOR tar, f32 off1, f32 off2);
extern void htDrawBezierAbeEffect(sceVu0FVECTOR *bez, s32 div, s32 f_abe, sceVu0FVECTOR *pos);
extern s32 htHitCheckPntLine(sceVu0FVECTOR point, sceVu0FVECTOR pos, sceVu0FVECTOR dir, f32 len, f32 radius);

static void htDrawZBalloon(OBJWORK *objw);
static void htDrawZBalloonBit(OBJWORK *objw);
void htZakoBalSub(OBJWORK *objw);

static void htZakoBitBezSet(OBJWORK *objw) {
    if (ZBAL(objw)->f_bez != 1) {
        ZBAL(objw)->f_bez = 1;
        htSoundSEKeyOn(0xC80C80DA0E408L, objw->posi, 0, &ZBAL(objw)->se_biri);
        ZBAL(objw)->abe_eff[0] = abSetLightningB(ZBAL(objw)->bpos, 11, 20.0f, 0.1f);
        ZBAL(objw)->abe_eff[1] = abSetLightningB(ZBAL(objw)->bpos, 11, 1.0f, 0.5f);
        ZBAL(objw)->abe_eff[2] = abSetLightningB(ZBAL(objw)->bpos, 11, 1.0f, 0.5f);
    }
}

static void htZakoBitBezDel(OBJWORK *objw) {
    if (ZBAL(objw)->f_bez != 0) {
        ZBAL(objw)->f_bez = 0;
        htSoundSEKeyOFF(&ZBAL(objw)->se_biri);
        abDeleteLightningB(ZBAL(objw)->abe_eff[0]);
        abDeleteLightningB(ZBAL(objw)->abe_eff[1]);
        abDeleteLightningB(ZBAL(objw)->abe_eff[2]);
    }
}

s32 htZakoBalloonDead(OBJWORK *objw) {
    if (objw->bun0 < 5) {
        objw->bun0 = 5;
        return 1;
    }
    return 0;
}

s32 htZakoBalloonBitDead(OBJWORK *objw) {
    if (objw->bun0 < 5) {
        objw->bun0 = 8;
        return 1;
    }
    return 0;
}

static void htHitCheckZBalloon(OBJWORK *objw) {
}

static void htExpCheckZBalloon(OBJWORK *objw) {
}

static void htDelCheckZBalloon(OBJWORK *objw) {
}

static void htCheckKlonoaMochiFuku(OBJWORK *objw) {
}

s32 htSetBitBalloonAttack(OBJWORK *objw) {
    if (ZBAL(objw)->f_attack == 1) {
        ZBAL(objw)->f_attack = 0;
        objw->bun1 = 17;
        return 1;
    }
    return 0;
}

OBJWORK *htSetZBalloon(OBJWORK *zako, s32 model, s32 opt, s32 opt2) {
    OBJWORK *objw;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw = htGetObjworkMem(0x400);
    if (objw == NULL) {
        return NULL;
    }

    switch (model) {
        case 0:
            ZBAL(objw)->sfx = GetSfxObjectData(920);
            SetObjClipFlag(ZBAL(objw)->sfx, 0);
            SetActIp(ZBAL(objw)->sfx, 1);
            ZBAL(objw)->model_opt = 1;
            break;
        case 1:
            ZBAL(objw)->sfx = GetSfxObjectData(923);
            SetObjClipFlag(ZBAL(objw)->sfx, 0);
            SetActIp(ZBAL(objw)->sfx, 1);
            ZBAL(objw)->model_opt = 8;
            break;
    }

    ZBAL(objw)->model = model;
    ZBAL(objw)->h_opt = opt;
    ZBAL(objw)->f_bez = 0;
    switch (opt) {
        case 0:
            ZBAL(objw)->h_bun0_main = 2;
            objw->bun1 = 1;
            objw->draw = htDrawZBalloon;
            break;
        case 1:
            ZBAL(objw)->h_bun0_main = 3;
            objw->bun1 = 9;
            ZBAL(objw)->bit_life = opt2;
            ZBAL(objw)->f_attack = 1;
            ZBAL(objw)->f_taka_eff_bachi = 0;
            objw->draw = htDrawZBalloonBit;
            break;
        case 2:
            ZBAL(objw)->h_bun0_main = 4;
            objw->bun1 = 20;
            objw->draw = htDrawZBalloon;
            break;
    }

    objw->stat0 = 7;
    objw->stat1 = 18;
    objw->bun0 = 1;
    objw->posi[0] = zako->posi[0];
    objw->posi[1] = zako->posi[1];
    objw->posi[2] = zako->posi[2];
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    ZBAL(objw)->flag = 0;
    HERO(klonoa)->mochifuku = objw;
    return objw;
}

static void htDrawZBalloon(OBJWORK *objw) {
    htDrawModel2(objw, ZBAL(objw)->sfx, objw->posi, objw->rot, 1.0f, ZBAL(objw)->model_opt);
}

static void htDrawZBalloonBit(OBJWORK *objw) {
    sceVu0FVECTOR v;
    OBJWORK *klonoa = GameGbl.klonoa;

    SetSfxVariationClut(ZBAL(objw)->sfx, 2, 3, ZBAL(objw)->eye_clut);
    htDrawModel2(objw, ZBAL(objw)->sfx, objw->posi, objw->rot, 1.2f, ZBAL(objw)->model_opt);
    if (ZBAL(objw)->f_bez == 1) {
        sceVu0CopyVector(v, klonoa->posi);
        v[1] -= 32.0f;
        htBezPointSet3(ZBAL(objw)->bez, v, objw->posi, 50.0f, -50.0f);
        htDrawBezierAbeEffect(ZBAL(objw)->bez, 10, 1, ZBAL(objw)->bpos);
    }
}

static void htDrawZBalloonPipe(OBJWORK *objw) {
    htDrawModel2(objw, ZBAL(objw)->sfx, objw->posi, objw->rot, 1.0f, ZBAL(objw)->model_opt);
}

static void func_00162928(OBJWORK *objw) {
    s32 i;
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;

    abSetEnemyCatch(objw);
    kazd->hitram = 1;
    objw->freg0 = 0.0f;
    objw->prty = 16;
    objw->option = -1;
    objw->reg1 = 0;
    objw->reg2 = 0;
    objw->reg5 = 0;
    objw->reg6 = 0;
    objw->rtw.rtp = klonoa->rtw.rtp;
    objw->rtw.mcn = klonoa->rtw.mcn;
    ZBAL(objw)->nageint = 60;
    ZBAL(objw)->nagespd = 8;
    ZBAL(objw)->pad0 = 0;
    ZBAL(objw)->bomtimer = 0;
    ZBAL(objw)->timer = 0;
    ZBAL(objw)->count = 0;
    for (i = 0; i < 4; i++) {
        ZBAL(objw)->bnd[i] = NULL;
        ZBAL(objw)->idx[i] = -1;
    }
    objw->bun0 = ZBAL(objw)->h_bun0_main;
}

static void func_00162A20(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (HERO(klonoa)->gimm_flag & 0x800) {
        ZBAL(objw)->g = -1.0f;
    } else {
        ZBAL(objw)->g = 1.0f;
    }
    htZakoBalSub(objw);
    htHitCheckZBalloon(objw);
    htExpCheckZBalloon(objw);
    if (objw->hitram & 0x73) {
        objw->bun0 = 5;
    }
    objw->reg2 &= ~1;
    if (ZBAL(objw)->pad0 == 0) {
        objw->posi[0] += objw->spd[0];
        objw->posi[1] += objw->spd[1];
        objw->posi[2] += objw->spd[2];
    }
    if (ZBAL(objw)->g < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
    htCheckKlonoaMochiFuku(objw);
    objw->freg5 = HERO(klonoa)->yuka_hit;
}

static void func_00162B38(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (HERO(klonoa)->gimm_flag & 0x800) {
        ZBAL(objw)->g = -1.0f;
    } else {
        ZBAL(objw)->g = 1.0f;
    }
    htZakoBalSub(objw);
    htHitCheckZBalloon(objw);
    htExpCheckZBalloon(objw);
    if (objw->hitram & 0x73) {
        objw->bun0 = 8;
    }
    objw->reg2 &= ~1;
    if (ZBAL(objw)->pad0 == 0) {
        objw->posi[0] += objw->spd[0];
        objw->posi[1] += objw->spd[1];
        objw->posi[2] += objw->spd[2];
    }
    if (ZBAL(objw)->g < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
    htCheckKlonoaMochiFuku(objw);
    objw->freg5 = HERO(klonoa)->yuka_hit;

    if (--ZBAL(objw)->bit_life == -1) {
        objw->bun0 = 8;
    }
    if (ZBAL(objw)->f_taka_eff_bachi & 0xF) {
        if (ZBAL(objw)->taka_bachi == NULL) {
            ZBAL(objw)->taka_bachi_uid = taka_EffCreate(4);
            ZBAL(objw)->taka_bachi = taka_EffGetWork(ZBAL(objw)->taka_bachi_uid);
            htSoundSEKeyOn(0xC80C80DA0E409L, objw->posi, 0, &ZBAL(objw)->se_hibana);
        }
        sceVu0CopyVector(ZBAL(objw)->taka_bachi->posi, objw->posi);
        sceVu0CopyVector(ZBAL(objw)->taka_bachi->vec, ZBAL(objw)->eff_vec);
    } else if (ZBAL(objw)->taka_bachi != NULL) {
        ZBAL(objw)->taka_bachi->comm = 1;
        ZBAL(objw)->taka_bachi = NULL;
        htSoundSEKeyOFF(&ZBAL(objw)->se_hibana);
    }
    ZBAL(objw)->f_taka_eff_bachi <<= 4;
    ZBAL(objw)->eye_clut_st = htRotateRot(ZBAL(objw)->eye_clut_st, M_PIf / 40.0f);
    ZBAL(objw)->eye_clut = (sinf(ZBAL(objw)->eye_clut_st) + 1.0f) * 0.5f;
}

static void htZBalloonMainPipe(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (HERO(klonoa)->gimm_flag & 0x800) {
        ZBAL(objw)->g = -1.0f;
    } else {
        ZBAL(objw)->g = 1.0f;
    }
    htZakoBalSub(objw);
    htHitCheckZBalloon(objw);
    htExpCheckZBalloon(objw);
    if (objw->hitram & 0x73) {
        objw->bun0 = 5;
    }
    objw->reg2 &= ~1;
    if (ZBAL(objw)->pad0 == 0) {
        objw->posi[0] += objw->spd[0];
        objw->posi[1] += objw->spd[1];
        objw->posi[2] += objw->spd[2];
    }
    htCheckKlonoaMochiFuku(objw);
    objw->freg5 = HERO(klonoa)->yuka_hit;
}

static void htZBalloonDelInit(OBJWORK *objw) {
    ZBAL(objw)->flag = 0;
    ZBAL(objw)->timer = 0;
    abSetEnemyBreak(objw);
    objw->bun0++;
}

static void htZBalloonDelWait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (ZBAL(objw)->timer == 4 && HERO(klonoa)->mochifuku == objw) {
        HERO(klonoa)->mochifuku = NULL;
    }
    if (ZBAL(objw)->timer >= 4) {
        objw->bun0++;
    }
    ZBAL(objw)->timer++;
}

static void htZBalloonDel(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->gimm_flag &= ~0x2000;
    HERO(klonoa)->gimm_flag &= ~0x8000;
    htSoundSEKeyOn(0x4B04B000A10007L, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&ZBAL(objw)->se_nage);
    EraseSfxObject(ZBAL(objw)->sfx);
    htDeleteObjwork(objw);
}

static void htZBalloonBitDelInit(OBJWORK *objw) {
    ZBAL(objw)->flag = 0;
    ZBAL(objw)->timer = 0;
    abSetEnemyBreak(objw);
    objw->bun0++;
}

static void htZBalloonBitDelWait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    klonoa->reg0 &= ~1;
    if (ZBAL(objw)->timer == 4 && HERO(klonoa)->mochifuku == objw) {
        HERO(klonoa)->mochifuku = NULL;
    }
    if (ZBAL(objw)->timer >= 4) {
        objw->bun0++;
    }
    ZBAL(objw)->timer++;
}

static void htZBalloonBitDel(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->gimm_flag &= ~0x2000;
    HERO(klonoa)->gimm_flag &= ~0x8000;
    htZakoBitBezDel(objw);
    htSoundSEKeyOn(0x4B04B000A10007L, objw->posi, 0, NULL);
    htSoundSEKeyOn(0xC80C80CA0E400L, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&ZBAL(objw)->se_nage);
    htSoundSEKeyOFF(&ZBAL(objw)->se_biri);
    htSoundSEKeyOFF(&ZBAL(objw)->se_hibana);
    if (ZBAL(objw)->taka_bachi != NULL) {
        ZBAL(objw)->taka_bachi->comm = 1;
        ZBAL(objw)->taka_bachi = NULL;
    }
    EraseSfxObject(ZBAL(objw)->sfx);
    htDeleteObjwork(objw);
}

static void htZBalloonNull(OBJWORK *objw) {
}

void htZakoBalloon(OBJWORK *objw) {
    ObjZakoBalloonTbl[objw->bun0](objw);
}

static s32 htShootAndJump2Check(OBJWORK *objw) {
    OBJWORK *klonoa;
    s32 ret;

    if (ZBAL(objw)->f_shoot_jump2 == 1) {
        return 1;
    }
    if (ZBAL(objw)->f_shoot_jump2 == 2) {
        return 2;
    }

    klonoa = GameGbl.klonoa;
    ret = 0;
    if (objw->reg2 & 0x40) {
        ret = 1;
        ZBAL(objw)->f_shoot_jump2 = ret;
    } else if (klonoa->bun0 == 27) {
        ret = 2;
        ZBAL(objw)->f_shoot_jump2 = ret;
    }
    return ret;
}

static void htHitCheckTopBalloon(OBJWORK *objw, f32 ty) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 dy;
    sceVu0FVECTOR hitpos;
    sceVu0FVECTOR hitspd;

    SETVEC(hitpos, objw->posi[0], objw->posi[1] + 5.0f, objw->posi[2], 1.0f);
    SETVEC(hitspd, 0.0f, -10.0f, 0.0f, 1.0f);
    dy = RayCrsJudgzN(hitpos, hitspd) - 5.0f;
    if (dy < 20.0f) {
        ZBAL(objw)->tenoff = 20.0f - dy;
        if (ZBAL(objw)->tenoff > 5.0f) {
            ZBAL(objw)->tenoff = 5.0f;
        }
        dy += ZBAL(objw)->tenoff;
        objw->posi[1] += ZBAL(objw)->tenoff;
    }
    if (dy < 20.0f) {
        ZBAL(objw)->scale[1] *= (10.0f + dy) / 30.0f;
        ZBAL(objw)->scale[0] *= 1.0f + (1.0f - ZBAL(objw)->scale[1]);
        objw->posi[1] += dy * (1.0f - ZBAL(objw)->scale[1]);
        if (dy < 10.0f) {
            if (!(objw->hitram & 0x1000) && klonoa->spd[1] < 0.0f) {
                klonoa->spd[1] = 0.0f;
                objw->hitram |= 0x1000;
            }
        } else {
            objw->hitram &= ~0x1000;
        }
    } else {
        objw->hitram &= ~0x1000;
    }
}

static void htHitCheckWallBalloon(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 dy;
    sceVu0FVECTOR hitpos;
    sceVu0FVECTOR hitspd;

    hitpos[0] = objw->posi[0] + klonoa->muki[0] * 5.0f;
    hitpos[1] = objw->posi[1];
    hitpos[2] = objw->posi[2] + klonoa->muki[2] * 5.0f;
    hitpos[3] = 1.0f;
    SETVEC(hitspd, klonoa->spd[0] * 10.0f, 0.0f, klonoa->spd[2] * 10.0f, 1.0f);
    dy = RayCrsJudgzN(hitpos, hitspd);
    if (dy < 20.0f) {
        ZBAL(objw)->tenoff = 20.0f - dy;
        if (ZBAL(objw)->tenoff > 5.0f) {
            ZBAL(objw)->tenoff = 5.0f;
        }
        dy += ZBAL(objw)->tenoff;
        objw->posi[0] -= ZBAL(objw)->tenoff * klonoa->muki[0];
        objw->posi[2] -= ZBAL(objw)->tenoff * klonoa->muki[2];
    }
    if (dy < 20.0f) {
        ZBAL(objw)->scale[0] *= (10.0f + dy) / 30.0f;
        ZBAL(objw)->scale[1] *= 1.0f + (1.0f - ZBAL(objw)->scale[0]);
    }
}

static void htZBalSubBeGotten(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;
    f32 ftmp;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->hitram = 0;
    objw->rtw = klonoa->rtw;
    ZBAL(objw)->scale[0] = 1.0f;
    ZBAL(objw)->scale[1] = 1.0f;
    ZBAL(objw)->scale[2] = 1.0f;
    if (kazd->hitram != 8) {
        if (!(kazd->reg1 & 1)) {
            ftmp = 2.0f;
            objw->posi[0] += (kazd->posi[0] - objw->posi[0]) / ftmp;
            objw->posi[1] += (kazd->posi[1] - objw->posi[1]) / ftmp;
            objw->posi[2] += (kazd->posi[2] - objw->posi[2]) / ftmp;
            ZBAL(objw)->timer++;
        }
    } else {
        objw->bun1++;
    }
}

static void htZBalSubBeHadInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->rtw = klonoa->rtw;
    ZBAL(objw)->timer = 0;
    HERO(klonoa)->mochifuku = objw;
    objw->reg0 = objw->posi[1];
    ZBAL(objw)->tenoff = 0.0f;
    objw->bun1++;
}

static void htZBalSubBeHad(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 ty;
    f32 ftmp;

    ZBAL(objw)->flag = 1;
    objw->rtw = klonoa->rtw;
    if (objw->reg2 & 0x40) {
        objw->bun1 = 4;
    }
    if (klonoa->bun0 == 27) {
        objw->bun1 = 6;
    }
    ZBAL(objw)->count += 128;
    ty = klonoa->posi[1] - 75.0f * ZBAL(objw)->g - 3.0f * sinf(M_PIf * ZBAL(objw)->count / 4096.0f);
    ftmp = 2.0f;
    ZBAL(objw)->scale[0] = 1.0f;
    ZBAL(objw)->scale[1] = 1.0f;
    objw->posi[0] += (klonoa->posi[0] - objw->posi[0]) / ftmp;
    objw->posi[1] += (ty - objw->posi[1]) / ftmp;
    objw->posi[2] += (klonoa->posi[2] - objw->posi[2]) / ftmp;
    if (objw->hitram & 0xFFF) {
        klonoa->reg0 &= ~1;
    }
}

static void htZBalSubBeShootInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    klonoa->reg0 &= ~1;
    ZBAL(objw)->flag2 = HERO(klonoa)->buki_muki;
    if (HERO(klonoa)->buki_muki & 2) {
        GetTaniVector(objw->posi, GameGbl.cam.posi, objw->spd);
        if (HERO(klonoa)->buki_muki & 1) {
            objw->spd[0] *= -1.0f;
            objw->spd[2] *= -1.0f;
        }
        objw->spd[0] *= 12.0f;
        objw->spd[1] *= 12.0f;
        objw->spd[2] *= 12.0f;
    } else {
        SetTaniVector(objw->spd, klonoa->muki);
        objw->spd[0] *= 8.0f;
        objw->spd[1] *= 8.0f;
        objw->spd[2] *= 8.0f;
    }
    ZBAL(objw)->angy = atan2f(objw->spd[2], objw->spd[0]);
    ZBAL(objw)->yold = klonoa->posi[1] - 29.0f * ZBAL(objw)->g;
    objw->reg1 = 0;
    objw->reg2 = 8;
    ZBAL(objw)->timer = 0;
    objw->bun1++;
}

static void htZBalSubBeShoot(OBJWORK *objw) {
    s64 wspd;
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR ppos;
    sceVu0FVECTOR vec;
    f32 dis;
    f32 dy;
    f32 xx;
    f32 zz;
    f32 ang[4];

    ZBAL(objw)->flag = 1;
    if (objw->reg1 < 6) {
        objw->posi[1] += (ZBAL(objw)->yold - objw->posi[1]) / 2.0f;
    }
    if (++objw->reg1 >= 60) {
        objw->hitram |= 0x20;
        return;
    }
    if (ZBAL(objw)->flag2 & 2) {
        return;
    }

    wspd = ZBAL(objw)->flag2 & 1 ? -0x8000 : 0x8000;
    MichiPosi(&objw->rtw, tpos);
    MichiMove(&objw->rtw, wspd);
    MichiPosi(&objw->rtw, ppos);
    xx = tpos[0] - ppos[0];
    zz = tpos[2] - ppos[2];
    dis = sqrtf(xx * xx + zz * zz);
    objw->spd[0] = dis * cosf(ZBAL(objw)->angy);
    objw->spd[2] = dis * sinf(ZBAL(objw)->angy);

    dy = (ppos[1] - objw->posi[1]) * ZBAL(objw)->g;
    if (dy <= 29.0f * ZBAL(objw)->g) {
        dy -= 29.0f * ZBAL(objw)->g;
        if (dy < -768.0f * ZBAL(objw)->g) {
            if (dy > -(32.0f * ZBAL(objw)->g)) {
                objw->spd[1] = -768.0f * ZBAL(objw)->g;
            } else {
                objw->spd[1] = 0.0f;
            }
        } else {
            objw->spd[1] = dy;
        }
    } else {
        objw->spd[1] = 0.0f;
    }

    if ((objw->reg1 & 3) || objw->reg1 > 30) {
        return;
    }
    GetMichiVec(&objw->rtw, vec);
    ang[0] = atan2f(objw->spd[2], vec[0]);
    ang[1] = atan2f(vec[2], vec[0]);
    if (ZBAL(objw)->flag2 & 1) {
        ang[1] += M_PIf;
    }
    if (ang[1] < -M_PIf) {
        ang[1] += M_TWOPIf;
    } else if (ang[1] > M_PIf) {
        ang[1] -= M_TWOPIf;
    }

    if (ang[0] * ang[1] > 0.0f) {
        ang[1] -= ang[0];
    } else {
        ang[3] = ang[1] - ang[0];
        if (ang[1] < 0.0f) {
            ang[2] = ang[1] + M_TWOPIf - ang[0];
        } else {
            ang[2] = ang[1] - (ang[0] + M_TWOPIf);
        }
        if (fabs(ang[2]) < fabs(ang[3])) {
            ang[1] = ang[2];
        } else {
            ang[1] = ang[3];
        }
    }
    if (ang[1] < -M_PIf) {
        ang[1] += M_TWOPIf;
    } else if (ang[1] > M_PIf) {
        ang[1] -= M_TWOPIf;
    }
    if (ang[1] > 0.0f && ang[1] >= M_PIf / 48.0) {
        ang[1] = M_PIf / 48.0;
    } else if (ang[1] < 0.0f && ang[1] <= -M_PIf / 48.0) {
        ang[1] = -M_PIf / 48.0;
    }
    ang[0] += ang[1];
    if (ang[0] < -M_PIf) {
        ang[0] += M_TWOPIf;
    } else if (ang[0] > M_PIf) {
        ang[0] -= M_TWOPIf;
    }
    objw->spd[0] = dis * cosf(ang[0]);
    objw->spd[2] = dis * sinf(ang[0]);
    ZBAL(objw)->angy = ang[0];
}

static void htZBalSubBeJump2Init(OBJWORK *objw) {
    s32 itmp;
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->posi[0] = klonoa->posi[0];
    objw->posi[1] = klonoa->posi[1] - 75.0f * ZBAL(objw)->g;
    objw->posi[2] = klonoa->posi[2];
    itmp = HERO(klonoa)->spflag & ~3;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    ZBAL(objw)->flag = 0;
    HERO(klonoa)->spflag = 0;
    objw->ang[0] = klonoa->muki[0];
    objw->ang[1] = klonoa->muki[1];
    objw->ang[2] = klonoa->muki[2];
    HERO(klonoa)->spflag = itmp;
    objw->bun1++;
}

static void htZBalSubBeJump2Wait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->pad0 = 1;
    if (RayCrsJudgzN(objw->posi, objw->spd) < 40.0f) {
        objw->spd[0] = 0.0f;
        objw->spd[1] = 0.5f * ZBAL(objw)->g;
        objw->spd[2] = 0.0f;
        return;
    }

    if (klonoa->bun0 == 27 && HERO(klonoa)->mochifuku == objw) {
        objw->spd[1] = 0.0f;
    } else if (objw->option != 4) {
        objw->spd[1] += 0.5f * ZBAL(objw)->g;
    }

    if (objw->reg2 & 0x10) {
        objw->spd[0] = 0.0f;
        objw->spd[1] = ZBAL(objw)->nagespd * ZBAL(objw)->g;
        objw->spd[2] = 0.0f;
        objw->reg1 = 0;
        objw->reg2 = 8;
        objw->reg3 = 0;
        ZBAL(objw)->pad0 = 0;
        ZBAL(objw)->flag2 = 0;
        ZBAL(objw)->timer = 0;
        objw->bun1++;
    }
    if ((objw->hitram & 0xFFF) && HERO(klonoa)->mochifuku == objw) {
        HERO(klonoa)->mochifuku = NULL;
    }
    if (ZBAL(objw)->pad0 == 0) {
        objw->posi[1]++;
    }
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
}

static void htZBalSubBeJump2(OBJWORK *objw) {
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR tspd;
    f32 dy;

    objw->spd[1] = ZBAL(objw)->nagespd * ZBAL(objw)->g;
    ZBAL(objw)->flag = 1;
    if (++objw->reg1 >= ZBAL(objw)->nageint) {
        SETVEC(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
        objw->hitram |= 1;
        return;
    }
    SETVEC(tpos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVEC(tspd, 0.0f, objw->spd[1] * 10.0f, 0.0f, 1.0f);
    dy = RayCrsJudgzN(tpos, tspd);
    if (objw->option == 4) {
        // The port also tests option here before the distance test, with no effect.
    }
    if (dy < 10.0f && objw->option != 4) {
        objw->hitram |= 0x20;
        objw->reg5 = 1;
    }
}

static void htZBalSubBitBeHadInit(OBJWORK *objw);
static void htZBalSubBitBeHad(OBJWORK *objw);
static void htZBalSubBitBeShootInit(OBJWORK *objw);
static void htZBalSubBitBeJump2Init(OBJWORK *objw);

static void htZBalSubBitBeGotten(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;
    f32 ftmp;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->hitram = 0;
    objw->rtw = klonoa->rtw;
    ZBAL(objw)->scale[0] = 1.0f;
    ZBAL(objw)->scale[1] = 1.0f;
    ZBAL(objw)->scale[2] = 1.0f;
    if (kazd->hitram != 8) {
        if (!(kazd->reg1 & 1)) {
            ftmp = 2.0f;
            objw->posi[0] += (kazd->posi[0] - objw->posi[0]) / ftmp;
            objw->posi[1] += (kazd->posi[1] - objw->posi[1]) / ftmp;
            objw->posi[2] += (kazd->posi[2] - objw->posi[2]) / ftmp;
            ZBAL(objw)->timer++;
        }
        ZBAL(objw)->f_shoot_jump2 = 0;
        if (htShootAndJump2Check(objw)) {
            kazd->hitram = 8;
            htZBalSubBitBeHadInit(objw);
        }
    } else {
        objw->bun1++;
    }
}

static void htZBalSubBitBeHadInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->rtw = klonoa->rtw;
    ZBAL(objw)->timer = 0;
    HERO(klonoa)->mochifuku = objw;
    objw->reg0 = objw->posi[1];
    ZBAL(objw)->tenoff = 0.0f;
    klonoa->reg0 |= 1;
    objw->reg2 &= ~0x40;
    ZBAL(objw)->f_attack = 1;
    if (htShootAndJump2Check(objw)) {
        htZBalSubBitBeHad(objw);
    } else {
        objw->bun1++;
    }
    htSoundSEKeyOn(0x4B04B00CA10006L, objw->posi, 0, NULL);
}

static void htZBalSubBitBeHad(OBJWORK *objw) {
    s32 action;
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 ty;
    f32 ftmp;

    ZBAL(objw)->flag = 1;
    objw->rtw = klonoa->rtw;
    action = htShootAndJump2Check(objw);
    if (action == 1) {
        objw->bun1 = 12;
        htZBalSubBitBeShootInit(objw);
        return;
    } else if (action == 2) {
        objw->bun1 = 14;
        htZBalSubBitBeJump2Init(objw);
        return;
    }
    ZBAL(objw)->count += 128;
    ty = klonoa->posi[1] - 75.0f * ZBAL(objw)->g - 3.0f * sinf(M_PIf * ZBAL(objw)->count / 4096.0f);
    ftmp = 2.0f;
    ZBAL(objw)->scale[0] = 1.0f;
    ZBAL(objw)->scale[1] = 1.0f;
    objw->posi[0] += (klonoa->posi[0] - objw->posi[0]) / ftmp;
    objw->posi[1] += (ty - objw->posi[1]) / ftmp;
    objw->posi[2] += (klonoa->posi[2] - objw->posi[2]) / ftmp;
    if (objw->hitram & 0xFFF) {
        klonoa->reg0 &= ~1;
    }
}

static void htZBalSubBitBeShootInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->gimm_flag |= 0x8000;
    HERO(klonoa)->gimm_flag |= 0x2000;
    klonoa->reg0 &= ~1;
    ZBAL(objw)->flag2 = HERO(klonoa)->buki_muki;
    if (HERO(klonoa)->buki_muki & 2) {
        GetTaniVector(objw->posi, GameGbl.cam.posi, objw->spd);
        if (HERO(klonoa)->buki_muki & 1) {
            objw->spd[0] *= -1.0f;
            objw->spd[2] *= -1.0f;
        }
        objw->spd[0] *= 24.0f;
        objw->spd[1] *= 24.0f;
        objw->spd[2] *= 24.0f;
    } else {
        SetTaniVector(objw->spd, klonoa->muki);
        objw->spd[0] *= 16.0f;
        objw->spd[1] *= 16.0f;
        objw->spd[2] *= 16.0f;
    }
    ZBAL(objw)->angy = atan2f(objw->spd[2], objw->spd[0]);
    ZBAL(objw)->yold = klonoa->posi[1] - 29.0f * ZBAL(objw)->g;
    objw->reg1 = 0;
    objw->reg2 = 8;
    ZBAL(objw)->timer = 0;
    objw->bun1++;
    htZakoBitBezSet(objw);
    htSoundSEKeyOn(0x4B04B001A00806L, objw->posi, 0, &ZBAL(objw)->se_nage);
}

static void htZBalSubBitBeShoot(OBJWORK *objw) {
    s64 wspd;
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR ppos;
    f32 dis;
    f32 dy;
    f32 xx;
    f32 zz;

    ZBAL(objw)->flag = 1;
    if (objw->reg1 < 6) {
        objw->posi[1] += (ZBAL(objw)->yold - objw->posi[1]) / 2.0f;
    }
    if (++objw->reg1 >= 20) {
        objw->bun1 = 17;
        return;
    }
    if (ZBAL(objw)->flag2 & 2) {
        return;
    }

    wspd = ZBAL(objw)->flag2 & 1 ? -0x8000 : 0x8000;
    MichiPosi(&objw->rtw, tpos);
    MichiMove(&objw->rtw, wspd);
    MichiPosi(&objw->rtw, ppos);
    xx = tpos[0] - ppos[0];
    zz = tpos[2] - ppos[2];
    dis = sqrtf(xx * xx + zz * zz);
    objw->spd[0] = dis * cosf(ZBAL(objw)->angy);
    objw->spd[2] = dis * sinf(ZBAL(objw)->angy);

    dy = (ppos[1] - objw->posi[1]) * ZBAL(objw)->g;
    if (dy <= 29.0f * ZBAL(objw)->g) {
        dy -= 29.0f * ZBAL(objw)->g;
        if (dy < -768.0f * ZBAL(objw)->g) {
            if (dy > -(32.0f * ZBAL(objw)->g)) {
                objw->spd[1] = -768.0f * ZBAL(objw)->g;
            } else {
                objw->spd[1] = 0.0f;
            }
        } else {
            objw->spd[1] = dy;
        }
    } else {
        objw->spd[1] = 0.0f;
    }
}

static void htZBalSubBitBeJump2Init(OBJWORK *objw) {
    s32 itmp;
    OBJWORK *klonoa = GameGbl.klonoa;

    HERO(klonoa)->gimm_flag |= 0x8000;
    HERO(klonoa)->gimm_flag |= 0x2000;
    objw->posi[0] = klonoa->posi[0];
    objw->posi[1] = klonoa->posi[1] - 75.0f * ZBAL(objw)->g;
    objw->posi[2] = klonoa->posi[2];
    klonoa->reg0 &= ~1;
    itmp = HERO(klonoa)->spflag & ~3;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    ZBAL(objw)->flag = 0;
    HERO(klonoa)->spflag = 0;
    objw->ang[0] = klonoa->muki[0];
    objw->ang[1] = klonoa->muki[1];
    objw->ang[2] = klonoa->muki[2];
    HERO(klonoa)->spflag = itmp;
    objw->bun1++;
    htZakoBitBezSet(objw);
}

static void htZBalSubBitBeJump2Wait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->pad0 = 1;
    if (RayCrsJudgzN(objw->posi, objw->spd) < 40.0f) {
        objw->spd[0] = 0.0f;
        objw->spd[1] = 0.5f * ZBAL(objw)->g;
        objw->spd[2] = 0.0f;
        return;
    }

    if (klonoa->bun0 == 27 && HERO(klonoa)->mochifuku == objw) {
        objw->spd[1] = 0.0f;
    } else if (objw->option != 4) {
        objw->spd[1] += 0.5f * ZBAL(objw)->g;
    }

    if ((objw->reg2 & 0x10) || klonoa->bun0 != 27) {
        objw->spd[0] = 0.0f;
        objw->spd[1] = ZBAL(objw)->nagespd * ZBAL(objw)->g;
        objw->spd[2] = 0.0f;
        objw->reg1 = 0;
        objw->reg2 = 8;
        objw->reg3 = 0;
        ZBAL(objw)->pad0 = 0;
        ZBAL(objw)->flag2 = 0;
        ZBAL(objw)->timer = 0;
        objw->bun1++;
    }
    if ((objw->hitram & 0xFFF) && HERO(klonoa)->mochifuku == objw) {
        HERO(klonoa)->mochifuku = NULL;
    }
    if (ZBAL(objw)->pad0 == 0) {
        objw->posi[1]++;
    }
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
}

static void htZBalSubBitBeJump2(OBJWORK *objw) {
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR tspd;
    f32 dy;

    objw->spd[1] = ZBAL(objw)->nagespd * ZBAL(objw)->g;
    ZBAL(objw)->flag = 1;
    SETVEC(tpos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVEC(tspd, 0.0f, objw->spd[1] * 10.0f, 0.0f, 1.0f);
    dy = RayCrsJudgzN(tpos, tspd);
    if (objw->option == 4) {
        // The port also tests option here before the distance test, with no effect.
    }
    if (dy < 10.0f && objw->option != 4) {
        objw->bun1 = 17;
        objw->reg5 = 1;
    }
}

static void htZBalSubBitReturnInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->rtw = klonoa->rtw;
    ZBAL(objw)->timer = 0;
    objw->reg0 = objw->posi[1];
    ZBAL(objw)->tenoff = 0.0f;
    ZBAL(objw)->tpos[0] = objw->posi[0];
    ZBAL(objw)->tpos[1] = objw->posi[1];
    ZBAL(objw)->tpos[2] = objw->posi[2];
    ZBAL(objw)->ret_inter = 20;
    ZBAL(objw)->ret_inter_st = ZBAL(objw)->ret_inter;
    objw->bun1++;
}

static void htZBalSubBitReturn(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    f32 inter = (f32)ZBAL(objw)->ret_inter / ZBAL(objw)->ret_inter_st;
    f32 dy = 100.0f * sinf(M_PIf * inter);
    f32 ty = klonoa->posi[1] - 75.0f * ZBAL(objw)->g;

    objw->posi[0] = klonoa->posi[0] + (ZBAL(objw)->tpos[0] - klonoa->posi[0]) * inter;
    objw->posi[1] = ty + (ZBAL(objw)->tpos[1] - ty) * inter - dy;
    objw->posi[2] = klonoa->posi[2] + (ZBAL(objw)->tpos[2] - klonoa->posi[2]) * inter;
    if (--ZBAL(objw)->ret_inter == -1) {
        klonoa->reg0 |= 1;
        ZBAL(objw)->f_shoot_jump2 = 0;
        HERO(klonoa)->gimm_flag &= ~0x2000;
        HERO(klonoa)->gimm_flag &= ~0x8000;
        objw->bun1 = 10;
        htZakoBitBezDel(objw);
        htSoundSEKeyOFF(&ZBAL(objw)->se_nage);
    }
}

static void htZBalSubBitReturnEnd(OBJWORK *objw) {
}

static void htZBalSubPipeBeHadInit(OBJWORK *objw);
static void htZBalSubPipeBeHad(OBJWORK *objw);
static void htZBalSubPipeBeShootInit(OBJWORK *objw);
static void htZBalSubPipeBeJump2Init(OBJWORK *objw);

static void htZBalSubPipeBeGotten(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *kazd = GameGbl.kazd;
    f32 ftmp;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->hitram = 0;
    objw->rtw = klonoa->rtw;
    ZBAL(objw)->scale[0] = 1.0f;
    ZBAL(objw)->scale[1] = 1.0f;
    ZBAL(objw)->scale[2] = 1.0f;
    if (kazd->hitram != 8) {
        if (!(kazd->reg1 & 1)) {
            ftmp = 2.0f;
            objw->posi[0] += (kazd->posi[0] - objw->posi[0]) / ftmp;
            objw->posi[1] += (kazd->posi[1] - objw->posi[1]) / ftmp;
            objw->posi[2] += (kazd->posi[2] - objw->posi[2]) / ftmp;
            ZBAL(objw)->timer++;
        }
        ZBAL(objw)->f_shoot_jump2 = 0;
        if (htShootAndJump2Check(objw)) {
            kazd->hitram = 8;
            htZBalSubPipeBeHadInit(objw);
        }
    } else {
        objw->bun1++;
    }
}

static void htZBalSubPipeBeHadInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->rtw = klonoa->rtw;
    ZBAL(objw)->timer = 0;
    klonoa->reg0 |= 1;
    objw->reg2 &= ~0x40;
    HERO(klonoa)->mochifuku = objw;
    objw->reg0 = objw->posi[1];
    ZBAL(objw)->tenoff = 0.0f;
    objw->freg3 = 0.0f;
    ZBAL(objw)->f_attack = 1;
    if (htShootAndJump2Check(objw)) {
        htZBalSubPipeBeHad(objw);
    } else {
        objw->bun1++;
    }
    htSoundSEKeyOn(0x4B04B00CA10006L, objw->posi, 0, NULL);
}

static void htZBalSubPipeBeHad(OBJWORK *objw) {
    s32 action;
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;

    ZBAL(objw)->flag = 1;
    objw->rtw = klonoa->rtw;
    action = htShootAndJump2Check(objw);
    if (action == 1) {
        objw->bun1 = 23;
        htZBalSubPipeBeShootInit(objw);
        return;
    } else if (action == 2) {
        objw->bun1 = 25;
        htZBalSubPipeBeJump2Init(objw);
        return;
    }
    ZBAL(objw)->count += 128;
    SETVEC(v, 50.0f, -40.0f, -50.0f, 1.0f);
    objw->freg3 = htRotateRot(objw->freg3, M_PIf / 100.0f);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, -klonoa->rot[2]);
    sceVu0RotMatrixX(m, m, -klonoa->rot[0]);
    sceVu0RotMatrixY(m, m, -klonoa->rot[1]);
    sceVu0ApplyMatrix(v, m, v);
    objw->posi[0] = klonoa->posi[0] + v[0];
    objw->posi[1] = klonoa->posi[1] + v[1];
    objw->posi[2] = klonoa->posi[2] + v[2];
    objw->posi[3] = 1.0f;
    objw->rot[1] = htRotateRot(objw->rot[1], M_PIf / 40.0f);
    if (objw->hitram & 0xFFF) {
        klonoa->reg0 &= ~1;
    }
}

static void htZBalSubPipeBeShootInit(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;

    klonoa->reg0 &= ~1;
    ZBAL(objw)->flag2 = HERO(klonoa)->buki_muki;
    SetTaniVector(objw->spd, klonoa->muki);
    objw->spd[0] *= 20.0f;
    objw->spd[1] *= 20.0f;
    objw->spd[2] *= 20.0f;
    ZBAL(objw)->angy = atan2f(objw->spd[2], objw->spd[0]);
    objw->reg1 = 0;
    objw->reg2 = 8;
    ZBAL(objw)->timer = 0;
    objw->bun1++;
    htSoundSEKeyOn(0x4B04B001A00806L, objw->posi, 0, &ZBAL(objw)->se_nage);
    htSoundSEKeyOn(0xC80C80CA20104L, objw->posi, 0, NULL);

    SETVEC(v, 0.0f, -30.0f, 0.0f, 1.0f);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, -klonoa->rot[2]);
    sceVu0RotMatrixX(m, m, -klonoa->rot[0]);
    sceVu0RotMatrixY(m, m, -klonoa->rot[1]);
    sceVu0ApplyMatrix(v, m, v);
    objw->posi[0] = klonoa->posi[0] + v[0];
    objw->posi[1] = klonoa->posi[1] + v[1];
    objw->posi[2] = klonoa->posi[2] + v[2];
    objw->posi[3] = 1.0f;
}

static void htZBalSubPipeBeShoot(OBJWORK *objw) {
    // Inferred from the 0x40-byte frame and the demo's BeShoot and BitBeShoot locals.
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR ppos;
    sceVu0FVECTOR vec;
    f32 ang[4];

    ZBAL(objw)->flag = 1;
    if (++objw->reg1 >= 60) {
        objw->hitram |= 0x20;
    }
}

static void htZBalSubPipeBeJump2Init(OBJWORK *objw) {
    sceVu0FMATRIX m;
    sceVu0FVECTOR v;
    s32 itmp;
    OBJWORK *klonoa = GameGbl.klonoa;

    klonoa->reg0 &= ~1;
    itmp = HERO(klonoa)->spflag & ~3;
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->spd[2] = 0.0f;
    ZBAL(objw)->flag = 0;
    HERO(klonoa)->spflag = 0;
    objw->ang[0] = klonoa->muki[0];
    objw->ang[1] = klonoa->muki[1];
    objw->ang[2] = klonoa->muki[2];
    HERO(klonoa)->spflag = itmp;
    objw->bun1++;

    SETVEC(v, 0.0f, -1.0f, 0.0f, 1.0f);
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, klonoa->rot[2]);
    sceVu0RotMatrixX(m, m, klonoa->rot[0]);
    sceVu0RotMatrixY(m, m, klonoa->rot[1]);
    sceVu0ApplyMatrix(v, m, v);
    objw->posi[0] = klonoa->posi[0] + v[0];
    objw->posi[1] = klonoa->posi[1] + v[1];
    objw->posi[2] = klonoa->posi[2] + v[2];
    objw->posi[3] = 1.0f;
    sceVu0CopyVector(v, klonoa->posi);
    v[2] = 0.0f;
    sceVu0Normalize(v, v);
    objw->spd[0] = v[0] * 8.0f;
    objw->spd[1] = v[1] * 8.0f;
    objw->spd[2] = v[2] * 8.0f;
}

static void htZBalSubPipeBeJump2Wait(OBJWORK *objw) {
    // Retail can skip all writes to spd and still read it at 0x00165754.
    sceVu0FVECTOR spd;
    OBJWORK *klonoa = GameGbl.klonoa;

    ZBAL(objw)->flag = 0;
    ZBAL(objw)->pad0 = 1;
    if (RayCrsJudgzN(objw->posi, objw->spd) < 40.0f ||
        klonoa->bun0 != 27 || HERO(klonoa)->mochifuku != objw) {
        spd[0] = 0.2f * objw->spd[0];
        spd[1] = 0.2f * objw->spd[1];
        spd[2] = 0.2f * objw->spd[2];
    }
    if (objw->reg2 & 0x10) {
        spd[0] = objw->spd[0];
        spd[1] = objw->spd[1];
        spd[2] = objw->spd[2];
        objw->reg1 = 0;
        objw->reg2 = 8;
        objw->reg3 = 0;
        ZBAL(objw)->pad0 = 0;
        ZBAL(objw)->flag2 = 0;
        ZBAL(objw)->timer = 0;
        objw->bun1++;
    }
    if ((objw->hitram & 0xFFF) && HERO(klonoa)->mochifuku == objw) {
        HERO(klonoa)->mochifuku = NULL;
    }
    if (ZBAL(objw)->pad0 == 0) {
        spd[0] = 0.5f * objw->spd[0];
        spd[1] = 0.5f * objw->spd[1];
        spd[2] = 0.5f * objw->spd[2];
    }
    objw->posi[0] += spd[0];
    objw->posi[1] += spd[1];
    objw->posi[2] += spd[2];
}

static void htZBalSubPipeBeJump2(OBJWORK *objw) {
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR tspd;
    sceVu0FVECTOR spd;
    f32 dy;

    // Retail saves the initial speed at 0x001657A8 but never reads the copy.
    spd[0] = objw->spd[0];
    spd[1] = objw->spd[1];
    spd[2] = objw->spd[2];
    ZBAL(objw)->flag = 1;
    if (++objw->reg1 >= ZBAL(objw)->nageint) {
        SETVEC(objw->spd, 0.0f, 0.0f, 0.0f, 0.0f);
        objw->hitram |= 1;
        return;
    }
    SETVEC(tpos, objw->posi[0], objw->posi[1], objw->posi[2], 1.0f);
    SETVEC(tspd, objw->spd[0] * 2.0f, objw->spd[1] * 2.0f, objw->spd[2] * 2.0f, 1.0f);
    dy = RayCrsJudgzN(tpos, tspd);
    if (objw->option == 4) {
        // The port also tests option here before the distance test, with no effect.
    }
    if (dy < 10.0f && objw->option != 4) {
        objw->hitram |= 0x20;
        objw->reg5 = 1;
    }
}

static void htZBalSubNull(OBJWORK *objw) {
}

void htZakoBalSub(OBJWORK *objw) {
    ObjZakoBalSubTbl[objw->bun1](objw);
}

void htHitCheckBeamBit(OBJWORK *objw, sceVu0FVECTOR hit_pos, sceVu0FVECTOR vec, f32 len, f32 wid) {
    OBJWORK *balloon;
    s32 bit = 1;
    s32 next = 0;

    while ((balloon = OkGetOBJWORKD(7, 18, next, &next)) != NULL) {
        if (ZBAL(balloon)->model == 0) {
            if (htHitCheckPntLine(balloon->posi, hit_pos, vec, len, wid) == 1) {
                ZBAL(balloon)->f_taka_eff_bachi |= bit;
                sceVu0CopyVector(ZBAL(balloon)->eff_vec, vec);
            }
            bit <<= 1;
        }
    }
}

void htDeleteKlonoaMochiBit(void) {
    OBJWORK *balloon;
    s32 next = 0;

    while ((balloon = OkGetOBJWORKD(7, 18, next, &next)) != NULL) {
        if (ZBAL(balloon)->model == 0) {
            htZakoBalloonBitDead(balloon);
        }
    }
}

// The zero word between the two tables may be alignment padding.
void (*ObjZakoBalloonTbl[])(OBJWORK *) = {
    htZBalloonNull,
    func_00162928,
    func_00162A20,
    func_00162B38,
    htZBalloonMainPipe,
    htZBalloonDelInit,
    htZBalloonDelWait,
    htZBalloonDel,
    htZBalloonBitDelInit,
    htZBalloonBitDelWait,
    htZBalloonBitDel,
};

void (*ObjZakoBalSubTbl[])(OBJWORK *) = {
    htZBalSubNull,
    htZBalSubBeGotten,
    htZBalSubBeHadInit,
    htZBalSubBeHad,
    htZBalSubBeShootInit,
    htZBalSubBeShoot,
    htZBalSubBeJump2Init,
    htZBalSubBeJump2Wait,
    htZBalSubBeJump2,
    htZBalSubBitBeGotten,
    htZBalSubBitBeHadInit,
    htZBalSubBitBeHad,
    htZBalSubBitBeShootInit,
    htZBalSubBitBeShoot,
    htZBalSubBitBeJump2Init,
    htZBalSubBitBeJump2Wait,
    htZBalSubBitBeJump2,
    htZBalSubBitReturnInit,
    htZBalSubBitReturn,
    htZBalSubBitReturnEnd,
    htZBalSubPipeBeGotten,
    htZBalSubPipeBeHadInit,
    htZBalSubPipeBeHad,
    htZBalSubPipeBeShootInit,
    htZBalSubPipeBeShoot,
    htZBalSubPipeBeJump2Init,
    htZBalSubPipeBeJump2Wait,
    htZBalSubPipeBeJump2,
};
