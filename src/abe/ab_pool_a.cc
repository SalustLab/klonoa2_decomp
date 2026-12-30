extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
}

#include "abe/ab_particle_update.h"
#include "abe/ab_packet.h"
#include "sfx.h"
#include "abe/ab_heap.h"
#include "abe/ab_sound.h"

extern "C" {
#include "nakano/objfunc.h"
#include "take/object.h"
#include "nakano/k_math.h"
#include "nakano/raycrs.h"
}

class CObjHamonB {
public:
    static CObjHamonB *m_instance;
    static void Enable();
    static void OnDrEff(OBJWORK *objw);
};

extern "C" CObjHamonB *func_002A6920();
extern "C" void func_002A6730(OBJWORK *objw);

struct PoolVertex {
    sceVu0FVECTOR v;
    PoolVertex() {}
};

struct PoolParam {
    sceVu0FVECTOR m_plane;
    PoolVertex m_point[4];
};

class CParticlePoolA : public CObject {
public:
    s16 m_alpha;
    s16 m_alpha_spd;
    s8 m_tex;
    f32 m_scale;
    sceVu0FVECTOR m_center;
    PoolParam m_param;

    class CMonitor {
        u16 m_stat0;
        PoolVertex m_posi[2];
        union {
            SFXOBJ *m_sfxobj;
            OBJWORK *m_objw;
        };
        f32 m_power;
        f32 m_offset;
        s16 m_number;
        s16 m_type;

    public:
        void Init(OBJWORK *objw, f32 offset, f32 power);
        void Init(SFXOBJ *sfxobj, s32 num, f32 offset, f32 power);
        void Update();
        bool IsReserved() { return m_stat0 != 0; }
        s32 Type() { return m_type; }
        s32 Number() { return m_number; }
        SFXOBJ *Sfxobj() { return m_sfxobj; }
        OBJWORK *Objw() { return m_objw; }
        void Delete() { m_stat0 = 0; }
        void Reserve() { m_stat0 = 1; }
    };
};

extern "C" void func_002A5428(CObjwork<CParticlePoolA::CMonitor> *, s32);
extern "C" void func_002551C8(void *);

