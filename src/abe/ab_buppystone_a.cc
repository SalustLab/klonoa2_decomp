#include "abe/ab_particle_reserve.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;

struct StoneCommand {
    u8 unk00[0x10];
    CIVector m_color;
    sceVu0FVECTOR m_pos;
    f32 m_radius;
    u8 unk34[0xC];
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

struct CBuppyStoneAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0FVECTOR m_uv[4];
    u64 m_tex0;
    u8 unk98[8];
    s16 m_texid;

    void Init(s32 id) {
        CTexManager *manager = &CTexManager::m_instance;
        m_tex0 = texinfo[manager->Index(id)].tex0;
        m_texid = id;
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
            f32 y = env.y + 0.0f;
            m_uv[1][0] = x;
            m_uv[1][1] = y;
            m_uv[1][2] = 1.0f;
        }
        {
            f32 x = env.x + 0.0f;
            f32 y = env.y + h;
            m_uv[2][0] = x;
            m_uv[2][1] = y;
            m_uv[2][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + h;
            m_uv[3][0] = x;
            m_uv[3][1] = y;
            m_uv[3][2] = 1.0f;
        }
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = -0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
        m_point[2][0] = -0.5f;
        m_point[2][1] = 0.5f;
        m_point[2][2] = 0;
        m_point[2][3] = 1;
        m_point[3][0] = 0.5f;
        m_point[3][1] = 0.5f;
        m_point[3][2] = 0;
        m_point[3][3] = 1;
    }

