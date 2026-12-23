#include "tk_gif.h"

#include <libvu0.h>
#include <libdma.h>
#include <eekernel.h>

extern "C" {

s32 rand();

struct TakaGenkiRing;
void func_002E0EF8(TakaGenkiRing *spr, GifPacket *packet, f32 height);
void func_002E1480(TakaGenkiRing *spr, GifPacket *packet, f32 top, f32 bottom);

void func_002E19D0(TakaGenkiRing *spr, GifPacket *packet) {
    func_002E0EF8(spr, packet, 0.0f);
    func_002E0EF8(spr, packet, -15.0f);
    func_002E1480(spr, packet, 0.0f, -15.0f);
}

static inline void ResetPoint(sceVu0FVECTOR p) {
    p[0] = 0.0f;
    p[1] = 0.0f;
    p[2] = 0.0f;
    p[3] = 1.0f;
}

struct SpriteColor {
    u8 r, g, b, a;
    f32 q;
};

struct SpriteAlpha {
    u32 mode;
    u32 fix;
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

struct TakaBachi2 {
    u8 unk00[0x10];
    SpriteAlpha alpha;
    u64 test;
    SpriteColor colors[2];
    u8 unk30[0x20];
    sceVu0FVECTOR direction;
    sceVu0FVECTOR points[12];
};

void func_002E1E88(TakaBachi2 *spr) {
    ResetPoint(spr->points[0]);

    sceVu0FVECTOR *p = spr->points;
    for (s32 i = 0; i < 11; i++, p++) {
        p[1][0] = p[0][0] + (rand() % 1000) / 100.0f - 5.0f;
        p[1][1] = p[0][1] + (rand() % 1000) / 100.0f - 5.0f;
        p[1][2] = p[0][2] - (rand() % 200) / 100.0f - 3.0f;
    }
}

GifAD *func_002E3920(GifPacket *packet);
GifAD *func_002E39B8(GifPacket *packet);
GifAD *func_002E3A50(GifPacket *packet);
GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);

// Retail 0x002E2164 passes the destination, matrix, input vector and mode.
void sceVu0RotTransPers(sceVu0IVECTOR dst, sceVu0FMATRIX m, sceVu0FVECTOR src, s32 mode);

static inline void EndPacket(GifPacket *packet, s32 flags) {
    if (packet->tag) {
        u64 loops = packet->loops;
        packet->tag->data = packet->value | (loops | flags);
        packet->tag = 0;
    }
    *(u64 *)packet->unkC = (u32)(packet->size | 0x70000000);
}

void func_002E20A8(TakaBachi2 *spr, GifPacket *packet, sceVu0FVECTOR *points, sceVu0FMATRIX m) {
    packet->size = 0;
    packet->pos = 1;
    packet->unkC = (s32)packet->base;
    packet->tag = 0;
    packet->loops = 0;
    func_002E3920(packet)->data = SCE_GS_SET_ZBUF_2(0x8C, 0xA, 1);
    func_002E39B8(packet)->data = spr->test;
    *(SpriteAlpha *)func_002E3A50(packet) = spr->alpha;
    SpriteVertex *v = (SpriteVertex *)func_002E3F78(packet, 0x240, 24);
    for (s32 i = 0; i < 24; i++, points++, v++) {
        sceVu0IVECTOR pos;
        sceVu0RotTransPers(pos, m, *points, 1);
        v->color = spr->colors[i & 1];
        v->xyz.Set(pos[0], pos[1], pos[2]);
    }
    EndPacket(packet, 0x8000);
    FlushCache(0);
    func_002E4488(packet, sceDmaGetChan(SCE_DMA_GIF));
    sceGsSyncPath(0, 0);
}

struct TakaBarrier {
    u8 unk00[0x120];
    f32 radius;
    f32 angle;
};

f32 _sin(f32 angle);
f32 _cos(f32 angle);
void func_002E3340(TakaBarrier *spr, GifPacket *packet, f32 r0, f32 r1, f32 y0, f32 y1, f32 a0, f32 a1);

void func_002E3740(TakaBarrier *spr, GifPacket *packet) {
    if (spr->angle == 0.0f) {
        return;
    }

    for (s32 i = 0; i < 16; i++) {
        f32 a0 = i * 3.14159274f / 16.0f;
        f32 y0 = spr->radius * _cos(a0);
        f32 r0 = spr->radius * _sin(a0);
        f32 a1, y1, r1;
        if (i == 15) {
            y1 = -spr->radius;
            a1 = 3.14159274f;
            r1 = 0.0f;
        } else {
            a1 = (i + 1) * 3.14159274f / 16.0f;
            y1 = spr->radius * _cos(a1);
            r1 = spr->radius * _sin(a1);
        }
        func_002E3340(spr, packet, r0, r1, y0, y1, a0, a1);
    }
}

GifAD *func_002E3888(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002E3920(GifPacket *packet) {
    return packet->Add(SCE_GS_ZBUF_2);
}

GifAD *func_002E39B8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_2);
}

GifAD *func_002E3A50(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_2);
}

GifAD *func_002E3AE8(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_2);
}

GifAD *func_002E3B80(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_2);
}

GifAD *func_002E3C18(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002E3D70(GifPacket *packet) {
    return packet->Add(SCE_GS_RGBAQ);
}

GifAD *func_002E3E08(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<32, 0x2000000000008000UL, 0x53>(vertices);
}

GifAD *func_002E3EC0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x4;
    return packet->Begin<32, 0x2000000000008000UL, 0x51>(vertices);
}

GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0xC;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

}
