#include "tk_effects.h"

extern "C" {

s32 func_002EE138(CMirror *effect, s32 tick) {
    if (!tick) {
        return 1;
    }
    if (!effect->active) {
        return 0;
    }
    effect->frame += tick * 3;
    if (effect->frame > effect->width - 42) {
        effect->active = 0;
        effect->frame = 0;
    }
    return 1;
}


GifAD *func_002EEB08(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EEBA0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EEC38(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EECD0(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002EED68(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002EEE00(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002EEE98(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EEF30(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

GifAD *func_002EEFF0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x4;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

void func_002EF130(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
