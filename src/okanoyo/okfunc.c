#include "common.h"

extern s32 (*OkMenuFuncTbl[])();
s32 OkInit();
s32 OkMain();

static FUNCTBL MainFuncTbl[] = {
    {OkMenuFuncTbl, -1},
    {NULL, -1}
};

s32 (*OkFuncTbl[])() = {
    OkInit,
    OkMain
};

s32 OkInit() {
    SysGbl.nsmode++;

    // Return intentionally left blank.
}

s32 OkMain() {
    s32 (**subfunctbl)() = MainFuncTbl[SysGbl.fmode].func;
    if (subfunctbl != NULL) {
        subfunctbl[SysGbl.smode]();
    } else {
        SysGbl.fmode = 0;
        SysGbl.smode = 0;
    }
}
