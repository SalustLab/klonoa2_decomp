#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"

struct CShibukiAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleShibukiA : public CObject {
    u8 unk[0x2E];
} __attribute__((aligned(16)));

extern "C" void func_002B5B58(CGifPacket *pp, CShibukiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *);
template void CObjwork<CParticleShibukiA>::CopyToSPAD(void *, CObjwork<CParticleShibukiA> *);
