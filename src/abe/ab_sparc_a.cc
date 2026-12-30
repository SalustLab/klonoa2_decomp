#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct SparcParticle : CObject {
    struct Point {
        s32 x, y, z, w;
        Point() {}
    };
    u8 unk02[0x1E];
    Point point[4];
    u16 step;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
} __attribute__((aligned(16)));

typedef ParticlePool<SparcParticle> SparcPool;
typedef SparcPool::iterator SparcCursor;

struct SparcWork : ParticleStorage<SparcParticle> {
    sceVu0IVECTOR color;
    f32 gravity;
    s16 fade;

    SparcWork() {
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" {
void func_002C9C98(OBJWORK *);
SparcParticle *func_002CA8F0(SparcWork *, SparcParticle *);
void func_002CA948(SparcWork *, s32);
void func_002CAA10(void *);
void func_002CAA18(void *);

void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
SparcParticle *func_002CA860(SparcWork *, SparcParticle *);

static inline SparcParticle *Alloc(SparcWork *work) {
    return func_002CA860(work, SparcCursor(work->data.ptr));
}

static inline void InitTrail(SparcParticle *p, f32 *pos) {
    p->step = 0;
    sceVu0IVECTOR point;
    abVu0RotTransPers(point, GameGbl.wsm, pos, 0);
    SparcParticle::Point *r = p->point;
    for (s32 i = 0; i < 4; i++, r++) {
        r->x = point[0];
        r->y = point[1];
        r->z = point[2];
    }
}

void func_002CA3C8(OBJWORK *objw) {
    SparcWork *work = (SparcWork *)objw->work;
    SparcParticle *p = Alloc(work);
    for (; p; p = func_002CA860(work, p)) {
        f32 x = abFRand() * -24.0f + 12.0f;
        f32 y = abFRand() * (-12.0f * 0.7f) + (-12.0f * 0.3f);
        f32 z = abFRand() * -24.0f + 12.0f;
        CFVector vrand(x, y, z, 0.0f);
        ee_copy_qword(p->pos, objw->posi);
        ee_copy_qword(p->speed, &vrand);
        InitTrail(p, objw->posi);
    }
    objw->bun0 = 1;
}

void func_002CA5A8(OBJWORK *objw) {
    SparcWork *work = (SparcWork *)objw->work;
    work->color[3] -= work->fade;
    if (work->color[3] <= work->fade && objw) objw->bun0 = 2;
    SparcParticle *p = func_002CA8F0(work, SparcCursor(work->data.ptr) + (-1));
    for (; p; p = func_002CA8F0(work, p)) {
        f32 gravity = work->gravity;
        ee_add_xyzw(p->pos, p->pos, p->speed);
        p->speed[1] += gravity;
    }
}

void func_002CA658(OBJWORK *objw) {
    SparcWork *work = (SparcWork *)objw->work;
    if (work->data.ptr) func_002CAA18(work->data.ptr);
    work->data = work->end = NULL;
    work->capacity = 0;
    func_002CAA10(work);
    abEraseObjwork(objw);
}

void abObjSparcA(OBJWORK *objw) {
    static void (*steps[])(OBJWORK *) = {
        func_002CA3C8, func_002CA5A8, func_002CA658
    };
    steps[objw->bun0](objw);
}

void func_002CA6F0(f32 *pos, s32 n, s32 alpha, s32 *color, f32 gravity) {
    OBJWORK src;
    src.posi[0] = pos[0];
    src.posi[1] = pos[1];
    src.posi[2] = pos[2];
    src.posi[3] = 1.0f;
    SparcWork temp;
    ee_copy_qword(temp.color, color);
    temp.gravity = gravity;
    temp.fade = alpha;
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw) {
        SparcWork *work = (SparcWork *)getmem(sizeof(SparcWork));
        objw->stat0 = 6;
        objw->stat1 = 12;
        objw->work = work;
        objw->bun0 = 0;
        ee_copy_qword(objw->posi, src.posi);
        f32 *speed = objw->spd;
        speed[0] = 0.0f;
        speed[1] = 0.0f;
        speed[2] = 0.0f;
        speed[3] = 0.0f;
        f32 *rot = objw->rot;
        rot[0] = 0.0f;
        rot[1] = 0.0f;
        rot[2] = 0.0f;
        rot[3] = 0.0f;
        *work = temp;
        func_002CA948(work, n < 32 ? n : 32);
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = func_002C9C98;
    }
    if (temp.data.ptr) func_002CAA18(temp.data.ptr);
    temp.data = temp.end = NULL;
    temp.capacity = 0;
}

void func_002CA858(s8 *) {}

SparcParticle *func_002CA860(SparcWork *pool, SparcParticle *top) {
    ParticleStorage<SparcParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    SparcParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

SparcParticle *func_002CA8F0(SparcWork *work, SparcParticle *top) {
    return ((SparcPool *)work)->Next(top);
}

void func_002CA940(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002CA948(SparcWork *work, s32 n) {
    work->Reset(n);
}

void func_002CAA10(void *ptr) {
    freemem(ptr);
}

void func_002CAA18(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_002CAA20(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002CAAC0(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002CAAE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
