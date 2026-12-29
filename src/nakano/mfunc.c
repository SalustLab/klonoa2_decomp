#include "mfunc.h"
#include "abe/ab_func.h"
#include "harada/hrfunc.h"
#include "hoshino/h_func.h"
#include "nkfunc.h"
#include "take/t_func.h"

extern s32 (*OkFuncTbl[])();
extern s32 ht_g_atk_table[64];
extern s32 (*kzFuncTbl[2])();

static FUNCTBL NameFuncTbl[8] = {
    {nkFuncTbl, -1},
    {OkFuncTbl, -1},
    {HFuncTbl, -1},
    {hrFuncTbl, -1},
    {abFuncTbl, -1},
    // Slot 5 points at attack data in retail, not a callable table.
    {(s32 (**)())ht_g_atk_table, -1},
    {tkFuncTbl, -1},
    {kzFuncTbl, -1}
};

s32 MainFunc() {
    s32 (**subfunctbl)();

    subfunctbl = NameFuncTbl[SysGbl.nmode].func;
    if (subfunctbl != NULL) {
        subfunctbl[SysGbl.nsmode]();
    } else {
        SysGbl.fmode = 0;
        SysGbl.smode = 0;
    }
    return 0;
}
