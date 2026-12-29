#include "abe/ab_worklist.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
}

struct SmokeBVector {
    sceVu0FVECTOR v;
    SmokeBVector() {}
};

struct CParticleSmokeB {
    u16 m_stat0;
    sceVu0FVECTOR pos;
    SmokeBVector stq[2];
    sceVu0FVECTOR speed;
    f32 decay;
    f32 zoom;
    f32 dzoom;
    u16 alpha;
    u16 fade;

    void Delete() { m_stat0 = 0; }

    bool IsReserved() { return m_stat0 != 0; }
};

typedef ParticlePool<CParticleSmokeB> SmokePool;

extern "C" CParticleSmokeB *func_002C89A8(SmokePool *, CParticleSmokeB *);
extern "C" void func_002AADE8(void *);
extern "C" void func_002AADF0(void *);

struct SmokeModel {
    u64 data[18];
};

struct SmokeObject : SmokePool {
    SmokeObject();
    f32 radius;
    s16 fade;
    sceVu0IVECTOR color;
    sceVu0FVECTOR direction;
    unsigned long alpha;
    f32 zoom;
    f32 dzoom;
    sceVu0FVECTOR speed;
    s16 count;
    s16 frame;
};

extern "C" SmokeModel *D_3FC014;
extern "C" bool func_002C6048(CParticleSmokeB *, CGifPacket *, s32 *, unsigned long);

