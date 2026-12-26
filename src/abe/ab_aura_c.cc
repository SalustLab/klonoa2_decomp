#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"

struct CBillBoard {
    u8 unk[0x90];
    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;
} __attribute__((aligned(16)));

struct CParticleAuraC : CObject {
    f32 m_zoom;
    f32 m_zoom_spd;
    f32 m_rot;
    f32 m_rot_spd;

    struct CCommand {
        u8 unk00[0x10];
        sceVu0IVECTOR m_color;
        sceVu0FVECTOR m_offset;
        sceVu0FVECTOR m_posi;
        OBJWORK *m_objw;
        f32 m_scale;
        f32 m_zoom_scale;
        f32 m_scale_max;
        f32 m_priolity;
        f32 m_zoom_speed_min;
        f32 m_zoom_speed_max;
        f32 m_rot_speed;
    };
};

extern "C" void func_0023E1E8(CGifPacket *pp, CBillBoard *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x52);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0023E4A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_zoom = cmd->m_scale;
    f32 range = cmd->m_zoom_speed_max - cmd->m_zoom_speed_min;
    p->m_zoom_spd = -(cmd->m_zoom_speed_min + range * abFRand());
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_spd = cmd->m_rot_speed * (abFRand() - 0.5f);
}

extern "C" bool func_0023E5A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_rot += p->m_rot_spd;
    if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    }
    p->m_zoom += p->m_zoom_spd;
    if (p->m_zoom < 0.0f) {
        p->m_zoom = 0.0f;
        p->Delete();
    }
    return true;
}

extern "C" bool func_0023E718(CParticleAuraC::CCommand *, CBillBoard *, CGifPacket *, CIVector *, f32, f32);

extern "C" bool func_0023E628(CParticleAuraC *p, CParticleAuraC::CCommand *cmd, CBillBoard *model, CGifPacket *pp) {
    f32 factor[2];
    CIVector *color = (CIVector *)0x70000000;
    factor[1] = (cmd->m_scale - p->m_zoom) / cmd->m_scale;
    factor[0] = factor[1] * factor[1];
    f32 alpha = cmd->m_color[3] / 128.0f;
    factor[1] *= alpha;
    factor[0] *= alpha;
    color[4].r = factor[cmd->m_color[0]] * 255.0f;
    color[4].g = factor[cmd->m_color[1]] * 255.0f;
    color[4].b = factor[cmd->m_color[2]] * 255.0f;
    color[4].a = 128;
    return func_0023E718(cmd, model, pp, &color[4], p->m_zoom * cmd->m_zoom_scale, p->m_rot);
}

struct CObjAuraC {
    u8 unk00[0x30];
    CParticleAuraC::CCommand m_cmd;
    u8 unk90[0x90];
    void *m_eff;
    s16 m_state;
    s16 m_count;
    s16 m_time;

    void SetScale(f32 scale);
};

extern "C" void func_00248698(void *, f32, f32);

void CObjAuraC::SetScale(f32 scale) {
    m_cmd.m_scale_max = scale;
    func_00248698(m_eff, 500.0f, -50.0f);
}

namespace AbFunc {
void abDeleteAuraC(OBJWORK *objw) {
    ((CObjAuraC *)objw->work)->m_state = 2;
}

void abSetAuraCScale(OBJWORK *objw, f32 scale) {
    ((CObjAuraC *)objw->work)->SetScale(scale);
}
}

extern "C" CParticleAuraC *func_0023F948(ParticlePool<CParticleAuraC> *pool, CParticleAuraC *top) {
    return pool->Next(top);
}

template<class T> void abEraseObjwork(T *objw) {
    objw->stat0 = 0;
}

template void abEraseObjwork(OBJWORK *objw);
