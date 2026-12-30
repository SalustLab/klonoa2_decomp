#include "abe/ab_packet.h"

unsigned long defaultGsRegsSub[6] = {
    SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF_2(140, SCE_GS_PSMZ16S & 0xf, 0),
    SCE_GS_TEST_2, SCE_GS_SET_TEST_2(0, 0, 0, 3, 0, 0, 1, 3),
    SCE_GS_TEX1_2, SCE_GS_SET_TEX1_2(0, 0, 1, 1, 0, 0, 0)
};
static unsigned long *pDefaultGsRegsSub = defaultGsRegsSub;
unsigned long defaultGsRegs[2] = { 0, 0 };

// The demo keys this global constructor to defaultGsRegsSub.
extern "C" void defaultGsRegsSub__ctor() {
    unsigned long *regs = defaultGsRegs;
    *regs++ = (u32)pDefaultGsRegsSub | 3;
    *regs = 0;
}
