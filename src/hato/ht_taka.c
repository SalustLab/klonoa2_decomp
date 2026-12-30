#include "ht_bcommon.h"

extern void taka_EffInit(OBJWORK *objw);
extern void taka_EffDraw(s32 md);
extern void taka_EffMain(void);

OBJWORK *htSetTakaEffect(void) {
    OBJWORK *objw = htGetObjworkMem(0);

    if (!objw) {
        return NULL;
    }
    objw->stat0 = 7;
    objw->stat1 = 26;
    objw->bun0 = 1;
    taka_EffInit(objw);
    return objw;
}

static void htDraw_TakaDraw(OBJWORK *objw) {
}

static void htDraw_TakaDrawEff(OBJWORK *objw) {
    taka_EffDraw(0);
}

static void htTakaEffInit(OBJWORK *objw) {
    objw->draw = htDraw_TakaDraw;
    objw->dreff = htDraw_TakaDrawEff;
    objw->bun0++;
}

static void htTakaEffMain(OBJWORK *objw) {
    taka_EffMain();
}

static void htTakaEffNull(OBJWORK *objw) {
}

static void (*ObjTakaEffTbl[])(OBJWORK *) = {
    htTakaEffNull,
    htTakaEffInit,
    htTakaEffMain
};

void htTakaEffect(OBJWORK *objw) {
    ObjTakaEffTbl[objw->bun0](objw);
}
