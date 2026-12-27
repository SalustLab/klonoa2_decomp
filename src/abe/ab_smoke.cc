#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_mfifo.h"

#include <ee_vu0.h>

class CParticle;

// The iterator steps by 0x60 at 0x002C5728. The expiry flag is at offset zero.
struct SmokeParticle : CObject {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR accel;
    s16 life;
    s16 alpha;
    u8 unk44[0xC];
    f32 scale;
    f32 dscale;
    f32 rot;
    f32 drot;
};

namespace ntl {
template<class T> struct allocator {
    static void deallocate(T *p);
};
}

struct CWorkSmokeA {
    struct Cursor {
        SmokeParticle *ptr;
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor() {}
        Cursor operator=(SmokeParticle *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    Cursor available;
    u8 unk10[0x60];

    void Free() {
        if (data.ptr) {
            ntl::allocator<CParticle>::deallocate((CParticle *)data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" {
void func_002C5708(CWorkSmokeA *);
void func_002C58B8(OBJWORK *);

void func_002C33D0(OBJWORK *) {
}

void func_002C33D8(OBJWORK *);

void func_002C37A0(OBJWORK *objw) {
    CWorkSmokeA *work = (CWorkSmokeA *)objw->work;
    func_002C5708(work);
    work->Free();
    Heap::Delete(work);
    func_002C58B8(objw);
}

void abObjSmokeA(OBJWORK *objw) {
    static void (*table[])(OBJWORK *) = {func_002C33D0, func_002C33D8, func_002C37A0};
    table[objw->bun0](objw);
}

typedef ParticleSlot<0x30> SmokeSlot;

SmokeSlot *func_002C3D68(ParticlePool<SmokeSlot> *pool, SmokeSlot *top) {
    return pool->Next(top);
}

void func_002C3EF0(ParticlePool<SmokeSlot> *pool, void *addr, ParticlePool<SmokeSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

SmokeSlot *func_002C3FF0(ParticlePool<SmokeSlot> *pool, SmokeSlot *top) {
    return pool->Next(top);
}

void func_002551C8(void *);
void func_002551D0(void *);

void func_002C55E0(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

SmokeParticle *func_002C56B8(ParticlePool<SmokeParticle> *pool, SmokeParticle *top) {
    return pool->Next(top);
}

void func_002C5708(CWorkSmokeA *work) {
    CWorkSmokeA::Cursor prev;
    CWorkSmokeA::Cursor start = work->data;
    prev.ptr = start.ptr - 1;
    SmokeParticle *p = func_002C56B8((ParticlePool<SmokeParticle> *)work, prev.ptr);
    while (p) {
        ee_add_xyzw(p->pos, p->pos, p->speed);
        ee_add_xyzw(p->speed, p->speed, p->accel);
        if (--p->life < 0) {
            p->Delete();
        }
        p->rot += p->drot;
        p->scale += p->dscale;
        if (p->rot > M_PIf) {
            p->rot -= M_TWOPIf;
        } else if (p->rot < -M_PIf) {
            p->rot += M_TWOPIf;
        }
        if (p->alpha < 128) {
            p->alpha += 4;
        }
        p = func_002C56B8((ParticlePool<SmokeParticle> *)work, p);
    }
}

void func_002C58B8(OBJWORK *objw) {
    objw->stat0 = 0;
}
}

template<class T> void ntl::allocator<T>::deallocate(T *p) {
    freemem(p);
}

struct CGifPacketMfifo : CGifPacket {
    void SendFromSPAD();
};

void CGifPacketMfifo::SendFromSPAD() {
    m_buf->quad = 0;
    m_buf->word[0] = (m_end - m_buf - 2) | 0x10000000;
    FlushCache(0);
    abMfifoSend(m_buf, m_end - m_buf - 1);
}
