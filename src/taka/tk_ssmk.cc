extern "C" {
#include <libvu0.h>
}

#include "tk_rtti.h"
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" s32 func_002F2C10(CPartMan *man);
extern "C" s32 rand();

CSsmkMan::CSsmkMan() {
    unk800 = 8;
    emitting = 0;
}

struct SsmkColor {
    u8 r, g, b, a;
    s32 pad;
};

struct SsmkVec {
    f32 x, y, z, w;

    void Zero() {
        x = 0;
        y = 0;
        z = 0;
        w = 1;
    }
} __attribute__((aligned(16)));

struct SsmkWork : CSsmkMan {
    sceVu0FMATRIX matrix;
    s32 unk1C60;
    s32 spread;
    s32 life;
    f32 maxSize;
    SsmkColor color;
    sceVu0FVECTOR origin;
};

struct SsmkEmitter {
    void Setup(CPart *part, SsmkVec tmp, u16 type, f32 size, s32 mode) {
        ee_copy_qword_t6(part->unk08 + 8, &tmp);
        part->unk30 = size;
        part->age = 0;
        part->unk03[1] = type;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = mode;
        *(f32 *)part->unk1C = 1.0f;
    }
};

extern "C" void func_002F6D18(SsmkWork *man, const SsmkVec &origin) {
    SsmkVec pos = origin;
    SsmkVec velocity;

    if (man->spread) {
        // Retail writes only XYZ in the spread branch.
        velocity.x = ((rand() % 512) / 10.0f - 25.6f) / 40.0f;
        velocity.y = (rand() % (man->spread / 4) + man->spread) / 100.0f;
        velocity.z = ((rand() % 512) / 10.0f - 25.6f) / 40.0f;
    } else {
        velocity.Zero();
    }
    ee_accum_xyz(&pos.x, &velocity.x);

    struct SsmkSpawn {
        SsmkVec start;
        SsmkEmitter emitter;
    } spawn;
    spawn.start = pos;
    f32 size = man->params->unk00[0];
    s32 type = man->timing->unk18[1];
    s32 i = func_002F2C10(man);
    CPart *part;
    if (i != -1) {
        spawn.emitter.Setup(man->GetPart(i), spawn.start, type, size, man->unk804);
        part = man->GetPart(i);
    } else {
        part = NULL;
    }
    if (part) {
        ee_copy_qword_t6(((CSsmkPart *)part)->unk38 + 8, &velocity.x);
        *(SsmkColor *)(part->unk1C + 4) = man->color;
    }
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

extern "C" {

extern DerivedTypeInfo D_6658D8;
extern const char D_3F2948[]; // "8CSsmkMan"

TypeInfo *func_002F71C0() {
    if (!D_6658D8.name) {
        func_002F2E00();
        __rtti_si(&D_6658D8, D_3F2948, &D_665838);
    }
    return &D_6658D8;
}

extern DerivedTypeInfo D_665798;
extern const char D_3F2958[]; // "9CSsmkPart"

TypeInfo *func_002F7210() {
    if (!D_665798.name) {
        func_002F2F60();
        __rtti_si(&D_665798, D_3F2958, &D_3FC8E0);
    }
    return &D_665798;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002F7260(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

void func_002F7268(sceVu0FMATRIX m) {
    sceVu0UnitMatrix(m);
}

}
