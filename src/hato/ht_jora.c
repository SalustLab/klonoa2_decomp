#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

typedef struct {
    SFXOBJ *sfx;
    s32 rt_spd;
    s32 rt_spd_def;
    s32 rt_now;
    s32 rt_st;
    s32 rt_ed;
    u8 pad18[8];
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
} htEvJoraBallData;

typedef struct {
    SFXOBJ *sfx_jora;
    SFXOBJ *sfx_ball[3];
    sceVu0FVECTOR tpos;
    sceVu0FVECTOR boff;
    s32 rt_max;
    s32 rt_spd;
    s32 rt_spd_def;
    s32 rt_now;
    s32 n_mot_jora;
    s32 now_ball;
    u8 pad48[8];
    f32 fall_g;
    f32 jora_off_y;
    f32 ball_off_y;
    f32 tary;
    htEvJoraBallData jb[2];
} htEvJoraData;

typedef struct {
    u8 pad00[0x54];
    s32 f_jora;
} HT_GBL_BOSS;

#define JORA(objw) ((htEvJoraData *)(objw)->work)

extern HT_GBL_BOSS *ht_g_boss;
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void OkInitBalloonHitDead(OBJWORK *objw, ZAKO_COMMON *work);
extern OBJWORK *htHitCheckBalloonCmn6(sceVu0FVECTOR pos, sceVu0FVECTOR vec, f32 len, f32 wid);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern f32 htReviseRotRev(f32 now, f32 tar, f32 div);

static void htEvJoraSub(OBJWORK *);

