#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"

#include "abe/ab_ripple_draw.h"
#include "abe/ab_random.h"

extern "C" {
#include "nakano/objfunc.h"
}

typedef RippleParticle HamonParticle;
typedef ParticlePool<HamonParticle> HamonPool;

typedef ParticleStorage<HamonParticle> HamonWork;
extern "C" void func_00272418(void *);
extern "C" void func_002539B0(HamonWork *, s32);

struct HamonList {
    struct Node {
        HamonWork work;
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
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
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

    void insert(iterator position, const HamonWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const HamonWork &x) {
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
                HamonWork x;
                x.data = x.end = NULL;
                x.capacity = 0;
                push_back(x);
                if (x.data.ptr) {
                    func_00272418(x.data.ptr);
                }
                x.data = x.end = NULL;
                x.capacity = 0;
            }
            func_002539B0(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct HamonCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR normal;
};

class CObjHamonB {
public:
    HamonList list;
    HamonList::iterator current;
    u8 unk28[8];
    HamonCommand command;
    struct {
        u8 unk00[0x20];
        s16 enable;
        u8 unk22[0x1E];
        void Disable() { enable = 0; }
    } clip;
    s16 counter;
    u8 unkB2[0xE];

    static CObjHamonB *m_instance;
    static CObjHamonB *Instance();
    static bool Create(OBJWORK *&objw, CObjHamonB *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHamonB *)getmem(sizeof(CObjHamonB));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 59;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
    static void Enable();
    static void OnDrEff(OBJWORK *objw);
};

extern "C" void func_00272500(CObjHamonB *, OBJWORK *);
extern "C" s32 func_00253C38(CObjHamonB *, OBJWORK *);
extern "C" void abAlphaFill(int);

extern "C" void func_00272200(CObjHamonB *);
extern "C" HamonParticle *func_00253A58(HamonWork *, HamonParticle *);

CObjHamonB *CObjHamonB::m_instance;

inline CObjHamonB *CObjHamonB::Instance() {
    OBJWORK *objw;
    if (m_instance) {
        return m_instance;
    }
    if (!Create(objw, m_instance)) {
        return NULL;
    }
    objw->dreff = OnDrEff;
    objw->drmiref = OnDrEff;
    func_00272200(m_instance);
    return m_instance;
}

static inline HamonParticle *ReserveParticle(CObjHamonB *work, HamonParticle *top) {
    HamonParticle *p = NULL;
    bool active = work->current != work->list.end();
    if (active) {
        do {
            p = func_00253A58(&work->current->work, top);
            if (p) break;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

static inline void InitParticle(HamonParticle *p, HamonCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    ee_copy_qword(p->normal, cmd->normal);
    p->size = 0.0f;
    p->speed = abFRand() * (1.2f - 0.7f) + 0.7f;
    p->alpha = cmd->color[3];
}

extern "C" void abSetHamonB(sceVu0FVECTOR pos, sceVu0FVECTOR normal, s32 alpha) {
    CObjHamonB *work = CObjHamonB::Instance();
    if (work) {
        work->current = work->list.begin();
        HamonParticle *p = ReserveParticle(work, HamonWork::Cursor(work->current->work.data));
        if (p) {
            ee_copy_qword(work->command.pos, pos);
            ee_copy_qword(work->command.normal, normal);
            work->command.color[3] = alpha;
            InitParticle(p, &work->command);
        }
    }
}

extern "C" void func_002709E8(ParticleStorage<HamonParticle> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" HamonParticle *func_00270A90(ParticleStorage<HamonParticle> *pool, HamonParticle *top) {
    ParticleStorage<HamonParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    HamonParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_00270B20(HamonPool *pool, void *addr, HamonPool *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" HamonParticle *func_00270C20(HamonPool *pool, HamonParticle *top) {
    return pool->Next(top);
}

extern "C" s32 func_00270C70(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_00272200(CObjHamonB *work) {
    work->command.color[0] = 128;
    work->command.color[1] = 128;
    work->command.color[2] = 128;
    work->counter = 0;
    work->list.Reset(12, 25);
    work->clip.Disable();
}

extern "C" void func_00272418(void *ptr) {
    freemem(ptr);
}

void CObjHamonB::OnDrEff(OBJWORK *objw) {
    func_00272500((CObjHamonB *)objw->work, objw);
}

extern "C" void func_00272430(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002724D0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002724F0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002724F8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}

extern "C" void func_00272500(CObjHamonB *work, OBJWORK *objw) {
    func_00253C38(work, objw);
    abAlphaFill(0);
}
