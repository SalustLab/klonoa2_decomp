#include "nakano/main.h"
#include "nakano/nkgf.h"
#include "nakano/objfunc.h"

extern void func_0021FFD8(OBJWORK *objw);

static s32 D_003FBDF8 = 0;

void nkEngSysReStart(void) {
    s32 i;

    if (GameGbl.vision >> 8 == 15) {
        for (i = 0; i < 3; i++) {
            if (nkGfGet(i * 2 + 1) && !nkGfGet(i * 2 + 2)) {
                GameGbl.gus_timer = 1.0f;
            }
        }
    }
}

s32 nkGetEngSysMeterDisp(void) {
    return D_003FBDF8;
}

static void ObjInit(OBJWORK *objw) {
    s32 i;
    s32 area;

    objw->draw = NULL;
    D_003FBDF8 = 0;
    GameGbl.gus_cnt = 0.0f;
    area = GameGbl.vision & 0xFF;
    for (i = 0; i < 3; i++) {
        if (nkGfGet(i * 2 + 1) && !nkGfGet(i * 2 + 2) && area == 2) {
            nkGfSetON(i * 2 + 2);
        }
    }
    objw->reg1 = -1;
    objw->reg2 = 0;
    objw->bun0++;
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    func_0021FFD8
};

void ObjEngSystem(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void func_002202F0(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 22;
}
