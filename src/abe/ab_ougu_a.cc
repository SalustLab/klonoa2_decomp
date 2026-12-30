#include "abe/ab_particle_update.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}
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

struct COuguAModel {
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

class CParticleOuguA : public CObject {
public:
    sceVu0FVECTOR pos;
} __attribute__((aligned(16)));

extern "C" COuguAModel *D_3FBFB0;

extern "C" void func_0029F730() {
    D_3FBFB0 = (COuguAModel *)getBuff(1, sizeof(COuguAModel), NULL, NULL);
    D_3FBFB0->Init(79);
}

extern "C" void func_0029F988(CGifPacket *pp, COuguAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    unsigned long tex0 = model->m_tex0;
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct OuguMotion {
    u8 unk[0x10];
    sceVu0FMATRIX matrix;
    sceVu0IVECTOR color;
    f32 speed;
};

extern "C" void func_002A1EE0(void *);

struct OuguSlots : ParticleStorage<CParticleOuguA> {
    OuguSlots() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002A1EE0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002A0B98(ParticleStorage<CParticleOuguA> *, s32);

struct OuguList {
    struct Node {
        OuguSlots work;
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

    void insert(iterator position, const OuguSlots &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const OuguSlots &x) {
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
                OuguSlots x;
                push_back(x);
                x.Free();
            }
            func_002A0B98(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" CParticleOuguA *func_002A0C38(ParticleStorage<CParticleOuguA> *, CParticleOuguA *);

struct CObjOuguA {
    OuguList m_list;
    OuguList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    OuguMotion cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;
    f32 time;
    f32 duration;
    sceVu0FVECTOR direction;

    static void Initialize();

    CParticleOuguA *Reserve(CParticleOuguA *top) {
        CParticleOuguA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_002A0C38(&m_cursor->work, top);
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

    CParticleOuguA *Reserve() {
        m_cursor = m_list.begin();
        OuguSlots::Cursor start = m_cursor->work.data;
        return Reserve(start);
    }

    static bool Create(OBJWORK *&objw, CObjOuguA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjOuguA *)getmem(sizeof(CObjOuguA));
        objw->stat0 = 6;
        objw->stat1 = 54;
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

extern "C" void func_0029FDB8(CParticleOuguA *, sceVu0FVECTOR);

extern "C" void func_0029FCA8(CParticleOuguA *p, OuguMotion *, OuguList::iterator *) {
    sceVu0FVECTOR pos;
    pos[0] = abFRand() * 800.0f + (-400.0f);
    pos[1] = abFRand() * 800.0f + (-400.0f);
    pos[2] = abFRand() * 390.0f + (-400.0f);
    pos[3] = 1.0f;
    func_0029FDB8(p, pos);
}

extern "C" void func_0029FDB8(CParticleOuguA *p, sceVu0FVECTOR pos) {
    ee_copy_qword(p->pos, pos);
}

extern "C" s32 func_0029FDD0(CParticleOuguA *p, OuguMotion *work) {
    f32 *pos = p->pos;
    ee_normalize_vf2((f32 *)0x70000010, pos);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -work->speed);
    sceVu0FVECTOR *spad = (sceVu0FVECTOR *)0x70000000;
    spad[1][3] = 0.0f;
    ee_add_xyzw(p->pos, p->pos, (f32 *)0x70000010);
    ee_copy_qword((f32 *)0x70000000, p->pos);
    s32 reset = false;
    f32 z = spad[0][2];
    if (z > -10.0f) {
        ((f32 *)0x70000000)[0] = abFRand() * 800.0f + (-400.0f);
        ((f32 *)0x70000000)[1] = abFRand() * 800.0f + (-400.0f);
        spad[0][2] = z - 390.0f;
        reset = true;
    }
    if (reset)
        func_0029FDB8(p, (f32 *)0x70000000);
    return true;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
extern "C" void func_00243508(f32 *, f32 *, f32 *);

extern "C" bool func_0029FF70(CParticleOuguA *p, OuguMotion *work, COuguAModel *model, CGifPacket *pp) {
    f32 *pos = p->pos;
    ee_normalize_vf2((f32 *)0x70000010, pos);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -work->speed);
    sceVu0FVECTOR *spad = (sceVu0FVECTOR *)0x70000000;
    spad[1][3] = 0.0f;
    ee_normalize_vf2((f32 *)0x70000010, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, 100.0f);
    ee_sub_xyzw((f32 *)0x70000030, pos, GameGbl.cam.posi);
    func_00243508((f32 *)0x70000020, (f32 *)0x70000030, (f32 *)0x70000010);
    ee_normalize_vf2((f32 *)0x70000020, (f32 *)0x70000020);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, 6.0f);
    spad[2][3] = 0.0f;
    ee_add_xyzw((f32 *)0x700000C0, pos, (f32 *)0x70000020);
    ee_add_xyzw((f32 *)0x700000D0, pos, (f32 *)0x70000010);
    ee_scale_xyzw((f32 *)0x70000010, (f32 *)0x70000010, -1.0f);
    ee_scale_xyzw((f32 *)0x70000020, (f32 *)0x70000020, -1.0f);
    ee_add_xyzw((f32 *)0x700000E0, pos, (f32 *)0x70000010);
    ee_add_xyzw((f32 *)0x700000F0, pos, (f32 *)0x70000020);
    ee_copy_qword((s32 *)0x70000040, work->color);
    if (p->pos[2] < -40.0f) {
        ((s32 *)0x70000040)[3] = work->speed * 2.0f;
    } else {
        ((s32 *)0x70000040)[3] = work->speed * 2.0f * (-10.0f - p->pos[2]) / 30.0f;
    }
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, work->matrix, ((sceVu0FVECTOR *)0x700000C0)[i], 0);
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

void CObjOuguA::Initialize() {
}

extern "C" void func_002A0410(CObjOuguA *work, sceVu0FVECTOR dir, f32 life) {
    work->cmd.speed = 0.0f;
    work->cmd.color[2] = work->cmd.color[1] = work->cmd.color[0] = 64;
    ee_copy_qword(work->direction, dir);
    work->time = work->duration = life;
    work->m_list.Reset(60, 30);
    s32 i = 0;
    CParticleOuguA *p = work->Reserve();
    for (; p; p = work->Reserve(p), i++) {
        func_0029FCA8(p, &work->cmd, &work->m_cursor);
        if (i >= 60) {
            break;
        }
    }
    work->clip.Disable();
}

extern "C" void func_002A0E60(CObjOuguA *, OBJWORK *);
extern "C" void func_002A0FB0(OBJWORK *);

extern "C" void func_002A0728(CObjOuguA *work, OBJWORK *objw) {
    if (--work->time > work->duration - 10.0f) {
        work->cmd.speed = (work->duration - work->time) * 5.0f;
    } else if (work->time <= 10.0f && objw) {
        objw->bun0 = 2;
    }
    func_002A0E60(work, objw);
}

extern "C" void func_002A0790(CObjOuguA *work, OBJWORK *objw) {
    if (--work->time <= 0.0f) {
        func_002A0FB0(objw);
    } else {
        work->cmd.speed = work->time * 5.0f;
        func_002A0E60(work, objw);
    }
}

extern "C" s32 func_002A10F0(void *work, OBJWORK *objw);

static inline void OuguAlign(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 *normal) {
    sceVu0FMATRIX facing;
    sceVu0FVECTOR *rows = facing;
    sceVu0FVECTOR basis[3];
    sceVu0FVECTOR *axes = basis;
    ee_normalize_vf2(basis[2], normal);
    basis[1][0] = 0.0f;
    axes[1][1] = 0.9999f;
    axes[1][2] = 0.001f;
    func_00243508(basis[0], basis[1], basis[2]);
    ee_normalize_vf2(basis[0], basis[0]);
    func_00243508(basis[1], basis[2], basis[0]);
    f32 *x = basis[0];
    f32 *y = basis[1];
    f32 *z = basis[2];
    ee_unit_matrix(facing);
    ee_copy_basis_rows(rows, x, y, z);
    facing[2][3] = 0.0f;
    facing[1][3] = 0.0f;
    facing[0][3] = 0.0f;
    ee_mul_matrix(dst, facing, src);
}

extern "C" void func_002A07D8(CObjOuguA *work, OBJWORK *objw) {
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    OuguAlign(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, work->direction);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, objw->posi);
    ee_mul_matrix(work->cmd.matrix, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    func_002A10F0(work, objw);
}

extern "C" void func_002A1ED0(OBJWORK *);

extern "C" void abSetOuguA(sceVu0FVECTOR pos, sceVu0FVECTOR direction, s32 life) {
    OBJWORK *objw;
    CObjOuguA *work;
    if (!CObjOuguA::Create(objw, work, pos))
        return;
    objw->drmiref = objw->dreff = func_002A1ED0;
    sceVu0FVECTOR dir;
    ee_scale_xyzw(dir, direction, -1.0f);
    func_002A0410(work, dir, life);
}

extern "C" void func_002A0B98(ParticleStorage<CParticleOuguA> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleOuguA *func_002A0C38(ParticleStorage<CParticleOuguA> *pool, CParticleOuguA *top) {
    ParticleStorage<CParticleOuguA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleOuguA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" CParticleOuguA *func_002A0CC8(ParticlePool<CParticleOuguA> *work, CParticleOuguA *top) {
    return work->Next(top);
}

extern "C" void func_002A0D18(void *data) {
    freemem(data);
}

extern "C" void func_002A0D20(WorkList *list) {
    ClearWork<func_002A1EE0, func_002A0D18>(list);
}

extern "C" void func_002A0DF8(void *data) {
    freemem(data);
}

extern "C" void func_002A0E00(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002A0E08(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002A0D20(list);
        func_002A0DF8(list);
        abEraseObjwork(objw);
    }
}

#include "abe/ab_particle_draw.h"

extern "C" ParticleSlot<0x20> *func_0029CDD0(ParticlePool<ParticleSlot<0x20> > *, ParticleSlot<0x20> *);

struct OuguADraw {
    typedef CParticleOuguA Particle;
    typedef COuguAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFB0; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029CDD0((ParticlePool<ParticleSlot<0x20> > *)p, (ParticleSlot<0x20> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0029F988(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0029FF70(p, (OuguMotion *)cmd, model, pp);
    }
};

typedef ParticleUpdate<OuguADraw, OuguMotion> OuguAUpdate;

extern "C" void func_002A0E60(CObjOuguA *work, OBJWORK *objw) {
    OuguAUpdate *update = (OuguAUpdate *)work;
    s32 count = 0;
    for (CParticleOuguA *p = update->Begin(); p; p = update->Next(p)) {
        count += func_0029FDD0(p, &update->cmd);
    }
    if (!count) {
        func_002A0E08(objw);
    }
}

extern "C" void func_002A0FA8(void *data) {
    freemem(data);
}

extern "C" void func_002A0FB0(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002A0D20(list);
        func_002A0FA8(list);
        abEraseObjwork(objw);
    }
}

template <>
void CObjwork<CParticleOuguA>::CopyToSPAD(void *addr, CObjwork<CParticleOuguA> *dst) {
    ((ParticlePool<CParticleOuguA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleOuguA> *)dst);
}

extern "C" s32 func_002A10F0(void *work, OBJWORK *objw) {
    ParticleDraw<OuguADraw, 7, 11, 0x700002A0, 0x700002C0, 0x1880, 0x3C0> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002A1ED0(OBJWORK *objw) {
    func_002A07D8((CObjOuguA *)objw->work, objw);
}

extern "C" void func_002A1EE0(void *data) {
    freemem(data);
}

extern "C" void func_002A1EE8(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002A1F88(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002A1FA8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002A1FB0(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
