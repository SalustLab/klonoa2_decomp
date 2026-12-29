#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "harada/hr_anmdt.h"
#include "harada/hr_anmvp.h"
#include <ee_vu0.h>

extern s32 OkFurorCnt(void);
extern OBJWORK *kuraobj;

void nkKuLightObj(sceVu0FVECTOR light, sceVu0FVECTOR col, sceVu0FVECTOR posi, sceVu0FVECTOR amb) {
    OBJWORK *objw = kuraobj;
    sceVu0FVECTOR vf, vfw;
    OBJWORK *klo = GameGbl.klonoa;
    f32 dist;
    register f32 far __asm__("$f1"); // 0x00223384..90 keeps the far distance in f1.
    f32 power;

    vf[0] = posi[0] - klo->posi[0];
    vf[1] = posi[1] - (klo->posi[1] - 25.0f);
    vf[2] = posi[2] - klo->posi[2];
    ee_square(vfw, vf);
    dist = vfw[0] + vfw[1] + vfw[2];
    dist = ee_sqrt(dist);
    far = objw->freg1;
    power = (far - dist) / (far - objw->freg0);
    if (power > 1.0f) {
        power = 1.0f;
    }
    if (power < 0.0f) {
        power = 0.0f;
    }
    sceVu0Normalize(light, vf);
    col[0] = power * objw->rot[0] * 0.1f;
    col[1] = power * objw->rot[1] * 0.1f;
    col[2] = power * objw->rot[2] * 0.1f;
    col[3] = 0.0f;
    power = power * objw->rot[0] * 0.3f;
    if (power < 0.0f) {
        power = 0.0f;
    }
    amb[0] = amb[1] = amb[2] = power;
}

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
