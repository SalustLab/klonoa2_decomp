#include "ht_bcommon.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    SFXOBJ *sfx_belt1;
    SFXOBJ *sfx_belt2;
    u8 pad08[8];
    s32 tpos_st;
    s32 n_flaer;
    f32 flaer_dd;
    u8 pad1C[4];
    s32 f_mist_ball;
    u8 pad24[0xC];
    htSndData se_muteki;
    htSndData se_move;
    htSndData se_ugoki;
    htSndData se_birth;
    sceVu0IVECTOR col;
    sceVu0IVECTOR tar;
    sceVu0FVECTOR tpos[128];
} htMistData;

// Fields of the parent used here, as in ht_boss06.c.
typedef struct {
    u8 pad00[0x200];
    s32 rt_max;
    u8 pad204[0x70];
    f32 mist_len;
    u8 pad278[0x5C];
    s32 rt_dash_mist_rolling_spd;
    u8 pad2D8[0x14];
    s32 rt_dash_mist_around;
    u8 pad2F0[0x54];
    s32 mist_go_around;
    s32 mist_spd;
    u8 pad34C[0x14];
    s32 tex_mist;
    u8 pad364[0xC];
    s32 f_mist_hit;
} htBoss06Data;

#define MIST(objw) ((htMistData *)(objw)->work)
#define BOSS06(objw) ((htBoss06Data *)(objw)->work)

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);
extern void abSetEbWaveA(sceVu0FVECTOR pos, f32 scale);
extern void abSetEnemyBreak(OBJWORK *objw);
extern void htDrawSphere(sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 len, s32 tex, s32 x_max, s32 y_max, s32 f_abe);
extern s32 htHitCheckBalloonCmn(sceVu0FVECTOR pos, f32 range, f32 height);
extern s32 htHitCheckBalloonCmn2(sceVu0FVECTOR pos, f32 range);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htSoundSEKeyOFF(htSndData *data);

void htSetBoss06MistBall(OBJWORK *boss, s32 rt_spd, s32 offset) {
    OBJWORK *objw = htGetObjworkMem(0x1000);
    s32 mcn;
    s32 dir;

    if (objw != NULL) {
        objw->stat0 = 7;
        objw->stat1 = 5;
        objw->bun0 = 1;
        MIST(objw)->sfx_belt1 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt1, 0);
        SetActIp(MIST(objw)->sfx_belt1, 1);
        MIST(objw)->sfx_belt2 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt2, 0);
        SetActIp(MIST(objw)->sfx_belt2, 1);
        objw->reg5 = rt_spd;
        objw->reg7 = (s32)boss;
        objw->freg7 = 30.0f;
        SetRouteNo(&objw->rtw, 0);
        objw->reg6 = GetRouteLength(objw->rtw.rtp) << 12;
        mcn = GetMichinori(&boss->rtw);
        dir = rt_spd < 0 ? -1 : 1;
        mcn += dir * offset;
        SetMichinori(&objw->rtw, mcn);
    }
}

void htSetBoss06MistBallDash(OBJWORK *boss, s32 rt_spd, s32 offset) {
    OBJWORK *objw = htGetObjworkMem(0x1000);
    s32 mcn;
    s32 dir;

    if (objw != NULL) {
        objw->stat0 = 7;
        objw->stat1 = 5;
        objw->bun0 = 10;
        MIST(objw)->sfx_belt1 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt1, 0);
        SetActIp(MIST(objw)->sfx_belt1, 1);
        MIST(objw)->sfx_belt2 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt2, 0);
        SetActIp(MIST(objw)->sfx_belt2, 1);
        objw->reg0 = rt_spd;
        objw->reg7 = (s32)boss;
        objw->freg4 = 0.0f;
        objw->freg5 = 0.0f;
        objw->freg7 = 30.0f;
        objw->rtw.rtp = GetMichiAdrs(0);
        objw->reg6 = GetRouteLength(objw->rtw.rtp) << 12;
        mcn = GetMichinori(&boss->rtw);
        dir = rt_spd < 0 ? -1 : 1;
        mcn += dir * offset;
        SetMichinori(&objw->rtw, mcn);
    }
}

