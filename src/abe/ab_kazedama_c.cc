#include "abe/ab_packet.h"
#include "abe/ab_particle_draw.h"
#include "abe/ab_random.h"
#include "sdk/ee_vu0_blend.h"

extern "C" {
#include "nakano/objfunc.h"
void func_00243508(f32 *, f32 *, f32 *);
void func_0028B0B8(void *);
void func_0028B0C0(OBJWORK *);
}

typedef ParticleSlot<0x40> KazedamaParticle;

struct KazedamaCSlot : CObject {
    s16 alpha;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR dir;
};

struct KazedamaCCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR dir;
};

struct KazedamaCWork : ParticleStorage<KazedamaParticle> {
    KazedamaCWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0028B0B8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0028AF88(ParticleStorage<KazedamaParticle> *, s32);

struct KazedamaCList {
    struct Node {
        KazedamaCWork work;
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

    void insert(iterator position, const KazedamaCWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const KazedamaCWork &x) {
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
                KazedamaCWork x;
                push_back(x);
                x.Free();
            }
            func_0028AF88(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct KazedamaC {
    static KazedamaC *instance;
    KazedamaCList list;
    KazedamaCList::iterator current;
    s32 count;
    KazedamaCCommand cmd;
    struct Clip {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;

    static bool Create(OBJWORK *&objw, KazedamaC *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (KazedamaC *)getmem(sizeof(KazedamaC));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 71;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

KazedamaC *KazedamaC::instance = NULL;

extern "C" {
void *D_3FBF8C = NULL;

void func_002896B0() {
    D_3FBF8C = NULL;
}

void func_002896B8(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void func_00289798(KazedamaCSlot *p, KazedamaCCommand *cmd) {
    p->alpha = 192;
    ee_copy_qword(p->pos, cmd->pos);
    ee_copy_qword(p->speed, cmd->speed);
    ee_copy_qword(p->dir, cmd->dir);
}

// The caller at 0x0029F228 consumes a bool. Retail falls through without
// assigning one, leaving the scale bits in v0 after 0x00289844.
bool func_002897D8(KazedamaParticle *slot, void *) {
    KazedamaCSlot *p = (KazedamaCSlot *)slot;
    p->alpha -= 6;
    if (p->alpha <= 0) p->Delete();
    ee_add_xyz(p->pos, p->pos, p->speed);
    // Kazedama B keeps the cross product in a local vector. The 0x10-byte
    // local in C is inferred from its frame, but the result goes to SPAD.
    sceVu0FVECTOR cross;
    func_00243508((f32 *)0x70000000, p->speed, p->dir);
    ee_add_xyz(p->speed, p->speed, (f32 *)0x70000000);
    ee_scale_xyzw(p->speed, p->speed, 0.94f);
}

struct KazedamaCLine {
    sceVu0IVECTOR *next;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

bool func_00289868(KazedamaParticle *slot, void *command, void *model, CGifPacket *) {
    KazedamaCSlot *p = (KazedamaCSlot *)slot;
    KazedamaCCommand *cmd = (KazedamaCCommand *)command;
    KazedamaCLine *line = (KazedamaCLine *)model;
    sceVu0FMATRIX &wsm = GameGbl.wsm;
    ee_copy_matrix((void *)0x70000080, wsm);
    ee_add_xyzw((f32 *)0x70000020, p->pos, p->speed);
    sceVu0IVECTOR *scratch = (sceVu0IVECTOR *)0x70000000;
    ee_blend_xyz((f32 *)0x70000000, p->pos, (f32 *)0x70000020, -2.0f, 3.0f);
    ee_blend_xyz((f32 *)0x70000010, p->pos, (f32 *)0x70000020, 3.0f, -2.0f);
    sceVu0IVECTOR *color = (sceVu0IVECTOR *)0x70000040;
    ee_copy_qword(color[0], cmd->color);
    ee_copy_qword(color[1], cmd->color);
    scratch[4][3] = p->alpha;
    scratch[5][3] = 0;

    sceVu0FVECTOR *pos = (sceVu0FVECTOR *)0x70000000;
    s32 mask = 0;
    s32 i;
    for (i = 0; i < 2; i++) {
        sceVu0IVECTOR *r = line->next;
        ee_copy_qword(r, color[i]);
        abVu0RotTransPers(r[1], wsm, pos[i], 0);
        ((CGifPacket::CData *)line->next)[1].word[3] = 0;
        if (!line->Valid(line->next[1])) {
            goto invalid;
        }
        mask = (mask >> 1) | (line->Visible(line->next[1]) << 1);
        line->next += 2;
    }
    if (!mask) {
        line->next -= 4;
    }
    goto done;
invalid:
    line->next -= i * 2;
done:
    return true;
}

void func_00289B30(KazedamaC *);

KazedamaC *func_00289A88() {
    OBJWORK *objw;
    if (KazedamaC::instance) {
        return KazedamaC::instance;
    }
    if (!KazedamaC::Create(objw, KazedamaC::instance)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_0028B0C0;
    func_00289B30(KazedamaC::instance);
    return KazedamaC::instance;
}

void func_00289B28() {
    KazedamaC::instance = NULL;
}

void func_00289B30(KazedamaC *work) {
    KazedamaC::Clip *clip = &work->clip;
    work->list.Reset(72, 18);
    clip->Disable();
    work->cmd.color[0] = 0;
    work->cmd.color[1] = 255;
    work->cmd.color[2] = 255;
}

KazedamaParticle *func_0028B028(ParticleStorage<KazedamaParticle> *, KazedamaParticle *);

static inline KazedamaParticle *ReserveParticle(KazedamaC *work, KazedamaParticle *top) {
    KazedamaParticle *p = NULL;
    bool active = work->current != work->list.end();
    if (active) {
        do {
            p = func_0028B028(&work->current->work, top);
            if (p) break;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

void func_00289D40(KazedamaC *work, f32 *pos, f32 *dir, f32 scale) {
    work->current = work->list.begin();
    KazedamaParticle *p = ReserveParticle(work, KazedamaCWork::Cursor(work->current->work.data));
    if (p) {
        ee_copy_qword(work->cmd.pos, pos);
        f32 x = abFRand() + -0.5f;
        f32 y = abFRand() + -0.5f;
        f32 z = abFRand() + -0.5f;
        ((f32 *)0x70000000)[0] = x;
        ((f32 *)0x70000000)[1] = y;
        ((f32 *)0x70000000)[2] = z;
        ((f32 *)0x70000000)[3] = 0.0f;
        ee_normalize_vf2((f32 *)0x70000000, (f32 *)0x70000000);
        ee_scale_xyzw(work->cmd.speed, (f32 *)0x70000000, scale);
        ee_scale_xyzw(work->cmd.dir, dir, 0.2f / scale);
        func_00289798((KazedamaCSlot *)p, &work->cmd);
    }
}

void func_00289F68(f32 *pos, f32 *dir, f32 scale) {
    KazedamaC *work = func_00289A88();
    if (work) func_00289D40(work, pos, dir, scale);
}

void func_00289FD0(OBJWORK *objw, f32 scale) {
    func_00289F68(objw->posi, objw->muki, scale);
}

void func_00289FE0(ParticlePool<KazedamaParticle> *pool, void *addr, ParticlePool<KazedamaParticle> *dst) {
    pool->CopyToSPAD(addr, dst);
}

KazedamaParticle *func_0028A0C8(ParticlePool<KazedamaParticle> *pool, KazedamaParticle *top) {
    return pool->Next(top);
}
}

struct KazedamaCDraw {
    typedef ParticleSlot<0x40> Particle;
    typedef void ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_00289FE0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBF8C; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_0028A0C8(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002896B8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00289868(p, cmd, model, pp);
    }
};

extern "C" s32 func_0028A118(void *work, OBJWORK *objw) {
    ParticleDraw<KazedamaCDraw, 5, 1, 0x700001D4, 0x70000200, 0x5A0, 0x480, 0x41, 2, 0x249> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0028AF88(ParticleStorage<KazedamaParticle> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" KazedamaParticle *func_0028B028(ParticleStorage<KazedamaParticle> *pool, KazedamaParticle *top) {
    ParticleStorage<KazedamaParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    KazedamaParticle *addr = p;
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

extern "C" void func_0028B0B8(void *data) {
    freemem(data);
}

extern "C" void func_0028B0C0(OBJWORK *objw) {
    func_0028A118(objw->work, objw);
}

extern "C" void func_0028B0D0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0028B170(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0028B190(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0028B198(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
