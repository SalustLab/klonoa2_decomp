#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "abe/ab_sound.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
}

class CParticleLightningA : public CObject {
    friend struct LightningADraw;
    static CLightningModel *ptclModelData;

    struct Vector {
        union {
            sceVu0FVECTOR v;
            struct { f32 x, y, z, w; } pos;
        };
        Vector() {}
    };

public:
    Vector m_posi[2];
    Vector m_puru[17];
    sceVu0FVECTOR *m_points;
    f32 m_width[2];
    f32 m_rotx;
    f32 m_scale;
    s8 m_begin, m_end;
    u8 unk156[0xA];
    f32 m_power;
    s16 m_life;

    // The first and last offsets stay zero. Jitter the 15 points between them.
    void Jitter(f32 power) {
        Vector *end = m_puru + 17;
        s32 i = -16;
        Vector *p = &end[i];
        for (; i < -1; i++, p++) {
            f32 x = abFRand() - 0.5f;
            f32 y = abFRand() - 0.5f;
            f32 z = abFRand() - 0.5f;
            SETVEC(p->v, x, y, z, 0.0f);
            ee_scale_xyzw(p->v, p->v, power);
        }
        SETVEC(p->v, 0, 0, 0, 0);
    }

    void SetOffsets() {
        m_puru[0].v[3] = 0.0f;
        f32 power = m_power;
        m_puru[0].v[0] = 0.0f;
        m_puru[0].v[1] = 0.0f;
        m_puru[0].v[2] = 0.0f;
        Jitter(power);
    }

    static void Initialize(s32 texid);
    void Se(f32 volume);
} __attribute__((aligned(16)));

extern "C" void func_002948F8(void *);

struct LightningWork : ParticleStorage<CParticleLightningA> {
    LightningWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_002948F8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_002935B0(LightningWork *, s32);

struct LightningList {
    struct Node {
        LightningWork work;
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
        bool operator!=(const iterator &it) { return ptr != it.ptr; }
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

