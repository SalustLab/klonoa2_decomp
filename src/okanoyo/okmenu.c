#include "okanoyo/okprint.h"
#include "nakano/nkpad.h"
#include "kazuya/td_job.h"

typedef struct {
    s32 mode;
    s32 vision;
    s32 flag;
    s32 vscnt;
} MENU_WORK;

static MENU_WORK MenuGbl;
static s32 OkMenuInit();
static s32 OkMenuMain();

s32 (*OkMenuFuncTbl[])() = {
    OkMenuInit,
    OkMenuMain
};

static s32 OkMenuInit() {
    SysGbl.smode++;
    MenuGbl.mode = 0;
    MenuGbl.vision = 0;
    MenuGbl.flag = 0;
    MenuGbl.vscnt = 0;
    sceGsResetGraph(0, SCE_GS_INTERLACE, SCE_GS_NTSC, SCE_GS_FRAME);
    sceGsSetDefDBuffDc(&GameGbl.db, SCE_GS_PSMCT32, SCR_WIDTH, SCR_HEIGHT, SCE_GS_ZGREATER, SCE_GS_PSMZ24, SCE_GS_CLEAR);
    FlushCache(WRITEBACK_DCACHE);
    OkDefaultSysInit(SCR_WIDTH, SCR_HEIGHT, 12, 6);
    OkPrintSysInit(2, SCR_WIDTH, SCR_HEIGHT, 32, 12);
}

static s32 OkMenuMain() {
    s32 lp1;
    kPadDATA *kpd;

    sceGsSwapDBuffDc(&GameGbl.db, GameGbl.fr);
    GameGbl.fr++;
    sceGsSyncPath(0, 0);
    nkGetPad();
    kpd = &GameGbl.kpd[0];
    kpd->lvl = nkGetPlvl(0);
    kpd->trg = nkGetPtrg(0);
    kpd->rep = nkGetPrep(0);
    FlushCache(WRITEBACK_DCACHE);

    for (lp1 = 0; lp1 < 4; lp1++) {
        // Menu printing is absent in retail.
    }

    if (MenuGbl.mode > 0 && pPAD_TRG_UP(kpd)) {
        MenuGbl.mode--;
    } else if (MenuGbl.mode < 3 && pPAD_TRG_DOWN(kpd)) {
        MenuGbl.mode++;
    }
    if (pPAD_TRG_START(kpd) && MenuGbl.mode < 4) {
        SysGbl.fmode = MenuGbl.mode + 1;
        SysGbl.smode = 0;
        printf("smode %x\n", SysGbl.fmode);
    }
    if (pPAD_TRG_R2(kpd)) {
        SysGbl.nmode = 2;
        SysGbl.nsmode = 0;
    }
    if (pPAD_TRG_L2(kpd)) {
        SysGbl.nmode = 0;
        SysGbl.nsmode = 0;
    }

    sceGsSyncPath(0, 0);
    OkPFontFlush((GameGbl.kpd[0].trg & 0x80) && (GameGbl.kpd[0].lvl & 0x20));
    sceGsSyncV(0);
    if (GameGbl.fr & 1) {
        sceGsSetHalfOffset(&GameGbl.db.draw11, offset_X, offset_Y, GameGbl.inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw12, offset_X, offset_Y, GameGbl.inter);
    } else {
        sceGsSetHalfOffset(&GameGbl.db.draw01, offset_X, offset_Y, GameGbl.inter);
        sceGsSetHalfOffset2(&GameGbl.db.draw02, offset_X, offset_Y, GameGbl.inter);
    }
    FlushCache(WRITEBACK_DCACHE);
    sceGsSyncPath(0, 0);
}
