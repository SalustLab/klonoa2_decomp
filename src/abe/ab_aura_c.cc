#include "abe/ab_particle_update.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

extern "C" sceVu0FMATRIX camrev;
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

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

struct CParticleAuraC : CObject {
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
        f32 m_zoom_scale;
        f32 m_scale_max;
        f32 m_priolity;
        f32 m_zoom_speed_min;
        f32 m_zoom_speed_max;
        f32 m_rot_speed;
    };
};

// Retail allocates two 0xB0-byte billboards and initialises the second one first.
struct AuraModel {
    CBillBoard particles;
    CBillBoard billboard;
};
extern "C" AuraModel *D_3FBE68;

extern "C" void func_0023DD70() {
    D_3FBE68 = (AuraModel *)getBuff(1, sizeof(AuraModel), NULL, NULL);
    D_3FBE68->billboard.Init(40);
    D_3FBE68->particles.Init(39);
}

extern "C" void func_0023E1E8(CGifPacket *pp, CBillBoard *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x52);
    pp->Add(SCE_GS_TEST_2, 0x33001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 0>(model->m_tex0));
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_0023E4A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_zoom = cmd->m_scale;
    f32 range = cmd->m_zoom_speed_max - cmd->m_zoom_speed_min;
    p->m_zoom_spd = -(cmd->m_zoom_speed_min + range * abFRand());
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_spd = cmd->m_rot_speed * (abFRand() - 0.5f);
}

extern "C" bool func_0023E5A8(CParticleAuraC *p, CParticleAuraC::CCommand *cmd) {
    p->m_rot += p->m_rot_spd;
    if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    }
    p->m_zoom += p->m_zoom_spd;
    if (p->m_zoom < 0.0f) {
        p->m_zoom = 0.0f;
        p->Delete();
    }
    return true;
}

extern "C" bool func_0023E718(CParticleAuraC::CCommand *, CBillBoard *, CGifPacket *, CIVector *, f32, f32);

extern "C" bool func_0023E628(CParticleAuraC *p, CParticleAuraC::CCommand *cmd, CBillBoard *model, CGifPacket *pp) {
    f32 factor[2];
    CIVector *color = (CIVector *)0x70000000;
    factor[1] = (cmd->m_scale - p->m_zoom) / cmd->m_scale;
    factor[0] = factor[1] * factor[1];
    f32 alpha = cmd->m_color[3] / 128.0f;
    factor[1] *= alpha;
    factor[0] *= alpha;
    color[4].r = factor[cmd->m_color[0]] * 255.0f;
    color[4].g = factor[cmd->m_color[1]] * 255.0f;
    color[4].b = factor[cmd->m_color[2]] * 255.0f;
    color[4].a = 128;
    return func_0023E718(cmd, model, pp, &color[4], p->m_zoom * cmd->m_zoom_scale, p->m_rot);
}