void htSetBoss06MistBallGenkiDama(OBJWORK *boss) {
    OBJWORK *objw = htGetObjworkMem(0x1000);

    if (objw != NULL) {
        MIST(objw)->sfx_belt1 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt1, 0);
        SetActIp(MIST(objw)->sfx_belt1, 1);
        MIST(objw)->sfx_belt2 = GetSfxObjectData(905);
        SetObjClipFlag(MIST(objw)->sfx_belt2, 0);
        SetActIp(MIST(objw)->sfx_belt2, 1);
        objw->stat0 = 7;
        objw->stat1 = 5;
        objw->bun0 = 17;
        objw->reg7 = (s32)boss;
        objw->freg7 = 300.0f;
    }
}

static void htDrawMist(OBJWORK *objw) {
    sceVu0FVECTOR rot;

    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    htDrawModel2(objw, MIST(objw)->sfx_belt1, objw->posi, rot, 1.3f, 1);
    rot[0] = M_PI_2f;
    htDrawModel2(objw, MIST(objw)->sfx_belt2, objw->posi, rot, 1.3f, 1);
}

static void htDrawEffMist(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    htDrawSphere(objw->posi, objw->rot, objw->freg7, BOSS06(boss)->tex_mist, 10, 10, 0);
    c0[0] = 255;
    c0[1] = 255;
    c0[2] = 255;
    c0[3] = 128;
    c1[0] = 32;
    c1[1] = 32;
    c1[2] = 128;
    c1[3] = 0;
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, 50.0f, c0, c1, -50.0f);
}

static void htDrawEffMistAAA(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    if (MIST(objw)->f_mist_ball == 1) {
        htDrawSphere(objw->posi, objw->rot, objw->freg7, BOSS06(boss)->tex_mist, 10, 10, 0);
    }
    c0[0] = 255;
    c0[1] = 255;
    c0[2] = 255;
    c0[3] = 128;
    c1[0] = 32;
    c1[1] = 32;
    c1[2] = 128;
    c1[3] = 0;
    objw->posi[3] = 1.0f;
    abDrawFlaer(objw->posi, objw->freg5, c0, c1, -50.0f);
}

static void htDrawEffMist2(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    htDrawSphere(objw->posi, objw->rot, objw->freg7, BOSS06(boss)->tex_mist, 10, 10, 1);
}

static void htDrawEffMist3(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    f32 scale;
    s32 idx;
    s32 i;

    htDrawSphere(objw->posi, objw->rot, objw->freg7, BOSS06(boss)->tex_mist, 10, 10, 0);
    c0[0] = MIST(objw)->col[0];
    c0[1] = MIST(objw)->col[1];
    c0[2] = MIST(objw)->col[2];
    c0[3] = MIST(objw)->col[3];
    c1[0] = 0;
    c1[1] = 0;
    c1[2] = 0;
    c1[3] = 0;
    scale = 70.0f;
    idx = MIST(objw)->tpos_st;
    for (i = 0; i < MIST(objw)->n_flaer; i += 2) {
        abDrawFlaer(MIST(objw)->tpos[idx], scale, c0, c1, -30.0f);
        scale += MIST(objw)->flaer_dd;
        if (--idx < 0) {
            idx += 128;
        }
    }
}

static void htDrawEffMist4(OBJWORK *objw) {
    sceVu0IVECTOR c0;
    sceVu0IVECTOR c1;
    f32 scale;
    s32 idx;
    s32 i;

    c0[0] = MIST(objw)->col[0];
    c0[1] = MIST(objw)->col[1];
    c0[2] = MIST(objw)->col[2];
    c0[3] = MIST(objw)->col[3];
    c1[0] = 0;
    c1[1] = 0;
    c1[2] = 0;
    c1[3] = 0;
    scale = 70.0f;
    idx = MIST(objw)->tpos_st;
    for (i = 0; i < MIST(objw)->n_flaer; i += 2) {
        abDrawFlaer(MIST(objw)->tpos[idx], scale, c0, c1, -30.0f);
        scale += MIST(objw)->flaer_dd;
        if (--idx < 0) {
            idx += 128;
        }
    }
}

