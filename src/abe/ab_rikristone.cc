#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include <ee_vu0.h>
#include "abe/ab_packet.h"

extern "C" {
#include <ee_qword.h>
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

class CParticleRikriStoneA : public CObject {
public:
    static void Initialize();
    f32 rot[2];
    f32 spin[2];
    f32 scale;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vertex[3];
    sceVu0FVECTOR speed;
} __attribute__((aligned(16)));

template void CObjwork<CParticleRikriStoneA>::CopyToSPAD(void *, CObjwork<CParticleRikriStoneA> *);

struct RikriCommand {
    u8 unk00[0x10];
    sceVu0FVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FMATRIX camrev;
    sceVu0FMATRIX wsm;
};

struct CObjRikriStoneA {
    WorkList list;
    WorkList::iterator current;
    s32 count;
    RikriCommand cmd;
    u8 unkF0[0x40];
    f32 scale;
    s16 timer;

    static void Initialize();

    static bool Create(OBJWORK *&objw, CObjRikriStoneA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjRikriStoneA *)getmem(sizeof(CObjRikriStoneA));
        objw->stat0 = 6;
        objw->stat1 = 52;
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

void CParticleRikriStoneA::Initialize() {
}

extern "C" void func_002AFA08(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

// 0x002B08D8 fills 336 consecutive velocity vectors at 0x003BCFE0.
extern "C" void func_002AFAF0(sceVu0FVECTOR);
extern sceVu0FVECTOR D_3BCFE0[336];

void CObjRikriStoneA::Initialize() {
    for (int i = 0; i < 336; i++) {
        func_002AFAF0(D_3BCFE0[i]);
    }
}

extern "C" {
void func_002B13F0(CObjRikriStoneA *, OBJWORK *);
void func_002B1600(OBJWORK *);
void func_002B25F8(OBJWORK *);
void func_002B0920(CObjRikriStoneA *, f32 *, s32 *);
void func_0023C5D0(f32 *, s32);

void func_002B0C90(CObjRikriStoneA *work, OBJWORK *objw) {
    if (++work->timer > 10) {
        work->cmd.color[3] -= 0.4f;
        if (work->cmd.color[3] < 0.4f && objw) objw->bun0 = 2;
        work->scale += work->cmd.color[3] * 0.075f;
    } else {
        work->scale += 12.0f;
    }
    ee_unit_matrix(work->cmd.camrev);

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[2];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[0];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[1];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    ee_copy_matrix(work->cmd.wsm, GameGbl.wsm);
    func_002B13F0(work, objw);
}

void func_002B1090(CObjRikriStoneA *work, OBJWORK *objw) {
    func_002B1600(objw);
}

void func_002B1098(CObjRikriStoneA *, OBJWORK *);

void func_002B1138(f32 *pos, s32 index) {
    sceVu0IVECTOR colors[3];
    colors[0][1] = colors[0][0] = 96;
    colors[0][2] = 0;
    colors[1][0] = 0;
    colors[1][1] = 0;
    colors[1][2] = 255;
    colors[2][0] = 255;
    colors[2][1] = 0;
    colors[2][2] = 0;
    OBJWORK *objw;
    CObjRikriStoneA *work;
    if (CObjRikriStoneA::Create(objw, work, pos)) {
        objw->dreff = func_002B25F8;
        objw->drmiref = func_002B25F8;
        func_002B0920(work, pos, colors[index]);
        func_0023C5D0(pos, index);
    }
}
}

typedef ParticlePool<CParticleRikriStoneA> RikriPool;
extern "C" CParticleRikriStoneA *func_002B13A0(RikriPool *pool, CParticleRikriStoneA *top) {
    return pool->Next(top);
}

extern "C" {
void func_002B2608(void *);

void func_002B1510(void *ptr) {
    freemem(ptr);
}

void func_002B1518(WorkList *list) {
    ClearWork<func_002B2608, func_002B1510>(list);
}

void func_002B15F0(void *ptr) {
    freemem(ptr);
}

void func_002B15F8(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002B1600(OBJWORK *objw) {
    if (objw) {
        WorkList *work = (WorkList *)objw->work;
        func_002B1518(work);
        func_002B15F0(work);
        abEraseObjwork(objw);
    }
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBFD8;
ParticleSlot<0x70> *func_0029CBB8(ParticlePool<ParticleSlot<0x70> > *, ParticleSlot<0x70> *);
bool func_002B0240(CParticleRikriStoneA *, RikriCommand *, void *, CGifPacket *);
}

struct RikriStoneADraw {
    typedef CParticleRikriStoneA Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFD8; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029CBB8((ParticlePool<ParticleSlot<0x70> > *)p, (ParticleSlot<0x70> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002AFA08(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002B0240(p, (RikriCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002B1758(CObjRikriStoneA *work, OBJWORK *objw) {
    ParticleDraw<RikriStoneADraw, 12, 1, 0x70000244, 0x70000270, 0xBA0, 0x1260, 0x4441, 4, 0x243> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_002B25F8(OBJWORK *objw) {
    func_002B1098((CObjRikriStoneA *)objw->work, objw);
}

void func_002B2608(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_002B2610(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002B26B0(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
