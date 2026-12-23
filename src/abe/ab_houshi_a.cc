#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"

struct CHoushiAModel {
    u8 unk[0x50];
    unsigned long m_tex0;
    s16 m_texid;
};

class CParticleHoushiA : public CObject {
    // Next at 0x00277700 steps by 0x40 in retail (0x30 in the demo type).
    u8 unk[0x3E];
} __attribute__((aligned(16)));

extern "C" void func_00276328(CGifPacket *pp, CHoushiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    unsigned long tex0 = model->m_tex0;
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template CParticleHoushiA *CObjwork<CParticleHoushiA>::Next(CParticleHoushiA *);
template void CObjwork<CParticleHoushiA>::CopyToSPAD(void *, CObjwork<CParticleHoushiA> *);
