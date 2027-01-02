#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_draw.h"
#include "sdk/ee_qword.h"
#include <ee_vu0.h>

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
s32 func_00269200(ParticlePool<FireParticle> *, OBJWORK *);
OBJWORK *func_00268EA0(f32 *, f32 *, f32, f32, s32 *);
void func_0026BE90(OBJWORK *);
void func_0026BE80(void *);
void func_0026BE88(void *);
void func_0026A2D0(WorkList *);
FireParticle *func_002691B0(ParticlePool<FireParticle> *, FireParticle *);
}

struct FireLayer {
    f32 u, v, du, dv;
    FireLayer() {}
};

struct FireBParticle : CObject {
    s16 alpha;
    f32 size;
    sceVu0FVECTOR pos;
    FireLayer layers[2];
    f32 age;

    void InitLayer(s32 i) {
        f32 z = abFRand();
        f32 w = abFRand();
        layers[i].u = 1.0f;
        layers[i].v = 1.0f;
        layers[i].dv = -0.06f + w * 0.12f;
        layers[i].du = -0.06f + z * 0.12f;
    }
};

struct FireBCommand {
    u8 unk0[16];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    f32 size;
    u8 unk44[4];
    s16 active;
    u8 unk4A[6];

    struct Bounds : ParticleBounds {
        void SetMatrix(sceVu0FVECTOR *m) {
            matrix = (sceVu0FMATRIX *)m;
            count = 1;
        }
        void Enable() { enabled = 1; }
    } bounds;

    u8 unk80[0x10];
    s16 time, delay;
    s16 unk94, mode;
    f32 length, start, t;
};

// The pool owns a raw allocation. Its end iterator advances in 0x50-byte slots.
struct FireBWork {
    template <class T>
    struct iterator {
        T *ptr;
        iterator() {}
        iterator(T *p) : ptr(p) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(T *p) { ptr = p; return *this; }
    };

    typedef iterator<void> Cursor;
    Cursor data;
    iterator<FireBParticle> end;
    s32 capacity;
    u8 unk0C[4]; // 0x00269060 installs the free cursor after insertion.

    FireBWork() {
        data = Cursor(NULL);
        end.ptr = NULL;
        capacity = 0;
    }

