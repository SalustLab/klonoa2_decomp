#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_effecttable.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"
#include "abe/ab_particle_draw.h"

extern "C" {
#include <ee_qword.h>
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

class CParticleSwitchA : public CObject {
    friend struct SwitchADraw;
    static CSonicModel *ptclModelData;

public:
    s16 m_alpha;
    f32 m_rot;
    f32 m_zoom;
    f32 m_zoomspd;

    struct CCommand {
        s16 m_loop, m_count;
        f32 m_alpha;
        f32 m_dalpha;
        f32 m_zoomspd;
        s32 m_id;
        f32 *m_pos;
        sceVu0IVECTOR m_color;
        sceVu0FVECTOR m_dir;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    bool Func(CCommand *cmd);
};

CSonicModel *CParticleSwitchA::ptclModelData = NULL;

void CParticleSwitchA::Initialize() {
    ptclModelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    ptclModelData->Init(11);
}

extern "C" void func_002CC678(CGifPacket *pp, CSonicModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleSwitchA::Init(CCommand *cmd) {
    m_rot = -M_PIf + abFRand() * M_TWOPIf;
    m_zoom = 0.0f;
    m_zoomspd = cmd->m_zoomspd;
}

bool CParticleSwitchA::Func(CCommand *cmd) {
    m_rot += 0.01f;
    m_zoom += m_zoomspd;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    }
    m_alpha = (80.0f - m_zoom) * (1.0f / 80.0f) * cmd->m_alpha;
    if (m_alpha <= 0) {
        Delete();
    }
    return true;
}

extern "C" sceVu0FMATRIX camrev;

static inline void RotateY(sceVu0FMATRIX mat, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 cs = _cos(angle);
    ee_rotation_y(rot, cs, -sn, sn);
    ee_mul_matrix(mat, rot, mat);
}

static inline void RotateX(sceVu0FMATRIX mat, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 neg = -sn;
    f32 cs = _cos(angle);
    ee_rotation_x(rot, cs, neg, sn);
    ee_mul_matrix(mat, rot, mat);
}

static inline void ClearXY(f32 *offset) {
    offset[0] = 0.0f;
    offset[1] = 0.0f;
}

extern "C" bool func_002CCA68(CParticleSwitchA *p, CParticleSwitchA::CCommand *cmd, CSonicModel *model, CGifPacket *pp) {
    sceVu0FMATRIX *matrix = (sceVu0FMATRIX *)0x70000080;
    ClearXY((f32 *)0x70000000);
    ((f32 *)0x70000000)[2] = -20.0f;
    ee_copy_qword(((sceVu0IVECTOR *)0x70000000)[4], cmd->m_dir);
    ee_copy_qword(((sceVu0IVECTOR *)0x70000000)[5], cmd->m_dir);
    CIVector *color = (CIVector *)0x70000000;
    color[4].a = 0;
    color[5].a = p->m_alpha;
    for (s32 i = 0; i < 2; i++) {
        sceVu0FMATRIX &mat = matrix[i];
        f32 *offset = (f32 *)0x70000000;
        ee_unit_matrix(mat);
        f32 zoom = p->m_zoom - (1 - i) * p->m_zoom * 0.25f;
        if (zoom < 0) zoom = 0;
        mat[0][0] = mat[1][1] = mat[2][2] = zoom;
        RotateY(mat, p->m_rot);
        RotateX(mat, M_PIf * 0.5f);
        ee_translate_matrix(mat, mat, offset);
        ee_mul_matrix(mat, camrev, mat);
        ee_translate_matrix(mat, mat, cmd->m_pos);
        ee_mul_matrix(mat, GameGbl.wsm, mat);
    }

    s32 step = 24 / cmd->m_count;
    IENV env;
    Get(&env, model->m_texid);
    CGifPacket::CData *r = pp->m_end;
    s32 valid = 0, visible = 0;
    for (s32 i = 0; i <= 24; i += step) {
        for (s32 j = 0; j < 2; j++) {
            valid >>= 1;
            visible >>= 1;
            r[0].word[0] = (env.x << 4) + (env.w << 4) * j;
            r[0].word[1] = (env.y << 4) + (env.h << 2) * i;
            ee_copy_qword(&r[1], j ? ((sceVu0IVECTOR *)0x70000000)[5] : ((sceVu0IVECTOR *)0x70000000)[4]);
            s32 *v = (s32 *)r[2].word;
            abVu0RotTransPers(v, matrix[j], (f32 *)((i % 24) * sizeof(sceVu0FVECTOR) + (u32)model + sizeof(sceVu0FVECTOR)), 0);
            if (((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0) valid |= 4;
            bool onScreen = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
            if (onScreen) visible |= 4;
            v[3] = (valid != 7 || !visible) << 15;
            r += 3;
        }
    }
    pp->m_end = r;
    pp->Terminate(0x413, 3, 0x34C);
    return true;
}

extern "C" s32 OkGetSwitchFlag2(s32 type, s32 id);

class CSwitch {
public:
    s32 id;
    virtual void On();
    virtual void Off();
};

// The constructor at 0x002CF538 installs eight handler vtables.
// The switch number precedes the virtual table pointer in this ABI.
namespace abe_switch_handler {
struct CBridge : CSwitch {
    u16 index;
    void On();
    void Off();
    void Init(s32 number, s32 n) {
        index = n;
        id = number;
    }
};

struct CHinoko : CSwitch {
    f32 speed;
    s32 time;
    f32 start;
    f32 end;
    void On();
    void Off();
    void Init(f32 rate, s32 duration) {
        speed = rate;
        time = duration;
        start = 600.0f;
        end = 800.0f;
        id = 0;
    }
};

struct CEnergyForge : CSwitch {
    u16 index;
    void On();
    void Init(s32 number, s32 n) {
        index = n;
        id = number;
    }
};

struct CSoundEvect : CSwitch {
    u16 sound;
    void On();
    void Init(s32 number, s32 key) {
        id = number;
        sound = key;
    }
};

struct CRain : CSwitch {
    void On();
    void Off();
};

struct CNormalHoushi : CSwitch {
    void On();
    void Off();
};

struct CDokuHoushi : CSwitch {
    void On();
    void Off();
};

struct CSnow : CSwitch {
    void On();
    void Off();
};
}

abe_switch_handler::CBridge D_3BE660;
abe_switch_handler::CRain D_3FC030;
abe_switch_handler::CNormalHoushi D_3FC038;
abe_switch_handler::CDokuHoushi D_3FC040;
abe_switch_handler::CHinoko D_3BE670;
abe_switch_handler::CSnow D_3FC048;
abe_switch_handler::CEnergyForge D_3BE688[3];
abe_switch_handler::CSoundEvect D_3BE6B0[8];

class CSwitchManager {
    s32 m_enable;
    s32 m_flag[1];
    s32 m_on[1];
    s32 m_off[1];
    CSwitch *m_switch[32];
    s32 m_count;

    void Add(CSwitch *sw) { m_switch[m_count++] = sw; }

public:
    void Initialize();
    u32 Flags(s32 index) { return m_flag[index]; }
    void Update();
};

typedef ParticleSlot<0x10> Particle10;

extern "C" void func_00299C10(void *);

struct SwitchWork : ParticleStorage<Particle10> {
    SwitchWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00299C10(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002CDA18(ParticleStorage<Particle10> *, s32);

struct SwitchList {
    struct Node {
        SwitchWork work;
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
        bool operator!=(const iterator &it) { return ptr != it.ptr; }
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

    void insert(iterator position, const SwitchWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const SwitchWork &x) {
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
                SwitchWork x;
                push_back(x);
                x.Free();
            }
            func_002CDA18(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjSwitchA {
    SwitchList list;
    SwitchList::iterator current;
    s32 count;
    CParticleSwitchA::CCommand m_cmd __attribute__((aligned(16)));
    ParticleBounds clip;
    u8 unkA0[0x10];
    f32 m_baseAlpha;
    s16 m_time, m_timer, m_interval, m_blink;

    static bool Create(OBJWORK *&objw, CObjSwitchA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjSwitchA *)getmem(sizeof(CObjSwitchA));
        objw->stat0 = 6;
        objw->stat1 = 32;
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

extern "C" {

void func_002CD4E0(CObjSwitchA *, OBJWORK *);
void func_002CDB08(CObjSwitchA *, OBJWORK *);
s32 func_002CDED8(CObjSwitchA *, OBJWORK *);
void func_002CEEB0(OBJWORK *);
void func_0026CA70(sceVu0FVECTOR, sceVu0IVECTOR, sceVu0FVECTOR, f32, f32, u64, u64);
void func_00299C18(void *);
void func_00299C20(void *);
void func_002CEE58(OBJWORK *);
void thunk_FUN_002cee58(OBJWORK *);
bool func_002CED48(OBJWORK **, CObjSwitchA **, s32 *);

void func_002CD1C0(CObjSwitchA *work, OBJWORK *owner, f32 *pos, s32 count, s32 blink, qword_uni *color, qword_uni *dir, s32 time) {
    if (time > 0) {
        time += 30;
    }
    work->m_cmd.m_id = (s32)owner;
    work->m_cmd.m_pos = pos;
    ee_copy_qword(work->m_cmd.m_color, color);
    ee_copy_qword(work->m_cmd.m_dir, dir);
    work->m_cmd.m_zoomspd = 5.0f;
    work->m_cmd.m_count = count;
    work->m_cmd.m_alpha = color->u_s32[3];
    work->m_cmd.m_dalpha = time ? work->m_cmd.m_alpha / time : 0;
    work->m_baseAlpha = work->m_cmd.m_alpha;
    work->m_time = time;
    work->m_timer = 0;
    work->m_interval = 1;
    work->m_blink = blink;
    work->list.Reset(9, 3);
    ParticleBounds *clip = &work->clip;
    work->clip.min[2] = work->clip.min[1] = work->clip.min[0] = -80.0f;
    work->clip.min[3] = 1.0f;
    work->clip.max[2] = work->clip.max[1] = work->clip.max[0] = 80.0f;
    work->clip.max[3] = 1.0f;
    clip->matrix = NULL;
    clip->count = 1;
    clip->enabled = 1;
}

void func_002CD498(CObjSwitchA *work, OBJWORK *objw) {
    objw->drmiref = objw->dreff = func_002CEEB0;
    func_002CD4E0(work, objw);
    func_002CDB08(work, objw);
}

Particle10 *func_002CDC40(ParticleStorage<Particle10> *, Particle10 *);
void func_002CDCD0(CObjSwitchA *, OBJWORK *);

static inline Particle10 *SearchParticle(CObjSwitchA *work, Particle10 *top) {
    Particle10 *p = NULL;
    bool hasPool = work->current != work->list.end();
    if (hasPool) {
        do {
            p = func_002CDC40(&work->current->work, top);
            if (p) break;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

void func_002CD4E0(CObjSwitchA *work, OBJWORK *objw) {
    ee_copy_qword(objw->posi, work->m_cmd.m_pos);
    if (work->m_time > 0) {
        if (--work->m_time <= 0 && work->m_cmd.m_alpha < work->m_cmd.m_dalpha && objw) {
            objw->bun0 = 2;
        }
        if (work->m_blink) {
            if (work->m_time < 195) {
                if (!(work->m_time % 15)) {
                    work->m_cmd.m_alpha = work->m_baseAlpha;
                    work->m_cmd.m_dalpha = work->m_cmd.m_alpha * (1.0f / 15);
                }
            } else if (work->m_time < 390 && !(work->m_time % 30)) {
                work->m_cmd.m_alpha = work->m_baseAlpha;
                work->m_cmd.m_dalpha = work->m_cmd.m_alpha * (1.0f / 30);
            }
        }
    }
    work->m_cmd.m_alpha -= work->m_cmd.m_dalpha;
    if (work->m_cmd.m_alpha < work->m_cmd.m_dalpha) {
        work->m_cmd.m_alpha = 0;
    }
    if (work->m_cmd.m_zoomspd > 0.75f) {
        work->m_cmd.m_zoomspd *= 0.98f;
        work->m_interval += 8;
    }
    work->m_cmd.m_color[3] = (s32)work->m_cmd.m_alpha;
    if (--work->m_timer < 0) {
        work->m_timer = work->m_interval >> 4;
        work->current = work->list.begin();
        Particle10 *p = SearchParticle(work, ParticleStorage<Particle10>::Cursor(work->current->work.data));
        if (p) ((CParticleSwitchA *)p)->Init(&work->m_cmd);
    }
    func_002CDCD0(work, objw);
}

void func_002CD6E0(CObjSwitchA *work, OBJWORK *objw) {
    if (func_002CDED8(work, objw)) {
        func_0026CA70(objw->posi, work->m_cmd.m_color, work->m_cmd.m_dir, 40.0f, -20.0f, 0x48, 0x73001);
    }
}

// 0x002CD754..0x002CD7C4 copies four counts (3, 4, 6, 24) from 0x003F1670.
struct SwitchCounts { s32 values[4]; };
extern const SwitchCounts D_3F1670;

OBJWORK *func_002CD750(OBJWORK *owner, f32 *pos, s32 type, s32 time) {
    SwitchCounts count = D_3F1670;
    s32 blink[4] = { 0, 1, 0, 0 };
    qword_uni color[4][2];
    OBJWORK *objw;
    CObjSwitchA *work;
    color[0][0].u_s32[0] = 255;
    color[0][0].u_s32[1] = 192;
    color[0][0].u_s32[2] = 128;
    color[0][0].u_s32[3] = 64;
    color[0][1].u_s32[0] = 128;
    color[0][1].u_s32[1] = 96;
    color[0][1].u_s32[2] = 0;
    color[0][1].u_s32[3] = 0;
    color[1][0].u_s32[0] = 128;
    color[1][0].u_s32[1] = 128;
    color[1][0].u_s32[2] = 255;
    color[1][0].u_s32[3] = 64;
    color[1][1].u_s32[0] = 0;
    color[1][1].u_s32[1] = 0;
    color[1][1].u_s32[2] = 255;
    color[1][1].u_s32[3] = 0;
    color[2][0].u_s32[0] = 128;
    color[2][0].u_s32[1] = 255;
    color[2][0].u_s32[2] = 128;
    color[2][0].u_s32[3] = 64;
    color[2][1].u_s32[0] = 0;
    color[2][1].u_s32[1] = 255;
    color[2][1].u_s32[2] = 0;
    color[2][1].u_s32[3] = 0;
    color[3][0].u_s32[0] = 255;
    color[3][0].u_s32[1] = 64;
    color[3][0].u_s32[2] = 64;
    color[3][0].u_s32[3] = 64;
    color[3][1].u_s32[0] = 128;
    color[3][1].u_s32[1] = 32;
    color[3][1].u_s32[2] = 32;
    color[3][1].u_s32[3] = 0;
    if (!CObjSwitchA::Create(objw, work, owner->posi)) {
        return NULL;
    }
    switch (type) {
        case 24: type = 2; break;
        case 25: type = 1; break;
        case 26: type = 0; break;
        default: type = 3; break;
    }
    func_002CD1C0(work, owner, pos, count.values[type], blink[type], &color[type][0], &color[type][1], time);
    return objw;
}

void func_002CD9A0(s32 id, s32 time) {
    OBJWORK *objw;
    CObjSwitchA *work;
    if (func_002CED48(&objw, &work, &id)) {
        if (time > 0) {
            work->m_cmd.m_dalpha = work->m_cmd.m_alpha / time;
        } else {
            thunk_FUN_002cee58(objw);
        }
    }
}

void thunk_FUN_002cee58(OBJWORK *objw) {
    func_002CEE58(objw);
}

void func_002CDA18(ParticleStorage<Particle10> *pool, s32 n) {
    pool->Reset(n);
}

Particle10 *func_002CDAB8(ParticlePool<Particle10> *work, Particle10 *top) {
    return work->Next(top);
}

Particle10 *func_00299BC0(ParticlePool<Particle10> *, Particle10 *);

typedef ParticleStorage<Particle10>::Cursor SwitchCursor;

static inline Particle10 *NextParticle(CObjSwitchA *work, Particle10 *top) {
    Particle10 *p = NULL;
    while (work->current != work->list.end()) {
        p = func_00299BC0((ParticlePool<Particle10> *)work->current.ptr, top);
        if (p) break;
        work->current++;
        ParticleStorage<Particle10> *pool = (ParticleStorage<Particle10> *)work->current.ptr;
        top = SwitchCursor(SwitchCursor(pool->data).ptr - 1);
    }
    return p;
}

static inline Particle10 *FirstParticle(CObjSwitchA *work) {
    work->count = 0;
    work->current = work->list.begin();
    ParticleStorage<Particle10> *pool = (ParticleStorage<Particle10> *)work->current.ptr;
    return NextParticle(work, SwitchCursor(SwitchCursor(pool->data).ptr - 1));
}

void func_002CDB08(CObjSwitchA *work, OBJWORK *objw) {
    for (Particle10 *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        ((CParticleSwitchA *)p)->Func(&work->m_cmd);
    }
    objw->bun0 = 1;
}

Particle10 *func_002CDC40(ParticleStorage<Particle10> *pool, Particle10 *top) {
    ParticleStorage<Particle10>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    Particle10 *addr = p;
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

void func_002CDCD0(CObjSwitchA *work, OBJWORK *) {
    for (Particle10 *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        ((CParticleSwitchA *)p)->Func(&work->m_cmd);
    }
}
}

template <>
void CObjwork<CParticleSwitchA>::CopyToSPAD(void *addr, CObjwork<CParticleSwitchA> *dst) {
    ((ParticlePool<CParticleSwitchA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleSwitchA> *)dst);
}

struct SwitchADraw {
    typedef CParticleSwitchA Particle;
    typedef CSonicModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_00299BC0((ParticlePool<ParticleSlot<0x10> > *)p, (ParticleSlot<0x10> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002CC678(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002CCA68(p, (CParticleSwitchA::CCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002CDED8(CObjSwitchA *work, OBJWORK *objw) {
    ParticleDraw<SwitchADraw, 4, 50, 0x700004E0, 0x70000500, 0x1C70, 0x30> draw;
    return draw.Draw(work, objw);
}

extern "C" {
bool func_002CECB8(OBJWORK **objw, CObjSwitchA **work, s32 *id, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 32, *index, index))) {
        *work = (CObjSwitchA *)(*objw)->work;
        if ((*work)->m_cmd.m_id == *id) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_002CED48(OBJWORK **objw, CObjSwitchA **work, s32 *id) {
    s32 index = 0;
    return func_002CECB8(objw, work, id, &index);
}

void func_002CED68(void *ptr) {
    freemem(ptr);
}

void func_002CED70(WorkList *list) {
    ClearWork<func_00299C10, func_00299C18>(list);
}

void func_002CEE48(void *ptr) {
    freemem(ptr);
}

void func_002CEE50(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002CEE58(OBJWORK *objw) {
    if (objw) {
        void *manager = objw->work;
        func_00299C20(manager);
        func_002CEE48(manager);
        abEraseObjwork(objw);
    }
}

void func_002CEEB0(OBJWORK *objw) {
    func_002CD6E0((CObjSwitchA *)objw->work, objw);
}

void func_002CEEC0(void *ptr) {
    freemem(ptr);
}

}

extern "C" void func_002CEEC8(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002CEF68(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002CEF88(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

void CSwitchManager::Initialize() {
    m_enable = 1;
    for (s32 i = 0; i < 1; i++) {
        m_flag[i] = 0;
        m_on[i] = 0;
        m_off[i] = 0;
    }
    m_count = 0;
    switch (GameGbl.vision >> 8) {
    case 1:
        D_3FC030.id = 0;
        Add(&D_3FC030);
        break;
    case 2:
        D_3FC038.id = 0;
        Add(&D_3FC038);
        break;
    case 8:
        D_3BE670.Init(-3.2f, 44);
        Add(&D_3BE670);
        break;
    case 10:
    case 24:
        D_3FC048.id = 0;
        Add(&D_3FC048);
        break;
    case 12:
        D_3FC040.id = 0;
        Add(&D_3FC040);
        break;
    case 9:
        switch (GameGbl.vision & 0xFF) {
        case 5:
            D_3BE688[0].Init(16, 1);
            Add(&D_3BE688[0]);
            D_3BE660.Init(16, 21);
            Add(&D_3BE660);
            D_3BE6B0[0].Init(16, 0xCA0BA01);
            Add(&D_3BE6B0[0]);
            break;
        case 6:
            D_3BE688[1].Init(18, 2);
            Add(&D_3BE688[1]);
            D_3BE660.Init(18, 22);
            Add(&D_3BE660);
            D_3BE6B0[0].Init(18, 0xCA0BA01);
            Add(&D_3BE6B0[0]);
            break;
        case 7:
            D_3BE688[2].Init(17, 3);
            Add(&D_3BE688[2]);
            D_3BE660.Init(17, 23);
            Add(&D_3BE660);
            D_3BE6B0[0].Init(17, 0xCA0BA01);
            Add(&D_3BE6B0[0]);
            break;
        }
        break;
    case 15:
        D_3BE670.Init(3.2f, 176);
        Add(&D_3BE670);
        switch (GameGbl.vision & 0xFF) {
        case 5:
            D_3BE688[0].Init(16, 1);
            Add(&D_3BE688[0]);
            break;
        case 6:
            D_3BE688[1].Init(18, 2);
            Add(&D_3BE688[1]);
            break;
        case 7:
            D_3BE688[2].Init(17, 3);
            Add(&D_3BE688[2]);
            break;
        }
        break;
    }
}

void CSwitchManager::Update() {
    s32 change = 0;
    for (s32 i = 0; i < 1; i++) {
        s32 flag = 0;
        for (s32 j = 0; j < 32; j++) {
            if (OkGetSwitchFlag2(5, i * 32 + j) == 1) {
                flag |= 1 << j;
            }
        }
        m_on[i] = ~m_flag[i] & flag;
        m_off[i] = m_flag[i] & ~flag;
        change |= m_on[i] | m_off[i];
        m_flag[i] = flag;

        if (m_on[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_on[i] >> j) & 1) {
                    D_003BC690.Create(i * 32 + j);
                }
            }
        }
        if (m_off[i]) {
            for (s32 j = 0; j < 32; j++) {
                if ((m_off[i] >> j) & 1) {
                    D_003BC690.Delete(i * 32 + j);
                }
            }
        }
    }
    if (change) {
        CSwitch **p = m_switch;
        for (s32 i = 0; i < m_count; i++, p++) {
            CSwitch *sw = *p;
            s32 id = sw->id;
            s32 mask = 1 << (id % 32);
            if (m_on[id / 32] & mask) {
                sw->On();
            } else if (m_off[id / 32] & mask) {
                sw->Off();
            }
        }
    }
}

extern "C" {
void OkSetSwitchFlag(s32 type, s32 id);
void OkReSetSwitchFlag(s32 type, s32 id);

void func_002CF4F0(CSwitchManager *manager, s32 id, s32 value, s32 mask) {
    u32 flags = manager->Flags(id / 32) >> (id % 32);
    if (((flags & mask) | value) != mask) {
        OkSetSwitchFlag(5, id);
    } else {
        OkReSetSwitchFlag(5, id);
    }
}

}