struct PoolWork {
    struct Cursor {
        void *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(void *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    PoolWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002551C8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002A54F0(PoolWork *, s32);

struct PoolList {
    struct Node {
        PoolWork work;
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

    void insert(iterator position, const PoolWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const PoolWork &x) {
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

    template <void (*release)(void *), void (*reset)(PoolWork *, s32)>
    void Reset(s32 size, s32 block) {
        init();
        for (; size > 0; size -= block) {
            {
                PoolWork x;
                push_back(x);
                if (x.data.ptr) {
                    release(x.data.ptr);
                }
                x.data = x.end = NULL;
                x.capacity = 0;
            }
            reset(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct PoolCommand {
    u8 unk00[0x10];
    sceVu0FMATRIX m_wsm;
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_camera;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_normal;
    union {
        f32 m_scale;
        sceVu0FVECTOR *m_vertex;
    };
    s16 m_alpha_spd;
    s8 m_tex;
    CObjwork<CParticlePoolA::CMonitor> m_monitor;
};

class CObjPoolA;
extern "C" void func_002A35E0(CObjPoolA *work, OBJWORK *objw);

class CObjPoolA {
    friend void func_002A35E0(CObjPoolA *, OBJWORK *);
    typedef CParticlePoolA::CMonitor CMonitor;
    PoolList m_list;
    u8 unk24[0xC];
    PoolCommand m_command;
    struct {
        u8 unk00[0x20];
        s16 enable;
        u8 unk22[0xE];
        void Disable() { enable = 0; }
    } m_clip;
    u8 unk110[0x10];

    static CObjPoolA *m_instance;
    static bool Create(OBJWORK *&objw, CObjPoolA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjPoolA *)getmem(sizeof(CObjPoolA));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 57;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
    void Init();

public:
    static CObjPoolA *Instance();
    static bool IsEnable() { return m_instance != NULL; }
    void Attach(SFXOBJ *sfxobj, s32 num, f32 offset, f32 power);
    void Attach(OBJWORK *objw, f32 offset, f32 power);
    void Detach(SFXOBJ *sfxobj, s32 num);
    void Detach(OBJWORK *objw);
    void OnDrEff(OBJWORK *objw);
};

CObjPoolA *CObjPoolA::m_instance;

extern "C" void func_002A2378(CGifPacket *pp, struct PoolModel *) {
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_002A2410(CParticlePoolA *p, s32 *hit, sceVu0FVECTOR out, sceVu0FVECTOR start, sceVu0FVECTOR end) {
    sceVu0FVECTOR dir;
    f32 *plane = p->m_param.m_plane;
    f32 d = plane[3];
    ee_sub_xyzw(dir, end, start);
    f32 a = sceVu0InnerProduct(start, plane);
    f32 b = sceVu0InnerProduct(dir, plane);
    f32 t = -(a + d) / b;
    ee_scale_xyzw(dir, dir, t);
    ee_add_xyzw(out, dir, start);
    *hit = t >= 0.0f && t <= 1.0f;
}

struct PoolReflection {
    u8 data[0xE0];
};

struct PoolModel {
    u8 unk00[0x10];
    PoolReflection m_data[3];
};

extern PoolModel *ptclModelData;
extern "C" void func_002AEF70(PoolParam *param, PoolReflection *model, sceVu0FVECTOR *corners);

extern "C" void func_002A2990(CParticlePoolA *p, PoolCommand *cmd) {
    sceVu0FVECTOR delta, square;
    ee_sub_xyzw(delta, cmd->m_vertex[0], cmd->m_vertex[1]);
    ee_mul_xyzw(square, delta, delta);
    p->m_scale = _sqrt(square[0] + square[1] + square[2]);
    p->m_alpha = cmd->m_color[3] << 4;
    p->m_alpha_spd = cmd->m_alpha_spd;
    p->m_tex = cmd->m_tex;
    func_002AEF70(&p->m_param, &ptclModelData->m_data[p->m_tex], cmd->m_vertex);
    ee_blend_xyzw(p->m_center, cmd->m_vertex[0], cmd->m_vertex[2], 0.5f, 0.5f);
}

extern "C" bool func_002AF3C0(PoolReflection *, CGifPacket *, PoolParam *, sceVu0FMATRIX, sceVu0FVECTOR, sceVu0IVECTOR);

extern "C" bool func_002A2ED8(CParticlePoolA *p, PoolCommand *cmd, PoolModel *model, CGifPacket *pp) {
    s32 *color = (s32 *)0x70000040;
    ee_copy_qword(color, cmd->m_color);
    *(s32 *)0x7000004C = p->m_alpha >> 4; // Alpha component of the scratchpad colour.
    return func_002AF3C0(&model->m_data[p->m_tex], pp, &p->m_param, cmd->m_wsm, cmd->m_camera, color);
}

CObjPoolA *CObjPoolA::Instance() {
    OBJWORK *objw;
    if (m_instance) {
        return m_instance;
    }
    if (!Create(objw, m_instance)) {
        return NULL;
    }
    objw->dreff = func_002A6730;
    objw->drmiref = func_002A6730;
    m_instance->Init();
    CObjHamonB::Enable();
    return m_instance;
}

void CObjPoolA::Init() {
    m_command.m_color[0] = 80;
    m_command.m_color[1] = 80;
    m_command.m_color[2] = 80;
    m_command.m_color[3] = 64;
    func_002A5428(&m_command.m_monitor, 32);
    m_list.Reset<func_002551C8, func_002A54F0>(36, 9);
    m_clip.Disable();
}

// Both Attach overloads pass the first slot at +0xC8 to the 0x40-byte slot search.
typedef ParticleStorage<CParticlePoolA::CMonitor> MonitorStorage;
extern "C" CParticlePoolA::CMonitor *func_002A55B8(MonitorStorage *work, CParticlePoolA::CMonitor *top);

void CObjPoolA::Attach(SFXOBJ *sfxobj, s32 num, f32 offset, f32 power) {
    MonitorStorage *pool = (MonitorStorage *)&m_command.m_monitor;
    CMonitor *p = func_002A55B8(pool, MonitorStorage::Cursor(pool->data));
    if (p) {
        p->Init(sfxobj, num, offset, power);
    }
}

void CObjPoolA::Detach(SFXOBJ *sfxobj, s32 num) {
    for (CMonitor *p = m_command.m_monitor.Begin(); p; p = m_command.m_monitor.Next(p)) {
        if (p->Type() == 0 && p->Sfxobj() == sfxobj && p->Number() == num) {
            p->Delete();
        }
    }
}

void CObjPoolA::Attach(OBJWORK *objw, f32 offset, f32 power) {
    MonitorStorage *pool = (MonitorStorage *)&m_command.m_monitor;
    CMonitor *p = func_002A55B8(pool, MonitorStorage::Cursor(pool->data));
    if (p) {
        p->Init(objw, offset, power);
    }
}

void CObjPoolA::Detach(OBJWORK *objw) {
    for (CMonitor *p = m_command.m_monitor.Begin(); p; p = m_command.m_monitor.Next(p)) {
        if (p->Type() == 1 && p->Objw() == objw) {
            p->Delete();
        }
    }
}

void CParticlePoolA::CMonitor::Init(OBJWORK *objw, f32 offset, f32 power) {
    m_type = 1;
    m_objw = objw;
    m_offset = offset;
    m_power = power;
    Update();
    Update();
}

void CParticlePoolA::CMonitor::Init(SFXOBJ *sfxobj, s32 num, f32 offset, f32 power) {
    m_type = 0;
    m_sfxobj = sfxobj;
    m_number = num;
    m_offset = offset;
    m_power = power;
    Update();
    Update();
}

inline void CParticlePoolA::CMonitor::Update() {
    f32 *pos = m_posi[0].v;
    ee_copy_qword(m_posi[1].v, pos);
    switch (m_type) {
        case 0:
            GetObjMatrixTrans(m_sfxobj, m_number, m_posi[0].v);
            break;
        case 1:
            ee_copy_qword(m_posi[0].v, m_objw->posi);
            break;
    }
    m_posi[0].v[1] += m_offset;
}

extern "C" void func_002A5728(CObjPoolA *, OBJWORK *);

extern "C" void func_002A35E0(CObjPoolA *work, OBJWORK *objw) {
    CObjwork<CParticlePoolA::CMonitor> &monitor = work->m_command.m_monitor;
    for (CParticlePoolA::CMonitor *p = monitor.Begin(); p; p = monitor.Next(p)) {
        p->Update();
    }
    func_002A5728(work, objw);
}

extern "C" void abAlphaFill(int alpha);
extern "C" s32 func_002A5948(CObjPoolA *work, OBJWORK *objw);

void CObjPoolA::OnDrEff(OBJWORK *objw) {
    ee_copy_matrix(m_command.m_wsm, GameGbl.d_wsm);
    ee_copy_qword(m_command.m_camera, GameGbl.cam.posi);
    abAlphaFill(0);
    func_002A5948(this, objw);
}

extern "C" void abSetPoolA(f32 *posi, f32 *normal, f32 scale, s32 alpha_spd, s32 tex);

extern "C" void func_002A3750(f32 *posi, f32 scale, s32 alpha_spd, s32 tex) {
    sceVu0FVECTOR start, end, normal;
    u32 color;
    // The first ray endpoint uses the existing scratchpad vector at 0x70000030.
    f32 *height = &((f32 *)0x70000030)[1];
    ee_add_xyz(start, posi, (f32 *)0x70000030);
    height[-1] = 0;
    *height = 10.0f;
    ((f32 *)0x70000030)[2] = 0;
    ee_add_xyz(end, posi, (f32 *)0x70000030);
    RayCrsJudgzNLcol(start, end, &color, normal);
    ee_scale_xyzw(normal, normal, -1.0f);
    abSetPoolA(posi, normal, scale, alpha_spd, tex);
}

extern "C" void abAttachPoolA_Sfxobj(SFXOBJ *sfxobj, s32 num, f32 offset, f32 power) {
    if (CObjPoolA::IsEnable()) {
        CObjPoolA::Instance()->Attach(sfxobj, num, offset, power);
    }
}

extern "C" void abDetachPoolA_Sfxobj(SFXOBJ *sfxobj, s32 num) {
    if (CObjPoolA::IsEnable()) {
        CObjPoolA::Instance()->Detach(sfxobj, num);
    }
}

extern "C" void abAttachPoolA_Objwork(OBJWORK *objw, f32 offset, f32 power) {
    if (CObjPoolA::IsEnable()) {
        CObjPoolA::Instance()->Attach(objw, offset, power);
    }
}

extern "C" void abDetachPoolA_Objwork(OBJWORK *objw) {
    if (CObjPoolA::IsEnable()) {
        CObjPoolA::Instance()->Detach(objw);
    }
}

extern "C" void abAttachPoolA_Klonoa(OBJWORK *klonoa, SFXOBJ *sfxobj) {
    abAttachPoolA_Sfxobj(sfxobj, 9, 8.0f, 1.0f);
    abAttachPoolA_Sfxobj(sfxobj, 13, 8.0f, 1.0f);
}

typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x70> Particle70;

extern "C" void func_002A3AE0(ParticleStorage<Particle30> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" Particle30 *func_002A3B88(ParticleStorage<Particle30> *pool, Particle30 *top) {
    ParticleStorage<Particle30>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    Particle30 *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_002A3C18(ParticlePool<Particle30> *work, void *addr, ParticlePool<Particle30> *dst) {
    work->CopyToSPAD(addr, dst);
}

extern "C" Particle30 *func_002A3D18(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002A3D68(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_002A52F8(void *p) {
    freemem(p);
}

extern "C" void func_002551D0(void *);

static inline void FreeNodes(PoolList *list) {
    PoolList::iterator it, old;
    it = list->begin();
    if (it) {
        while (it != list->end()) {
            old = it++;
            func_002551D0(old);
        }
        list->first = NULL;
        list->capacity = 0;
    }
}

extern "C" void func_002A5300(PoolList *list) {
    for (PoolList::iterator it = list->begin(); it != list->end(); it++) {
        it->work.Free();
    }
    FreeNodes(list);
}

extern "C" void func_002A5428(CObjwork<CParticlePoolA::CMonitor> *pool, s32 n) {
    ((MonitorStorage *)pool)->Reset(n);
}

extern "C" void func_002A54F0(PoolWork *pool, s32 n) {
    ((ParticleStorage<CParticlePoolA> *)pool)->Reset(n);
}

extern "C" CParticlePoolA::CMonitor *func_002A55B8(MonitorStorage *work, CParticlePoolA::CMonitor *top) {
    MonitorStorage::Cursor p;
    p = top;
    for (; p != work->free && p->IsReserved(); p++) {
    }
    CParticlePoolA::CMonitor *addr = p;
    if (!(p != work->free)) {
        if (!(work->free != work->End())) {
            return NULL;
        }
        work->Extend();
    }
    addr->Reserve();
    return addr;
}

// 0x002A3488 calls CObjwork<CParticlePoolA>::Search with the first slot in a1.
// Use its EE GCC linkage until the shared CObjwork declares Search.
extern "C" CParticlePoolA *Search__t8CObjwork1Z14CParticlePoolAP14CParticlePoolA(ParticleStorage<CParticlePoolA> *pool, CParticlePoolA *top) {
    ParticleStorage<CParticlePoolA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticlePoolA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" Particle70 *func_002A56D8(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

template void CObjwork<CParticlePoolA>::CopyToSPAD(void *, CObjwork<CParticlePoolA> *);

#include "abe/ab_particle_draw.h"

extern "C" {
ParticleSlot<0x70> *func_0029D860(ParticlePool<ParticleSlot<0x70> > *, ParticleSlot<0x70> *);
}

struct PoolADraw {
    typedef CParticlePoolA Particle;
    typedef PoolModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029D860((ParticlePool<ParticleSlot<0x70> > *)p, (ParticleSlot<0x70> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002A2378(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002A2ED8(p, (PoolCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002A5948(CObjPoolA *work, OBJWORK *objw) {
    ParticleDraw<PoolADraw, 11, 43, 0x700004E0, 0x70000500, 0x17C0, 0x3F0> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002A6728(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002A6730(OBJWORK *objw) {
    ((CObjPoolA *)objw->work)->OnDrEff(objw);
}

void CObjHamonB::Enable() {
    func_002A6920();
}

extern "C" void func_002A67C8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002A6868(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002A6888(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002A6890(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002A6898(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}

struct HamonBWork {
    PoolList list;
    u8 unk24[0x1C];
    sceVu0IVECTOR color;
    u8 unk50[0x20];
    struct {
        u8 unk00[0x20];
        s16 enable;
        u8 unk22[0x1E];
        void Disable() { enable = 0; }
    } clip;
    s16 counter;
    u8 unkB2[0xE];

    static bool Create(OBJWORK *&objw, CObjHamonB *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHamonB *)getmem(sizeof(HamonBWork));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 59;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" void func_00272200(CObjHamonB *);
extern "C" void func_00272500(CObjHamonB *, OBJWORK *);
extern "C" s32 func_00253C38(CObjHamonB *, OBJWORK *);
extern "C" void func_00272418(void *);
extern "C" void func_002539B0(PoolWork *, s32);

extern "C" CObjHamonB *func_002A6920() {
    OBJWORK *objw;
    if (CObjHamonB::m_instance) {
        return CObjHamonB::m_instance;
    }
    if (!HamonBWork::Create(objw, CObjHamonB::m_instance)) {
        return NULL;
    }
    objw->dreff = CObjHamonB::OnDrEff;
    objw->drmiref = CObjHamonB::OnDrEff;
    func_00272200(CObjHamonB::m_instance);
    return CObjHamonB::m_instance;
}

extern "C" void func_002A69C0(OBJWORK *objw) {
    func_00272500((CObjHamonB *)objw->work, objw);
}

extern "C" void func_002A69D0(CObjHamonB *work, OBJWORK *objw) {
    func_00253C38(work, objw);
    abAlphaFill(0);
}

extern "C" void func_002A69F0(HamonBWork *work) {
    work->color[0] = 128;
    work->color[1] = 128;
    work->color[2] = 128;
    work->counter = 0;
    work->list.Reset<func_00272418, func_002539B0>(12, 25);
    work->clip.Disable();
}

extern "C" void func_002A6C08(void *ptr) {
    freemem(ptr);
}

extern "C" bool func_002A2A78(CParticlePoolA *, PoolCommand *);

typedef ParticleUpdate<PoolADraw, PoolCommand> PoolAUpdate;

extern "C" void func_002A5728(CObjPoolA *work, OBJWORK *objw) {
    PoolAUpdate *update = (PoolAUpdate *)work;
    for (CParticlePoolA *p = update->Begin(); p; p = update->Next(p)) {
        func_002A2A78(p, &update->cmd);
    }
}
