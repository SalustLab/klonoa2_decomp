#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_draw.h"
#include "abe/ab_particle_env.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct ExpLayer {
    f32 u, v, du, dv;
    ExpLayer() {}
};

class CParticle : public CObject {
public:
    s16 alpha;
    f32 scale, dscale;
    sceVu0FVECTOR pos;
    ExpLayer layers[2];

    void InitLayer(s32 i) {
        f32 z = abFRand();
        f32 w = abFRand();
        layers[i].u = 1.0f;
        layers[i].v = 1.0f;
        layers[i].dv = -0.04f + w * 0.08f;
        layers[i].du = -0.04f + z * 0.08f;
    }
} __attribute__((aligned(16)));

struct ExpCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    u8 unk30[0x10];
    f32 radius, speed;
    s16 enabled;
};
struct ExpUVRect {
    f32 x, y, w, h, tw, th;
};

struct ExpTex0 {
    unsigned long : 26;
    unsigned long TW : 4;
    unsigned long TH : 4;
    unsigned long TCC : 1;
    unsigned long TFX : 2;
    unsigned long : 18;
    unsigned long CSM : 1;
    unsigned long CSA : 5;
    unsigned long CLD : 3;
};

struct ExpUV {
    f32 u, v, q, pad;

    void Set(f32 x, f32 y) {
        u = x;
        v = y;
        q = 1.0f;
    }
};

struct ExpModel {
    u128 m_primitive;
    sceVu0FVECTOR m_point[2];

    ExpUV m_texel[2][2];
    u64 m_tex0[2];
    s16 m_texid[2];

    void Init(s32 id0, s32 id1) {
        s32 ids[2];
        ids[0] = id0;
        ids[1] = id1;
        for (s32 i = 0; i < 2; i++) {
            m_texid[i] = ids[i];
            s32 id = ids[i];
            CTexManager *manager = &CTexManager::m_instance;
            TEXINFO *info = &texinfo[manager->Index(id)];
            m_tex0[i] = info->tex0;
            ExpUVRect env;
            ExpTex0 *source = (ExpTex0 *)&info->tex0;
            env.tw = 1 << source->TW;
            env.th = 1 << source->TH;
            env.x = info->px / env.tw;
            env.y = info->py / env.th;
            env.w = Pw(manager->Index(id)) / env.tw;
            env.h = Ph(manager->Index(id)) / env.th;
            f32 w = env.w;
            f32 h = env.h;
            m_texel[i][0].Set(env.x + 0.0f, env.y + 0.0f);
            m_texel[i][1].Set(env.x + w, env.y + h);
            ExpTex0 *tex = (ExpTex0 *)&m_tex0[i];
            tex->TCC = (1 >> i) & 1;
            tex->TFX = 0;
            tex->CSM = 0;
            tex->CSA = 1;
            tex->CLD = 1;
        }
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = 0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
    }

    bool MakePacket2(CGifPacket *, sceVu0FMATRIX, s32 *, ExpLayer *, unsigned long);

    // The scrolling pass loads NREG before REGS at 0x0025F510.
    static void FinishLayer(CGifPacket *pp, CGifPacket::CData *end, s32 nreg, unsigned long regs, long prim) {
        pp->m_end = end;
        pp->m_giftag1->dword[0] &= ~0x8000UL;
        pp->m_giftag1 = pp->m_giftag0;
        s32 count = pp->m_end - pp->m_giftag0 - 1;
        if (nreg != 1) {
            count /= nreg;
        }
        pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(count, 1, 1, prim, SCE_GIF_PACKED, nreg);
        pp->m_giftag0->dword[1] = regs;
        pp->m_giftag0 = pp->m_end++;
        pp->Add(SCE_GS_TEST_2, 0x70000);
        pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    }

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }

    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

extern "C" sceVu0FMATRIX camrev;