static void htMistCalcColPos(OBJWORK *objw) {
    s32 idx = MIST(objw)->tpos_st;
    s32 i;

    if (++idx >= 128) {
        idx = 0;
    }
    MIST(objw)->tpos_st = idx;
    sceVu0CopyVector(MIST(objw)->tpos[idx], objw->posi);
    for (i = 0; i < 4; i++) {
        if (MIST(objw)->col[i] < MIST(objw)->tar[i]) {
            MIST(objw)->col[i] += 2;
        } else if (MIST(objw)->col[i] > MIST(objw)->tar[i]) {
            MIST(objw)->col[i] -= 2;
        }
    }
}

static void htBoss06MistBallInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    s32 i;

    objw->bun0++;
    objw->dreff = htDrawEffMist4;
    MichiPosi(&objw->rtw, pos);
    objw->posi[1] = pos[1] - BOSS06(boss)->mist_len;
    objw->posi[0] = boss->posi[0];
    objw->posi[2] = boss->posi[2];
    MIST(objw)->col[0] = 0;
    MIST(objw)->col[1] = 0;
    MIST(objw)->col[2] = 0;
    MIST(objw)->col[3] = 0;
    MIST(objw)->tar[0] = 128;
    MIST(objw)->tar[1] = 128;
    MIST(objw)->tar[2] = 128;
    MIST(objw)->tar[3] = 128;
    MIST(objw)->flaer_dd = 0.5f;
    MIST(objw)->n_flaer = 16;
    objw->reg0 = 120;
    MIST(objw)->tpos_st = 0;
    for (i = 0; i < 128; i++) {
        sceVu0CopyVector(MIST(objw)->tpos[i], objw->posi);
    }
    htSoundSEKeyOn(0xC80C805A0E20CL, objw->posi, 0, &MIST(objw)->se_ugoki);
}

static void htBoss06MistBallMainBefore(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    objw->posi[0] = boss->posi[0];
    objw->posi[2] = boss->posi[2];
    objw->rot[1] = htRotateRot(objw->rot[1], 0.01570796f);
    htMistCalcColPos(objw);
    if (objw->reg0-- == 0) {
        objw->draw = htDrawMist;
        objw->dreff = htDrawEffMist3;
        objw->bun0++;
    }
}

static void htBoss06MistBallMain(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    objw->posi[0] = boss->posi[0];
    objw->posi[2] = boss->posi[2];
    objw->rot[1] = htRotateRot(objw->rot[1], 0.03141592f);
    if (htHitCheckBalloonCmn2(objw->posi, 60.0f)) {
        abSetEbWaveA(objw->posi, 1.0f);
        BOSS06(boss)->f_mist_hit = 1;
        objw->bun0 = 4;
    }
    htMistCalcColPos(objw);
    htHitCheckKlonoaMe(objw->posi, 32.0f);
}

static void htBoss06MistBallRollingInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    s32 mcn;

    objw->reg0 = -htSearchKlonoa(boss, BOSS06(boss)->mist_spd, objw->reg6);
    objw->reg1 = 0;
    BOSS06(boss)->f_mist_hit = 0;
    boss->bun0 = 36;
    mcn = GetMichinori(&boss->rtw);
    SetMichinori(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    MIST(objw)->tar[0] = 128;
    MIST(objw)->tar[1] = 0;
    MIST(objw)->tar[2] = 0;
    MIST(objw)->tar[3] = 128;
    MIST(objw)->flaer_dd = -2.0f;
    MIST(objw)->n_flaer = 64;
    htSoundSEKeyOn(0xC80C805A0E20BL, objw->posi, 0, &MIST(objw)->se_muteki);
    htSoundSEKeyOFF(&MIST(objw)->se_ugoki);
    objw->bun0++;
}