static inline void ResetPacket(CGifPacket *pp, s32 flip) {
    pp->m_buf = (CGifPacket::CData *)(0x70000000 + flip * 0x1800);
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

struct SmokeE : SmokeObject {
    f32 *offset;
    s16 timer;
};

extern "C" void func_002C6B60(SmokeObject *work, f32 radius, s32 count, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha) {
    work->radius = radius;
    work->fade = fade;
    f32 *src = speed;
    ee_copy_qword(work->speed, src);
    work->zoom = zoom;
    work->dzoom = dzoom;
    work->count = count;
    work->frame = 0;
    ee_copy_qword(work->color, color);
    work->alpha = alpha;
}

extern "C" void func_002C6BA0(SmokePool *, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_002C7020(SmokeObject *work, OBJWORK *) {
    CGifPacket pack;
    s32 flip = 0;
    *(SmokeModel *)0x70003000 = *D_3FC014;
    pack.Init((void *)(0x70000000 + flip * 0x1800));
    CGifPacket *pp = &pack;
    SmokePool::iterator first = SmokePool::iterator(work->begin) + (-1);
    for (CParticleSmokeB *p = func_002C89A8(work, first); p; p = func_002C89A8(work, p)) {
        ResetPacket(pp, flip);
        if (func_002C6048(p, pp, work->color, work->alpha)) {
            flip ^= 1;
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
        }
    }
    ResetPacket(pp, flip);
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" CParticleSmokeB *func_002C8AB0(ParticleStorage<CParticleSmokeB> *, CParticleSmokeB *);

static inline CParticleSmokeB *ReserveSmoke(SmokeObject *work) {
    ParticleStorage<CParticleSmokeB> *pool = (ParticleStorage<CParticleSmokeB> *)work;
    return func_002C8AB0(pool, ParticleStorage<CParticleSmokeB>::Cursor(pool->data));
}

static inline void SmokeBInit(CParticleSmokeB *p, SmokeObject *work, OBJWORK *objw) {
    sceVu0FVECTOR offset;
    offset[0] = abFRand() - 0.5f;
    offset[1] = abFRand() - 0.5f;
    offset[2] = abFRand() - 0.5f;
    offset[3] = 0;
    ee_scale_xyzw(p->pos, offset, work->radius);
    ee_add_xyzw(p->pos, p->pos, objw->posi);
    ee_copy_qword(p->speed, work->speed);
    p->decay = 1.0f;
    p->zoom = 30.0f;
    p->dzoom = (abFRand() + 1.0) * work->zoom;
    p->alpha = work->color[3] << 8;
    p->fade = work->fade;
    {
        f32 max = work->dzoom;
        f32 min = -max;
        f32 x = min + (max - min) * abFRand();
        f32 y = min + (max - min) * abFRand();
        p->stq[0].v[0] = 1.0f;
        p->stq[0].v[1] = 1.0f;
        p->stq[0].v[2] = x;
        p->stq[0].v[3] = y;
    }
    {
        f32 max = work->dzoom;
        f32 min = -max;
        f32 x = min + (max - min) * abFRand();
        f32 y = min + (max - min) * abFRand();
        p->stq[1].v[0] = 1.0f;
        p->stq[1].v[1] = 1.0f;
        p->stq[1].v[2] = x;
        p->stq[1].v[3] = y;
    }
}

extern "C" void func_002C73A0(SmokeObject *work, OBJWORK *objw) {
    for (s32 i = 0; i < work->count; i++) {
        CParticleSmokeB *p = ReserveSmoke(work);
        if (p) SmokeBInit(p, work, objw);
    }
    if (objw) objw->bun0 = 2;
}

extern "C" void func_002C7720(SmokeObject *work, f32 radius, f32 *direction, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha) {
    work->radius = radius;
    work->fade = fade;
    ee_copy_qword(work->direction, direction);
    work->zoom = zoom;
    work->dzoom = dzoom;
    ee_copy_qword(work->speed, speed);
    ee_copy_qword(work->color, color);
    work->alpha = alpha;
}

extern "C" void func_002C7D40(SmokeE *work, f32 radius, s32 count, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha, f32 *offset) {
    func_002C6B60(work, radius, count, zoom, dzoom, speed, color, fade, alpha);
    work->offset = offset;
    work->timer = 0;
}

extern "C" void func_002C8B40(ParticleStorage<CParticleSmokeB> *, s32);
extern "C" void func_002C8C08(OBJWORK *);
extern "C" unsigned long gs_alpha[3];

template <class T, int id>
struct SmokeCreator {
    static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = id;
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

extern "C" void func_002C8C18(OBJWORK *);
extern "C" void func_002C8C28(OBJWORK *);
extern "C" void func_002C8C38(OBJWORK *);

extern "C" void func_002C8168(f32 *pos, f32 *area, f32 scale, s32 life) {
    OBJWORK *objw;
    SmokeObject *work;
    if (SmokeCreator<SmokeObject, 5>::Create(objw, work, pos)) {
        objw->dreff = func_002C8C38;
        objw->drmiref = func_002C8C38;
        sceVu0FVECTOR speed;
        speed[0] = 0;
        speed[1] = -2.0f;
        speed[2] = 0;
        speed[3] = 0;
        sceVu0IVECTOR color;
        color[0] = 48;
        color[1] = 48;
        color[2] = 48;
        color[3] = 128;
        func_002C6B60(work, (area[0] + area[1] + area[2]) * (1.0f / 3.0f), life, scale, 0.1f, speed, color, 288, 0x52);
        func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, life);
    }
}

extern "C" OBJWORK *_abSetSmokeC2(f32 *pos, f32 *speed, f32 scale, s32 count, s32 *color, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeObject *work;
    if (!SmokeCreator<SmokeObject, 6>::Create(objw, work, pos)) {
        return NULL;
    }
    objw->dreff = func_002C8C28;
    objw->drmiref = func_002C8C28;
    func_002C6B60(work, scale * 12.0f, count, scale, 0.1f, speed, color, (s32)((f32)color[3] / life * 256.0f), gs_alpha[mode]);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, count);
    return objw;
}

extern "C" OBJWORK *func_002C87E8(f32 *, f32 *, f32, s32 *, s32, s32);

extern "C" void func_002C8440(f32 *posi) {
    sceVu0FVECTOR speed;
    speed[0] = 0;
    speed[1] = -0.5f;
    speed[2] = 0;
    speed[3] = 0;
    sceVu0IVECTOR color;
    color[0] = 32;
    color[1] = 32;
    color[2] = 32;
    color[3] = 128;
    _abSetSmokeC2(posi, speed, 1.5f, 4, color, 114, 0);
}

extern "C" void func_002C84A8(f32 *posi, s32 *color, f32 len) {
    sceVu0FVECTOR speed;
    speed[0] = 0;
    speed[1] = -0.5f;
    speed[2] = 0;
    speed[3] = 0;
    _abSetSmokeC2(posi, speed, len * 0.5f, 1, color, 36, 0);
}

extern "C" OBJWORK *func_002C84F8(f32 *pos, f32 *direction, f32 scale, s32 *color, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeObject *work;
    if (!SmokeCreator<SmokeObject, 7>::Create(objw, work, pos)) {
        return NULL;
    }
    s32 fade = (s32)((f32)((CIVector *)color)->a / life * 256.0f);
    objw->dreff = func_002C8C18;
    objw->drmiref = func_002C8C18;
    sceVu0FVECTOR speed;
    CFVector *v = (CFVector *)speed;
    v->x = v->y = v->z = -scale;
    func_002C7720(work, 0, direction, scale * 1.5f, 0.1f, speed, color, fade, gs_alpha[mode]);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, 32);
    return objw;
}

extern "C" void func_002C8680(f32 *posi, f32 *direction) {
    func_002C8440(posi);
    sceVu0IVECTOR color;
    color[0] = 64;
    color[1] = 64;
    color[2] = 64;
    color[3] = 96;
    func_002C84F8(posi, direction, 1.0f, color, 85, 0);
}

extern "C" void func_002C86E8(f32 *posi, f32 power) {
    sceVu0FVECTOR direction;
    direction[0] = 0;
    direction[1] = -1.0f;
    direction[2] = 0;
    direction[3] = 1.0f;
    sceVu0IVECTOR color;
    color[0] = 48;
    color[1] = 48;
    color[2] = 48;
    color[3] = (s32)((1.0f - (1.0f - power) * 0.7f) * 96.0f);
    func_002C84F8(posi, direction, power, color, 120 + (s32)((power - 1.0f) * 150.0f), 0);
}

extern "C" OBJWORK *func_002C8780(f32 *posi) {
    sceVu0FVECTOR speed;
    speed[0] = 8;
    speed[1] = -4;
    speed[2] = 0;
    speed[3] = 0;
    sceVu0IVECTOR color;
    color[0] = 32;
    color[1] = 32;
    color[2] = 32;
    color[3] = 128;
    return func_002C87E8(posi, speed, 2.5f, color, 320, 1);
}

extern "C" OBJWORK *func_002C87F8(f32 *pos, f32 *speed, f32 scale, s32 *color, f32 dzoom, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeE *work;
    if (!SmokeCreator<SmokeE, 8>::Create(objw, work, pos)) {
        return NULL;
    }
    objw->dreff = func_002C8C08;
    objw->drmiref = func_002C8C08;
    func_002C7D40(work, 0.0f, 80, scale, dzoom, speed, color, (s32)((f32)color[3] / life * 256.0f), gs_alpha[mode], pos);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, 80);
    return objw;
}

