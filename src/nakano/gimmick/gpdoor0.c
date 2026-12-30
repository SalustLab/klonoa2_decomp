#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"

// Retail still supplies the table at 0x003BC3E0 (ObjInit, ObjMain).
extern void (*D_3BC3E0[])(OBJWORK *);

static void ObjMain(OBJWORK *objw) {
    OBJWORK *klobj = GameGbl.klonoa;

    if (!objw->reg0 && GetMichiNo(klobj->rtw.rtp) == 4 && klobj->rtw.mcn > 0x78E000) {
        objw->reg0 = 1;
        hSeKeyOn((s32)0x84A09600, objw->posi, 0);
    }
}

void ObjGimGpDoor0(OBJWORK *objw) {
    D_3BC3E0[objw->bun0](objw);
}

void SetGimGpDoor0(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 9;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
}
