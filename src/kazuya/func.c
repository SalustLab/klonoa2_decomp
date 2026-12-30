#include "kazuya.h"

extern s32 (*kzMenuFuncTbl[])();
extern s32 (*kzWorldMapFuncTbl[])();
extern s32 (*kzSampleFuncTbl[])();
s32 kzInit();
s32 kzMain();

static FUNCTBL MainFuncTbl[] = {
    {kzMenuFuncTbl, -1},
    {kzWorldMapFuncTbl, -1},
    {NULL, -1},
    {NULL, -1},
    {kzSampleFuncTbl, -1}
};

s32 (*kzFuncTbl[])() = {
    kzInit,
    kzMain
};

s32 kzInit(void) {
    SysGbl.nsmode++;
    return 0;
}

s32 kzMain() {
    s32 (**subfunctbl)() = MainFuncTbl[SysGbl.fmode].func;
    if (subfunctbl != NULL) {
        subfunctbl[SysGbl.smode]();
    } else {
        SysGbl.fmode = 0;
        SysGbl.smode = 0;
    }
    return 0;
}
