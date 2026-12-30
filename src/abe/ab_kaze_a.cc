#include "abe/ab_packet.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_objwork.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include <ee_vu0.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "abe/ab_access.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okio.h"
}

static inline f32 abFRand(f32 min, f32 max) {
    return min + (max - min) * abFRand();
}

struct CKazeAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0FVECTOR m_uv[4];
    u64 m_tex0;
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

extern unsigned long D_3FBF58;

class CParticleKazeA : public CObject {
public:
    u8 unk02[0xA];
    f32 m_rot;
    f32 m_rot_speed;
    f32 m_scale;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;

    struct CCommand {
        u8 unk00[0x10];
        sceVu0IVECTOR m_color;
        sceVu0FVECTOR m_posi;
        f32 m_radius;
        f32 m_height;
        f32 m_offset;

        void Fade(f32 delta) {
            ((s32 *)0x70000040)[3] = (s32)(((s32 *)0x70000040)[3] * delta * (1.0f / 60.0f));
        }
    };
} __attribute__((aligned(16)));

extern CKazeAModel *D_3FBF60;
extern CKazeAModel *D_3FBF64;
extern unsigned long D_3BC870[3];
extern u8 D_3BC888[3][4];

struct KazeEnv {
    f32 x, y, w, h, tw, th;

    void Load(s32 id) {
        CTexManager *mgr = &CTexManager::m_instance;
        TEXINFO *info = &texinfo[mgr->Index(id)];
        tw = 1 << ((info->tex0 >> 26) & 15);
        th = 1 << ((info->tex0 >> 30) & 15);
        x = info->px / tw;
        y = info->py / th;
        s32 t = mgr->Index(id);
        w = Pw(t) / tw;
        h = Ph(t) / th;
    }
};

extern "C" void func_002841B8(s32 *textures, sceVu0IVECTOR *colors, s32 *modes) {
    D_3FBF60 = (CKazeAModel *)getBuff(1, sizeof(CKazeAModel) * 3, NULL, NULL);
    for (s32 i = 0; i < 3; i++) {
        CKazeAModel *model = &D_3FBF60[i];
        s32 id = textures[i];
        model->m_texid = id;
        CTexManager *mgr = &CTexManager::m_instance;
        model->m_tex0 = texinfo[mgr->Index(id)].tex0;
        KazeEnv env;
        env.Load(id);
        f32 width = env.w;
        f32 height = env.h;
        f32 u0 = env.x + 0.0f;
        f32 v0 = env.y + 0.0f;
        model->m_uv[0][2] = 1.0f;
        model->m_uv[0][0] = u0;
        model->m_uv[0][1] = v0;
        f32 u1 = env.x + width;
        f32 v1 = env.y + 0.0f;
        model->m_uv[1][2] = 1.0f;
        model->m_uv[1][0] = u1;
        model->m_uv[1][1] = v1;
        f32 u2 = env.x + 0.0f;
        f32 v2 = env.y + height;
        model->m_uv[2][2] = 1.0f;
        model->m_uv[2][0] = u2;
        model->m_uv[2][1] = v2;
        f32 u3 = env.x + width;
        f32 v3 = env.y + height;
        model->m_uv[3][2] = 1.0f;
        model->m_uv[3][0] = u3;
        model->m_uv[3][1] = v3;
        model->m_point[0][0] = -0.5f;
        model->m_point[0][1] = -0.5f;
        model->m_point[0][2] = 0.0f;
        model->m_point[0][3] = 1.0f;
        model->m_point[1][0] = 0.5f;
        model->m_point[1][1] = -0.5f;
        model->m_point[1][2] = 0.0f;
        model->m_point[1][3] = 1.0f;
        model->m_point[2][0] = -0.5f;
        model->m_point[2][1] = 0.5f;
        model->m_point[2][2] = 0.0f;
        model->m_point[2][3] = 1.0f;
        model->m_point[3][0] = 0.5f;
        model->m_point[3][1] = 0.5f;
        model->m_point[3][2] = 0.0f;
        model->m_point[3][3] = 1.0f;
        for (s32 j = 0; j < 4; j++)
            D_3BC888[i][j] = colors[i][j];
        switch (modes[i]) {
        case 0: D_3BC870[i] = 0x48; break;
        case 1: D_3BC870[i] = 0x42; break;
        case 2: D_3BC870[i] = 0x44; break;
        }
    }
}

