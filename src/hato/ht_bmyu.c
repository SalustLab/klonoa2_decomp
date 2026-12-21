#include "ht_bcommon.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"

extern void abSetEnemyBreak(OBJWORK *teki);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void func_001E1210(OBJWORK *objw, s32 tekipic);
extern s32 htCalcInterPoint2RouteByY(f32 v0, f32 gg, f32 yy1, f32 yy0);
extern void htCallAbEffectSmokeCirc(OBJWORK *objw, sceVu0FVECTOR pos, s32 num, f32 yspd, f32 scale,
                                    s32 life, f32 spdxz);
extern s32 htHitCheckBalloonCmn3(sceVu0FVECTOR me_pos, f32 range);
extern s32 htHitCheckKlonoaBossCmn3(sceVu0FVECTOR pos, sceVu0FVECTOR tar_pos, f32 range);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);

typedef struct {
    SFXOBJ *sfx_bmyu;
    SFXOBJ *sfx_board;
    OBJWORK *boss;
    OBJWORK *obj_pad;
    sceVu0FVECTOR dpos;
    sceVu0FVECTOR rpos;
    sceVu0FVECTOR tar;
    s32 rt_max;
    s32 n_mot;
    s32 n_action;
    s32 t_action;
    f32 hit_klo_range;
    u8 pad54[0xC];
    f32 fall_g;
    f32 hit_range;
    f32 act_para00;
    f32 act_para01;
    htSndData se_board;
} htBoardMyuData;

typedef struct {
    u8 pad00[0xA8];
    s32 f_loop;
} htBoss04Data;

#define BMYU(objw) ((htBoardMyuData *)(objw)->work)

static void (*ObjBMyuPaTbl[])(OBJWORK *);
static void (*ObjBMyuTbl[])(OBJWORK *);
static void (*ObjBMyuSubTbl[])(OBJWORK *);

OBJWORK *htSetBoardMyu(sceVu0FVECTOR pos, sceVu0FVECTOR now, OBJWORK *boss);
void htBMyuSub(OBJWORK *objw);

OBJWORK *htSetBoardMyuPa(OBJWORK *boss) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0);
    if (objw == NULL)
        return NULL;

    objw->stat0 = 7;
    objw->stat1 = 14;
    objw->bun0 = 1;
    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1] - 500.0f;
    objw->posi[2] = boss->posi[2];
    objw->reg7 = (s32)boss;
    return objw;
}

static void htBMyuPaInit(OBJWORK *objw) {
    OBJWORK *boss;
    sceVu0FVECTOR tpos;

    boss = (OBJWORK *)objw->reg7;
    tpos[0] = boss->posi[0];
    tpos[1] = boss->posi[1] - 5.0f;
    tpos[2] = -200.0f - (htGetRand() % 20) * 10.0f;
    objw->reg1 = (s32)htSetBoardMyu(tpos, objw->posi, (OBJWORK *)objw->reg7);

    tpos[0] = boss->posi[0] - 300.0f;
    tpos[1] = boss->posi[1] - 5.0f;
    tpos[2] = -200.0f - (htGetRand() % 20) * 10.0f;
    objw->reg2 = (s32)htSetBoardMyu(tpos, objw->posi, (OBJWORK *)objw->reg7);

    tpos[0] = boss->posi[0] + 300.0f;
    tpos[1] = boss->posi[1] - 5.0f;
    tpos[2] = -200.0f - (htGetRand() % 20) * 10.0f;
    objw->reg3 = (s32)htSetBoardMyu(tpos, objw->posi, (OBJWORK *)objw->reg7);

    tpos[0] = boss->posi[0] + 200.0f;
    tpos[1] = boss->posi[1] - 5.0f;
    tpos[2] = -400.0f - (htGetRand() % 20) * 10.0f;
    objw->reg4 = (s32)htSetBoardMyu(tpos, objw->posi, (OBJWORK *)objw->reg7);

    tpos[0] = boss->posi[0] - 250.0f;
    tpos[1] = boss->posi[1] - 5.0f;
    tpos[2] = -400.0f - (htGetRand() % 20) * 10.0f;
    objw->reg5 = (s32)htSetBoardMyu(tpos, objw->posi, (OBJWORK *)objw->reg7);

    objw->reg0 = 180;
    objw->bun0++;
}

