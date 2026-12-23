#include "tk_effect_pool.h"
#include "tk_gif.h"

extern "C" {

GifAD *func_002E6B28(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002E6BC0(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002E6C58(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002E6CF0(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002E6D88(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002E6E20(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002E6EB8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002E6F50(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002E6FE8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

void func_002E70A8(CEffect *effect, s32 mode) {
}

void func_002E70B0(CEffect *effect) {
}

s32 func_002E70B8(CEffect *effect, s32 tick) {
    s32 age = effect->age + tick;
    effect->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    return 1;
}

s32 func_002E70E0(CEffect *effect) {
    return effect->age;
}

s32 func_002E70E8(CEffect *effect) {
    return effect->type;
}

u32 func_002E70F0(CEffect *effect) {
    return ((u32)effect->subId << 16) | effect->id;
}

u16 func_002E7108(CEffect *effect) {
    return effect->subId;
}

void func_002E7110(CEffect *effect, u16 subId) {
    effect->subId = subId;
}

u16 func_002E7118(CEffect *effect) {
    return effect->id;
}

void func_002E7120(CEffect *effect, u16 id) {
    effect->id = id;
}

void func_002E7128(void *ptr) {
    D_3C0620.Free(ptr);
}

void *func_002E73C0(u32 bytes) {
    if (D_3C0620.reserved) {
        void *ptr = D_3C0620.reserved;
        D_3C0620.reserved = NULL;
        return ptr;
    }
    bytes = (bytes + 2047) / 2048;
    return D_3C0620.Alloc(bytes);
}

}
