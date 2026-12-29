#include "nkfunc.h"
#include "menu.h"
#include "game.h"

static FUNCTBL nkFuncs[5] = {
    {MenuFuncTbl, -1},
    {GameFuncTbl, -1},
    {NULL, -1},
    {NULL, -1},
    {NULL, -1}
};

s32 (*nkFuncTbl[])() = {
    nkInit,
    nkMain
};

s32 nkInit() {
    SysGbl.nsmode++;
    return 0;
}

s32 nkMain() {
    s32 (**subfunctbl)() = nkFuncs[SysGbl.fmode].func;
    if (subfunctbl != NULL) {
        subfunctbl[SysGbl.smode]();
    } else {
        SysGbl.fmode = 0;
        SysGbl.smode = 0;
    }
    return 0;
}
