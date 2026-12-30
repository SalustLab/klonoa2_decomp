#ifndef TK_STARTPLATE_H
#define TK_STARTPLATE_H

#include "tk_wave.h"

// Keep the definition identical to CStartPlate in tk_effects.h for AddEffect.
struct CStartPlate : CWave {
    u64 plateTex;
    s32 plateU, plateV;
    s32 plateWidth, plateHeight;
    s32 state, duration, opacity;

    // Only this TU supplies the out-of-line constructor at 0x002F83B0.
#pragma interface
    CStartPlate() {
        state = 0;
        duration = 0;
        opacity = 128;
    }
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual void OnHeight(s32 i, s32 j, f32 phase);
};

#endif
