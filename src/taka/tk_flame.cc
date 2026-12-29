#include "tk_rtti.h"
#include "tk_effects.h"
#include "gbl.h"
#include "sdk/ee_qword.h"
#include "taka_spr.h"

extern s32 D_3FC110;

struct FlamePoint {
    s32 x, y, z, w;

    FlamePoint() {}

    void Set(s32 x, s32 y, s32 z, s32 w) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = w;
    }
};

struct FlameVec {
    f32 x, y, z, w;

    void Zero() {
        x = 0;
        y = 0;
        z = 0;
        w = 1;
    }
} __attribute__((aligned(16)));

extern "C" {

s32 rand();
void func_002F10E0(CPart *part, GifPacket *packet, const FlamePoint &p0, const FlamePoint &p1);
s32 func_002F2C10(CPartMan *man);
void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F1C48(CPartMan *man, s32 tick);
void func_002EC1D0(CFlameMan *man);

s32 func_002EC0B8(CFlamePart *part, s32 tick) {
    if (!tick) {
        return 1;
    }
    part->age += tick;
    if (part->life && part->age >= part->life) {
        part->active = 0;
    }
    part->z = GameGbl.cam.posi[2];
    return 1;
}

void func_002EC100(CFlamePart *part, GifPacket *packet, sceVu0FMATRIX matrix) {
    // The draw at 0x002F1880 projects into the same two corners at sp+0x40/50
    // using a matrix at sp+0. Flame supplies the screen coordinates directly.
    sceVu0FMATRIX projection;
    FlamePoint corners[2];
    corners[0].Set(0x60C0, 0x7040, 0, 1);
    corners[1].Set(0x9F40, 0x8FC0, 0, 1);
    func_002F10E0(part, packet, corners[0], corners[1]);
}

void func_002EC180(CFlameMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->unk804 = 0;
    for (s32 i = 0; i < 2; i++) {
        func_002EC1D0(man);
    }
}

struct FlameEmitter {
    void Setup(CPart *part, FlameVec pos, s32 mode, u16 type, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, &pos);
        part->unk30 = size;
        part->unk03[1] = type;
        part->age = 0;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = mode;
        *(f32 *)part->unk1C = 1.0f;
    }

    CPart *Emit(CPartMan *man, FlameVec point, u16 type, f32 size) {
        s32 i = func_002F2C10(man);
        if (i != -1) {
            CPart *part = man->GetPart(i);
            Setup(part, point, man->unk804, type, size);
            return man->GetPart(i);
        }
        return NULL;
    }
};

void func_002EC1D0(CFlameMan *man) {
    FlameVec origin;
    origin.Zero();
    CPart *part = FlameEmitter().Emit(man, origin, 2, 320.0f);
    if (part) {
        u8 r = man->timing->unk00[0] - rand() % (2 * man->timing->unk10) + man->timing->unk10;
        u8 g = man->timing->unk00[1] - rand() % (2 * man->timing->unk10) + man->timing->unk10;
        u8 b = man->timing->unk00[2];
        u8 a = man->timing->life - rand() % (2 * man->timing->unk10) + man->timing->unk10;
        ((SpriteColor *)((u8 *)part + 0x20))->Set(r, g, b, a);
        part->life = 0;
    }
}

s32 func_002EC3C0(CFlameMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = 0;
    func_002F1C48(man, tick);
    return 1;
}

s32 func_002EC3E8(CFlameMan *man) {
    return 2;
}

CPart *func_002EC3F0(CFlameMan *man, s32 index) {
    return &man->parts[index];
}

extern DerivedTypeInfo D_6657D8;

TypeInfo *func_002EC400() {
    if (!D_6657D8.name) {
        func_002F2E00();
        __rtti_si(&D_6657D8, "9CFlameMan", &D_665838);
    }
    return &D_6657D8;
}

extern DerivedTypeInfo D_6657C8;

TypeInfo *func_002EC450() {
    if (!D_6657C8.name) {
        func_002F2F60();
        __rtti_si(&D_6657C8, "10CFlamePart", &D_3FC8E0);
    }
    return &D_6657C8;
}

}
