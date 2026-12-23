#include "tk_effects.h"
#include "gbl.h"

extern s32 D_3FC110;

extern "C" {

void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F1C48(CPartMan *man, s32 tick);
void func_002EC1D0(CFlameMan *man);

s32 func_002EC0B8(CFlamePart *part, s32 tick) {
    if (!tick) {
        return 1;
    }
    part->age += tick;
    if (part->life && part->age >= part->life) {
        part->active = 0;
    }
    part->z = GameGbl.cam.posi[2];
    return 1;
}

void func_002EC180(CFlameMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->unk804 = 0;
    for (s32 i = 0; i < 2; i++) {
        func_002EC1D0(man);
    }
}

s32 func_002EC3C0(CFlameMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = 0;
    func_002F1C48(man, tick);
    return 1;
}

s32 func_002EC3E8(CFlameMan *man) {
    return 2;
}

CPart *func_002EC3F0(CFlameMan *man, s32 index) {
    return &man->parts[index];
}

}
