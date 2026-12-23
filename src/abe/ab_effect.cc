#include "abe/ab_init.h"
#include "abe/ab_packet.h"
#include "taka/tk_effect.h"

extern "C" {
#include "nakano/main.h"

extern sceGsDrawEnv2 *draw_env;
extern void abDrawAllShadows();
extern void abClearShadowMatrixTable();

extern void abStageInitB();
extern void abAreaInit();
extern void func_00287A98();

void abEffectInit() {
    abStageInitA();
    abStageInitB();
    abAreaInit();
}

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

void abAlphaFill(int alpha) {
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    pack.Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pack.Add(SCE_GS_ALPHA_2, 0x4A);
    pack.Add(SCE_GS_TEST_2, 0x30000);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pack.Add(SCE_GS_RGBAQ, (unsigned long)alpha << 24);
    pack.Add(SCE_GS_XYZ2, 0x79006C00);
    pack.Add(SCE_GS_XYZ2, 0x87009400UL);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0x246);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

void abEff2Begin() {
    CGifPacket pack;
    pack.Init((void *)0x70000000);
    SetDrawEnv(&pack);
    pack.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
    abDrawAllShadows();
    abClearShadowMatrixTable();
}

void abEff2End() {
    TkMainLoop(!GameGbl.pause_flag);
    func_00287A98();
}

}
