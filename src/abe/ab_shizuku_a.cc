#include "abe/ab_particle_reserve.h"
#include "abe/ab_sound.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_update.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
#include "abe/ab_access.h"
#include "nakano/k_math.h"
}

extern "C" sceVu0FMATRIX camrev;

struct ShizukuCommand {
    u8 unk[0x10];
    sceVu0IVECTOR m_color;
};

struct CShizukuAModel {
    u8 unk[0x10];
    sceVu0FVECTOR m_point[4];
    sceVu0IVECTOR m_uv[4];
    unsigned long m_tex0;
    u8 unk98[8];
    s16 m_texid;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

class CParticleShizukuA : public CObject {
public:
    CParticleShizukuA() {}
    s16 m_life;
    s32 m_time;
    sceVu0FVECTOR m_pos;
} __attribute__((aligned(16)));

extern "C" void func_002BB978(CGifPacket *pp, CShizukuAModel *model) {
    pp->Add(SCE_GS_ALPHA_2, 0x44);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct ShizukuSpawn {
    u8 unk[0x1C];
    s32 m_life;
    sceVu0FVECTOR m_pos;
};

extern "C" void func_002BBC90(CParticleShizukuA *drop, ShizukuSpawn *spawn) {
    ee_copy_qword(drop->m_pos, spawn->m_pos);
    drop->m_time = 0;
    s32 life = spawn->m_life / 2;
    drop->m_life = life + abRand() % life;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" bool func_002BC268(CParticleShizukuA *p, ShizukuCommand *cmd, CShizukuAModel *model, CGifPacket *pp) {
    ee_copy_qword((s32 *)0x70000040, cmd->m_color);
    ((s32 *)0x70000040)[3] = p->m_life;
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70000080;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70000080)[1][1] = (*(sceVu0FMATRIX *)0x70000080)[2][2] = 20.0f;
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, camrev, *(sceVu0FMATRIX *)0x70000080);
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, p->m_pos);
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

extern "C" void func_0029DD60(void *);

