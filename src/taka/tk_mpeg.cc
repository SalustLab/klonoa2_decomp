#include "tk_gif.h"

extern "C" {

GifAD *func_002FEF30(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002FEFC8(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002FF060(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002FF0F8(GifPacket *packet) {
    return packet->Add(SCE_GS_BITBLTBUF);
}

GifAD *func_002FF190(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXPOS);
}

GifAD *func_002FF228(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXREG);
}

GifAD *func_002FF2C0(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXDIR);
}

GifAD *func_002FF358(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002FF3F0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002FF488(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002FF520(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

}
