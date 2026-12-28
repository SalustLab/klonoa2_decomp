#include "nakano/main.h"
#include "nakano/nkgf.h"
#include "nakano/objfunc.h"
#include "nakano/vu0mac.h"
#include "harada/hr_pall.h"
#include "hoshino/h_gamesnd.h"
#include "taka/tk_effect.h"
#include <stdlib.h>

extern s32 OkGetSwitchFlag2(s32 type, s32 id);
extern void func_00265368(void);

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

static void func_0021FFD8(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 i;

    if (hr_pt_check() == 1) {
        return;
    }
    if (GameGbl.kloLife[0] <= 0) {
        InitObjWork(objw);
        return;
    }
    if (D_003FBDF8) {
        GameGbl.gus_cnt += 0.052359868f;
        GameGbl.gus_cnt = nkRadMask(GameGbl.gus_cnt);
        if (GameGbl.wipe.intime <= 0 && GameGbl.wipe.outtime <= 0 && GameGbl.gus_timer > 0.0f) {
            if (SysGbl.irqc % 36 == 0) {
                hSeKeyOn(0xC80C80CA0CE00L, NULL, 0);
            }
            GameGbl.gus_timer -= 1.0f / 3600.0f;
        }
    }
    for (i = 0; i < 3; i++) {
        if (nkGfGet(i * 2 + 1) && !nkGfGet(i * 2 + 2) && GameGbl.gus_timer <= 0.0f && objw->reg2 == 0) {
            // The port also advances the RNG with identical hit flags in both arms.
            if (rand() & 1) {
                klo->hitram |= 0x100;
            } else {
                klo->hitram |= 0x100;
            }
            func_00265368();
            hSeKeyOn(0xC80C80CA0CE04L, NULL, 0);
            objw->reg2 = 1;
        }
        if (OkGetSwitchFlag2(1, i + 1) && !nkGfGet(i * 2 + 2)) {
            if (!nkGfGet(i * 2 + 1)) {
                nkGfSetON(i * 2 + 1);
                GameGbl.gus_timer = 1.0f;
            }
            D_003FBDF8 = 1;
        }
    }
    if (D_003FBDF8 == 1 && objw->reg1 == -1) {
        objw->reg1 = hSeKeyOn(0xC80C80DA0CE03L, NULL, 0);
        TkAddEffect(6);
    }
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