inline bool ExpModel::MakePacket2(CGifPacket *pp, sceVu0FMATRIX matrix, s32 *rgba, ExpLayer *scroll, unsigned long alpha) {
    pp->Add(SCE_GS_ALPHA_2, 0x4A);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_tex0[0]);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(m_texid[0]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CGifPacket::CData *r = pp->m_end;
    CGifPacket::CData *start = r;
    s32 visible = 0;
    for (s32 i = 0; i < 2; i++) {
        ee_copy_qword(&r[0], &m_texel[0][i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, matrix, m_point[i], 0);
        v[3] = 0;
        if (!Valid(v)) {
            return false;
        }
        visible |= Visible(v);
        r += 3;
    }
    {
        sceVu0IVECTOR corner;
        ee_copy_qword(corner, &r[-4]);
        corner[0] = r[-1].word[0];
        // Retail tests 0x70000040 for this corner at 0x0025F12C.
        visible |= Visible((s32 *)0x70000040);
        corner[0] = r[-4].word[0];
        corner[1] = r[-1].word[1];
        visible |= Visible(corner);
    }
    if (!visible) {
        return false;
    }
    ExpLayer *layer = scroll;
    pp->m_end = r;
    pp->Terminate(0x412, 3, 0x256);
    pp->Add(SCE_GS_ALPHA_2, alpha);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_tex0[1]);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(m_texid[1]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    ExpUVRect env;
    s32 id = m_texid[1];
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(id)];
    ExpTex0 *source = (ExpTex0 *)&info->tex0;
    env.tw = 1 << source->TW;
    env.th = 1 << source->TH;
    env.x = info->px / env.tw;
    env.y = info->py / env.th;
    env.w = Pw(manager->Index(id)) / env.tw;
    env.h = Ph(manager->Index(id)) / env.th;
    for (s32 i = 0; i < 2; i++, layer++) {
        f32 u = layer->u * env.w;
        f32 v = layer->v * env.h;
        r = pp->m_end;
        ((ExpUV *)r)->u = u + m_texel[1][0].u;
        ((ExpUV *)r)->v = v + m_texel[1][0].v;
        ((ExpUV *)r)->q = 1.0f;
        ee_copy_qword(&r[2], &start[2]);
        r += 3;
        ((ExpUV *)r)->u = u + m_texel[1][1].u;
        ((ExpUV *)r)->v = v + m_texel[1][1].v;
        ((ExpUV *)r)->q = 1.0f;
        ee_copy_qword(&r[1], rgba);
        r[1].word[3] = 0;
        ee_copy_qword(&r[2], &start[5]);
        r += 3;
        FinishLayer(pp, r, 3, 0x412, 0x256);
    }
    return true;
}

extern "C" ExpModel *D_3FBEB8;

extern "C" {
void func_0025E448() {
    D_3FBEB8 = (ExpModel *)getBuff(1, sizeof(ExpModel), NULL, NULL);
    D_3FBEB8->Init(20, 19);
}

void func_0025E7A0(CGifPacket *, void *) {
}

void func_0025E7A8(CParticle *p, ExpCommand *cmd) {
    sceVu0FVECTOR offset;
    offset[0] = abFRand() - 0.5f;
    offset[1] = abFRand() - 0.5f;
    offset[2] = abFRand() - 0.5f;
    offset[3] = 0.0f;
    ee_scale_xyzw(p->pos, offset, cmd->radius);
    ee_add_xyzw(p->pos, p->pos, cmd->pos);
    p->scale = 0.0f;
    p->dscale = (abFRand() + 1.0f) * cmd->speed;
    p->alpha = 127;
    p->InitLayer(0);
    p->InitLayer(1);
}

s32 func_0025EA20(CParticle *p, ExpCommand *cmd) {
    p->scale += p->dscale;
    p->dscale *= 0.95;
    p->alpha -= 3;
    if (p->alpha < 4) {
        p->Delete();
        return 0;
    }
    // Retail reads each UV pair at +0x20, advancing the base by 16.
    struct LayerView {
        u8 prefix[0x20];
        ExpLayer uv;
    };
    for (int i = 0; i < 2; i++) {
        LayerView *row = (LayerView *)((u8 *)p + i * sizeof(ExpLayer));
        row->uv.u += row->uv.du;
        if (row->uv.u < 1.0f) row->uv.u += 1.0f;
        else if (row->uv.u > 2.0f) row->uv.u -= 1.0f;
        row->uv.v += row->uv.dv;
        if (row->uv.v < 1.0f) row->uv.v += 1.0f;
        else if (row->uv.v > 2.0f) row->uv.v -= 1.0f;
    }
    return 1;
}

bool func_0025EB48(CParticle *p, ExpCommand *cmd, ExpModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->color);
    ((s32 *)0x70000040)[3] = p->alpha;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->scale;
    if (cmd->enabled) {
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->pos);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    } else {
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->pos);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.vsm, *(sceVu0FMATRIX *)0x70000080);
    }
    return model->MakePacket2(pp, *(sceVu0FMATRIX *)0x70000080, (s32 *)0x70000040, p->layers, 0x58);
}

}

extern "C" void func_00260DC8(void *);

struct Exp00Work : ParticleStorage<CParticle> {
    Exp00Work() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00260DC8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0025FC30(ParticleStorage<CParticle> *, s32);

struct Exp00List {
    struct Node {
        Exp00Work work;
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

