#include "abe/ab_object.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct CKiryuAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleKiryuA : public CObject {
    u8 unk[0x3E];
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
