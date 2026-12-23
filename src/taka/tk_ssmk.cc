#include "tk_effects.h"

CSsmkMan::CSsmkMan() {
    unk800 = 8;
    emitting = 0;
}

extern "C" s32 func_002F7198(CSsmkMan *man) {
    return 64;
}

extern "C" CPart *func_002F71A0(CSsmkMan *man, s32 index) {
    return &man->parts[index];
}

extern "C" void func_002F71B8(CSsmkMan *man) {
    man->emitting = 0;
}
