#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_effecttable.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"

extern "C" {
#include "okanoyo/okio.h"
}

class CParticleSwitchA : public CObject {
    static CSonicModel *ptclModelData;
    s16 m_alpha;
    f32 m_rot;
    f32 m_zoom;
    f32 m_zoomspd;

public:
    struct CCommand {
        s16 m_loop;
        f32 m_alpha;
        f32 m_dalpha;
        f32 m_zoomspd;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    bool Func(CCommand *cmd);
};

CSonicModel *CParticleSwitchA::ptclModelData = NULL;

void CParticleSwitchA::Initialize() {
    ptclModelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    ptclModelData->Init(11);
}

extern "C" void func_002CC678(CGifPacket *pp, CSonicModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleSwitchA::Init(CCommand *cmd) {
    m_rot = -M_PIf + abFRand() * M_TWOPIf;
    m_zoom = 0.0f;
    m_zoomspd = cmd->m_zoomspd;
}

bool CParticleSwitchA::Func(CCommand *cmd) {
    m_rot += 0.01f;
    m_zoom += m_zoomspd;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    }
    m_alpha = (80.0f - m_zoom) * (1.0f / 80.0f) * cmd->m_alpha;
    if (m_alpha <= 0) {
        Delete();
    }
    return true;
}

template void CObjwork<CParticleSwitchA>::CopyToSPAD(void *, CObjwork<CParticleSwitchA> *);

extern "C" s32 OkGetSwitchFlag2(s32 type, s32 id);

class CSwitch {
public:
    s32 id;
    virtual void On() = 0;
    virtual void Off() = 0;
};

class CSwitchManager {
    s32 m_enable;
    s32 m_flag[1];
    s32 m_on[1];
    s32 m_off[1];
    CSwitch *m_switch[32];
    s32 m_count;

public:
    void Update();
};

void CSwitchManager::Update() {
    s32 change = 0;
    for (s32 i = 0; i < 1; i++) {
        s32 flag = 0;
        for (s32 j = 0; j < 32; j++) {
            if (OkGetSwitchFlag2(5, i * 32 + j) == 1) {
                flag |= 1 << j;
            }
        }
        m_on[i] = ~m_flag[i] & flag;
        m_off[i] = m_flag[i] & ~flag;
        change |= m_on[i] | m_off[i];
        m_flag[i] = flag;

        if (m_on[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_on[i] >> j) & 1) {
                    D_003BC690.Create(i * 32 + j);
                }
            }
        }
        if (m_off[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_off[i] >> j) & 1) {
                    D_003BC690.Delete(i * 32 + j);
                }
            }
        }
    }
    if (change) {
        CSwitch **p = m_switch;
        for (s32 i = 0; i < m_count; i++, p++) {
            CSwitch *sw = *p;
            s32 id = sw->id;
            s32 mask = 1 << (id % 32);
            if (m_on[id / 32] & mask) {
                sw->On();
            } else if (m_off[id / 32] & mask) {
                sw->Off();
            }
        }
    }
}
