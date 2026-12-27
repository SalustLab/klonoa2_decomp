#include "tk_effects.h"
#include "sdk/ee_qword.h"

extern "C" void func_002E6860(CTkEffect *effect, s32 id);

// CWarpMan vtable at 0x003F2A38, Init slot at +0xC.
extern "C" void func_002F99C0(CWarpMan *man, s32 id) {
    func_002E6860(man, id);
    man->unk800 = man->unk804 = 0;
    man->unk808 = 0;
    man->unk80C = 0;
    ee_copy_qword_t6(man->start, SmokeVector(EffectParamObj.warpStartPos).vec);
    ee_copy_qword_t6(man->end, SmokeVector(EffectParamObj.warpEndPos).vec);
}

extern "C" void func_002F9EA8(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    vec[0] = x;
    vec[1] = y;
    vec[2] = z;
    vec[3] = w;
}
