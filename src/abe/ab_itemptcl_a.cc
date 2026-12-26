#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"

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
    f32 m_zoom;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    sceVu0IVECTOR m_color;

public:
    static CBillBoardSprite *ptclModelData;
    static CBillBoardSprite *ptclModelTable;
    static void MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model);
};

class CObjItemptclA {
    u8 unk[0xC0];

public:
    s8 m_texture;
    static CObjItemptclA *m_instance;
    static void Initialize();
};

class CObjBubbleB : public CObjItemptclA {
public:
    static CObjBubbleB *m_instance;
    static void Initialize();
};

CObjBubbleB *CObjBubbleB::m_instance = NULL;
CObjItemptclA *CObjItemptclA::m_instance = NULL;
CBillBoardSprite *CParticleItemptclA::ptclModelData = NULL;
CBillBoardSprite *CParticleItemptclA::ptclModelTable = NULL;

void CParticleItemptclA::MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model) {
    pp->Add(SCE_GS_ALPHA_2, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    pp->Add(SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF(140, 10, 1));
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->m_tex0);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CObjItemptclA::Initialize() {
    m_instance = NULL;
}

extern "C" void func_0027CA40(CObjItemptclA *work, OBJWORK *objw);

extern "C" void func_0027C158(CObjItemptclA *work, OBJWORK *objw) {
    CParticleItemptclA::ptclModelData = &CParticleItemptclA::ptclModelTable[work->m_texture];
    func_0027CA40(work, objw);
}

void CObjBubbleB::Initialize() {
    m_instance = NULL;
}

extern "C" s32 *abGetColor(s32 color) {
    static s32 color_tbl[7][4] = {
        {255, 32, 32, 128},
        {32, 255, 32, 128},
        {0, 64, 255, 128},
        {255, 255, 0, 128},
        {0, 255, 255, 128},
        {255, 0, 255, 128},
        {255, 255, 255, 128},
    };
    s32 n_color = 0;
    s32 color_id[32];
    for (s32 i = 0; i < 32; i++) {
        if ((color >> i) & 1) {
            color_id[n_color++] = i;
        }
    }
    return color_tbl[color_id[abRand() % n_color]];
}

extern "C" CObjItemptclA *func_0027BAF8();
extern "C" void func_0027BDF8(CObjItemptclA *work, f32 *vf, f32 area, s32 *color, f32 *speed, f32 zoom);

extern "C" void abSetItemptclA2(f32 *vf, f32 area, s32 color, f32 *speed) {
    CObjItemptclA *instance = func_0027BAF8();
    if (instance) {
        func_0027BDF8(instance, vf, area, abGetColor(color), speed, 20.0f);
    }
}

extern "C" void abSetItemptclA3(f32 *vf, f32 area, s32 color, f32 *speed, f32 zoom) {
    CObjItemptclA *instance = func_0027BAF8();
    if (instance) {
        func_0027BDF8(instance, vf, area, abGetColor(color), speed, zoom);
    }
}

extern "C" void func_0027D8B0(WorkList::Node *node);

extern "C" void func_0027C780() {
    WorkList *instance = (WorkList *)func_0027BAF8();
    for (WorkList::iterator it = instance->begin(); it != instance->end(); it++) {
        func_0027D8B0(it);
    }
}

template CParticleItemptclA *CObjwork<CParticleItemptclA>::Next(CParticleItemptclA *);
template void CObjwork<CParticleItemptclA>::CopyToSPAD(void *, CObjwork<CParticleItemptclA> *);

extern "C" void func_0027D8F0(OBJWORK *objw) {
    func_0027C158((CObjBubbleB *)objw->work, objw);
}

extern "C" void func_0027D900(void *data) {
    freemem(data);
}

extern "C" void func_0027D908(OBJWORK *objw) {
    func_0027C158((CObjItemptclA *)objw->work, objw);
}

extern "C" void func_0027D918(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0027D9B8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