static void htBoss06MistBallRolling(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    s32 spd;

    MichiMove(&objw->rtw, objw->reg0);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->rot[1] += 0.06283184f;
    if (objw->rot[1] < -M_PIf) {
        objw->rot[1] += M_TWOPIf;
    } else if (objw->rot[1] > M_PIf) {
        objw->rot[1] -= M_TWOPIf;
    }

    spd = objw->reg0 < 0 ? -objw->reg0 : objw->reg0;
    objw->reg1 += spd;
    if (objw->reg1 > BOSS06(boss)->mist_go_around * (objw->reg6 / 4)) {
        objw->bun0++;
    }
    if (htHitCheckBalloonCmn2(objw->posi, 80.0f)) {
        abSetEbWaveA(objw->posi, 1.0f);
        objw->reg0 = -objw->reg0;
    }
    htMistCalcColPos(objw);
    htHitCheckKlonoaMe(objw->posi, 32.0f);
}

static void htBoss06MistBallRollingEndInit(OBJWORK *objw) {
    objw->draw = NULL;
    MIST(objw)->tar[0] = 128;
    MIST(objw)->tar[1] = 128;
    MIST(objw)->tar[2] = 128;
    MIST(objw)->tar[3] = 128;
    htSoundSEKeyOFF(&MIST(objw)->se_muteki);
    objw->reg0 = 120;
    objw->bun0++;
}

static void htBoss06MistBallRollingEnd(OBJWORK *objw) {
    htMistCalcColPos(objw);
    if (objw->reg0-- == 0) {
        objw->dreff = htDrawEffMist4;
        MIST(objw)->tar[0] = 0;
        MIST(objw)->tar[1] = 0;
        MIST(objw)->tar[2] = 0;
        MIST(objw)->tar[3] = 0;
        objw->reg0 = 140;
        objw->bun0++;
    }
}

static void htBoss06MistBallRollingEnd2(OBJWORK *objw) {
    htMistCalcColPos(objw);
    if (objw->reg0-- == 0) {
        objw->bun0++;
    }
}

static void htBoss06MistBallDashInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    objw->draw = NULL;
    objw->bun0++;
    objw->dreff = htDrawEffMistAAA;
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - BOSS06(boss)->mist_len;
    objw->posi[2] = pos[2];
    objw->reg3 = 60;
    MIST(objw)->f_mist_ball = 0;
    htSoundSEKeyOn(0xC80C805A0E20AL, objw->posi, 0, &MIST(objw)->se_birth);
}

static void htBoss06MistBallDashWait(OBJWORK *objw) {
    objw->freg4 = htRotateRot(objw->freg4, 0.1570796f);
    objw->freg5 = sinf(objw->freg4) * 40.0f + 30.0f;
    if (objw->reg3-- == 0) {
        htSoundSEKeyOFF(&MIST(objw)->se_birth);
        objw->freg5 = 70.0f;
        objw->reg3 = 60;
        objw->bun0++;
    }
}

static void htBoss06MistBallDash(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    objw->posi[1] -= objw->spd[1];
    objw->spd[1] -= objw->freg0;
    MichiMove(&objw->rtw, objw->reg0);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - BOSS06(boss)->mist_len;
    objw->posi[2] = pos[2];
    objw->rot[1] = htRotateRot(objw->rot[1], 0.03141592f);
    if (htHitCheckBalloonCmn(objw->posi, 80.0f, 70.0f)) {
        abSetEbWaveA(objw->posi, 1.0f);
        BOSS06(boss)->f_mist_hit = 1;
        objw->bun0 = 13;
    }
    if (objw->reg3 != 0) {
        objw->reg3--;
        return;
    }
    MIST(objw)->f_mist_ball = 1;
    objw->draw = htDrawMist;
    htHitCheckKlonoaMe(objw->posi, 32.0f);
}

