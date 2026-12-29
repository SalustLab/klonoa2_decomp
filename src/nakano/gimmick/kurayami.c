#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "harada/hr_anmdt.h"
#include "harada/hr_anmvp.h"

extern s32 OkFurorCnt(void);
extern OBJWORK *kuraobj;

static void KuLightInit(OBJWORK *objw) {
    SETVEC(objw->rot, 0.5f, 0.5f, 0.5f, 0.0f);
    objw->freg0 = 64.0f;
    objw->freg1 = 96.0f;
    objw->freg2 = 0.0f;
    objw->bun0++;
}

static void KuLightMain(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;

    hr_set_vlight(hrvlight, klo->posi[0], klo->posi[1], klo->posi[2],
                  objw->rot[0], objw->rot[1], objw->rot[2], objw->freg0, objw->freg1);
    if (OkFurorCnt() > 0) {
        if (objw->freg2 < 1.0f)
            objw->freg2 += 1.0f / 30.0f;
        else
            objw->freg2 = 1.0f;
    } else {
        if (objw->freg2 > 0.0f)
            objw->freg2 -= 1.0f / 60.0f;
        else
            objw->freg2 = 0.0f;
    }
    objw->freg0 = objw->freg2 * 0.0f + 64.0f;
    objw->freg1 = objw->freg2 * 304.0f + 96.0f;
    objw->rot[0] = objw->rot[1] = objw->rot[2] = objw->freg2 * 0.5f + 0.5f;
    hr_change_anmVPM(1);
    hr_set_vlightMini(hrvlight, 0.0f, 0.0f, 0.0f);
}

static void (*D_3BC4B8[])(OBJWORK *) = { KuLightInit, KuLightMain };

void ObjKuLight(OBJWORK *objw) {
    D_3BC4B8[objw->bun0](objw);
}

void SetKuLight(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x14;
    kuraobj = objw;
}