struct ShizukuWork : ParticleStorage<CParticleShizukuA> {
    ShizukuWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_0029DD60(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

// 0x002BC85C calls CObjwork<CParticleShizukuA>::Reset at 0x002BF490.
// Use its EE GCC linkage until the shared CObjwork declares Reset.
extern "C" void Reset__t8CObjwork1Z17CParticleShizukuAi(ShizukuWork *, s32);

struct ShizukuList {
    struct Node {
        ShizukuWork work;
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

    void insert(iterator position, const ShizukuWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ShizukuWork &x) {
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
                ShizukuWork x;
                push_back(x);
                x.Free();
            }
            Reset__t8CObjwork1Z17CParticleShizukuAi(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

class CObjShizukuA {
    static CObjShizukuA *m_instance;

public:
    ShizukuList m_list;
    ShizukuList::iterator m_current;
    s32 m_count;
    u8 pad[4];
    ShizukuCommand m_command;
    u8 unk50[0x20];
    struct {
        u8 unk00[0x20];
        s16 enabled;
        u8 pad22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    s16 m_timer;
    u8 unkB2[0xE];

    static void Initialize();
    void Init();
    static CObjShizukuA *Instance();
    static bool Create(OBJWORK *&objw, CObjShizukuA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjShizukuA *)getmem(sizeof(CObjShizukuA));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 58;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjShizukuA *CObjShizukuA::m_instance;

void CObjShizukuA::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002BC898(CObjShizukuA *, sceVu0FVECTOR);
extern "C" void func_002BF5C0(CObjShizukuA *, OBJWORK *);

extern "C" void func_002BC940(CObjShizukuA *work, OBJWORK *objw) {
    if (--work->m_timer < 0) {
        work->m_timer = abRand() % 90 + 30;
        s32 type = abRand() % 256;
        sceVu0FVECTOR pos;
        if (type < 12) {
            ee_copy_qword(pos, abGetKlonoa(0)->posi);
            pos[1] = GameGbl.cam.posi[1] + (-300.0f);
            pos[3] = 1.0f;
        } else {
            sceVu0FVECTOR delta, square;
            f32 *dir = delta;
            ee_sub_xyzw(dir, abGetKlonoa(0)->posi, GameGbl.cam.posi);
            delta[1] = 0.0f;
            ee_mul_xyzw(square, dir, dir);
            f32 distance = _sqrt(square[0] + square[1] + square[2]);
            if (type < 100) {
                distance *= abFRand() * (1.1f - 0.9f) + 0.9f;
            } else {
                distance *= abFRand() * 1.5f + 0.5f;
            }
            f32 angle = -GameGbl.cam.ang[1] + (abFRand() * 0.94247764f + (-0.47123882f));
            f32 x = distance * _sin(angle);
            f32 z = distance * _cos(angle);
            pos[0] = x;
            pos[1] = -300.0f;
            pos[2] = z;
            pos[3] = 0.0f;
            ee_add_xyzw(pos, pos, GameGbl.cam.posi);
        }
        func_002BC898(work, pos);
    }
    func_002BF5C0(work, objw);
}

template <class T>
struct CObjectManager {
    static void DrEff(OBJWORK *objw);
};

template void CObjwork<CParticleShizukuA>::CopyToSPAD(void *, CObjwork<CParticleShizukuA> *);
template CParticleShizukuA *CObjwork<CParticleShizukuA>::Next(CParticleShizukuA *);

extern "C" s32 func_002BE6B0(CObjShizukuA *work, OBJWORK *objw);

template <> void CObjectManager<CObjShizukuA>::DrEff(OBJWORK *objw) {
    func_002BE6B0((CObjShizukuA *)objw->work, objw);
}

CObjShizukuA *CObjShizukuA::Instance() {
    OBJWORK *objw;

    if (m_instance) {
        return m_instance;
    } else {
        if (Create(objw, m_instance)) {
            objw->dreff = CObjectManager<CObjShizukuA>::DrEff;
            objw->drmiref = CObjectManager<CObjShizukuA>::DrEff;
            m_instance->Init();
        } else {
            return NULL;
        }
    }
    return m_instance;
}

void CObjShizukuA::Init() {
    m_command.m_color[0] = 128;
    m_command.m_color[1] = 128;
    m_command.m_color[2] = 128;
    m_command.m_color[3] = 64;
    m_timer = 0;
    m_list.Reset(12, 25);
    m_clip.Disable();
}

typedef ParticleSlot<0x30> Particle30;
typedef ParticleSlot<0x70> Particle70;

extern "C" void func_002BCBE8(sceVu0FVECTOR posi) {
    CObjShizukuA *work = CObjShizukuA::Instance();
    if (work) {
        func_002BC898(work, posi);
    }
}

extern "C" void func_002BCC28(ParticleStorage<Particle30> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" Particle30 *func_002BCCD0(ParticleStorage<Particle30> *pool, Particle30 *top) {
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

extern "C" void func_002BCD60(ParticlePool<Particle30> *work, void *addr, ParticlePool<Particle30> *dst) {
    work->CopyToSPAD(addr, dst);
}

extern "C" Particle30 *func_002BCE60(ParticlePool<Particle30> *work, Particle30 *top) {
    return work->Next(top);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002BCEB0(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" Particle70 *func_002BE528(ParticlePool<Particle70> *work, Particle70 *top) {
    return work->Next(top);
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern "C" void func_002BE440(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002BE448(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002BE450(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern CShizukuAModel *D_3FBFFC;
ParticleSlot<0x20> *func_0029DBD8(ParticlePool<ParticleSlot<0x20> > *, ParticleSlot<0x20> *);
}

struct ShizukuADraw {
    typedef CParticleShizukuA Particle;
    typedef CShizukuAModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return D_3FBFFC; }
    static Particle *Next(Pool *p, Particle *top) {
        return (Particle *)func_0029DBD8((ParticlePool<ParticleSlot<0x20> > *)p, (ParticleSlot<0x20> *)top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_002BB978(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002BC268(p, (ShizukuCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_002BE6B0(CObjShizukuA *work, OBJWORK *objw) {
    ParticleDraw<ShizukuADraw, 4, 11, 0x70000270, 0x70000290, 0x1470, 0x320> draw;
    return draw.Draw(work, objw);
}

extern "C" void Reset__t8CObjwork1Z17CParticleShizukuAi(ShizukuWork *pool, s32 n) {
    pool->Reset(n);
}

extern "C" CParticleShizukuA *func_002BF530(ShizukuWork *pool, CParticleShizukuA *top) {
    ParticleStorage<CParticleShizukuA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleShizukuA *addr = p;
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

extern "C" s32 func_002BBCE8(CParticleShizukuA *, ShizukuCommand *);

extern "C" void func_002BF5C0(CObjShizukuA *work, OBJWORK *objw) {
    typedef ParticleUpdate<ShizukuADraw, ShizukuCommand> Update;
    Update *update = (Update *)work;
    for (CParticleShizukuA *p = update->Begin(); p; p = update->Next(p)) {
        func_002BBCE8(p, &update->cmd);
    }
}

extern "C" void func_002BF6E0(void *ptr) {
    freemem(ptr);
}

extern "C" void StopArea_Arrow(void *, f32 *pos) {
    if (abRand() & 1) {
        CSound::On(0x25802A08302LL, pos, 0);
    } else {
        CSound::On(0x25802A08303LL, pos, 0);
    }
}

extern "C" void func_002BF750(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002BF7F0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002BF810(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002BF818(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002BF820(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}

struct ShizukuEmission {
    ParticleReserve<CParticleShizukuA, ShizukuWork, func_002BF530> storage;
    s32 count;
    ShizukuSpawn cmd __attribute__((aligned(16)));
};

extern "C" void func_002BC898(CObjShizukuA *obj, sceVu0FVECTOR pos) {
    ShizukuEmission *work = (ShizukuEmission *)obj;
    CParticleShizukuA *drop = work->storage.Reserve();
    if (drop) {
        ee_copy_qword(work->cmd.m_pos, pos);
        func_002BBC90(drop, &work->cmd);
    }
}