extern "C" void func_00284530(CGifPacket *pp, CKazeAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, D_3FBF58);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_00284848(CParticleKazeA *p, CParticleKazeA::CCommand *cmd) {
    f32 radius = cmd->m_radius * abFRand();
    f32 a = -M_PIf + abFRand() * M_TWOPIf;
    f32 x = _sin(a) * radius;
    f32 z = _cos(a) * radius;
    f32 y = cmd->m_offset;
    p->m_posi[0] = x;
    p->m_posi[1] = y;
    p->m_posi[2] = z;
    p->m_posi[3] = 0.0f;
    ee_add_xyzw(p->m_posi, cmd->m_posi, p->m_posi);
    f32 speed = -5.0f + abFRand() * -5.0f;
    p->m_speed[0] = 0.0f;
    p->m_speed[1] = speed;
    p->m_speed[2] = 0.0f;
    p->m_speed[3] = 0.0f;
    p->m_scale = 10.0f + abFRand() * 5.0f;
    p->m_rot = -M_PIf + abFRand() * M_TWOPIf;
    p->m_rot_speed = -0.05f + abFRand() * 0.1f;
}

extern "C" bool func_00284AB8(CParticleKazeA *p, CParticleKazeA::CCommand *cmd) {
    ee_add_xyzw(p->m_posi, p->m_posi, p->m_speed);
    p->m_rot += p->m_rot_speed;
    if (p->m_rot > M_PIf) {
        p->m_rot -= M_TWOPIf;
    } else if (p->m_rot < -M_PIf) {
        p->m_rot += M_TWOPIf;
    }
    if (p->m_posi[1] < cmd->m_posi[1] - cmd->m_height) {
        p->Delete();
    }
    return true;
}

