#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include <ee_ftoi0.h>
#include <ee_vu0.h>
#include "abe/ab_packet.h"
#include "abe/ab_particle_draw.h"

extern "C" {
#include <ee_qword.h>
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

struct RikriVertex {
    sceVu0FVECTOR v;
    RikriVertex() {}
};

class CParticleRikriStoneA : public CObject {
public:
    static void Initialize();
    f32 rot[2];
    f32 spin[2];
    f32 scale;
    sceVu0FVECTOR pos;
    RikriVertex vertex[3];
    sceVu0FVECTOR speed;
} __attribute__((aligned(16)));

struct RikriCommand {
    u8 unk00[0x10];
    sceVu0FVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FMATRIX camrev;
    sceVu0FMATRIX wsm;
};

extern "C" void func_002B2608(void *);

struct RikriWork : ParticleStorage<CParticleRikriStoneA> {
    RikriWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002B2608(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002B1248(ParticleStorage<CParticleRikriStoneA> *, s32);

struct RikriList {
    struct Node {
        RikriWork work;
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
        bool operator!=(const iterator &it) { return ptr != it.ptr; }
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

    void insert(iterator position, const RikriWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const RikriWork &x) {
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
                RikriWork x;
                push_back(x);
                x.Free();
            }
            func_002B1248(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjRikriStoneA {
    RikriList list;
    RikriList::iterator current;
    s32 count;
    RikriCommand cmd;
    ParticleBounds clip;
    u8 unk120[0x10];
    f32 scale;
    s16 timer;

    static void Initialize();

    static bool Create(OBJWORK *&objw, CObjRikriStoneA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjRikriStoneA *)getmem(sizeof(CObjRikriStoneA));
        objw->stat0 = 6;
        objw->stat1 = 52;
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

void CParticleRikriStoneA::Initialize() {
}

extern "C" void func_002AFA08(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

static inline void ClearXY(sceVu0FVECTOR v) {
    v[0] = 0.0f;
    v[1] = 0.0f;
}

extern "C" void func_002AFAF0(sceVu0FVECTOR out) {
    ((f32 *)0x70000000)[3] = ((f32 *)0x70000000)[2] = 1.0f;
    ClearXY((f32 *)0x70000000);
    ee_unit_matrix((sceVu0FVECTOR *)0x70000080);
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 a = abFRand() * M_TWOPIf + (-M_PIf);
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 a = abFRand() * M_TWOPIf + (-M_PIf);
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    f32 *direction = (f32 *)0x70000000;
    ee_apply_matrix((f32 *)0x70000000, (sceVu0FVECTOR *)0x70000080, (f32 *)0x70000000);
    direction[1] -= 0.3f;
    direction[3] = 0.0f;
    ee_scale_xyzw(out, (f32 *)0x70000000, abFRand() * 2.0f + 2.0f);
}

extern "C" void func_002AFEF0(CParticleRikriStoneA *p, RikriCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    f32 angles[3] = { abFRand() * -2.6179934f, 0, abFRand() * 2.6179934f };
    RikriVertex *v = p->vertex;
    for (int i = 0; i < 3; i++, v++) {
        f32 c = _cos(angles[i]);
        f32 s = _sin(angles[i]);
        v->v[0] = c;
        v->v[1] = s;
        v->v[2] = 0;
        v->v[3] = 1;
    }
    ee_copy_qword(p->speed, cmd->speed);
    p->scale = abFRand() + 2.0f;
    for (int i = 0; i < 2; i++) {
        f32 base = -M_PIf;
        p->rot[i] = abFRand() * M_TWOPIf + base;
        f32 offset = 0.1f;
        f32 spin = abFRand() * 0.4f + offset;
        if (!(abRand() & 1)) spin = -spin;
        p->spin[i] = spin;
    }
}

extern "C" bool func_002B01A8(CParticleRikriStoneA *p, RikriCommand *cmd) {
    ee_add_xyzw(p->pos, p->pos, p->speed);
    p->speed[1] += 0.06f;
    for (int i = 0; i < 2; i++) {
        p->rot[i] += p->spin[i];
        if (p->rot[i] > M_PIf) p->rot[i] -= M_TWOPIf;
        else if (p->rot[i] < -M_PIf) p->rot[i] += M_TWOPIf;
    }
    return true;
}

// The store at 0x002B07F4 precedes three XYZ writes in each 0x40-byte packet.
struct RikriTriangle {
    sceVu0IVECTOR rgba;
    sceVu0IVECTOR xyz[3];
};

struct RikriModel {
    RikriTriangle *cursor;

    bool MakePacket(RikriVertex *vertex, s32 *rgba) {
        s32 visible = 0;
        ee_emit_rgba(cursor->rgba, rgba);
        for (sceVu0IVECTOR *v = cursor->xyz; v < cursor->xyz + 3; v++, vertex++) {
            abVu0RotTransPers(*v, (sceVu0FVECTOR *)0x70000080, vertex->v, 0);
            (*v)[3] = 0;
            if (((*v)[0] | (*v)[1] | ((*v)[2] >> 4)) >> 16) return false;
            s32 inside = (*v)[0] > 0x6800 && (*v)[0] < 0x9800 && (*v)[1] > 0x7500 && (*v)[1] < 0x8B00;
            visible = (visible >> 1) | (inside << 1);
        }
        if (visible) cursor++;
        return visible != 0;
    }
};

extern "C" bool func_002B0240(CParticleRikriStoneA *p, RikriCommand *cmd, void *model, CGifPacket *pp) {
    ee_unit_matrix((sceVu0FVECTOR *)0x70000080);
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 a = p->rot[0];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x70000080;
        f32 a = p->rot[1];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    ee_mul_matrix((sceVu0FVECTOR *)0x700000C0, cmd->camrev, (sceVu0FVECTOR *)0x70000080);
    f32 *dir = (f32 *)0x70000000;
    ((f32 *)0x70000010)[0] = 0;
    ((f32 *)0x70000010)[1] = 0;
    ((f32 *)0x70000010)[2] = 1;
    ((f32 *)0x70000010)[3] = 1;
    ee_apply_matrix((f32 *)0x70000000, (sceVu0FVECTOR *)0x700000C0, (f32 *)0x70000010);
    dir[2] *= dir[2];
    ((f32 *)0x70000020)[2] = ((f32 *)0x70000020)[1] = ((f32 *)0x70000020)[0] = 255.0f;
    ((f32 *)0x70000020)[3] = cmd->color[3] > 10.0f ? 128.0f : cmd->color[3] * 12.8f;
    f32 z = ((f32 *)0x70000000)[2];
    ee_blend_xyzw((f32 *)0x70000010, (f32 *)0x70000020, cmd->color, z, 1.0f - z);
    ee_ftoi0((s32 *)0x70000040, (f32 *)0x70000010);
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x700000C0;
    ee_unit_matrix((sceVu0FVECTOR *)0x700000C0);
    mat[0][0] = (*(sceVu0FMATRIX *)0x700000C0)[1][1] = (*(sceVu0FMATRIX *)0x700000C0)[2][2] = p->scale;
    ee_mul_matrix((sceVu0FVECTOR *)0x70000080, (sceVu0FVECTOR *)0x70000080, (sceVu0FVECTOR *)0x700000C0);
    ee_translate_matrix((sceVu0FVECTOR *)0x70000080, (sceVu0FVECTOR *)0x70000080, p->pos);
    ee_mul_matrix((sceVu0FVECTOR *)0x70000080, cmd->wsm, (sceVu0FVECTOR *)0x70000080);
    // Only a visible triangle advances the cursor, but the particle always returns true.
    ((RikriModel *)model)->MakePacket(p->vertex, (s32 *)0x70000040);
    return true;
}

// 0x002B08D8 fills 336 consecutive velocity vectors at 0x003BCFE0.
extern sceVu0FVECTOR D_3BCFE0[336];

void CObjRikriStoneA::Initialize() {
    for (int i = 0; i < 336; i++) {
        func_002AFAF0(D_3BCFE0[i]);
    }
}

extern "C" {
void func_002B13F0(CObjRikriStoneA *, OBJWORK *);
void func_002B1600(OBJWORK *);
void func_002B25F8(OBJWORK *);
CParticleRikriStoneA *func_002B1310(ParticleStorage<CParticleRikriStoneA> *, CParticleRikriStoneA *);

static inline CParticleRikriStoneA *SearchParticle(CObjRikriStoneA *work, CParticleRikriStoneA *top) {
    CParticleRikriStoneA *p = NULL;
    bool hasPool = work->current != work->list.end();
    if (hasPool) {
        do {
            p = func_002B1310(&work->current->work, top);
            if (p) return p;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

static inline CParticleRikriStoneA *ReserveFirst(CObjRikriStoneA *work) {
    work->current = work->list.begin();
    return SearchParticle(work, ParticleStorage<CParticleRikriStoneA>::Cursor(work->current->work.data));
}

void func_002B0920(CObjRikriStoneA *work, f32 *pos, s32 *color) {
    ee_copy_qword(work->cmd.pos, pos);
    ee_itof0_vf2(work->cmd.color, color);
    work->cmd.color[3] = 31.5f;
    work->scale = 0;
    work->timer = 0;
    ParticleBounds *clip = &work->clip;
    work->list.Reset(336, 42);
    work->clip.min[2] = work->clip.min[1] = work->clip.min[0] = -150.0f;
    work->clip.min[3] = 1.0f;
    work->clip.max[2] = work->clip.max[1] = work->clip.max[0] = 150.0f;
    work->clip.max[3] = 1.0f;
    clip->matrix = NULL;
    clip->count = 1;
    clip->enabled = 1;
    CParticleRikriStoneA *p = ReserveFirst(work);
    sceVu0FVECTOR *speed = D_3BCFE0;
    for (; p; p = SearchParticle(work, p)) {
        ee_copy_qword(work->cmd.speed, *speed++);
        func_002AFEF0(p, &work->cmd);
    }
}

void func_0023C5D0(f32 *, s32);

void func_002B0C90(CObjRikriStoneA *work, OBJWORK *objw) {
    if (++work->timer > 10) {
        work->cmd.color[3] -= 0.4f;
        if (work->cmd.color[3] < 0.4f && objw) objw->bun0 = 2;
        work->scale += work->cmd.color[3] * 0.075f;
    } else {
        work->scale += 12.0f;
    }
    ee_unit_matrix(work->cmd.camrev);

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[2];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[0];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = work->cmd.camrev;
        sceVu0FVECTOR *src = work->cmd.camrev;
        f32 angle = -GameGbl.cam.ang[1];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    ee_copy_matrix(work->cmd.wsm, GameGbl.wsm);
    func_002B13F0(work, objw);
}

void func_002B1090(CObjRikriStoneA *work, OBJWORK *objw) {
    func_002B1600(objw);
}

s32 func_002B1758(CObjRikriStoneA *, OBJWORK *);
void abDrawFlaer(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32);

void func_002B1098(CObjRikriStoneA *work, OBJWORK *objw) {
    func_002B1758(work, objw);
    ee_ftoi0((s32 *)0x70000050, work->cmd.color);
    volatile s32 *spad = (volatile s32 *)0x70000000;
    s32 alpha = spad[0x5C / 4];
    spad[0x5C / 4] = 0;
    ((s32 *)0x70000040)[0] = 255;
    ((s32 *)0x70000040)[1] = 255;
    ((s32 *)0x70000040)[2] = 255;
    ((s32 *)0x70000040)[3] = alpha << 3;
    // Retail reads scale after clearing the converted alpha at scratchpad +0x5C.
    abDrawFlaer(objw->posi, *(volatile f32 *)&work->scale, (s32 *)0x70000040, (s32 *)0x70000050, -60.0f);
}

void func_002B1138(f32 *pos, s32 index) {
    sceVu0IVECTOR colors[3];
    colors[0][1] = colors[0][0] = 96;
    colors[0][2] = 0;
    colors[1][0] = 0;
    colors[1][1] = 0;
    colors[1][2] = 255;
    colors[2][0] = 255;
    colors[2][1] = 0;
    colors[2][2] = 0;
    OBJWORK *objw;
    CObjRikriStoneA *work;
    if (CObjRikriStoneA::Create(objw, work, pos)) {
        objw->dreff = func_002B25F8;
        objw->drmiref = func_002B25F8;
        func_002B0920(work, pos, colors[index]);
        func_0023C5D0(pos, index);
    }
}
}

extern "C" void func_002B1248(ParticleStorage<CParticleRikriStoneA> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleRikriStoneA *func_002B1310(ParticleStorage<CParticleRikriStoneA> *pool, CParticleRikriStoneA *top) {
    ParticleStorage<CParticleRikriStoneA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleRikriStoneA *addr = p;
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

typedef ParticlePool<CParticleRikriStoneA> RikriPool;
extern "C" CParticleRikriStoneA *func_002B13A0(RikriPool *pool, CParticleRikriStoneA *top) {
    return pool->Next(top);
}

extern "C" ParticleSlot<0x70> *func_0029CBB8(ParticlePool<ParticleSlot<0x70> > *, ParticleSlot<0x70> *);

typedef ParticleStorage<CParticleRikriStoneA>::Cursor CParticleRikriStoneACursor;

static inline CParticleRikriStoneA *NextParticle(CObjRikriStoneA *work, CParticleRikriStoneA *top) {
    CParticleRikriStoneA *p = NULL;
    while (work->current != work->list.end()) {
        p = (CParticleRikriStoneA *)func_0029CBB8((ParticlePool<ParticleSlot<0x70> > *)work->current.ptr, (ParticleSlot<0x70> *)top);
        if (p) break;
        work->current++;
        top = CParticleRikriStoneACursor(CParticleRikriStoneACursor(((ParticleStorage<CParticleRikriStoneA> *)work->current.ptr)->data).ptr - 1);
    }
    return p;
}

static inline CParticleRikriStoneA *FirstParticle(CObjRikriStoneA *work) {
    work->count = 0;
    work->current = work->list.begin();
    return NextParticle(work, CParticleRikriStoneACursor(CParticleRikriStoneACursor(((ParticleStorage<CParticleRikriStoneA> *)work->current.ptr)->data).ptr - 1));
}

extern "C" void func_002B13F0(CObjRikriStoneA *work, OBJWORK *) {
    for (CParticleRikriStoneA *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        func_002B01A8(p, &work->cmd);
    }
}

extern "C" {
void func_002B1510(void *ptr) {
    freemem(ptr);
}

void func_002B1518(WorkList *list) {
    ClearWork<func_002B2608, func_002B1510>(list);
}

void func_002B15F0(void *ptr) {
    freemem(ptr);
}

void func_002B15F8(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002B1600(OBJWORK *objw) {
    if (objw) {
        WorkList *work = (WorkList *)objw->work;
        func_002B1518(work);
        func_002B15F0(work);
        abEraseObjwork(objw);
    }
}
}

template <>
void CObjwork<CParticleRikriStoneA>::CopyToSPAD(void *addr, CObjwork<CParticleRikriStoneA> *dst) {
    ((RikriPool *)this)->CopyToSPAD(addr, (RikriPool *)dst);
}

extern "C" {
extern void *D_3FBFD8;
}

struct RikriStoneADraw {
    typedef CParticleRikriStoneA Particle;
    typedef void ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFD8; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029CBB8((ParticlePool<ParticleSlot<0x70> > *)p, (ParticleSlot<0x70> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002AFA08(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002B0240(p, (RikriCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002B1758(CObjRikriStoneA *work, OBJWORK *objw) {
    ParticleDraw<RikriStoneADraw, 12, 1, 0x70000244, 0x70000270, 0xBA0, 0x1260, 0x4441, 4, 0x243> draw;
    return draw.Draw(work, objw);
}

// Demo 0x00286480 is the static initializer. The demo names the 336 vectors
// CObjRikriStoneA::m_speed_table. Retail 0x002B08D8 fills them at D_3BCFE0.
struct RikriSpeedTable {
    RikriVertex speed[336];

    static void *operator new(unsigned int, void *addr) { return addr; }
};

extern "C" void abSetRikriStoneA__ctor() {
    new (D_3BCFE0) RikriSpeedTable;
}

extern "C" {
void func_002B25F8(OBJWORK *objw) {
    func_002B1098((CObjRikriStoneA *)objw->work, objw);
}

void func_002B2608(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_002B2610(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002B26B0(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002B26D0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
