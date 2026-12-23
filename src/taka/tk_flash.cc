#include "tk_effects.h"
#include "tk_gif.h"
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

void func_002ECA50(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
