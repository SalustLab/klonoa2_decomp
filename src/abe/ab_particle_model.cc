#include "abe/ab_particle_model.h"

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

// The two lightning packet builders call the shared copy at 0x00243508.
extern "C" void func_002A7A88(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
