#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include <ee_vu0.h>
#include "abe/ab_packet.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_qword.h>
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

class CParticleEbMonoA : public CObject {
public:
    u8 model;
    s16 alpha;
    s16 fade;
    f32 zoom;
    f32 dzoom;
    f32 rot[3];
    sceVu0FMATRIX mat;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vel;
} __attribute__((aligned(16)));

template void CObjwork<CParticleEbMonoA>::CopyToSPAD(void *, CObjwork<CParticleEbMonoA> *);
template CParticleEbMonoA *CObjwork<CParticleEbMonoA>::Next(CParticleEbMonoA *);

struct MonoCommand {
    u8 unk00[0x10];
    sceVu0FMATRIX mat;
    sceVu0IVECTOR color;
    sceVu0IVECTOR delta;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR pos2;
    sceVu0FVECTOR vel;
};

extern f32 gravity;

extern "C" {

void func_0024F188(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void func_0024F290(CParticleEbMonoA *p, MonoCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    ee_copy_qword(p->vel, cmd->vel);
    p->rot[0] = M_PIf / 2;
    p->rot[1] = abFRand() * 1.2f + (-0.6f);
    p->rot[2] = 0.0f;
    p->model = abRand() % 6U;
    p->alpha = cmd->color[3] << 7;
    p->fade = cmd->delta[3] << 7;
    p->zoom = abFRand() * (1.3f - 0.7f) + 0.7f;
    p->dzoom = 0.09f;
}

bool func_0024F3A0(CParticleEbMonoA *p, MonoCommand *cmd) {
    p->zoom += p->dzoom;
    if (p->zoom < 0.7f || p->zoom > 1.3f) {
        p->dzoom = -p->dzoom;
    }
    p->rot[2] += 0.18f;
    if (p->rot[2] > M_PIf) {
        p->rot[2] -= M_TWOPIf;
    }
    ee_unit_matrix((sceVu0FVECTOR *)0x700000C0);
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[2];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[0];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = p->mat;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[1];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    ee_mul_matrix((sceVu0FVECTOR *)0x700000C0, cmd->mat, p->mat);
    ee_apply_matrix((f32 *)0x70000000, (sceVu0FVECTOR *)0x700000C0, p->pos);
    return true;
}

void func_0024F838(CParticleEbMonoA *p, MonoCommand *cmd) {
    p->vel[0] = cmd->pos[0] * 0.04f;
    p->vel[1] = (abFRand() * -4.8999996f + (-2.1000001f)) * gravity;
    p->vel[2] = cmd->pos[1] * 0.04f;
    p->vel[3] = 0.0f;
    ee_copy_qword(p->pos, cmd->pos2);
    ee_unit_matrix(p->mat);
}

bool func_0024F8F8(CParticleEbMonoA *p, MonoCommand *) {
    ee_add_xyzw(p->pos, p->pos, p->vel);
    p->vel[1] += gravity * 0.5f;
    p->alpha -= p->fade;
    if (p->alpha < p->fade) {
        p->Delete();
    }
    return true;
}

}

struct CObjEbMonoA {
    u8 unk00[0x130];

    static bool Create(OBJWORK *&objw, CObjEbMonoA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjEbMonoA *)getmem(sizeof(CObjEbMonoA));
        objw->stat0 = 6;
        objw->stat1 = 26;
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

struct CObjEcMonoA {
    u8 unk00[0x140];

    static bool Create(OBJWORK *&objw, CObjEcMonoA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjEcMonoA *)getmem(sizeof(CObjEcMonoA));
        objw->stat0 = 6;
        objw->stat1 = 28;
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

extern "C" {

void func_00250120(CObjEbMonoA *, f32 *, s32 *, f32);
void func_00250730(CObjEcMonoA *, f32 *, f32);

void abSetEbMonoA(f32 *pos) {
    OBJWORK *objw;
    CObjEbMonoA *work;
    if (CObjEbMonoA::Create(objw, work, pos)) {
        sceVu0IVECTOR color;
        color[3] = 128;
        func_00250120(work, objw->posi, color, 10.0f);
    }
}

void abSetEcMonoA(f32 *pos) {
    OBJWORK *objw;
    CObjEcMonoA *work;
    if (CObjEcMonoA::Create(objw, work, pos)) {
        sceVu0IVECTOR color;
        color[3] = 128;
        // Retail stores alpha at 0x00251068 even though this call omits the colour vector.
        func_00250730(work, pos, 10.0f);
    }
}

void abSetEcWaveA(f32 *, f32);
void abSetEbWaveA(f32 *, f32);
void func_00289F68(f32 *, f32 *, f32);
void abAttachPoolA_Objwork(OBJWORK *, f32, f32);
void abDetachPoolA_Objwork(OBJWORK *);

void abSetEnemyCatch(OBJWORK *objw) {
    objw->posi[3] = 1.0f;
    abSetEcWaveA(objw->posi, 1.0f);
    abSetEcMonoA(objw->posi);
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 1.0f;
    ((f32 *)0x70000000)[2] = 0.0f;
    ((f32 *)0x70000000)[3] = 1.0f;
    for (int i = 0; i < 32; i++) {
        func_00289F68(objw->posi, (f32 *)0x70000000, 4.0f);
    }
    abAttachPoolA_Objwork(objw, 30.0f, 1.0f);
}

void abSetEnemyBreak(OBJWORK *objw) {
    objw->posi[3] = 1.0f;
    abSetEbWaveA(objw->posi, 1.0f);
    abSetEbMonoA(objw->posi);
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 1.0f;
    ((f32 *)0x70000000)[2] = 0.0f;
    ((f32 *)0x70000000)[3] = 1.0f;
    for (int i = 0; i < 32; i++) {
        func_00289F68(objw->posi, (f32 *)0x70000000, 6.0f);
    }
    abDetachPoolA_Objwork(objw);
}

s32 func_00251480(WorkList *, OBJWORK *);
void func_002523B8(void *);
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBE94;
bool func_0024F960(CParticleEbMonoA *, MonoCommand *, void *, CGifPacket *);
}

struct EbMonoADraw {
    typedef CParticleEbMonoA Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE94; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0024F188(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0024F960(p, (MonoCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00251480(WorkList *work, OBJWORK *objw) {
    ParticleDraw<EbMonoADraw, 11, 67, 0x70000660, 0x70000680, 0x680, 0x300> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00252260(void *ptr) {
    freemem(ptr);
}

void func_00252268(WorkList *list) {
    ClearWork<func_002523B8, func_00252260>(list);
}

void func_00252340(void *ptr) {
    freemem(ptr);
}

void func_00252348(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00252350(OBJWORK *objw) {
    if (objw) {
        WorkList *work = (WorkList *)objw->work;
        func_00252268(work);
        func_00252340(work);
        abEraseObjwork(objw);
    }
}

void func_002523A8(OBJWORK *objw) {
    func_00251480((WorkList *)objw->work, objw);
}

void func_002523B8(void *ptr) {
    freemem(ptr);
}

}

extern "C" void func_002523C0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00252460(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
