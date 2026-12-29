#include "tk_rtti.h"
#include "tk_effects.h"
#include "tk_gif.h"
#include "taka_spr.h"
#include <libdma.h>

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id);

void func_002F89A0(CTone *effect, s32 id) {
    func_002E6860(effect, id);
}

s32 func_002F89A8(CTone *effect, s32 tick) {
    s32 age = effect->age + tick;
    effect->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    return 1;
}

GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E3D70(GifPacket *packet);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
u32 func_002E68B8(CTkEffect *effect);
u32 func_002E68F8(CTkEffect *effect);
void func_002E6938(CTkEffect *effect);
GifAD *func_002E6B28(GifPacket *packet);
GifAD *func_002E6BC0(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002ED768(GifPacket *packet);
GifAD *func_002ED800(GifPacket *packet);
GifAD *func_002F8020(GifPacket *packet);
GifAD *func_002F97C8(GifPacket *packet, u16 prim, s32 vertices);
GifAD *func_002F9880(GifPacket *packet, u16 prim, s32 vertices);

struct ToneScissor {
    u16 x0, x1, y0, y1;

    void Set(u16 left, u16 right, u16 top, u16 bottom) {
        x0 = left;
        x1 = right;
        y0 = top;
        y1 = bottom;
    }
};

struct ToneSprite {
    TakaSprUV uv0;
    u32 pad0;
    SpriteXYZ xyz0;
    TakaSprUV uv1;
    u32 pad1;
    SpriteXYZ xyz1;
};

struct ToneRect {
    SpriteXYZ xyz0, xyz1;
};

static inline u64 ToneTex0(u32 base, u32 width, u32 psm, u32 tw, u32 th, u32 tcc, u32 tfx,
                           u32 cbp, u32 cpsm, u32 csm, u32 csa, u32 cld) {
    return SCE_GS_SET_TEX0(base, width, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld);
}

// At 0x002F8F74 the packet closes the GIF tag via +0x10, then writes
// the DMA tag to the first quadword through the pointer at +0x0C.
struct TonePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(TonePacket *packet) {
    packet->size = 0;
    packet->base = (GifAD *)0x70000000;
    packet->tagAddr = 0;
    packet->loops = 0;
    packet->pos = 1;
    packet->dma = (u64 *)packet->base;
}

static inline void EndPacket(TonePacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

void func_002F89D0(CTone *effect) {
    s32 alpha;
    if (effect->timing->unk10 > 0) {
        alpha = 128 - effect->age / effect->timing->unk10;
        if (alpha < effect->timing->unk00[0]) {
            alpha = effect->timing->unk00[0];
        }
    } else {
        alpha = effect->timing->unk00[0];
    }
    s32 r = effect->timing->unk00[1];
    s32 g = effect->timing->unk00[2];
    s32 b = effect->timing->life;
    GifPacket *target = &effect->packet;
    sceGsSyncPath(0, 0);
    sceDmaSync(sceDmaGetChan(SCE_DMA_fromSPR), 0, 0);
    BeginPacket((TonePacket *)&effect->packet);
    func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    func_002E65E8(&effect->packet)->data = 0;
    func_002F8020(&effect->packet)->data = 1;
    func_002ED800(&effect->packet)->data = SCE_GS_SET_TEXA(0, 0, 255);
    func_002E6CF0(&effect->packet)->data = 0;
    ((ToneScissor *)func_002E6BC0(&effect->packet))->Set(0, 639, 0, 447);
    func_002ED768(&effect->packet)->data = 0;
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 1, 0, 1, 128);
    func_002E3888(&effect->packet);
    EffectFrame *frame = (EffectFrame *)func_002E6B28(&effect->packet);
    frame->base = 180;
    frame->width = 10;
    frame->psm = 2;
    frame->mask = 0;
    GifAD *tex = func_002E6550(&effect->packet);
    tex->data = ToneTex0(func_002E68B8(effect), 10, 2, 10, 10, 1, 0, 0, 0, 0, 0, 0);
    ((SpriteColor *)func_002E3D70(&effect->packet))->Set(128, 128, 128, 128);
    ToneSprite *sprite = (ToneSprite *)func_002F97C8(&effect->packet, 0, 40);
    for (s32 x = 0; x < 640; x += 16, sprite++) {
        sprite->xyz0.Set(((x + 8) << 4) + 0x6C00, 0x7900, 0);
        sprite->xyz1.Set(((x + 16) << 4) + 0x6C00, 0x9500, 0);
        sprite->uv0.Set((x << 4) + 8, 8);
        sprite->uv1.Set(((x + 8) << 4) + 8, 0x1C08);
    }

    ((ToneScissor *)func_002E6BC0(target))->Set(0, 639, 0, 223);
    func_002E3888(target);
    EffectFrame *targetFrame = (EffectFrame *)func_002E6B28(target);
    targetFrame->Set(func_002E68F8(effect));
    ((SpriteAlpha *)func_002E64B8(target))->Set(1, 2, 0, 2, 128);
    ((SpriteColor *)func_002E3D70(target))->Set(128, 128, 128, alpha);
    s32 i;
    ToneRect *rect = (ToneRect *)func_002F9880(target, 0x40, 10);
    for (i = 0; i < 640; i += 64, rect++) {
        rect->xyz0.Set((i << 4) + 0x6C00, 0x7900, 0);
        rect->xyz1.Set(((i + 64) << 4) + 0x6C00, 0x8700, 0);
    }

    func_002E6550(target)->data = ToneTex0(180 * 32, 10, 0, 10, 10, 1, 0, 0, 0, 0, 0, 0);
    ((SpriteAlpha *)func_002E64B8(target))->Set(0, 2, 0, 1, 128);
    ((SpriteColor *)func_002E3D70(target))->Set(0, 0, 0, 128);
    sprite = (ToneSprite *)func_002F97C8(target, 0x40, 10);
    for (i = 0; i < 640; i += 64, sprite++) {
        sprite->xyz0.Set((i << 4) + 0x6C00, 0x7900, 0);
        sprite->xyz1.Set(((i + 64) << 4) + 0x6C00, 0x8700, 0);
        sprite->uv0.Set((i << 4) + 8, 8);
        sprite->uv1.Set(((i + 64) << 4) + 8, 0xE08);
    }

    ((SpriteAlpha *)func_002E64B8(target))->Set(0, 2, 1, 1, 128);
    ((SpriteColor *)func_002E3D70(target))->Set(r * (128 - alpha) >> 7, g * (128 - alpha) >> 7,
                                             b * (128 - alpha) >> 7, 128);
    rect = (ToneRect *)func_002F9880(target, 0x40, 10);
    for (i = 0; i < 640; i += 64, rect++) {
        rect->xyz0.Set((i << 4) + 0x6C00, 0x7900, 0);
        rect->xyz1.Set(((i + 64) << 4) + 0x6C00, 0x8700, 0);
    }
    ((SpriteAlpha *)func_002E64B8(target))->Set(0, 1, 0, 1, 0);
    func_002E6938(effect);
    EndPacket((TonePacket *)&effect->packet, 0x8000);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002F9010(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F90A8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F9140(GifPacket *packet) {
    return packet->Add(0x46);
}

GifAD *func_002F91D8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F9270(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F9308(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002F93A0(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F9438(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002F94D0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002F9568(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F9600(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002F9698(GifPacket *packet) {
    return packet->Add(SCE_GS_RGBAQ);
}

GifAD *func_002F9730(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F97C8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<32, 0x4400000000008000UL, 0x5353>(vertices);
}

GifAD *func_002F9880(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<16, 0x2400000000008000UL, 0x55>(vertices);
}

extern DerivedTypeInfo D_665908;

TypeInfo *func_002F9938() {
    if (!D_665908.name) {
        func_002E74F8();
        __rtti_si(&D_665908, "5CTone", &D_3FC8D0);
    }
    return &D_665908;
}

void func_002F9988(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
