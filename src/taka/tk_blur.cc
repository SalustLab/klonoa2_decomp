#include "tk_gif.h"

extern "C" {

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

}
