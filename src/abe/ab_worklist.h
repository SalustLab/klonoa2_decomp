#ifndef AB_WORKLIST_H
#define AB_WORKLIST_H

#include "abe/ab_object.h"
#include "abe/ab_objwork.h"

// The anonymous Next copies expose the reservation flag and slot stride.
template <int size>
struct ParticleSlot : CObject {
    u8 payload[size - sizeof(CObject)];
};

template <class T>
struct ParticlePool {
    struct iterator {
        T *ptr;
        iterator(T *p) : ptr(p) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator++(int) {
            iterator old = *this;
            ptr++;
            return old;
        }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        iterator operator+(s32 n) { return iterator(ptr + n); }
        s32 operator-(const iterator &i) { return ptr - i.ptr; }
        T *operator->() { return ptr; }
        operator T *() { return ptr; }
    };

    // CopyToSPAD publishes the base and capacity in the same order as CObjwork.
    T *volatile begin;
    iterator end;
    volatile s32 capacity;
    iterator free;

    void CopyToSPAD(void *addr, ParticlePool *dst) {
        sceDmaSync(DmaChtoSPR, 0, 0);
        T *src = begin;
        s32 qwc = ((s32)(T *)end - (s32)src + 15) / 16;
        volatile u32 *dma = D9_CHCR;
        dma[0x80 / 4] = (u32)addr | 0x80000000;
        dma[0x10 / 4] = (u32)src;
        dma[0x20 / 4] = qwc;
        dma[0] = 0x100;

        dst->begin = iterator((T *)addr);
        dst->end = iterator((T *)addr) + (end - iterator(begin));
        dst->capacity = capacity;
        dst->free = iterator((T *)addr) + (free - iterator(begin));
    }

    T *Next(T *top) {
        for (iterator p = top + 1; p != free; p++) {
            if (p->IsReserved()) {
                return p;
            }
        }
        return NULL;
    }
};

// Each node starts with a 0x10-byte particle pool and two links.
// The list stores its two iterators and capacity after the sentinel.
struct WorkList {
    struct Cursor {
        void *p;
        Cursor(void *p) : p(p) {}
        Cursor(const Cursor &c) : p(c.p) {}
        Cursor operator=(void *ptr) {
            p = ptr;
            return *this;
        }
    };
    struct Node {
        Cursor data;
        Cursor end;
        s32 capacity;
        Cursor available;
        Node *prev;
        Node *next;
    };

    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *n) {
            ptr = n;
            return *this;
        }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ptr->next;
            return old;
        }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        operator Node *() { return ptr; }
    };

    Node root;
    iterator first;
    iterator last;
    s32 capacity;

    iterator begin() { return iterator(first); }
    iterator end() { return iterator(&root); }
};

template <void (*releaseNode)(void *)>
static inline void FreeNodes(WorkList *list) {
    WorkList::iterator it, old;
    it = list->begin();
    if (it) {
        while (it != list->end()) {
            old = it++;
            releaseNode(old);
        }
        list->first = NULL;
        list->capacity = 0;
    }
}

template <void (*releaseData)(void *)>
static inline void ClearPool(WorkList::Node *node) {
    void *data = node->data.p;
    if (data) {
        releaseData(data);
    }
    node->data = node->end = NULL;
    node->capacity = 0;
}

template <void (*releaseData)(void *), void (*releaseNode)(void *)>
static inline void ClearWork(WorkList *list) {
    for (WorkList::iterator it = list->begin(); it != list->end(); it++) {
        ClearPool<releaseData>(it);
    }
    FreeNodes<releaseNode>(list);
}

#endif
