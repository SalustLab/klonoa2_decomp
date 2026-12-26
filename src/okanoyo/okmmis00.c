#include "okanoyo/okio.h"

void OkFreeOBJWORKMini(OBJWORK *objw) {
    freemem(objw->work);
    if (objw->prim != NULL) {
        freemem(objw->prim);
    }
    objw->stat0 = 0;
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
