#include "nakano/objfunc.h"

static void func_00220328(OBJWORK *objw) {
    GameGbl.filter_type = objw->reg1;
    objw->freg0 = objw->freg1 = objw->reg0;
    GameGbl.filter_cnt = 0.99f;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    GameGbl.filter_cnt = objw->freg0 / objw->freg1;
    objw->freg0--;
    if (--objw->reg0 <= 0) {
        GameGbl.filter_type = 0;
        GameGbl.filter_cnt = 0.0f;
        InitObjWork(objw);
    }
}

static void (*ObjFuncTbl[])(OBJWORK *) = { func_00220328, ObjMain };

void nkFilterCtrlObj(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void nkSetFilterObj(s32 filter_type, s32 frame_cnt, s32 prty) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    InitObjWork(objw);
    objw->stat0 = 1;
    objw->stat1 = 16;
    GameGbl.filter_prty = prty;
    GameGbl.filter_cnt = 0.99f;
    objw->reg0 = frame_cnt;
    objw->reg1 = filter_type;
}
