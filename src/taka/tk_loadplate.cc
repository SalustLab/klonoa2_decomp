#include "tk_rtti.h"
#include "tk_effects.h"

extern "C" s32 func_002EDE40(CLoadPlate *plate, s32 tick) {
    plate->CWave::Execute(tick);
    plate->duration += tick;
    if (!plate->state) {
        plate->opacity = 128;
        return 1;
    }
    f32 opacity = 128.0f - plate->duration * plate->params->unk28;
    plate->opacity = opacity < 0.0f ? 0 : (s32)opacity;
    if (!plate->opacity) {
        return 0;
    }
    // Retail falls through with the params pointer still in $v0.
}

extern "C" void func_002EDED8(CLoadPlate *plate, s32 mode) {
    plate->duration = 0;
    plate->state = 2;
}

extern "C" {

extern DerivedTypeInfo D_6658E8;
TypeInfo *func_002F83F8();
extern DerivedTypeInfo D_665808;

TypeInfo *func_002EDEE8() {
    if (!D_665808.name) {
        func_002F83F8();
        __rtti_si(&D_665808, "10CLoadPlate", &D_6658E8);
    }
    return &D_665808;
}

}
