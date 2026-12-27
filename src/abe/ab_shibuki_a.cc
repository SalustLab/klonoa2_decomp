#include "abe/ab_shibuki_a.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

struct CShibukiAModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

struct ShibukiEntry {
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    f32 area;
    f32 speed;
    f32 gravity;
    CObjShibukiA *obj;
};

class CObjShibukiAManager {
public:
    WorkList list;
    WorkList::iterator current;
    s32 active;
    ShibukiEntry requests[150];
    s16 count;
    sceVu0FVECTOR range;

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

struct ShibukiParticle : CObject {
    s16 m_alpha;
    s16 m_alpha_spd;
    f32 m_zoom;
    f32 m_rotation;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
};

struct ShibukiCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    f32 m_speed;
    f32 m_area;
    f32 m_gravity;
    f32 m_zoom_spd;
};

extern "C" void func_002B5E58(ShibukiParticle *p, ShibukiCommand *cmd) {
    f32 dx = abFRand() - 0.5f;
    f32 dy = abFRand() - 0.5f;
    f32 dz = abFRand() - 0.5f;
    ((f32 *)SPR_MEM)[0] = dx;
    ((f32 *)SPR_MEM)[1] = dy;
    ((f32 *)SPR_MEM)[2] = dz;
    ((f32 *)SPR_MEM)[3] = 0.0f;
    ee_scale_xyzw((f32 *)SPR_MEM, (f32 *)SPR_MEM, cmd->m_area);
    ee_add_xyzw(p->m_posi, (f32 *)SPR_MEM, cmd->m_posi);
    f32 x = cmd->m_speed * (abFRand() - 0.5f);
    f32 y = cmd->m_speed * (abFRand() - 0.5f);
    f32 z = cmd->m_speed * (abFRand() - 0.5f);
    p->m_speed[0] = x;
    p->m_speed[1] = y;
    p->m_speed[2] = z;
    p->m_speed[3] = 0.0f;
    p->m_zoom = 0.0f;
    p->m_rotation = abFRand() * M_TWOPIf + -M_PIf;
    p->m_alpha = 2048;
    p->m_alpha_spd = 56 + (abRand() & 255) * 56 / 256;
}

extern "C" s32 func_002B60C8(ShibukiParticle *p, ShibukiCommand *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_speed[1] += cmd->m_gravity;
    ee_scale_xyzw(p->m_speed, p->m_speed, 0.99f);
    p->m_zoom += cmd->m_zoom_spd;
    p->m_alpha -= p->m_alpha_spd;
    if (p->m_alpha < p->m_alpha_spd) {
        p->Delete();
    }
    return 1;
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

struct ShibukiWork {
    u8 unk00[0x30];
    ShibukiCommand m_cmd;
};

extern "C" void func_002B7778(ShibukiWork *obj, void *packet);

extern "C" void func_002B6A20(ShibukiWork *obj, void *packet) {
    sceVu0FVECTOR delta, square;
    ee_sub_xyzw(delta, obj->m_cmd.m_posi, GameGbl.cam.posi);
    ee_mul_xyzw(square, delta, delta);
    f32 distance = _sqrt(square[0] + square[1] + square[2]);
    if (!(distance > 10000.0f)) {
        obj->m_cmd.m_color[3] = (s32)(255.0f - distance * 0.0255f);
        func_002B7778(obj, packet);
    }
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

extern "C" void func_002B6E10(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    if (manager->count < 150) {
        manager->count++;
        ShibukiEntry *entry = &manager->requests[manager->count - 1];
        ee_copy_qword(entry->color, color);
        ee_copy_qword(entry->pos, pos);
        entry->area = area;
        entry->speed = speed;
        entry->gravity = gravity;
        entry->obj = NULL;
    }
}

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