static void htBoss06MistBallRolling2Init(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    s32 mcn;

    objw->reg0 = -htSearchKlonoa(objw, BOSS06(boss)->rt_dash_mist_rolling_spd, BOSS06(boss)->rt_max);
    objw->reg1 = 0;
    mcn = GetMichinori(&objw->rtw);
    SetMichinori(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->bun0++;
}

static void htBoss06MistBallRolling2(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    OBJWORK *boss = (OBJWORK *)objw->reg7;
    s32 spd;

    MichiMove(&objw->rtw, objw->reg0);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->rot[1] += 0.06283184f;
    if (objw->rot[1] < -M_PIf) {
        objw->rot[1] += M_TWOPIf;
    } else if (objw->rot[1] > M_PIf) {
        objw->rot[1] -= M_TWOPIf;
    }

    spd = objw->reg0 < 0 ? -objw->reg0 : objw->reg0;
    objw->reg1 += spd;
    if (objw->reg1 > BOSS06(boss)->rt_dash_mist_around * (objw->reg6 / 4)) {
        objw->bun0++;
    }
    if (htHitCheckBalloonCmn2(objw->posi, 80.0f)) {
        abSetEbWaveA(objw->posi, 1.0f);
        objw->reg0 = -objw->reg0;
    }
    htHitCheckKlonoaMe(objw->posi, 32.0f);
}

static void htBoss06MistBallGenkiDamaInit(OBJWORK *objw) {
    OBJWORK *boss;

    objw->bun0++;
    objw->draw = htDrawMist;
    objw->dreff = htDrawEffMist2;
    boss = (OBJWORK *)objw->reg7;
    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1];
    objw->posi[2] = boss->posi[2];
}

static void htBoss06MistBallGenkiDamaWait(OBJWORK *objw) {
    OBJWORK *boss = (OBJWORK *)objw->reg7;

    objw->posi[0] = boss->posi[0];
    objw->posi[1] = boss->posi[1];
    objw->posi[2] = boss->posi[2];
    if (boss->bun1 == 31) {
        objw->bun0++;
    }
}

void htBoss06MistBallDel(OBJWORK *objw) {
    abSetEnemyBreak(objw);
    htSoundSEKeyOn(0x4B04B000A10007L, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&MIST(objw)->se_ugoki);
    htSoundSEKeyOFF(&MIST(objw)->se_birth);
    htSoundSEKeyOFF(&MIST(objw)->se_move);
    htSoundSEKeyOFF(&MIST(objw)->se_muteki);
    EraseSfxObject(MIST(objw)->sfx_belt1);
    EraseSfxObject(MIST(objw)->sfx_belt2);
    htDeleteObjwork(objw);
}

static void htBoss06MistBallNull(OBJWORK *objw) {
}

void (*ObjBoss06MistBallTbl[])(OBJWORK *) = {
    htBoss06MistBallNull,
    htBoss06MistBallInit,
    htBoss06MistBallMainBefore,
    htBoss06MistBallMain,
    htBoss06MistBallRollingInit,
    htBoss06MistBallRolling,
    htBoss06MistBallRollingEndInit,
    htBoss06MistBallRollingEnd,
    htBoss06MistBallRollingEnd2,
    htBoss06MistBallDel,
    htBoss06MistBallDashInit,
    htBoss06MistBallDashWait,
    htBoss06MistBallDash,
    htBoss06MistBallRolling2Init,
    htBoss06MistBallRolling2,
    htBoss06MistBallDel,
    htBoss06MistBallGenkiDamaInit,
    htBoss06MistBallGenkiDamaWait,
    htBoss06MistBallDel,
};

void htBoss06MistBall(OBJWORK *objw) {
    ObjBoss06MistBallTbl[objw->bun0](objw);
}
