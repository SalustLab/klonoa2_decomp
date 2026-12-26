#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct CHoushiAModel {
    u8 unk[0x50];
    unsigned long m_tex0;
    s16 m_texid;
};

class CParticleHoushiA : public CObject {
    // Next at 0x00277700 steps by 0x40 in retail (0x30 in the demo type).
    u8 unk[0x3E];
} __attribute__((aligned(16)));

extern "C" void func_00276328(CGifPacket *pp, CHoushiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    unsigned long tex0 = model->m_tex0;
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

template CParticleHoushiA *CObjwork<CParticleHoushiA>::Next(CParticleHoushiA *);
template void CObjwork<CParticleHoushiA>::CopyToSPAD(void *, CObjwork<CParticleHoushiA> *);

class CObjHoushiA {
public:
    u8 unk00[0x40];
    sceVu0IVECTOR m_color;
    u8 unk50[0x20];
    s16 m_alpha;
    u8 unk72[0x4E];

    static OBJWORK *m_objw;
    static void Initialize();

    static bool Create(OBJWORK *&objw, CObjHoushiA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHoushiA *)getmem(sizeof(CObjHoushiA));
        objw->stat0 = 6;
        objw->stat1 = 44;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

OBJWORK *CObjHoushiA::m_objw;

void CObjHoushiA::Initialize() {
    m_objw = NULL;
}

extern "C" {

void func_00276110(s32 tex);
void func_00276F98(CObjHoushiA *, OBJWORK *, f32, f32, f32, f32, f32, s32, sceVu0IVECTOR, f32, f32, f32);
void func_00277750(CObjHoushiA *, OBJWORK *);
void func_00277960(OBJWORK *);
void func_00277A18(CObjHoushiA *, OBJWORK *);
void func_00277C48(CObjHoushiA *, OBJWORK *);
void func_00278AB8(OBJWORK *);
void func_00278AC8(void *);

void func_00276F78() {
    if (CObjHoushiA::m_objw) {
        CObjHoushiA::m_objw->bun0 = 2;
        CObjHoushiA::m_objw = NULL;
    }
}

void func_00277400(CObjHoushiA *work, OBJWORK *objw) {
    if (++work->m_color[3] > work->m_alpha) {
        work->m_color[3] = work->m_alpha;
    }
    func_00277750(work, objw);
}

void func_00277428(CObjHoushiA *work, OBJWORK *objw) {
    if (--work->m_color[3] <= 0) {
        work->m_color[3] = 0;
        func_00277960(objw);
    } else {
        func_00277A18(work, objw);
    }
}

void func_00277450(s32 count, sceVu0IVECTOR color, f32 x, f32 y, f32 z, f32 w,
                   f32 x1, f32 y1, f32 z1, f32 w1, s32 tex) {
    OBJWORK *objw;
    CObjHoushiA *work;

    if (!CObjHoushiA::m_objw) {
        func_00276110(tex);
        if (CObjHoushiA::Create(objw, work)) {
            objw->drmiref = objw->dreff = func_00278AB8;
            func_00276F98(work, objw, x, y, z, w, x1, count, color, y1, z1, w1);
        }
    }
}

void func_002775A0() {
    func_00276F78();
}

void func_00277870(void *ptr) {
    freemem(ptr);
}

void func_00277878(WorkList *list) {
    ClearWork<func_00278AC8, func_00277870>(list);
}

void func_00277950(void *ptr) {
    freemem(ptr);
}

void func_00277958(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00277960(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00277878(list);
        func_00277950(list);
        abEraseObjwork(objw);
    }
}

void func_002779B8(void *ptr) {
    freemem(ptr);
}

void func_002779C0(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00277878(list);
        func_002779B8(list);
        abEraseObjwork(objw);
    }
}

void func_00278AB8(OBJWORK *objw) {
    func_00277C48((CObjHoushiA *)objw->work, objw);
}

void func_00278AC8(void *ptr) {
    freemem(ptr);
}

void func_00278AD0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_00278B70(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

}
