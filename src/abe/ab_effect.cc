#include "abe/ab_init.h"
#include "abe/ab_drawenv.h"
#include "taka/tk_effect.h"

extern "C" {
#include "nakano/main.h"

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
