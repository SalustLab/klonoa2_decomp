#ifndef TK_TKEFFECT_H
#define TK_TKEFFECT_H

#include "tk_effect.h"
#include "okanoyo/randmt.h"

struct CTkEffect {
    s32 id;
    u8 unk04[0x2C];
    struct {
        u8 unk00[12];
        s32 life;
        u8 unk10[4];
        s32 delay;
    } *timing;
    struct {
        u8 unk00[12];
        f32 radius;
        f32 amplitude;
        f32 wavelength;
        f32 speed;
        u8 unk1C[8];
        f32 falloff;
    } *params;
    s32 age;
    u8 unk3C[4];
    randMT rng;

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual void SetParam(s32 mode);
};

#endif
