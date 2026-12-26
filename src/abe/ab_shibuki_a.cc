#include "abe/ab_shibuki_a.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct CShibukiAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CObjShibukiAManager {
    u8 m_data[0x1C70];

public:
    static CObjShibukiAManager *m_instance;
    static void Initialize();
    static bool Create(OBJWORK *&objw, CObjShibukiAManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjShibukiAManager *)getmem(sizeof(CObjShibukiAManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 40;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjShibukiAManager *CObjShibukiAManager::m_instance = NULL;

extern "C" void func_002B5B58(CGifPacket *pp, CShibukiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002B8800(void *data);
extern "C" void func_002B87F8(void *node);
extern "C" void func_002B6930(CObjShibukiA *obj);
extern "C" void func_002B7558(CObjShibukiA *obj, void *packet);
extern "C" void func_002B87E8(OBJWORK *objw);
extern "C" void func_002B6B80(CObjShibukiAManager *manager);
extern "C" void func_002B7190(CObjShibukiAManager *manager, OBJWORK *objw);

extern "C" void func_002B6858(CObjShibukiA *obj) {
    ClearWork<func_002B8800, func_002B87F8>((WorkList *)obj);
    obj->Delete();
}

extern "C" void func_002B69C8(CObjShibukiA *obj, void *packet) {
    if (++obj->m_count >= 2) {
        func_002B6930(obj);
        obj->m_count = 0;
    }
    func_002B7558(obj, packet);
}

extern "C" CObjShibukiAManager *func_002B6AD8() {
    if (CObjShibukiAManager::m_instance) {
        return CObjShibukiAManager::m_instance;
    }
    OBJWORK *objw;
    if (!CObjShibukiAManager::Create(objw, CObjShibukiAManager::m_instance)) {
        return NULL;
    }
    objw->dreff = func_002B87E8;
    objw->drmiref = func_002B87E8;
    func_002B6B80(CObjShibukiAManager::m_instance);
    return CObjShibukiAManager::m_instance;
}

void CObjShibukiAManager::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002B6F58(CObjShibukiAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_002B6F68(CObjShibukiAManager *manager, OBJWORK *objw) {
}

extern "C" CObjShibukiA *func_002B6E70(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);
extern "C" void func_002B6E10(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);

extern "C" void *abSetShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    CObjShibukiAManager *manager = func_002B6AD8();
    if (!manager) {
        return NULL;
    }
    return func_002B6E70(manager, pos, area, speed, gravity, color);
}

extern "C" void abRegistShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    CObjShibukiAManager *manager = func_002B6AD8();
    if (manager) {
        func_002B6E10(manager, pos, area, speed, gravity, color);
    }
}

extern "C" void abDeleteShibukiA(void *obj) {
    func_002B6858((CObjShibukiA *)obj);
}

template CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *);
template void CObjwork<CParticleShibukiA>::CopyToSPAD(void *, CObjwork<CParticleShibukiA> *);

extern "C" CObjShibukiA *func_002B8790(ParticlePool<CObjShibukiA> *pool, CObjShibukiA *top) {
    return pool->Next(top);
}

extern "C" void func_002B87E0(void *data) {
    freemem(data);
}

extern "C" void func_002B87E8(OBJWORK *objw) {
    func_002B7190((CObjShibukiAManager *)objw->work, objw);
}

extern "C" void func_002B87F8(void *node) {
    freemem(node);
}

extern "C" void func_002B8800(void *data) {
    freemem(data);
}

extern "C" void func_002B8808(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002B88A8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
