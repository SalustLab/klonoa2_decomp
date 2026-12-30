#include "tk_rtti.h"
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "gbl.h"

extern s32 D_3FC110;

extern "C" {
void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F1C48(CPartMan *man, s32 tick);
s32 func_002F2C10(CPartMan *man);
s32 rand();
}

CPp2700Man::CPp2700Man() {
    unk800 = 8;
}

extern "C" void func_002F4BA8(CPp2700Man *man, sceVu0FVECTOR pos) {
    f32 dx = (man->rng.rand() % (man->timing->unk00[1] * 200) - man->timing->unk00[1] * 100) / 100.0f;
    f32 x = man->params->unk00[1] + dx;
    s32 radius = man->timing->unk00[1];
    s32 extent = (s32)(sqrtf(radius * radius - dx * dx) * 100.0f);

    if (extent <= 0) {
        extent = 1;
    }
    f32 z = man->params->radius + (man->rng.rand() % (extent * 2) - extent) / 100.0f;
    f32 y = man->params->unk00[2] - (man->rng.rand() % (man->timing->unk00[0] * 100)) / 100.0f;

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

extern "C" void func_002F4DC8(CPp2700Man *man, s32 id) {
    func_002F1BD0(man, id);
    for (s32 i = 0; i < 512; i++) {
        man->offsets[i] = ((man->rng.rand() % 100) / 100000.0f - 0.0005) / 4000.0;
    }
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active) {
            man->GetPart(i)->active = 0;
        }
    }
    man->emitted = 0;
}

struct Pp2700Vector {
    sceVu0FVECTOR v;

    f32 &operator[](s32 i) { return v[i]; }

    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
    }
};

// Each update advances 0x60 bytes. The two alpha bytes sit at +0x23 and +0x2B.
struct Pp2700Body {
    u16 age;
    s8 active;
    u8 phase;
    u8 flag;
    u8 mode;
    u16 life;
    Pp2700Vector pos;
    RadioColor colors[2];
    f32 size;
    u8 unk34[0xC];
    Pp2700Vector velocity;
    Pp2700Vector accel;

    s8 Active() { return active; }
};

struct Pp2700State {
    u8 manager[0x810];
    Pp2700Body parts[600];
};

struct Pp2700Emitter {
    void Start(Pp2700Body *part, Pp2700Vector pos, f32 size, s32 mode) {
        ee_copy_qword_t6(part->pos.v, pos.v);
        part->size = size;
        part->flag = 0;
        part->age = 0;
        part->active = 1;
        part->phase = rand() % 255 + 1;
        part->mode = mode;
        part->pos.v[3] = 1.0f;
    }

    Pp2700Body *Emit(CPp2700Man *man, Pp2700Vector pos, f32 size) {
        s32 index = func_002F2C10(man);
        if (index != -1) {
            Start((Pp2700Body *)man->GetPart(index), pos, size, man->unk804);
            return (Pp2700Body *)man->GetPart(index);
        }
        return NULL;
    }
};

extern "C" s32 func_002F4F30(CPp2700Man *man, s32 tick) {
    Pp2700State *state = (Pp2700State *)man;
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 256.0f);
    if (!tick) {
        return 1;
    }
    func_002F1C48(man, tick);
    s32 count = 0;
    if (man->age < man->timing->unk18[0] && man->emitted < 600) {
        count = 600 - man->emitted < man->rng.rand() % 3 ? 600 - man->emitted : man->rng.rand() % 3;
    }
    for (s32 i = man->emitted; i < man->emitted + count; i++) {
        struct Spawn {
            Pp2700Emitter emitter;
            Pp2700Vector pos;
        } spawn;

        func_002F4BA8(man, spawn.pos.v);
        Pp2700Body *part = spawn.emitter.Emit(man, spawn.pos,
                                            man->params->unk00[0] + (man->rng.rand() % 40) / 100.0f);
        if (part) {
            part->life = 0;
            part->colors[0].Set(man->timing->unk00[2], man->timing->life, man->timing->unk10, man->timing->delay);
            part->colors[1].Set(64, 64, 64, 0);
            part->velocity.Set(0.0f, -((man->rng.rand() % 200) / 1000.0f + 0.08f), 0.0f);
            part->accel.Set(0.0f, 0.0f, 0.0f);
        }
    }
    man->emitted += count;
    for (s32 t = 0; t < tick; t++) {
        for (s32 i = 0; i < 600; i++) {
            if (state->parts[i].Active()) {
                ee_accum_xyz(state->parts[i].pos.v, state->parts[i].velocity.v);
                ee_add_xyz_vf4(state->parts[i].velocity.v, state->parts[i].velocity.v, state->parts[i].accel.v);
                state->parts[i].accel[0] += man->offsets[man->rng.rand() % 512];
                state->parts[i].accel[2] += man->offsets[man->rng.rand() % 512];
                if (state->parts[i].colors[0].a < 127) {
                    state->parts[i].colors[0].a += 2;
                }
                if (state->parts[i].colors[1].a < 127) {
                    state->parts[i].colors[1].a += 2;
                }
            }
        }
    }
    return 1;
}

extern "C" s32 func_002F53D8(CPp2700Man *man) {
    return 600;
}

extern "C" CPart *func_002F53E0(CPp2700Man *man, s32 index) {
    return &man->parts[index];
}

extern "C" {

extern DerivedTypeInfo D_665878;
extern const char D_3F2780[]; // "10CPp2700Man"

TypeInfo *func_002F53F8() {
    if (!D_665878.name) {
        func_002F2E00();
        __rtti_si(&D_665878, D_3F2780, &D_665838);
    }
    return &D_665878;
}

extern DerivedTypeInfo D_6657B8;
extern const char D_3F2790[]; // "11CPp2700Part"

TypeInfo *func_002F5448() {
    if (!D_6657B8.name) {
        func_002F2F60();
        __rtti_si(&D_6657B8, D_3F2790, &D_3FC8E0);
    }
    return &D_6657B8;
}

}
