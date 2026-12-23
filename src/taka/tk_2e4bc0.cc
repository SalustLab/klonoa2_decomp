#include "tk_gif.h"

extern "C" {

GifAD *func_002E4BC0(GifPacket *packet) {
    return packet->Add(SCE_GS_BITBLTBUF);
}

GifAD *func_002E4C58(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXPOS);
}

GifAD *func_002E4CF0(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXREG);
}

GifAD *func_002E4D88(GifPacket *packet) {
    return packet->Add(SCE_GS_TRXDIR);
}

}
