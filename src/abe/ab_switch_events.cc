#include "taka/tk_rtti.h"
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

class CSwitchManager {
public:
    static CSwitchManager m_instance;
};

struct SnowTrigger {
    u8 unk00[8];
    f32 maxY;
    s32 count;
    f32 width;
    f32 farZ;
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
void func_00277450(f32 x, f32 y, f32 z, f32 w, f32 x1, s32 count, sceVu0IVECTOR color,
                   f32 y1, f32 z1, f32 w1, s32 tex);
void thunk_FUN_002ad2f0();
void func_00293528();
void func_002AD870();
void func_002775A0();
void func_002CF4F0(CSwitchManager *manager, s32 id, s32 value, s32 mask);
extern TypeInfo D_3FC8B8;
TypeInfo *func_002CFB18();
extern u8 D_3FC7F0;

void func_002CF600(SoundTrigger *trigger) {
    CSound::On(trigger->sound, NULL, 0);
}

extern DerivedTypeInfo D_6655A8;

TypeInfo *func_002CF610() {
    if (!D_6655A8.name) {
        func_002CFB18();
        __rtti_si(&D_6655A8, "Q218abe_switch_handler11CSoundEvect", &D_3FC8B8);
    }
    return &D_6655A8;
}

void func_002CF660(XsiTrigger *trigger) {
    CXsiManager::Instance()->Load(trigger->id);
}

extern DerivedTypeInfo D_6655E8;

TypeInfo *func_002CF690() {
    if (!D_6655E8.name) {
        func_002CFB18();
        __rtti_si(&D_6655E8, "Q218abe_switch_handler12CEnergyForge", &D_3FC8B8);
    }
    return &D_6655E8;
}

void func_002CF6E0() {
    func_002775A0();
}

void func_002CF6E8() {
    CIVector color(128, 128, 128, 64);
    func_00277450(-0.8f, 0.8f, 1.2f, 1.6f, 10.0f, 176, &color.x,
                   600.0f, 0.0f, 1000.0f, 16);
}

extern DerivedTypeInfo D_665608;

TypeInfo *func_002CF750() {
    if (!D_665608.name) {
        func_002CFB18();
        __rtti_si(&D_665608, "Q218abe_switch_handler5CSnow", &D_3FC8B8);
    }
    return &D_665608;
}

void func_002CF7A0() {
    func_002775A0();
}

void func_002CF7A8(SnowTrigger *trigger) {
    CIVector color(128, 128, 128, 64);
    func_00277450(-0.8f, 0.8f, -0.6f, trigger->maxY, 10.0f, trigger->count, &color.x,
                   trigger->width, 0.0f, trigger->farZ, 62);
}

extern DerivedTypeInfo D_6655C8;

TypeInfo *func_002CF810() {
    if (!D_6655C8.name) {
        func_002CFB18();
        __rtti_si(&D_6655C8, "Q218abe_switch_handler7CHinoko", &D_3FC8B8);
    }
    return &D_6655C8;
}

void func_002CF860() {
    func_002775A0();
}

void func_002CF868() {
    CIVector color(114, 32, 128, 64);
    func_00277450(-2.0f, 2.0f, -2.0f, 2.0f, 10.0f, 176, &color.x,
                   600.0f, 0.0f, 1000.0f, 16);
}

extern DerivedTypeInfo D_6655D8;

TypeInfo *func_002CF8E0() {
    if (!D_6655D8.name) {
        func_002CFB18();
        __rtti_si(&D_6655D8, "Q218abe_switch_handler11CDokuHoushi", &D_3FC8B8);
    }
    return &D_6655D8;
}

void func_002CF930() {
    func_002775A0();
}

void func_002CF938() {
    CIVector color(112, 128, 96, 64);
    func_00277450(-0.8f, 0.8f, -0.8f, 0.8f, 10.0f, 176, &color.x,
                   600.0f, 0.0f, 1000.0f, 16);
}

extern DerivedTypeInfo D_6655B8;

TypeInfo *func_002CF9A8() {
    if (!D_6655B8.name) {
        func_002CFB18();
        __rtti_si(&D_6655B8, "Q218abe_switch_handler13CNormalHoushi", &D_3FC8B8);
    }
    return &D_6655B8;
}

void func_002CF9F8() {
    thunk_FUN_002ad2f0();
    func_00293528();
}

void func_002CFA18() {
    func_002AD870();
    AbFunc::abSetLightningA(30, 360);
}

extern DerivedTypeInfo D_665618;

TypeInfo *func_002CFA40() {
    if (!D_665618.name) {
        func_002CFB18();
        __rtti_si(&D_665618, "Q218abe_switch_handler5CRain", &D_3FC8B8);
    }
    return &D_665618;
}

void func_002CFA90(XsiTrigger *trigger) {
    func_002CF4F0(&CSwitchManager::m_instance, trigger->id, 0, 1);
}

void func_002CFAA8(XsiTrigger *trigger) {
    func_002CF4F0(&CSwitchManager::m_instance, trigger->id, 0, 1);
}

extern DerivedTypeInfo D_6655F8;

TypeInfo *func_002CFAC0() {
    if (!D_6655F8.name) {
        func_002CFB18();
        __rtti_si(&D_6655F8, "Q218abe_switch_handler7CBridge", &D_3FC8B8);
    }
    return &D_6655F8;
}

void func_002CFB10() {
}

TypeInfo *func_002CFB18() {
    if (!D_3FC8B8.name) {
        __rtti_user(&D_3FC8B8, "Q214CSwitchManager8CHandler");
    }
    return &D_3FC8B8;
}

void *func_002CFB58() {
    return &D_3FC7F0;
}

void hSeKeyOn2(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}
}