extern "C" sceVu0FMATRIX camrev;
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_00284B48(CParticleKazeA *p, CParticleKazeA::CCommand *cmd, CKazeAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    if (p->m_posi[1] > cmd->m_posi[1] - 60.0f) {
        cmd->Fade(cmd->m_posi[1] - p->m_posi[1]);
    } else if (p->m_posi[1] < cmd->m_posi[1] - cmd->m_height + 60.0f) {
        cmd->Fade(p->m_posi[1] - (cmd->m_posi[1] - cmd->m_height));
    }
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = p->m_scale;
    model->Rotate(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_rot);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_copy_qword((f32 *)0x70000000, p->m_posi);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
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

extern "C" void func_002869B8(void *);

struct KazeSlots : ParticleStorage<CParticleKazeA> {
    KazeSlots() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002869B8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00285790(ParticleStorage<CParticleKazeA> *, s32);

struct KazeList {
    struct Node {
        KazeSlots work;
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

    void insert(iterator position, const KazeSlots &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const KazeSlots &x) {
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
                KazeSlots x;
                push_back(x);
                x.Free();
            }
            func_00285790(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

extern "C" CParticleKazeA *func_00285830(ParticleStorage<CParticleKazeA> *, CParticleKazeA *);

extern "C" void func_002869A8(OBJWORK *);

struct KazeWork {
    KazeList m_list;
    KazeList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    CParticleKazeA::CCommand cmd;
    sceVu0FMATRIX matrix;
    OBJWORK *owner;
    OBJWORK *klonoa;
    s16 type;
    struct {
        sceVu0FVECTOR min, max;
        s16 enabled, mode;
        sceVu0FVECTOR *transform;
        u8 unk28[0x18];
        void SetMatrix(sceVu0FMATRIX m) {
            transform = m;
            mode = 3;
        }
        void Enable() {
            enabled = 1;
        }
    } clip;

    void SetColor(s32 r, s32 g, s32 b, s32 a) {
        cmd.m_color[0] = r;
        cmd.m_color[1] = g;
        cmd.m_color[2] = b;
        cmd.m_color[3] = a;
    }

    CParticleKazeA *Reserve(CParticleKazeA *top) {
        CParticleKazeA *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_00285830(&m_cursor->work, top);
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

    CParticleKazeA *Reserve() {
        m_cursor = m_list.begin();
        KazeSlots::Cursor start = m_cursor->work.data;
        return Reserve(start);
    }

    static void SetPosition(OBJWORK *objw, f32 *pos) {
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
    }
    static void SetDrEff(OBJWORK *objw) {
        objw->dreff = func_002869A8;
        objw->drmiref = func_002869A8;
    }
    static void SetWork(OBJWORK *objw, KazeWork *work) {
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 51;
        objw->bun0 = 0;
    }
    static bool Create(OBJWORK *&objw, KazeWork *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (KazeWork *)getmem(sizeof(KazeWork));
        SetWork(objw, work);
        SetPosition(objw, pos);
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" void func_00285028(KazeWork *work, f32 *pos, f32 width, f32 height, s32 index) {
    work->klonoa = abGetKlonoa(0);
    ee_copy_qword(work->cmd.m_posi, pos);
    work->cmd.m_posi[1] += 60.0f;
    work->cmd.m_radius = width * 0.5f;
    work->cmd.m_height = height + 120.0f;
    sceVu0FVECTOR center;
    center[0] = pos[0];
    center[1] = pos[1] - height * 0.5f;
    center[2] = pos[2];
    center[3] = 1.0f;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = work->cmd.m_radius;
    (*(sceVu0FMATRIX *)0x70000080)[1][1] = work->cmd.m_height;
    (*(sceVu0FMATRIX *)0x70000080)[2][2] = work->cmd.m_radius;
    ee_translate_matrix(work->matrix, *(sceVu0FMATRIX *)0x70000080, center);
    u8 *color = D_3BC888[index];
    work->SetColor(color[0], color[1], color[2], color[3]);
    work->type = index;
    work->m_list.Reset(12, 25);
    work->clip.min[0] = -1.0f;
    work->clip.min[1] = -0.5f;
    work->clip.min[2] = -1.0f;
    work->clip.min[3] = 1.0f;
    work->clip.max[0] = 1.0f;
    work->clip.max[1] = 0.5f;
    work->clip.max[2] = 1.0f;
    work->clip.max[3] = 1.0f;
    work->clip.SetMatrix(work->matrix);
    work->clip.Enable();
    CParticleKazeA *p = work->Reserve();
    while (p) {
        work->cmd.m_offset = abFRand(0.0f, work->cmd.m_height);
        func_00284848(p, &work->cmd);
        CParticleKazeA *next = work->Reserve(p);
        if (!next) {
            break;
        }
        p = next;
    }
}

extern "C" s32 func_00285B18(KazeWork *, OBJWORK *);

extern "C" void func_00285910(KazeWork *, OBJWORK *);

extern "C" void func_00285508(KazeWork *work, OBJWORK *objw) {
    if (abRand() % 256 < 128) {
        CParticleKazeA *p = work->Reserve();
        if (p) {
            work->cmd.m_offset = 0.0f;
            func_00284848(p, &work->cmd);
        }
    }
    func_00285910(work, objw);
}

extern "C" void func_002855D8(KazeWork *work, OBJWORK *objw) {
    D_3FBF58 = D_3BC870[work->type];
    D_3FBF64 = &D_3FBF60[work->type];
    func_00285B18(work, objw);
}

extern "C" void func_00285610(sceVu0FVECTOR pos, f32 width, f32 height) {
    OBJWORK *objw;
    KazeWork *work;
    pos[3] = 1.0f;
    if (height < 0.0f) {
        height = -height;
    }
    for (s32 i = 0; i < 3; i++) {
        if (KazeWork::Create(objw, work, pos)) {
            KazeWork::SetDrEff(objw);
            func_00285028(work, pos, width, height, i);
        }
    }
}

extern "C" bool func_00286988(OBJWORK **, KazeWork **, OBJWORK **);

extern "C" void func_00285750(OBJWORK *owner) {
    OBJWORK *objw;
    KazeWork *work;
    if (func_00286988(&objw, &work, &owner) && objw)
        objw->bun0 = 2;
}

extern "C" void func_00285790(ParticleStorage<CParticleKazeA> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleKazeA *func_00285830(ParticleStorage<CParticleKazeA> *pool, CParticleKazeA *top) {
    ParticleStorage<CParticleKazeA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleKazeA *addr = p;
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
CParticleKazeA *CObjwork<CParticleKazeA>::Next(CParticleKazeA *top) {
    return ((ParticlePool<CParticleKazeA> *)this)->Next(top);
}

#include "abe/ab_particle_draw.h"

struct KazeADraw {
    typedef CParticleKazeA Particle;
    typedef CKazeAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBF64; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00284530(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00284B48(p, (CParticleKazeA::CCommand *)cmd, model, pp);
    }
};

typedef ParticleUpdate<KazeADraw, CParticleKazeA::CCommand> KazeAUpdate;

extern "C" void func_00285910(KazeWork *work, OBJWORK *objw) {
    KazeAUpdate *update = (KazeAUpdate *)work;
    for (CParticleKazeA *p = update->Begin(); p; p = update->Next(p)) {
        func_00284AB8(p, &update->cmd);
    }
}

template <>
void CObjwork<CParticleKazeA>::CopyToSPAD(void *addr, CObjwork<CParticleKazeA> *dst) {
    ((ParticlePool<CParticleKazeA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleKazeA> *)dst);
}

extern "C" s32 func_00285B18(KazeWork *work, OBJWORK *objw) {
    ParticleDraw<KazeADraw, 9, 11, 0x700002C0, 0x700002E0, 0x1470, 0x640> draw;
    return draw.Draw(work, objw);
}

extern "C" bool func_002868F8(OBJWORK **objw, KazeWork **work, OBJWORK **owner, s32 *next) {
    while ((*objw = OkGetOBJWORKD(6, 51, *next, next))) {
        *work = (KazeWork *)(*objw)->work;
        if ((*work)->owner == *owner) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

extern "C" bool func_00286988(OBJWORK **objw, KazeWork **work, OBJWORK **owner) {
    s32 index = 0;
    return func_002868F8(objw, work, owner, &index);
}

extern "C" void func_002869A8(OBJWORK *objw) {
    func_002855D8((KazeWork *)objw->work, objw);
}

extern "C" void func_002869B8(void *data) {
    freemem(data);
}

extern "C" void func_002869C0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00286A60(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00286A80(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
