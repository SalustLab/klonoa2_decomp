#include "sdk/ee_qword.h"
#include "abe/ab_shibuki_a.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct CObjShibukiB : CObjShibukiA {
    f32 m_speed;
    s16 m_life;
    s16 m_create_num;
};

extern "C" void func_002B65D8(CObjShibukiA *, f32 *, f32, f32, f32, s32 *);
extern "C" void func_002B8800(void *);
extern "C" void func_002B87F8(void *);
extern "C" void func_002B9560(void *);
extern "C" void func_002B9568(OBJWORK *);

template <class T, void (*release)(void *)>
struct ShibukiPool : ParticleStorage<T> {
    ShibukiPool() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            release(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

typedef ShibukiPool<CParticleShibukiA, func_002B8800> ParticleSlots;
typedef ShibukiPool<CObjShibukiB, func_002B9560> ObjectSlotsB;
extern "C" void func_002B73D0(ParticleSlots *, s32);
extern "C" void func_002B93B0(ObjectSlotsB *, s32);

template <class Pool, void (*reset)(Pool *, s32)>
struct ShibukiList {
    struct Node {
        Pool work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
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

    void insert(iterator position, const Pool &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const Pool &x) {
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
                Pool x;
                push_back(x);
                x.Free();
            }
            reset(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

typedef ShibukiList<ParticleSlots, func_002B73D0> ShibukiParticleList;
typedef ShibukiList<ObjectSlotsB, func_002B93B0> ShibukiBList;

extern "C" CObjShibukiB *func_002B9480(ObjectSlotsB *, CObjShibukiB *);

extern "C" CObjShibukiB *func_002B9510(ParticlePool<CObjShibukiB> *, CObjShibukiB *);

class CObjShibukiBManager {
public:
    ShibukiBList list;
    ShibukiBList::iterator current;
    s32 count;

    typedef ObjectSlotsB::Cursor Cursor;
    friend Cursor operator-(const Cursor &it, s32 n) { return it.ptr - n; }

    CObjShibukiB *Next(CObjShibukiB *top) {
        CObjShibukiB *p = NULL;
        while (current != list.end()) {
            p = func_002B9510((ParticlePool<CObjShibukiB> *)&current->work, top);
            if (p)
                break;
            current++;
            top = Cursor(current->work.data) - 1;
        }
        return p;
    }

    CObjShibukiB *Begin() {
        count = 0;
        current = list.begin();
        return Next(Cursor(current->work.data) - 1);
    }

    static CObjShibukiBManager *m_instance;
    static void Initialize();
    void Create(f32 *pos, f32 area, f32 speed, f32 gravity, s32 life, s32 create_num);

    CObjShibukiB *Reserve() {
        current = list.begin();
        ObjectSlotsB::Cursor start = current->work.data;
        CObjShibukiB *top = start;
        CObjShibukiB *p = NULL;
        bool available = current != list.end();
        if (available) {
            do {
                p = func_002B9480(&current->work, top);
                if (p) {
                    break;
                }
                current++;
                if (current == list.end()) {
                    break;
                }
                top = current->work.data;
            } while (current != list.end());
        }
        return p;
    }

    static bool Create(OBJWORK *&objw, CObjShibukiBManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjShibukiBManager *)getmem(sizeof(CObjShibukiBManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 41;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjShibukiBManager *CObjShibukiBManager::m_instance = NULL;

extern "C" void func_002B8C50(CObjShibukiBManager *);

extern "C" void func_002B88D0(CObjShibukiB *obj, f32 *pos, f32 area, f32 speed, f32 gravity, s32 life, s32 create_num) {
    CIVector color(160, 160, 160, 128);
    obj->m_life = life;
    obj->m_create_num = create_num << 8;
    obj->m_speed = -8.0f;
    func_002B65D8(obj, pos, area, speed, gravity, &color.x);
}

struct ShibukiCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    f32 m_speed;
    f32 m_area;
    f32 m_gravity;
    f32 m_zoom_spd;
};

struct ShibukiParticle;
struct ShibukiBPacket;
extern "C" s32 func_002B60C8(ShibukiParticle *, ShibukiCommand *);
extern "C" void func_002B6930(CObjShibukiA *);
template <>
CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *top);

static inline ParticleSlots::Cursor operator-(const ParticleSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct ShibukiParticles {
    ShibukiParticleList m_list;
    ShibukiParticleList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    ShibukiCommand m_cmd;

    CParticleShibukiA *Next(CParticleShibukiA *top) {
        CParticleShibukiA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleShibukiA> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = ParticleSlots::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleShibukiA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(ParticleSlots::Cursor(m_cursor->work.data) - 1);
    }
};

extern "C" void func_002B8920(CObjShibukiB *obj, ShibukiBPacket *packet) {
    ShibukiParticles *work = (ShibukiParticles *)obj;
    work->m_cmd.m_posi[1] -= obj->m_speed;
    obj->m_speed += 0.01f;
    work->m_cmd.m_zoom_spd *= 0.985f;
    obj->m_create_num -= 128;
    if (obj->m_create_num < 256) {
        obj->m_create_num = 256;
    }
    s32 alive = 0;
    for (CParticleShibukiA *p = work->Begin(); p; p = work->Next(p)) {
        func_002B60C8((ShibukiParticle *)p, &work->m_cmd);
        alive++;
    }
    if (--obj->m_life < 0) {
        if (!alive) {
            ClearWork<func_002B8800, func_002B87F8>((WorkList *)obj);
            obj->Delete();
        }
    } else {
        for (s32 i = 0; i < (obj->m_create_num >> 8); i++) {
            func_002B6930(obj);
        }
    }
}

extern "C" CObjShibukiBManager *func_002B8BA8() {
    if (CObjShibukiBManager::m_instance) {
        return CObjShibukiBManager::m_instance;
    }
    OBJWORK *objw;
    if (!CObjShibukiBManager::Create(objw, CObjShibukiBManager::m_instance)) {
        return NULL;
    }
    objw->dreff = func_002B9568;
    objw->drmiref = func_002B9568;
    func_002B8C50(CObjShibukiBManager::m_instance);
    return CObjShibukiBManager::m_instance;
}

void CObjShibukiBManager::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002B8C50(CObjShibukiBManager *manager) {
    manager->list.Reset(75, 25);
}

void CObjShibukiBManager::Create(f32 *pos, f32 area, f32 speed, f32 gravity, s32 life, s32 create_num) {
    CObjShibukiB *obj = Reserve();
    if (obj) {
        func_002B88D0(obj, pos, area, speed, gravity, life, create_num);
    }
}

extern "C" void func_002B8F30(CObjShibukiBManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_002B8F40(CObjShibukiBManager *manager, OBJWORK *objw) {
}

struct ShibukiBPacket {
    u8 unk[0x30];
    sceVu0FVECTOR pos;
    u8 data[0xB0];
};

struct ShibukiWork;
extern "C" void func_002B6A20(ShibukiWork *, void *);

extern "C" void func_002B8F48(CObjShibukiBManager *manager, OBJWORK *objw) {
    ShibukiBPacket packet;
    for (CObjShibukiB *p = manager->Begin(); p; p = manager->Next(p)) {
        func_002B8920(p, &packet);
    }
}

extern "C" void func_002B9060(CObjShibukiBManager *manager, OBJWORK *objw) {
    ShibukiBPacket packet;
    for (CObjShibukiB *p = manager->Begin(); p; p = manager->Next(p)) {
        ee_copy_qword(packet.pos, p->data + 0x50);
        func_002B6A20((ShibukiWork *)p, &packet);
    }
}

extern "C" void abSetShibukiB(f32 *pos) {
    CObjShibukiBManager *manager = func_002B8BA8();
    if (manager) {
        manager->Create(pos, 90.0f, 16.0f, 0.15f, 15, 5);
    }
}

extern "C" void abSetShibukiB2(f32 *pos, f32 area, f32 speed, f32 gravity, s32 life, s32 create_num) {
    CObjShibukiBManager *manager = func_002B8BA8();
    if (manager) {
        manager->Create(pos, area, speed, gravity, life, create_num);
    }
}

extern "C" CParticleShibukiA *func_002B9280(ParticlePool<CParticleShibukiA> *pool, CParticleShibukiA *top) {
    return pool->Next(top);
}

extern "C" void func_0031DA88(void *);
extern "C" void func_002B92D0(WorkList *list, s32 flags) {
    FreeNodes<func_002B87F8>(list);
    ClearPool<func_002B8800>(&list->root);
    if (flags & 1) {
        func_0031DA88(list);
    }
}

extern "C" void func_002B8558(WorkList *, s32);
extern "C" void func_002B9398(WorkList *list, s32 flags) {
    func_002B8558(list, flags);
}

void thunk_FUN_002b8558(WorkList *, s32);
void thunk_FUN_002b8558(ShibukiParticleList *, s32);

extern "C" void func_002B93A0(ShibukiParticleList *list, s32 flags) {
    thunk_FUN_002b8558((WorkList *)list, flags);
}

void thunk_FUN_002b8558(CObjShibukiB *obj, s32 flags) {
    thunk_FUN_002b8558((ShibukiParticleList *)obj, flags);
}

static inline void InitEmptyObject(CObjShibukiB *obj) {
    ShibukiParticleList *list = (ShibukiParticleList *)obj;
    list->root.work.data = list->root.work.end = NULL;
    list->root.work.capacity = 0;
    list->init();
}

extern "C" void func_002B93B0(ObjectSlotsB *pool, s32 n) {
    CObjShibukiB initial;
    InitEmptyObject(&initial);
    pool->Allocate(n, initial);
    pool->end = pool->data.ptr + n;
    pool->free = pool->data;
    for (ObjectSlotsB::Cursor p(pool->data); p != pool->End(); p++) {
        p->Delete();
    }
    thunk_FUN_002b8558(&initial, 2);
}

extern "C" CObjShibukiB *func_002B9480(ObjectSlotsB *pool, CObjShibukiB *top) {
    ParticleStorage<CObjShibukiB>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CObjShibukiB *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The CObject base follows the 0xB0-byte particle work.
    *(u16 *)((u8 *)addr + 0xB0) = 1;
    return addr;
}

extern "C" CObjShibukiB *func_002B9510(ParticlePool<CObjShibukiB> *pool, CObjShibukiB *top) {
    return pool->Next(top);
}

extern "C" void func_002B9560(void *data) {
    freemem(data);
}

extern "C" void func_002B9568(OBJWORK *objw) {
    func_002B9060((CObjShibukiBManager *)objw->work, objw);
}

extern "C" void func_002B9578(void *node) {
    freemem(node);
}

extern "C" void func_002B9580(void *data) {
    freemem(data);
}
