#include "tk_gif.h"

extern "C" {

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

}
