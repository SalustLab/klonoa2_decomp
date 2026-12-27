#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

typedef ParticleSlot<0x50> FireParticle;
typedef ParticleSlot<0x30> FireSlot;

class CObjFireB {
    u8 m_data[0xF0] __attribute__((aligned(16)));

public:
    static bool Create(OBJWORK *&objw, CObjFireB *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjFireB *)getmem(sizeof(CObjFireB));
        objw->stat0 = 6;
        objw->stat1 = 3;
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

typedef void (CObjFireB::*FireAction)(OBJWORK *);
extern FireAction D_3BC780[3];

extern "C" {
void func_0026BE38(OBJWORK *);
void func_0026BEA0(void *);
void func_00269200(ParticlePool<FireParticle> *, OBJWORK *);
OBJWORK *func_00268EA0(f32 *, f32 *, f32, f32, s32 *);
void func_00268530(void *, f32, f32);

OBJWORK *func_00268E40(f32 *pos) {
    sceVu0FVECTOR direction;
    sceVu0IVECTOR color;
    direction[0] = 0;
    direction[1] = -1.0f;
    direction[2] = 0;
    direction[3] = 0;
    color[0] = 255;
    color[1] = 96;
    color[2] = 64;
    return func_00268EA0(pos, direction, 100.0f, 20.0f, color);
}

void func_0026BE90(OBJWORK *);
void func_002685F8(CObjFireB *, OBJWORK *, f32 *, f32 *, f32, f32, s32 *, s32);

OBJWORK *func_00268EA0(f32 *pos, f32 *direction, f32 size, f32 speed, s32 *color) {
    OBJWORK *objw;
    CObjFireB *work;
    if (CObjFireB::Create(objw, work, pos)) {
        objw->dreff = func_0026BE90;
        objw->drmiref = func_0026BE90;
        func_002685F8(work, objw, pos, direction, size, speed, color, 1);
    }
    // Retail reaches this store even if SearchOBJWORK fails (0x00268F48).
    objw->bun0 = 1;
    return objw;
}

void func_00268FB8(OBJWORK *objw) {
    if (objw) {
        objw->bun0 = 2;
    }
}

void func_00268FD0(OBJWORK *objw, f32 value) {
    func_00268530(objw->work, value, objw->freg2);
}


void abObjFireB(OBJWORK *objw) {
    func_0026BE38(objw);
}

void func_002690B0(ParticlePool<FireParticle> *pool, void *addr, ParticlePool<FireParticle> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireParticle *func_002691B0(ParticlePool<FireParticle> *pool, FireParticle *top) {
    return pool->Next(top);
}

void func_0026A2C8(void *node) {
    freemem(node);
}

void func_0026A2D0(WorkList *list) {
    ClearWork<func_0026BEA0, func_0026A2C8>(list);
}

void func_0026A3A8(OBJWORK *objw) {
    objw->stat0 = 0;
}

FireSlot *func_0026A4E8(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}

void func_0026A670(ParticlePool<FireSlot> *pool, void *addr, ParticlePool<FireSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireSlot *func_0026A770(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}

void func_0026BD60(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

void func_0026BE38(OBJWORK *objw) {
    CObjFireB *obj = (CObjFireB *)objw->work;
    (obj->*D_3BC780[objw->bun0])(objw);
}

void func_0026BE80(void *ptr) {
    freemem(ptr);
}

void func_0026BE88(void *ptr) {
    freemem(ptr);
}

void func_0026BE90(OBJWORK *objw) {
    func_00269200((ParticlePool<FireParticle> *)objw->work + 1, objw);
}

void func_0026BEA0(void *ptr) {
    freemem(ptr);
}

void func_0026BEA8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_0026BF48(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
}
