#include "tk_rtti.h"
#include "tk_effects.h"

CPp2700Man::CPp2700Man() {
    unk800 = 8;
}

extern "C" void func_002F4BA8(CPp2700Man *man, sceVu0FVECTOR pos) {
    f32 dx = (man->rng.rand() % (man->timing->unk00[1] * 200) - man->timing->unk00[1] * 100) / 100.0f;
    f32 x = man->params->unk00[1] + dx;
    s32 radius = man->timing->unk00[1];
    s32 extent = (s32)(sqrtf(radius * radius - dx * dx) * 100.0f);

    if (extent <= 0) {
        extent = 1;
    }
    f32 z = man->params->radius + (man->rng.rand() % (extent * 2) - extent) / 100.0f;
    f32 y = man->params->unk00[2] - (man->rng.rand() % (man->timing->unk00[0] * 100)) / 100.0f;

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

extern "C" void func_002F1BD0(CPartMan *man, s32 id);

extern "C" void func_002F4DC8(CPp2700Man *man, s32 id) {
    func_002F1BD0(man, id);
    for (s32 i = 0; i < 512; i++) {
        man->offsets[i] = ((man->rng.rand() % 100) / 100000.0f - 0.0005) / 4000.0;
    }
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active) {
            man->GetPart(i)->active = 0;
        }
    }
    man->emitted = 0;
}

extern "C" s32 func_002F53D8(CPp2700Man *man) {
    return 600;
}

extern "C" CPart *func_002F53E0(CPp2700Man *man, s32 index) {
    return &man->parts[index];
}

extern "C" {

extern DerivedTypeInfo D_665878;
extern const char D_3F2780[]; // "10CPp2700Man"

TypeInfo *func_002F53F8() {
    if (!D_665878.name) {
        func_002F2E00();
        __rtti_si(&D_665878, D_3F2780, &D_665838);
    }
    return &D_665878;
}

extern DerivedTypeInfo D_6657B8;
extern const char D_3F2790[]; // "11CPp2700Part"

TypeInfo *func_002F5448() {
    if (!D_6657B8.name) {
        func_002F2F60();
        __rtti_si(&D_6657B8, D_3F2790, &D_3FC8E0);
    }
    return &D_6657B8;
}

}
