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

struct CBillBoard {
    // The vertex array starts one quadword after the model base.
    sceVu0FVECTOR m_data[5];
    sceVu0IVECTOR m_uv[4];
    u64 m_tex0;
    u64 m_clamp;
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
} __attribute__((aligned(16)));

struct CParticleAuraA : CObject {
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

extern "C" void func_0023DCA0(void *);

template<class T, void (*release)(void *)>
struct AuraPool {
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

struct AuraParticles {
    AuraParticleList m_list;
    AuraParticleList::iterator m_cursor;
    s32 m_count;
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
    u16 m_stat0;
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

    bool IsReserved() { return m_stat0 != 0; }
};

CObjAuraA::CObjAuraA() {}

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

struct AuraModel {
    u8 unk00[0xB0];
    CBillBoard billboard;
};
extern "C" AuraModel *D_003FBE64;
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

struct CObjAuraAManager {
    AuraManagerList m_work;
    u8 unk24[8];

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
void func_0023BE58(CObjAuraAManager *, OBJWORK *);
void func_0023DC90(OBJWORK *);
void func_0023C0A8(CObjAuraAManager *, OBJWORK *);
void *func_0023C1D8(OBJWORK *, f32 *, s32);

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

void func_0023BF78(CObjAuraAManager *manager, OBJWORK *objw) {
    objw->bun0 = 1;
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

extern "C" {
CObjAuraA *func_0023DBA8(ParticlePool<CObjAuraA> *pool, CObjAuraA *top) {
    return pool->Next(top);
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
