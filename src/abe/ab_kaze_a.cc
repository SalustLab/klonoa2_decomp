#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"

struct CKazeAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

extern unsigned long D_3FBF58;

class CParticleKazeA : public CObject {
    u8 unk[0x3E];
} __attribute__((aligned(16)));

extern "C" void func_00284530(CGifPacket *pp, CKazeAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, D_3FBF58);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template CParticleKazeA *CObjwork<CParticleKazeA>::Next(CParticleKazeA *);
template void CObjwork<CParticleKazeA>::CopyToSPAD(void *, CObjwork<CParticleKazeA> *);
