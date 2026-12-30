#include "nakano/main.h"
#include "nakano/objfunc.h"
#include <string.h>

extern void abDrawFlaer(sceVu0FVECTOR pos, f32 scale, sceVu0IVECTOR c0, sceVu0IVECTOR c1, f32 priority);

static sceVu0FMATRIX bGbl_wsm;

static void nkYume150MatrixXY(f32 x, f32 y) {
    sceVu0FVECTOR vec;
    sceVu0FMATRIX mat;
    sceVu0FMATRIX vsm;
    sceVu0FMATRIX wvm;
    sceVu0FMATRIX wsm;
    // Inferred from the 0x40 bytes after wsm. DrawObjEff uses bGbl_wsm for the backup.
    sceVu0FMATRIX saved_wsm;

    sceVu0UnitMatrix(mat);
    vec[0] = 0.0f;
    vec[1] = 0.0f;
    vec[2] = 500.0f;
    vec[3] = 1.0f;
    sceVu0TransMatrix(wvm, mat, vec);
    sceVu0ViewScreenMatrix(vsm, 1000.0f, 1.0f, 0.47f, x + 2048.0f, y + 2048.0f, 1.0f, 16777215.0f, 0.1f, 65535.0f);
    sceVu0MulMatrix(wsm, vsm, wvm);
    sceVu0CopyMatrix(GameGbl.wsm, wsm);
}

static void DrawObjEff(OBJWORK *objw) {
    sceVu0IVECTOR c0 = { 129, 129, 129, 207 };
    sceVu0IVECTOR c1;
    sceVu0FVECTOR pos;

    memset(c1, 0, sizeof(c1));
    c1[2] = 128;
    sceVu0CopyMatrix(bGbl_wsm, GameGbl.wsm);
    nkYume150MatrixXY(218.0f, -48.0f);
    SETVEC(pos, 0.0f, 0.0f, 0.0f, 1.0f);
    abDrawFlaer(pos, 10.0f, c0, c1, -30.0f);
    sceVu0CopyMatrix(GameGbl.wsm, bGbl_wsm);
}

static void ObjInit(OBJWORK *objw) {
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->drmiref = NULL;
    objw->dreff = NULL;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
}

static void (*__nkYume150FlearTbl[])(OBJWORK *) = { ObjInit, ObjMain };

void nkYume150Flear(OBJWORK *objw) {
    __nkYume150FlearTbl[objw->bun0](objw);
}

void nkSetYume150Flear(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    if (objw != NULL) {
        InitObjWork(objw);
        objw->stat0 = 1;
        objw->stat1 = 26;
    }
}
