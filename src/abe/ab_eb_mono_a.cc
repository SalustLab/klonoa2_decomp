#include "abe/ab_particle_draw.h"
#include "abe/ab_heap.h"
#include <ee_vu0.h>
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_qword.h>
#include "abe/ab_access.h"
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

class CParticleEbMonoA : public CObject {
public:
    static void Initialize();
    u8 model;
    s16 alpha;
    s16 fade;
    f32 zoom;
    f32 dzoom;
    f32 rot[3];
    ParticleMatrix mat;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vel;
} __attribute__((aligned(16)));

template <>
void CObjwork<CParticleEbMonoA>::CopyToSPAD(void *, CObjwork<CParticleEbMonoA> *);
template <>
CParticleEbMonoA *CObjwork<CParticleEbMonoA>::Next(CParticleEbMonoA *);

struct MonoCommand {
    u8 unk00[0x10];
    sceVu0FMATRIX mat;
    sceVu0IVECTOR color;
    sceVu0IVECTOR delta;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR pos2;
    sceVu0FVECTOR vel;
};

extern f32 gravity;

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

struct MonoBillboard {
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

    static void Rotate(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *basis = rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(basis, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
} __attribute__((aligned(16)));

struct MonoModel {
    u128 header;
    MonoBillboard billboard[6];
};

extern "C" MonoModel *D_3FBE94;

void CParticleEbMonoA::Initialize() {
    D_3FBE94 = (MonoModel *)getBuff(1, sizeof(MonoModel), NULL, NULL);
    D_3FBE94->billboard[0].Init(6);
    D_3FBE94->billboard[1].Init(5);
    D_3FBE94->billboard[2].Init(7);
    D_3FBE94->billboard[3].Init(8);
    D_3FBE94->billboard[4].Init(9);
    D_3FBE94->billboard[5].Init(10);
}

extern "C" {

void func_0024F188(CGifPacket *pp, void *) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void func_0024F290(CParticleEbMonoA *p, MonoCommand *cmd) {
    ee_copy_qword(p->pos, cmd->pos);
    ee_copy_qword(p->vel, cmd->vel);
    p->rot[0] = M_PIf / 2;
    p->rot[1] = abFRand() * 1.2f + (-0.6f);
    p->rot[2] = 0.0f;
    p->model = abRand() % 6U;
    p->alpha = cmd->color[3] << 7;
    p->fade = cmd->delta[3] << 7;
    p->zoom = abFRand() * (1.3f - 0.7f) + 0.7f;
    p->dzoom = 0.09f;
}

bool func_0024F3A0(CParticleEbMonoA *p, MonoCommand *cmd) {
    p->zoom += p->dzoom;
    if (p->zoom < 0.7f || p->zoom > 1.3f) {
        p->dzoom = -p->dzoom;
    }
    p->rot[2] += 0.18f;
    if (p->rot[2] > M_PIf) {
        p->rot[2] -= M_TWOPIf;
    }
    ee_unit_matrix((sceVu0FVECTOR *)0x700000C0);
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[2];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = (sceVu0FVECTOR *)0x700000C0;
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[0];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *dst = p->mat.Get();
        sceVu0FVECTOR *src = (sceVu0FVECTOR *)0x700000C0;
        f32 a = p->rot[1];
        f32 sn = _sin(a);
        f32 cs = _cos(a);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }
    ee_mul_matrix((sceVu0FVECTOR *)0x700000C0, cmd->mat, p->mat.Get());
    ee_apply_matrix((f32 *)0x70000000, (sceVu0FVECTOR *)0x700000C0, p->pos);
    return true;
}

void func_0024F838(CParticleEbMonoA *p, MonoCommand *cmd) {
    p->vel[0] = cmd->pos[0] * 0.04f;
    p->vel[1] = (abFRand() * -4.8999996f + (-2.1000001f)) * gravity;
    p->vel[2] = cmd->pos[1] * 0.04f;
    p->vel[3] = 0.0f;
    ee_copy_qword(p->pos, cmd->pos2);
    ee_unit_matrix(p->mat.Get());
}

bool func_0024F8F8(CParticleEbMonoA *p, MonoCommand *) {
    ee_add_xyzw(p->pos, p->pos, p->vel);
    p->vel[1] += gravity * 0.5f;
    p->alpha -= p->fade;
    if (p->alpha < p->fade) {
        p->Delete();
    }
    return true;
}

}

extern "C" sceVu0FMATRIX camrev;

extern "C" bool func_0024F960(CParticleEbMonoA *p, MonoCommand *cmd, MonoModel *models, CGifPacket *pp) {
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(models->billboard[p->model].m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(models->billboard[p->model].m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    ee_copy_qword((s32 *)0x70000040, cmd->color);
    ((s32 *)0x70000040)[3] = p->alpha >> 7;
    ee_mul_matrix((sceVu0FVECTOR *)0x700000C0, cmd->mat, p->mat.Get());
    ee_apply_matrix((f32 *)0x70000000, (sceVu0FVECTOR *)0x700000C0, p->pos);
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = 28.0f * p->zoom;
    (*(sceVu0FMATRIX *)0x70000080)[1][1] = 28.0f / p->zoom;
    MonoBillboard::Rotate(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->rot[2]);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    MonoBillboard *model = &models->billboard[p->model];
    CGifPacket::CData *r = pp->m_end;
    s32 *rgba = (s32 *)0x70000040;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, model->m_data[i + 1], 0);
        r[2].word[3] = 0;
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

template <class T, void (*release)(void *)>
struct MonoPool : ParticleStorage<T> {
    MonoPool() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            release(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002523B8(void *);
typedef MonoPool<CParticleEbMonoA, func_002523B8> ParticleSlots;
extern "C" void func_002511F0(ParticleSlots *, s32);

template <class Pool, void (*reset)(Pool *, s32)>
struct MonoList {
    struct Node {
        Pool work;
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

    void insert(iterator position, const Pool &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const Pool &x) {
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
                Pool x;
                push_back(x);
                x.Free();
            }
            reset(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" CParticleEbMonoA *func_002512B8(ParticleSlots *, CParticleEbMonoA *);

static inline ParticleSlots::Cursor operator-(const ParticleSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct MonoData {
    MonoList<ParticleSlots, func_002511F0> m_list;
    MonoList<ParticleSlots, func_002511F0>::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    MonoCommand cmd;
    f32 scale;
    f32 angle;
    u8 unkD8[8];
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;
    s32 frame;
    u8 unk124[0xC];

    CParticleEbMonoA *Reserve() {
        m_cursor = m_list.begin();
        ParticleSlots::Cursor start = m_cursor->work.data;
        CParticleEbMonoA *top = start;
        CParticleEbMonoA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_002512B8(&m_cursor->work, top);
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

    CParticleEbMonoA *Next(CParticleEbMonoA *top) {
        CParticleEbMonoA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleEbMonoA> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = ParticleSlots::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleEbMonoA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(ParticleSlots::Cursor(m_cursor->work.data) - 1);
    }
};

struct CObjEbMonoA : MonoData {
    static bool Create(OBJWORK *&objw, CObjEbMonoA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjEbMonoA *)getmem(sizeof(CObjEbMonoA));
        objw->stat0 = 6;
        objw->stat1 = 26;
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

struct CObjEcMonoA : MonoData {
    f32 *pos;
    OBJWORK *mochi;

    static bool Create(OBJWORK *&objw, CObjEcMonoA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjEcMonoA *)getmem(sizeof(CObjEcMonoA));
        objw->stat0 = 6;
        objw->stat1 = 28;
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

extern s32 game_count;

extern "C" {
void abSetItemptclA2(f32 *, f32, s32, f32 *);
void func_002523A8(OBJWORK *);
void func_00252350(OBJWORK *);
void func_002505E0(CObjEbMonoA *, OBJWORK *);
void func_00250BB8(CObjEcMonoA *, OBJWORK *);

void func_00250120(CObjEbMonoA *w, f32 *pos, s32 *color, f32 scale) {
    ee_copy_qword(w->cmd.pos, pos);
    ee_copy_qword(w->cmd.pos2, pos);
    s32 alpha = color[3];
    w->cmd.delta[3] = 4;
    SETVEC(w->cmd.color, 128, 128, 128, alpha);
    w->scale = 0.0f;
    w->angle = abFRand() - 0.5f;
    w->frame = 0;
    w->m_list.Reset(6, 6);
    w->clip.Disable();
}

void func_002503C0(CObjEbMonoA *w, OBJWORK *objw) {
    f32 a = -M_PIf;
    f32 radius = 60.0f;
    for (; a < M_PIf; a += M_TWOPIf / 6) {
        CParticleEbMonoA *p = w->Reserve();
        if (!p) {
            continue;
        }
        f32 cs = _cos(a);
        f32 sn = _sin(a);
        ((f32 *)0x70000000)[0] = cs;
        ((f32 *)0x70000000)[1] = sn;
        ((f32 *)0x70000000)[2] = 0.0f;
        ((f32 *)0x70000000)[3] = 0.0f;
        ee_scale_xyzw(w->cmd.pos, (f32 *)0x70000000, abFRand() * 18.0f + radius);
        w->cmd.pos[3] = 1.0f;
        func_0024F290(p, &w->cmd);
        func_0024F838(p, &w->cmd);
    }
    ee_unit_matrix(w->cmd.mat);
    objw->drmiref = objw->dreff = func_002523A8;
    func_002505E0(w, objw);
    objw->bun0 = 1;
}

void func_002505E0(CObjEbMonoA *w, OBJWORK *objw) {
    w->frame++;
    s32 active = 0;
    for (CParticleEbMonoA *p = w->Begin(); p; p = w->Next(p)) {
        active += func_0024F8F8(p, &w->cmd);
    }
    if (!active) {
        func_00252350(objw);
    }
}

void func_00250730(CObjEcMonoA *w, f32 *pos, f32 scale) {
    w->mochi = abGetMochifuku(0);
    ee_copy_qword(w->cmd.pos, pos);
    ee_copy_qword(w->cmd.pos2, pos);
    SETVEC(w->cmd.color, 128, 128, 128, 128);
    w->cmd.delta[3] = 8;
    w->scale = 1.0f;
    w->angle = abFRand() - 0.5f;
    w->pos = pos;
    w->frame = 0;
    w->m_list.Reset(6, 6);
    w->clip.Disable();
}

void func_002509E0(CObjEcMonoA *w, OBJWORK *objw) {
    f32 a = -M_PIf;
    f32 radius = 60.0f;
    for (; a < M_PIf; a += M_TWOPIf / 6) {
        CParticleEbMonoA *p = w->Reserve();
        if (!p) {
            continue;
        }
        f32 cs = _cos(a);
        f32 sn = _sin(a);
        ((f32 *)0x70000000)[0] = cs;
        ((f32 *)0x70000000)[1] = sn;
        ((f32 *)0x70000000)[2] = 0.0f;
        ((f32 *)0x70000000)[3] = 0.0f;
        ee_scale_xyzw(w->cmd.pos, (f32 *)0x70000000, abFRand() * 18.0f + radius);
        w->cmd.pos[3] = 1.0f;
        func_0024F290(p, &w->cmd);
    }
    objw->drmiref = objw->dreff = func_002523A8;
    func_00250BB8(w, objw);
    objw->bun0 = 1;
}

void func_00250BB8(CObjEcMonoA *w, OBJWORK *objw) {
    OBJWORK *mochi = abGetMochifuku(0);
    if (w->mochi && !mochi) {
        ee_copy_qword(objw->posi, w->pos);
        w->pos = objw->posi;
    }
    w->mochi = mochi;
    if (++w->frame < 40) {
        w->angle += 0.16f;
        w->scale -= 0.025f;
        if (w->angle > M_PIf) {
            w->angle -= M_TWOPIf;
        }
        sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
        ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
        mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = w->scale;
        ee_translate_matrix(w->cmd.mat, *(sceVu0FMATRIX *)0x70000080, w->pos);
        for (CParticleEbMonoA *p = w->Begin(); p; p = w->Next(p)) {
            func_0024F3A0(p, &w->cmd);
        }
    } else {
        func_00252350(objw);
    }
    // Retail still runs the even-frame effect after the release at 0x00250DD0.
    // Its position load at 0x00250EE0 uses the same work pointer.
    if (game_count % 2 == 0) {
        CFVector vel(abFRand() - 0.5f, abFRand() - 0.5f, abFRand() - 0.5f, 0.0f);
        ee_scale_xyzw(&vel.x, &vel.x, 1.0f);
        f32 area = vel.w;
        abSetItemptclA2(w->pos, area, 16, &vel.x);
    }
}

void abSetEbMonoA(f32 *pos) {
    OBJWORK *objw;
    CObjEbMonoA *work;
    if (CObjEbMonoA::Create(objw, work, pos)) {
        sceVu0IVECTOR color;
        color[3] = 128;
        func_00250120(work, objw->posi, color, 10.0f);
    }
}

void abSetEcMonoA(f32 *pos) {
    OBJWORK *objw;
    CObjEcMonoA *work;
    if (CObjEcMonoA::Create(objw, work, pos)) {
        sceVu0IVECTOR color;
        color[3] = 128;
        // Retail stores alpha at 0x00251068 even though this call omits the colour vector.
        func_00250730(work, pos, 10.0f);
    }
}

void abSetEcWaveA(f32 *, f32);
void abSetEbWaveA(f32 *, f32);
void func_00289F68(f32 *, f32 *, f32);
void abAttachPoolA_Objwork(OBJWORK *, f32, f32);
void abDetachPoolA_Objwork(OBJWORK *);

void abSetEnemyCatch(OBJWORK *objw) {
    objw->posi[3] = 1.0f;
    abSetEcWaveA(objw->posi, 1.0f);
    abSetEcMonoA(objw->posi);
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 1.0f;
    ((f32 *)0x70000000)[2] = 0.0f;
    ((f32 *)0x70000000)[3] = 1.0f;
    for (int i = 0; i < 32; i++) {
        func_00289F68(objw->posi, (f32 *)0x70000000, 4.0f);
    }
    abAttachPoolA_Objwork(objw, 30.0f, 1.0f);
}

void abSetEnemyBreak(OBJWORK *objw) {
    objw->posi[3] = 1.0f;
    abSetEbWaveA(objw->posi, 1.0f);
    abSetEbMonoA(objw->posi);
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 1.0f;
    ((f32 *)0x70000000)[2] = 0.0f;
    ((f32 *)0x70000000)[3] = 1.0f;
    for (int i = 0; i < 32; i++) {
        func_00289F68(objw->posi, (f32 *)0x70000000, 6.0f);
    }
    abDetachPoolA_Objwork(objw);
}
}

extern "C" void func_002511F0(ParticleSlots *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleEbMonoA *func_002512B8(ParticleSlots *pool, CParticleEbMonoA *top) {
    ParticleStorage<CParticleEbMonoA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleEbMonoA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in the first halfword.
    *(u16 *)addr = 1;
    return addr;
}

template <>
void CObjwork<CParticleEbMonoA>::CopyToSPAD(void *addr, CObjwork<CParticleEbMonoA> *dst) {
    ((ParticlePool<CParticleEbMonoA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleEbMonoA> *)dst);
}

template <>
CParticleEbMonoA *CObjwork<CParticleEbMonoA>::Next(CParticleEbMonoA *top) {
    return ((ParticlePool<CParticleEbMonoA> *)this)->Next(top);
}


struct EbMonoADraw {
    typedef CParticleEbMonoA Particle;
    typedef MonoModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE94; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0024F188(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0024F960(p, (MonoCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00251480(WorkList *work, OBJWORK *objw) {
    ParticleDraw<EbMonoADraw, 11, 67, 0x70000660, 0x70000680, 0x680, 0x300> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_00252260(void *ptr) {
    freemem(ptr);
}

void func_00252268(WorkList *list) {
    ClearWork<func_002523B8, func_00252260>(list);
}

void func_00252340(void *ptr) {
    freemem(ptr);
}

void func_00252348(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00252350(OBJWORK *objw) {
    if (objw) {
        WorkList *work = (WorkList *)objw->work;
        func_00252268(work);
        func_00252340(work);
        abEraseObjwork(objw);
    }
}

void func_002523A8(OBJWORK *objw) {
    func_00251480((WorkList *)objw->work, objw);
}

void func_002523B8(void *ptr) {
    freemem(ptr);
}

}

extern "C" void func_002523C0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_00252460(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00252480(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
