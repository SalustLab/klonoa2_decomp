#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
}

extern "C" sceVu0FMATRIX camrev;
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" {
#include "nakano/objfunc.h"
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

struct CBillBoard {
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
} __attribute__((aligned(16)));

struct CParticleAuraA : CObject {
    static void Initialize();
    f32 m_zoom;
    f32 m_zoom_spd;
    f32 m_rot;
    f32 m_rot_spd;

    struct CCommand {
        u8 unk00[0x10];
        sceVu0IVECTOR m_color;
        sceVu0FVECTOR m_offset;
        sceVu0FVECTOR m_posi;
        OBJWORK *m_objw;
        f32 m_scale;
        f32 m_priolity;
        f32 m_zoom_speed_min;
        f32 m_zoom_speed_max;
        f32 m_rot_speed;
    };
};

struct AuraModel {
    CBillBoard particles;
    CBillBoard billboard;
};
extern "C" AuraModel *D_003FBE64;

void CParticleAuraA::Initialize() {
    D_003FBE64 = (AuraModel *)getBuff(1, sizeof(AuraModel), NULL, NULL);
    D_003FBE64->billboard.Init(40);
    D_003FBE64->particles.Init(39);
}

extern "C" void func_0023A860(CGifPacket *pp, CBillBoard *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0023AB18(CParticleAuraA *p, CParticleAuraA::CCommand *cmd) {
    p->m_zoom = 0.0f;
    f32 range = cmd->m_zoom_speed_max - cmd->m_zoom_speed_min;
    p->m_zoom_spd = cmd->m_zoom_speed_min + range * abFRand();
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_spd = cmd->m_rot_speed * (abFRand() - 0.5f);
}

extern "C" bool func_0023AC10(CParticleAuraA *p, CParticleAuraA::CCommand *cmd) {
    p->m_rot += p->m_rot_spd;
    if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    }
    p->m_zoom += p->m_zoom_spd;
    if (p->m_zoom > cmd->m_scale) {
        p->Delete();
    }
    return true;
}

extern "C" bool func_0023AD58(CParticleAuraA::CCommand *, CBillBoard *, CGifPacket *, CIVector *, f32, f32);

extern "C" bool func_0023AC90(CParticleAuraA *p, CParticleAuraA::CCommand *cmd, CBillBoard *model, CGifPacket *pp) {
    f32 factor[2];
    CIVector *color = (CIVector *)0x70000000;
    factor[1] = (cmd->m_scale - p->m_zoom) / cmd->m_scale;
    factor[0] = factor[1] * factor[1];
    color[4].r = factor[cmd->m_color[0]] * 255.0f;
    color[4].g = factor[cmd->m_color[1]] * 255.0f;
    color[4].b = factor[cmd->m_color[2]] * 255.0f;
    color[4].a = cmd->m_color[3];
    return func_0023AD58(cmd, model, pp, &color[4], p->m_zoom, p->m_rot);
}

extern "C" bool func_0023AD58(CParticleAuraA::CCommand *cmd, CBillBoard *model, CGifPacket *pp,
                              CIVector *color, f32 zoom, f32 angle) {
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = zoom;
    model->Rotate(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, angle);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    if (cmd->m_objw) {
        ee_add_xyzw((f32 *)0x70000000, cmd->m_objw->posi, cmd->m_offset);
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
    } else {
        ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, cmd->m_posi);
    }
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    ee_unit_matrix(*(sceVu0FMATRIX *)0x700000C0);
    f32 depth = cmd->m_priolity;
    ((f32 *)0x70000000)[0] = 0.0f;
    ((f32 *)0x70000000)[1] = 0.0f;
    ((f32 *)0x70000000)[2] = depth;
    ((f32 *)0x70000000)[3] = 1.0f;
    ee_translate_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x700000C0, (f32 *)0x70000000);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x700000C0, *(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x700000C0);
    CGifPacket::CData *r = pp->m_end;
    abVu0RotTransPers((s32 *)r[2].word, *(sceVu0FMATRIX *)0x700000C0, model->m_data[1], 0);
    s32 z = r[2].word[2];
    s32 *rgba = (s32 *)0x70000040;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, (f32 *)(i * sizeof(sceVu0FVECTOR) + (u32)model + sizeof(sceVu0FVECTOR)), 0);
        r[2].word[2] = z;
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

