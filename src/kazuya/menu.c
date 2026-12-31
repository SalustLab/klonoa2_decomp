#include "nakano/game.h"
#include "nakano/main.h"
#include "nakano/nkpad.h"
#include "okanoyo/okprint.h"

static s32 kzMenuInit();
static s32 kzMenuMain();

s32 (*kzMenuFuncTbl[])() = {
    kzMenuInit,
    kzMenuMain
};

extern s32 D_518130[4];

static s32 kzMenuInit() {
    SysGbl.smode++;
    D_518130[0] = 0;
    D_518130[1] = 0;
    D_518130[2] = 0;
    D_518130[3] = 0;
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    sceGsSetDefDBuffDc(&GameGbl.db, SCE_GS_PSMCT32, SCR_WIDTH, SCR_HEIGHT, SCE_GS_ZGREATER, SCE_GS_PSMZ24, SCE_GS_CLEAR);
    FlushCache(0);
    OkDefaultSysInit(SCR_WIDTH, SCR_HEIGHT, 12, 6);
    OkPrintSysInit(8, SCR_WIDTH, SCR_HEIGHT, 12, 6);
    return 0;
}

static s32 kzMenuMain() {
    s32 lp1;
    kPadDATA *kpd;
    s32 inter;

    sceGsSwapDBuffDc(&GameGbl.db, GameGbl.fr);
    GameGbl.fr++;
    sceGsSyncPath(0, 0);
    kpd = &GameGbl.kpd[0];
    nkGetPad();
    kpd->lvl = nkGetPlvl(0);
    kpd->trg = nkGetPtrg(0);
    kpd->rep = nkGetPrep(0);
    FlushCache(0);
    for (lp1 = 0; lp1 < 4; lp1++) {
    }
    if (D_518130[0] > 0 && pPAD_TRG_UP(kpd)) {
        D_518130[0]--;
    } else if (D_518130[0] < 3 && pPAD_TRG_DOWN(kpd)) {
        D_518130[0]++;
    }
    if (pPAD_TRG_START(kpd) && D_518130[0] < 4) {
        SysGbl.fmode = D_518130[0] + 1;
        SysGbl.smode = 0;
    }
    if (pPAD_TRG_R2(kpd)) {
        SysGbl.nmode = 0;
        SysGbl.nsmode = 0;
    }
    if (pPAD_TRG_L2(kpd)) {
        SysGbl.nmode = 6;
        SysGbl.nsmode = 0;
    }
    sceGsSyncPath(0, 0);
    OkPFontFlush(PAD_TRG_SQUARE(GameGbl.kpd[0]) && PAD_LVL_CIRCLE(GameGbl.kpd[0]));
    inter = sceGsSyncV(0) ^ 1;
    if (GameGbl.fr & 1) {
        sceGsSetHalfOffset(&GameGbl.db.draw11, 0x800, 0x800, inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw12, 0x800, 0x800, inter);
    } else {
        sceGsSetHalfOffset(&GameGbl.db.draw01, 0x800, 0x800, inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw02, 0x800, 0x800, inter);
    }
    FlushCache(0);
    sceGsSyncPath(0, 0);
    return 0;
}
