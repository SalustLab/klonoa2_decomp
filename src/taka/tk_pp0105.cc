#include "tk_gif.h"

extern "C" {

GifAD *func_002F3260(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F32F8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F3390(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F3428(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002F34C0(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F3558(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F35F0(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F3688(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

}