extern "C" void func_0023DCA0(void *);

template<class T, void (*release)(void *)>
struct AuraPool : ParticleStorage<T> {
    AuraPool() {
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

template<class Pool, void (*alloc)(Pool *, s32)>
struct AuraList {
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
        iterator operator++(int) {
            iterator old = *this;
            ptr = ptr->next;
            return old;
        }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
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
            alloc(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

typedef AuraPool<CParticleAuraA, func_0023DCA0> AuraParticleWork;
extern "C" void func_0023C878(AuraParticleWork *, s32);
typedef AuraList<AuraParticleWork, func_0023C878> AuraParticleList;

extern "C" CParticleAuraA *func_0023C920(AuraParticleWork *, CParticleAuraA *);
extern "C" CParticleAuraA *func_0023C9B0(ParticlePool<CParticleAuraA> *, CParticleAuraA *);
extern "C" void func_0023CA08(WorkList *);

static inline AuraParticleWork::Cursor operator-(const AuraParticleWork::Cursor &it, s32 n) {
    return it.ptr - n;
}

template <class T> struct CObjworkS;
template <> struct CObjworkS<CParticleAuraA> {
    AuraParticleList m_list;
    void dtor(s32 flags);
};

struct AuraParticles : CObjworkS<CParticleAuraA> {
    AuraParticleList::iterator m_cursor;
    s32 m_count;

    CParticleAuraA *Reserve() {
        m_cursor = m_list.begin();
        AuraParticleWork::Cursor start = m_cursor->work.data;
        CParticleAuraA *top = start;
        CParticleAuraA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_0023C920(&m_cursor->work, top);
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

    CParticleAuraA *Next(CParticleAuraA *top) {
        CParticleAuraA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = func_0023C9B0((ParticlePool<CParticleAuraA> *)&m_cursor->work, top);
            if (p) {
                break;
            }
            m_cursor++;
            top = AuraParticleWork::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleAuraA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(AuraParticleWork::Cursor(m_cursor->work.data) - 1);
    }

    AuraParticles() { m_list.init(); }
};

struct CObjAuraA : AuraParticles {
    CParticleAuraA::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    CObject m_reservation;
    u8 unkD2[0xE];
    s16 m_state;
    s16 m_counter;
    s16 m_time;
    u8 unkE6[0xA];
    struct Column {
        sceVu0FVECTOR v;
        Column() {}
    } m_mat[4];

    CObjAuraA();

    bool IsReserved() { return m_reservation.IsReserved(); }
};

extern "C" void func_0023B3A0(CObjAuraA *, f32 *, s32 *, f32, f32, f32, f32, f32, s32);

extern "C" void func_0023B340(CObjAuraA *work, OBJWORK *objw, f32 *offset, s32 *color, f32 scale,
                              f32 priority, f32 min, f32 max, f32 speed) {
    func_0023B3A0(work, objw->posi, color, scale, priority, min, max, speed, 0);
    work->m_cmd.m_objw = objw;
    work->m_state = 0;
    ee_copy_qword(work->m_cmd.m_offset, offset);
}

extern "C" void func_0023B3A0(CObjAuraA *work, f32 *pos, s32 *color, f32 scale,
                              f32 priority, f32 min, f32 max, f32 speed, s32 time) {
    work->m_cmd.m_objw = NULL;
    ee_copy_qword(work->m_cmd.m_posi, pos);
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_scale = scale;
    work->m_cmd.m_priolity = priority;
    work->m_cmd.m_zoom_speed_min = min;
    work->m_cmd.m_zoom_speed_max = max;
    work->m_cmd.m_rot_speed = speed;
    work->m_state = time > 0;
    work->m_time = time;
    work->m_counter = 0;
    work->m_list.Reset(56, 28);
    work->m_clip.Disable();
}

extern "C" void func_0023B5E8(CObjAuraA *work) {
    work->m_state = 2;
    if (work->m_cmd.m_objw) {
        ee_copy_qword(work->m_cmd.m_posi, work->m_cmd.m_objw->posi);
        work->m_cmd.m_objw = NULL;
    }
}

extern "C" void func_0023B618(CObjAuraA *work) {
    CParticleAuraA *p = work->Reserve();
    if (p) {
        func_0023AB18(p, &work->m_cmd);
    }
}

extern "C" void func_0023B6B0(CObjAuraA *work, OBJWORK *objw) {
    work->m_counter += (s32)(work->m_cmd.m_zoom_speed_max * 100.0f);
    while (work->m_counter > 1000) {
        func_0023B618(work);
        work->m_counter -= 1000;
    }
    for (CParticleAuraA *p = work->Begin(); p; p = work->Next(p)) {
        func_0023AC10(p, &work->m_cmd);
    }
    switch (work->m_state) {
        case 0:
            break;
        case 1:
            if (--work->m_time < 0) {
                func_0023B5E8(work);
            }
            break;
        case 2:
            work->m_cmd.m_color[3] -= 2;
            if (work->m_cmd.m_color[3] < 2) {
                func_0023CA08((WorkList *)work);
                work->m_reservation.Delete();
            }
            break;
    }
}

extern "C" s32 func_0023CBE0(CObjAuraA *, OBJWORK *);

extern "C" void func_0023B898(CObjAuraA *work, OBJWORK *objw) {
    AuraModel *model = D_003FBE64;
    CGifPacket pp;
    pp.Init((void *)0x700002B0);
    pp.Add(SCE_GS_ALPHA_2, 0x4A);
    pp.Add(SCE_GS_TEST_2, 0x71001);
    pp.Add(SCE_GS_TEXFLUSH, 0);
    pp.Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->billboard.m_tex0));
    pp.Add(SCE_GS_TEX1_2, 0x60);
    pp.Add(SCE_GS_CLAMP_2, ParticleRepeat(model->billboard.m_texid));
    pp.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    ((CIVector *)0x70000000)[4].a = work->m_cmd.m_color[3];
    pp.SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
    func_0023CBE0(work, objw);
}

extern "C" void func_0023DC88(void *);

typedef AuraPool<CObjAuraA, func_0023DC88> AuraWork;
extern "C" void func_0023DAF0(AuraWork *, s32);
typedef AuraList<AuraWork, func_0023DAF0> AuraManagerList;

extern "C" CObjAuraA *func_0023DBF8(AuraWork *, CObjAuraA *);
extern "C" CObjAuraA *func_0023DBA8(ParticlePool<CObjAuraA> *, CObjAuraA *);

static inline AuraWork::Cursor operator-(const AuraWork::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct CObjAuraAManager {
    AuraManagerList m_work;
    AuraManagerList::iterator m_cursor;
    s32 m_count;

    CObjAuraA *Reserve() {
        m_cursor = m_work.begin();
        AuraWork::Cursor start = m_cursor->work.data;
        CObjAuraA *top = start;
        CObjAuraA *p = NULL;
        bool available = m_cursor != m_work.end();
        if (available) {
            do {
                p = func_0023DBF8(&m_cursor->work, top);
                if (p) {
                    break;
                }
                m_cursor++;
                if (m_cursor == m_work.end()) {
                    break;
                }
                top = m_cursor->work.data;
            } while (m_cursor != m_work.end());
        }
        return p;
    }

    CObjAuraA *Next(CObjAuraA *top) {
        CObjAuraA *p = NULL;
        while (m_cursor != m_work.end()) {
            p = func_0023DBA8((ParticlePool<CObjAuraA> *)&m_cursor->work, top);
            if (p) {
                break;
            }
            m_cursor++;
            top = AuraWork::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CObjAuraA *Begin() {
        m_count = 0;
        m_cursor = m_work.begin();
        return Next(AuraWork::Cursor(m_cursor->work.data) - 1);
    }

    static CObjAuraAManager *m_instance;
    static bool Create(OBJWORK *&objw, CObjAuraAManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjAuraAManager *)getmem(sizeof(CObjAuraAManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 53;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjAuraAManager *CObjAuraAManager::m_instance;

extern "C" {

void func_0023BC68(CObjAuraAManager *);
void func_0023DC90(OBJWORK *);
void func_0023C0A8(CObjAuraAManager *, OBJWORK *);

CObjAuraAManager *func_0023BBC0() {
    OBJWORK *objw;
    if (CObjAuraAManager::m_instance) {
        return CObjAuraAManager::m_instance;
    }
    if (!CObjAuraAManager::Create(objw, CObjAuraAManager::m_instance)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_0023DC90;
    func_0023BC68(CObjAuraAManager::m_instance);
    return CObjAuraAManager::m_instance;
}

void func_0023BC60() {
    CObjAuraAManager::m_instance = NULL;
}

void func_0023BC68(CObjAuraAManager *manager) {
    manager->m_work.Reset(50, 25);
}

void func_0023BE58(CObjAuraAManager *work, OBJWORK *objw) {
    CObjAuraA *a;
    for (a = work->Begin(); a; a = work->Next(a)) {
        if (a->m_cmd.m_objw == objw) {
            break;
        }
    }
    if (a) {
        func_0023B5E8(a);
    }
}

void func_0023BF78(CObjAuraAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

void func_0023BF88(CObjAuraAManager *manager, OBJWORK *objw) {
}

void func_0023BF90(CObjAuraAManager *work, OBJWORK *) {
    OBJWORK obj;
    for (CObjAuraA *a = work->Begin(); a; a = work->Next(a)) {
        func_0023B6B0(a, &obj);
    }
}

void func_0023C0A8(CObjAuraAManager *work, OBJWORK *) {
    OBJWORK obj;
    for (CObjAuraA *a = work->Begin(); a; a = work->Next(a)) {
        if (a->m_cmd.m_objw) {
            ee_copy_qword(obj.posi, a->m_cmd.m_objw->posi);
        }
        func_0023B898(a, &obj);
    }
}

// Both setters clear six 0x40-byte records and construct the channels
// individually. Only 0x0023C1D8 writes the offset components after clearing.
struct AuraParam {
    struct Offset {
        f32 value;
        Offset() {}
        Offset(f32 v) : value(v) {}
    } offset[4];
    struct Channel {
        s32 value;
        Channel(s32 v) : value(v) {}
    } color[4];
    f32 scale, priority, min, max, speed;
} __attribute__((aligned(16)));

void *func_0023C1D8(OBJWORK *objw, f32 *pos, s32 type) {
    AuraParam param[6] = {
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {0, 0, 1, 32}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 0, 0, 32}, 180, 0, 0.5f, 2, 0.015f},
        {{0, 0, 0, 0}, {1, 1, 0, 48}, 120, 20, 0.5f, 2, 0.015f},
        {{0, 0, 0, 0}, {0, 0, 1, 64}, 120, 20, 0.5f, 2, 0.015f},
        {{0, 0, 0, 0}, {1, 0, 0, 64}, 120, 20, 0.5f, 2, 0.015f}
    };
    CObjAuraAManager *mgr = func_0023BBC0();
    if (!mgr) {
        return NULL;
    }
    CObjAuraA *a = mgr->Reserve();
    if (!a) {
        return NULL;
    }
    if (!objw) {
        func_0023B3A0(a, pos, (s32 *)param[type].color, param[type].scale, param[type].priority,
                      param[type].min, param[type].max, param[type].speed, 0);
    } else {
        func_0023B340(a, objw, (f32 *)param[type].offset, (s32 *)param[type].color, param[type].scale,
                      param[type].priority, param[type].min, param[type].max, param[type].speed);
    }
    return a;
}

void *abSetAuraA(OBJWORK *objw, s32 type) {
    return func_0023C1D8(objw, NULL, type);
}

void *func_0023C560(f32 *pos, s32 type) {
    return func_0023C1D8(NULL, pos, type);
}

void func_0023C588(OBJWORK *objw) {
    CObjAuraAManager *manager = func_0023BBC0();
    if (manager) {
        func_0023BE58(manager, objw);
    }
}

void abDeleteEnergyForgeFire(void *obj) {
    func_0023B5E8((CObjAuraA *)obj);
}

void *func_0023C5D0(f32 *pos, s32 type) {
    AuraParam param[6] = {
        {{}, {1, 1, 0, 16}, 250, -60, 8, 10, 0.02f},
        {{}, {0, 0, 1, 16}, 250, -60, 8, 10, 0.02f},
        {{}, {1, 0, 0, 16}, 250, -60, 8, 10, 0.02f},
        {{}, {1, 1, 0, 16}, 250, -60, 8, 10, 0.02f},
        {{}, {0, 0, 1, 16}, 250, -60, 8, 10, 0.02f},
        {{}, {1, 0, 0, 16}, 250, -60, 8, 10, 0.02f}
    };
    CObjAuraAManager *mgr = func_0023BBC0();
    if (!mgr) {
        return NULL;
    }
    CObjAuraA *a = mgr->Reserve();
    if (!a) {
        return NULL;
    }
    func_0023B3A0(a, pos, (s32 *)param[type].color, param[type].scale, param[type].priority,
                  param[type].min, param[type].max, param[type].speed, 50);
    return a;
}

void func_0023C878(AuraParticleWork *pool, s32 n) {
    pool->Reset(n);
}

CParticleAuraA *func_0023C920(AuraParticleWork *pool, CParticleAuraA *top) {
    ParticleStorage<CParticleAuraA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleAuraA *addr = p;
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

CParticleAuraA *func_0023C9B0(ParticlePool<CParticleAuraA> *pool, CParticleAuraA *top) {
    return pool->Next(top);
}

void func_0023CA00(void *ptr) {
    freemem(ptr);
}

void func_0023CA08(WorkList *list) {
    ClearWork<func_0023DCA0, func_0023CA00>(list);
}

void func_0023CAE0(ParticlePool<CParticleAuraA> *pool, void *addr, ParticlePool<CParticleAuraA> *dst) {
    pool->CopyToSPAD(addr, dst);
}
}

#include "abe/ab_particle_draw.h"

struct AuraADraw {
    typedef CParticleAuraA Particle;
    typedef CBillBoard ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_0023CAE0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_003FBE64; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_0023C9B0(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0023A860(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0023AC90(p, (CParticleAuraA::CCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_0023CBE0(CObjAuraA *work, OBJWORK *objw) {
    ParticleDraw<AuraADraw, 6, 11, 0x70000290, 0x700002B0, 0x16E0, 0x230> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0031DA88(void *);

// The deleting destructor takes a flag word. Retail 0x0023DA6C calls
// func_0031DA88 only when bit zero is set.
void CObjworkS<CParticleAuraA>::dtor(s32 flags) {
    WorkList *work = (WorkList *)&m_list;
    FreeNodes<func_0023CA00>(work);
    ClearPool<func_0023DCA0>(&work->root);
    if (flags & 1) {
        func_0031DA88(this);
    }
}

void thunk_FUN_0023d9c0(AuraParticles *work, s32 flags) {
    work->dtor(flags);
}

void thunk_FUN_0023d9c0(CObjAuraA *work, s32 flags) {
    thunk_FUN_0023d9c0((AuraParticles *)work, flags);
}

CObjAuraA::CObjAuraA() {}

extern "C" void func_0023DAF0(AuraWork *pool, s32 n) {
    CObjAuraA initial;
    pool->Allocate(n, initial);
    pool->end = pool->data.ptr + n;
    pool->free = pool->data;
    for (AuraWork::Cursor p(pool->data); p != pool->End(); p++) {
        p->m_reservation.Delete();
    }
    thunk_FUN_0023d9c0(&initial, 2);
}

extern "C" {
CObjAuraA *func_0023DBA8(ParticlePool<CObjAuraA> *pool, CObjAuraA *top) {
    return pool->Next(top);
}

CObjAuraA *func_0023DBF8(AuraWork *pool, CObjAuraA *top) {
    ParticleStorage<CObjAuraA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CObjAuraA *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // Retail 0x0023DC78 reserves the CObject at offset 0xD0.
    *(u16 *)&addr->m_reservation = 1;
    return addr;
}

void func_0023DC88(void *ptr) {
    freemem(ptr);
}

void func_0023DC90(OBJWORK *objw) {
    func_0023C0A8((CObjAuraAManager *)objw->work, objw);
}

void func_0023DCA0(void *ptr) {
    freemem(ptr);
}

}

void CGifPacket::SendFromSPAD() {
    m_buf->quad = 0;
    m_buf->word[0] = (m_end - m_buf - 2) | 0x70000000;
    if (m_end - m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)m_buf | 0x80000000));
    }
}

void CGifPacket::Init(void *buf) {
    m_buf = (CData *)buf;
    m_end = m_buf + 2;
    m_giftag1 = m_giftag0 = m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void abVu0RotTransPers(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src, s32 mode) {
    abRotTransPers(dst, matrix, src);
}