void htSetJora(void) {
    OBJWORK *objw = htGetObjworkMem(0x400);

    if (objw != NULL) {
        JORA(objw)->sfx_jora = GetSfxObjectData(396);
        SetObjClipFlag(JORA(objw)->sfx_jora, 0);
        SetActIp(JORA(objw)->sfx_jora, 1);
        JORA(objw)->jb[0].sfx = GetSfxObjectData(411);
        SetObjClipFlag(JORA(objw)->jb[0].sfx, 0);
        SetActIp(JORA(objw)->jb[0].sfx, 2);
        SetActSpeed(JORA(objw)->jb[0].sfx, 0.0f);
        JORA(objw)->jb[1].sfx = GetSfxObjectData(411);
        SetObjClipFlag(JORA(objw)->jb[1].sfx, 0);
        SetActIp(JORA(objw)->jb[1].sfx, 2);
        SetActSpeed(JORA(objw)->jb[1].sfx, 0.0f);
        objw->stat0 = 7;
        objw->stat1 = 39;
        objw->bun0 = 1;
        SetRouteNo(&objw->rtw, 2);
        JORA(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
        JORA(objw)->jb[0].rt_st = 208 << 12;
        JORA(objw)->jb[0].rt_ed = 408 << 12;
        JORA(objw)->jb[1].rt_st = 472 << 12;
        JORA(objw)->jb[1].rt_ed = 672 << 12;
        JORA(objw)->jora_off_y = -53.0f;

        SetMichinori(&objw->rtw, JORA(objw)->rt_max * 3 / 4);
        JORA(objw)->jb[1].rt_now = JORA(objw)->rt_max * 3 / 4;
        MichiPosi(&objw->rtw, JORA(objw)->jb[1].pos);
        JORA(objw)->ball_off_y = JORA(objw)->jb[1].pos[1];
        SetMichinori(&objw->rtw, JORA(objw)->rt_max * 3 / 8);
        JORA(objw)->jb[0].rt_now = JORA(objw)->rt_max * 3 / 8;
        MichiPosi(&objw->rtw, JORA(objw)->jb[0].pos);
        JORA(objw)->ball_off_y = JORA(objw)->jb[0].pos[1];
        MichiPosi(&objw->rtw, objw->posi);
        JORA(objw)->jora_off_y = objw->posi[1] - 53.0f;
        objw->posi[1] = JORA(objw)->jora_off_y;
        JORA(objw)->fall_g = 0.2f;
    }
}

static void htDrawEvJora(OBJWORK *objw) {
    htDrawModel2(objw, JORA(objw)->sfx_jora, objw->posi, objw->rot, 1.0f, 2);
    htDrawModel2(objw, JORA(objw)->jb[0].sfx, JORA(objw)->jb[0].pos, JORA(objw)->jb[0].rot, 1.5f, 2);
    htDrawModel2(objw, JORA(objw)->jb[1].sfx, JORA(objw)->jb[1].pos, JORA(objw)->jb[1].rot, 1.5f, 2);
}

static void htDrawEffEvJora(OBJWORK *objw) {
    abSetShadow(JORA(objw)->jb[0].pos, JORA(objw)->jb[0].sfx);
    abSetShadow(JORA(objw)->jb[1].pos, JORA(objw)->jb[1].sfx);
}

void htSetJora0402(void) {
    OBJWORK *objw = htGetObjworkMem(0x400);

    if (objw != NULL) {
        JORA(objw)->sfx_jora = GetSfxObjectData(396);
        SetObjClipFlag(JORA(objw)->sfx_jora, 0);
        SetActIp(JORA(objw)->sfx_jora, 1);
        objw->stat0 = 7;
        objw->stat1 = 39;
        objw->bun0 = 6;
        SetRouteNo(&objw->rtw, 2);
        JORA(objw)->rt_max = GetRouteLength(objw->rtw.rtp) << 12;
        JORA(objw)->fall_g = 0.2f;
    }
}

static void htDrawEvJora2(OBJWORK *objw) {
    htDrawModel2(objw, JORA(objw)->sfx_jora, objw->posi, objw->rot, 1.0f, 2);
}

static void htHitCheckJora(OBJWORK *objw) {
    sceVu0FVECTOR vec;
    s32 ball = JORA(objw)->now_ball;
    OBJWORK *hit;

    vec[0] = 0.0f;
    vec[1] = -1.0f;
    vec[2] = 0.0f;
    hit = htHitCheckBalloonCmn6(JORA(objw)->jb[ball].pos, vec, 80.0f, 50.0f);
    if (hit != NULL) {
        htSoundSEKeyOn(0xC80C804A09A02L, objw->posi, 0, NULL);
        OkInitBalloonHitDead(hit, hit->work);
        objw->bun0 = 4;
    }
}

static void htEvJoraBallMoveSet(OBJWORK *objw, s32 opt) {
    s32 ball = JORA(objw)->now_ball;

    JORA(objw)->jb[ball].rot[1] = htRotateRot(objw->rot[1], M_PI_2f);
    SetActSpeed(JORA(objw)->jb[ball].sfx, 1.0f);
}

static void htEvJoraInit(OBJWORK *objw) {
    objw->draw = htDrawEvJora;
    objw->bun0++;
}

static void htEvJoraMainInit(OBJWORK *objw) {
    s32 dir = (htGetRand() & 1) ? 1 : -1;

    JORA(objw)->rt_spd = dir * 2048;
    if (dir < 0) {
        JORA(objw)->tary = 0.0f;
    } else {
        JORA(objw)->tary = M_PIf;
    }
    JORA(objw)->n_mot_jora = 9;
    SetActIp(JORA(objw)->sfx_jora, JORA(objw)->n_mot_jora);
    objw->bun1 = 1;
    objw->bun0++;
}

static void htEvJoraMain(OBJWORK *objw) {
    htEvJoraSub(objw);
    htEvJoraBallMoveSet(objw, 0);
    htHitCheckJora(objw);
}

static void htEvJoraJumpInit(OBJWORK *objw) {
    objw->bun1 = 6;
    objw->bun0++;
}

static void htEvJoraJump(OBJWORK *objw) {
    htEvJoraSub(objw);
}

static void htEvJora2Init(OBJWORK *objw) {
    objw->draw = htDrawEvJora;
    objw->bun0++;
}

static void htEvJora2MainInit(OBJWORK *objw) {
    JORA(objw)->n_mot_jora = 9;
    SetActIp(JORA(objw)->sfx_jora, JORA(objw)->n_mot_jora);
    // Both branches reset bun1 in the port. Retail still loads ht_g_boss.
    if (ht_g_boss->f_jora == 0) {
        objw->bun1 = 0;
    } else {
        objw->bun1 = 0;
    }
    objw->bun0++;
}

static void htEvJora2Main(OBJWORK *objw) {
    htEvJoraSub(objw);
}

static void htEvJoraNull(OBJWORK *objw) {
}

void (*ObjEvJoraTbl[])(OBJWORK *) = {
    htEvJoraNull,
    htEvJoraInit,
    htEvJoraMainInit,
    htEvJoraMain,
    htEvJoraJumpInit,
    htEvJoraJump,
    htEvJora2Init,
    htEvJora2MainInit,
    htEvJora2Main,
};

void htEvJora(OBJWORK *objw) {
    ObjEvJoraTbl[objw->bun0](objw);
}

static void htEvJoraSubWalk00(OBJWORK *objw) {
    htEvJoraBallMoveSet(objw, 1);
    objw->reg0 = 64;
    objw->bun1++;
}

static void htEvJoraSubWalk01(OBJWORK *objw) {
    s32 ball = JORA(objw)->now_ball;

    objw->rot[1] = htReviseRotRev(objw->rot[1], JORA(objw)->tary, M_PIf / 64.0f);
    JORA(objw)->jb[ball].rot[1] = objw->rot[1];
    if (objw->reg0-- == 0) {
        objw->rot[1] = JORA(objw)->tary;
        objw->bun1++;
    }
}

static void htEvJoraSubWalk02(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 mcn;
    s32 ball;

    MichiMove(&objw->rtw, JORA(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    mcn = GetMichinori(&objw->rtw);
    ball = JORA(objw)->now_ball;
    objw->posi[0] = pos[0];
    objw->posi[1] = JORA(objw)->jora_off_y;
    objw->posi[2] = pos[2];
    JORA(objw)->jb[ball].pos[0] = pos[0];
    JORA(objw)->jb[ball].pos[2] = pos[2];
    JORA(objw)->jb[ball].rt_now = mcn;
    if (JORA(objw)->rt_spd < 0) {
        if (mcn < JORA(objw)->jb[ball].rt_st) {
            JORA(objw)->rt_spd = -JORA(objw)->rt_spd;
            objw->bun1++;
        }
    } else {
        if (mcn > JORA(objw)->jb[ball].rt_ed) {
            JORA(objw)->rt_spd = -JORA(objw)->rt_spd;
            objw->bun1++;
        }
    }
}

static void htEvJoraSubWalk03(OBJWORK *objw) {
    JORA(objw)->tary = htRotateRot(objw->rot[1], M_PIf);
    objw->bun1 = 1;
}

static void htEvJoraSubWalk04(OBJWORK *objw) {
}

static void htEvJoraSubJump00(OBJWORK *objw) {
    s32 ball = JORA(objw)->now_ball;
    s32 next = ball == 0 ? 1 : 0;
    s32 start;
    s32 dist;
    s32 frames;

    JORA(objw)->now_ball = next;
    SetActSpeed(JORA(objw)->jb[ball].sfx, 0.0f);
    sceVu0CopyVector(JORA(objw)->tpos, JORA(objw)->jb[next].pos);
    JORA(objw)->tpos[1] = objw->posi[1];
    start = JORA(objw)->jb[ball].rt_now;
    dist = JORA(objw)->jb[next].rt_now - start;
    frames = 70;
    objw->spd[1] = htCalcHeightInter2SpdY(objw->posi[1], JORA(objw)->tpos[1], JORA(objw)->fall_g, frames);
    JORA(objw)->rt_spd = dist / frames;
    JORA(objw)->n_mot_jora = 10;
    SetActIp(JORA(objw)->sfx_jora, JORA(objw)->n_mot_jora);
    objw->bun1++;
}

static void htEvJoraSubJump01(OBJWORK *objw) {
    sceVu0FVECTOR pos;

    MichiMove(&objw->rtw, JORA(objw)->rt_spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[2] = pos[2];
    objw->posi[1] += objw->spd[1];
    objw->spd[1] += JORA(objw)->fall_g;
    if (objw->spd[1] > 0.0f && objw->posi[1] > JORA(objw)->jora_off_y) {
        JORA(objw)->n_mot_jora = 11;
        SetActIp(JORA(objw)->sfx_jora, JORA(objw)->n_mot_jora);
        sceVu0CopyVector(objw->posi, JORA(objw)->tpos);
        objw->bun1++;
    }
}

static void htEvJoraSubJump02(OBJWORK *objw) {
    if (GetActCnt(JORA(objw)->sfx_jora) == 180.0f) {
        htSoundSEKeyOn(0xC80C804A09A01L, objw->posi, 0, NULL);
    }
    objw->rot[1] = htReviseRotRev(objw->rot[1], -M_PI_2f, M_PIf / 64.0f);
    if (htCheckActEnd(JORA(objw)->sfx_jora)) {
        JORA(objw)->n_mot_jora = 9;
        SetActIp(JORA(objw)->sfx_jora, JORA(objw)->n_mot_jora);
        objw->bun1++;
    }
    htHitCheckJora(objw);
}

static void htEvJoraSubJump03(OBJWORK *objw) {
    objw->bun0 = 2;
}

static void htEvJoraSubJump04(OBJWORK *objw) {
}

static void htEvJoraSubReady00(OBJWORK *objw) {
}

static void htEvJoraSubReady01(OBJWORK *objw) {
}

static void htEvJoraSubReady02(OBJWORK *objw) {
}

static void htEvJoraSubWakuWaku00(OBJWORK *objw) {
}

static void htEvJoraSubWakuWaku01(OBJWORK *objw) {
}

static void htEvJoraSubWakuWaku02(OBJWORK *objw) {
}

static void htEvJoraSubNull(OBJWORK *objw) {
}

void (*ObjEvJoraSubTbl[])(OBJWORK *) = {
    htEvJoraSubNull,
    htEvJoraSubWalk00,
    htEvJoraSubWalk01,
    htEvJoraSubWalk02,
    htEvJoraSubWalk03,
    htEvJoraSubWalk04,
    htEvJoraSubJump00,
    htEvJoraSubJump01,
    htEvJoraSubJump02,
    htEvJoraSubJump03,
    htEvJoraSubJump04,
    htEvJoraSubReady00,
    htEvJoraSubReady01,
    htEvJoraSubReady02,
    htEvJoraSubWakuWaku00,
    htEvJoraSubWakuWaku01,
    htEvJoraSubWakuWaku02,
};

static void htEvJoraSub(OBJWORK *objw) {
    ObjEvJoraSubTbl[objw->bun1](objw);
}
