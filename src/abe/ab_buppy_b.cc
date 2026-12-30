#include "abe/ab_particle_reserve.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include <ee_vu0.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okzbios.h"
}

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

struct CBuppyBModel {
    // The vertex array starts one quadword after the model base.
    sceVu0FVECTOR m_data[5];
    sceVu0FVECTOR m_uv[4];
    u64 m_tex0;
    u64 m_clamp;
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
        m_data[1][0] = -0.5f;
        m_data[1][1] = -0.5f;
        m_data[1][2] = 0;
        m_data[1][3] = 1;
        m_data[2][0] = 0.5f;
        m_data[2][1] = -0.5f;
        m_data[2][2] = 0;
        m_data[2][3] = 1;
        m_data[3][0] = -0.5f;
        m_data[3][1] = 0.5f;
        m_data[3][2] = 0;
        m_data[3][3] = 1;
        m_data[4][0] = 0.5f;
        m_data[4][1] = 0.5f;
        m_data[4][2] = 0;
        m_data[4][3] = 1;
    }

    void SetColor(s32 intensity, s32 alpha) {
        ((s32 *)0x70000040)[0] = intensity;
        ((s32 *)0x70000040)[1] = intensity;
        ((s32 *)0x70000040)[2] = intensity;
        ((s32 *)0x70000040)[3] = alpha;
    }
    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

// The 0xB0-byte billboard is stored at 0x003FBE80 by the initialiser at 0x00247320.
extern "C" CBuppyBModel *D_3FBE80;

extern "C" void func_00247320() {
    D_3FBE80 = (CBuppyBModel *)getBuff(1, sizeof(CBuppyBModel), NULL, NULL);
    D_3FBE80->Init(79);
}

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

struct BuppyCommand {
    u8 unk[0x10];
    sceVu0FMATRIX m_matrix;
    CIVector m_color;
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

extern "C" void func_00247820(CParticleBuppyB *p, BuppyCommand *cmd) {
    f32 x = abFRand() * 2.0f + -1.0f;
    f32 y = abFRand() * 2.0f + -1.0f;
    f32 z = abFRand() * 2.0f + -1.0f;
    p->m_pos[0] = x;
    p->m_pos[1] = y;
    p->m_pos[2] = z;
    p->m_pos[3] = 1.0f;
    ee_normalize_vf2(p->m_pos, p->m_pos);
    ee_scale_xyzw(p->m_pos, p->m_pos, cmd->m_radius);
    p->m_speed = cmd->m_speed * (abFRand() * 0.5f + 0.5f);
    p->m_alpha = cmd->m_color.a + abRand() % cmd->m_color.a;
}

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

extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00247A88(CParticleBuppyB *p, BuppyCommand *cmd, CBuppyBModel *model, CGifPacket *pp) {
    ee_unit_matrix(cmd->m_matrix);
    ee_translate_matrix(cmd->m_matrix, cmd->m_matrix, cmd->m_parent->posi);
    ee_mul_matrix(cmd->m_matrix, GameGbl.wsm, cmd->m_matrix);
    // 0x00247BA0..0x00247C60 keeps the two scratchpad directions at w = 0.
    f32 *pos = p->m_pos;
    ee_copy_qword((f32 *)0x70000010, pos);
    sceVu0FVECTOR *tmp = (sceVu0FVECTOR *)SPR_MEM;
    ((volatile sceVu0FVECTOR *)tmp)[1][3] = 0.0f;
    ee_sub_xyzw((f32 *)0x70000030, ((volatile BuppyCommand *)cmd)->m_parent->posi, GameGbl.cam.posi);
    func_00243508((f32 *)0x70000020, (f32 *)0x70000030, (f32 *)0x70000010);
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000020);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, cmd->m_width);
    ((volatile sceVu0FVECTOR *)tmp)[2][3] = 0.0f;
    ee_scale_xyzw((f32 *)0x70000000, pos, -0.5f);
    f32 *p0 = (f32 *)0x700000C0;
    ee_scale_xyzw((f32 *)0x700000C0, (f32 *)0x70000020, 1.0f);
    ee_add_xyzw((f32 *)0x700000C0, (f32 *)0x700000C0, (f32 *)0x70000000);
    f32 *p1 = (f32 *)0x700000D0;
    ee_scale_xyzw((f32 *)0x700000D0, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000D0, (f32 *)0x700000D0, (f32 *)0x70000000);
    f32 *p2 = (f32 *)0x700000E0;
    ee_scale_xyzw((f32 *)0x700000E0, (f32 *)0x70000020, 1.0f);
    ee_add_xyzw((f32 *)0x700000E0, (f32 *)0x700000E0, pos);
    f32 *p3 = (f32 *)0x700000F0;
    ee_scale_xyzw((f32 *)0x700000F0, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000F0, (f32 *)0x700000F0, pos);
    p3[3] = 1.0f;
    p2[3] = 1.0f;
    p1[3] = 1.0f;
    p0[3] = 1.0f;
    ee_copy_qword((s32 *)0x70000040, &cmd->m_color);
    model->SetColor(p->m_alpha, 128);
    sceVu0FVECTOR *point = tmp + 12;
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    s32 *v = (s32 *)r[2].word;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        abVu0RotTransPers(v, cmd->m_matrix, point[i], 0);
        v[3] = 0;
        if (!model->Valid(v)) {
            return false;
        }
        if (model->Visible(v)) {
            visible = true;
        }
        r += 3;
        v += 12;
    }
    if (visible) {
        pp->m_end = r;
        pp->Terminate(0x412, 3, 0x254);
    }
    return visible;
}

