#include <libvu0.h>
#include "sdk/ee_vu0_projection.h"

// The demo groups the fixed and floating projections in ab_vu0.cc.
// Retail callers use the distinct map labels for each output format.
extern "C" void abRotTransPers(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    const unsigned long upper = 0x46FFFF00UL;
    const unsigned long lower = 0x38000080UL;
    ee_projection_limits(upper, lower);
    ee_project_vf1(matrix, src);
    ee_store_vf1_fixed(dst);
}

extern "C" void func_002D9A38(sceVu0FVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    const unsigned long upper = 0x46FFFF00UL;
    const unsigned long lower = 0x38000080UL;
    ee_projection_limits(upper, lower);
    ee_project_vf1(matrix, src);
    ee_store_vf1_float(dst);
}

extern "C" void func_002D9AD0(sceVu0IVECTOR dst, sceVu0FVECTOR point, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    const unsigned long upper = 0x46FFFF00UL;
    const unsigned long lower = 0x38000080UL;
    ee_projection_limits(upper, lower);
    ee_project_vf1(matrix, src);
    ee_store_vf1_pair(dst, point);
}
