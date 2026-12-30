#include "ht_bcommon.h"
#include "harada/hr_pall.h"

typedef struct {
    u8 pad00[0x38];
    s32 f_meter;
} HT_GBL_BOSS;

extern HT_GBL_BOSS *ht_g_boss;
extern void htBG27ObjBGStartSet2();
extern void hrRestartBossSave(OBJWORK *objw, s32 damage);
extern void htSetItemCoinRoute24(f32 dz1, f32 dz2);
extern void nkSetFilterObj(s32 type, s32 frames, s32 prty);

void htSetArea2702(void) {
    OBJWORK *objw;
    sceVu0FVECTOR pos; // Inferred from the 0x20 frame and htSetBoss07.

    objw = htGetObjworkMem(0x1000);
    if (objw == NULL) {
        return;
    }
    objw->stat0 = 7;
    objw->stat1 = 41;
    objw->bun0 = 1;
    ht_g_boss->f_meter = 0;
    // The caller passes a second option at 0x001203C8. The callee ignores it.
    htBG27ObjBGStartSet2(5, 0);
}

static void htArea2702Init(OBJWORK *objw) {
    objw->bun0++;
}

static void htArea2702PupWait(OBJWORK *objw) {
    if (hr_pt_check() == 0) {
        objw->bun0++;
    }
}

static void htArea2702Save(OBJWORK *objw) {
    hrRestartBossSave(objw, 0);
    objw->bun0++;
}

static void htArea2702Coin(OBJWORK *objw) {
    htSetItemCoinRoute24(1000.0f, 500.0f);
    objw->bun0++;
}

static void htArea2702Wait(OBJWORK *objw) {
    if (GameGbl.klonoa->posi[2] > 5000.0f) {
        objw->reg0 = 80;
        nkSetFilterObj(3, objw->reg0, 0);
        objw->bun0++;
    }
}

static void htArea2702Main(OBJWORK *objw) {
    objw->bun0++;
}

static void htArea2702End(OBJWORK *objw) {
}

static void htArea2702Null(OBJWORK *objw) {
}

static void (*ObjArea2702Tbl[])(OBJWORK *) = {
    htArea2702Null,
    htArea2702Init,
    htArea2702PupWait,
    htArea2702Save,
    htArea2702Coin,
    htArea2702Wait,
    htArea2702Main,
    htArea2702End
};

void htArea2702(OBJWORK *objw) {
    ObjArea2702Tbl[objw->bun0](objw);
}
