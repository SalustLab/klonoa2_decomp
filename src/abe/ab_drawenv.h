#ifndef AB_DRAWENV_H
#define AB_DRAWENV_H

#include "abe/ab_packet.h"

extern "C" {
extern sceGsDrawEnv2 *draw_env;

static inline void SetDrawEnv(CGifPacket *pack) {
    pack->Add(SCE_GS_FBA_2, 0);
    pack->Add(SCE_GS_SCISSOR_2, draw_env->scissor2);
    pack->Add(SCE_GS_FRAME_2, *(unsigned long *)&draw_env->frame2);
    pack->Add(SCE_GS_XYOFFSET_2, draw_env->xyoffset2);
    pack->Add(SCE_GS_PABE, 0);
    pack->Add(0x45, 0);
    pack->Add(SCE_GS_ALPHA_2, 0x48);
    pack->Add(SCE_GS_ZBUF_2, 0x0A00008C);
    pack->Add(SCE_GS_TEST_2, 0x70000);
    pack->Add(SCE_GS_TEX1_2, 0x60);
    pack->Add(SCE_GS_CLAMP_2, 0);
    pack->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}
}

#endif
