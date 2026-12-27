#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"

struct CShizukuAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleShizukuA : public CObject {
public:
    s16 m_life;
    s32 m_time;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern "C" void func_002BB978(CGifPacket *pp, CShizukuAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct ShizukuSpawn {
    u8 unk[0x1C];
    s32 m_life;
    sceVu0FVECTOR m_pos;
};

extern "C" void func_002BBC90(CParticleShizukuA *drop, ShizukuSpawn *spawn) {
    ee_copy_qword(drop->m_pos, spawn->m_pos);
    drop->m_time = 0;
    s32 life = spawn->m_life / 2;
    drop->m_life = life + abRand() % life;
}

class CObjShizukuA {
    static CObjShizukuA *m_instance;
public:
    static void Initialize();
};
CObjShizukuA *CObjShizukuA::m_instance;
void CObjShizukuA::Initialize() {
    m_instance = NULL;
}

template <class T>
struct CObjectManager {
    static void DrEff(OBJWORK *objw);
};

template void CObjwork<CParticleShizukuA>::CopyToSPAD(void *, CObjwork<CParticleShizukuA> *);
template CParticleShizukuA *CObjwork<CParticleShizukuA>::Next(CParticleShizukuA *);

extern "C" void func_002BE6B0(CObjShizukuA *work, OBJWORK *objw);

template <> void CObjectManager<CObjShizukuA>::DrEff(OBJWORK *objw) {
    func_002BE6B0((CObjShizukuA *)objw->work, objw);
}

typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x70> Particle70;

extern "C" void func_002BCD60(ParticlePool<Particle30> *work, void *addr, ParticlePool<Particle30> *dst) {
    work->CopyToSPAD(addr, dst);
}

extern "C" Particle30 *func_002BCE60(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

extern "C" Particle70 *func_002BE528(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern "C" void func_002BE450(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}
