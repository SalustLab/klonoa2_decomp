#include "abe/ab_object.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"

struct COuguAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleOuguA : public CObject {
public:
    sceVu0FVECTOR pos;
} __attribute__((aligned(16)));

extern "C" void func_0029F988(CGifPacket *pp, COuguAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    unsigned long tex0 = model->m_tex0;
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template void CObjwork<CParticleOuguA>::CopyToSPAD(void *, CObjwork<CParticleOuguA> *);

struct OuguWork {
    u8 unk[0x100];

    static bool Create(OBJWORK *&objw, OuguWork *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (OuguWork *)getmem(sizeof(OuguWork));
        objw->stat0 = 6;
        objw->stat1 = 54;
        objw->work = work;
        objw->bun0 = 0;
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" void func_0029FDB8(CParticleOuguA *p, sceVu0FVECTOR pos) {
    ee_copy_qword(p->pos, pos);
}

struct OuguMotion {
    u8 unk[0x60];
    f32 speed;
};

extern "C" s32 func_0029FDD0(CParticleOuguA *p, OuguMotion *work) {
    f32 *pos = p->pos;
    ee_normalize_vf2((f32 *)0x70000010, pos);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -work->speed);
    sceVu0FVECTOR *spad = (sceVu0FVECTOR *)0x70000000;
    spad[1][3] = 0.0f;
    ee_add_xyzw(p->pos, p->pos, (f32 *)0x70000010);
    ee_copy_qword((f32 *)0x70000000, p->pos);
    s32 reset = false;
    f32 z = spad[0][2];
    if (z > -10.0f) {
        ((f32 *)0x70000000)[0] = abFRand() * 800.0f + (-400.0f);
        ((f32 *)0x70000000)[1] = abFRand() * 800.0f + (-400.0f);
        spad[0][2] = z - 390.0f;
        reset = true;
    }
    if (reset)
        func_0029FDB8(p, (f32 *)0x70000000);
    return true;
}

extern "C" void func_002A1ED0(OBJWORK *);
extern "C" void func_002A0410(OuguWork *, sceVu0FVECTOR, f32);

extern "C" void abSetOuguA(sceVu0FVECTOR pos, sceVu0FVECTOR direction, s32 life) {
    OBJWORK *objw;
    OuguWork *work;
    if (!OuguWork::Create(objw, work, pos))
        return;
    objw->drmiref = objw->dreff = func_002A1ED0;
    sceVu0FVECTOR dir;
    ee_scale_xyzw(dir, direction, -1.0f);
    func_002A0410(work, dir, life);
}
