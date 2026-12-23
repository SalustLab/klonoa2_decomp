#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"

extern "C" {
#include "okanoyo/okio.h"
}

class CParticleElvilA : public CObject {
    static CLightningModel *ptclModelData;

    CLightningModel::CParam m_param;
    s16 m_life;
    f32 m_rotz;
    f32 m_roty;

public:
    struct CCommand {
        u8 unk[0x114];
        f32 m_len;
    };

    static void Initialize();
    void Init(CCommand *cmd);
};

CLightningModel *CParticleElvilA::ptclModelData = NULL;

void CParticleElvilA::Initialize() {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(18);
}

extern "C" void func_00256150(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleElvilA::Init(CCommand *cmd) {
    m_life = abRand() % 16;
    m_rotz = -M_PIf + abFRand() * M_TWOPIf;
    m_roty = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_width[0] = 0.0f;
    m_param.m_scale = cmd->m_len;
    m_param.m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_end = m_param.m_begin = 4;
    m_param.m_width[2] = m_param.m_width[1] = 1.0f;
}

template CParticleElvilA *CObjwork<CParticleElvilA>::Next(CParticleElvilA *);
template void CObjwork<CParticleElvilA>::CopyToSPAD(void *, CObjwork<CParticleElvilA> *);
