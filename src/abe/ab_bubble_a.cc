#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"

struct CBubbleAModel {
    u8 unk[0x50];
    unsigned long m_tex0;
    s16 m_texid;
};

class CParticleBubbleA : public CObject {
public:
    f32 m_zoom;
    f32 m_rot;
    f32 m_speed;
    sceVu0FVECTOR m_posi;
} __attribute__((aligned(16)));

struct CBubbleACommand {
    u8 unk[0x3C];
    f32 m_height;
};

struct CBubbleAParticleWork {
    u8 m_data[0xB0];
};

struct CObjBubbleA : CBubbleAParticleWork, CObject {
    u8 unkB2[0xE];
    s16 m_mode;
    u8 unkC2[0x4E];
} __attribute__((aligned(16)));

class CObjBubbleAManager {
    static CObjBubbleAManager *m_instance;

public:
    static void Initialize();
};

CObjBubbleAManager *CObjBubbleAManager::m_instance;

extern "C" void func_00244828(CGifPacket *pp, CBubbleAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" bool func_00244D28(CParticleBubbleA *particle, CBubbleACommand *command) {
    particle->m_posi[1] += particle->m_speed;
    if (particle->m_posi[1] < command->m_height) {
        particle->Delete();
    }
    return true;
}

void CObjBubbleAManager::Initialize() {
    m_instance = NULL;
}

extern "C" void func_00245B90(CObjBubbleAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_00245BA0(CObjBubbleAManager *manager, OBJWORK *objw) {
}

template CParticleBubbleA *CObjwork<CParticleBubbleA>::Next(CParticleBubbleA *);
template void CObjwork<CParticleBubbleA>::CopyToSPAD(void *, CObjwork<CParticleBubbleA> *);

extern "C" void func_00246018(void *node) {
    freemem(node);
}

template CObjBubbleA *CObjwork<CObjBubbleA>::Next(CObjBubbleA *);

extern "C" void func_00247258(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002472F8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
