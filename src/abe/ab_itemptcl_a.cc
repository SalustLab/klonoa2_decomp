#include "abe/ab_object.h"
#include "abe/ab_packet.h"

static inline unsigned long RegionClamp(s32 index) {
    IENV env;
    Get(&env, index);
    return SCE_GS_SET_CLAMP(2, 2, env.x, env.x + env.w - 1, env.y, env.y + env.h - 1);
}

class CBillBoardSprite {
protected:
    struct REGS;
    REGS *m_regs;

public:
    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_texel[2];
    u64 m_tex0;
    s16 m_texid;
};

class CParticleItemptclA : public CObject {
public:
    static void MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model);
};

void CParticleItemptclA::MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model) {
    pp->Add(SCE_GS_ALPHA_2, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    pp->Add(SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF(140, 10, 1));
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->m_tex0);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, RegionClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}
