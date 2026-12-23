#include "tk_gif.h"

extern "C" {

GifAD *func_002F9010(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F90A8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F9140(GifPacket *packet) {
    return packet->Add(0x46);
}

GifAD *func_002F91D8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F9270(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F9308(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

GifAD *func_002F93A0(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F9438(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002F94D0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002F9568(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F9600(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002F9698(GifPacket *packet) {
    return packet->Add(SCE_GS_RGBAQ);
}

GifAD *func_002F9730(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002F97C8(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<32, 0x4400000000008000UL, 0x5353>(vertices);
}

GifAD *func_002F9880(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<16, 0x2400000000008000UL, 0x55>(vertices);
}

}
