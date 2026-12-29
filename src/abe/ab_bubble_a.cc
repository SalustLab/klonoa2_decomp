#include "abe/ab_worklist.h"
#include "abe/ab_particle_draw.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;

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

struct CBubbleAModel {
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

class CParticleBubbleA : public CObject {
public:
    static void Initialize();
    f32 m_zoom;
    f32 m_rot;
    f32 m_speed;
    sceVu0FVECTOR m_posi;
} __attribute__((aligned(16)));

struct CBubbleACommand {
    u8 unk[0x10];
    sceVu0FVECTOR m_pos;
    sceVu0FVECTOR m_center;
    f32 m_speed;
    f32 m_radius;
    f32 m_zoom;
    f32 m_height;
};

struct CBubbleAParticleWork {
    u8 m_data[0xB0];
};

struct CObjBubbleA : CBubbleAParticleWork, CObject {
    u8 unkB2[0xE];
    s16 m_mode;
    s16 m_timer;
    s16 m_delay;
    u8 unkC6[0xA];
    sceVu0FMATRIX m_matrix;
} __attribute__((aligned(16)));

template <class T, void (*release)(void *)>
struct BubblePool : ParticleStorage<T> {
    BubblePool() {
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

extern "C" void func_00247250(void *);
extern "C" void func_00247238(void *);
typedef BubblePool<CParticleBubbleA, func_00247250> ParticleSlots;
typedef BubblePool<CObjBubbleA, func_00247238> ObjectSlots;
extern "C" void func_00245E98(ParticleSlots *, s32);
extern "C" void func_00246150(ObjectSlots *, s32);

template <class Pool, void (*reset)(Pool *, s32)>
struct BubbleList {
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

template <>
CObjBubbleA *CObjwork<CObjBubbleA>::Next(CObjBubbleA *top);

extern "C" CObjBubbleA *func_00246208(ObjectSlots *, CObjBubbleA *);

static inline ObjectSlots::Cursor operator-(const ObjectSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

template <class T>
struct CObjectManager {
    static void DrEff(OBJWORK *objw);
};

class CObjBubbleAManager;
template <>
void CObjectManager<CObjBubbleAManager>::DrEff(OBJWORK *objw);

class CObjBubbleAManager {
    BubbleList<ObjectSlots, func_00246150> list;
    BubbleList<ObjectSlots, func_00246150>::iterator current;
    s32 active;
    static CObjBubbleAManager *m_instance;

public:
    static CObjBubbleAManager *Instance();
    static void Initialize();
    void Init();
    void OnDrEff(OBJWORK *);

    CObjBubbleA *Reserve() {
        current = list.begin();
        ObjectSlots::Cursor start = current->work.data;
        CObjBubbleA *top = start;
        CObjBubbleA *p = NULL;
        bool available = current != list.end();
        if (available) {
            do {
                p = func_00246208(&current->work, top);
                if (p) {
                    break;
                }
                current++;
                if (current == list.end()) {
                    break;
                }
                top = current->work.data;
            } while (current != list.end());
        }
        return p;
    }

    CObjBubbleA *Next(CObjBubbleA *top) {
        CObjBubbleA *p = NULL;
        while (current != list.end()) {
            p = ((CObjwork<CObjBubbleA> *)&current->work)->Next(top);
            if (p) {
                break;
            }
            current++;
            top = ObjectSlots::Cursor(current->work.data) - 1;
        }
        return p;
    }

    CObjBubbleA *Begin() {
        active = 0;
        current = list.begin();
        return Next(ObjectSlots::Cursor(current->work.data) - 1);
    }

    static bool Create(OBJWORK *&objw, CObjBubbleAManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjBubbleAManager *)getmem(sizeof(CObjBubbleAManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 50;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjBubbleAManager *CObjBubbleAManager::m_instance;

extern "C" CParticleBubbleA *func_00245F38(ParticleSlots *, CParticleBubbleA *);
template <>
CParticleBubbleA *CObjwork<CParticleBubbleA>::Next(CParticleBubbleA *top);

static inline ParticleSlots::Cursor operator-(const ParticleSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct BubbleData {
    BubbleList<ParticleSlots, func_00245E98> m_list;
    BubbleList<ParticleSlots, func_00245E98>::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    CBubbleACommand m_cmd;
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled, type;
        sceVu0FVECTOR *matrix;
        u8 unk28[0x18];
        void SetMatrix(sceVu0FMATRIX mat) {
            matrix = mat;
            type = 2;
        }
        void Enable() {
            enabled = 1;
        }
    } m_clip;

    CParticleBubbleA *Reserve() {
        m_cursor = m_list.begin();
        ParticleSlots::Cursor start = m_cursor->work.data;
        CParticleBubbleA *top = start;
        CParticleBubbleA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_00245F38(&m_cursor->work, top);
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

    CParticleBubbleA *Next(CParticleBubbleA *top) {
        CParticleBubbleA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleBubbleA> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = ParticleSlots::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleBubbleA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(ParticleSlots::Cursor(m_cursor->work.data) - 1);
    }
};

extern "C" CBubbleAModel *D_3FBE7C;

void CParticleBubbleA::Initialize() {
    D_3FBE7C = (CBubbleAModel *)getBuff(1, sizeof(CBubbleAModel), NULL, NULL);
    D_3FBE7C->Init(0);
}

extern "C" void func_00244828(CGifPacket *pp, CBubbleAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_00244B28(CParticleBubbleA *p, CBubbleACommand *cmd) {
    f32 angle = abFRand() * M_TWOPIf + -M_PIf;
    f32 distance = abFRand() * 0.05f * cmd->m_radius;
    f32 x = _sin(angle) * distance;
    f32 z = _cos(angle) * distance;
    ((f32 *)SPR_MEM)[0] = x;
    ((f32 *)SPR_MEM)[1] = 0;
    ((f32 *)SPR_MEM)[2] = z;
    ((f32 *)SPR_MEM)[3] = 0;
    ee_add_xyzw(p->m_posi, (f32 *)SPR_MEM, cmd->m_pos);
    p->m_zoom = (abFRand() * 0.5f + 0.5f) * cmd->m_zoom;
    p->m_rot = abFRand() * M_TWOPIf + -M_PIf;
    p->m_speed = cmd->m_speed * p->m_zoom;
}

extern "C" bool func_00244D28(CParticleBubbleA *particle, CBubbleACommand *command) {
    particle->m_posi[1] += particle->m_speed;
    if (particle->m_posi[1] < command->m_height) {
        particle->Delete();
    }
    return true;
}

// 0x0023DD68 forwards to abRotTransPers. The call at 0x00244F90 passes zero in a3.
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00244D58(CParticleBubbleA *p, CBubbleACommand *cmd, CBubbleAModel *model, CGifPacket *pp) {
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ((s32 *)0x70000040)[2] = ((s32 *)0x70000040)[1] = ((s32 *)0x70000040)[0] = 128;
    ((s32 *)0x70000040)[3] = 64;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_zoom;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_posi);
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

extern "C" void func_00245078(CObjBubbleA *obj, f32 *pos, f32 radius, f32 height, f32 speed, s32 delay) {
    BubbleData *work = (BubbleData *)obj;
    ee_copy_qword(work->m_cmd.m_center, pos);
    work->m_cmd.m_speed = speed;
    work->m_cmd.m_radius = radius;
    work->m_cmd.m_zoom = radius * 0.1f;
    work->m_cmd.m_height = ((CFVector *)pos)->y - height;
    obj->m_delay = delay;
    obj->m_mode = 0;
    obj->m_timer = 0;
    work->m_list.Reset(96, 32);
    ee_unit_matrix(obj->m_matrix);
    ee_translate_matrix(obj->m_matrix, obj->m_matrix, pos);
    SETVEC(work->m_clip.min, -radius * 0.5f, -height, -radius * 0.5f, 1.0f);
    SETVEC(work->m_clip.max, radius * 0.5f, 0.0f, radius * 0.5f, 1.0f);
    work->m_clip.SetMatrix(obj->m_matrix);
    work->m_clip.Enable();
}

extern "C" void func_00245380(CObjBubbleA *obj) {
    BubbleData *work = (BubbleData *)obj;
    f32 angle = abFRand() * M_TWOPIf + -M_PIf;
    f32 distance = abFRand() * 0.5f * work->m_cmd.m_radius;
    f32 x = _sin(angle) * distance;
    f32 z = _cos(angle) * distance;
    SETVEC(((f32 *)SPR_MEM), x, 0.0f, z, 0.0f);
    ee_add_xyzw(work->m_cmd.m_pos, (f32 *)SPR_MEM, work->m_cmd.m_center);
    u16 count = abRand() % 10;
    for (s32 i = 0; i < count; i++) {
        CParticleBubbleA *p = work->Reserve();
        if (!p) {
            break;
        }
        func_00244B28(p, &work->m_cmd);
    }
}

struct BubbleContext {
    u8 unk00[0x30];
    sceVu0FVECTOR posi;
    u8 unk40[0xB0];
};

extern "C" void func_00245578(CObjBubbleA *obj, BubbleContext *ctx) {
    BubbleData *list = (BubbleData *)obj;
    s32 active = 0;
    switch (obj->m_mode) {
    case 0:
        if (--obj->m_timer < 0) {
            obj->m_timer = abRand() % obj->m_delay;
            func_00245380(obj);
        }
        for (CParticleBubbleA *p = list->Begin(); p; p = list->Next(p)) {
            func_00244D28(p, &list->m_cmd);
        }
        break;
    case 1:
        for (CParticleBubbleA *p = list->Begin(); p; p = list->Next(p), active++) {
            func_00244D28(p, &list->m_cmd);
        }
        if (!active) {
            obj->Delete();
        }
        break;
    }
}

CObjBubbleAManager *CObjBubbleAManager::Instance() {
    if (m_instance) {
        return m_instance;
    }
    OBJWORK *objw;
    if (!Create(objw, m_instance)) {
        return NULL;
    }
    objw->dreff = CObjectManager<CObjBubbleAManager>::DrEff;
    objw->drmiref = CObjectManager<CObjBubbleAManager>::DrEff;
    m_instance->Init();
    return m_instance;
}

void CObjBubbleAManager::Initialize() {
    m_instance = NULL;
}

void CObjBubbleAManager::Init() {
    list.Reset(50, 25);
}

extern "C" CObjBubbleA *func_00245AA8(CObjBubbleAManager *manager, f32 *pos, f32 area, f32 height, f32 speed, s32 delay) {
    CObjBubbleA *p = manager->Reserve();
    if (p) {
        func_00245078(p, pos, area, height, speed, delay);
    }
    return p;
}

extern "C" void func_00245B90(CObjBubbleAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_00245BA0(CObjBubbleAManager *manager, OBJWORK *objw) {
}

extern "C" s32 func_002463D0(CObjBubbleA *, OBJWORK *);

extern "C" void func_00245BA8(CObjBubbleAManager *manager, OBJWORK *objw) {
    BubbleContext context;
    for (CObjBubbleA *p = manager->Begin(); p; p = manager->Next(p)) {
        func_00245578(p, &context);
    }
}

void CObjBubbleAManager::OnDrEff(OBJWORK *objw) {
    BubbleContext context;
    for (CObjBubbleA *p = Begin(); p; p = Next(p)) {
        ee_copy_qword(context.posi, ((BubbleData *)p)->m_cmd.m_pos);
        func_002463D0(p, (OBJWORK *)&context);
    }
}

extern "C" CObjBubbleA *func_00245DE8(f32 *posi, f32 area, f32 height, f32 speed, s32 id) {
    CObjBubbleAManager *manager = CObjBubbleAManager::Instance();
    if (!manager) {
        return NULL;
    }
    return func_00245AA8(manager, posi, area, height, speed, id);
}

extern "C" void func_00245E68(CObjBubbleA *child) {
    if (CObjBubbleAManager::Instance()) {
        child->m_mode = 1;
    }
}

extern "C" void func_00245E98(ParticleSlots *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleBubbleA *func_00245F38(ParticleSlots *pool, CParticleBubbleA *top) {
    ParticleStorage<CParticleBubbleA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleBubbleA *addr = p;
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
CParticleBubbleA *CObjwork<CParticleBubbleA>::Next(CParticleBubbleA *top) {
    return ((ParticlePool<CParticleBubbleA> *)this)->Next(top);
}

extern "C" void func_00246018(void *node) {
    freemem(node);
}

extern "C" {
void func_0031DA88(void *);

void func_00246020(WorkList *list, s32 flags) {
    FreeNodes<func_00246018>(list);
    ClearPool<func_00247250>(&list->root);
    if (flags & 1) {
        func_0031DA88(list);
    }
}

void func_002460E8(WorkList *list, s32 flags) {
    func_00246020(list, flags);
}

void func_002460F0(WorkList *list, s32 flags) {
    func_002460E8(list, flags);
}
}

typedef BubbleList<ParticleSlots, func_00245E98> BubbleParticleList;

// The freestanding EE headers do not supply placement new.
inline void *operator new(size_t, void *storage) {
    return storage;
}

extern "C" CObjBubbleA *func_002460F8(CObjBubbleA *obj) {
    BubbleParticleList *list = (BubbleParticleList *)obj;
    list->root.work.data = list->root.work.end = NULL;
    list->root.work.capacity = 0;
    list->init();
    new (obj->m_matrix) ParticleMatrix;
    return obj;
}

extern "C" void func_00246150(ObjectSlots *pool, s32 n) {
    CObjBubbleA initial;
    func_002460F8(&initial);
    pool->Allocate(n, initial);
    pool->end = pool->data.ptr + n;
    pool->free = pool->data;
    for (ObjectSlots::Cursor p(pool->data); p != pool->End(); p++) {
        p->Delete();
    }
    func_002460F0((WorkList *)&initial, 2);
}

extern "C" CObjBubbleA *func_00246208(ObjectSlots *pool, CObjBubbleA *top) {
    ParticleStorage<CObjBubbleA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CObjBubbleA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // The CObject base follows the 0xB0-byte particle work.
    *(u16 *)((u8 *)addr + 0xB0) = 1;
    return addr;
}

template <>
CObjBubbleA *CObjwork<CObjBubbleA>::Next(CObjBubbleA *top) {
    return ((ParticlePool<CObjBubbleA> *)this)->Next(top);
}

template <>
void CObjwork<CParticleBubbleA>::CopyToSPAD(void *addr, CObjwork<CParticleBubbleA> *dst) {
    ((ParticlePool<CParticleBubbleA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleBubbleA> *)dst);
}

struct BubbleADraw {
    typedef CParticleBubbleA Particle;
    typedef CBubbleAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBE7C; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00244828(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00244D58(p, (CBubbleACommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002463D0(CObjBubbleA *work, OBJWORK *objw) {
    ParticleDraw<BubbleADraw, 4, 6, 0x70000220, 0x70000240, 0xD20, 0x400, 0x412, 3, 0x256> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00247238(void *node) {
    freemem(node);
}

template <>
void CObjectManager<CObjBubbleAManager>::DrEff(OBJWORK *objw) {
    ((CObjBubbleAManager *)objw->work)->OnDrEff(objw);
}

extern "C" void func_00247250(void *node) {
    freemem(node);
}

extern "C" void func_00247258(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002472F8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00247318(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
