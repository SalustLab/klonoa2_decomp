extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
}

#include "abe/ab_particle_update.h"
#include "abe/ab_particle_reserve.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"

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

struct CBosshitAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0FVECTOR m_uv[4];
    u64 m_tex0;
    u8 unk98[8];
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

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleBosshitA : public CObject {
public:
    static void Initialize();
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    s16 m_alpha;
    s16 m_alpha_spd;
} __attribute__((aligned(16)));

extern CBosshitAModel *D_3FBE70;

void CParticleBosshitA::Initialize() {
    D_3FBE70 = (CBosshitAModel *)getBuff(1, sizeof(CBosshitAModel), NULL, NULL);
    D_3FBE70->Init(16);
}

extern "C" void func_00240BB8(CGifPacket *pp, CBosshitAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_00243438(void *);

struct BosshitWork {
    struct Cursor {
        CParticleBosshitA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleBosshitA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    BosshitWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00243438(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00242150(BosshitWork *, s32);

struct BosshitList {
    struct Node {
        BosshitWork work;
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

    void insert(iterator position, const BosshitWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const BosshitWork &x) {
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
                BosshitWork x;
                push_back(x);
                x.Free();
            }
            func_00242150(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct BosshitCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    f32 m_width;
    f32 m_length;
    s16 m_alpha_spd;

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

    void RotateZ(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
};

struct CObjBosshitA {
    BosshitList m_list;
    u8 unk24[0xC];
    BosshitCommand m_cmd;
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    f32 m_speed;
    f32 m_life;
    s16 m_step;
    s16 m_flare;

    static void Initialize();

    static bool Create(OBJWORK *&objw, CObjBosshitA *&work, f32 *pos, s16 type) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjBosshitA *)getmem(sizeof(CObjBosshitA));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = type;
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

static inline f32 abFRand(f32 min, f32 max) {
    return min + (max - min) * abFRand();
}

extern "C" void func_00240ED8(CParticleBosshitA *p, BosshitCommand *cmd) {
    ee_copy_qword(p->m_posi, cmd->m_posi);
    ((CFVector *)p->m_speed)->x = ((CFVector *)cmd->m_speed)->x * abFRand(1.0f, 1.02f);
    ((CFVector *)p->m_speed)->y = ((CFVector *)cmd->m_speed)->y * abFRand(1.0f, 1.02f);
    ((CFVector *)p->m_speed)->z = ((CFVector *)cmd->m_speed)->z * abFRand(1.0f, 1.02f);
    ((CFVector *)p->m_speed)->w = 0.0f;
    p->m_alpha = 255;
    p->m_alpha_spd = cmd->m_alpha_spd;
}

extern "C" s32 func_00240FF8(CParticleBosshitA *p, void *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_speed[1] += 0.0f;
    p->m_alpha -= p->m_alpha_spd;
    if (p->m_alpha < p->m_alpha_spd) {
        p->Delete();
    }
    return 1;
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00241050(CParticleBosshitA *p, BosshitCommand *cmd, CBosshitAModel *model, CGifPacket *pp) {
    sceVu0FVECTOR square;
    ee_mul_xyzw(square, p->m_speed, p->m_speed);
    f32 len = _sqrt(square[0] + square[1] + square[2]);
    ee_normalize_vf2((f32 *)0x70000010, p->m_speed);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, (len + 12.0f) * cmd->m_length);
    ee_sub_xyzw((f32 *)0x70000030, p->m_posi, GameGbl.cam.posi);
    func_00243508((f32 *)0x70000020, (f32 *)0x70000030, (f32 *)0x70000010);
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000020);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, cmd->m_width);
    f32 *spr = (f32 *)0x70000000;
    spr[11] = 0.0f;
    ee_add_xyzw((f32 *)0x700000C0, p->m_posi, (f32 *)0x70000020);
    ee_add_xyzw((f32 *)0x700000D0, p->m_posi, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -1.0f);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000E0, p->m_posi, (f32 *)0x70000010);
    ee_add_xyzw((f32 *)0x700000F0, p->m_posi, (f32 *)0x70000020);
    ee_copy_matrix((void *)0x70000080, GameGbl.wsm);
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    // Retail 0x002412EC writes alpha into the scratchpad before reading
    // the outgoing packet cursor at 0x002412FC.
    ((volatile s32 *)spr)[19] = p->m_alpha;
    sceVu0FVECTOR *point = (sceVu0FVECTOR *)0x700000C0;
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = ((volatile CGifPacket *)pp)->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, point[i], 0);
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

// The adjacent speed table and billboard pointers are stored by the two
// area initialisers at 0x002414BC and 0x002409A8 respectively.
// Only this file loads the speed table (0x00241880).
static sceVu0FVECTOR *D_3FBE6C = NULL;
CBosshitAModel *D_3FBE70 = NULL;

void CObjBosshitA::Initialize() {
    D_3FBE6C = (sceVu0FVECTOR *)getBuff(1, sizeof(sceVu0FVECTOR) * 125, NULL, NULL);
    sceVu0FVECTOR *p = D_3FBE6C;
    // Retail only writes xyz before copying each full quadword.
    sceVu0FVECTOR point;
    for (f32 angle = 0.0f; angle < M_PIf; angle += M_PIf / 14) {
        point[1] = _cos(angle);
        f32 radius = _sin(angle);
        f32 step = M_TWOPIf / 14 / _sin(angle);
        step = M_TWOPIf / step;
        step = M_TWOPIf / (s32)step;
        for (f32 rot = -M_PIf; rot < M_PIf; rot += step) {
            point[0] = _cos(rot) * radius;
            point[2] = _sin(rot) * radius;
            ee_copy_qword(*p++, point);
        }
    }
}

extern "C" void func_002415A8(CObjBosshitA *work, f32 *pos, f32 speed, f32 width, s32 step,
                              s32 flare, s32 *color, s32 alpha_spd) {
    ee_copy_qword(work->m_cmd.m_posi, pos);
    work->m_cmd.m_posi[3] = 1.0f;
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_alpha_spd = alpha_spd;
    work->m_speed = speed;
    work->m_life = 180.0f;
    work->m_cmd.m_length = width * 0.5f;
    work->m_flare = flare;
    work->m_cmd.m_width = width;
    work->m_step = step;
    work->m_list.Reset(125 / work->m_step, 28);
    work->m_clip.Disable();
}

extern "C" CParticleBosshitA *func_002421F0(ParticleStorage<CParticleBosshitA> *, CParticleBosshitA *);

typedef ParticleReserve<CParticleBosshitA, ParticleStorage<CParticleBosshitA>, func_002421F0> BosshitEmission;

extern "C" void func_00241830(CObjBosshitA *work, OBJWORK *objw) {
    sceVu0FVECTOR *point = D_3FBE6C;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = work->m_speed;
    work->m_cmd.RotateX(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, abFRand() * M_TWOPIf + -M_PIf);
    work->m_cmd.RotateY(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, abFRand() * M_TWOPIf + -M_PIf);
    work->m_cmd.RotateZ(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, abFRand() * M_TWOPIf + -M_PIf);
    for (s32 i = 0; i < 125 / work->m_step; i++, point += work->m_step) {
        CParticleBosshitA *p = ((BosshitEmission *)work)->Reserve();
        if (p) {
            ee_apply_matrix(work->m_cmd.m_speed, *(sceVu0FMATRIX *)0x70000080, *point);
            func_00240ED8(p, &work->m_cmd);
        }
    }
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void func_00242418(CObjBosshitA *, OBJWORK *);

extern "C" void func_00241DD8(CObjBosshitA *work, OBJWORK *objw) {
    func_00242418(work, objw);
    work->m_life -= 1.0f;
}

// The draw pass returns zero at 0x00242ED4 or one at 0x002433E8.
extern "C" s32 func_00242648(CObjBosshitA *, OBJWORK *);
extern "C" void abLensFlaer(sceVu0FVECTOR pos, f32 scale);

extern "C" void func_00241E10(CObjBosshitA *work, OBJWORK *objw) {
    func_00242648(work, objw);
    if (work->m_flare && work->m_life > 150.0f) {
        abLensFlaer(objw->posi, (work->m_life - 150.0f) * 0.02111111f);
    }
}

extern "C" void func_00243428(OBJWORK *);

static inline f32 Larger(f32 x, f32 y) {
    if (!(x > y)) {
        return y;
    }
    return x;
}

extern "C" void abSetBosshitA(f32 *pos) {
    sceVu0FVECTOR diff;
    f32 velocity[4] = {20.0f, 18.0f, 28.0f, 40.0f};
    f32 width[4] = {10.0f, 1.8f, 1.2f, 1.2f};
    s32 step[4] = {10, 1, 1, 1};
    s32 flare[4] = {};
    flare[0] = 1;
    sceVu0IVECTOR color[4];
    color[0][0] = 128;
    color[0][1] = 64;
    color[0][2] = 32;
    color[1][0] = 255;
    color[1][1] = 128;
    color[1][2] = 32;
    color[2][0] = 192;
    color[2][1] = 16;
    color[2][2] = 0;
    color[3][0] = 192;
    color[3][1] = 16;
    color[3][2] = 0;
    s32 alpha[4] = {6, 2, 2, 2};
    s32 (&fade)[4] = alpha;
    ee_sub_xyzw(diff, pos, GameGbl.cam.posi);
    sceVu0FVECTOR sq;
    ee_mul_xyzw(sq, diff, diff);
    f32 distance = _sqrt(sq[0] + sq[1] + sq[2]) * 0.0015f;
    f32 scale = Larger(distance, 1.0f);
    for (s32 i = 0; i < 4; i++) {
        CObjBosshitA *work;
        OBJWORK *objw;
        if (!CObjBosshitA::Create(objw, work, pos, 31)) {
            return;
        }
        objw->drmiref = objw->dreff = func_00243428;
        func_002415A8(work, pos, velocity[i] * scale, width[i] * scale, step[i], flare[i], color[i], fade[i]);
    }
}

extern "C" void func_00242150(BosshitWork *pool, s32 n) {
    ((ParticleStorage<CParticleBosshitA> *)pool)->Reset(n);
}

extern "C" CParticleBosshitA *func_002421F0(ParticleStorage<CParticleBosshitA> *pool, CParticleBosshitA *top) {
    ParticleStorage<CParticleBosshitA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleBosshitA *addr = p;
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
CParticleBosshitA *CObjwork<CParticleBosshitA>::Next(CParticleBosshitA *top) {
    return ((ParticlePool<CParticleBosshitA> *)this)->Next(top);
}

extern "C" void func_002422D0(void *node) {
    freemem(node);
}

extern "C" void func_002422D8(WorkList *list) {
    ClearWork<func_00243438, func_002422D0>(list);
}

extern "C" void func_002423B0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002423B8(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002423C0(OBJWORK *objw) {
    if (objw) {
        CObjBosshitA *work = (CObjBosshitA *)objw->work;
        func_002422D8((WorkList *)&work->m_list);
        func_002423B0(work);
        abEraseObjwork(objw);
    }
}

#include "abe/ab_particle_draw.h"

struct BosshitADraw {
    typedef CParticleBosshitA Particle;
    typedef CBosshitAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE70; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00240BB8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00241050(p, (BosshitCommand *)cmd, model, pp);
    }
};

typedef ParticleUpdate<BosshitADraw, BosshitCommand> BosshitAUpdate;

extern "C" void func_00242418(CObjBosshitA *work, OBJWORK *objw) {
    BosshitAUpdate *update = (BosshitAUpdate *)work;
    s32 count = 0;
    for (CParticleBosshitA *p = update->Begin(); p; p = update->Next(p)) {
        count += func_00240FF8(p, &update->cmd);
    }
    if (!count) {
        func_002423C0(objw);
    }
}

template <>
void CObjwork<CParticleBosshitA>::CopyToSPAD(void *addr, CObjwork<CParticleBosshitA> *dst) {
    ((ParticlePool<CParticleBosshitA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleBosshitA> *)dst);
}

extern "C" s32 func_00242648(CObjBosshitA *work, OBJWORK *objw) {
    ParticleDraw<BosshitADraw, 5, 11, 0x70000280, 0x700002A0, 0x16E0, 0x700> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00243428(OBJWORK *objw) {
    func_00241E10((CObjBosshitA *)objw->work, objw);
}

extern "C" void func_00243438(void *data) {
    freemem(data);
}

extern "C" void func_00243440(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002434E0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00243500(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_00243508(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
