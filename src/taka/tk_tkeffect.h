#ifndef TK_TKEFFECT_H
#define TK_TKEFFECT_H

#include "tk_effect_pool.h"
#include "tk_gif.h"
#include "okanoyo/randmt.h"

struct EffectTiming {
    s32 unk00[3];
    s32 life;
    s32 unk10;
    s32 delay;
    s32 unk18[18];
};

struct EffectParams {
    f32 unk00[3];
    f32 radius;
    f32 amplitude;
    f32 wavelength;
    f32 speed;
    f32 halfWidth;
    f32 halfHeight;
    f32 falloff;
    f32 unk28;
    f32 unk2C;
};

extern "C" void func_002E5758(sceVu0FVECTOR dest, sceVu0FVECTOR src);

struct SmokeVector {
    sceVu0FVECTOR vec;

    SmokeVector(sceVu0FVECTOR src) {
        func_002E5758(vec, src);
    }
};

struct EffectFrame {
    u16 base;
    u8 width;
    u8 psm;
    u32 mask;

    void Set(u16 page) {
        base = page;
        width = 10;
        psm = 0;
        mask = 0;
    }
};

class CEffect {
public:
    s32 type;
    u8 unk04[4];
    GifPacket packet;
    EffectTiming *timing;
    EffectParams *params;
    s32 age;
    u16 id;
    u16 subId;

    void SetId(u16 value) { id = value; }
    void SetSubId(u16 value) { subId = value; }
};

struct CTkEffect : CEffect {
    randMT rng;

    static void *operator new(unsigned int bytes) {
        void *ptr;
        if (D_3C0620.reserved) {
            ptr = D_3C0620.TakeReserved();
        } else {
            ptr = D_3C0620.Alloc((bytes + 2047) / 2048);
        }
        return ptr;
    }

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual void SetParam(s32 mode);
};

#endif
