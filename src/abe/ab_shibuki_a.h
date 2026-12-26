#ifndef AB_SHIBUKI_A_H
#define AB_SHIBUKI_A_H

#include "abe/ab_worklist.h"

class CParticleShibukiA : public CObject {
    u8 unk[0x2E];
} __attribute__((aligned(16)));

struct CShibukiAParticleWork {
    u8 data[0xB0];
};

struct CObjShibukiA : CShibukiAParticleWork, CObject {
    u8 unkB2[0xE];
    u32 m_count;
    u8 unkC4[0xC];
} __attribute__((aligned(16)));

#endif
