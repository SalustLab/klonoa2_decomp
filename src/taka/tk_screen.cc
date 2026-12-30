#include "tk_rtti.h"
#include "tk_effects.h"
#include "tk_gif.h"
#include "taka_spr.h"
#include <libdma.h>

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id);

void func_002F5B30(CScreen *effect, s32 id) {
    func_002E6860(effect, id);
}

s32 func_002F5B38(CScreen *effect, s32 tick) {
    if (!tick) {
        return 1;
    }
    s32 age = effect->age + tick;
    effect->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    s32 *params = (s32 *)effect->timing;
    s32 cycle = params[0] + params[1] + params[2];
    s32 frame = effect->age % (cycle * 2);
    s32 index = 3;
    if (frame >= cycle) {
        frame -= cycle;
        index = 7;
    }
    if (frame < params[2]) {
        effect->r = effect->g = effect->b = effect->a = 0;
        return 1;
    }
    frame -= params[2];
    if (frame < params[0]) {
        effect->r = params[index] * frame / params[0];
        effect->g = params[index + 1] * frame / params[0];
        effect->b = params[index + 2] * frame / params[0];
        effect->a = params[index + 3] * frame / params[0];
    } else {
        frame -= params[0];
        frame = params[1] - frame;
        effect->r = params[index] * frame / params[1];
        effect->g = params[index + 1] * frame / params[1];
        effect->b = params[index + 2] * frame / params[1];
        effect->a = params[index + 3] * frame / params[1];
    }
    return 1;
}

void func_002E4488(GifPacket *, sceDmaChan *);
GifAD *func_002E6420(GifPacket *);
GifAD *func_002E64B8(GifPacket *);
void func_002E6938(CTkEffect *);
GifAD *func_002EBC20(GifPacket *, u16, s32);

struct ScreenRect {
    SpriteColor color;
    SpriteXYZ xyz0, xyz1;
};

struct ScreenPacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(ScreenPacket *packet) {
    packet->base = (GifAD *)0x70000000;
    packet->size = 0;
    packet->dma = (u64 *)packet->base;
    packet->tagAddr = 0;
    packet->loops = 0;
    packet->pos = 1;
}

static inline void EndPacket(ScreenPacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

void func_002F5CB0(CScreen *effect) {
    sceGsSyncPath(0, 0);
    BeginPacket((ScreenPacket *)&effect->packet);
    func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 2, 0, 1, 0);
    ScreenRect *rect = (ScreenRect *)func_002EBC20(&effect->packet, 0x40, 1);
    rect->color.Set(effect->r, effect->g, effect->b, effect->a);
    rect->xyz0.Set(0x6C00, 0x7900, 0);
    rect->xyz1.Set(0x9400, 0x8700, 0);
    func_002E6938(effect);
    EndPacket((ScreenPacket *)&effect->packet, 0x8000);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002F5E38(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F5ED0(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002F5F68(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F6000(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

extern DerivedTypeInfo D_6658A8;

TypeInfo *func_002F60C0() {
    if (!D_6658A8.name) {
        func_002E74F8();
        __rtti_si(&D_6658A8, "7CScreen", &D_3FC8D0);
    }
    return &D_6658A8;
}

void func_002F6110(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
