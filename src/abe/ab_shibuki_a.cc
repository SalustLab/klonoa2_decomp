#include "abe/ab_shibuki_a.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_vu0.h>
#include <ee_abs.h>
#include <ee_qword.h>
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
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

struct CShibukiAModel {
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
};

template <class T, void (*release)(void *)>
struct ShibukiPool : ParticleStorage<T> {
    ShibukiPool() {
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

extern "C" void func_002B8800(void *);
extern "C" void func_002B87E0(void *);
typedef ShibukiPool<CParticleShibukiA, func_002B8800> ParticleSlots;
typedef ShibukiPool<CObjShibukiA, func_002B87E0> ObjectSlots;
extern "C" void func_002B73D0(ParticleSlots *, s32);
extern "C" void func_002B8630(ObjectSlots *, s32);

template <class Pool, void (*reset)(Pool *, s32)>
struct ShibukiList {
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

struct ShibukiEntry {
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    f32 area;
    f32 speed;
    f32 gravity;
    CObjShibukiA *obj;
};

extern "C" CObjShibukiA *func_002B8700(ObjectSlots *, CObjShibukiA *);
extern "C" CObjShibukiA *func_002B8790(ParticlePool<CObjShibukiA> *, CObjShibukiA *);

static inline ObjectSlots::Cursor operator-(const ObjectSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

class CObjShibukiAManager {
public:
    ShibukiList<ObjectSlots, func_002B8630> list;
    ShibukiList<ObjectSlots, func_002B8630>::iterator current;
    s32 active;
    ShibukiEntry requests[150];
    s16 count;
    sceVu0FVECTOR range;

    CObjShibukiA *Reserve() {
        current = list.begin();
        ObjectSlots::Cursor start = current->work.data;
        CObjShibukiA *top = start;
        CObjShibukiA *p = NULL;
        bool available = current != list.end();
        if (available) {
            do {
                p = func_002B8700(&current->work, top);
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

    CObjShibukiA *Next(CObjShibukiA *top) {
        CObjShibukiA *p = NULL;
        while (current != list.end()) {
            p = func_002B8790((ParticlePool<CObjShibukiA> *)&current->work, top);
            if (p) {
                break;
            }
            current++;
            top = ObjectSlots::Cursor(current->work.data) - 1;
        }
        return p;
    }

    CObjShibukiA *Begin() {
        active = 0;
        current = list.begin();
        return Next(ObjectSlots::Cursor(current->work.data) - 1);
    }

    static CObjShibukiAManager *m_instance;
    static void Initialize();
    static bool Create(OBJWORK *&objw, CObjShibukiAManager *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjShibukiAManager *)getmem(sizeof(CObjShibukiAManager));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 40;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjShibukiAManager *CObjShibukiAManager::m_instance = NULL;

extern "C" CShibukiAModel *D_3FBFE4;

// The shared partial class has no declaration for this static method.
extern "C" void Initialize__17CParticleShibukiA() {
    D_3FBFE4 = (CShibukiAModel *)getBuff(1, sizeof(CShibukiAModel), NULL, NULL);
    D_3FBFE4->Init(25);
}

extern "C" void func_002B5B58(CGifPacket *pp, CShibukiAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct ShibukiParticle : CObject {
    s16 m_alpha;
    s16 m_alpha_spd;
    f32 m_zoom;
    f32 m_rotation;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
};

struct ShibukiCommand {
    u8 unk00[0x10];
    sceVu0IVECTOR m_color;
    sceVu0FVECTOR m_posi;
    f32 m_speed;
    f32 m_area;
    f32 m_gravity;
    f32 m_zoom_spd;
};

extern "C" void func_002B5E58(ShibukiParticle *p, ShibukiCommand *cmd) {
    f32 dx = abFRand() - 0.5f;
    f32 dy = abFRand() - 0.5f;
    f32 dz = abFRand() - 0.5f;
    ((f32 *)SPR_MEM)[0] = dx;
    ((f32 *)SPR_MEM)[1] = dy;
    ((f32 *)SPR_MEM)[2] = dz;
    ((f32 *)SPR_MEM)[3] = 0.0f;
    ee_scale_xyzw((f32 *)SPR_MEM, (f32 *)SPR_MEM, cmd->m_area);
    ee_add_xyzw(p->m_posi, (f32 *)SPR_MEM, cmd->m_posi);
    f32 x = cmd->m_speed * (abFRand() - 0.5f);
    f32 y = cmd->m_speed * (abFRand() - 0.5f);
    f32 z = cmd->m_speed * (abFRand() - 0.5f);
    p->m_speed[0] = x;
    p->m_speed[1] = y;
    p->m_speed[2] = z;
    p->m_speed[3] = 0.0f;
    p->m_zoom = 0.0f;
    p->m_rotation = abFRand() * M_TWOPIf + -M_PIf;
    p->m_alpha = 2048;
    p->m_alpha_spd = 56 + (abRand() & 255) * 56 / 256;
}

extern "C" s32 func_002B60C8(ShibukiParticle *p, ShibukiCommand *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_speed[1] += cmd->m_gravity;
    ee_scale_xyzw(p->m_speed, p->m_speed, 0.99f);
    p->m_zoom += cmd->m_zoom_spd;
    p->m_alpha -= p->m_alpha_spd;
    if (p->m_alpha < p->m_alpha_spd) {
        p->Delete();
    }
    return 1;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002B6148(ShibukiParticle *p, ShibukiCommand *cmd, CShibukiAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = ((p->m_alpha >> 4) * cmd->m_color[3]) >> 8;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_zoom;
    model->Rotate(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_rotation);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_posi);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wsm, *(sceVu0FMATRIX *)0x70000080);
    s32 *rgba = (s32 *)0x70000040;
    CGifPacket::CData *r = pp->m_end;
    bool visible = false;
    for (s32 i = 0; i < 4; i++) {
        ee_copy_qword(&r[0], model->m_uv[i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, *(sceVu0FMATRIX *)0x70000080, model->m_point[i], 0);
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

extern "C" CParticleShibukiA *func_002B7478(ParticleSlots *, CParticleShibukiA *);
template <>
CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *top);

static inline ParticleSlots::Cursor operator-(const ParticleSlots::Cursor &it, s32 n) {
    return it.ptr - n;
}

struct ShibukiData {
    ShibukiList<ParticleSlots, func_002B73D0> m_list;
    ShibukiList<ParticleSlots, func_002B73D0>::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    ShibukiCommand m_cmd;
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled, type;
        sceVu0FVECTOR *matrix;
        u8 unk28[0x18];
        void SetMatrix(sceVu0FMATRIX mat) {
            matrix = mat;
            type = 1;
        }
        void Enable() {
            enabled = 1;
        }
    } m_clip;

    CParticleShibukiA *Reserve() {
        m_cursor = m_list.begin();
        ParticleSlots::Cursor start = m_cursor->work.data;
        CParticleShibukiA *top = start;
        CParticleShibukiA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_002B7478(&m_cursor->work, top);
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

    CParticleShibukiA *Next(CParticleShibukiA *top) {
        CParticleShibukiA *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleShibukiA> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = ParticleSlots::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleShibukiA *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(ParticleSlots::Cursor(m_cursor->work.data) - 1);
    }
};

extern "C" void func_002B65D8(CObjShibukiA *obj, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    ShibukiData *work = (ShibukiData *)obj;
    ee_copy_qword(work->m_cmd.m_posi, pos);
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_area = area;
    work->m_cmd.m_speed = speed * 0.5f;
    work->m_cmd.m_zoom_spd = speed;
    work->m_cmd.m_gravity = gravity;
    obj->m_count = 0;
    work->m_list.Reset(60, 30);
    work->m_clip.min[2] = work->m_clip.min[1] = work->m_clip.min[0] = -150.0f;
    work->m_clip.min[3] = 1.0f;
    work->m_clip.max[2] = work->m_clip.max[1] = work->m_clip.max[0] = 150.0f;
    work->m_clip.max[3] = 1.0f;
    work->m_clip.SetMatrix(NULL);
    work->m_clip.Enable();
}


extern "C" void func_002B87F8(void *node);
extern "C" void func_002B6930(CObjShibukiA *obj);
extern "C" void func_002B7558(CObjShibukiA *obj, void *packet);
extern "C" void func_002B87E8(OBJWORK *objw);
extern "C" void func_002B6B80(CObjShibukiAManager *manager);
extern "C" void func_002B7190(CObjShibukiAManager *manager, OBJWORK *objw);

extern "C" void func_002B6858(CObjShibukiA *obj) {
    ClearWork<func_002B8800, func_002B87F8>((WorkList *)obj);
    obj->Delete();
}

extern "C" void func_002B6930(CObjShibukiA *obj) {
    ShibukiData *work = (ShibukiData *)obj;
    CParticleShibukiA *p = work->Reserve();
    if (p) {
        func_002B5E58((ShibukiParticle *)p, &work->m_cmd);
    }
}

extern "C" void func_002B69C8(CObjShibukiA *obj, void *packet) {
    if (++obj->m_count >= 2) {
        func_002B6930(obj);
        obj->m_count = 0;
    }
    func_002B7558(obj, packet);
}

struct ShibukiWork {
    u8 unk00[0x30];
    ShibukiCommand m_cmd;
};

extern "C" s32 func_002B7778(ShibukiWork *obj, OBJWORK *objw);

extern "C" void func_002B6A20(ShibukiWork *obj, void *packet) {
    sceVu0FVECTOR delta, square;
    ee_sub_xyzw(delta, obj->m_cmd.m_posi, GameGbl.cam.posi);
    ee_mul_xyzw(square, delta, delta);
    f32 distance = _sqrt(square[0] + square[1] + square[2]);
    if (!(distance > 10000.0f)) {
        obj->m_cmd.m_color[3] = (s32)(255.0f - distance * 0.0255f);
        func_002B7778(obj, (OBJWORK *)packet);
    }
}

extern "C" CObjShibukiAManager *func_002B6AD8() {
    if (CObjShibukiAManager::m_instance) {
        return CObjShibukiAManager::m_instance;
    }
    OBJWORK *objw;
    if (!CObjShibukiAManager::Create(objw, CObjShibukiAManager::m_instance)) {
        return NULL;
    }
    objw->dreff = func_002B87E8;
    objw->drmiref = func_002B87E8;
    func_002B6B80(CObjShibukiAManager::m_instance);
    return CObjShibukiAManager::m_instance;
}

void CObjShibukiAManager::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002B6B80(CObjShibukiAManager *manager) {
    manager->list.Reset(100, 25);
    manager->count = 0;
    switch (GameGbl.vision) {
        case 0x500:
            manager->range[2] = manager->range[0] = 2000.0f;
            manager->range[1] = 1000.0f;
            break;
        case 0x501:
        case 0x503:
            manager->range[2] = manager->range[0] = 100000.0f;
            manager->range[1] = 2000.0f;
            break;
        case 0x504:
            manager->range[2] = manager->range[0] = 1300.0f;
            manager->range[1] = 5000.0f;
            break;
        default:
            manager->range[2] = manager->range[1] = manager->range[0] = 100000.0f;
            break;
    }
}

extern "C" CObjShibukiA *func_002B6E70(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color);

extern "C" void func_002B6E10(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    if (manager->count < 150) {
        manager->count++;
        ShibukiEntry *entry = &manager->requests[manager->count - 1];
        ee_copy_qword(entry->color, color);
        ee_copy_qword(entry->pos, pos);
        entry->area = area;
        entry->speed = speed;
        entry->gravity = gravity;
        entry->obj = NULL;
    }
}

extern "C" CObjShibukiA *func_002B6E70(CObjShibukiAManager *manager, f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    CObjShibukiA *obj = manager->Reserve();
    if (obj) {
        func_002B65D8(obj, pos, area, speed, gravity, color);
    }
    return obj;
}

extern "C" void func_002B6F58(CObjShibukiAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_002B6F68(CObjShibukiAManager *manager, OBJWORK *objw) {
}

struct ShibukiPacket {
    u8 unk[0x30];
    sceVu0FVECTOR pos;
    u8 data[0xB0];
};

extern "C" OBJWORK *klonoa[2];

extern "C" void func_002B6F70(CObjShibukiAManager *manager, OBJWORK *objw) {
    ShibukiPacket packet;
    for (s32 i = 0; i < manager->count; i++) {
        ShibukiEntry *entry = &manager->requests[i];
        sceVu0FVECTOR delta;
        ee_sub_xyzw(delta, entry->pos, klonoa[0]->posi);
        ee_abs_xyzw(delta, delta);
        bool inside = delta[0] < manager->range[0] &&
                      delta[1] < manager->range[1] &&
                      delta[2] < manager->range[2];
        if (!entry->obj) {
            if (inside) {
                entry->obj = func_002B6E70(manager, entry->pos, entry->area,
                                           entry->speed, entry->gravity, entry->color);
            }
        } else if (!inside) {
            func_002B6858(entry->obj);
            entry->obj = NULL;
        }
    }
    manager->active = 0;
    for (CObjShibukiA *p = manager->Begin(); p; p = manager->Next(p)) {
        func_002B69C8(p, &packet);
    }
}

extern "C" void func_002B7190(CObjShibukiAManager *manager, OBJWORK *objw) {
    ShibukiPacket packet;
    manager->active = 0;
    for (CObjShibukiA *p = manager->Begin(); p; p = manager->Next(p)) {
        ShibukiWork *work = (ShibukiWork *)p;
        ee_copy_qword(packet.pos, work->m_cmd.m_posi);
        func_002B6A20(work, &packet);
    }
}

extern "C" void *abSetShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    CObjShibukiAManager *manager = func_002B6AD8();
    if (!manager) {
        return NULL;
    }
    return func_002B6E70(manager, pos, area, speed, gravity, color);
}

extern "C" void abRegistShibukiA(f32 *pos, f32 area, f32 speed, f32 gravity, s32 *color) {
    CObjShibukiAManager *manager = func_002B6AD8();
    if (manager) {
        func_002B6E10(manager, pos, area, speed, gravity, color);
    }
}

extern "C" void abDeleteShibukiA(void *obj) {
    func_002B6858((CObjShibukiA *)obj);
}

extern "C" void func_002B73D0(ParticleSlots *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleShibukiA *func_002B7478(ParticleSlots *pool, CParticleShibukiA *top) {
    ParticleStorage<CParticleShibukiA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleShibukiA *addr = p;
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
CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *top) {
    return ((ParticlePool<CParticleShibukiA> *)this)->Next(top);
}

extern "C" void func_002B7558(CObjShibukiA *obj, void *packet) {
    ShibukiData *work = (ShibukiData *)obj;
    for (CParticleShibukiA *p = work->Begin(); p; p = work->Next(p)) {
        func_002B60C8((ShibukiParticle *)p, &work->m_cmd);
    }
}

template <>
void CObjwork<CParticleShibukiA>::CopyToSPAD(void *addr, CObjwork<CParticleShibukiA> *dst) {
    ((ParticlePool<CParticleShibukiA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleShibukiA> *)dst);
}

#include "abe/ab_particle_draw.h"

struct ShibukiADraw {
    typedef CParticleShibukiA Particle;
    typedef CShibukiAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFE4; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002B5B58(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002B6148((ShibukiParticle *)p, (ShibukiCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002B7778(ShibukiWork *work, OBJWORK *objw) {
    ParticleDraw<ShibukiADraw, 4, 11, 0x70000270, 0x70000290, 0x1880, 0x5A0> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0031DA88(void *);
extern "C" void func_002B8558(WorkList *list, s32 flags) {
    FreeNodes<func_002B87F8>(list);
    ClearPool<func_002B8800>(&list->root);
    if (flags & 1) {
        func_0031DA88(list);
    }
}

typedef ShibukiList<ParticleSlots, func_002B73D0> ShibukiParticleList;
void thunk_FUN_002b8558(WorkList *list, s32 flags) {
    func_002B8558(list, flags);
}

void thunk_FUN_002b8558(ShibukiParticleList *list, s32 flags) {
    thunk_FUN_002b8558((WorkList *)list, flags);
}

static inline void InitEmptyObject(CObjShibukiA *obj) {
    ShibukiParticleList *list = (ShibukiParticleList *)obj;
    list->root.work.data = list->root.work.end = NULL;
    list->root.work.capacity = 0;
    list->init();
}

extern "C" void func_002B8630(ObjectSlots *pool, s32 n) {
    CObjShibukiA initial;
    InitEmptyObject(&initial);
    pool->Allocate(n, initial);
    pool->end = pool->data.ptr + n;
    pool->free = pool->data;
    for (ObjectSlots::Cursor p(pool->data); p != pool->End(); p++) {
        p->Delete();
    }
    thunk_FUN_002b8558((ShibukiParticleList *)&initial, 2);
}

extern "C" CObjShibukiA *func_002B8700(ObjectSlots *pool, CObjShibukiA *top) {
    ParticleStorage<CObjShibukiA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CObjShibukiA *addr = p;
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

extern "C" CObjShibukiA *func_002B8790(ParticlePool<CObjShibukiA> *pool, CObjShibukiA *top) {
    return pool->Next(top);
}

extern "C" void func_002B87E0(void *data) {
    freemem(data);
}

extern "C" void func_002B87E8(OBJWORK *objw) {
    func_002B7190((CObjShibukiAManager *)objw->work, objw);
}

extern "C" void func_002B87F8(void *node) {
    freemem(node);
}

extern "C" void func_002B8800(void *data) {
    freemem(data);
}

extern "C" void func_002B8808(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002B88A8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002B88C8(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
