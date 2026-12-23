#include "tk_tkeffect.h"
#include "tk_gif.h"
#include <libdma.h>

extern "C" {

void func_002E6860(CTkEffect *effect, s32 id);

void func_002E6140(CTkEffect *effect, s32 id) {
    func_002E6860(effect, id);
    effect->timing->unk00[0] = (s32)EffectParamObj.pos[0][0];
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

void func_002E6828(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
