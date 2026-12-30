#include "tk_rtti.h"
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "gbl.h"

extern "C" {
#include "nakano/k_math.h"
}

CPp1306Man::CPp1306Man() {
    unk800 = 8;
}

extern "C" void func_002F3AA8(CPp1306Man *man, sceVu0FVECTOR pos) {
    s32 dx = man->rng.rand() % (man->timing->unk00[1] * 2) - man->timing->unk00[1];
    s32 gridX = (s32)(man->params->unk00[1] + dx);
    s32 radius = man->timing->unk00[1];
    s32 extent = (s32)_sqrt(radius * radius - dx * dx);
    f32 x = gridX;

    if (extent <= 0) {
        extent = 1;
    }
    s32 z = (s32)man->params->radius + (man->rng.rand() % extent) * 2 - extent;
    f32 y = man->params->unk00[2] - man->rng.rand() % (man->timing->unk00[0] + 64) + 64.0f;

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

// The update reads the lower limit at 0x002F408C and the reset Y at 0x002F41A8.
extern f32 D_3FC140;
extern f32 D_3FC144;
extern "C" s32 rand();
extern "C" void func_002F1BD0(CPartMan *man, s32 id);

struct Pp1306Vector {
    sceVu0FVECTOR v;

    f32 &operator[](s32 i) { return v[i]; }

    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
    }
};

// The initialiser steps by 0x60 and stores its two vectors at +0x40 and +0x50.
struct Pp1306Body {
    u16 age;
    s8 active;
    u8 phase;
    u8 flag;
    u8 mode;
    u16 life;
    Pp1306Vector pos;
    RadioColor colors[2];
    f32 size;
    u8 unk34[0xC];
    Pp1306Vector velocity;
    Pp1306Vector accel;
};

struct Pp1306Emitter {
    void Init(Pp1306Body *p, Pp1306Vector start, f32 size, s32 mode) {
        ee_copy_qword_t6(p->pos.v, start.v);
        p->flag = 0;
        p->age = 0;
        p->size = size;
        p->active = 1;
        p->phase = rand() % 255 + 1;
        p->mode = mode;
        p->pos.v[3] = 1.0f;
        p->life = 0;
    }
};

extern "C" void func_002F3C38(CPp1306Man *man, s32 id) {
    func_002F1BD0(man, id);
    for (s32 i = 0; i < 512; ++i) {
        man->offsets[i] = ((s32)(man->rng.rand() % 401) - 200) / 1000000.0f;
    }
    for (s32 i = 0; i < man->GetCount(); ++i) {
        if (man->GetPart(i)->active) {
            man->GetPart(i)->active = 0;
        }
    }
    for (s32 i = 0; i < 2048; ++i) {
        // As in Pp2601, the emitter precedes the aligned point at sp+0x10.
        struct Spawn {
            Pp1306Emitter emitter;
            Pp1306Vector pos;
        } spawn;

        func_002F3AA8(man, spawn.pos.v);
        Pp1306Body *p = (Pp1306Body *)&man->parts[i];
        spawn.emitter.Init(p, spawn.pos, man->params->unk00[0] + (man->rng.rand() % 40) / 10.0f,
                           man->unk804);
        D_3FC140 = man->params->unk00[2];
        D_3FC144 = -man->timing->unk00[0];
        p->colors[0].Set(man->timing->unk00[2], man->timing->life, man->timing->unk10, man->timing->delay);
        p->colors[1].Set(0, 0, 0, 0);
        p->velocity.Set(0.0f, -((man->rng.rand() % 40) / 10.0f + 2.0f), 0.0f);
        p->accel.Set(0.0f, 0.0f, 0.0f);
    }
}

extern s32 D_3FC110;
extern "C" s32 func_002F1C48(CPartMan *man, s32 tick);

// Position starts at +0x820, alpha at +0x833 and the offset table at +0x30810.
struct Pp1306State {
    u8 manager[0x810];
    Pp1306Body parts[2048];
};

extern "C" s32 func_002F3F60(CPp1306Man *man, s32 tick) {
    Pp1306State *state = (Pp1306State *)man;
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 16.0f);
    if (!tick) {
        return 1;
    }
    func_002F1C48(man, tick);
    for (s32 t = 0; t < tick; t++) {
        for (s32 i = 0; i < 2048; i++) {
            ee_add_xyz_vf4(state->parts[i].pos.v, state->parts[i].pos.v, state->parts[i].velocity.v);
            ee_add_xyz_vf4(state->parts[i].velocity.v, state->parts[i].velocity.v, state->parts[i].accel.v);
            state->parts[i].accel[0] += man->offsets[man->rng.rand() % 512];
            state->parts[i].accel[2] += man->offsets[man->rng.rand() % 512];
            if (state->parts[i].pos[1] < D_3FC144) {
                s32 a = state->parts[i].colors[0].a - 4;
                state->parts[i].colors[0].a = a < 0 ? 0 : a;
                if (!state->parts[i].colors[0].a) {
                    state->parts[i].colors[0].a = 0;
                    func_002F3AA8(man, state->parts[i].pos.v);
                    state->parts[i].velocity.Set(man->offsets[man->rng.rand() % 512] * 32.0f,
                                                 -((man->rng.rand() % 40) / 10.0f + 2.0f),
                                                 man->offsets[man->rng.rand() % 512] * 32.0f);
                    state->parts[i].accel.Set(man->offsets[man->rng.rand() % 512], 0.0f,
                                              man->offsets[man->rng.rand() % 512]);
                    state->parts[i].pos[1] = D_3FC140;
                }
            } else if (state->parts[i].colors[0].a <= 124) {
                state->parts[i].colors[0].a += 4;
            }
        }
    }
    return 1;
}

extern "C" s32 func_002F4260(CPp1306Man *man) {
    return 2048;
}

extern "C" CPart *func_002F4268(CPp1306Man *man, s32 index) {
    return &man->parts[index];
}

extern "C" {

extern DerivedTypeInfo D_665858;

TypeInfo *func_002F4280() {
    if (!D_665858.name) {
        func_002F2E00();
        __rtti_si(&D_665858, "10CPp1306Man", &D_665838);
    }
    return &D_665858;
}

extern DerivedTypeInfo D_6657A8;

TypeInfo *func_002F42D0() {
    if (!D_6657A8.name) {
        func_002F2F60();
        __rtti_si(&D_6657A8, "11CPp1306Part", &D_3FC8E0);
    }
    return &D_6657A8;
}

}
