#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
}

class CParticleTakiA : public CObject {
public:
    u8 unk02[0x152];
    f32 m_width;
    u8 unk158[0x48];
} __attribute__((aligned(16)));

extern "C" void func_0029B3A0(void *);

struct TakiWork {
    struct Cursor {
        CParticleTakiA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleTakiA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    TakiWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0029B3A0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002D1E50(TakiWork *, s32);

struct TakiList {
    struct Node {
        TakiWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ptr->next;
            return old;
        }
        iterator operator--(int) {
            iterator old = *this;
            ptr = ptr->prev;
            return old;
        }
        iterator operator-(s32 n) {
            iterator it = *this;
            for (s32 i = 0; i < n; i++) {
                it--;
            }
            return it;
        }
        operator Node *() { return ptr; }
        Node *operator->() { return ptr; }
    };

    Node root;
    iterator first;
    iterator last;
    s32 capacity;
    iterator begin() { return first; }
    iterator end() { return &root; }

    void init() {
        first = NULL;
        last = &root;
        capacity = 0;
    }

    void insert(iterator position, const TakiWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const TakiWork &x) {
        if (begin()) {
            insert(end() - 1, x);
        } else {
            iterator it = (Node *)getmem(sizeof(Node));
            it->work = x;
            it->prev = NULL;
            it->next = end();
            it->next->prev = it;
            first = it;
            capacity++;
        }
    }

    void Reset(s32 size, s32 block) {
        init();
        for (; size > 0; size -= block) {
            {
                TakiWork x;
                push_back(x);
                x.Free();
            }
            func_002D1E50(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

class CObjTakiA {
public:
    TakiList m_list;
    u8 unk24[0xFC];
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    static CObjTakiA *m_instance;
    static bool Create(OBJWORK *&objw, CObjTakiA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjTakiA *)getmem(sizeof(CObjTakiA));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 39;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

s32 D_3FC058 = 1;
CObjTakiA *CObjTakiA::m_instance = NULL;

extern "C" void func_002D0280(CGifPacket *pp) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002D1FB0(OBJWORK *);
extern "C" void func_002D0980(CObjTakiA *);

extern "C" CObjTakiA *func_002D08D8() {
    OBJWORK *objw;
    if (CObjTakiA::m_instance) {
        return CObjTakiA::m_instance;
    }
    if (!CObjTakiA::Create(objw, CObjTakiA::m_instance)) {
        return NULL;
    }
    objw->dreff = func_002D1FB0;
    objw->drmiref = func_002D1FB0;
    func_002D0980(CObjTakiA::m_instance);
    return CObjTakiA::m_instance;
}

extern "C" void func_002D0978() {
    CObjTakiA::m_instance = NULL;
}

extern "C" void func_002D0980(CObjTakiA *work) {
    work->m_list.Reset(30, 1);
    work->m_clip.Disable();
}

extern "C" CParticleTakiA *func_002D0B78(CObjTakiA *work, sceVu0FVECTOR *line, s32 end);
extern "C" void abRegistShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);

extern "C" void abSetTakiA(sceVu0FVECTOR *line, s32 end, sceVu0IVECTOR color) {
    CObjTakiA *work = func_002D08D8();
    if (work) {
        CParticleTakiA *p = func_002D0B78(work, line, end);
        sceVu0FVECTOR pos;
        ee_add_xyzw(pos, line[end - 3], line[end - 2]);
        ee_scale_xyzw(pos, pos, 0.5f);
        abRegistShibukiA(pos, p->m_width * 0.75f, _sqrt(p->m_width), p->m_width * 0.003f, color);
    }
}

extern "C" void abDeleteTakiA() {
}

struct TakiVertex {
    sceVu0FVECTOR v;
    TakiVertex() {}
};

extern "C" void abLoadTakiA(void *buf, s32 *color) {
    TakiVertex line[20];
    s16 *data = (s16 *)buf;
    s32 count = *data++;
    for (s32 i = 0; i < count; i++) {
        s32 n = *data++;
        for (s32 j = 0; j < n; j++) {
            for (s32 k = 0; k < 3; k++) {
                line[j].v[k] = *data * (1.0f / 32.0f) * 16.0f;
                if (D_3FC058) {
                    D_3FC058 = 0;
                }
                data++;
            }
            line[j].v[3] = 1.0f;
        }
        abSetTakiA((sceVu0FVECTOR *)line, n, color);
    }
}

template void CObjwork<CParticleTakiA>::CopyToSPAD(void *, CObjwork<CParticleTakiA> *);

extern "C" CParticleTakiA *func_002D0F30(ParticlePool<CParticleTakiA> *pool, CParticleTakiA *top) {
    return pool->Next(top);
}

extern "C" void func_002D1FA8(void *p) {
    freemem(p);
}

extern "C" void func_002D0F80(CObjTakiA *, OBJWORK *);

extern "C" void func_002D1FB0(OBJWORK *objw) {
    func_002D0F80((CObjTakiA *)objw->work, objw);
}

extern "C" void func_002D2FD8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002D3078(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void hSeKeyOn3(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002D30A8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
