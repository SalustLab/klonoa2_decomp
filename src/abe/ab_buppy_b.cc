#include "abe/ab_particle_reserve.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include <ee_vu0.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okzbios.h"
}

struct CBuppyBModel {
    u8 unk[0x90];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;
};

class CParticleBuppyB : public CObject {
public:
    f32 m_speed;
    s16 m_alpha;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern "C" void func_00247578(CGifPacket *pp, CBuppyBModel *model) {
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct BuppyBWork;

extern "C" void func_002486A0(BuppyBWork *pool, s32 n) {
    ((ParticleStorage<CParticleBuppyB> *)pool)->Reset(n);
}

extern "C" CParticleBuppyB *func_00248740(ParticleStorage<CParticleBuppyB> *pool, CParticleBuppyB *top) {
    ParticleStorage<CParticleBuppyB>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleBuppyB *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

template CParticleBuppyB *CObjwork<CParticleBuppyB>::Next(CParticleBuppyB *);
template void CObjwork<CParticleBuppyB>::CopyToSPAD(void *, CObjwork<CParticleBuppyB> *);

struct BuppyCommand {
    u8 unk[0x10];
    sceVu0FMATRIX m_matrix;
    sceVu0IVECTOR m_color;
    OBJWORK *m_parent;
    f32 m_radius;
    f32 m_speed;
    f32 m_width;
    f32 m_halfWidth;
    s16 m_fade;
    s16 m_mode;
};

extern "C" void func_00249A10(void *);

struct BuppyBWork {
    struct Cursor {
        CParticleBuppyB *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleBuppyB *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    BuppyBWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00249A10(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002486A0(BuppyBWork *, s32);

struct BuppyBList {
    struct Node {
        BuppyBWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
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

    void insert(iterator position, const BuppyBWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const BuppyBWork &x) {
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
                BuppyBWork x;
                push_back(x);
                x.Free();
            }
            func_002486A0(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjBuppyB {
    BuppyBList m_list;
    BuppyBList::iterator m_current;
    s32 m_active;
    BuppyCommand m_cmd;
    struct Clip {
        sceVu0FVECTOR min, max;
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    s16 m_timer;
    s16 m_count;

    static bool Create(OBJWORK *&objw, CObjBuppyB *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjBuppyB *)getmem(sizeof(CObjBuppyB));
        objw->stat0 = 6;
        objw->stat1 = 55;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" s32 func_002479D8(CParticleBuppyB *p, BuppyCommand *cmd) {
    ee_normalize_vf2((f32 *)SPR_MEM, p->m_pos);
    ee_scale_xyz((f32 *)SPR_MEM, (f32 *)SPR_MEM, p->m_speed);
    ee_add_xyzw(p->m_pos, p->m_pos, (f32 *)SPR_MEM);
    p->m_speed *= 0.85f;
    p->m_alpha -= cmd->m_fade;
    if (p->m_alpha < cmd->m_fade) {
        p->Delete();
    }
    return 1;
}

extern "C" void func_002481D0(CObjBuppyB *work, OBJWORK *parent) {
    work->m_cmd.m_parent = parent;
}

extern "C" void func_002481D8(CObjBuppyB *work, f32 radius, f32 speed) {
    work->m_cmd.m_radius = radius;
    work->m_cmd.m_speed = speed;
    work->m_cmd.m_width = radius * (1.0f / 120.0f);
    work->m_cmd.m_halfWidth = radius * (1.0f / 240.0f);
}

extern "C" void func_00247F88(CObjBuppyB *work, OBJWORK *owner, s32 *color, f32 radius, f32 speed,
                              f32 width, s32 fade, s32 mode) {
    work->m_cmd.m_parent = owner;
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_radius = radius;
    work->m_cmd.m_speed = speed;
    work->m_cmd.m_width = width;
    work->m_cmd.m_halfWidth = width * 0.5f;
    work->m_cmd.m_fade = fade;
    work->m_cmd.m_mode = mode;
    work->m_count = 20;
    work->m_timer = 0;
    CObjBuppyB::Clip *clip = &work->m_clip;
    work->m_list.Reset(60, 30);
    clip->Disable();
}

extern "C" void func_00249A00(OBJWORK *objw);
extern "C" void func_002482E8(CObjBuppyB *work, OBJWORK *objw);

extern "C" OBJWORK *func_00248530(OBJWORK *owner, f32 radius, f32 speed, f32 width, s32 mode) {
    sceVu0IVECTOR color;
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = 64;
    OBJWORK *objw;
    CObjBuppyB *work;
    if (!CObjBuppyB::Create(objw, work)) {
        return NULL;
    }
    objw->dreff = func_00249A00;
    objw->drmiref = func_00249A00;
    func_00247F88(work, owner, color, radius, speed, width, 4, mode);
    return objw;
}

extern "C" OBJWORK *func_002484F8(OBJWORK *owner) {
    return func_00248530(owner, 1.0f, 30.0f, 2.5f, 0);
}

extern "C" void func_00248678(OBJWORK *objw, OBJWORK *parent) {
    CObjBuppyB *work = (CObjBuppyB *)objw->work;
    ee_copy_qword(objw->posi, parent->posi);
    func_002481D0(work, parent);
}

extern "C" void func_00248698(void *effect, f32 radius, f32 speed) {
    OBJWORK *objw = (OBJWORK *)effect;
    func_002481D8((CObjBuppyB *)objw->work, radius, speed);
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern CBuppyBModel *D_3FBE80;
bool func_00247A88(CParticleBuppyB *, BuppyCommand *, CBuppyBModel *, CGifPacket *);
}

struct BuppyBDraw {
    typedef CParticleBuppyB Particle;
    typedef CBuppyBModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE80; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00247578(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00247A88(p, (BuppyCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00248A28(CObjBuppyB *work, OBJWORK *objw) {
    ParticleDraw<BuppyBDraw, 8, 11, 0x700002B0, 0x700002D0, 0x1880, 0x3C0> draw;
    return draw.Draw(work, objw);
}

extern "C" bool func_00249808(OBJWORK **objw, CObjBuppyB **work, OBJWORK **owner, s32 *next) {
    while ((*objw = OkGetOBJWORKD(6, 55, *next, next))) {
        *work = (CObjBuppyB *)(*objw)->work;
        if ((*work)->m_cmd.m_parent == *owner) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

extern "C" bool func_00249898(OBJWORK **objw, CObjBuppyB **work, OBJWORK **owner) {
    s32 next = 0;
    return func_00249808(objw, work, owner, &next);
}

extern "C" void func_002498B8(void *node) {
    freemem(node);
}

extern "C" void func_002498C0(void *work) {
    ClearWork<func_00249A10, func_002498B8>((WorkList *)work);
}

extern "C" void func_00249998(void *work) {
    freemem(work);
}

extern "C" void func_002499A0(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002499A8(OBJWORK *objw) {
    if (objw) {
        CObjBuppyB *work = (CObjBuppyB *)objw->work;
        func_002498C0(work);
        func_00249998(work);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00248640(OBJWORK *owner) {
    OBJWORK *objw;
    CObjBuppyB *work;
    if (func_00249898(&objw, &work, &owner)) {
        func_002499A8(objw);
    }
}

extern "C" void func_00249A00(OBJWORK *objw) {
    func_002482E8((CObjBuppyB *)objw->work, objw);
}

extern "C" void func_00249A10(void *data) {
    freemem(data);
}

extern "C" void func_00249A18(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00249AB8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00249AD8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00249AE0(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}

typedef ParticleUpdate<BuppyBDraw, BuppyCommand> BuppyBUpdate;

extern "C" void func_00248820(CObjBuppyB *work, OBJWORK *objw) {
    BuppyBUpdate *update = (BuppyBUpdate *)work;
    for (CParticleBuppyB *p = update->Begin(); p; p = update->Next(p)) {
        func_002479D8(p, &update->cmd);
    }
}

typedef ParticleReserve<CParticleBuppyB, ParticleStorage<CParticleBuppyB>, func_00248740> BuppyEmission;

extern "C" void func_00247820(CParticleBuppyB *, BuppyCommand *);

extern "C" void func_00248200(CObjBuppyB *work, OBJWORK *objw) {
    if (--work->m_timer < 0) {
        work->m_timer = 8;
        for (s32 i = 0; i < work->m_count; i++) {
            CParticleBuppyB *p = ((BuppyEmission *)work)->Reserve();
            if (!p)
                break;
            func_00247820(p, &work->m_cmd);
        }
    }
    func_00248820(work, objw);
}
