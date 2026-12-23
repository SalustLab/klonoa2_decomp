#include "abe/ab_particle_env.h"

struct CBuppyBModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

extern "C" void func_00247578(CGifPacket *pp, CBuppyBModel *model) {
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}
