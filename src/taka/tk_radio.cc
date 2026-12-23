#include "tk_effects.h"

extern "C" s32 func_002F5498(CRadioPart *part, s32 tick) {
    part->age += tick;
    return 1;
}

CRadioMan::CRadioMan() {
    emitting = 1;
    fadeOut = 0;
    spread = 12000;
    life = 30;
    size = 12.0f;
    colors[0].Set(128, 104, 48, 128);
    colors[1].Set(255, 198, 128, 128);
    unk800 = 8;
}

extern "C" {

void func_002F1BD0(CPartMan *man, s32 id);

void func_002F55B0(CRadioMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->emitting = 1;
}

s32 func_002F5A68(CRadioMan *man) {
    return 64;
}

CPart *func_002F5A70(CRadioMan *man, s32 index) {
    return &man->parts[index];
}

void func_002F5A88(CRadioMan *man) {
    man->emitting = 0;
}

}
