#include "abe/ab_ptmodel.h"
#include "abe/ab_packet.h"

static inline unsigned long RegionRepeat(s32 index) {
    IENV env;
    Get(&env, index);
    return SCE_GS_SET_CLAMP(3, 3, env.w - 1, env.x, env.h - 1, env.y);
}

void CBasicModel::Init(s32 texid, unsigned long gs_alpha, unsigned long gs_test) {
    struct TEX0 {
        unsigned long : 34;
        unsigned long TCC : 1;
        unsigned long TFX : 2;
        unsigned long : 18;
        unsigned long CSM : 1;
        unsigned long CSA : 5;
        unsigned long CLD : 3;
    };
    TEX0 *tex;

    m_texid = texid;
    tex = (TEX0 *)&m_gs_tex0;
    *tex = *(TEX0 *)&texinfo[CTexManager::m_instance.Index(texid)].tex0;
    m_gs_test = gs_test;
    m_gs_alpha = gs_alpha;
    tex->TCC = 1;
    tex->TFX = 0;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
}

void CBasicModel::MakeDrawEnv(CGifPacket *pp) {
    pp->Add(SCE_GS_ALPHA_2, m_gs_alpha);
    pp->Add(SCE_GS_TEST_2, m_gs_test);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_gs_tex0);
    pp->Add(SCE_GS_CLAMP_2, RegionRepeat(m_texid));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002ACBE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