    void Free() {
        if (data.ptr) {
            func_0026BEA0(data.ptr);
        }
        data = NULL;
        end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00268FE8(FireBWork *, s32);

struct FireBList {
    struct Node {
        FireBWork work;
        void *prev;
        void *next;
    };
    struct iterator {
        void *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        iterator operator++(int) {
            iterator old = *this;
            ptr = ((Node *)ptr)->next;
            return old;
        }
        iterator operator--(int) {
            iterator old = *this;
            ptr = ((Node *)ptr)->prev;
            return old;
        }
        iterator operator-(s32 n) {
            iterator it = *this;
            for (s32 i = 0; i < n; i++) {
                it--;
            }
            return it;
        }
        operator Node *() { return (Node *)ptr; }
        Node *operator->() { return (Node *)ptr; }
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

    void insert(iterator position, const FireBWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        ((Node *)it->prev)->next = it;
        ((Node *)it->next)->prev = it;
        capacity++;
    }

    void push_back(const FireBWork &x) {
        if (begin()) {
            insert(end() - 1, x);
        } else {
            iterator it = (Node *)getmem(sizeof(Node));
            it->work = x;
            it->prev = NULL;
            it->next = end();
            ((Node *)it->next)->prev = it;
            first = it;
            capacity++;
        }
    }

    void Reset(s32 size, s32 block) {
        init();
        for (; size > 0; size -= block) {
            {
                FireBWork x;
                push_back(x);
                x.Free();
            }
            func_00268FE8(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" void func_00243508(f32 *, f32 *, f32 *);

extern "C" {
FireBParticle *func_0026A118(ParticleStorage<FireBParticle> *, FireBParticle *);
}

typedef ParticleStorage<FireBParticle> FireSlots;

static inline FireSlots::Cursor operator-(const FireSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct FireBPool {
    FireBList list;
    FireBList::iterator current;
    s32 count;

    FireBParticle *Next(FireBParticle *top) {
        FireBParticle *p = NULL;
        while (current != list.end()) {
            p = (FireBParticle *)func_002691B0((ParticlePool<FireParticle> *)current.ptr,
                                               (FireParticle *)top);
            if (p) {
                break;
            }
            current++;
            top = FireSlots::Cursor(((FireSlots *)current.ptr)->data) - 1;
        }
        return p;
    }

    FireBParticle *Begin() {
        count = 0;
        current = list.begin();
        return Next(FireSlots::Cursor(((FireSlots *)&current->work)->data) - 1);
    }

    FireBParticle *Reserve(FireBParticle *top) {
        FireBParticle *p = NULL;
        bool active = current != list.end();
        if (active) {
            do {
                p = func_0026A118((FireSlots *)&current->work, top);
                if (p) break;
                current++;
                if (current.ptr == list.end().ptr) break;
                top = (FireBParticle *)current->work.data.ptr;
            } while (current != list.end());
        }
        return p;
    }

    FireBParticle *Reserve() {
        current = list.begin();
        FireBList::Node *node = current;
        FireBWork::Cursor top(node->work.data);
        return Reserve((FireBParticle *)top.ptr);
    }
};

extern "C" void func_0026A1A8(FireBPool *, OBJWORK *);

struct FireBState {
    u8 unk0[0x10];
    FireBPool pool;
    FireBCommand cmd;

    static void BuildBasis(sceVu0FMATRIX base, f32 *dir) {
        sceVu0FVECTOR axes[3];
        ((f32 *)0x70000000)[0] = 0;
        ((f32 *)0x70000000)[1] = -1;
        ((f32 *)0x70000000)[2] = 0.001f;
        ((f32 *)0x70000000)[3] = 0;
        func_00243508((f32 *)0x70000000, (f32 *)0x70000000, dir);
        ee_normalize_vf2(axes[0], (f32 *)0x70000000);
        ee_normalize_vf2(axes[1], dir);
        func_00243508(axes[2], axes[0], axes[1]);
        f32 *x = axes[0];
        f32 *y = axes[1];
        f32 *z = axes[2];
        ee_unit_matrix(base);
        ee_copy_basis_rows(base, x, y, z);
    }
};

extern "C" {
void func_00268190(FireBParticle *p, FireBCommand *cmd) {
    sceVu0FVECTOR offset;
    offset[0] = abFRand() + (-0.5f);
    offset[1] = abFRand() + (-0.5f);
    offset[2] = abFRand() + (-0.5f);
    offset[3] = 0.0f;
    f32 size = cmd->size;
    ee_scale_xyzw(p->pos, offset, size);
    ee_add_xyzw(p->pos, p->pos, cmd->pos);
    p->alpha = 0;
    p->age = 0.0f;
    p->size = size * 3.5f;
    p->InitLayer(0);
    p->InitLayer(1);
}

s32 func_002683D0(FireBParticle *p, FireBCommand *cmd) {
    ee_add_xyz(p->pos, p->pos, cmd->speed);
    p->size *= 0.996f;
    if (p->age < 1.0f) {
        p->age += 0.125f;
        p->alpha = p->age * 128.0f;
    } else if (p->age < 1.95f) {
        p->age += 0.025f;
        p->alpha = (2.0f - p->age) * 128.0f;
    } else {
        p->Delete();
        return 0;
    }
    // 0x00268498 reads each UV pair at +0x20 and advances the base by 16.
    struct LayerView {
        u8 prefix[0x20];
        FireLayer uv;
    };
    for (int i = 0; i < 2; i++) {
        LayerView *row = (LayerView *)((u8 *)p + i * sizeof(FireLayer));
        row->uv.u += row->uv.du;
        if (row->uv.u < 1.0f) row->uv.u += 1.0f;
        else if (row->uv.u > 2.0f) row->uv.u -= 1.0f;
        row->uv.v += row->uv.dv;
        if (row->uv.v < 1.0f) row->uv.v += 1.0f;
        else if (row->uv.v > 2.0f) row->uv.v -= 1.0f;
    }
    return 1;
}

void func_00268530(void *work, f32 length, f32 start) {
    FireBState *w = (FireBState *)work;
    f32 scale = length * (1.0f / 32);
    f32 *dir = w->cmd.speed;
    ee_normalize_vf2((f32 *)0x70000000, dir);
    ee_scale_xyzw(dir, (f32 *)0x70000000, scale);
    w->cmd.speed[3] = 0;
    w->cmd.time = 0;
    w->cmd.delay = w->cmd.size * 3.5f / scale * 0.4f;
    w->cmd.delay = w->cmd.delay < 24 ? w->cmd.delay : 24;
    w->cmd.length = length * 1.2f;
    w->cmd.start = start;
    w->cmd.t = 0;
}

void func_002685F8(CObjFireB *work, OBJWORK *objw, f32 *pos, f32 *direction,
                   f32 size, f32 speed, s32 *color, s32 mode) {
    FireBState *w = (FireBState *)work;
    ee_copy_qword(w->cmd.pos, pos);
    w->cmd.size = speed;
    w->cmd.active = 1;
    ee_copy_qword(w->cmd.color, color);
    w->cmd.mode = mode;
    ee_copy_qword(w->cmd.speed, direction);
    func_00268530(w, size, 0.0f);
    sceVu0FMATRIX &basis = *(sceVu0FMATRIX *)0x70000080;
    sceVu0FVECTOR *base = (sceVu0FVECTOR *)0x70000080;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)getmem(sizeof(sceVu0FMATRIX));
    objw->prim = mat;
    FireBState::BuildBasis(base, w->cmd.speed);
    basis[0][3] = basis[1][3] = basis[2][3] = 0;
    ee_translate_matrix(mat, *(sceVu0FMATRIX *)0x70000080, pos);
    w->pool.list.Reset(7 * 5, 7);
    w->cmd.bounds.min[0] = -speed * 1.25f;
    w->cmd.bounds.min[1] = -speed;
    w->cmd.bounds.min[2] = -speed * 1.25f;
    w->cmd.bounds.min[3] = 1;
    w->cmd.bounds.max[0] = speed * 1.25f;
    w->cmd.bounds.max[1] = speed + size;
    w->cmd.bounds.max[2] = speed * 1.25f;
    w->cmd.bounds.max[3] = 1;
    w->cmd.bounds.SetMatrix(mat);
    w->cmd.bounds.Enable();
}

void func_00269FE0(FireBPool *, OBJWORK *);

void func_00268A30(CObjFireB *work, OBJWORK *objw) {
    // Retail only fills the RGB components of entries 0 and 2.
    sceVu0IVECTOR color[7];
    color[0][0] = 255;
    color[0][1] = 96;
    color[0][2] = 64;
    color[2][0] = 32;
    color[2][1] = 128;
    color[2][2] = 255;
    s32 i = 0;
    while (!((objw->reg0 >> i) & 1)) {
        i++;
    }
    f32 length = objw->freg0;
    f32 *direction = objw->muki;
    f32 size = objw->freg1;
    func_002685F8(work, objw, objw->posi, direction, length, size, color[i], 0);
    objw->drmiref = objw->dreff = func_0026BE90;
    func_00269FE0(&((FireBState *)work)->pool, objw);
}

void func_00268B20(FireBState *w, OBJWORK *objw) {
    objw->freg3 = w->cmd.size;
    f32 &length = objw->freg2;
    if (w->cmd.t < 1.0f) {
        length = w->cmd.start + (w->cmd.length - w->cmd.start) * w->cmd.t;
        w->cmd.t += 0.027083332f;
    } else {
        length = w->cmd.length;
    }
    if (w->cmd.time-- <= 0) {
        w->cmd.time = w->cmd.delay;
        FireBParticle *p = w->pool.Reserve();
        if (p) func_00268190(p, &w->cmd);
    }
    w->cmd.bounds.max[1] = length + w->cmd.size;
    w->cmd.bounds.max[2] = w->cmd.bounds.max[0] = w->cmd.size * 1.25f;
    w->cmd.bounds.max[3] = 1.0f;
    func_0026A1A8(&w->pool, objw);
}

static inline s32 UpdateFireParticles(FireBPool *pool) {
    s32 active = 0;
    for (FireBParticle *p = pool->Begin(); p; p = pool->Next(p)) {
        active += func_002683D0(p, (FireBCommand *)((u8 *)pool + 0x30));
    }
    return active;
}

void func_00268CB0(FireBState *w, OBJWORK *objw) {
    if (!UpdateFireParticles(&w->pool)) {
        func_0026A2D0((WorkList *)&w->pool.list);
        func_0026BE88(w);
        abEraseObjwork(objw);
        func_0026BE80(objw->prim);
    }
}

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

void func_00268FE8(FireBWork *work, s32 n) {
    // The default particle constructs both texture layers before allocation.
    ((FireSlots *)work)->Reset(n);
}

void func_002690B0(ParticlePool<FireParticle> *pool, void *addr, ParticlePool<FireParticle> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireParticle *func_002691B0(ParticlePool<FireParticle> *pool, FireParticle *top) {
    return pool->Next(top);
}

extern void *D_3FBEB8;
void func_0025E7A0(CGifPacket *, void *);
bool func_0025EB48(void *, void *, void *, CGifPacket *);
}

struct FireBDraw {
    typedef FireParticle Particle;
    typedef void ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_002690B0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBEB8; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_002691B0(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0025E7A0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0025EB48(p, cmd, model, pp);
    }
};

extern "C" s32 func_00269200(ParticlePool<FireParticle> *work, OBJWORK *objw) {
    ParticleDraw<FireBDraw, 5, 9, 0x70000260, 0x70000280, 0x1910, 0x230> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00269FE0(FireBPool *pool, OBJWORK *objw) {
    for (FireBParticle *p = pool->Begin(); p; p = pool->Next(p)) {
        func_002683D0(p, (FireBCommand *)((u8 *)pool + 0x30));
    }
    objw->bun0 = 1;
}

FireBParticle *func_0026A118(FireSlots *pool, FireBParticle *top) {
    FireSlots::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    FireBParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The first halfword is CObject's reservation flag.
    *(u16 *)addr = 1;
    return addr;
}

void func_0026A1A8(FireBPool *pool, OBJWORK *objw) {
    for (FireBParticle *p = pool->Begin(); p; p = pool->Next(p)) {
        func_002683D0(p, (FireBCommand *)((u8 *)pool + 0x30));
    }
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

void func_0026A3B0(ParticleStorage<FireSlot> *pool, s32 n) {
    pool->Reset(n);
}

FireSlot *func_0026A458(ParticleStorage<FireSlot> *pool, FireSlot *top) {
    ParticleStorage<FireSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    FireSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The first halfword is CObject's reservation flag.
    *(u16 *)addr = 1;
    return addr;
}

FireSlot *func_0026A4E8(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}

void func_0026A538(ParticleStorage<FireSlot> *pool, s32 n) {
    pool->Reset(n);
}

FireSlot *func_0026A5E0(ParticleStorage<FireSlot> *pool, FireSlot *top) {
    ParticleStorage<FireSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    FireSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The first halfword is CObject's reservation flag.
    *(u16 *)addr = 1;
    return addr;
}

void func_0026A670(ParticlePool<FireSlot> *pool, void *addr, ParticlePool<FireSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireSlot *func_0026A770(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_0026A7C0(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" {
void func_0026BD50(void *ptr) {
    freemem(ptr);
}

void func_0026BD58(void *ptr) {
    freemem(ptr);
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

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0026BF68(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0026BF70(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
