#include "tk_rtti.h"
extern "C" {
#include <libvu0.h>
}
#include "tk_effects.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "gbl.h"

extern s32 D_3FC110;
extern s32 D_3FC148;

extern "C" {

void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F1C48(CPartMan *man, s32 tick);
s32 func_002F2C10(CPartMan *man);
s32 rand();

struct SmokePoint : SmokeVector {
    SmokePoint(sceVu0FVECTOR src) : SmokeVector(src) {}
    f32 &operator[](s32 i) { return vec[i]; }
};

struct SmokeEmitter {
    void Start(CPart *part, SmokeVector pos, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, pos.vec);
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
        return NULL;
    }
};

s32 func_002F6148(CSmokePart *part, s32 tick) {
    if (!tick) {
        return 1;
    }
    part->age += tick;
    if (part->life && part->age >= part->life) {
        part->active = 0;
    }
    f32 growth = 1.2f;
    part->unk30 += growth;
    part->alpha = D_3FC148 * (part->life - part->age) / part->life;
    // Retail falls through with life - age still in $v0.
}

void func_002F61B8(CSmokeMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->unk804 = man->timing->life;
}

void func_002F61E8(CSmokeMan *man, SmokePoint pos, SmokePoint dir) {
    pos[3] = 1.0f;
    dir[3] = 1.0f;
    sceVu0ScaleVector(dir.vec, dir.vec, -1.0f);
    ee_normalize(dir.vec, dir.vec);

    pos[1] -= man->params->unk00[1];
    pos[0] += (rand() % (man->timing->unk00[1] * 2) - man->timing->unk00[1]) / 100.0f;
    pos[2] += (rand() % (man->timing->unk00[1] * 2) - man->timing->unk00[1]) / 100.0f;
    pos[0] += dir[0] * 42.0f;
    pos[1] += dir[1] * 42.0f;
    pos[2] += dir[2] * 42.0f;
    dir[0] += (rand() % 80 - 40) / 100.0f;
    dir[2] += (rand() % 80 - 40) / 100.0f;

    CPart *part = SmokeEmitter().Emit(man, pos, 3, man->params->unk00[0]);
    if (part) {
        ee_copy_qword_t6((u8 *)part + 0x40, dir.vec);
        RadioColor *color = (RadioColor *)((u8 *)part + 0x20);
        color->Set(255, 255, 255, 64);
        part->life = man->timing->unk00[0];
    }
}

s32 func_002F6510(CSmokeMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 16.0f);
    D_3FC148 = man->timing->unk10;
    func_002F1C48(man, tick);
    return 1;
}

void func_002F6568(CSmokeMan *man, s32 mode) {
    func_002F61E8(man, SmokePoint(EffectParamObj.waterPos), SmokePoint(EffectParamObj.waterDirec));
}

s32 func_002F65C0(CSmokeMan *man) {
    return 64;
}

CPart *func_002F65C8(CSmokeMan *man, s32 index) {
    return &man->parts[index];
}

extern DerivedTypeInfo D_6658B8;

TypeInfo *func_002F65E0() {
    if (!D_6658B8.name) {
        func_002F2E00();
        __rtti_si(&D_6658B8, "9CSmokeMan", &D_665838);
    }
    return &D_6658B8;
}

extern DerivedTypeInfo D_6658C8;

TypeInfo *func_002F6630() {
    if (!D_6658C8.name) {
        func_002F2F60();
        __rtti_si(&D_6658C8, "10CSmokePart", &D_3FC8E0);
    }
    return &D_6658C8;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002F6680(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}
