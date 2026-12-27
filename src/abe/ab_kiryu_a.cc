#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct CKiryuAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

extern "C" sceVu0FMATRIX camrev;

class CParticleKiryuA : public CObject {
public:
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_local;
    sceVu0FVECTOR m_previous;

    void SetPosition(f32 *pos) {
        ee_copy_qword(m_local, pos);
        ee_copy_qword(m_previous, pos);
        ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);
        ee_apply_matrix(m_pos, *(sceVu0FMATRIX *)0x70000080, pos);
    }
} __attribute__((aligned(16)));

class CObjKiryuA {
    u8 m_data[0xC0] __attribute__((aligned(16)));

public:
    static OBJWORK *m_instance;
    static void Initialize();
    static void Delete();
    static bool Create(OBJWORK *&objw, CObjKiryuA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjKiryuA *)getmem(sizeof(CObjKiryuA));
        objw->stat0 = 6;
        objw->stat1 = 30;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

OBJWORK *CObjKiryuA::m_instance;

extern "C" void func_0028B3F8(CGifPacket *pp, CKiryuAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0028B820(CParticleKiryuA *particle, f32 *pos, void *state);

extern "C" void func_0028B718(CParticleKiryuA *particle, void *param, void *state) {
    sceVu0FVECTOR pos;
    pos[0] = abFRand() * 3000.0f + (-1500.0f);
    pos[1] = abFRand() * 3000.0f + (-1500.0f);
    pos[2] = abFRand() * 3800.0f + 200.0f;
    pos[3] = 1.0f;
    func_0028B820(particle, pos, state);
}

extern "C" void func_0028B820(CParticleKiryuA *particle, f32 *pos, void *state) {
    particle->SetPosition(pos);
}

extern "C" void func_0028B968(CParticleKiryuA *particle, f32 *pos) {
    particle->SetPosition(pos);
}

struct KiryuParam {
    u8 unk[0x30];
    sceVu0FVECTOR delta;
};

extern "C" bool func_0028BAB8(CParticleKiryuA *particle, KiryuParam *param) {
    f32 *pos = (f32 *)0x70000000;
    ee_scale_xyzw((f32 *)0x70000000, param->delta, -10.0f);
    ee_add_xyz(particle->m_pos, particle->m_pos, (f32 *)0x70000000);
    ee_apply_matrix((f32 *)0x70000000, GameGbl.wvm, particle->m_pos);
    bool wrap = false;
    if (pos[0] < -1500.0f) {
        pos[0] += 3000.0f;
        wrap = true;
    } else if (pos[0] > 1500.0f) {
        pos[0] -= 3000.0f;
        wrap = true;
    }
    if (pos[1] < -1500.0f) {
        pos[1] += 3000.0f;
        wrap = true;
    } else if (pos[1] > 1500.0f) {
        pos[1] -= 3000.0f;
        wrap = true;
    }
    if (pos[2] < 200.0f) {
        pos[2] += 3800.0f;
        wrap = true;
    } else if (pos[2] > 4000.0f) {
        pos[2] -= 3800.0f;
        wrap = true;
    }
    if (wrap) {
        func_0028B968(particle, pos);
    } else {
        f32 *local = particle->m_local;
        ee_copy_qword(particle->m_previous, local);
        ee_copy_qword(local, (f32 *)0x70000000);
    }
    return true;
}

void CObjKiryuA::Initialize() {
    m_instance = NULL;
}

void CObjKiryuA::Delete() {
    if (m_instance) {
        m_instance->bun0 = 2;
        m_instance = NULL;
    }
}

extern "C" void func_0028DC78(OBJWORK *objw);
extern "C" void func_0028C570(CObjKiryuA *work, OBJWORK *objw, CAM_WORK *cam, sceVu0IVECTOR color);

extern "C" void abSetKiryuA() {
    OBJWORK *objw;
    CObjKiryuA *work;

    if (!CObjKiryuA::m_instance && CObjKiryuA::Create(objw, work)) {
        sceVu0IVECTOR color;
        objw->dreff = func_0028DC78;
        objw->drmiref = func_0028DC78;
        color[2] = color[1] = color[0] = 96;
        color[3] = 128;
        func_0028C570(work, objw, &GameGbl.cam, color);
    }
}

extern "C" void abDeleteKiryuA() {
    CObjKiryuA::Delete();
}

template CParticleKiryuA *CObjwork<CParticleKiryuA>::Next(CParticleKiryuA *);
template void CObjwork<CParticleKiryuA>::CopyToSPAD(void *, CObjwork<CParticleKiryuA> *);

extern "C" void func_0028CE98(CObjKiryuA *work, OBJWORK *objw);

extern "C" void func_0028DC78(OBJWORK *objw) {
    func_0028CE98((CObjKiryuA *)objw->work, objw);
}
