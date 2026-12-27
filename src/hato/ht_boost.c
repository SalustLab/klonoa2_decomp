#include "ht_bcommon.h"
#include "nakano/route.h"
#include "okanoyo/okzbios.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

typedef struct {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    s32 rno;
    s32 mcn;
    s32 unk28;
    s32 start;
    s32 active;
    s32 used;
    s32 unk38;
    SFXOBJ *sfx;
} htBoostRing;

typedef struct {
    htBoostRing ring[4];
    f32 klo_km_time[4];
    f32 klo_kasoku[4];
} htBoostRingData;

#define BOOST(objw) ((htBoostRingData *)(objw)->work)
#define HERO(objw) ((HERO_WORK *)(objw)->work)

extern void abSetKiryuA(void);
extern void abDeleteKiryuA(void);
extern s32 htHitCheckKlonoaMe2(sceVu0FVECTOR pos, f32 range);

void htSetBoostRing1702(void) {
    // Retail requests 0x100 at 0x00133B3C but the initialiser also writes +0x100..0x11C.
    OBJWORK *objw = htGetObjworkMem(0x100);

    if (objw) {
        objw->stat0 = 7;
        objw->stat1 = 34;
        objw->bun0 = 1;
    }
}

void htBoostRing1702Draw(OBJWORK *objw) {
    htBoostRing *ring = BOOST(objw)->ring;
    s32 i;

    for (i = 0; i < 4; i++, ring++) {
        if (ring->active == 1 && ring->used == 0) {
            htDrawModel2(objw, ring->sfx, ring->pos, ring->rot, 7.0f, 1);
        }
    }
}

void htBoss1702KlonoaControlInit(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 n;

    HERO(klo)->kasokuLvL++;
    if (HERO(klo)->kasokuLvL > 3) {
        HERO(klo)->kasokuLvL = 3;
    }
    n = HERO(klo)->kasokuLvL;
    HERO(klo)->kasokuMTime = BOOST(objw)->klo_km_time[n];
    if (HERO(klo)->kasokuLvL >= 2) {
        abSetKiryuA();
    }
}

void htBoss1702KlonoaControlMain(sceVu0FVECTOR kspd) {
    s32 next = 0;
    OBJWORK *objw = OkGetOBJWORKD(7, 34, next, &next);
    OBJWORK *klo;
    HERO_WORK *hero;
    s32 n;

    if (!objw) {
        return;
    }
    klo = GameGbl.klonoa;
    if (HERO(klo)->kasokuMTime > 0.0f) {
        n = HERO(klo)->kasokuLvL;
        if (n) {
            kspd[2] += BOOST(objw)->klo_kasoku[n];
        }
        hero = HERO(klo);
        hero->kasokuMTime--;
    } else if (HERO(klo)->kasokuLvL > 0) {
        HERO(klo)->kasokuLvL--;
        abDeleteKiryuA();
        hero = HERO(klo);
        n = hero->kasokuLvL;
        if (n == 0) {
            return;
        }
        hero->kasokuMTime = 30.0f;
    }
}

void htBoostRing1702Init(OBJWORK *objw) {
    BOOST(objw)->klo_km_time[0] = 0.0f;
    BOOST(objw)->klo_km_time[1] = 700.0f;
    BOOST(objw)->klo_km_time[2] = 160.0f;
    BOOST(objw)->klo_km_time[3] = 300.0f;
    BOOST(objw)->klo_kasoku[0] = 0.3f;
    BOOST(objw)->klo_kasoku[1] = 1.0f;
    BOOST(objw)->klo_kasoku[2] = 0.6f;
    BOOST(objw)->klo_kasoku[3] = 1.0f;
    BOOST(objw)->ring[0].active = 0;
    BOOST(objw)->ring[0].used = 0;
    BOOST(objw)->ring[0].unk28 = 0;
    BOOST(objw)->ring[0].start = 0x9000000;
    BOOST(objw)->ring[0].rno = 0;
    BOOST(objw)->ring[0].mcn = 0xA800000;
    BOOST(objw)->ring[1].used = 1;
    BOOST(objw)->ring[2].used = 1;
    BOOST(objw)->ring[3].used = 1;
    objw->freg6 = 300.0f;
    objw->draw = htBoostRing1702Draw;
    objw->bun0++;
}

void htBoostRing1702Main(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 rno = GetMichiNo(klo->rtw.rtp);
    s32 mcn = GetMichinori(&klo->rtw);
    htBoostRing *ring = BOOST(objw)->ring;
    s32 i;

    for (i = 0; i < 4; i++, ring++) {
        if (ring->active == 1 && ring->used == 0) {
            if (htHitCheckKlonoaMe2(ring->pos, objw->freg6)) {
                htBoss1702KlonoaControlInit(objw);
                EraseSfxObject(ring->sfx);
                ring->used = 1;
            }
        } else if (!ring->active && klo->rtw.rtn == ring->rno && mcn > ring->start) {
            SetRouteNo(&objw->rtw, klo->rtw.rtn);
            SetMichinori(&objw->rtw, ring->mcn);
            MichiPosi(&objw->rtw, ring->pos);
            ring->pos[1] += 100.0f;
            ring->sfx = GetSfxObjectData(0x397);
            SetActIp(ring->sfx, 2);
            ring->active = 1;
        }
    }
    ring = BOOST(objw)->ring;
    objw->reg0 = ring->active;
    objw->reg1 = ring->used;
}

void htBoostRing1702End(OBJWORK *objw) {
    htDeleteObjwork(objw);
}

void htBoostRing1702Null(OBJWORK *objw) {
}

void htBoostRing1702(OBJWORK *objw) {
    static void (*sub[])(OBJWORK *) = {
        htBoostRing1702Null, htBoostRing1702Init, htBoostRing1702Main, htBoostRing1702End
    };

    sub[objw->bun0](objw);
}
