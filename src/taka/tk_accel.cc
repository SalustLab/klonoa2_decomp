#include "tk_partman.h"

struct AccelVector {
    f32 x, y, z, w;

    void Set(f32 x, f32 y, f32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
        w = 1.0f;
    }
};

struct AccelColor {
    u8 r, g, b, a;
    f32 q;

    void Set(u8 r, u8 g, u8 b, u8 a) {
        this->r = r;
        this->g = g;
        this->b = b;
        this->a = a;
        q = 0.0f;
    }
};

struct CAccelPart : CPart {
    AccelVector velocity __attribute__((aligned(16)));
    AccelVector accel;
    AccelVector scale;
    AccelColor colors[4];

    virtual s32 Execute(s32 tick);
};

struct CAccelMan : CPartMan {
    CAccelPart parts[64] __attribute__((aligned(16)));
    s32 life;
    f32 size;
    AccelColor colors[4];
    AccelVector velocity __attribute__((aligned(16)));
    AccelVector accel;
    AccelVector scale;
    s32 emitting;

    CAccelMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

CAccelMan::CAccelMan() {
    emitting = 1;
    unk800 = 8;
}

extern "C" {

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);
void func_002F1BD0(CPartMan *man, s32 id);

void func_002E5300(CAccelMan *man, s32 id) {
    func_002F1BD0(man, id);
    man->size = man->params->unk00[0];
    man->velocity.Set(0.0f, 0.0f, 0.0f);
    man->accel.Set(0.0f, 0.0f, 0.0f);
    man->scale.Set(1.0f, 1.0f, 1.0f);
    man->life = 12;
    man->colors[0].Set(man->timing->unk00[0], man->timing->unk00[1],
                       man->timing->unk00[2], man->timing->life);
    man->colors[1].Set(man->timing->unk10, man->timing->delay,
                       man->timing->unk18[0], man->timing->unk18[1]);
    man->colors[2].Set(man->timing->unk18[2], man->timing->unk18[3],
                       man->timing->unk18[4], man->timing->unk18[5]);
    man->colors[3].Set(man->timing->unk18[6], man->timing->unk18[7],
                       man->timing->unk18[8], man->timing->unk18[9]);
    man->emitting = 1;
}

s32 func_002E5690(CAccelMan *man) {
    return 64;
}

CPart *func_002E5698(CAccelMan *man, s32 index) {
    return &man->parts[index];
}

void func_002E56B0(CAccelMan *man) {
    man->emitting = 0;
}

void func_002E5758(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}
