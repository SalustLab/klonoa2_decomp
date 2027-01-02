#include "tk_rtti.h"
#include "tk_line.h"
#include "tk_effect.h"
#include "gbl.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0_effects.h"

#pragma implementation "tk_wpole.cc"

// Keep these definitions in sync with tk_effects.h. AddEffect inlines
// construction and this TU supplies the standalone copy at 0x002FCA08.
struct CWpline : CLine {
    sceVu0FVECTOR velocity;
    f32 acceleration;

    virtual s32 Execute(s32 tick);
};

struct CWpoleMan : CLineMan {
    CWpline lines[1400] __attribute__((aligned(16)));
    sceVu0FVECTOR pos;

#pragma interface "tk_wpole.cc"
    CWpoleMan() {
        unk808 = 0;
    }

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CLine *GetLine(s32 index);
    virtual s32 GetCount();
};

#pragma interface ""

struct PoleColor {
    u8 r, g, b, a;
    f32 q;

    void Set(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
        q = 0.0f;
    }
};

extern s32 D_3FC110;
extern s32 D_3FC8B4;

extern "C" void func_002ECE88(CLineMan *man, s32 id);

struct PoleVector {
    sceVu0FVECTOR v;

    void Start(CWpline *line, PoleVector &end) {
        ee_copy_qword_t6(line->start, v);
        ee_copy_qword_t6(line->end, end.v);
        line->unk03 = 0;
        line->active = 1;
        line->start[3] = line->end[3] = 1.0f;
        line->age = 0;
    }

    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
    }
};

extern "C" void func_002FC620(CWpoleMan *man, PoleVector position, PoleVector direction);

static inline s32 UpdateLine(CLine *line, s32 tick) {
    line->age += tick;
    if (line->life && line->age >= line->life) {
        line->active = 0;
        return 0;
    }
    return 1;
}

extern "C" s32 rand();

// CWpline vtable entry at 0x003F2BA4.
extern "C" s32 func_002FC410(CWpline *line, s32 tick) {
    if (!tick) {
        return 1;
    }
    ee_copy_qword_t6(line->end, line->start);
    ee_add_xyz_vf4_noreorder(line->start, line->start, line->velocity);
    // Retail schedules the shift in the jal delay slot before rand returns.
    if (((rand() >> 16) & 127) == 1) {
        line->colors[0].a = 64;
    } else {
        line->colors[0].a = D_3FC8B4 * (line->life - line->age) / line->life;
    }
    line->velocity[1] += line->acceleration;
    return UpdateLine(line, tick);
}

// CWpoleMan vtable at 0x003F2B60, Init and Execute slots at +0xC and +0x14.
extern "C" void func_002FC4F8(CWpoleMan *man, s32 id) {
    func_002ECE88(man, id);
    SmokeVector src(EffectParamObj.pos[0]);
    f32 *pos = man->pos;
    ee_copy_qword_t6(pos, src.vec);
    pos[3] = 1.0f;
    D_3FC8B4 = man->timing->delay;
}

extern "C" s32 func_002FC558(CWpoleMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 6.0f);
    func_002ECF00(man, tick);
    if (man->unk808 < 1400) {
        PoleVector pos, dir;
        ee_copy_qword_t6(pos.v, man->pos);
        dir.Set(0.0f, 1.0f, 0.0f);
        func_002FC620(man, pos, dir);
    }
    return 1;
}

extern "C" void func_002FC620(CWpoleMan *man, PoleVector position, PoleVector direction) {
    s32 count = rand() % man->timing->unk00[0];
    position.v[1] -= 8.0f;
    for (s32 i = 0; i < count; ++i) {
        PoleVector pos, vel;
        ee_copy_qword_t6(pos.v, position.v);
        ee_copy_qword_t6_noreorder(vel.v, direction.v);
        s32 r = rand();
        s32 radius = man->timing->unk10;
        pos.v[0] += (r % (radius * 2) - radius) / 100.0f + vel.v[0] * 24.0f;
        pos.v[2] += (rand() % (man->timing->unk10 * 2) - man->timing->unk10) / 100.0f + vel.v[2] * 24.0f;
        vel.v[0] += (rand() % (man->timing->unk00[2] * 2) - man->timing->unk00[2]) / 1000.0;
        vel.v[2] += (rand() % (man->timing->unk00[2] * 2) - man->timing->unk00[2]) / 1000.0f;
        f32 speed = man->params->unk00[0] - (rand() % man->timing->life) / 100.0f;
        pos.v[1] += speed * (rand() % 1000) / 1000.0f;

        pos.Start(&man->lines[man->unk808], pos);
        man->lines[man->unk808].life = man->timing->unk00[1];
        ((PoleVector *)man->lines[man->unk808].velocity)->Set(vel.v[0], speed, vel.v[2]);
        man->lines[man->unk808].acceleration = man->params->unk00[1];
        ((PoleColor *)man->lines[man->unk808].colors)->Set(128, 128, 128, 128);
        ((PoleColor *)man->lines[man->unk808].colors)[1].Set(128, 128, 128, 0);
        if (++man->unk808 >= 1400) {
            break;
        }
    }
}

extern "C" s32 func_002FC9E8(CWpoleMan *man) {
    return 1400;
}

extern "C" CLine *func_002FC9F0(CWpoleMan *man, s32 index) {
    return &man->lines[index];
}

extern "C" {

// Retail 0x003F2B60 and 0x003F2B98 are the two vtables between the
// double at 0x003F2B58 and their type names.
extern const char D_3F2BB0[]; // "9CWpoleMan"
extern const char D_3F2BC0[]; // "7CWpline"

extern DerivedTypeInfo D_6657F8;
TypeInfo *func_002EDC80();
extern DerivedTypeInfo D_665938;

TypeInfo *func_002FCA90() {
    if (!D_665938.name) {
        func_002EDC80();
        __rtti_si(&D_665938, D_3F2BB0, &D_6657F8);
    }
    return &D_665938;
}

extern DerivedTypeInfo D_665948;

TypeInfo *func_002FCAE0() {
    if (!D_665948.name) {
        func_002EDD98();
        __rtti_si(&D_665948, D_3F2BC0, &D_3FC8D8);
    }
    return &D_665948;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002FCB30(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}
