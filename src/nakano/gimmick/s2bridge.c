#include "nakano/gimmick/gimsys.h"
#include "nakano/objfunc.h"
#include "hoshino/h_gamesnd.h"

extern s32 OkGetSwitchFlag2(s32 type, s32 id);
extern void nkTattoMain(OBJWORK *objw);
// The bridge dispatch table contains ObjInit at 0x2248B8 and ObjMain at 0x224B08.
extern void (*D_3BC4D8[])(OBJWORK *);

static OBJWORK objTatto;

static void ObjMain(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;

    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->muki);
    if (!objw->reg0 && OkGetSwitchFlag2(1, 1)) {
        hSeKeyOn((s32)0x84A09300, objw->posi, 0);
        objw->reg0 = 1;
    }
    if (objw->reg0 && objw->reg1 < 140) {
        objw->muki[1] += 0.9142857f;
        objw->reg1++;
    }
    objTatto.reg0 = objw->reg0;
    nkTattoMain(&objTatto);
}

void ObjGimS2Bridge(OBJWORK *objw) {
    D_3BC4D8[objw->bun0](objw);
}

void SetGimS2Bridge(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 8;
}
