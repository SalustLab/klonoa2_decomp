#include "tk_gif.h"

extern "C" {

GifAD *func_002EBAD0(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002EBB68(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x3;
    return packet->Begin<32, 0x4400000000008000UL, 0x5551>(vertices);
}

GifAD *func_002EBC20(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x6;
    return packet->Begin<24, 0x3400000000008000UL, 0x551>(vertices);
}

GifAD *func_002EBCE0(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0xC;
    return packet->Begin<16, 0x2400000000008000UL, 0x51>(vertices);
}

GifAD *func_002EBD98(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002EBE30(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002EBEC8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002EBF60(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x116;
    return packet->Begin<40, 0x5400000000008000UL, 0x53531>(vertices);
}

GifAD *func_002EC020(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

}
