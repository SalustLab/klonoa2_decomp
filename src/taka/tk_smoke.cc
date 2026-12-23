#include "tk_effects.h"
#include "gbl.h"

extern s32 D_3FC110;
extern s32 D_3FC148;

extern "C" {

void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F1C48(CPartMan *man, s32 tick);
void func_002F61E8(CSmokeMan *man, const SmokeVector &pos, const SmokeVector &dir);

void func_002F61B8(CSmokeMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->unk804 = man->timing->life;
}

s32 func_002F6510(CSmokeMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 16.0f);
    D_3FC148 = man->timing->unk10;
    func_002F1C48(man, tick);
    return 1;
}

void func_002F6568(CSmokeMan *man, s32 mode) {
    SmokeVector pos(EffectParamObj.waterPos);
    SmokeVector dir(EffectParamObj.waterDirec);
    func_002F61E8(man, pos, dir);
}

s32 func_002F65C0(CSmokeMan *man) {
    return 64;
}

CPart *func_002F65C8(CSmokeMan *man, s32 index) {
    return &man->parts[index];
}

}
