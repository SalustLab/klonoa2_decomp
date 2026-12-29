#include "abe/ab_object.h"
#include "abe/ab_sound.h"

namespace AbFunc {
void abSetLightningA(s32 min, s32 max);
}

class CXsiManager {
public:
    static CXsiManager *Instance();
    OBJWORK *Load(s32 id);
};

struct XsiTrigger {
    u8 unk00[8];
    u16 id;
};

struct SoundTrigger {
    u8 unk00[8];
    u16 sound;
};

extern "C" {
void func_00277450(s32 count, sceVu0IVECTOR color, f32 x, f32 y, f32 z, f32 w,
                   f32 x1, f32 y1, f32 z1, f32 w1, s32 tex);
void thunk_FUN_002ad2f0();
void func_00293528();
void func_002AD870();

void func_002CF600(SoundTrigger *trigger) {
    CSound::On(trigger->sound, NULL, 0);
}

void func_002CF660(XsiTrigger *trigger) {
    CXsiManager::Instance()->Load(trigger->id);
}

void func_002CF6E8() {
    CIVector color(128, 128, 128, 64);
    func_00277450(176, &color.x, -0.8f, 0.8f, 1.2f, 1.6f, 10.0f, 600.0f, 0.0f, 1000.0f, 16);
}

void func_002CF9F8() {
    thunk_FUN_002ad2f0();
    func_00293528();
}

void func_002CFA18() {
    func_002AD870();
    AbFunc::abSetLightningA(30, 360);
}

void hSeKeyOn2(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}
}
