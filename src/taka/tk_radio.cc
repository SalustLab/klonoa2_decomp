#include "tk_rtti.h"
extern "C" {
#include <libvu0.h>
}
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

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
s32 func_002F1C48(CPartMan *man, s32 tick);
s32 func_002F2C10(CPartMan *man);
s32 rand();

void func_002F55B0(CRadioMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->emitting = 1;
}

}

struct RadioEmitter {
    void Start(CPart *part, SmokeVector p, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, p.vec);
        part->unk30 = size;
        part->unk03[1] = mode;
        part->age = 0;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = flags;
        *(f32 *)part->unk1C = 1.0f;
    }

    CPart *Emit(CPartMan *man, SmokeVector point, u16 mode, f32 size) {
        s32 i = func_002F2C10(man);
        if (i != -1) {
            CPart *part = man->GetPart(i);
            Start(part, point, man->unk804, mode, size);
            return man->GetPart(i);
        }
        return 0;
    }
};

// The radio update at 0x002F5898 uses a 0x60-byte stride, a second
// colour at +0x28 and a velocity vector at +0x50 in each particle.
struct RadioParticle {
    u16 age;
    s8 active;
    u8 unk03[13];
    sceVu0FVECTOR position;
    RadioColor colors[2];
    u8 unk30[0x20];
    sceVu0FVECTOR velocity;

    s8 Active() { return active; }
    u16 Age() { return age; }
    void Disable() { active = 0; }
};

// The first active flag at +0x812 follows the CPartMan fields
// and the alignment of the particle array (0x002F58F4).
struct RadioState {
    u8 manager[0x810];
    RadioParticle parts[64];
    s32 emitting;
    s32 fadeOut;
    s32 spread;
    s32 life;
    f32 size;
    RadioColor colors[2];
    SmokeVector origin;
};

extern "C" void func_002F55E0(CRadioMan *man, const SmokeVector &origin) {
    SmokeVector pos = origin;
    sceVu0FVECTOR delta;
    if (man->spread) {
        // Retail only sets xyz for a random displacement.
        delta[0] = (rand() % man->spread - man->spread / 2) / 100.0f;
        delta[1] = (rand() % man->spread - man->spread / 2) / 100.0f;
        delta[2] = (rand() % man->spread - man->spread / 2) / 100.0f;
    } else {
        delta[0] = 0;
        delta[1] = 0;
        delta[2] = 0;
        delta[3] = 1;
    }
    if (!man->fadeOut) {
        pos.vec[0] -= delta[0];
        pos.vec[1] -= delta[1];
        pos.vec[2] -= delta[2];
    }
    if (man->life > 0) {
        sceVu0DivVector(delta, delta, man->life);
    }
    CPart *part = RadioEmitter().Emit(man, pos, 0, man->size);
    if (part) {
        ee_copy_qword_t6((u8 *)part + 0x40, origin.vec);
        ee_copy_qword_t6((u8 *)part + 0x50, delta);
        RadioColor *colors = (RadioColor *)((u8 *)part + 0x20);
        colors[0] = man->colors[0];
        colors[1] = man->colors[1];
    }
}

extern "C" s32 func_002F5898(RadioState *man, s32 tick) {
    if (!tick) {
        return 1;
    }

    func_002F1C48((CRadioMan *)man, tick);
    if (man->emitting) {
        func_002F55E0((CRadioMan *)man, man->origin);
    }
    s32 count = 0;
    for (s32 i = 0; i < 64; i++) {
        if (man->parts[i].Active()) {
            if (man->parts[i].Age() < man->life) {
                count++;
                for (s32 t = 0; t < tick; t++) {
                    ee_accum_xyz(man->parts[i].position, man->parts[i].velocity);
                }
                if (!man->fadeOut) {
                    man->parts[i].colors[0].a = man->colors[0].a * man->parts[i].Age() / man->life;
                    man->parts[i].colors[1].a = man->colors[1].a * man->parts[i].Age() / man->life;
                } else {
                    man->parts[i].colors[0].a = man->colors[0].a - man->colors[0].a * man->parts[i].Age() / man->life;
                    man->parts[i].colors[1].a = man->colors[1].a - man->colors[1].a * man->parts[i].Age() / man->life;
                }
            } else {
                man->parts[i].Disable();
            }
        }
    }
    if (!count && !man->emitting) {
        return 0;
    }
    return 1;
}

extern "C" {

s32 func_002F5A68(CRadioMan *man) {
    return 64;
}

CPart *func_002F5A70(CRadioMan *man, s32 index) {
    return &man->parts[index];
}

void func_002F5A88(CRadioMan *man) {
    man->emitting = 0;
}

extern DerivedTypeInfo D_665898;

TypeInfo *func_002F5A90() {
    if (!D_665898.name) {
        func_002F2E00();
        __rtti_si(&D_665898, "9CRadioMan", &D_665838);
    }
    return &D_665898;
}

extern DerivedTypeInfo D_665888;

TypeInfo *func_002F5AE0() {
    if (!D_665888.name) {
        func_002F2F60();
        __rtti_si(&D_665888, "10CRadioPart", &D_3FC8E0);
    }
    return &D_665888;
}

}
