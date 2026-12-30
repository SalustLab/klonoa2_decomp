#include "tk_rtti.h"
#include "tk_effects.h"
#include "gbl.h"

extern s32 D_3FC110;

extern "C" {

void func_002FCFB8(CWsmkMan *man, const SmokeVector &pos, const SmokeVector &dir);

s32 func_002FCF68(CWsmkMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 6.0f);
    func_002ECF00(man, tick);
    return 1;
}

void func_002FD3F8(CWsmkMan *man, s32 mode) {
    SmokeVector pos(EffectParamObj.waterPos);
    SmokeVector dir(EffectParamObj.waterDirec);
    func_002FCFB8(man, pos, dir);
}

s32 func_002FD450(CWsmkMan *man) {
    return 256;
}

CLine *func_002FD458(CWsmkMan *man, s32 index) {
    return &man->lines[index];
}

extern DerivedTypeInfo D_6657F8;
TypeInfo *func_002EDC80();
extern DerivedTypeInfo D_665958;

TypeInfo *func_002FD470() {
    if (!D_665958.name) {
        func_002EDC80();
        __rtti_si(&D_665958, "8CWsmkMan", &D_6657F8);
    }
    return &D_665958;
}

extern DerivedTypeInfo D_665968;

TypeInfo *func_002FD4C0() {
    if (!D_665968.name) {
        func_002EDD98();
        __rtti_si(&D_665968, "6CWline", &D_3FC8D8);
    }
    return &D_665968;
}

}

extern "C" void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

extern "C" void func_002FD510(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    sceVu0CopyVector(dst, src);
}