    void Rotate(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleBuppyStoneA : public CObject {
public:
    static void Initialize();

    s16 m_alpha;
    f32 m_angle;
    f32 m_size;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern CBuppyStoneAModel *D_3FBE84;

void CParticleBuppyStoneA::Initialize() {
    D_3FBE84 = (CBuppyStoneAModel *)getBuff(1, sizeof(CBuppyStoneAModel) * 3, NULL, NULL);
    D_3FBE84[0].Init(47);
    D_3FBE84[1].Init(48);
    D_3FBE84[2].Init(49);
}

extern "C" void func_0024A180(CGifPacket *pp, CBuppyStoneAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0024A498(CParticleBuppyStoneA *p, StoneCommand *cmd) {
    f32 x = abFRand() * 2.0f + -1.0f;
    f32 y = abFRand() * 2.0f + -1.0f;
    f32 z = abFRand() * 2.0f + -1.0f;
    ((f32 *)0x70000000)[0] = x;
    ((f32 *)0x70000000)[1] = y;
    ((f32 *)0x70000000)[2] = z;
    ee_normalize_vf2((f32 *)0x70000000, (f32 *)0x70000000);
    f32 radius = cmd->m_radius - 0.0f;
    f32 length = radius * abFRand() + 0.0f;
    ee_scale_xyzw((f32 *)0x70000000, (f32 *)0x70000000, length);
    ee_add_xyzw(p->m_pos, (f32 *)0x70000000, cmd->m_pos);
    p->m_size = abFRand() * 10.0f + 5.0f;
    p->m_angle = abFRand() * M_TWOPIf + -M_PIf;
    p->m_alpha = cmd->m_color.a / 2 + abRand() % (cmd->m_color.a / 2);
}

extern "C" bool func_0024A708(CParticleBuppyStoneA *p, StoneCommand *cmd) {
    if (p->m_alpha > 16) {
        p->m_alpha -= 16;
    } else {
        p->m_alpha = 0;
        p->Delete();
    }
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_0024A738(CParticleBuppyStoneA *p, StoneCommand *cmd, CBuppyStoneAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, &cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_alpha;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_size;
    model->Rotate(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_angle);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
        v[3] = 0;
        if (!model->Valid(v)) {
            return false;
        }
        if (model->Visible(v)) {
            visible = true;
        }
        r += 3;
    }
    if (visible) {
        pp->m_end = r;
        pp->Terminate(0x412, 3, 0x254);
    }
    return visible;
}

extern "C" void func_0024C288(void *);

struct StoneWork {
    struct Cursor {
        CParticleBuppyStoneA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleBuppyStoneA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    StoneWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0024C288(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0024B110(StoneWork *, s32);

struct StoneList {
    struct Node {
        StoneWork work;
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

    void insert(iterator position, const StoneWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const StoneWork &x) {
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
                StoneWork x;
                push_back(x);
                x.Free();
            }
            func_0024B110(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" void func_0024C278(OBJWORK *);

struct CObjBuppyStoneA {
    StoneList m_list;
    u8 unk24[0xC];
    StoneCommand m_cmd;
    s16 m_texture;
    u8 unkB2[0xE];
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
    s16 m_life;
    u8 unk102[0xE];

    static void SetPosition(OBJWORK *objw, f32 *pos) {
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
    }
    static void SetDrEff(OBJWORK *objw) {
        objw->dreff = func_0024C278;
        objw->drmiref = func_0024C278;
    }
    static void SetWork(OBJWORK *objw, CObjBuppyStoneA *work) {
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 56;
        objw->bun0 = 0;
    }
    static bool Build(OBJWORK *&objw, CObjBuppyStoneA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjBuppyStoneA *)getmem(sizeof(CObjBuppyStoneA));
        SetWork(objw, work);
        SetPosition(objw, pos);
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" void func_0024ABB0(CObjBuppyStoneA *work, f32 *pos, f32 size, sceVu0IVECTOR color, s32 tex) {
    ee_copy_qword(work->m_cmd.m_pos, pos);
    work->m_cmd.m_radius = size * 0.5f;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = work->m_cmd.m_radius;
    (*(sceVu0FMATRIX *)0x70000080)[1][1] = work->m_cmd.m_radius;
    (*(sceVu0FMATRIX *)0x70000080)[2][2] = work->m_cmd.m_radius;
    ee_translate_matrix(work->m_cmd.m_matrix, *(sceVu0FMATRIX *)0x70000080, pos);
    ee_copy_qword(&work->m_cmd.m_color, color);
    work->m_texture = tex;
    work->m_life = 100;
    work->m_list.Reset(12, 25);
    work->m_clip.min[2] = work->m_clip.min[1] = work->m_clip.min[0] = -1.0f;
    work->m_clip.min[3] = 1.0f;
    work->m_clip.max[3] = work->m_clip.max[2] = work->m_clip.max[1] = work->m_clip.max[0] = 1.0f;
    work->m_clip.SetMatrix(work->m_cmd.m_matrix);
    work->m_clip.Enable();
}

extern "C" CParticleBuppyStoneA *func_0024B1B0(ParticleStorage<CParticleBuppyStoneA> *, CParticleBuppyStoneA *);
extern "C" void func_0024B290(CObjBuppyStoneA *, OBJWORK *);

typedef ParticleReserve<CParticleBuppyStoneA, ParticleStorage<CParticleBuppyStoneA>, func_0024B1B0> StoneEmission;

extern "C" void func_0024AEB0(CObjBuppyStoneA *work, OBJWORK *objw) {
    s32 count = abRand() % 4;
    for (s32 i = 0; i < count; i++) {
        CParticleBuppyStoneA *p = ((StoneEmission *)work)->Reserve();
        if (!p)
            break;
        func_0024A498(p, &work->m_cmd);
    }
    work->m_life -= count;
    if (work->m_life < 0 && objw) {
        objw->bun0 = 2;
    }
    func_0024B290(work, objw);
}

extern CBuppyStoneAModel *D_3FBE88;

extern "C" s32 func_0024B498(CObjBuppyStoneA *, OBJWORK *);

extern "C" void func_0024AFB8(CObjBuppyStoneA *work, OBJWORK *objw) {
    D_3FBE88 = &D_3FBE84[work->m_texture];
    func_0024B498(work, objw);
}

extern "C" void func_0024AFD8(f32 *pos, f32 width, f32 height) {
    OBJWORK *objw;
    CObjBuppyStoneA *work;
    CIVector color(128, 128, 128, 255);
    for (s32 i = 0; i < 3; i++) {
        if (CObjBuppyStoneA::Build(objw, work, pos)) {
            CObjBuppyStoneA::SetDrEff(objw);
            func_0024ABB0(work, pos, width, &color.r, i);
        }
    }
}

extern "C" void func_0024B110(StoneWork *pool, s32 n) {
    ((ParticleStorage<CParticleBuppyStoneA> *)pool)->Reset(n);
}

extern "C" CParticleBuppyStoneA *func_0024B1B0(ParticleStorage<CParticleBuppyStoneA> *pool, CParticleBuppyStoneA *top) {
    ParticleStorage<CParticleBuppyStoneA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleBuppyStoneA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

template <>
CParticleBuppyStoneA *CObjwork<CParticleBuppyStoneA>::Next(CParticleBuppyStoneA *top) {
    return ((ParticlePool<CParticleBuppyStoneA> *)this)->Next(top);
}

#include "abe/ab_particle_draw.h"

struct BuppyStoneADraw {
    typedef CParticleBuppyStoneA Particle;
    typedef CBuppyStoneAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE88; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0024A180(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0024A738(p, (StoneCommand *)cmd, model, pp);
    }
};

typedef ParticleUpdate<BuppyStoneADraw, StoneCommand> BuppyStoneAUpdate;

extern "C" void func_0024B290(CObjBuppyStoneA *work, OBJWORK *objw) {
    BuppyStoneAUpdate *update = (BuppyStoneAUpdate *)work;
    for (CParticleBuppyStoneA *p = update->Begin(); p; p = update->Next(p)) {
        func_0024A708(p, &update->cmd);
    }
}

template <>
void CObjwork<CParticleBuppyStoneA>::CopyToSPAD(void *addr, CObjwork<CParticleBuppyStoneA> *dst) {
    ((ParticlePool<CParticleBuppyStoneA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleBuppyStoneA> *)dst);
}

extern "C" s32 func_0024B498(CObjBuppyStoneA *work, OBJWORK *objw) {
    ParticleDraw<BuppyStoneADraw, 9, 11, 0x700002C0, 0x700002E0, 0x1470, 0x320> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0024C278(OBJWORK *objw) {
    func_0024AFB8((CObjBuppyStoneA *)objw->work, objw);
}

extern "C" void func_0024C288(void *node) {
    freemem(node);
}

extern "C" void func_0024C290(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0024C330(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0024C350(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
