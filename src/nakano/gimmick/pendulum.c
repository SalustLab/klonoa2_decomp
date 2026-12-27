#include "nakano/gimmick/gimsys.h"
#include "nakano/light.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "harada/hr_mapdr.h"

extern void func_00223998(OBJWORK *objw);
extern void SetGimBigRock(OBJWORK *objw, s32 no);

static void PendulumDraw(OBJWORK *objw) {
    sceVu0FMATRIX mat, nl, lc;
    sceVu0FVECTOR pos;

    nkSetLightNo(nl, lc, 0, NULL);
    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, objw->ang[1]);
    sceVu0RotMatrixX(mat, mat, objw->ang[0]);
    sceVu0RotMatrixY(mat, mat, -objw->ang[1]);
    sceVu0MulMatrix(nl, nl, mat);
    sceVu0MulMatrix(lc, lc, mat);
    sceVu0TransMatrix(mat, mat, objw->posi);
    SETVEC(pos, 0.0f, 416.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(objw->rot, mat, pos);
    SETVEC(pos, 0.0f, 480.0f, 0.0f, 1.0f);
    sceVu0ApplyMatrix(objw->muki, mat, pos);
    hrDrawVpoLt(nl, lc);
    sceVu0MulMatrix(mat, GameGbl.wsm, mat);
    if (objw->reg1) {
        hrDrawVpoi(mat, (VPOINFO *)objw->reg1, 0);
    }
}

static void PendulumInit(OBJWORK *objw) {
    objw->draw = PendulumDraw;
    objw->reg1 = (s32)hrget_vpoinfo(0);
    SETVEC(objw->posi, 0.0f, -601.6f, 0.0f, 1.0f);
    objw->reg2 = 0;
    objw->reg3 = 0;
    objw->freg1 = 0.0f;
    objw->freg0 = 0.01f;
    objw->bun0++;
}

// The two dispatch slots at 0x003BC4C0 point to 0x00223798 and 0x00223998.
static void (*Obj[])(OBJWORK *) = { PendulumInit, func_00223998 };

void ObjGimPendulum(OBJWORK *objw) {
    Obj[objw->bun0](objw);
}

void SetGimPendulum(s32 vision) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x12;
    objw->reg4 = vision >> 8;
    switch (objw->reg4) {
        case 2:
            SetGimBigRock(objw, 0);
            SetGimBigRock(objw, 1);
            break;
        case 12:
            SetGimBigRock(objw, 2);
            break;
    }
}
