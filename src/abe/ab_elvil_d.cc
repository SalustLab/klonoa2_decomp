#include "abe/ab_particle_reserve.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_packet.h"
#include "abe/ab_worklist.h"
#include "abe/ab_objwork.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "okanoyo/okio.h"
}

class CParticleElvilD : public CObject {
    friend struct ElvilDDraw;
    static CLightningModel *ptclModelData;

    CLightningModel::CParam m_param;
    s16 m_life;
    f32 m_rot;

public:
    struct CCommand {
        u8 unk00[0x10];
        sceVu0FMATRIX m_vsm;
        sceVu0FMATRIX m_matrix;
        u8 unk90[0x60];
        sceVu0FVECTOR m_posi;
        sceVu0FVECTOR m_dir;
        sceVu0IVECTOR m_color;
        f32 m_len;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    s32 Update(CCommand *cmd);
    bool Draw(CCommand *cmd, CLightningModel *model, CGifPacket *pp);
    void Shake(s32 count, f32 scale);
};

CLightningModel *CParticleElvilD::ptclModelData = NULL;

void CParticleElvilD::Initialize() {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(18);
}

extern "C" void func_0025AD68(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleElvilD::Init(CCommand *cmd) {
    m_life = abRand() % 40U;
    m_rot = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_width[0] = 0.0f;
    m_param.m_scale = cmd->m_len;
    m_param.m_rotx = 0.0f;
    m_param.m_end = m_param.m_begin = 4;
    m_param.m_width[2] = m_param.m_width[1] = 5.0f + abFRand() * 25.0f;
}

inline void CParticleElvilD::Shake(s32 count, f32 scale) {
    m_param.m_puru[0][0] = 0.0f;
    m_param.m_puru[0][1] = 0.0f;
    m_param.m_puru[0][2] = 0.0f;
    sceVu0FVECTOR *p = &m_param.m_puru[1];
    for (s32 i = 1; i <= count; i++, p++) {
        f32 x = abFRand() - 0.5f;
        f32 y = abFRand() - 0.5f;
        f32 z = abFRand() - 0.5f;
        (*p)[0] = x;
        (*p)[1] = y;
        (*p)[2] = z;
        (*p)[3] = 0.0f;
        ee_scale_xyzw(*p, *p, scale);
    }
    (*p)[0] = 0.0f;
    (*p)[1] = 0.0f;
    (*p)[2] = 0.0f;
    (*p)[3] = 0.0f;
}

inline s32 CParticleElvilD::Update(CCommand *cmd) {
    if (--m_life <= 0) {
        Delete();
    }
    m_rot += 0.1f;
    if (m_rot > M_PIf) {
        m_rot -= M_TWOPIf;
    }
    m_param.m_puru[0][3] = 0.0f;
    Shake(15, 0.8f);
    return 1;
}

extern "C" s32 func_0025B178(CParticleElvilD *particle, CParticleElvilD::CCommand *cmd) {
    return particle->Update(cmd);
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);

static inline void ElvilAlign(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 *normal) {
    sceVu0FMATRIX facing;
    sceVu0FVECTOR *rows = facing;
    sceVu0FVECTOR basis[3];
    sceVu0FVECTOR *axes = basis;
    ee_normalize_vf2(basis[2], normal);
    basis[1][0] = 0.0f;
    axes[1][1] = 0.9999f;
    axes[1][2] = 0.001f;
    func_00243508(basis[0], basis[1], basis[2]);
    ee_normalize_vf2(basis[0], basis[0]);
    func_00243508(basis[1], basis[2], basis[0]);
    f32 *up = basis[1];
    ee_unit_matrix(facing);
    ee_copy_basis_rows(rows, basis[0], up, basis[2]);
    facing[2][3] = 0.0f;
    facing[1][3] = 0.0f;
    facing[0][3] = 0.0f;
    ee_mul_matrix(dst, facing, src);
}

static inline void ElvilRotateZ(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 cs = _cos(angle);
    ee_rotation_z(rot, cs, -sn, sn);
    ee_mul_matrix(dst, rot, src);
}

extern "C" bool func_002A7048(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                               sceVu0IVECTOR, sceVu0FMATRIX);

inline bool CParticleElvilD::Draw(CCommand *cmd, CLightningModel *model, CGifPacket *pp) {
    sceVu0FVECTOR *scale = cmd->m_matrix;
    ee_unit_matrix(scale);
    cmd->m_matrix[0][0] = cmd->m_matrix[1][1] = m_param.m_scale;
    sceVu0FVECTOR *rotation = cmd->m_matrix;
    ElvilRotateZ(rotation, scale, m_rot);
    sceVu0FVECTOR *aligned = cmd->m_matrix;
    ElvilAlign(aligned, rotation, cmd->m_dir);
    sceVu0FVECTOR *world = cmd->m_matrix;
    ee_translate_matrix(world, aligned, cmd->m_posi);
    sceVu0FVECTOR *view = cmd->m_matrix;
    ee_mul_matrix(view, GameGbl.wvm, world);
    return func_002A7048(model, pp, &m_param, cmd->m_color, cmd->m_vsm);
}

extern "C" bool func_0025B2F0(CParticleElvilD *particle, CParticleElvilD::CCommand *cmd,
                               CLightningModel *model, CGifPacket *pp) {
    return particle->Draw(cmd, model, pp);
}

extern "C" void func_0025CBC0(void *);

struct ElvilDWork {
    struct Cursor {
        CParticleElvilD *ptr;
        Cursor() {}
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor operator=(CParticleElvilD *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    u8 unk0C[4];

    ElvilDWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0025CBC0(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_0025BB20(ElvilDWork *, s32);

struct ElvilDList {
    struct Node {
        ElvilDWork work;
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

    void insert(iterator position, const ElvilDWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ElvilDWork &x) {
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
                ElvilDWork x;
                push_back(x);
                x.Free();
            }
            func_0025BB20(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjElvilD {
    ElvilDList m_list;
    ElvilDList::iterator m_cursor;
    u8 unk28[8];
    CParticleElvilD::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    sceVu0IVECTOR m_color0;
    sceVu0IVECTOR m_color1;
    s16 m_create;
    s16 m_life;
};

extern "C" void func_0025B6A8(CObjElvilD *work, sceVu0FVECTOR posi, sceVu0FVECTOR end,
                              f32 len, s32 create, sceVu0IVECTOR color0, sceVu0IVECTOR color1) {
    ee_copy_qword(work->m_cmd.m_posi, posi);
    ee_sub_xyzw(work->m_cmd.m_dir, end, posi);
    work->m_cmd.m_len = len;
    work->m_cmd.m_color[3] = 64;
    work->m_create = create;
    work->m_life = 40;
    ee_copy_qword(work->m_color0, color0);
    ee_copy_qword(work->m_color1, color1);
    work->m_list.Reset(12, 3);
    work->m_clip.Disable();
}

extern "C" CParticleElvilD *func_0025BC08(ParticleStorage<CParticleElvilD> *, CParticleElvilD *);

template <>
CParticleElvilD *CObjwork<CParticleElvilD>::Next(CParticleElvilD *top);

struct ElvilDDraw {
    typedef CParticleElvilD Particle;
    typedef CLightningModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0025AD68(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0025B2F0(p, (CParticleElvilD::CCommand *)cmd, model, pp);
    }
};

typedef ParticleReserve<CParticleElvilD, ParticleStorage<CParticleElvilD>, func_0025BC08> ElvilDEmission;
typedef ParticleUpdate<ElvilDDraw, CParticleElvilD::CCommand> ElvilDUpdate;

extern "C" void func_0025B900(CObjElvilD *work, OBJWORK *objw) {
    work->m_cmd.m_len += 3.5f;
    if (abRand() % 256 < work->m_create) {
        CParticleElvilD *p = ((ElvilDEmission *)work)->Reserve();
        if (p) {
            p->Init(&work->m_cmd);
            if (--work->m_life < 0 && objw) {
                objw->bun0 = 2;
            }
        }
    }
    ElvilDUpdate *update = (ElvilDUpdate *)work;
    for (CParticleElvilD *p = update->Begin(); p; p = update->Next(p)) {
        func_0025B178(p, &update->cmd);
    }
}

extern "C" s32 func_0025BDE8(CObjElvilD *, OBJWORK *);

extern "C" void func_0025BAE8(void *ptr, OBJWORK *objw) {
    CObjElvilD *work = (CObjElvilD *)ptr;
    ee_copy_matrix(work->m_cmd.m_vsm, GameGbl.vsm);
    func_0025BDE8(work, objw);
}

#include "abe/ab_particle_draw.h"

// The retail Reset constructs 2 and 17 vectors in a 0x170-byte slot.
// This view of CParticleElvilD gives the two CParam arrays constructors.
struct ElvilDSlot : CObject {
    struct Point {
        sceVu0FVECTOR v;
        Point() {}
    };
    struct Param {
        Point posi[2];
        Point puru[17];
        f32 width[3], rotx, scale;
        s8 begin, end;
    } param;
    s16 life;
    f32 dscale;
};

extern "C" void func_0025BB20(ElvilDWork *pool, s32 n) {
    ((ParticleStorage<ElvilDSlot> *)pool)->Reset(n);
}

extern "C" CParticleElvilD *func_0025BC08(ParticleStorage<CParticleElvilD> *pool, CParticleElvilD *top) {
    ParticleStorage<CParticleElvilD>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleElvilD *addr = p;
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
CParticleElvilD *CObjwork<CParticleElvilD>::Next(CParticleElvilD *top) {
    return ((ParticlePool<CParticleElvilD> *)this)->Next(top);
}

template <>
void CObjwork<CParticleElvilD>::CopyToSPAD(void *addr, CObjwork<CParticleElvilD> *dst) {
    ((ParticlePool<CParticleElvilD> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleElvilD> *)dst);
}

extern "C" s32 func_0025BDE8(CObjElvilD *work, OBJWORK *objw) {
    ParticleDraw<ElvilDDraw, 19, 19, 0x700003E0, 0x70000400, 0x1370, 0x450> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0025CBC0(void *ptr) {
    freemem(ptr);
}

extern "C" void func_0025CBC8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0025CC68(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0025CC88(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0025CC90(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
