#ifndef AB_OBJWORK_H
#define AB_OBJWORK_H

#include "common.h"

extern "C" {
#include "nakano/main.h"
}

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

#endif
