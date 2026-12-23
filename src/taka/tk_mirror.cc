#include "tk_gif.h"

extern "C" {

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

}