static void htBMyuPaMain(OBJWORK *objw) {
    OBJWORK *bmyu;

    if (objw->reg0-- == 0) {
        bmyu = (OBJWORK *)objw->reg4;
        bmyu->bun1 = 7;
        bmyu->freg0 = 0.93f + (htGetRand() & 0x1F) * (1.0f / 600.0f);
        bmyu = (OBJWORK *)objw->reg5;
        bmyu->bun1 = 7;
        bmyu->freg0 = 0.7f + (htGetRand() & 0x1F) * (1.0f / 600.0f);
        objw->reg0 = 200 + (htGetRand() & 0x1F);
        objw->bun0++;
    }
}

static void htBMyuPaWait(OBJWORK *objw) {
    OBJWORK *bmyu;

    if (objw->reg0-- == 0) {
        bmyu = (OBJWORK *)objw->reg1;
        bmyu->bun1 = 7;
        bmyu->freg0 = 0.93f + (htGetRand() & 0x1F) * (1.0f / 600.0f);
        bmyu = (OBJWORK *)objw->reg2;
        bmyu->bun1 = 7;
        bmyu->freg0 = 0.85f + (htGetRand() & 0x1F) * (1.0f / 600.0f);
        bmyu = (OBJWORK *)objw->reg3;
        bmyu->bun1 = 7;
        bmyu->freg0 = 0.75f + (htGetRand() & 0x1F) * (1.0f / 600.0f);
        objw->bun0++;
    }
}

