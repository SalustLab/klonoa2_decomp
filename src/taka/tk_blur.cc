#include "tk_rtti.h"
#include "tk_effects.h"
#include "taka_spr.h"
#include "tk_gif.h"
#include <libdma.h>

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id);

void func_002E6140(CTkEffect *effect, s32 id) {
    func_002E6860(effect, id);
    effect->timing->unk00[0] = (s32)EffectParamObj.pos[0][0];
}

GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices);
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
u32 func_002E68B8(CTkEffect *effect);
void func_002E6938(CTkEffect *effect);

static inline u64 BlurTex0(u32 base, u32 width, u32 psm, u32 tw, u32 th, u32 tcc, u32 tfx,
                           u32 cbp, u32 cpsm, u32 csm, u32 csa, u32 cld) {
    return SCE_GS_SET_TEX0(base, width, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld);
}

// At 0x002E638C the packet closes the GIF tag via +0x10, then writes
// the DMA tag to the first quadword through the pointer at +0x0C.
struct BlurPacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;
};

static inline void BeginPacket(BlurPacket *packet) {
    packet->base = (GifAD *)0x70000000;
    packet->size = 0;
    packet->pos = 1;
    packet->dma = (u64 *)packet->base;
    packet->tagAddr = 0;
    packet->loops = 0;
}

static inline void EndPacket(BlurPacket *packet, s32 flags) {
    if (packet->tagAddr) {
        u64 loops = packet->loops;
        *(u64 *)packet->tagAddr = packet->value | (loops | flags);
        packet->tagAddr = 0;
    }
    *packet->dma = (u32)(packet->size | 0x70000000);
}

struct BlurSprite {
    SpriteColor color;
    TakaSprUV uv0;
    u32 pad0;
    SpriteXYZ xyz0;
    TakaSprUV uv1;
    u32 pad1;
    SpriteXYZ xyz1;
};

void func_002E6178(CBlur *effect) {
    s32 alpha = effect->timing->unk00[0];
    sceGsSyncPath(0, 0);
    BeginPacket((BlurPacket *)&effect->packet);
    func_002E6420(&effect->packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 2, 0, 1, 0);
    ((SpriteAlpha *)func_002E64B8(&effect->packet))->Set(0, 1, 2, 1, alpha);
    GifAD *tex = func_002E6550(&effect->packet);
    tex->data = BlurTex0(func_002E68B8(effect), 10, 0, 10, 10, 0, 0, 0, 0, 0, 0, 0);
    func_002E65E8(&effect->packet)->data = 0x61;
    BlurSprite *v = (BlurSprite *)func_002E3CB0(&effect->packet, 0x40, 2);
    v->xyz0.Set(0x6C30, 0x7900, 0);
    v->xyz1.Set(0x9430, 0x8700, 0);
    v->uv0.Set(0, 0x20);
    v->uv1.Set(0x27F0, 0xDF0);
    v->color.Set(128, 128, 128, alpha);
    v[1].xyz1.Set(0x6BE0, 0x7910, 0);
    v[1].xyz0.Set(0x93C0, 0x8710, 0);
    v[1].uv1.Set(0, 8);
    v[1].uv0.Set(0x27F0, 0xDF8);
    v[1].color.Set(128, 128, 128, alpha);
    func_002E6938(effect);
    EndPacket((BlurPacket *)&effect->packet, 0x8000);
    func_002E4488(&effect->packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
}

GifAD *func_002E6420(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002E64B8(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002E6550(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002E65E8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002E6680(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002E6718(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

extern DerivedTypeInfo D_665778;

TypeInfo *func_002E67D8() {
    if (!D_665778.name) {
        func_002E74F8();
        __rtti_si(&D_665778, "5CBlur", &D_3FC8D0);
    }
    return &D_665778;
}

void func_002E6828(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
