#ifndef TAKA_SPR_H
#define TAKA_SPR_H

#include "tk_gif.h"

extern "C" {
#include <libvu0.h>
}

struct TakaSprBase {
    s32 type;
    TakaSprBase *next;

    TakaSprBase();
    virtual void Draw(GifPacket *packet) = 0;
    virtual void Release();
};

struct SpriteColor {
    u8 r, g, b, a;
    f32 q;

    void Set(u8 r, u8 g, u8 b, u8 a) {
        this->r = r;
        this->g = g;
        this->b = b;
        this->a = a;
        q = 0;
    }
};

struct SpriteAlpha {
    u32 a : 2;
    u32 b : 2;
    u32 c : 2;
    u32 d : 2;
    u32 fix;

    void Set(u32 a, u32 b, u32 c, u32 d, u32 fix) {
        this->a = a;
        this->b = b;
        this->c = c;
        this->d = d;
        this->fix = fix;
    }
};

struct SpriteXYZ {
    u16 x, y;
    u32 z;

    void Set(u16 x, u16 y, u32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
    }
};

struct SpriteVertex {
    SpriteColor color;
    SpriteXYZ xyz;
};

struct TakaBachi2 : TakaSprBase {
    s32 unkC;
    SpriteAlpha alpha;
    u64 test;
    SpriteColor colors[2];
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR direction;
    sceVu0FVECTOR points[12];

    TakaBachi2();
    virtual void Draw(GifPacket *packet);
};

struct TakaSprUV {
    u16 u, v;

    void Set(u16 u, u16 v) {
        this->u = u;
        this->v = v;
    }
};

struct SpriteQuad {
    SpriteColor color;
    struct {
        TakaSprUV uv;
        u32 pad;
        SpriteXYZ xyz;
    } vertices[2];
};

struct TakaBillSprite : TakaSprBase {
    s32 unkC;
    SpriteAlpha alpha;
    u64 test;
    u64 tex;
    SpriteColor color;
    union {
        u64 value;
        struct {
            u64 wms : 2;
            u64 wmt : 2;
        } bits;
    } clamp;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR *points;
    TakaSprUV *uv;

    TakaBillSprite();
    virtual void Draw(GifPacket *packet);
};

struct TakaBillSprite2 : TakaBillSprite {
    TakaBillSprite2();
    virtual void Draw(GifPacket *packet);
};

struct TakaElmes : TakaSprBase {
    s32 unkC;
    SpriteAlpha alpha;
    u64 test;
    SpriteColor colors[2];
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR *points;
    f32 angle;

    TakaElmes();
    virtual void Draw(GifPacket *packet);
};

struct TakaGenkiRing : TakaSprBase {
    s32 unkC;
    s32 segments;
    SpriteAlpha alpha;
    u64 test;
    u64 tex;
    SpriteColor color;
    sceVu0FVECTOR pos;
    f32 radius;
    f32 unk54;
    TakaSprUV uv[2];

    TakaGenkiRing();
    virtual void Draw(GifPacket *packet);
};

struct TakaHitBit : TakaSprBase {
    s32 unkC;
    SpriteAlpha alpha;
    u64 test;
    u64 tex;
    SpriteColor color;
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;
    f32 radius;
    f32 inner;
    TakaSprUV uv[2];

    TakaHitBit();
    virtual void Draw(GifPacket *packet);
};

struct TakaSmoke : TakaSprBase {
    s32 unkC;
    SpriteColor color;
    u64 tex[2];
    sceVu0FVECTOR scale;
    sceVu0FVECTOR pos;
    s32 width;
    s32 height;
    TakaSprUV uv[2];
    s32 phase;

    TakaSmoke();
    virtual void Draw(GifPacket *packet);
};

struct TakaBarrier : TakaSprBase {
    sceVu0FVECTOR lights[3];
    sceVu0FVECTOR colors[4];
    sceVu0FVECTOR direction;
    sceVu0FMATRIX wsm;
    sceVu0FMATRIX wvm;
    sceVu0FVECTOR pos;
    f32 radius;
    f32 angle;

    TakaBarrier();
    virtual void Draw(GifPacket *packet);
};

#endif
