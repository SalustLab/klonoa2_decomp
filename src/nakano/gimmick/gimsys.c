#include "gimsys.h"
#include <ee_vu0.h>

s32 gmRotMoveRtCnt(sceVu0FVECTOR ang, sceVu0FVECTOR dang, sceVu0FVECTOR pos) {
    sceVu0FMATRIX mat;
    sceVu0FVECTOR v0;
    sceVu0FVECTOR v1;
    sceVu0FVECTOR vr;
    sceVu0IVECTOR vi;

    sceVu0UnitMatrix(mat);
    sceVu0RotMatrixY(mat, mat, -ang[1]);
    sceVu0ApplyMatrix(v0, mat, pos);
    sceVu0RotMatrixZ(mat, mat, dang[2]);
    sceVu0RotMatrixX(mat, mat, dang[0]);
    sceVu0ApplyMatrix(v1, mat, pos);
    vr[2] = v0[2] - v1[2];
    ee_ftoi12(vi, vr);
    return vi[2];
}

GIMWORK* GetGimWork() {
    GIMWORK *work = (GIMWORK *)getmem(sizeof(GIMWORK));
    memset(work, 0, sizeof(GIMWORK));
    return work;
}

s32 gmGetGimType(OBJWORK* objw) {
    GIMWORK *gim;

    gim = (GIMWORK *)objw->gimmick;
    if (gim == 0x0)
        return 0;

    if ((gim->type & 2) != 0) {
        return 1;
    } else {
        if ((gim->type & 4) == 0) {
            return 0;
        } else {
            return 2;
        }
    }
}
