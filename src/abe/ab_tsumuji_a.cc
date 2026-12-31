#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

extern "C" sceVu0FMATRIX camrev;

struct TsumujiCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_pos;
    sceVu0FMATRIX m_matrix;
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

struct CTsumujiAModel {
    CGifPacket::CData *m_end;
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

class CParticleTsumujiA : public CObject {
public:
    static void Initialize();
    s16 m_state;
    s16 m_alpha;
    sceVu0FVECTOR m_pos;
    u8 unk20[0x10];
} __attribute__((aligned(16)));

extern "C" CTsumujiAModel *D_3FC064;

void CParticleTsumujiA::Initialize() {
    D_3FC064 = (CTsumujiAModel *)getBuff(1, sizeof(CTsumujiAModel), NULL, NULL);
    D_3FC064->Init(16);
}

extern "C" void func_002D6268(CGifPacket *pp, CTsumujiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002D6588(CParticleTsumujiA *p, TsumujiCommand *cmd) {
    ee_copy_qword(p->m_pos, cmd->m_pos);
    p->m_alpha = 0;
    p->m_state = 0;
}

extern "C" bool func_002D65F0(CParticleTsumujiA *, TsumujiCommand *);
extern "C" bool func_002D6648(CParticleTsumujiA *, TsumujiCommand *);

extern "C" bool func_002D65A8(CParticleTsumujiA *p, TsumujiCommand *cmd) {
    switch (p->m_state) {
        case 0: return func_002D65F0(p, cmd);
        case 1: return func_002D6648(p, cmd);
    }
    return false;
}

extern "C" bool func_002D65F0(CParticleTsumujiA *p, TsumujiCommand *cmd) {
    p->m_pos[2] += 0.02f;
    if (p->m_pos[2] > 0.0f) {
        p->m_state = 1;
    } else if (p->m_pos[2] > -0.5f) {
        p->m_alpha += 4;
    }
    return true;
}

extern "C" bool func_002D6648(CParticleTsumujiA *p, TsumujiCommand *cmd) {
    p->m_pos[2] += 0.02f;
    p->m_alpha -= 2;
    if (p->m_pos[2] > 1.0f) {
        p->Delete();
    }
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002D6680(CParticleTsumujiA *p, TsumujiCommand *cmd, CTsumujiAModel *model, CGifPacket *pp) {
    struct Scratch {
        sceVu0FVECTOR pos;
        u8 unk10[0x30];
        sceVu0IVECTOR color;
    };

    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    Scratch *scratch = (Scratch *)0x70000000;
    scratch->color[3] = p->m_alpha * cmd->m_color[3] >> 7;
    ee_copy_qword((f32 *)0x70000000, p->m_pos);
    f32 *pos = scratch->pos;
    f32 scale = pos[2] * pos[2] + 0.05f;
    pos[0] *= scale;
    pos[1] *= scale;
    ee_apply_matrix((f32 *)0x70000000, cmd->m_matrix, (f32 *)0x70000000);

    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = 7.0f;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);

    s32 *rgba = (s32 *)0x70000040;
    s32 valid = 0;
    s32 visible = 0;
    for (s32 i = 0; i < 2; i++) {
        CGifPacket::CData *r = model->m_end;
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        abVu0RotTransPers((s32 *)r[2].word, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
        model->m_end[2].word[3] = 0;
        s32 *v = (s32 *)model->m_end[2].word;
        valid |= model->Valid(v) << 1;
        visible |= model->Visible(v) << 1;
        model->m_end[2].word[3] = !(valid == 3 && visible) << 15;
        valid >>= 1;
        visible >>= 1;
        model->m_end += 3;
    }
    return true;
}

extern "C" void func_002992D0(void *);

struct TsumujiWork : ParticleStorage<CParticleTsumujiA> {
    TsumujiWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002992D0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

static inline TsumujiWork::Cursor operator-(const TsumujiWork::Cursor &it, s32 n) {
    return it.ptr - n;
}

extern "C" void func_002D72E0(TsumujiWork *, s32);

struct TsumujiList {
    struct Node {
        TsumujiWork work;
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
        bool operator==(const iterator &i) { return ptr == i.ptr; }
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

    void insert(iterator position, const TsumujiWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const TsumujiWork &x) {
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
                TsumujiWork x;
                push_back(x);
                x.Free();
            }
            func_002D72E0(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" CParticleTsumujiA *func_002D7388(TsumujiWork *, CParticleTsumujiA *);
extern "C" ParticleSlot<0x30> *func_00299148(ParticlePool<ParticleSlot<0x30> > *, ParticleSlot<0x30> *);

struct CObjTsumujiA {
    TsumujiList m_list;
    TsumujiList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    TsumujiCommand m_cmd;
    OBJWORK *m_owner;
    u8 unkA4[0xC];
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled, type;
        sceVu0FVECTOR *matrix;
        u8 unk28[0x18];
        void SetMatrix(sceVu0FMATRIX mat) {
            matrix = mat;
            type = 1;
        }
        void Enable() {
            enabled = 1;
        }
    } m_clip;
    s64 m_htblid;

    CParticleTsumujiA *Reserve() {
        m_cursor = m_list.begin();
        TsumujiWork::Cursor start = m_cursor->work.data;
        CParticleTsumujiA *top = start;
        CParticleTsumujiA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_002D7388(&m_cursor->work, top);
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

    CParticleTsumujiA *Next(CParticleTsumujiA *top) {
        CParticleTsumujiA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = (CParticleTsumujiA *)func_00299148((ParticlePool<ParticleSlot<0x30> > *)&m_cursor->work,
                                                  (ParticleSlot<0x30> *)top);
            if (p) {
                break;
            }
            m_cursor++;
            top = TsumujiWork::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleTsumujiA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(TsumujiWork::Cursor(m_cursor->work.data) - 1);
    }

    void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    void RotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static bool Create(OBJWORK *&objw, CObjTsumujiA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjTsumujiA *)getmem(sizeof(CObjTsumujiA));
        objw->stat0 = 6;
        objw->stat1 = 29;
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

extern "C" void func_002D6A08(CObjTsumujiA *work, OBJWORK *owner, sceVu0IVECTOR color) {
    work->m_owner = owner;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = 100.0f;
    (*(sceVu0FMATRIX *)0x70000080)[1][1] = 100.0f;
    (*(sceVu0FMATRIX *)0x70000080)[2][2] = 120.0f;
    work->RotateX(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, owner->rot[0] + 1.570796f);
    work->RotateY(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, owner->rot[1]);
    ee_translate_matrix(work->m_cmd.m_matrix, *(sceVu0FMATRIX *)0x70000080, owner->posi);
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_htblid = owner->htblid;
    work->m_list.Reset(45, 45);
    work->m_clip.min[2] = work->m_clip.min[1] = work->m_clip.min[0] = -1.0f;
    work->m_clip.min[3] = 1.0f;
    work->m_clip.max[3] = work->m_clip.max[2] = work->m_clip.max[1] = work->m_clip.max[0] = 1.0f;
    work->m_clip.SetMatrix(work->m_cmd.m_matrix);
    work->m_clip.Enable();
}

extern "C" void func_002D6F28(CObjTsumujiA *work) {
    if ((abRand() & 0xFF) < 48) {
        CParticleTsumujiA *p = work->Reserve();
        if (p) {
            f32 x = abFRand() * 2.0f + -1.0f;
            f32 y = abFRand() * 2.0f + -1.0f;
            work->m_cmd.m_pos[0] = x;
            work->m_cmd.m_pos[1] = y;
            work->m_cmd.m_pos[2] = -1.0f;
            work->m_cmd.m_pos[3] = 1.0f;
            func_002D6588(p, &work->m_cmd);
        }
    }
    for (CParticleTsumujiA *p = work->Begin(); p; p = work->Next(p)) {
        func_002D65A8(p, &work->m_cmd);
    }
}

extern "C" void func_002D8478(OBJWORK *);

extern "C" OBJWORK *abSetTsumujiA(OBJWORK *owner) {
    OBJWORK *objw;
    CObjTsumujiA *work;
    if (!CObjTsumujiA::Create(objw, work, owner->posi)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_002D8478;
    sceVu0IVECTOR color;
    color[0] = 0;
    color[1] = 128;
    color[2] = 255;
    color[3] = 128;
    func_002D6A08(work, owner, color);
    return objw;
}

extern "C" bool func_002D83D8(OBJWORK **, CObjTsumujiA **, s64 *, s32 *);

extern "C" void func_002D7278(OBJWORK *owner) {
    OBJWORK *objw;
    CObjTsumujiA *work;
    s32 index = 0;
    while (func_002D83D8(&objw, &work, &owner->htblid, &index)) {
        if (objw) {
            objw->bun0 = 2;
        }
    }
}

extern "C" void func_002D72E0(TsumujiWork *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleTsumujiA *func_002D7388(TsumujiWork *pool, CParticleTsumujiA *top) {
    TsumujiWork::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleTsumujiA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" CParticleTsumujiA *func_002D7418(ParticlePool<CParticleTsumujiA> *pool, CParticleTsumujiA *top) {
    return pool->Next(top);
}

template <>
void CObjwork<CParticleTsumujiA>::CopyToSPAD(void *addr, CObjwork<CParticleTsumujiA> *dst) {
    ((ParticlePool<CParticleTsumujiA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleTsumujiA> *)dst);
}

#include "abe/ab_particle_draw.h"

struct TsumujiADraw {
    typedef CParticleTsumujiA Particle;
    typedef CTsumujiAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FC064; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_00299148((ParticlePool<ParticleSlot<0x30> > *)p, (ParticleSlot<0x30> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002D6268(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002D6680(p, (TsumujiCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002D7568(CObjTsumujiA *work, OBJWORK *objw) {
    ParticleDraw<TsumujiADraw, 8, 6, 0x70000260, 0x70000280, 0x1200, 0x870, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" bool func_002D83D8(OBJWORK **objw, CObjTsumujiA **work, s64 *id, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 29, *index, index))) {
        *work = (CObjTsumujiA *)(*objw)->work;
        s32 matches = (*work)->m_htblid == *id;
        if (matches) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

extern "C" s32 func_002D7568(CObjTsumujiA *, OBJWORK *);

extern "C" void func_002D8478(OBJWORK *objw) {
    func_002D7568((CObjTsumujiA *)objw->work, objw);
}

extern "C" void func_002D8488(void *p) {
    freemem(p);
}

extern "C" void func_002D8490(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002D8530(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D8550(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
