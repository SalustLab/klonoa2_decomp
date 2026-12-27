extern "C" {
#include <ee_vu0.h>
}

#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"

struct CBosshitAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleBosshitA : public CObject {
public:
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    s16 m_alpha;
    s16 m_alpha_spd;
} __attribute__((aligned(16)));

extern "C" void func_00240BB8(CGifPacket *pp, CBosshitAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct CObjBosshitA {
    WorkList m_list;
    u8 unk24[0xA0];
    f32 m_life;
    s16 m_step;
    s16 m_flare;
};

extern "C" s32 func_00240FF8(CParticleBosshitA *p, void *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_speed[1] += 0.0f;
    p->m_alpha -= p->m_alpha_spd;
    if (p->m_alpha < p->m_alpha_spd) {
        p->Delete();
    }
    return 1;
}

extern "C" void func_00242418(CObjBosshitA *, OBJWORK *);
extern "C" void func_00243438(void *);

extern "C" void func_00241DD8(CObjBosshitA *work, OBJWORK *objw) {
    func_00242418(work, objw);
    work->m_life -= 1.0f;
}

// The draw pass returns zero at 0x00242ED4 or one at 0x002433E8.
extern "C" bool func_00242648(CObjBosshitA *, OBJWORK *);
extern "C" void abLensFlaer(sceVu0FVECTOR pos, f32 scale);

extern "C" void func_00241E10(CObjBosshitA *work, OBJWORK *objw) {
    func_00242648(work, objw);
    if (work->m_flare && work->m_life > 150.0f) {
        abLensFlaer(objw->posi, (work->m_life - 150.0f) * 0.02111111f);
    }
}

template CParticleBosshitA *CObjwork<CParticleBosshitA>::Next(CParticleBosshitA *);

extern "C" void func_002422D0(void *node) {
    freemem(node);
}

extern "C" void func_002422D8(WorkList *list) {
    ClearWork<func_00243438, func_002422D0>(list);
}

extern "C" void func_002423B0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002423C0(OBJWORK *objw) {
    if (objw) {
        CObjBosshitA *work = (CObjBosshitA *)objw->work;
        func_002422D8(&work->m_list);
        func_002423B0(work);
        abEraseObjwork(objw);
    }
}

template void CObjwork<CParticleBosshitA>::CopyToSPAD(void *, CObjwork<CParticleBosshitA> *);

extern "C" void func_00243428(OBJWORK *objw) {
    func_00241E10((CObjBosshitA *)objw->work, objw);
}

extern "C" void func_00243438(void *data) {
    freemem(data);
}
