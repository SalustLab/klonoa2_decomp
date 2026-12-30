#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_particle_reserve.h"

extern "C" {
#include "nakano/objfunc.h"
}

#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" f32 gravity;

struct ItemCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    f32 m_zoom;
    f32 m_gravity;
};

struct ItemTex0 {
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

struct FENV {
    f32 x, y, w, h, tw, th;
};

static inline void Get(FENV *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    ItemTex0 *tex = (ItemTex0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

class CBillBoardSprite {
protected:
    friend class CParticleItemptclA;
    CGifPacket::CData *m_regs;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }

public:
    sceVu0FVECTOR m_point[2];
    sceVu0FVECTOR m_texel[2];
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
            m_texel[0][0] = x;
            m_texel[0][1] = y;
            m_texel[0][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + h;
            m_texel[1][0] = x;
            m_texel[1][1] = y;
            m_texel[1][2] = 1.0f;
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
};

class CParticleItemptclA : public CObject {
    f32 m_zoom;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    sceVu0IVECTOR m_color;

public:
    static CBillBoardSprite *ptclModelData;
    static CBillBoardSprite *ptclModelTable;
    static void Initialize();
    void Init(ItemCommand *cmd);
    s32 Func(ItemCommand *cmd);
    bool MakePacket(ItemCommand *cmd, CBillBoardSprite *model, CGifPacket *pp);
    static void MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model);
};

extern "C" sceVu0FMATRIX camrev;
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

void CParticleItemptclA::Initialize() {
    ptclModelData = ptclModelTable = (CBillBoardSprite *)getBuff(1, sizeof(CBillBoardSprite) * 2, NULL, NULL);
    CBillBoardSprite *model = &ptclModelData[0];
    model->Init(17);
    ItemTex0 *tex = (ItemTex0 *)&model->m_tex0;
    tex->TCC = 0;
    tex->TFX = 0;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
    model = &ptclModelData[1];
    model->Init(0);
    tex = (ItemTex0 *)&model->m_tex0;
    tex->TCC = 1;
    tex->TFX = 0;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
}

void CParticleItemptclA::MakeDrawEnv(CGifPacket *pp, CBillBoardSprite *model) {
    pp->Add(SCE_GS_ALPHA_2, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0));
    pp->Add(SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF(140, 10, 1));
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, model->m_tex0);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleItemptclA::Init(ItemCommand *cmd) {
    ee_copy_qword(m_posi, cmd->m_posi);
    ee_copy_qword(m_speed, cmd->m_speed);
    ee_copy_qword(m_color, cmd->m_color);
    ((CIVector *)m_color)->a -= abRand() % 32;
    m_zoom = cmd->m_zoom * (abFRand() * 0.75f + 0.25f);
}

s32 CParticleItemptclA::Func(ItemCommand *cmd) {
    ee_add_xyzw(m_posi, m_posi, m_speed);
    m_speed[1] += cmd->m_gravity * gravity;
    ee_scale_xyzw(m_speed, m_speed, 0.99f);
    m_color[3] -= 2;
    if (m_color[3] < 2) {
        Delete();
    }
    return 1;
}

bool CParticleItemptclA::MakePacket(ItemCommand *cmd, CBillBoardSprite *model, CGifPacket *pp) {
    s32 *color = (s32 *)0x70000040;
    for (s32 i = 0; i < 3; i++) {
        color[i] = m_color[i] + m_color[3];
        if (color[i] > 255) {
            color[i] = 255;
        }
    }
    ((s32 *)0x70000040)[3] = m_color[3];
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    // The scratchpad draw reads zoom after the colour loop at 0x0027B860.
    f32 zoom = ((volatile CParticleItemptclA *)this)->m_zoom;
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = zoom;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, m_posi);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    s32 valid = 0, visible = 0;
    for (s32 i = 0; i < 2; i++) {
        // 0x0027D544 passes the model at 0x700001D0. Reload its cursor at 0x0027B9E8.
        CGifPacket::CData *r = ((volatile CBillBoardSprite *)model)->m_regs;
        ee_copy_qword(&r[0], model->m_texel[i]);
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

extern "C" void func_0027D900(void *);

struct ItemWork {
    struct Cursor {
        CParticleItemptclA *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleItemptclA *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    ItemWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0027D900(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0027C7D8(ItemWork *, s32);

struct ItemList {
    struct Node {
        ItemWork work;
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

    void insert(iterator position, const ItemWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ItemWork &x) {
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
                ItemWork x;
                push_back(x);
                x.Free();
            }
            func_0027C7D8(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

class CObjItemptclA;
extern "C" void func_0027BDF8(CObjItemptclA *work, f32 *vf, f32 area, s32 *color, f32 *speed, f32 zoom);

class CObjItemptclA {
    friend void func_0027BDF8(CObjItemptclA *, f32 *, f32, s32 *, f32 *, f32);
    ItemList m_list;
    u8 unk24[0xC];
    ItemCommand m_command;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;

public:
    s8 m_texture;
    static CObjItemptclA *m_instance;
    void Init(s32 texture, f32 gravity);
    template<class T> static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->work = work;
        objw->stat0 = 6;
        objw->stat1 = 33;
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
    static void Initialize();
};

class CObjBubbleB : public CObjItemptclA {
public:
    static CObjBubbleB *m_instance;
    static void Initialize();
};

CObjBubbleB *CObjBubbleB::m_instance = NULL;
CObjItemptclA *CObjItemptclA::m_instance = NULL;
CBillBoardSprite *CParticleItemptclA::ptclModelData = NULL;
CBillBoardSprite *CParticleItemptclA::ptclModelTable = NULL;

extern "C" void func_0027D908(OBJWORK *objw);

extern "C" CObjItemptclA *func_0027BAF8() {
    if (CObjItemptclA::m_instance) {
        return CObjItemptclA::m_instance;
    }
    ((f32 *)0x70000000)[0] = 0;
    ((f32 *)0x70000000)[1] = 0;
    ((f32 *)0x70000000)[2] = 0;
    ((f32 *)0x70000000)[3] = 1;
    OBJWORK *objw;
    if (!CObjItemptclA::Create(objw, CObjItemptclA::m_instance, (f32 *)0x70000000)) {
        return NULL;
    }
    objw->dreff = func_0027D908;
    objw->drmiref = func_0027D908;
    CObjItemptclA::m_instance->Init(0, 0.0025f);
    return CObjItemptclA::m_instance;
}

void CObjItemptclA::Initialize() {
    m_instance = NULL;
}

void CObjItemptclA::Init(s32 texture, f32 gravity) {
    m_command.m_gravity = gravity;
    m_texture = texture;
    m_list.Reset(308, 44);
    m_clip.Disable();
}

extern "C" CParticleItemptclA *func_0027C878(ParticleStorage<CParticleItemptclA> *, CParticleItemptclA *);
typedef ParticleReserve<CParticleItemptclA, ParticleStorage<CParticleItemptclA>, func_0027C878> ItemEmission;

static inline f32 abFRand(f32 min, f32 max) {
    return min + (max - min) * abFRand();
}

extern "C" void func_0027BDF8(CObjItemptclA *work, f32 *vf, f32 area, s32 *color, f32 *speed, f32 zoom) {
    CParticleItemptclA *p = ((ItemEmission *)work)->Reserve();
    area *= 0.5f;
    f32 x = abFRand(-area, area);
    f32 y = abFRand(-area, area);
    f32 z = abFRand(-area, area);
    SETVEC(((f32 *)SPR_MEM), x, y, z, 0.0f);
    ee_add_xyzw(work->m_command.m_posi, vf, (f32 *)SPR_MEM);
    ee_copy_qword(work->m_command.m_color, color);
    ee_copy_qword(work->m_command.m_speed, speed);
    work->m_command.m_speed[1] *= gravity;
    work->m_command.m_zoom = zoom;
    if (p) {
        p->Init(&work->m_command);
    }
}

template <>
CParticleItemptclA *CObjwork<CParticleItemptclA>::Next(CParticleItemptclA *);

#include "abe/ab_particle_draw.h"

struct ItemptclADraw {
    typedef CParticleItemptclA Particle;
    typedef CBillBoardSprite ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        Particle::MakeDrawEnv(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return p->MakePacket((ItemCommand *)cmd, model, pp);
    }
};

typedef ParticleUpdate<ItemptclADraw, ItemCommand> ItemptclAUpdate;

extern "C" void func_0027C038(CObjItemptclA *work, OBJWORK *objw) {
    ItemptclAUpdate *update = (ItemptclAUpdate *)work;
    for (CParticleItemptclA *p = update->Begin(); p; p = update->Next(p)) {
        p->Func(&update->cmd);
    }
}

extern "C" s32 func_0027CA40(CObjItemptclA *work, OBJWORK *objw);

extern "C" void func_0027C158(CObjItemptclA *work, OBJWORK *objw) {
    CParticleItemptclA::ptclModelData = &CParticleItemptclA::ptclModelTable[work->m_texture];
    func_0027CA40(work, objw);
}

extern "C" void func_0027D8F0(OBJWORK *objw);

extern "C" CObjBubbleB *func_0027C178() {
    if (CObjBubbleB::m_instance) {
        return CObjBubbleB::m_instance;
    }
    ((f32 *)0x70000000)[0] = 0;
    ((f32 *)0x70000000)[1] = 0;
    ((f32 *)0x70000000)[2] = 0;
    ((f32 *)0x70000000)[3] = 1;
    OBJWORK *objw;
    if (!CObjBubbleB::Create(objw, CObjBubbleB::m_instance, (f32 *)0x70000000)) {
        return NULL;
    }
    objw->dreff = func_0027D8F0;
    objw->drmiref = func_0027D8F0;
    CObjBubbleB::m_instance->Init(1, -0.1f);
    return CObjBubbleB::m_instance;
}

void CObjBubbleB::Initialize() {
    m_instance = NULL;
}

extern "C" s32 *abGetColor(s32 color) {
    static s32 color_tbl[7][4] = {
        {255, 32, 32, 128},
        {32, 255, 32, 128},
        {0, 64, 255, 128},
        {255, 255, 0, 128},
        {0, 255, 255, 128},
        {255, 0, 255, 128},
        {255, 255, 255, 128},
    };
    s32 n_color = 0;
    s32 color_id[32];
    for (s32 i = 0; i < 32; i++) {
        if ((color >> i) & 1) {
            color_id[n_color++] = i;
        }
    }
    return color_tbl[color_id[abRand() % n_color]];
}

extern "C" void abSetItemptclA(f32 *vf, f32 area, s32 color, s32 count) {
    CObjItemptclA *instance = func_0027BAF8();
    if (instance) {
        for (s32 i = 0; i < count; i++) {
            sceVu0FVECTOR speed;
            f32 x = abFRand() - 0.5f;
            f32 y = abFRand() - 0.5f;
            f32 z = abFRand() - 0.5f;
            speed[0] = x;
            speed[1] = y;
            speed[2] = z;
            speed[3] = 0.0f;
            ee_scale_xyzw(speed, speed, 3.0f);
            func_0027BDF8(instance, vf, area, abGetColor(color), speed, 20.0f);
        }
    }
}

extern "C" void abSetItemptclA2(f32 *vf, f32 area, s32 color, f32 *speed) {
    CObjItemptclA *instance = func_0027BAF8();
    if (instance) {
        func_0027BDF8(instance, vf, area, abGetColor(color), speed, 20.0f);
    }
}

extern "C" void abSetItemptclA3(f32 *vf, f32 area, s32 color, f32 *speed, f32 zoom) {
    CObjItemptclA *instance = func_0027BAF8();
    if (instance) {
        func_0027BDF8(instance, vf, area, abGetColor(color), speed, zoom);
    }
}

extern "C" void func_0027C5E0(f32 *vf, f32 area, s32 count) {
    CObjBubbleB *instance = func_0027C178();
    sceVu0IVECTOR color;
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = 96;
    if (instance) {
        for (s32 i = 0; i < count; i++) {
            sceVu0FVECTOR speed;
            f32 x = abFRand() - 0.5f;
            f32 y = abFRand() - 0.5f;
            f32 z = abFRand() - 0.5f;
            speed[0] = x;
            speed[1] = y;
            speed[2] = z;
            speed[3] = 0.0f;
            ee_scale_xyzw(speed, speed, 2.5f);
            func_0027BDF8(instance, vf, area, color, speed, 20.0f);
        }
    }
}

extern "C" void func_0027D8B0(WorkList::Node *node);

extern "C" void func_0027C780() {
    WorkList *instance = (WorkList *)func_0027BAF8();
    for (WorkList::iterator it = instance->begin(); it != instance->end(); it++) {
        func_0027D8B0(it);
    }
}

extern "C" void func_0027C7D8(ItemWork *pool, s32 n) {
    ((ParticleStorage<CParticleItemptclA> *)pool)->Reset(n);
}

extern "C" CParticleItemptclA *func_0027C878(ParticleStorage<CParticleItemptclA> *pool, CParticleItemptclA *top) {
    ParticleStorage<CParticleItemptclA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleItemptclA *addr = p;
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
CParticleItemptclA *CObjwork<CParticleItemptclA>::Next(CParticleItemptclA *top) {
    return ((ParticlePool<CParticleItemptclA> *)this)->Next(top);
}

template <>
void CObjwork<CParticleItemptclA>::CopyToSPAD(void *addr, CObjwork<CParticleItemptclA> *dst) {
    ((ParticlePool<CParticleItemptclA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleItemptclA> *)dst);
}

extern "C" s32 func_0027CA40(CObjItemptclA *work, OBJWORK *objw) {
    ParticleDraw<ItemptclADraw, 5, 6, 0x70000230, 0x70000250, 0x11A0, 0xB00, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0027D8B0(WorkList::Node *node) {
    typedef ParticleStorage<CParticleItemptclA> Slots;
    Slots *pool = (Slots *)node;
    for (Slots::Cursor it(pool->data); it != pool->End(); it++) {
        it->Delete();
    }
}

extern "C" void func_0027D8F0(OBJWORK *objw) {
    func_0027C158((CObjBubbleB *)objw->work, objw);
}

extern "C" void func_0027D900(void *data) {
    freemem(data);
}

extern "C" void func_0027D908(OBJWORK *objw) {
    func_0027C158((CObjItemptclA *)objw->work, objw);
}

extern "C" void func_0027D918(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0027D9B8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0027D9D8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