static void htBMyuPaEnd(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

void htBMyuPa(OBJWORK *objw) {
    ObjBMyuPaTbl[objw->bun0](objw);
}

OBJWORK *htSetBoardMyu(sceVu0FVECTOR pos, sceVu0FVECTOR now, OBJWORK *boss) {
    OBJWORK *objw;

    objw = htGetObjworkMem(0x100);
    if (objw == NULL)
        return NULL;

    BMYU(objw)->sfx_bmyu = GetSfxObjectData(0x1C6);
    SetObjClipFlag(BMYU(objw)->sfx_bmyu, 0);
    SetActIp(BMYU(objw)->sfx_bmyu, 1);
    BMYU(objw)->sfx_board = GetSfxObjectData(0x91);
    SetObjClipFlag(BMYU(objw)->sfx_board, 0);
    SetActIp(BMYU(objw)->sfx_board, 1);

    objw->stat0 = 7;
    objw->stat1 = 13;
    objw->bun0 = 1;
    objw->bun1 = 1;
    BMYU(objw)->fall_g = 0.5f;
    objw->rtw.rtp = GetMichiAdrs(0);
    BMYU(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
    SetMichinori(&objw->rtw, 0);

    BMYU(objw)->tar[0] = pos[0];
    BMYU(objw)->tar[1] = pos[1];
    BMYU(objw)->tar[2] = pos[2];
    objw->posi[0] = now[0];
    objw->posi[1] = now[1];
    objw->posi[2] = now[2];
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    BMYU(objw)->hit_klo_range = 40.0f;
    BMYU(objw)->hit_range = 40.0f;
    BMYU(objw)->boss = boss;
    return objw;
}

static void htCalcDrawPoint(sceVu0FVECTOR opos, sceVu0FVECTOR tpos, sceVu0FVECTOR dpos, sceVu0FVECTOR rpos) {
    dpos[0] = opos[0] + tpos[0] - rpos[0];
    dpos[1] = opos[1] + tpos[1] - rpos[1];
    dpos[2] = opos[2] + tpos[2] - rpos[2];
}

static void htDrawBMyu(OBJWORK *objw) {
    htDrawModel2(objw, BMYU(objw)->sfx_bmyu, BMYU(objw)->dpos, objw->rot, 1.0f, 4);
    htDrawModel2(objw, BMYU(objw)->sfx_board, BMYU(objw)->dpos, objw->rot, 1.0f, 4);
    abSetShadow(objw->posi, BMYU(objw)->sfx_bmyu);
}

static void htBMyuInit(OBJWORK *objw) {
    objw->draw = htDrawBMyu;
    BMYU(objw)->n_mot = 2;
    SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
    SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
    objw->bun0++;
}

static void htBMyuMain(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    OBJWORK *kazd;

    htBMyuSub(objw);
    htCalcDrawPoint(objw->posi, objw->ang, BMYU(objw)->dpos, BMYU(objw)->rpos);
    if (objw->bun1 > 3 && ((HERO_WORK *)klonoa->work)->kasokuLvL != 3 && objw->bun1 < 11)
        objw->bun1 = 11;

    kazd = GameGbl.kazd;
    if (kazd->hitram == 0 && !(kazd->reg1 & 2) && htHitCheckKlonoaBossCmn3(kazd->posi, objw->posi, 100.0f)) {
        func_001E1210(NULL, 13);
        objw->bun0 = 3;
    }
}

static void htBMyuDelete(OBJWORK *objw) {
    htSoundSEKeyOFF(&BMYU(objw)->se_board);
    abSetEnemyBreak(objw);
    EraseSfxObject(BMYU(objw)->sfx_bmyu);
    EraseSfxObject(BMYU(objw)->sfx_board);
    htDeleteObjwork(objw);
}

void htBMyu(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (((htBoss04Data *)BMYU(objw)->boss->work)->f_loop)
        objw->posi[2] -= 68000.0f;

    htHitCheckKlonoaMe(objw->posi, BMYU(objw)->hit_klo_range);
    if (htHitCheckBalloonCmn3(objw->posi, BMYU(objw)->hit_range))
        objw->bun0 = 3;
    if (objw->posi[2] < klonoa->posi[2] - 500.0f || objw->posi[2] - klonoa->posi[2] > 15000.0f)
        objw->bun0 = 3;

    ObjBMyuTbl[objw->bun0](objw);
}

static void htBMyuSubJumpInit(OBJWORK *objw) {
    s32 time;

    objw->spd[1] = 0.0f;
    time = htCalcInterPoint2RouteByY(objw->spd[1], BMYU(objw)->fall_g, objw->posi[1], BMYU(objw)->tar[1]);
    objw->spd[0] = (BMYU(objw)->tar[0] - objw->posi[0]) / time;
    objw->spd[2] = BMYU(objw)->tar[2] / time;
    objw->freg0 = 0.0f;
    objw->bun1++;
}

static void htBMyuSubJump(OBJWORK *objw) {
    OBJWORK *boss = BMYU(objw)->boss;
    sceVu0FVECTOR pos;

    objw->freg0 += objw->spd[2];
    objw->posi[2] = boss->posi[2] + objw->freg0;
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BMYU(objw)->fall_g;
    if (objw->posi[1] > BMYU(objw)->tar[1]) {
        objw->posi[0] = BMYU(objw)->tar[0];
        objw->posi[1] = BMYU(objw)->tar[1];
        objw->posi[2] = boss->posi[2] + BMYU(objw)->tar[2];
        objw->bun1++;
        sceVu0CopyVector(pos, objw->posi);
        pos[1] = -10.0f;
        htCallAbEffectSmokeCirc(objw, pos, 6, -0.5f, 2.5f, 60, 3.0f);
    }
}

static void htBMyuSubWaitInit(OBJWORK *objw) {
    f32 spdx;

    spdx = (htGetRand() % 100) / 50.0f + 3.0f;
    spdx = htGetRand() % 2 ? spdx : -spdx;
    objw->spd[0] = spdx;
    objw->bun1++;
    if (objw->spd[0] < 0.0f)
        BMYU(objw)->n_mot = 5;
    else
        BMYU(objw)->n_mot = 3;
    SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
    SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
    objw->reg0 = 0;
    htSoundSEKeyOn(0xC80C823A0DF0AL, objw->posi, 0, &BMYU(objw)->se_board);
}

static void htBMyuSubWait(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR pos;

    objw->spd[2] = klonoa->spd[2];
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];
    objw->posi[0] += objw->spd[0];
    if (objw->posi[0] > 310.0f || objw->posi[0] < -310.0f) {
        objw->spd[0] = -objw->spd[0];
        objw->posi[0] += objw->spd[0];
        if (objw->spd[0] < 0.0f)
            BMYU(objw)->n_mot = 5;
        else
            BMYU(objw)->n_mot = 3;
        SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
        SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
    }

    objw->reg0++;
    if ((objw->reg0 & 0xF) == 0) {
        sceVu0CopyVector(pos, objw->posi);
        pos[1] = -10.0f;
        htCallAbEffectSmokeCirc(objw, pos, 3, -0.5f, 2.5f, 20, 3.0f);
    }
}

static void htBMyuSubActionSet(OBJWORK *objw) {
    BMYU(objw)->t_action = 180;
    objw->spd[0] = BMYU(objw)->act_para00;
    objw->bun1++;
}

static void htBMyuSubAction(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    if (--BMYU(objw)->t_action == -1)
        objw->bun1++;
}

static void htBMyuSubAttackSet(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->spd[2] = klonoa->spd[2];
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];

    BMYU(objw)->n_mot = 7;
    SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
    SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
    objw->spd[1] = -7.0f;
    objw->bun1++;
}

