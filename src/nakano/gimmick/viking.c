#include "nakano/gimmick/gimsys.h"
#include "nakano/k_math.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"
#include "harada/hr_mapdr.h"

extern void nkObjPhInit(GIMWORK *gim);

// Retail supplies the dispatch table (VikingObjInit, ObjMain at 0x00228E00).
extern void (*D_3BC598[])(OBJWORK *);

static void VikingDrawObj(OBJWORK *objw) {
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0FMATRIX mat;

    sceVu0MulMatrix(mat, GameGbl.d_wsm, gim->hpo_mat);
    if (objw->reg1) {
        hrDrawVpoi(mat, (VPOINFO *)objw->reg1, 0);
    }
}

static void VikingObjInit(OBJWORK *objw) {
    GIMWORK *gim;

    objw->gimmick = (u32 *)GetGimWork();
    gim = (GIMWORK *)objw->gimmick;
    objw->draw = VikingDrawObj;
    objw->reg1 = (s32)hrget_vpoinfo(0);
    gim->hpo = (u8 *)nkGimPackAdr + nkGimPackAdr[1];
    MichiPosiXZ(&objw->rtw, objw->posi);
    GetMichiVec(&objw->rtw, objw->muki);
    objw->ang[1] = _atan2(objw->muki[0], objw->muki[2]) - M_PI_2f;
    objw->ang[1] = nkRadMask(objw->ang[1]);
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    objw->freg0 = M_PIf / 6.0f;
    objw->freg2 = M_PIf;
    objw->freg4 = M_PIf / 640.0f;
    objw->freg5 = 0.0f;
    objw->freg6 += M_PI_8f;
    objw->reg2 = 0;
    nkObjPhInit(gim);
    objw->bun0++;
}

void ObjGimViking(OBJWORK *objw) {
    D_3BC598[objw->bun0](objw);
}

void SetGimViking(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 6;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 1);
    SetMichinori(&objw->rtw, 0x24C000);
    objw->posi[1] = 240.0f;
}
