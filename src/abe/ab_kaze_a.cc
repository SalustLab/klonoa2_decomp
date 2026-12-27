#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
}

struct CKazeAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

extern unsigned long D_3FBF58;

class CParticleKazeA : public CObject {
public:
    u8 unk02[0xA];
    f32 m_rot;
    f32 m_rot_speed;
    f32 m_scale;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;

    struct CCommand {
        u8 unk00[0x20];
        sceVu0FVECTOR m_posi;
        f32 m_radius;
        f32 m_height;
        f32 m_offset;
    };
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

extern "C" void func_00284848(CParticleKazeA *p, CParticleKazeA::CCommand *cmd) {
    f32 radius = cmd->m_radius * abFRand();
    f32 a = -M_PIf + abFRand() * M_TWOPIf;
    f32 x = _sin(a) * radius;
    f32 z = _cos(a) * radius;
    f32 y = cmd->m_offset;
    p->m_posi[0] = x;
    p->m_posi[1] = y;
    p->m_posi[2] = z;
    p->m_posi[3] = 0.0f;
    ee_add_xyzw(p->m_posi, cmd->m_posi, p->m_posi);
    f32 speed = -5.0f + abFRand() * -5.0f;
    p->m_speed[0] = 0.0f;
    p->m_speed[1] = speed;
    p->m_speed[2] = 0.0f;
    p->m_speed[3] = 0.0f;
    p->m_scale = 10.0f + abFRand() * 5.0f;
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_speed = -0.05f + abFRand() * 0.1f;
}

extern "C" bool func_00284AB8(CParticleKazeA *p, CParticleKazeA::CCommand *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_rot += p->m_rot_speed;
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    } else if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_posi[1] < cmd->m_posi[1] - cmd->m_height) {
        p->Delete();
    }
    return true;
}

template CParticleKazeA *CObjwork<CParticleKazeA>::Next(CParticleKazeA *);
template void CObjwork<CParticleKazeA>::CopyToSPAD(void *, CObjwork<CParticleKazeA> *);