extern "C" void func_00247F88(CObjBuppyB *work, OBJWORK *owner, s32 *color, f32 radius, f32 speed,
                              f32 width, s32 fade, s32 mode) {
    work->m_cmd.m_parent = owner;
    ee_copy_qword(&work->m_cmd.m_color, color);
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

extern "C" void func_002481D0(CObjBuppyB *work, OBJWORK *parent) {
    work->m_cmd.m_parent = parent;
}

extern "C" void func_002481D8(CObjBuppyB *work, f32 radius, f32 speed) {
    work->m_cmd.m_radius = radius;
    work->m_cmd.m_speed = speed;
    work->m_cmd.m_width = radius * (1.0f / 120.0f);
    work->m_cmd.m_halfWidth = radius * (1.0f / 240.0f);
}

extern "C" CParticleBuppyB *func_00248740(ParticleStorage<CParticleBuppyB> *, CParticleBuppyB *);
extern "C" void func_00248820(CObjBuppyB *, OBJWORK *);

typedef ParticleReserve<CParticleBuppyB, ParticleStorage<CParticleBuppyB>, func_00248740> BuppyEmission;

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

extern "C" void func_00249A00(OBJWORK *objw);
extern "C" s32 func_00248A28(CObjBuppyB *, OBJWORK *);

extern "C" void func_002482E8(CObjBuppyB *work, OBJWORK *objw) {
    CGifPacket packet;
    packet.Init(SPR_MEM);
    CGifPacket *pp = &packet;
    if (work->m_cmd.m_mode == 0) {
        packet.Add(SCE_GS_ALPHA_2, 0x48);
        packet.Add(SCE_GS_TEST_2, 0x73001);
    } else if (work->m_cmd.m_mode == 1) {
        packet.Add(SCE_GS_ALPHA_2, 0x52);
        packet.Add(SCE_GS_TEST_2, 0x33001);
    }
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
    ee_unit_matrix(work->m_cmd.m_matrix);
    ee_translate_matrix(work->m_cmd.m_matrix, work->m_cmd.m_matrix, work->m_cmd.m_parent->posi);
    ee_mul_matrix(work->m_cmd.m_matrix, GameGbl.wsm, work->m_cmd.m_matrix);
    func_00248A28(work, objw);
}

extern "C" OBJWORK *func_00248530(OBJWORK *, f32, f32, f32, s32);

extern "C" OBJWORK *func_002484F8(OBJWORK *owner) {
    return func_00248530(owner, 1.0f, 30.0f, 2.5f, 0);
}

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

extern "C" bool func_00249898(OBJWORK **, CObjBuppyB **, OBJWORK **);
extern "C" void func_002499A8(OBJWORK *);

extern "C" void func_00248640(OBJWORK *owner) {
    OBJWORK *objw;
    CObjBuppyB *work;
    if (func_00249898(&objw, &work, &owner)) {
        func_002499A8(objw);
    }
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

template <>
CParticleBuppyB *CObjwork<CParticleBuppyB>::Next(CParticleBuppyB *top) {
    return ((ParticlePool<CParticleBuppyB> *)this)->Next(top);
}

#include "abe/ab_particle_draw.h"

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

typedef ParticleUpdate<BuppyBDraw, BuppyCommand> BuppyBUpdate;

extern "C" void func_00248820(CObjBuppyB *work, OBJWORK *objw) {
    BuppyBUpdate *update = (BuppyBUpdate *)work;
    for (CParticleBuppyB *p = update->Begin(); p; p = update->Next(p)) {
        func_002479D8(p, &update->cmd);
    }
}

template <>
void CObjwork<CParticleBuppyB>::CopyToSPAD(void *addr, CObjwork<CParticleBuppyB> *dst) {
    ((ParticlePool<CParticleBuppyB> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleBuppyB> *)dst);
}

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
