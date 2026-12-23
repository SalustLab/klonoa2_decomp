#include "tk_gif.h"

extern "C" {

GifAD *func_002E3888(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002E3920(GifPacket *packet) {
    return packet->Add(SCE_GS_ZBUF_2);
}

GifAD *func_002E39B8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_2);
}

GifAD *func_002E3A50(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_2);
}

GifAD *func_002E3AE8(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_2);
}

GifAD *func_002E3B80(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_2);
}

GifAD *func_002E3C18(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002E3CB0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002E3D70(GifPacket *packet) {
    return packet->Add(SCE_GS_RGBAQ);
}

GifAD *func_002E3E08(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<32, 0x2000000000008000UL, 0x53>(vertices);
}

GifAD *func_002E3EC0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x4;
    return packet->Begin<32, 0x2000000000008000UL, 0x51>(vertices);
}

GifAD *func_002E3F78(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0xC;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

}
