#include "tk_effects.h"

CPp2601Man::CPp2601Man() {
    unk800 = 8;
}

extern "C" void func_002F43B8(CPp2601Man *man, sceVu0FVECTOR pos) {
    man->params->unk00[0] = EffectParamObj.pos[0][0];
    man->params->unk00[1] = EffectParamObj.pos[0][1];
    man->params->unk00[2] = EffectParamObj.pos[0][2];

    s32 dx = man->rng.rand() % (man->timing->unk00[0] * 2) - man->timing->unk00[0];
    s32 gridX = (s32)(man->params->unk00[0] + dx);
    s32 radius = man->timing->unk00[0];
    s32 extent = (s32)sqrtf(radius * radius - dx * dx);
    f32 x = gridX;

    if (extent <= 0) {
        extent = 1;
    }
    s32 z = (s32)man->params->unk00[2] + (man->rng.rand() % extent) * 2 - extent;
    f32 y = man->params->unk00[1] - man->rng.rand() % man->timing->unk00[1];

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

extern "C" s32 func_002F4A50(CPp2601Man *man) {
    return 192;
}

extern "C" CPart *func_002F4A58(CPp2601Man *man, s32 index) {
    return &man->parts[index];
}
