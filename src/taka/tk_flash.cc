#include "tk_rtti.h"
#include "tk_effects.h"
#include "tk_gif.h"
#include "taka_spr.h"
#include <libdma.h>

extern "C" {

s32 func_002EC4A0(CFlash *effect, s32 tick) {
    if (!tick) {
        return 1;
    }
    s32 age = effect->age + tick;
    effect->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    s32 frame = effect->age;
    if (frame < effect->fadeIn) {
        effect->color.r = effect->target.r * frame / effect->fadeIn;
        effect->color.g = effect->target.g * frame / effect->fadeIn;
        effect->color.b = effect->target.b * frame / effect->fadeIn;
        effect->color.a = effect->target.a * frame / effect->fadeIn;
    } else {
        frame -= effect->fadeIn;
        if (frame < effect->hold) {
            effect->color.r = effect->target.r;
            effect->color.g = effect->target.g;
            effect->color.b = effect->target.b;
            effect->color.a = effect->target.a;
        } else {
            frame -= effect->hold;
            if (frame >= effect->fadeOut) {
                return 0;
            }
            frame = effect->fadeOut - frame;
            effect->color.r = effect->target.r * frame / effect->fadeOut;
            effect->color.g = effect->target.g * frame / effect->fadeOut;
            effect->color.b = effect->target.b * frame / effect->fadeOut;
            effect->color.a = effect->target.a * frame / effect->fadeOut;
        }
    }
    return 1;
}

GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices);
void func_002E6938(CTkEffect *effect);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);

struct FlashSprite {
    SpriteColor color;
    SpriteXYZ pos[2];
};

struct FlashPacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(FlashPacket *packet) {
    packet->base = (GifAD *)0x70000000;
    packet->size = 0;
    packet->dma = (u64 *)packet->base;
    packet->tagAddr = 0;
    packet->loops = 0;
    packet->pos = 1;
}

static inline void EndPacket(FlashPacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

void func_002EC5E8(CFlash *effect) {
    sceGsSyncPath(0, 0);
    BeginPacket((FlashPacket *)&effect->packet);
    func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 2, 0, 1, 0);
    FlashSprite *sprite = (FlashSprite *)func_002EBC20(&effect->packet, 0x40, 1);
    sprite->color = *(SpriteColor *)&effect->color;
    sprite->pos[0].Set(0x6C00, 0x7900, 0);
    sprite->pos[1].Set(0x9400, 0x8700, 0);
    func_002E6938(effect);
    EndPacket((FlashPacket *)&effect->packet, 0x8000);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002EC758(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002EC7F0(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002EC888(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EC920(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

void func_002EC9E0(CFlash *effect, s32 r, s32 g, s32 b, s32 a, s32 fadeIn, s32 hold, s32 fadeOut) {
    effect->target.r = r;
    effect->target.g = g;
    effect->target.b = b;
    effect->target.a = a;
    effect->fadeIn = fadeIn;
    effect->hold = hold;
    effect->fadeOut = fadeOut;
}

extern DerivedTypeInfo D_6657E8;

TypeInfo *func_002ECA00() {
    if (!D_6657E8.name) {
        func_002E74F8();
        __rtti_si(&D_6657E8, "6CFlash", &D_3FC8D0);
    }
    return &D_6657E8;
}

void func_002ECA50(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