extern "C" bool func_0023E718(CParticleAuraC::CCommand *cmd, CBillBoard *model, CGifPacket *pp,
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

extern "C" void func_00240890(void *);

struct AuraCWork {
    struct Cursor {
        CParticleAuraC *ptr;
        Cursor() {}
        Cursor(const Cursor &i) { *this = i; }
        operator CParticleAuraC *() { return ptr; }
        Cursor operator=(CParticleAuraC *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    AuraCWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00240890(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0023F810(AuraCWork *, s32);

struct AuraCList {
    struct Node {
        AuraCWork work;
        Node *prev;
        Node *next;
    };
    struct iterator {
        Node *ptr;
        iterator() {}
        iterator(Node *n) : ptr(n) {}
        iterator(const iterator &i) : ptr(i.ptr) {}
        iterator operator=(Node *p) { ptr = p; return *this; }
        bool operator!=(const iterator &i) { return ptr != i.ptr; }
        bool operator==(const iterator &i) { return ptr == i.ptr; }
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

    void insert(iterator position, const AuraCWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const AuraCWork &x) {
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
                AuraCWork x;
                push_back(x);
                x.Free();
            }
            func_0023F810(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" CParticleAuraC *func_0023F8B8(ParticleStorage<CParticleAuraC> *, CParticleAuraC *);

struct CObjAuraC {
    CParticleAuraC *Reserve() {
        m_cursor = m_list.begin();
        AuraCWork::Cursor start = m_cursor->work.data;
        CParticleAuraC *top = start;
        CParticleAuraC *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_0023F8B8((ParticleStorage<CParticleAuraC> *)&m_cursor->work, top);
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

    AuraCList m_list;
    AuraCList::iterator m_cursor;
    u8 unk28[8];
    CParticleAuraC::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x5E];
        void Disable() { enabled = 0; }
    } m_clip;
    sceVu0IVECTOR m_color;
    OBJWORK *m_eff;
    s16 m_state;
    s16 m_count;
    s16 m_time;

    static bool Create(OBJWORK *&objw, CObjAuraC *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjAuraC *)getmem(sizeof(CObjAuraC));
        objw->stat0 = 6;
        objw->stat1 = 68;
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

    void SetScale(f32 scale);
    void OnMain(OBJWORK *objw);
};

extern "C" OBJWORK *func_00248530(OBJWORK *, f32, f32, f32, s32);
extern "C" void func_00248698(void *, f32, f32);

extern "C" void func_0023ED00(CObjAuraC *work, OBJWORK *objw, f32 *pos, s32 *color, f32 scale,
                              f32 priority, f32 min, f32 max, f32 speed, s32 time) {
    work->m_cmd.m_objw = NULL;
    ee_copy_qword(work->m_cmd.m_posi, pos);
    ee_copy_qword(work->m_cmd.m_color, color);
    work->m_cmd.m_scale = scale;
    work->m_cmd.m_zoom_scale = 0.001f;
    work->m_cmd.m_scale_max = 1.0f;
    work->m_cmd.m_priolity = priority;
    work->m_cmd.m_zoom_speed_min = min;
    work->m_cmd.m_zoom_speed_max = max;
    work->m_cmd.m_rot_speed = speed;
    work->m_color[0] = 144;
    work->m_color[1] = 64;
    work->m_color[2] = 192;
    work->m_color[3] = 128;
    work->m_state = time > 0;
    work->m_time = time;
    work->m_count = 0;
    work->m_list.Reset(56, 28);
    work->m_clip.Disable();
    work->m_eff = func_00248530(objw, 120.0f, -12.0f, 1.0f, 1);
}

void CObjAuraC::SetScale(f32 scale) {
    m_cmd.m_scale_max = scale;
    func_00248698(m_eff, 500.0f, -50.0f);
}

extern "C" void func_0023EFC8(CObjAuraC *work) {
    CParticleAuraC *p = work->Reserve();
    if (p) {
        func_0023E4A8(p, &work->m_cmd);
    }
}

extern "C" CParticleAuraC *func_0023F948(ParticlePool<CParticleAuraC> *, CParticleAuraC *);
extern "C" void func_0023F9A0(ParticlePool<CParticleAuraC> *, void *, ParticlePool<CParticleAuraC> *);

#include "abe/ab_particle_draw.h"

struct AuraCDraw {
    typedef CParticleAuraC Particle;
    typedef CBillBoard ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_0023F9A0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBE68; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_0023F948(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0023E1E8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0023E628(p, (CParticleAuraC::CCommand *)cmd, model, pp);
    }
};

extern "C" void func_00248640(OBJWORK *);
template <> void abEraseObjwork<OBJWORK>(OBJWORK *objw);
typedef ParticleUpdate<AuraCDraw, CParticleAuraC::CCommand> AuraCUpdate;

void CObjAuraC::OnMain(OBJWORK *objw) {
    m_cmd.m_zoom_scale *= 1.1f;
    if (m_cmd.m_zoom_scale > m_cmd.m_scale_max) {
        m_cmd.m_zoom_scale = m_cmd.m_scale_max;
    }
    m_count += (s32)(m_cmd.m_zoom_speed_max * 100.0f);
    while (m_count > 1000) {
        func_0023EFC8(this);
        m_count -= 1000;
    }
    AuraCUpdate *update = (AuraCUpdate *)this;
    for (CParticleAuraC *p = update->Begin(); p; p = update->Next(p)) {
        func_0023E5A8(p, &update->cmd);
    }
    switch (m_state) {
        case 0:
            break;
        case 1:
            if (--m_time < 0) {
                m_state = 2;
            }
            break;
        case 2:
            m_cmd.m_color[3] -= 2;
            if (m_cmd.m_color[3] < 2) {
                abEraseObjwork(objw);
                func_00248640(objw);
            }
            break;
    }
}

extern "C" {
extern s32 game_count;
void abAlphaFill(int);
void func_0026CA70(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32, unsigned long, unsigned long);
s32 func_0023FAA0(CObjAuraC *, OBJWORK *);

void func_0023F278(CObjAuraC *work, OBJWORK *objw) {
    sceVu0IVECTOR color, shade;
    s32 *outer = shade;
    SETVEC(color, 0, 0, 0, 0);
    SETVEC(shade, 0, 0, 0, 128);
    abAlphaFill(128);
    func_0026CA70(work->m_cmd.m_posi, work->m_cmd.m_scale * work->m_cmd.m_zoom_scale * 0.2f,
                  color, outer, 0.0f, 0x4A, 0x31001);
    func_0023FAA0(work, objw);

    f32 angle = (game_count & 127) * (M_TWOPIf / 128) + (-M_PIf);
    SETVEC(shade, 0, 0, 0, 0);
    color[0] = (s32)((_cos(angle) + 1.0f) * 32.0f) + 64;
    color[1] = 32;
    color[2] = (s32)((_sin(angle) + 1.0f) * 32.0f) + 64;
    color[3] = 255;
    func_0026CA70(work->m_cmd.m_posi, work->m_cmd.m_scale * work->m_cmd.m_zoom_scale * 0.2f,
                  color, outer, 0.0f, 0x44, 0x31001);

    SETVEC(color, 0, 0, 0, 0);
    SETVEC(shade, 0, 0, 0, 128);
    abAlphaFill(128);
    func_0026CA70(work->m_cmd.m_posi, work->m_cmd.m_scale * work->m_cmd.m_zoom_scale * 0.25f,
                  color, outer, 0.0f, 0x4A, 0x31001);
}
}

extern "C" void func_00240880(OBJWORK *);

// The seven 0x40-byte presets construct even the zero offset and colour components.
struct AuraCPreset {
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

namespace AbFunc {
OBJWORK *abSetAuraC(f32 *pos, s32 type) {
    OBJWORK *objw;
    CObjAuraC *work;
    if (!CObjAuraC::Create(objw, work, pos)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_00240880;

    AuraCPreset param[7] = {
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {0, 1, 0, 24}, 110, 0, 0.5f, 2, 0.015f},
        {{0, -40, 0, 0}, {1, 1, 0, 24}, 180, 0, 0.5f, 2, 0.015f}
    };
    // The effect dispatcher supplies a single set bit.
    s32 i = 0;
    while (type != (1 << i)) {
        i++;
    }
    func_0023ED00(work, objw, pos, (s32 *)param[i].color, param[i].scale, param[i].priority,
                  param[i].min, param[i].max, param[i].speed, 0);
    return objw;
}

void abDeleteAuraC(OBJWORK *objw) {
    ((CObjAuraC *)objw->work)->m_state = 2;
}

void abSetAuraCScale(OBJWORK *objw, f32 scale) {
    ((CObjAuraC *)objw->work)->SetScale(scale);
}
}

extern "C" void func_0023F810(AuraCWork *pool, s32 n) {
    ((ParticleStorage<CParticleAuraC> *)pool)->Reset(n);
}

extern "C" CParticleAuraC *func_0023F8B8(ParticleStorage<CParticleAuraC> *pool, CParticleAuraC *top) {
    ParticleStorage<CParticleAuraC>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleAuraC *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" CParticleAuraC *func_0023F948(ParticlePool<CParticleAuraC> *pool, CParticleAuraC *top) {
    return pool->Next(top);
}

template <>
void abEraseObjwork<OBJWORK>(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_0023F9A0(ParticlePool<CParticleAuraC> *pool, void *addr, ParticlePool<CParticleAuraC> *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" s32 func_0023FAA0(CObjAuraC *work, OBJWORK *objw) {
    ParticleDraw<AuraCDraw, 6, 11, 0x70000290, 0x700002B0, 0x16E0, 0x230> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_00240880(OBJWORK *objw) {
    func_0023F278((CObjAuraC *)objw->work, objw);
}

extern "C" void func_00240890(void *p) {
    freemem(p);
}

extern "C" void func_00240898(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00240938(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00240958(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
