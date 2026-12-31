#include "abe/ab_packet.h"
#include "abe/ab_worklist.h"
extern "C" {
#include "nakano/k_math.h"
}
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "abe/ab_access.h"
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

struct CKiryuAModel {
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

extern "C" sceVu0FMATRIX camrev;

class CParticleKiryuA : public CObject {
public:
    static void Initialize();
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_local;
    sceVu0FVECTOR m_previous;

    void SetPosition(f32 *pos) {
        ee_copy_qword(m_local, pos);
        ee_copy_qword(m_previous, pos);
        ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
        ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, GameGbl.cam.posi);
        ee_apply_matrix(m_pos, *(sceVu0FMATRIX *)0x70000080, pos);
    }
} __attribute__((aligned(16)));

struct KiryuParam {
    u8 unk[0x10];
    sceVu0IVECTOR color;
    sceVu0FVECTOR previous;
    sceVu0FVECTOR delta;
    f32 alpha;
};

extern "C" void func_0028DC88(void *);

struct KiryuWork : ParticleStorage<CParticleKiryuA> {
    KiryuWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0028DC88(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

static inline KiryuWork::Cursor operator-(const KiryuWork::Cursor &it, s32 n) {
    return it.ptr - n;
}

extern "C" void func_0028CB78(ParticleStorage<CParticleKiryuA> *, s32);

struct KiryuList {
    struct Node {
        KiryuWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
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

    void insert(iterator position, const KiryuWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const KiryuWork &x) {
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
                KiryuWork x;
                push_back(x);
                x.Free();
            }
            func_0028CB78(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

template <>
CParticleKiryuA *CObjwork<CParticleKiryuA>::Next(CParticleKiryuA *top);

extern "C" CParticleKiryuA *func_0028CC40(ParticleStorage<CParticleKiryuA> *, CParticleKiryuA *);

class CObjKiryuA {
public:
    KiryuList m_list;
    KiryuList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    KiryuParam m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;

    CParticleKiryuA *Reserve(CParticleKiryuA *top) {
        CParticleKiryuA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_0028CC40(&m_cursor->work, top);
                bool found = p != NULL;
                if (found) {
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

    CParticleKiryuA *Reserve() {
        m_cursor = m_list.begin();
        KiryuWork::Cursor start = m_cursor->work.data;
        return Reserve(start);
    }

    CParticleKiryuA *Next(CParticleKiryuA *top) {
        CParticleKiryuA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleKiryuA> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = KiryuWork::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleKiryuA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(KiryuWork::Cursor(m_cursor->work.data) - 1);
    }

    f32 Length() {
        sceVu0FVECTOR sq;
        ee_mul_xyzw(sq, m_cmd.delta, m_cmd.delta);
        return _sqrt(sq[0] + sq[1] + sq[2]);
    }

    static OBJWORK *m_instance;
    static void Initialize();
    static void Delete();
    static bool Create(OBJWORK *&objw, CObjKiryuA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjKiryuA *)getmem(sizeof(CObjKiryuA));
        objw->stat0 = 6;
        objw->stat1 = 30;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

OBJWORK *CObjKiryuA::m_instance;

extern "C" CKiryuAModel *D_3FBF94;

void CParticleKiryuA::Initialize() {
    D_3FBF94 = (CKiryuAModel *)getBuff(1, sizeof(CKiryuAModel), NULL, NULL);
    D_3FBF94->Init(79);
}

extern "C" void func_0028B3F8(CGifPacket *pp, CKiryuAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0028B820(CParticleKiryuA *particle, f32 *pos, void *state);

extern "C" void func_0028B718(CParticleKiryuA *particle, void *param, void *state) {
    sceVu0FVECTOR pos;
    pos[0] = abFRand() * 3000.0f + (-1500.0f);
    pos[1] = abFRand() * 3000.0f + (-1500.0f);
    pos[2] = abFRand() * 3800.0f + 200.0f;
    pos[3] = 1.0f;
    func_0028B820(particle, pos, state);
}

extern "C" void func_0028B820(CParticleKiryuA *particle, f32 *pos, void *state) {
    particle->SetPosition(pos);
}

extern "C" void func_0028B968(CParticleKiryuA *particle, f32 *pos) {
    particle->SetPosition(pos);
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
extern "C" bool func_0028BAB0() {
    return false;
}

extern "C" bool func_0028BAB8(CParticleKiryuA *particle, KiryuParam *param) {
    f32 *pos = (f32 *)0x70000000;
    ee_scale_xyzw((f32 *)0x70000000, param->delta, -10.0f);
    ee_add_xyz(particle->m_pos, particle->m_pos, (f32 *)0x70000000);
    ee_apply_matrix((f32 *)0x70000000, GameGbl.wvm, particle->m_pos);
    bool wrap = false;
    if (pos[0] < -1500.0f) {
        pos[0] += 3000.0f;
        wrap = true;
    } else if (pos[0] > 1500.0f) {
        pos[0] -= 3000.0f;
        wrap = true;
    }
    if (pos[1] < -1500.0f) {
        pos[1] += 3000.0f;
        wrap = true;
    } else if (pos[1] > 1500.0f) {
        pos[1] -= 3000.0f;
        wrap = true;
    }
    if (pos[2] < 200.0f) {
        pos[2] += 3800.0f;
        wrap = true;
    } else if (pos[2] > 4000.0f) {
        pos[2] -= 3800.0f;
        wrap = true;
    }
    if (wrap) {
        func_0028B968(particle, pos);
    } else {
        f32 *local = particle->m_local;
        ee_copy_qword(particle->m_previous, local);
        ee_copy_qword(local, (f32 *)0x70000000);
    }
    return true;
}

extern "C" bool func_0028BC68(CParticleKiryuA *p, KiryuParam *param, CKiryuAModel *model, CGifPacket *pp) {
    ee_copy_qword((f32 *)0x70000010, param->delta);
    ee_normalize_vf2((f32 *)0x70000010, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, 1600.0f);
    f32 *pos = p->m_pos;
    ee_sub_xyzw((f32 *)0x70000030, pos, GameGbl.cam.posi);
    func_00243508((f32 *)0x70000020, (f32 *)0x70000030, (f32 *)0x70000010);
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000020);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, 20.0f);
    ((f32 *)0x70000020)[3] = 0.0f;
    ee_add_xyzw((f32 *)0x700000C0, pos, (f32 *)0x70000020);
    ee_add_xyzw((f32 *)0x700000D0, pos, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -1.0f);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000E0, pos, (f32 *)0x70000010);
    ee_add_xyzw((f32 *)0x700000F0, pos, (f32 *)0x70000020);
    ee_copy_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm);
    ee_copy_qword((s32 *)0x70000040, param->color);
    if (p->m_local[2] < 3000.0f) {
        ((s32 *)0x70000040)[3] = param->alpha;
    } else {
        ((s32 *)0x70000040)[3] = param->alpha * (4000.0f - p->m_local[2]) / 1000.0f;
    }
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, ((sceVu0FVECTOR *)0x700000C0)[i], 0);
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

extern "C" bool func_0028C0C8(CParticleKiryuA *p, KiryuParam *param, CKiryuAModel *model, CGifPacket *pp) {
    f32 *pos = p->m_local;
    ee_sub_xyzw((f32 *)0x70000010, pos, p->m_previous);
    sceVu0FVECTOR sq;
    f32 *vel = (f32 *)0x70000010;
    ee_mul_xyzw(sq, vel, vel);
    f32 length = _sqrt(sq[0] + sq[1] + sq[2]);
    ee_normalize_vf2((f32 *)0x70000010, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, 1600.0f);
    func_00243508((f32 *)0x70000020, pos, (f32 *)0x70000010);
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000020);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, 20.0f);
    ((f32 *)0x70000020)[3] = 0.0f;
    ee_add_xyzw((f32 *)0x700000C0, pos, (f32 *)0x70000020);
    ee_add_xyzw((f32 *)0x700000D0, pos, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -1.0f);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000E0, pos, (f32 *)0x70000010);
    ee_add_xyzw((f32 *)0x700000F0, pos, (f32 *)0x70000020);
    ee_copy_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.vsm);
    ee_copy_qword((s32 *)0x70000040, param->color);
    s32 alpha;
    if (p->m_local[2] < 3000.0f) {
        alpha = length;
    } else {
        alpha = length * (4000.0f - p->m_local[2]) / 1000.0f;
    }
    ((CIVector *)0x70000040)->a = alpha;
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, ((sceVu0FVECTOR *)0x700000C0)[i], 0);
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

void CObjKiryuA::Initialize() {
    m_instance = NULL;
}

void CObjKiryuA::Delete() {
    if (m_instance) {
        m_instance->bun0 = 2;
        m_instance = NULL;
    }
}

extern "C" void func_0028DC78(OBJWORK *objw);

typedef ParticlePool<CParticleKiryuA> KiryuPool;

extern "C" void func_0028CCD0(KiryuPool *pool, s32, s32);

extern "C" void func_0028C570(CObjKiryuA *work, OBJWORK *objw, CAM_WORK *cam, sceVu0IVECTOR color) {
    CObjKiryuA::m_instance = objw;
    f32 *previous = work->m_cmd.previous;
    OBJWORK *player = abGetKlonoa(0);
    ee_copy_qword(previous, player->posi);
    work->m_cmd.delta[0] = 0.0f;
    work->m_cmd.delta[1] = 0.0f;
    work->m_cmd.delta[2] = 0.0f;
    work->m_cmd.delta[3] = 0.0f;
    ee_copy_qword(work->m_cmd.color, color);
    work->m_list.Reset(28, 28);
    s32 i = 0;
    CParticleKiryuA *p = work->Reserve();
    for (; p; i++) {
        func_0028B718(p, &work->m_cmd, &work->m_cursor);
        if (i >= 28) {
            break;
        }
        CParticleKiryuA *next = work->Reserve(p);
        if (!next) {
            break;
        }
        p = next;
    }
    work->m_clip.Disable();
}

static inline void VisitKiryuPool(CObjKiryuA *work) {
    func_0028CCD0((KiryuPool *)&work->m_list.begin()->work, 2, 8);
}

extern "C" void func_0028C898(CObjKiryuA *work) {
    VisitKiryuPool(work);
    OBJWORK *player = abGetKlonoa(0);
    ee_copy_qword((f32 *)0x70000000, player->posi);
    f32 *delta = work->m_cmd.delta;
    f32 *previous = work->m_cmd.previous;
    ee_sub_xyzw(delta, (f32 *)0x70000000, previous);
    ee_copy_qword(previous, (f32 *)0x70000000);
    f32 speed = work->Length() < 3.0f ? 3.0f : work->Length();
    work->m_cmd.alpha = (speed - 3.0f) * 2.7f;
    if (work->m_cmd.alpha > 40.0f) {
        work->m_cmd.alpha = 40.0f;
    }
    for (CParticleKiryuA *p = work->Begin(); p; p = work->Next(p)) {
        func_0028BAB8(p, &work->m_cmd);
    }
}

extern "C" void abSetKiryuA() {
    OBJWORK *objw;
    CObjKiryuA *work;

    if (!CObjKiryuA::m_instance && CObjKiryuA::Create(objw, work)) {
        sceVu0IVECTOR color;
        objw->dreff = func_0028DC78;
        objw->drmiref = func_0028DC78;
        color[2] = color[1] = color[0] = 96;
        color[3] = 128;
        func_0028C570(work, objw, &GameGbl.cam, color);
    }
}

extern "C" void abDeleteKiryuA() {
    CObjKiryuA::Delete();
}

// The 0x40-byte slot reset at 0x28CB78 constructs a pair of vectors.
struct KiryuSlot : CObject {
    struct Point {
        sceVu0FVECTOR v;
        Point() {}
    } positions[2];
    sceVu0FVECTOR previous;
};

extern "C" void func_0028CB78(ParticleStorage<CParticleKiryuA> *pool, s32 n) {
    ((ParticleStorage<KiryuSlot> *)pool)->Reset(n);
}

extern "C" CParticleKiryuA *func_0028CC40(ParticleStorage<CParticleKiryuA> *pool, CParticleKiryuA *top) {
    ParticleStorage<CParticleKiryuA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleKiryuA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_0028CCD0(KiryuPool *pool, s32, s32) {
    KiryuPool::iterator it = pool->begin;
    for (int i = 0; i < 5 && it != KiryuPool::iterator(pool->end); i++) {
        // Retail walks up to five batches of 50 without accessing the particles.
        for (int j = 0; j < 50 && it != KiryuPool::iterator(pool->end); j++, it++) {
        }
    }
}

template <>
CParticleKiryuA *CObjwork<CParticleKiryuA>::Next(CParticleKiryuA *top) {
    return ((ParticlePool<CParticleKiryuA> *)this)->Next(top);
}

template <>
void CObjwork<CParticleKiryuA>::CopyToSPAD(void *addr, CObjwork<CParticleKiryuA> *dst) {
    ((ParticlePool<CParticleKiryuA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleKiryuA> *)dst);
}

#include "abe/ab_particle_draw.h"

struct KiryuADraw {
    typedef CParticleKiryuA Particle;
    typedef CKiryuAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBF94; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0028B3F8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0028BC68(p, (KiryuParam *)cmd, model, pp);
    }
};

extern "C" s32 func_0028CE98(CObjKiryuA *work, OBJWORK *objw) {
    ParticleDraw<KiryuADraw, 5, 11, 0x70000280, 0x700002A0, 0x16E0, 0x700> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0028DC78(OBJWORK *objw) {
    func_0028CE98((CObjKiryuA *)objw->work, objw);
}

extern "C" void func_0028DC88(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0028DC90(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0028DD30(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0028DD50(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0028DD58(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
