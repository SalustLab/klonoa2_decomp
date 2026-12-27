#include "abe/ab_shibuki_a.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"

extern "C" {
#include <ee_vu0.h>
#include <ee_qword.h>
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;

struct CShibukiAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0IVECTOR m_uv[4];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;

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
struct ShibukiPool {
    struct Cursor {
        T *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(T *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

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

class CObjShibukiAManager {
public:
    ShibukiList<ObjectSlots, func_002B8630> list;
    WorkList::iterator current;
    s32 active;
    ShibukiEntry requests[150];
    s16 count;
    sceVu0FVECTOR range;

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

struct ShibukiData {
    ShibukiList<ParticleSlots, func_002B73D0> m_list;
    u8 unk24[0xC];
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

extern "C" void func_002B6F58(CObjShibukiAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" void func_002B6F68(CObjShibukiAManager *manager, OBJWORK *objw) {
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

template CParticleShibukiA *CObjwork<CParticleShibukiA>::Next(CParticleShibukiA *);
template void CObjwork<CParticleShibukiA>::CopyToSPAD(void *, CObjwork<CParticleShibukiA> *);

#include "abe/ab_particle_draw.h"

extern "C" {
extern CShibukiAModel *D_3FBFE4;
}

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

extern "C" CObjShibukiA *func_002B8790(ParticlePool<CObjShibukiA> *pool, CObjShibukiA *top) {
    return pool->Next(top);
}

extern "C" void func_0031DA88(void *);
extern "C" void func_002B8558(WorkList *list, s32 flags) {
    FreeNodes<func_002B87F8>(list);
    ClearPool<func_002B8800>(&list->root);
    if (flags & 1) {
        func_0031DA88(list);
    }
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
