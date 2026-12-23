#include "common.h"
#include "sfx.h"

extern "C" {
#include "nakano/main.h"
}

class CParticlePoolA {
    u8 m_data[0x70] __attribute__((aligned(16)));

public:
    class CMonitor {
        u16 m_stat0;
        sceVu0FVECTOR m_posi[2];
        union {
            SFXOBJ *m_sfxobj;
            OBJWORK *m_objw;
        };
        f32 m_power;
        f32 m_offset;
        s16 m_number;
        s16 m_type;

    public:
        bool IsReserved() { return m_stat0 != 0; }
        s32 Type() { return m_type; }
        s32 Number() { return m_number; }
        SFXOBJ *Sfxobj() { return m_sfxobj; }
        OBJWORK *Objw() { return m_objw; }
        void Delete() { m_stat0 = 0; }
    };
};

template <class T>
class CObjwork {
    struct iterator {
        T *m_ptr;

        iterator(T *p) : m_ptr(p) {}
        iterator(const iterator &x) : m_ptr(x.m_ptr) {}
        iterator operator++(int) {
            iterator old = *this;
            m_ptr++;
            return old;
        }
        iterator operator-(s32 n) { return iterator(m_ptr - n); }
        iterator operator+(s32 n) { return iterator(m_ptr + n); }
        s32 operator-(const iterator &x) { return m_ptr - x.m_ptr; }
        bool operator!=(const iterator &x) { return m_ptr != x.m_ptr; }
        T *operator->() { return m_ptr; }
        operator T *() { return m_ptr; }
    };

    // CopyToSPAD publishes the base and capacity in order after starting DMA.
    T *volatile m_begin;
    iterator m_end;
    volatile s32 m_capacity;
    iterator m_free;

public:
    T *Begin() { return Next(iterator(m_begin) - 1); }
    T *Next(T *top);
    void CopyToSPAD(void *addr, CObjwork<T> *dst);
};

class CObjPoolA {
    typedef CParticlePoolA::CMonitor CMonitor;
    u8 m_particle[0xC8];
    CObjwork<CMonitor> m_monitor;

public:
    void Detach(SFXOBJ *sfxobj, s32 num);
    void Detach(OBJWORK *objw);
};

void CObjPoolA::Detach(SFXOBJ *sfxobj, s32 num) {
    for (CMonitor *p = m_monitor.Begin(); p; p = m_monitor.Next(p)) {
        if (p->Type() == 0 && p->Sfxobj() == sfxobj && p->Number() == num) {
            p->Delete();
        }
    }
}

void CObjPoolA::Detach(OBJWORK *objw) {
    for (CMonitor *p = m_monitor.Begin(); p; p = m_monitor.Next(p)) {
        if (p->Type() == 1 && p->Objw() == objw) {
            p->Delete();
        }
    }
}

template <class T>
T *CObjwork<T>::Next(T *top) {
    for (iterator p = top + 1; p != m_free; p++) {
        if (p->IsReserved()) {
            return p;
        }
    }
    return NULL;
}

template <class T>
void CObjwork<T>::CopyToSPAD(void *addr, CObjwork<T> *dst) {
    sceDmaSync(DmaChtoSPR, 0, 0);
    T *src = m_begin;
    s32 qwc = ((s32)(T *)m_end - (s32)src + 15) / 16;
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = (u32)addr | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = qwc;
    dma[0] = 0x100;

    dst->m_begin = (T *)addr;
    dst->m_end = iterator((T *)addr) + (m_end - iterator(m_begin));
    dst->m_capacity = m_capacity;
    dst->m_free = iterator((T *)addr) + (m_free - iterator(m_begin));
}

template void CObjwork<CParticlePoolA>::CopyToSPAD(void *, CObjwork<CParticlePoolA> *);