    void insert(iterator position, const Exp00Work &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const Exp00Work &x) {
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
                Exp00Work x;
                push_back(x);
                x.Free();
            }
            func_0025FC30(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjExp00 {
    Exp00List list;
    Exp00List::iterator current;
    s32 count;
    ExpCommand cmd;
    ParticleBounds clip;
    u8 unkB0[0x10];
    s16 frame, interval, remaining, repeat, wait, delay;

    static bool Create(OBJWORK *&objw, CObjExp00 *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjExp00 *)getmem(sizeof(CObjExp00));
        objw->stat0 = 6;
        objw->stat1 = 13;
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

extern "C" {
s32 func_0025FFE0(CObjExp00 *, OBJWORK *);

void func_0025F728(CObjExp00 *work, f32 *pos, f32 radius, f32 speed, s32 count, s32 wait, bool enabled) {
    work->cmd.color[0] = 255;
    work->cmd.color[1] = 96;
    work->cmd.color[2] = 64;
    ee_copy_qword(work->cmd.pos, pos);
    work->cmd.radius = radius;
    work->cmd.speed = speed;
    work->cmd.enabled = enabled;
    work->frame = 0;
    work->interval = 3;
    work->repeat = work->remaining = count;
    work->wait = 0;
    work->delay = wait;
    ParticleBounds *clip = &work->clip;
    work->list.Reset(16, 8);
    f32 extent = (radius + speed) * 0.5f;
    work->clip.min[2] = work->clip.min[1] = work->clip.min[0] = -extent;
    work->clip.min[3] = 1.0f;
    work->clip.max[2] = work->clip.max[1] = work->clip.max[0] = extent;
    work->clip.max[3] = 1.0f;
    clip->count = 1;
    clip->matrix = NULL;
    clip->enabled = enabled;
}

void func_0025FD48(CObjExp00 *, OBJWORK *);
CParticle *func_0025FE68(ParticleStorage<CParticle> *, CParticle *);

static inline CParticle *SearchParticle(CObjExp00 *work, CParticle *top) {
    CParticle *p = NULL;
    bool hasPool = work->current != work->list.end();
    if (hasPool) {
        do {
            p = func_0025FE68(&work->current->work, top);
            if (p) break;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

void func_0025F9D0(CObjExp00 *work, OBJWORK *objw) {
    func_0025FD48(work, objw);
    if (work->wait <= 0) {
        if (work->frame-- <= 0) {
            work->frame = work->interval;
            work->current = work->list.begin();
            ParticleStorage<CParticle>::Cursor top(work->current->work.data);
            CParticle *p = SearchParticle(work, top);
            if (p) {
                func_0025E7A8(p, &work->cmd);
                if (--work->remaining <= 0) {
                    if (work->delay <= 0) {
                        if (objw) objw->bun0 = 2;
                    } else {
                        work->wait = work->delay;
                        work->remaining = work->repeat;
                    }
                }
            }
        }
    } else {
        work->wait--;
    }
}

void func_00260DB8(OBJWORK *objw);
void func_0025FB00(f32 *, f32, f32, s32, s32, s32);

void func_0025FAE0(f32 *pos, f32 radius, s32 count) {
    func_0025FB00(pos, radius, 10.0f, count, 0, 1);
}

void func_0025FAF8(f32 *pos, f32 radius, f32 speed, s32 count, s32 wait) {
    func_0025FB00(pos, radius, speed, count, wait, 1);
}

void func_0025FB00(f32 *pos, f32 radius, f32 speed, s32 count, s32 wait, s32 enabled) {
    OBJWORK *objw;
    CObjExp00 *work;
    if (CObjExp00::Create(objw, work, pos)) {
        objw->drmiref = objw->dreff = func_00260DB8;
        func_0025F728(work, pos, radius, speed, count, wait, enabled != 0);
    }
}

void abSetBuppyA(f32 *pos) {
    func_0025FAF8(pos, 60.0f, 8.0f, 6, 0);
}
}

extern "C" void func_0025FC30(ParticleStorage<CParticle> *pool, s32 n) {
    pool->Reset(n);
}

template <>
CParticle *CObjwork<CParticle>::Next(CParticle *top) {
    return ((ParticlePool<CParticle> *)this)->Next(top);
}

typedef ParticleStorage<CParticle>::Cursor CParticleCursor;

static inline CParticle *NextParticle(CObjExp00 *work, CParticle *top) {
    CParticle *p = NULL;
    while (work->current != work->list.end()) {
        p = ((CObjwork<CParticle> *)(Exp00List::Node *)work->current)->Next(top);
        if (p) break;
        work->current++;
        top = CParticleCursor(CParticleCursor(((ParticleStorage<CParticle> *)work->current.ptr)->data).ptr - 1);
    }
    return p;
}

static inline CParticle *FirstParticle(CObjExp00 *work) {
    work->count = 0;
    work->current = work->list.begin();
    return NextParticle(work, CParticleCursor(CParticleCursor(((ParticleStorage<CParticle> *)work->current.ptr)->data).ptr - 1));
}

extern "C" void func_0025FD48(CObjExp00 *work, OBJWORK *) {
    for (CParticle *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        func_0025EA20(p, &work->cmd);
    }
}

extern "C" CParticle *func_0025FE68(ParticleStorage<CParticle> *pool, CParticle *top) {
    ParticleStorage<CParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticle *addr = p;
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

template <>
void CObjwork<CParticle>::CopyToSPAD(void *addr, CObjwork<CParticle> *dst) {
    ((ParticlePool<CParticle> *)this)->CopyToSPAD(addr, (ParticlePool<CParticle> *)dst);
}

struct Exp00Draw {
    typedef CParticle Particle;
    typedef ExpModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBEB8; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0025E7A0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0025EB48(p, (ExpCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_0025FFE0(CObjExp00 *work, OBJWORK *objw) {
    ParticleDraw<Exp00Draw, 5, 9, 0x70000260, 0x70000280, 0x1CA0, 0x200> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00260DB8(OBJWORK *objw) {
    func_0025FFE0((CObjExp00 *)objw->work, objw);
}

void func_00260DC8(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_00260DD0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00260E70(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00260E90(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
