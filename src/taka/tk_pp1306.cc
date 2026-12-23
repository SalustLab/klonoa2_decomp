#include "tk_effects.h"

extern "C" {
#include "nakano/k_math.h"
}

CPp1306Man::CPp1306Man() {
    unk800 = 8;
}

extern "C" void func_002F3AA8(CPp1306Man *man, sceVu0FVECTOR pos) {
    s32 dx = man->rng.rand() % (man->timing->unk00[1] * 2) - man->timing->unk00[1];
    s32 gridX = (s32)(man->params->unk00[1] + dx);
    s32 radius = man->timing->unk00[1];
    s32 extent = (s32)_sqrt(radius * radius - dx * dx);
    f32 x = gridX;

    if (extent <= 0) {
        extent = 1;
    }
    s32 z = (s32)man->params->radius + (man->rng.rand() % extent) * 2 - extent;
    f32 y = man->params->unk00[2] - man->rng.rand() % (man->timing->unk00[0] + 64) + 64.0f;

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

extern "C" s32 func_002F4260(CPp1306Man *man) {
    return 2048;
}

extern "C" CPart *func_002F4268(CPp1306Man *man, s32 index) {
    return &man->parts[index];
}
