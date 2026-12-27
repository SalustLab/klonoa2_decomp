#include "okanoyo/okio.h"
#include <ee_vu0.h>
#include <math.h>


void OkFreeOBJWORKMini(OBJWORK *objw) {
    freemem(objw->work);
    if (objw->prim != NULL) {
        freemem(objw->prim);
    }
    objw->stat0 = 0;
}

f32 getMoveTime(f32 v0, f32 y, f32 g) {
    f32 root = ee_sqrt_a2(v0 * v0 + (2.0f * g) * y);
    f32 t1 = (-v0 + root) / g;
    f32 t2 = (-v0 - root) / g;

    return fabs(t1 * g < t2 * g ? t2 : t1);
}

void getrouteRectangular(sceVu0FVECTOR vec, sceVu0FVECTOR ret) {
    sceVu0FVECTOR tmp;
    tmp[0] = vec[0];
    tmp[2] = vec[2];
    tmp[1] = 0.0f;
    tmp[3] = 1.0f;
    sceVu0Normalize(tmp, tmp);
    ret[0] = tmp[2];
    ret[2] = tmp[0];
}
