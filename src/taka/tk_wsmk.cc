extern "C" {
#include <libvu0.h>
}
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "tk_rtti.h"
#include "tk_effects.h"
#include "gbl.h"

extern s32 D_3FC110;

extern "C" {

static inline s32 UpdateLine(CLine *line, s32 tick) {
    line->age += tick;
    if (line->life && line->age >= line->life) {
        line->active = 0;
        return 0;
    }
    return 1;
}

// CWline::Execute at vtable slot 0x003F2E2C.
s32 func_002FCE90(CWline *line, s32 tick) {
    if (!tick) {
        return 1;
    }
    ee_copy_qword_t6(line->end, line->start);
    ee_add_xyz_vf4(line->start, line->start, line->velocity);
    s32 age = line->age - 3;
    if (age <= 0) {
        line->colors[0].a = line->age * 98 / 3;
    } else {
        s32 duration = line->life - 3;
        line->colors[0].a = (duration - age) * 98 / duration;
    }
    ee_add_xyz_vf4(line->velocity, line->velocity, line->acceleration);
    return UpdateLine(line, tick);
}

s32 func_002FCF68(CWsmkMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 6.0f);
    func_002ECF00(man, tick);
    return 1;
}

s32 rand();
s32 func_002EDAE0(CLineMan *man);

struct WaterVector {
    sceVu0FVECTOR vec;

    WaterVector() {}
    WaterVector(sceVu0FVECTOR src) { func_002E5758(vec, src); }
    f32 &operator[](s32 i) { return vec[i]; }
    void operator=(const WaterVector &rhs) { ee_copy_qword_t6(vec, rhs.vec); }
    void Set(f32 x, f32 y, f32 z) {
        vec[0] = x;
        vec[1] = y;
        vec[2] = z;
        vec[3] = 1.0f;
    }
};

struct WaterSpawn {
    CWline *Spawn(CWsmkMan *man, sceVu0FVECTOR start, sceVu0FVECTOR end) {
        s32 index = func_002EDAE0(man);
        CWline *line;
        if (index != -1) {
            CLine *p = man->GetLine(index);
            ee_copy_qword_t6(p->start, start);
            ee_copy_qword_t6(p->end, end);
            p->age = 0;
            p->active = 1;
            p->unk03 = 0;
            p->end[3] = 1.0f;
            p->start[3] = 1.0f;
            line = (CWline *)man->GetLine(index);
        } else {
            line = NULL;
        }
        return line;
    }
};

struct WaterParticle {
    WaterVector start, end, speed;
    WaterSpawn emitter;
};

void func_002FCFB8(CWsmkMan *man, WaterVector pos, WaterVector dir) {
    WaterParticle spawn;
    s32 i;
    s32 count = rand() % man->timing->unk00[0];
    pos.vec[3] = 1.0f;
    dir[3] = 1.0f;
    sceVu0ScaleVector(dir.vec, dir.vec, -1.0f);
    dir[1] = 0.0f;
    ee_normalize(dir.vec, dir.vec);
    pos.vec[1] -= 8.0f;
    for (i = 0; i < count; ++i) {
        spawn.start = pos;
        spawn.start.vec[0] += (rand() % (man->timing->unk10 * 2) - man->timing->unk10) / 100.0f + dir.vec[0] * 24.0f;
        spawn.start.vec[2] += (rand() % (man->timing->unk10 * 2) - man->timing->unk10) / 100.0f + dir.vec[2] * 24.0f;
        ee_copy_vector_qword_t6(spawn.end.vec, spawn.start.vec);
        spawn.speed = dir;
        spawn.speed.vec[0] = spawn.speed.vec[0] * man->params->unk00[2] +
            (rand() % (man->timing->unk00[2] * 2) - man->timing->unk00[2]) / 1000.0;
        spawn.speed.vec[2] = spawn.speed.vec[2] * man->params->unk00[2] +
            (rand() % (man->timing->unk00[2] * 2) - man->timing->unk00[2]) / 1000.0f;

        CWline *line = spawn.emitter.Spawn(man, spawn.start.vec, spawn.end.vec);
        if (!line) {
            break;
        }
        line->life = man->timing->unk00[1];
        ((WaterVector *)line->velocity)->Set(spawn.speed.vec[0],
            man->params->unk00[0] - (rand() % man->timing->life) / 100.0f, spawn.speed.vec[2]);
        ((WaterVector *)line->acceleration)->Set(0.0f, man->params->unk00[1], 0.0f);
        ((RadioColor *)&line->colors[0])->Set(128, 128, 128, 128);
        ((RadioColor *)&line->colors[1])->Set(128, 128, 128, 0);
    }
}

void func_002FD3F8(CWsmkMan *man, s32 mode) {
    func_002FCFB8(man, WaterVector(EffectParamObj.waterPos), WaterVector(EffectParamObj.waterDirec));
}

s32 func_002FD450(CWsmkMan *man) {
    return 256;
}

CLine *func_002FD458(CWsmkMan *man, s32 index) {
    return &man->lines[index];
}

extern DerivedTypeInfo D_6657F8;
TypeInfo *func_002EDC80();
extern DerivedTypeInfo D_665958;
extern const char D_3F2E38[]; // "8CWsmkMan"

TypeInfo *func_002FD470() {
    if (!D_665958.name) {
        func_002EDC80();
        __rtti_si(&D_665958, D_3F2E38, &D_6657F8);
    }
    return &D_665958;
}

extern DerivedTypeInfo D_665968;

TypeInfo *func_002FD4C0() {
    if (!D_665968.name) {
        func_002EDD98();
        __rtti_si(&D_665968, "6CWline", &D_3FC8D8);
    }
    return &D_665968;
}

}

extern "C" void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

extern "C" void func_002FD510(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    sceVu0CopyVector(dst, src);
}
