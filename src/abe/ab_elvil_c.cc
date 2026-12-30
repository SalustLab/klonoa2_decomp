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

class CParticleElvilC : public CObject {
    friend struct ElvilCDraw;
    static CLightningModel *ptclModelData;

    CLightningModel::CParam m_param;
    s16 m_life;
    f32 m_dscale;

public:
    struct CCommand {
        u8 unk00[0x10];
        sceVu0FMATRIX m_vsm;
        u8 unk50[0xA0];
        sceVu0FVECTOR m_dir;
        sceVu0IVECTOR m_color;
        sceVu0FMATRIX *m_end;
        sceVu0FMATRIX *m_start;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    s32 Update(CCommand *cmd);
    s32 Draw(CCommand *cmd, CLightningModel *model, CGifPacket *pp);
};

CLightningModel *CParticleElvilC::ptclModelData = NULL;

void CParticleElvilC::Initialize() {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(18);
}

extern "C" void func_00258EE8(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleElvilC::Init(CCommand *cmd) {
    m_life = abRand() % 16;
    f32 dscale = abFRand() * 3.0f + 3.0f;
    if (abRand() & 0x100) {
        dscale = -dscale;
    }
    m_dscale = dscale;
    m_param.m_width[0] = 0.0f;
    m_param.m_scale = -2.5f + abFRand() * 5.0f;
    m_param.m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_end = m_param.m_begin = 8;
    m_param.m_width[2] = m_param.m_width[1] = abFRand() * 28.0f + 7.0f;
}

inline s32 CParticleElvilC::Update(CCommand *cmd) {
    if (--m_life <= 0) {
        Delete();
    }
    m_param.m_scale += m_dscale;
    ee_scale_xyz((f32 *)0x70000010, cmd->m_dir, _cos(GameGbl.cam.ang[2]));
    ee_add_xyzw(m_param.m_posi[0], (*cmd->m_start)[3], (f32 *)0x70000010);
    ee_copy_qword(m_param.m_posi[1], (*cmd->m_end)[3]);
    m_param.m_puru[0][3] = 0.0f;
    m_param.m_puru[0][0] = 0.0f;
    m_param.m_puru[0][1] = 0.0f;
    m_param.m_puru[0][2] = 0.0f;
    sceVu0FVECTOR *p = &m_param.m_puru[1];
    f32 scale = 0.8f;
    for (s32 i = 15; i != 0; i--, p++) {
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
    return 1;
}

extern "C" s32 func_00259390(CParticleElvilC *particle, CParticleElvilC::CCommand *cmd) {
    return particle->Update(cmd);
}

extern "C" s32 func_002A6C10(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                              sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FMATRIX);

inline s32 CParticleElvilC::Draw(CCommand *cmd, CLightningModel *model, CGifPacket *pp) {
    return func_002A6C10(model, pp, &m_param, cmd->m_color, cmd->m_vsm, GameGbl.wvm);
}

extern "C" s32 func_00259580(CParticleElvilC *particle, CParticleElvilC::CCommand *cmd,
                              CLightningModel *model, CGifPacket *pp) {
    return particle->Draw(cmd, model, pp);
}

extern "C" void func_00258BC8(void *);

struct ElvilCWork : ParticleStorage<CParticleElvilC> {
    ElvilCWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00258BC8(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

static inline ElvilCWork::Cursor operator-(const ElvilCWork::Cursor &it, s32 n) {
    return it.ptr - n;
}

extern "C" void func_00259B18(ElvilCWork *, s32);

struct ElvilCList {
    struct Node {
        ElvilCWork work;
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

    void insert(iterator position, const ElvilCWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ElvilCWork &x) {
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
                ElvilCWork x;
                push_back(x);
                x.Free();
            }
            func_00259B18(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

template <>
CParticleElvilC *CObjwork<CParticleElvilC>::Next(CParticleElvilC *top);

extern "C" CParticleElvilC *func_00259C00(ElvilCWork *, CParticleElvilC *);

struct CObjElvilC {
    ElvilCList m_list;
    ElvilCList::iterator m_cursor;
    s32 m_count;
    u8 unk2C[4];
    CParticleElvilC::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    sceVu0IVECTOR m_color0;
    sceVu0IVECTOR m_color1;
    s16 m_create;

    CParticleElvilC *Reserve() {
        m_cursor = m_list.begin();
        ElvilCWork::Cursor start = m_cursor->work.data;
        CParticleElvilC *top = start;
        CParticleElvilC *p = NULL;
        bool available = m_cursor != m_list.end();
        if (available) {
            do {
                p = func_00259C00(&m_cursor->work, top);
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

    CParticleElvilC *Next(CParticleElvilC *top) {
        CParticleElvilC *p = NULL;
        while (m_cursor != m_list.end()) {
            p = ((CObjwork<CParticleElvilC> *)&m_cursor->work)->Next(top);
            if (p) {
                break;
            }
            m_cursor++;
            top = ElvilCWork::Cursor(m_cursor->work.data) - 1;
        }
        return p;
    }

    CParticleElvilC *Begin() {
        m_count = 0;
        m_cursor = m_list.begin();
        return Next(ElvilCWork::Cursor(m_cursor->work.data) - 1);
    }
};

extern "C" void func_002595C0(CObjElvilC *work, sceVu0FMATRIX *start, sceVu0FMATRIX *end,
                              s32 create, sceVu0FVECTOR dir, sceVu0IVECTOR color0, sceVu0IVECTOR color1) {
    work->m_cmd.m_start = start;
    work->m_cmd.m_end = end;
    work->m_cmd.m_color[3] = 64;
    ee_copy_qword(work->m_cmd.m_dir, dir);
    work->m_create = create;
    ee_copy_qword(work->m_color0, color0);
    ee_copy_qword(work->m_color1, color1);
    work->m_list.Reset(6, 3);
    work->m_clip.Disable();
}

extern "C" void abSetItemptclA2(f32 *, f32, s32, f32 *);

extern "C" void func_002597F8(CObjElvilC *w, OBJWORK *objw) {
    for (s32 i = 0; i < 1; i++) {
        f32 min = -2.0f;
        CFVector speed(min + abFRand() * 4.0f,
                       min + abFRand() * 4.0f,
                       min + abFRand() * 4.0f, 0);
        abSetItemptclA2((*w->m_cmd.m_start)[3], 0.0f, 8, &speed.x);
    }
    if (((u8)abRand()) < w->m_create) {
        CParticleElvilC *p = w->Reserve();
        if (p) {
            p->Init(&w->m_cmd);
        }
    }
    for (CParticleElvilC *p = w->Begin(); p; p = w->Next(p)) {
        func_00259390(p, &w->m_cmd);
    }
}

extern "C" s32 func_00259DE0(CObjElvilC *, OBJWORK *);

extern "C" void func_00259AE0(void *ptr, OBJWORK *objw) {
    CObjElvilC *work = (CObjElvilC *)ptr;
    ee_copy_matrix(work->m_cmd.m_vsm, GameGbl.vsm);
    func_00259DE0(work, objw);
}

// The retail Reset constructs 2 and 17 vectors in a 0x170-byte slot.
// This view of CParticleElvilC gives the two CParam arrays constructors.
struct ElvilCSlot : CObject {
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

extern "C" void func_00259B18(ElvilCWork *work, s32 n) {
    ((ParticleStorage<ElvilCSlot> *)work)->Reset(n);
}

extern "C" CParticleElvilC *func_00259C00(ElvilCWork *pool, CParticleElvilC *top) {
    ParticleStorage<CParticleElvilC>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleElvilC *addr = p;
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
CParticleElvilC *CObjwork<CParticleElvilC>::Next(CParticleElvilC *top) {
    return ((ParticlePool<CParticleElvilC> *)this)->Next(top);
}

template <>
void CObjwork<CParticleElvilC>::CopyToSPAD(void *addr, CObjwork<CParticleElvilC> *dst) {
    ((ParticlePool<CParticleElvilC> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleElvilC> *)dst);
}

#include "abe/ab_particle_draw.h"

struct ElvilCDraw {
    typedef CParticleElvilC Particle;
    typedef CLightningModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00258EE8(pp, model);
        return model;
    }
    static s32 MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_00259580(p, (CParticleElvilC::CCommand *)cmd, model, pp);
    }
};

extern "C" s32 func_00259DE0(CObjElvilC *work, OBJWORK *objw) {
    ParticleDraw<ElvilCDraw, 18, 19, 0x700003D0, 0x700003F0, 0x1370, 0x450> draw;
    return draw.Draw(work, objw);
}

extern "C" void func_0025ABC0(void *data) {
    freemem(data);
}

extern "C" void func_0025ABC8(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_0025AC68(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0025AC88(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
