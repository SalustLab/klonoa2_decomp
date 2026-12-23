#include "tk_effects.h"
#include "tk_gif.h"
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

void func_002F6110(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