extern "C" void func_002C8978(OBJWORK *objw) {
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void abLocateSmokeE(OBJWORK *objw, f32 *pos) {
    ee_copy_qword(objw->posi, pos);
}

extern "C" CParticleSmokeB *func_002C89A8(SmokePool *pool, CParticleSmokeB *top) {
    return pool->Next(top);
}

extern "C" void func_002C89F8(void *data) {
    freemem(data);
}

extern "C" void func_002C8A00(WorkList::Node *node) {
    ClearPool<func_002AADE8>(node);
}

extern "C" void func_002C8A48(void *data) {
    freemem(data);
}

extern "C" void func_002C8A50(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002C8A58(OBJWORK *objw) {
    if (objw) {
        void *work = objw->work;
        func_002AADF0(work);
        func_002C8A48(work);
        abEraseObjwork(objw);
    }
}

extern "C" CParticleSmokeB *func_002C8AB0(ParticleStorage<CParticleSmokeB> *pool, CParticleSmokeB *top) {
    ParticleStorage<CParticleSmokeB>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleSmokeB *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    addr->m_stat0 = 1;
    return addr;
}

extern "C" void func_002C8B40(ParticleStorage<CParticleSmokeB> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" void func_002C8C08(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C18(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C28(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C38(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C58(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002C8CF8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002C8D18(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
