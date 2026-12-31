#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
}

extern "C" sceVu0FMATRIX camrev;

struct ShibukiCCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
};

struct FENV {
    f32 x, y, w, h, tw, th;
};

static inline void Get(FENV *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    struct TEX0 {
        unsigned long : 26;
        unsigned long TW : 4;
        unsigned long TH : 4;
        unsigned long : 30;
    };
    TEX0 *tex = (TEX0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

struct CShibukiCModel {
    CGifPacket::CData *m_regs;
    u8 unk04[0xC];
    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_uv[2];
    u64 m_tex0;
    s16 m_texid;

    void Init(s32 id) {
        CTexManager *manager = &CTexManager::m_instance;
        m_texid = id;
        m_tex0 = texinfo[manager->Index(id)].tex0;
        FENV env;
        Get(&env, id);
        f32 w = env.w;
        f32 h = env.h;
        {
            f32 x = env.x + 0.0f;
            f32 y = env.y + 0.0f;
            m_uv[0][0] = x;
            m_uv[0][1] = y;
            m_uv[0][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + h;
            m_uv[1][0] = x;
            m_uv[1][1] = y;
            m_uv[1][2] = 1.0f;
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

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleShibukiC : public CObject {
public:
    static void Initialize();
    s16 m_alpha;
    f32 m_zoom;
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_speed;
} __attribute__((aligned(16)));

extern "C" CShibukiCModel *D_3FBFF4;

void CParticleShibukiC::Initialize() {
    D_3FBFF4 = (CShibukiCModel *)getBuff(1, sizeof(CShibukiCModel), NULL, NULL);
    D_3FBFF4->Init(16);
}

extern "C" void func_002B9788(CGifPacket *pp, CShibukiCModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002B9AA8(CParticleShibukiC *p, ShibukiCCommand *cmd) {
    ee_copy_qword(p->m_pos, cmd->m_pos);
    ee_copy_qword(p->m_speed, cmd->m_speed);
    p->m_alpha = 128;
    p->m_zoom = (abFRand() * 0.75f + 0.25f) * 5.0f;
}

extern "C" bool func_002B9B48(CParticleShibukiC *p, ShibukiCCommand *cmd) {
    ee_add_xyzw(p->m_pos, p->m_pos, p->m_speed);
    p->m_speed[1] += 0.06f;
    ee_scale_xyzw(p->m_speed, p->m_speed, 0.99f);
    p->m_alpha -= 2;
    if (p->m_alpha < 2) {
        p->Delete();
    }
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002B9BB0(CParticleShibukiC *p, ShibukiCCommand *cmd, CShibukiCModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_alpha;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_zoom;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    s32 valid = 0, visible = 0;
    for (s32 i = 0; i < 2; i++) {
        CGifPacket::CData *r = model->m_regs;
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        abVu0RotTransPers((s32 *)r[2].word, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
        model->m_regs[2].word[3] = 0;
        s32 *v = (s32 *)model->m_regs[2].word;
        valid |= model->Valid(v) << 1;
        visible |= model->Visible(v) << 1;
        model->m_regs[2].word[3] = (valid != 3 || !visible) << 15;
        valid >>= 1;
        visible >>= 1;
        model->m_regs += 3;
    }
    return true;
}

extern "C" void func_0029B9B0(void *);

namespace {
struct ShibukiPool {
    struct Cursor {
        CParticleShibukiC *ptr;
        Cursor() {}
        operator CParticleShibukiC *() { return ptr; }
        Cursor(const Cursor &i) { *this = i; }
        Cursor operator=(CParticleShibukiC *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    ShibukiPool() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0029B9B0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002BB508(ShibukiPool *, s32);

struct ShibukiList {
    struct Node {
        ShibukiPool work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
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

    void insert(iterator position, const ShibukiPool &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ShibukiPool &x) {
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
                ShibukiPool x;
                push_back(x);
                x.Free();
            }
            func_002BB508(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

}

extern "C" CParticleShibukiC *func_002BB5B0(ParticleStorage<CParticleShibukiC> *, CParticleShibukiC *);

class CObjShibukiC {
public:
    ShibukiList m_list;
    ShibukiList::iterator m_cursor;
    u8 unk28[8];
    ShibukiCCommand m_cmd;
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;

    static CObjShibukiC *m_instance;
    static void Initialize();
    void Init();

    CParticleShibukiC *Reserve() {
        m_cursor = m_list.begin();
        ShibukiPool::Cursor start = m_cursor->work.data;
        CParticleShibukiC *top = start;
        CParticleShibukiC *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_002BB5B0((ParticleStorage<CParticleShibukiC> *)&m_cursor->work, top);
                if (p) {
                    break;
                }
                m_cursor++;
                if (m_cursor == m_list.end()) {
                    break;
                }
                top = m_cursor->work.data;
            } while (m_cursor != m_list.end());
        }
        return p;
    }

    f32 Random(f32 min, f32 max) {
        return min + (max - min) * abFRand();
    }

    static bool Create(OBJWORK *&objw, CObjShibukiC *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        objw->work = work = (CObjShibukiC *)getmem(sizeof(CObjShibukiC));
        objw->stat0 = 6;
        objw->stat1 = 42;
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

CObjShibukiC *CObjShibukiC::m_instance = NULL;

extern "C" void func_002BB648(OBJWORK *objw);

extern "C" CObjShibukiC *func_002B9EC8() {
    if (CObjShibukiC::m_instance) {
        return CObjShibukiC::m_instance;
    }
    ((f32 *)SPR_MEM)[0] = 0.0f;
    ((f32 *)SPR_MEM)[1] = 0.0f;
    ((f32 *)SPR_MEM)[2] = 0.0f;
    ((f32 *)SPR_MEM)[3] = 1.0f;
    OBJWORK *objw;
    if (!CObjShibukiC::Create(objw, CObjShibukiC::m_instance, (f32 *)SPR_MEM)) {
        return NULL;
    }
    objw->dreff = func_002BB648;
    objw->drmiref = func_002BB648;
    CObjShibukiC::m_instance->Init();
    return CObjShibukiC::m_instance;
}

void CObjShibukiC::Initialize() {
    m_instance = NULL;
}

void CObjShibukiC::Init() {
    m_cmd.m_color[2] = m_cmd.m_color[1] = m_cmd.m_color[0] = 64;
    m_list.Reset(264, 44);
    m_clip.Disable();
}

extern "C" void func_002BA1C8(CObjShibukiC *work, f32 *pos, f32 area, f32 *speed) {
    f32 half = area * 0.5f;
    f32 x = work->Random(-half, half);
    f32 y = work->Random(-half, half);
    f32 z = work->Random(-half, half);
    ((f32 *)0x70000000)[0] = x;
    ((f32 *)0x70000000)[1] = y;
    ((f32 *)0x70000000)[2] = z;
    ((f32 *)0x70000000)[3] = 0.0f;
    ee_add_xyzw(work->m_cmd.m_pos, pos, (f32 *)0x70000000);
    ee_copy_qword(work->m_cmd.m_speed, speed);
    CParticleShibukiC *particle = work->Reserve();
    if (particle) {
        func_002B9AA8(particle, &work->m_cmd);
    }
}

extern "C" void func_002BA380(f32 *pos, s32 count, f32 area, f32 scale) {
    CObjShibukiC *work = func_002B9EC8();
    if (work) {
        for (s32 i = 0; i < count; i++) {
            sceVu0FVECTOR speed;
            speed[0] = work->Random(-0.4f, 0.4f) * scale;
            speed[1] = work->Random(-0.5f, -2.0f) * scale;
            speed[2] = work->Random(-0.4f, 0.4f) * scale;
            speed[3] = 0.0f;
            ee_scale_xyzw(speed, speed, scale);
            func_002BA1C8(work, pos, area, speed);
        }
    }
}

template <>
void CObjwork<CParticleShibukiC>::CopyToSPAD(void *addr, CObjwork<CParticleShibukiC> *dst) {
    ((ParticlePool<CParticleShibukiC> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleShibukiC> *)dst);
}

extern "C" CParticleShibukiC *func_002BA648(ParticlePool<CParticleShibukiC> *pool, CParticleShibukiC *top) {
    return pool->Next(top);
}

#include "abe/ab_particle_draw.h"

extern "C" {
ParticleSlot<0x30> *func_0029B708(ParticlePool<ParticleSlot<0x30> > *, ParticleSlot<0x30> *);
}

struct ShibukiCDraw {
    typedef CParticleShibukiC Particle;
    typedef CShibukiCModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFF4; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029B708((ParticlePool<ParticleSlot<0x30> > *)p, (ParticleSlot<0x30> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002B9788(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002B9BB0(p, (ShibukiCCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002BA698(CObjShibukiC *work, OBJWORK *objw) {
    ParticleDraw<ShibukiCDraw, 4, 6, 0x70000220, 0x70000240, 0x11A0, 0x840, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002BB508(ShibukiPool *pool, s32 n) {
    ((ParticleStorage<CParticleShibukiC> *)pool)->Reset(n);
}

extern "C" CParticleShibukiC *func_002BB5B0(ParticleStorage<CParticleShibukiC> *pool, CParticleShibukiC *top) {
    ParticleStorage<CParticleShibukiC>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleShibukiC *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_002BB640(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002BB648(OBJWORK *objw) {
    func_002BA698((CObjShibukiC *)objw->work, objw);
}

extern "C" void func_002BB658(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002BB6F8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002BB718(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
