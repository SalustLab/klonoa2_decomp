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

CPp2601Man::CPp2601Man() {
    unk800 = 8;
}

extern "C" void func_002F43B8(CPp2601Man *man, sceVu0FVECTOR pos) {
    man->params->unk00[0] = EffectParamObj.pos[0][0];
    man->params->unk00[1] = EffectParamObj.pos[0][1];
    man->params->unk00[2] = EffectParamObj.pos[0][2];

    s32 dx = man->rng.rand() % (man->timing->unk00[0] * 2) - man->timing->unk00[0];
    s32 gridX = (s32)(man->params->unk00[0] + dx);
    s32 radius = man->timing->unk00[0];
    s32 extent = (s32)sqrtf(radius * radius - dx * dx);
    f32 x = gridX;

    if (extent <= 0) {
        extent = 1;
    }
    s32 z = (s32)man->params->unk00[2] + (man->rng.rand() % extent) * 2 - extent;
    f32 y = man->params->unk00[1] - man->rng.rand() % man->timing->unk00[1];

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    pos[3] = 1.0f;
}

extern "C" void func_002F4570(CPp2601Man *man, sceVu0FVECTOR dest, sceVu0FVECTOR src, s32 spread) {
    ee_copy_qword_t6(dest, src);
    if (spread > 0) {
        dest[0] = dest[0] + man->rng.rand() % (2 * spread) - spread;
        f32 &y = dest[1];
        y = y + man->rng.rand() % (2 * spread) - spread;
        f32 &z = dest[2];
        z = z + man->rng.rand() % (2 * spread) - spread;
    }
}

struct PpPosition {
    sceVu0FVECTOR vec;
};

struct PpEmitter {
    void Start(CPart *part, PpPosition p, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, p.vec);
        part->unk30 = size;
        part->unk03[1] = mode;
        part->age = 0;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = flags;
        *(f32 *)part->unk1C = 1.0f;
    }

    CPart *Emit(CPartMan *man, PpPosition point, u16 mode, f32 size) {
        s32 i = func_002F2C10(man);
        if (i != -1) {
            CPart *part = man->GetPart(i);
            Start(part, point, man->unk804, mode, size);
            return man->GetPart(i);
        }
        return 0;
    }
};

extern "C" void func_002F46E0(CPp2601Man *man, s32 id) {
    func_002F1BD0(man, id);
    for (s32 i = 0; i < man->GetCount(); i++) {
        if (man->GetPart(i)->active) {
            man->GetPart(i)->active = 0;
        }
    }
    for (s32 i = 0; i < 32; i++) {
        struct Spawn {
            PpEmitter emitter;
            sceVu0FVECTOR origin;
            PpPosition point;
        } spawn;

        func_002F43B8(man, spawn.origin);
        for (s32 j = 0; j < 6; j++) {
            func_002F4570(man, spawn.point.vec, spawn.origin, man->timing->unk18[0]);
            CPart *part = spawn.emitter.Emit(man, spawn.point, 2, man->params->radius);
            if (part) {
                part->life = 0;
                RadioColor *color = (RadioColor *)((u8 *)part + 0x20);
                color->Set(man->timing->unk00[2], man->timing->life, man->timing->unk10, man->timing->delay);
                f32 v = (man->rng.rand() % man->timing->unk18[1] + man->timing->unk18[2]) * -0.00001f;
                f32 *vel = (f32 *)((u8 *)part + 0x40);
                vel[0] = 0;
                vel[1] = v;
                vel[2] = 0;
                vel[3] = 1;
            }
        }
    }
}

extern "C" s32 func_002F49A0(CPp2601Man *man, s32 tick) {
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 4.0f);
    if (!tick) {
        return 1;
    }

    func_002F1C48(man, tick);
    for (s32 t = 0; t < tick; t++) {
        s32 i = 0;
        do {
            CPp2601Part *part = &man->parts[i];
            f32 *p = (f32 *)((u8 *)part + 0x10);
            f32 *v = (f32 *)((u8 *)part + 0x40);
            ee_accum_xyz(p, v);
            ++i;
            if (i >= 192) {
                break;
            }
        } while (1);
    }
    return 1;
}

extern "C" s32 func_002F4A50(CPp2601Man *man) {
    return 192;
}

extern "C" CPart *func_002F4A58(CPp2601Man *man, s32 index) {
    return &man->parts[index];
}

extern "C" {

extern DerivedTypeInfo D_665868;

TypeInfo *func_002F4A70() {
    if (!D_665868.name) {
        func_002F2E00();
        __rtti_si(&D_665868, "10CPp2601Man", &D_665838);
    }
    return &D_665868;
}

extern DerivedTypeInfo D_665788;

TypeInfo *func_002F4AC0() {
    if (!D_665788.name) {
        func_002F2F60();
        __rtti_si(&D_665788, "11CPp2601Part", &D_3FC8E0);
    }
    return &D_665788;
}

}
