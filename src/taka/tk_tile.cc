#include "tk_rtti.h"
#include "tk_effects.h"
#include "tk_gif.h"
#include "taka_spr.h"
#include <libdma.h>

extern "C" {

void func_002E4488(GifPacket *, sceDmaChan *);
GifAD *func_002E6420(GifPacket *);
GifAD *func_002E64B8(GifPacket *);
void func_002E6938(CTkEffect *);
GifAD *func_002EBC20(GifPacket *, u16, s32);

struct TileRect {
    SpriteColor color;
    SpriteXYZ xyz0, xyz1;
};

struct TilePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u64 *tag;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(TilePacket *packet) {
    packet->base = (GifAD *)0x70000000;
    packet->size = 0;
    packet->dma = (u64 *)packet->base;
    packet->loops = 0;
    packet->pos = 1;
    packet->tag = NULL;
}

static inline void EndPacket(TilePacket *packet, s32 flags) {
    if (packet->tag) {
        u64 loops = packet->loops;
        *packet->tag = packet->value | (loops | flags);
        packet->tag = NULL;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

void func_002F8480(CTile *effect) {
    sceGsSyncPath(0, 0);
    f32 amount = effect->age * effect->params->unk00[0];
    s32 alpha = amount;
    if (amount > 128.0f) {
        alpha = 128;
    }
    BeginPacket((TilePacket *)&effect->packet);
    if (!effect->timing->unk00[1]) {
        ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 2, 0, 1, 0);
    } else {
        ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(1, 2, 0, 1, 0);
    }
    if (!effect->timing->unk00[0]) {
        func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    }
    TileRect *rect = (TileRect *)func_002EBC20(&effect->packet, 0x40, 1);
    rect->color.Set(255, 255, 255, alpha);
    rect->xyz0.Set(0x6C00, 0x7900, effect->timing->unk00[0]);
    rect->xyz1.Set(0x9400, 0x8700, effect->timing->unk00[0]);
    func_002E6938(effect);
    EndPacket((TilePacket *)&effect->packet, 0x8000);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002F8690(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002F8728(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F87C0(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F8858(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

extern DerivedTypeInfo D_6658F8;

TypeInfo *func_002F8918() {
    if (!D_6658F8.name) {
        func_002E74F8();
        __rtti_si(&D_6658F8, "5CTile", &D_3FC8D0);
    }
    return &D_6658F8;
}

void func_002F8968(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
