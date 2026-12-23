#include "tk_gif.h"

extern "C" {

GifAD *func_002ED450(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002ED4E8(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002ED580(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x9;
    return packet->Begin<32, 0x4400000000008000UL, 0x5151>(vertices);
}

GifAD *func_002ED638(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002ED6D0(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002ED768(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002ED800(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002ED898(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002ED930(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

}
