#include "tk_rtti.h"
#include "tk_tkeffect.h"
#include "tk_gif.h"
#include "taka_spr.h"
#include <libdma.h>

// The vtable at 0x003F24E8 refers to the CMoveGim and CTkEffect RTTI.
struct CMoveGim : CTkEffect {
    struct {
        f32 vec[4];
        f32 &operator[](s32 index) { return vec[index]; }
    } pos[32][2];
    s32 u[32][2];
    s32 v[32][2];
    s32 alpha[32][2];
    u64 tex;
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    s32 unkF18;
    s32 unkF1C;

    virtual void Setup();
};

extern "C" {

void func_002E6860(CTkEffect *obj, s32 id);

void func_002EF168(CMoveGim *obj) {
    for (s32 i = 0; i < 32; i++) {
        obj->pos[i][0][0] = ((640 - obj->w) / 2 + (obj->w - 1) * i / 31) * 16 + 0x6C00;
        obj->pos[i][0][1] = (224 - obj->h / 2) / 2 * 16 + 0x7900;
        obj->pos[i][1][0] = ((640 - obj->w) / 2 + (obj->w - 1) * i / 31) * 16 + 0x6C00;
        obj->pos[i][1][1] = (224 + obj->h / 2) / 2 * 16 + 0x7900;
        obj->u[i][0] = (obj->x + (obj->w - 1) * i / 31) * 16 + 8;
        obj->v[i][0] = obj->y * 16 + 8;
        obj->u[i][1] = (obj->x + (obj->w - 1) * i / 31) * 16 + 8;
        obj->v[i][1] = (obj->y + obj->h - 1) * 16 + 8;
        obj->alpha[i][0] = obj->alpha[i][1] = 128;
    }
}

void func_002EF330(CMoveGim *obj, s32 id) {
    func_002E6860(obj, id);
    obj->Setup();
    obj->unkF1C = 0;
    obj->unkF18 = 0;
    func_002EF168(obj);
}

GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
u32 func_002E68F8(CTkEffect *effect);
void func_002E6938(CTkEffect *effect);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002ED6D0(GifPacket *packet);
GifAD *func_002ED768(GifPacket *packet);
GifAD *func_002ED800(GifPacket *packet);

struct MoveScissor {
    u16 x0, x1, y0, y1;

    void Set(u16 left, u16 right, u16 top, u16 bottom) {
        x0 = left;
        x1 = right;
        y0 = top;
        y1 = bottom;
    }
};

struct MoveVertex {
    SpriteColor color;
    TakaSprUV uv;
    u32 pad;
    SpriteXYZ xyz;
};

struct MovePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(MovePacket *packet) {
    packet->size = 0;
    packet->base = (GifAD *)0x70000000;
    packet->tagAddr = 0;
    packet->loops = 0;
    packet->pos = 1;
    packet->dma = (u64 *)packet->base;
}

static inline void EndPacket(MovePacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

void func_002EF378(CMoveGim *obj) {
    sceGsSyncPath(0, 0);
    sceDmaSync(sceDmaGetChan(SCE_DMA_fromSPR), 0, 0);
    BeginPacket((MovePacket *)&obj->packet);
    func_002E6420(&obj->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    func_002E65E8(&obj->packet)->data = SCE_GS_SET_TEX1_1(1, 0, 1, 1, 0, 0, 0);
    func_002E6CF0(&obj->packet)->data = 0;
    ((SpriteAlpha *)func_002E64B8(&obj->packet))->Set(0, 1, 0, 1, 0);
    func_002ED6D0(&obj->packet)->data = 0;
    func_002ED768(&obj->packet)->data = 0;
    func_002ED800(&obj->packet)->data = SCE_GS_SET_TEXA(0, 0, 255);
    EffectFrame *frame = (EffectFrame *)func_002E6B28(&obj->packet);
    frame->Set(func_002E68F8(obj));
    ((MoveScissor *)func_002E6BC0(&obj->packet))->Set(0, 639, 0, 223);
    func_002E3888(&obj->packet);
    func_002E6550(&obj->packet)->data = obj->tex;
    MoveVertex *v = (MoveVertex *)func_002E4030(&obj->packet, 0x40, 64);
    for (s32 i = 0; i < 32; i++) {
        v->xyz.x = obj->pos[i][0][0] + obj->unkF18;
        v->xyz.y = obj->pos[i][0][1] + obj->unkF1C;
        v->uv.Set(obj->u[i][0], obj->v[i][0]);
        v->color.Set(128, 128, 128, obj->alpha[i][0]);
        v++;
        v->xyz.x = obj->pos[i][1][0] + obj->unkF18;
        v->xyz.y = obj->pos[i][1][1] + obj->unkF1C;
        v->uv.Set(obj->u[i][1], obj->v[i][1]);
        v->color.Set(128, 128, 128, obj->alpha[i][1]);
        v++;
    }
    func_002E6938(obj);
    EndPacket((MovePacket *)&obj->packet, 0x8000);
    func_002E4488(&obj->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002EF698(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002EF730(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EF7C8(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002EF860(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002EF8F8(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002EF990(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002EFA28(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002EFAC0(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002EFB58(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002EFBF0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EFC88(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EFD20(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EFDB8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

extern DerivedTypeInfo D_665828;

TypeInfo *func_002EFE78() {
    if (!D_665828.name) {
        func_002E74F8();
        __rtti_si(&D_665828, "8CMoveGim", &D_3FC8D0);
    }
    return &D_665828;
}

void func_002EFEC8(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