static void htBMyuSubAttackJump(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->spd[2] = klonoa->spd[2];
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BMYU(objw)->fall_g;
    if (objw->spd[1] < 0.0f) {
        BMYU(objw)->n_mot++;
        SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
        SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
        objw->bun1++;
    }
}

static void htBMyuSubAttackJump2(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR pos, smoke;

    objw->spd[2] = klonoa->spd[2];
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += BMYU(objw)->fall_g;
    MichiPosi(&objw->rtw, pos);
    if (objw->posi[1] > pos[1]) {
        BMYU(objw)->n_mot = 2;
        SetActIp(BMYU(objw)->sfx_bmyu, BMYU(objw)->n_mot);
        SetActIp(BMYU(objw)->sfx_board, BMYU(objw)->n_mot);
        objw->posi[1] = pos[1];

        sceVu0CopyVector(smoke, objw->posi);
        smoke[1] = -10.0f;
        htCallAbEffectSmokeCirc(objw, smoke, 6, -0.5f, 2.5f, 60, 3.0f);
        objw->reg0 = 0;
        objw->bun1++;
    }
}

static void htBMyuSubAttack(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;
    sceVu0FVECTOR pos;

    objw->spd[2] = klonoa->spd[2] * objw->freg0;
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];

    objw->reg0++;
    if ((objw->reg0 & 0xF) == 0) {
        sceVu0CopyVector(pos, objw->posi);
        pos[1] = -10.0f;
        htCallAbEffectSmokeCirc(objw, pos, 3, -0.5f, 2.5f, 20, 3.0f);
    }
}

static void htBMyuSubEscapeSet(OBJWORK *objw) {
    f32 tmp;

    tmp = objw->posi[0];
    tmp = tmp < 0.0f ? -tmp : tmp;
    if (tmp < 100.0f) {
        if (htGetRand() % 2)
            objw->spd[0] = -3.0f;
        else
            objw->spd[0] = 3.0f;
    } else if (objw->posi[0] < 0.0f) {
        objw->spd[0] = -3.0f;
    } else {
        objw->spd[0] = 3.0f;
    }
    objw->bun1++;
}

static void htBMyuSubEscape(OBJWORK *objw) {
    OBJWORK *klonoa = GameGbl.klonoa;

    objw->spd[2] = klonoa->spd[2] * objw->freg0;
    if (objw->spd[2] < 3.0f)
        objw->spd[2] = 3.0f;
    objw->posi[2] += objw->spd[2];
    objw->posi[0] += objw->spd[0];
    if (objw->posi[0] > 280.0f || objw->posi[0] < -280.0f) {
        objw->spd[1] = -15.0f;
        objw->bun1++;
    }
}

static void htBMyuSubEscapeJump(OBJWORK *objw) {
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    objw->spd[1] += BMYU(objw)->fall_g;
    if (objw->posi[1] > 30.0f)
        objw->bun0 = 3;
}

void htBMyuSub(OBJWORK *objw) {
    ObjBMyuSubTbl[objw->bun1](objw);
}

// The three null handlers return immediately in retail.
extern void htBMyuPaNull(OBJWORK *objw);
extern void htBMyuNull(OBJWORK *objw);
extern void htBMyuSubNull(OBJWORK *objw);

static void (*ObjBMyuPaTbl[])(OBJWORK *) = {
    htBMyuPaNull,
    htBMyuPaInit,
    htBMyuPaMain,
    htBMyuPaWait,
    htBMyuPaEnd
};

static void (*ObjBMyuTbl[])(OBJWORK *) = {
    htBMyuNull,
    htBMyuInit,
    htBMyuMain,
    htBMyuDelete
};

static void (*ObjBMyuSubTbl[])(OBJWORK *) = {
    htBMyuSubNull,
    htBMyuSubJumpInit,
    htBMyuSubJump,
    htBMyuSubWaitInit,
    htBMyuSubWait,
    htBMyuSubActionSet,
    htBMyuSubAction,
    htBMyuSubAttackSet,
    htBMyuSubAttackJump,
    htBMyuSubAttackJump2,
    htBMyuSubAttack,
    htBMyuSubEscapeSet,
    htBMyuSubEscape,
    htBMyuSubEscapeJump
};
