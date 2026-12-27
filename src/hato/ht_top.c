#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    SFXOBJ *sfx;
    u8 unk04[0xC];
    htSndData snd[2];
} htAttackTopData;

#define TOP(objw) ((htAttackTopData *)(objw)->work)

extern void htDrawModelRtLt(OBJWORK *objw, SFXOBJ *obj, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 ss, s32 cnd);
extern void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *sfx);
extern void abSetEnemyBreak(OBJWORK *objw);
extern s32 htSoundSEKeyOn(s64 sound, sceVu0FVECTOR pos, s32 reserve, htSndData *data);
extern void htSoundSEKeyOFF(htSndData *data);
extern s32 htHitCheckKlonoaMe(sceVu0FVECTOR pos, f32 range);
extern void htCheckNearMyu(OBJWORK *objw, f32 range);
extern s32 htHitCheckBalloonCmn2(sceVu0FVECTOR pos, f32 range);
extern s32 htSearchKlonoa(OBJWORK *objw, s32 spd, s32 rt_max);

void htAttackTopDestroySet(OBJWORK *objw) {
    if (objw->bun0 < 5) {
        objw->bun0 = 5;
    }
}

void htDeleteTopALL(void) {
    OBJWORK *objw;
    s32 next = 0;

    while ((objw = OkGetOBJWORKD(7, 9, next, &next)) != NULL) {
        htAttackTopDestroySet(objw);
    }
}

OBJWORK *htHitCheckTop2Top(OBJWORK *objw, sceVu0FVECTOR pos, f32 range) {
    OBJWORK *top;
    s32 next = 0;
    f32 x, y, z;

    while ((top = OkGetOBJWORKD(7, 9, next, &next)) != NULL) {
        if (top == objw) {
            continue;
        }
        x = top->posi[0] - pos[0];
        y = top->posi[1] - pos[1];
        z = top->posi[2] - pos[2];
        if (sqrtf(x * x + y * y + z * z) < range) {
            return top;
        }
    }
    return NULL;
}

s32 htCheckTopExist(void) {
    s32 count = 0;
    s32 next = 0;

    while (OkGetOBJWORKD(7, 9, next, &next) != NULL) {
        count++;
    }
    return count;
}

void htAttackTopSet(sceVu0FVECTOR pos, s32 dir, s32 opt) {
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw != NULL) {
        TOP(objw)->sfx = GetSfxObjectData(0x38F);
        SetObjClipFlag(TOP(objw)->sfx, 0);
        SetActIp(TOP(objw)->sfx, 1);
        objw->stat0 = 7;
        objw->stat1 = 9;
        objw->bun0 = 1;
        SetRouteNo(&objw->rtw, 0);
        objw->reg5 = GetRouteLength(objw->rtw.rtp) << 12;
        SetMichinori(&objw->rtw, 0);
        objw->reg2 = dir;
        objw->reg3 = 0;
        objw->reg4 = 0x3000;
        objw->freg7 = 0.4f;
        sceVu0CopyVector(objw->posi, pos);
    }
}

s32 htGetKlonoaReversePoint(OBJWORK *objw, sceVu0FVECTOR pos, s32 len) {
    s32 mcn = GetMichinori(&GameGbl.klonoa->rtw) + len / 2;

    if (mcn > len) {
        mcn -= len;
    }
    SetMichinori(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, pos);
    return 1;
}

static void htDrawAttackTop(OBJWORK *objw) {
    htDrawModelRtLt(objw, TOP(objw)->sfx, objw->posi, objw->rot, 1.5f, 1);
}

static void htDrawEffAttackTop(OBJWORK *objw) {
    abSetShadow(objw->posi, TOP(objw)->sfx);
}

static void htAttackTopNull(OBJWORK *objw) {
}

static void htAttackTopInit(OBJWORK *objw) {
    sceVu0FVECTOR pos;
    s32 frames;

    objw->draw = htDrawAttackTop;
    objw->dreff = htDrawEffAttackTop;
    htGetKlonoaReversePoint(objw, pos, objw->reg5);
    frames = objw->reg0 = 90;
    pos[1] -= 40.0f;
    objw->spd[0] = (pos[0] - objw->posi[0]) / frames;
    objw->spd[2] = (pos[2] - objw->posi[2]) / frames;
    objw->spd[1] = (pos[1] - objw->posi[1]) / frames - objw->freg7 * 0.5f * frames;
    objw->bun0++;
}

static void htAttackTopJump(OBJWORK *objw) {
    if (objw->reg0--) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += objw->freg7;
        objw->posi[0] += objw->spd[0];
        objw->posi[2] += objw->spd[2];
    } else {
        MichiPosi(&objw->rtw, objw->posi);
        objw->posi[1] -= 40.0f;
        objw->reg0 = 10;
        objw->bun0++;
        SetActIp(TOP(objw)->sfx, 2);
    }
}

static void htAttackTopStop(OBJWORK *objw) {
    if (!objw->reg0--) {
        objw->reg4 = htSearchKlonoa(objw, objw->reg4, objw->reg5) * objw->reg2;
        objw->bun0++;
        SetActIp(TOP(objw)->sfx, 3);
        htSoundSEKeyOn(0xC80C803A0D708, objw->posi, 0, &TOP(objw)->snd[0]);
        htSoundSEKeyOn(0xC80C801A0D70A, objw->posi, 0, &TOP(objw)->snd[1]);
    }
}

static void htAttackTopRtMove(OBJWORK *objw) {
    s32 spd = objw->reg4;
    sceVu0FVECTOR pos;
    OBJWORK *other;

    MichiMove(&objw->rtw, spd);
    MichiPosi(&objw->rtw, pos);
    objw->posi[0] = pos[0];
    objw->posi[1] = pos[1] - 40.0f;
    objw->posi[2] = pos[2];
    objw->reg3 += abs(spd);
    if (objw->reg3 > objw->reg5 / 4) {
        other = htHitCheckTop2Top(objw, objw->posi, 30.0f);
        if (other) {
            objw->bun0 = 5;
            htAttackTopDestroySet(other);
        }
    }
    if (objw->reg3 > objw->reg5) {
        objw->bun0 = 5;
    }
    htHitCheckKlonoaMe(objw->posi, 30.0f);
    htCheckNearMyu(objw, 50.0f);
    if (htHitCheckBalloonCmn2(objw->posi, 50.0f)) {
        objw->bun0 = 5;
    }
}

static void htAttackTopDestroy(OBJWORK *objw) {
    objw->bun0++;
}

static void htAttackTopEnd(OBJWORK *objw) {
    htSoundSEKeyOn(0xC80C800A0D701, objw->posi, 0, NULL);
    htSoundSEKeyOFF(&TOP(objw)->snd[0]);
    htSoundSEKeyOFF(&TOP(objw)->snd[1]);
    abSetEnemyBreak(objw);
    EraseSfxObject(TOP(objw)->sfx);
    htDeleteObjwork(objw);
}

void htAttackTop(OBJWORK *objw) {
    static void (*sub[])(OBJWORK *) = {
        htAttackTopNull, htAttackTopInit, htAttackTopJump, htAttackTopStop,
        htAttackTopRtMove, htAttackTopDestroy, htAttackTopEnd
    };

    sub[objw->bun0](objw);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
}