    void insert(iterator position, const LightningWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const LightningWork &x) {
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
                LightningWork x;
                push_back(x);
                x.Free();
            }
            func_002935B0(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct LightningCommand {
    u8 unk00[0x10];
    sceVu0FMATRIX vsm;
    sceVu0FMATRIX view;
    u8 unk90[0x60];
    sceVu0IVECTOR color;
    sceVu0FMATRIX wvm;
};

class CObjLightningA {
public:
    LightningList list;
    LightningList::iterator current;
    s32 count;
    LightningCommand cmd;
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } clip;
    s16 minTime, maxTime, timer;

    static CObjLightningA *m_instance;
    static OBJWORK *m_objw;
    static void Initialize();
    CParticleLightningA *Create(f32 *pos0, f32 *pos1, f32 width, f32 scale);
    static bool Create(OBJWORK *&objw, CObjLightningA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjLightningA *)getmem(sizeof(CObjLightningA));
        objw->stat0 = 6;
        objw->stat1 = 46;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjLightningA *CObjLightningA::m_instance = NULL;
OBJWORK *CObjLightningA::m_objw = NULL;

CLightningModel *CParticleLightningA::ptclModelData = NULL;

void CParticleLightningA::Initialize(s32 texid) {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(texid);
}

extern "C" void func_00291EE8(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

extern "C" void func_00292200(CParticleLightningA *p, LightningCommand *, f32 *start, f32 *end) {
    p->m_power = 0.8f;
    p->m_points = NULL;
    p->m_scale = 0.0f;
    p->m_rotx = 0.0f;
    p->m_life = 176;
    p->m_begin = 8;
    p->m_end = -7;
    p->m_width[0] = 25.0f;
    p->m_width[1] = 12.5f;

    const u128 *origin = (const u128 *)start;
    ee_copy_qword(p->m_posi[0].v, origin);
    ee_copy_vector_qword(p->m_posi[1].v, end);
    SETVEC(p->m_puru[0].v, 0, 0, 0, 0);
    p->Jitter(0.8f);
    p->Se(1.0f);
    CSound::On((s32)0x84A08000, end, 0);
}

extern "C" void func_002923D0(CParticleLightningA *p, LightningCommand *, sceVu0FVECTOR *points,
                              s32 count, f32 width, f32 power) {
    p->m_points = points;
    p->m_power = power;
    p->m_scale = -100.0f + abFRand() * 200.0f;
    p->m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    p->m_begin = 8;
    p->m_end = count - 9;
    p->m_puru[0].v[3] = 0.0f;
    p->m_width[0] = width;
    p->m_width[1] = width;
    p->m_puru[0].v[0] = 0.0f;
    p->m_puru[0].v[1] = 0.0f;
    p->m_puru[0].v[2] = 0.0f;
    p->Jitter(p->m_power);
}

extern "C" void func_002925C8(CParticleLightningA *p, LightningCommand *) {
    f32 rot = -GameGbl.cam.ang[1] + (-0.25f + abFRand() * 0.5f);
    f32 dist;
    if (abRand() % 256 < 96) {
        dist = 6000.0f + abFRand() * 34000.0f * 0.15f;
    } else {
        dist = 40000.0f - abFRand() * 34000.0f * 0.15f;
    }
    f32 x = _sin(rot) * dist;
    f32 z = _cos(rot) * dist;
    SETVEC(p->m_posi[0].v, x, -3000.0f, z, 1.0f);
    ee_add_xyzw(p->m_posi[0].v, p->m_posi[0].v, GameGbl.cam.posi);
    p->m_posi[0].v[3] = 1.0f;
    ee_copy_vector_qword(p->m_posi[1].v, p->m_posi[0].v);
    p->m_posi[1].pos.x = p->m_posi[1].pos.x + (abFRand() - 0.5f) * 2280.0f;
    p->m_posi[1].pos.y = 800.0f;
    p->m_posi[1].pos.z = p->m_posi[1].pos.z + (abFRand() - 0.5f) * 2280.0f;
    p->m_life = 128;
    p->m_power = 0.8f;
    p->m_points = NULL;
    p->m_scale = -100.0f + abFRand() * 200.0f;
    p->m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    p->m_begin = 8;
    p->m_end = -8;
    p->m_width[1] = p->m_width[0] = 25.0f + abFRand() * 50.0f;
    SETVEC(p->m_puru[0].v, 0, 0, 0, 0);
    p->Jitter(p->m_power);
    p->Se((1.0f - dist / 80000.0f) * 0.7f);
}

extern "C" void func_002949C0(CSound *sound, f32 volume);

void CParticleLightningA::Se(f32 volume) {
    CSound sound;
    if (abRand() & 1) {
        sound.KeyOn(0x001F41F40EA08400L);
    } else {
        sound.KeyOn(0x0019012C0EA08401L);
    }
    func_002949C0(&sound, volume);
}

extern "C" s32 func_00292B38(CParticleLightningA *p, LightningCommand *) {
    if (!p->m_points) {
        p->m_life -= 4;
        if (p->m_life < 4) {
            p->Delete();
        }
        if (p->m_end < 7) {
            p->m_end++;
        } else {
            p->m_end = 8;
        }
    } else {
        p->SetOffsets();
    }
    return 1;
}

extern "C" s32 func_002A6C10(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                              sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FMATRIX);
extern "C" bool func_002A7048(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                              sceVu0IVECTOR, sceVu0FMATRIX);
extern "C" void abScreenFlush(CGifPacket *pp, s32 *color);

extern "C" bool func_00292CB8(CParticleLightningA *p, LightningCommand *cmd, CLightningModel *model, CGifPacket *pp) {
    if (!p->m_points) {
        cmd->color[3] = p->m_life;
        if (func_002A6C10(model, pp, (CLightningModel::CParam *)p->m_posi,
                          cmd->color, cmd->vsm, cmd->wvm)) {
            f32 distance;
            {
                sceVu0FVECTOR square;
                ee_sub_xyzw((f32 *)SPR_MEM, p->m_posi[0].v, GameGbl.cam.posi);
                f32 *delta = (f32 *)SPR_MEM;
                ee_mul_xyzw(square, delta, delta);
                distance = _sqrt(square[0] + square[1] + square[2]);
            }
            if (distance < 40000.0f) {
                sceVu0IVECTOR color;
                s32 alpha = (s32)((40000.0f - distance) / 34000.0f * 128.0f);
                color[0] = 160;
                color[1] = 160;
                color[2] = 128;
                color[3] = cmd->color[3] * alpha >> 7;
                abScreenFlush(pp, color);
                return true;
            }
        }
    } else {
        cmd->color[3] = 128;
        ee_copy_matrix(cmd->view, GameGbl.wvm);
        return func_002A7048(model, pp, (CLightningModel::CParam *)p->m_posi, cmd->color, cmd->vsm);
    }
    return false;
}

void CObjLightningA::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002938C0(CObjLightningA *work, OBJWORK *objw);

extern "C" void func_002948E8(OBJWORK *objw);
extern "C" void func_00292E38(CObjLightningA *work, OBJWORK *objw, s32 min, s32 max) {
    CObjLightningA::m_objw = objw;
    CObjLightningA::m_instance = work;
    work->minTime = min;
    work->maxTime = max;
    work->timer = min;
    work->list.Reset(12, 3);
    work->clip.Disable();
}

extern "C" CParticleLightningA *Search__t8CObjwork1Z19CParticleLightningAP19CParticleLightningA(LightningWork *, CParticleLightningA *);

static inline CParticleLightningA *ReserveParticle(CObjLightningA *work, CParticleLightningA *top) {
    CParticleLightningA *p = NULL;
    bool active = work->current != work->list.end();
    if (active) {
        do {
            p = Search__t8CObjwork1Z19CParticleLightningAP19CParticleLightningA(&work->current->work, top);
            if (p) break;
            work->current++;
            if (work->current.ptr == work->list.end().ptr) break;
            top = work->current->work.data;
        } while (work->current != work->list.end());
    }
    return p;
}

extern "C" CParticleLightningA *func_00293050(CObjLightningA *work, f32 *pos0, f32 *pos1) {
    work->current = work->list.begin();
    CParticleLightningA *p = ReserveParticle(work, LightningWork::Cursor(work->current->work.data));
    if (p) {
        func_00292200(p, &work->cmd, pos0, pos1);
    }
    return p;
}

CParticleLightningA *CObjLightningA::Create(f32 *pos0, f32 *pos1, f32 width, f32 scale) {
    current = list.begin();
    CParticleLightningA *p = ReserveParticle(this, LightningWork::Cursor(current->work.data));
    if (p) {
        // In stream mode the second position argument carries the point count.
        func_002923D0(p, &cmd, (sceVu0FVECTOR *)pos0, (s32)pos1, width, scale);
    }
    return p;
}

template <>
CParticleLightningA *CObjwork<CParticleLightningA>::Next(CParticleLightningA *);

static inline CParticleLightningA *NextParticle(CObjLightningA *work, CParticleLightningA *top) {
    CParticleLightningA *p = NULL;
    while (work->current != work->list.end()) {
        p = ((CObjwork<CParticleLightningA> *)&work->current->work)->Next(top);
        if (p) break;
        work->current++;
        top = LightningWork::Cursor(LightningWork::Cursor(work->current->work.data).ptr - 1);
    }
    return p;
}

static inline CParticleLightningA *FirstParticle(CObjLightningA *work) {
    work->count = 0;
    work->current = work->list.begin();
    return NextParticle(work, LightningWork::Cursor(LightningWork::Cursor(work->current->work.data).ptr - 1));
}

extern "C" s32 hr_pt_check();

extern "C" void func_002931F0(CObjLightningA *work, OBJWORK *) {
    for (CParticleLightningA *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        func_00292B38(p, &work->cmd);
    }
    if (!hr_pt_check() && work->timer > 0 && --work->timer == 0) {
        work->timer = work->minTime + (work->maxTime - work->minTime) * (abRand() % 256) / 256;
        work->current = work->list.begin();
        CParticleLightningA *p = ReserveParticle(work, LightningWork::Cursor(work->current->work.data));
        if (p) {
            func_002925C8(p, &work->cmd);
        }
    }
}

extern "C" void func_002933F8(CObjLightningA *work, OBJWORK *objw) {
    CObjLightningA::m_objw = NULL;
    CObjLightningA::m_instance = NULL;
    func_002938C0(work, objw);
}

extern "C" s32 func_00293B08(CObjLightningA *, OBJWORK *);

extern "C" void func_00293408(CObjLightningA *work, OBJWORK *objw) {
    ee_copy_matrix(work->cmd.wvm, GameGbl.wvm);
    ee_copy_matrix(work->cmd.vsm, GameGbl.vsm);
    func_00293B08(work, objw);
}

namespace AbFunc {
void abSetLightningA(s32 min, s32 max) {
    OBJWORK *objw;
    CObjLightningA *work;
    if (!CObjLightningA::m_instance && CObjLightningA::Create(objw, work)) {
        objw->dreff = func_002948E8;
        objw->drmiref = func_002948E8;
        func_00292E38(work, objw, min, max);
    }
}
}

extern "C" void func_00293528() {
    if (CObjLightningA::m_objw) {
        CObjLightningA::m_objw->bun0 = 2;
    }
}

extern "C" CParticleLightningA *abSetLightningB(f32 *pos0, f32 *pos1, f32 width, f32 scale) {
    AbFunc::abSetLightningA(-1, -1);
    return CObjLightningA::m_instance->Create(pos0, pos1, width, scale);
}

extern "C" void abDeleteLightningB(void *eff) {
    ((CParticleLightningA *)eff)->Delete();
}

extern "C" void func_002935B0(LightningWork *pool, s32 n) {
    pool->Reset(n);
}

// Demo 0x00255F90 gives the EE GCC symbol and the top argument in a1.
extern "C" CParticleLightningA *Search__t8CObjwork1Z19CParticleLightningAP19CParticleLightningA(LightningWork *pool, CParticleLightningA *top) {
    ParticleStorage<CParticleLightningA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleLightningA *addr = p;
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

template <>
CParticleLightningA *CObjwork<CParticleLightningA>::Next(CParticleLightningA *top) {
    return ((ParticlePool<CParticleLightningA> *)this)->Next(top);
}

extern "C" void func_00293778(void *node) {
    freemem(node);
}

extern "C" void func_00293780(CObjLightningA *work) {
    ClearWork<func_002948F8, func_00293778>((WorkList *)work);
}

extern "C" void func_00293858(CObjLightningA *work) {
    freemem(work);
}

extern "C" void func_00293860(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_00293868(OBJWORK *objw) {
    if (objw) {
        CObjLightningA *work = (CObjLightningA *)objw->work;
        func_00293780(work);
        func_00293858(work);
        abEraseObjwork(objw);
    }
}

extern "C" void func_002938C0(CObjLightningA *work, OBJWORK *objw) {
    s32 count = 0;
    for (CParticleLightningA *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        count += func_00292B38(p, &work->cmd);
    }
    if (!count) {
        func_00293868(objw);
    }
}

template <>
void CObjwork<CParticleLightningA>::CopyToSPAD(void *addr, CObjwork<CParticleLightningA> *dst) {
    ((ParticlePool<CParticleLightningA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleLightningA> *)dst);
}

#include "abe/ab_particle_draw.h"

struct LightningADraw {
    typedef CParticleLightningA Particle;
    typedef CLightningModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00291EE8(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00292CB8(p, (LightningCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00293B08(CObjLightningA *work, OBJWORK *objw) {
    ParticleDraw<LightningADraw, 20, 19, 0x700003F0, 0x70000410, 0x1730, 0x450> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_002948E8(OBJWORK *objw) {
    func_00293408((CObjLightningA *)objw->work, objw);
}

extern "C" void func_002948F8(void *data) {
    freemem(data);
}

extern "C" void func_00294900(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002949A0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002949C0(CSound *sound, f32 volume) {
    hSeSetObjVol(sound->m_obj, volume);
}

extern "C" void func_002949C8(s64 split, f32 *parent, s32 reserve) {
    hSeKeyOn(split, parent, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002949D0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
