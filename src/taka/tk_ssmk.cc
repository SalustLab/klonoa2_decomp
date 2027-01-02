extern "C" {
#include <libvu0.h>
}

#include "tk_rtti.h"
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_effects.h"

extern "C" s32 func_002F2C10(CPartMan *man);
extern "C" s32 rand();

CSsmkMan::CSsmkMan() {
    unk800 = 8;
    emitting = 0;
}

struct SsmkColor {
    u8 r, g, b, a;
    s32 pad;

    void Set(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
        pad = 0;
    }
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

extern "C" void func_002F1BD0(CPartMan *, s32);
extern "C" void func_002F2FA8(sceVu0FMATRIX);

struct SsmkAxis {
    f32 x, y, z, w;

    SsmkAxis() {}
    SsmkAxis(f32 x, f32 y, f32 z) : x(x), y(y), z(z), w(1.0f) {}

    SsmkAxis Cross(SsmkAxis &a, SsmkAxis &b) {
        ee_cross(&x, &a.x, &b.x);
        return *this;
    }

    void Normalize() {
        ee_normalize(&x, &x);
    }
} __attribute__((aligned(16)));

struct SsmkAxes {
    sceVu0FMATRIX matrix;

    void SetAxis(s32 col, SsmkAxis v) {
        matrix[col][0] = v.x;
        matrix[col][1] = v.y;
        matrix[col][2] = v.z;
    }
};

extern "C" void func_002F6A00(SsmkWork *man, s32 id) {
    func_002F1BD0(man, id);
    ee_copy_qword_t6(man->origin, SmokeVector(EffectParamObj.smokePos).vec);
    if (id == 18) {
        man->timing->unk18[0] = EffectParamObj.noseSmokeLife;
        man->timing->unk00[2] = EffectParamObj.noseSmoke_colR;
        man->timing->life = EffectParamObj.noseSmoke_colG;
        man->timing->unk10 = EffectParamObj.noseSmoke_colB;
        man->timing->delay = EffectParamObj.noseSmoke_colA;
        man->timing->unk18[1] = EffectParamObj.noseSmokeType;
    }
    man->emitting = 1;
    func_002F2FA8(man->matrix);
    man->unk804 = 1;
    man->spread = man->timing->unk00[0];
    man->maxSize = man->params->unk00[1];
    man->life = man->timing->unk00[1];
    man->color.Set(man->timing->unk00[2], man->timing->life, man->timing->unk10, man->timing->delay);

    SsmkAxis right, normal, up;
    ee_copy_qword_t6(&normal, SmokeVector(EffectParamObj.smokeDirec).vec);
    ee_normalize_noreorder(&normal.x, &normal.x);
    {
        SsmkAxis tmp;
        if (normal.x == 0.0f) {
            tmp = SsmkAxis(1, 0, 0);
        } else if (normal.y == 0.0f) {
            tmp = SsmkAxis(0, 1, 0);
        } else if (normal.z == 0.0f) {
            tmp = SsmkAxis(0, 0, 1);
        } else {
            SsmkAxis perpendicular(1.0f / normal.x, -1.0f / normal.y, 0);
            perpendicular.Normalize();
            tmp = perpendicular;
        }
        ee_copy_qword_t6(&right, &tmp);
    }
    up.Cross(right, normal);
    up.Normalize();
    SsmkAxes *axes = (SsmkAxes *)man->matrix;
    axes->SetAxis(0, right);
    axes->SetAxis(1, normal);
    axes->SetAxis(2, up);
}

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

struct SsmkBody {
    u16 age;
    s8 active;
    u8 pad03[13];
    SsmkVec pos;
    SsmkColor color;
    u8 unk28[8];
    f32 size;
    u8 unk34[12];
    SsmkVec velocity;
};

// CSsmkPart occupies 0x50 bytes. The update uses the packed colour at
// +0x20 and the velocity at +0x40 in each particle after the manager.
struct SsmkState {
    u8 manager[0x810];
    SsmkBody parts[64];
};

extern "C" s32 func_002F1C48(CPartMan *man, s32 tick);

extern "C" s32 func_002F6FA8(SsmkWork *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    func_002F1C48(man, tick);
    if (man->emitting) {
        func_002F6D18(man, *(const SsmkVec *)man->origin);
        func_002F6D18(man, *(const SsmkVec *)man->origin);
        if (man->age > man->timing->unk18[0]) {
            man->emitting = 0;
        }
    }

    SsmkState *state = (SsmkState *)man;
    s32 active = 0;
    s32 i = 0;
    u16 fade = 10;
    for (CSsmkPart *part = man->parts; i < 64; ++part, ++i) {
        if (part->active) {
            if (part->age < man->life) {
                ++active;
                SsmkVec velocity;
                ee_copy_qword_t6(&velocity, &state->parts[i].velocity);
                sceVu0ApplyMatrix(&velocity.x, man->matrix, &velocity.x);
                ee_accum_xyz_noreorder(&state->parts[i].pos.x, &velocity.x);
                f32 size = state->parts[i].size + man->params->unk00[2];
                if (size > man->maxSize) {
                    size = man->maxSize;
                }
                state->parts[i].size = size;
                state->parts[i].color.a = man->color.a - man->color.a * part->age / man->life;
                u16 age = state->parts[i].age;
                if (age < fade) {
                    state->parts[i].color.a = state->parts[i].color.a * age / fade;
                } else if (age > 12) {
                    state->parts[i].velocity.x *= 1.1f;
                    state->parts[i].velocity.y *= man->params->radius;
                    state->parts[i].velocity.z *= 1.1f;
                }
            } else {
                part->active = 0;
            }
        }
    }
    if (!active && !man->emitting) {
        return 0;
    }
    return 1;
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
