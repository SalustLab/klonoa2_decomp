#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"

extern "C" {
#include "okanoyo/okio.h"
}

class CParticleLightningA : public CObject {
    static CLightningModel *ptclModelData;
    u8 unk[0x16E];

public:
    static void Initialize(s32 texid);
} __attribute__((aligned(16)));

CLightningModel *CParticleLightningA::ptclModelData = NULL;

void CParticleLightningA::Initialize(s32 texid) {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(texid);
}

extern "C" void func_00291EE8(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template CParticleLightningA *CObjwork<CParticleLightningA>::Next(CParticleLightningA *);
template void CObjwork<CParticleLightningA>::CopyToSPAD(void *, CObjwork<CParticleLightningA> *);
