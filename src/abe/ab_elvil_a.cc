#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "nakano/objfunc.h"
#include "abe/ab_access.h"
}

class CParticleElvilA : public CObject {
    friend struct ElvilADraw;
    static CLightningModel *ptclModelData;

    CLightningModel::CParam m_param;
    s16 m_life;
    f32 m_rotz;
    f32 m_roty;

public:
    struct CCommand {
        u8 unk00[0x10];
        sceVu0FMATRIX m_vsm;
        u8 unk50[0xA0];
        sceVu0FVECTOR m_posi;
        u8 unk100[0xC];
        s32 m_alpha;
        OBJWORK *m_parent;
        f32 m_len;
    };

    static void Initialize();
    void Init(CCommand *cmd);
    bool Update(CCommand *cmd);
};

template <>
CParticleElvilA *CObjwork<CParticleElvilA>::Next(CParticleElvilA *);

CLightningModel *CParticleElvilA::ptclModelData = NULL;

void CParticleElvilA::Initialize() {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(18);
}

extern "C" void func_00256150(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

void CParticleElvilA::Init(CCommand *cmd) {
    m_life = abRand() % 16;
    m_rotz = -M_PIf + abFRand() * M_TWOPIf;
    m_roty = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_width[0] = 0.0f;
    m_param.m_scale = cmd->m_len;
    m_param.m_rotx = -M_PIf + abFRand() * M_TWOPIf;
    m_param.m_end = m_param.m_begin = 4;
    m_param.m_width[2] = m_param.m_width[1] = 1.0f;
}

static inline void ElvilRotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 cs = _cos(angle);
    ee_rotation_y(rot, cs, -sn, sn);
    ee_mul_matrix(dst, rot, src);
}

static inline void ElvilRotateZ(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 cs = _cos(angle);
    ee_rotation_z(rot, cs, -sn, sn);
    ee_mul_matrix(dst, rot, src);
}

static inline void ElvilSetPosition(f32 *v, f32 z) {
    SETVEC(v, 0.0f, 0.0f, z, 1.0f);
}

inline bool CParticleElvilA::Update(CCommand *cmd) {
    if (--m_life <= 0) {
        Delete();
    }
    m_param.m_rotx += 0.1f;
    if (m_param.m_rotx > M_PIf) {
        m_param.m_rotx -= M_TWOPIf;
    }
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    ElvilRotateY(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, m_roty);
    ElvilRotateZ(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, m_rotz);
    OBJWORK *parent = cmd->m_parent;
    if (parent) {
        if (GameGbl.cam.ang[2] > -M_PI_2f && GameGbl.cam.ang[2] < M_PI_2f) {
            ee_copy_qword((f32 *)0x70000010, cmd->m_posi);
        } else {
            ee_scale_xyz((f32 *)0x70000010, cmd->m_posi, -1.0f);
        }
        ee_add_xyz((f32 *)0x70000000, parent->posi, (f32 *)0x70000010);
    } else {
        ee_copy_qword((f32 *)0x70000000, cmd->m_posi);
    }
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
    f32 len = cmd->m_len;
    SETVEC(((f32 *)0x70000000), 0.0f, 0.0f, len, 1.0f);
    ee_apply_matrix(m_param.m_posi[0], *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000000);
    ElvilSetPosition((f32 *)0x70000010, -cmd->m_len);
    ee_apply_matrix(m_param.m_posi[1], *(sceVu0FMATRIX *)0x70000080, (f32 *)0x70000010);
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
    SETVEC((*p), 0, 0, 0, 0);
    return true;
}

extern "C" bool func_00256588(CParticleElvilA *particle, CParticleElvilA::CCommand *cmd) {
    return particle->Update(cmd);
}

extern "C" void func_00258D40(void *);

struct ElvilAWork : ParticleStorage<CParticleElvilA> {
    ElvilAWork() {
        data = end = NULL;
        capacity = 0;
    }
    void Free() {
        if (data.ptr) {
            func_00258D40(data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" void func_00257870(ElvilAWork *, s32);

struct ElvilAList {
    struct Node {
        ElvilAWork work;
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

    void insert(iterator position, const ElvilAWork &x) {
        iterator it = (Node *)getmem(sizeof(Node));
        it->work = x;
        Node *prev = position;
        it->prev = prev;
        it->next = position->next;
        it->prev->next = it;
        it->next->prev = it;
        capacity++;
    }

    void push_back(const ElvilAWork &x) {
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
                ElvilAWork x;
                push_back(x);
                x.Free();
            }
            func_00257870(&(end() - 1)->work, size < block ? size : block);
        }
    }
};

struct CObjElvilA {
    ElvilAList m_list;
    ElvilAList::iterator m_cursor;
    s32 m_count;
    CParticleElvilA::CCommand m_cmd;
    struct {
        u8 unk[0x20];
        s16 enabled;
        u8 unk22[0x1E];
        void Disable() { enabled = 0; }
    } m_clip;
    sceVu0IVECTOR m_color0;
    sceVu0IVECTOR m_color1;
    f32 m_offset;
    s16 m_create;
    s16 m_life;
    s16 m_timed;

    static bool Create(OBJWORK *&objw, CObjElvilA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjElvilA *)getmem(sizeof(CObjElvilA));
        objw->work = work;
        objw->stat0 = 6;
        objw->stat1 = 36;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

struct CObjElvilC {
    u8 unk00[0x140];
    OBJWORK *m_parent;
};

extern "C" {

void func_00256D60(CObjElvilA *, f32, s32, sceVu0IVECTOR, sceVu0IVECTOR, s32);
void func_00259AE0(CObjElvilC *, OBJWORK *);
void func_0025BAE8(void *, OBJWORK *);
OBJWORK *func_00257180(OBJWORK *, f32, s32, sceVu0FVECTOR, sceVu0IVECTOR, sceVu0IVECTOR, f32, s32);
bool func_002589B0(OBJWORK **, CObjElvilA **, OBJWORK **);
bool func_00258BA8(OBJWORK **, CObjElvilC **, OBJWORK **);
void func_00258AC0(OBJWORK *);
void func_00258CB8(OBJWORK *);
void func_00258D30(OBJWORK *);

void func_00256B18(CObjElvilA *work, OBJWORK *parent, f32 len, s32 create, sceVu0FVECTOR posi,
                   sceVu0IVECTOR color0, sceVu0IVECTOR color1, f32 offset, s32 life) {
    work->m_cmd.m_alpha = 64;
    work->m_cmd.m_parent = parent;
    ee_copy_qword(work->m_cmd.m_posi, posi);
    func_00256D60(work, len, create, color0, color1, life);
    work->m_offset = offset;
    work->m_list.Reset(6, 3);
    work->m_clip.Disable();
}

void func_00256D60(CObjElvilA *work, f32 len, s32 create, sceVu0IVECTOR color0, sceVu0IVECTOR color1, s32 life) {
    work->m_cmd.m_len = len;
    work->m_create = create;
    work->m_timed = life != 0;
    work->m_life = life;
    ee_copy_qword(work->m_color0, color0);
    ee_copy_qword(work->m_color1, color1);
}

CParticleElvilA *func_00257958(ParticleStorage<CParticleElvilA> *, CParticleElvilA *);

static inline CParticleElvilA *ReserveParticle(CObjElvilA *work, CParticleElvilA *top) {
    CParticleElvilA *p = NULL;
    bool active = work->m_cursor != work->m_list.end();
    if (active) {
        do {
            p = func_00257958(&work->m_cursor->work, top);
            if (p) break;
            work->m_cursor++;
            if (work->m_cursor.ptr == work->m_list.end().ptr) break;
            top = work->m_cursor->work.data;
        } while (work->m_cursor != work->m_list.end());
    }
    return p;
}

// The pool iterator is copied by value before stepping back one slot for Next.
static inline CParticleElvilA *NextParticle(CObjElvilA *work, CParticleElvilA *top) {
    CParticleElvilA *p = NULL;
    while (work->m_cursor != work->m_list.end()) {
        p = ((CObjwork<CParticleElvilA> *)&work->m_cursor->work)->Next(top);
        if (p) break;
        work->m_cursor++;
        top = ElvilAWork::Cursor(ElvilAWork::Cursor(work->m_cursor->work.data).ptr - 1);
    }
    return p;
}

static inline CParticleElvilA *FirstParticle(CObjElvilA *work) {
    work->m_count = 0;
    work->m_cursor = work->m_list.begin();
    return NextParticle(work, ElvilAWork::Cursor(ElvilAWork::Cursor(work->m_cursor->work.data).ptr - 1));
}

void func_00256D98(CObjElvilA *work, OBJWORK *objw) {
    if (work->m_timed > 0) {
        if ((work->m_life -= work->m_timed) < work->m_timed && objw) {
            objw->bun0 = 2;
        }
        if (work->m_life < work->m_color0[3]) {
            work->m_color0[3] = work->m_life;
        }
    }
    if (abRand() % 256 < work->m_create) {
        work->m_cursor = work->m_list.begin();
        CParticleElvilA *p = ReserveParticle(work, ElvilAWork::Cursor(work->m_cursor->work.data));
        if (p) {
            p->Init(&work->m_cmd);
        }
    }
    for (CParticleElvilA *p = FirstParticle(work); p; p = NextParticle(work, p)) {
        func_00256588(p, &work->m_cmd);
    }
}

s32 func_00257B38(CObjElvilA *, OBJWORK *);
void func_0026CA70(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32, unsigned long, unsigned long);

void func_00256F90(CObjElvilA *work, OBJWORK *objw) {
    ee_copy_matrix(work->m_cmd.m_vsm, GameGbl.vsm);
    if (func_00257B38(work, objw)) {
        sceVu0FVECTOR pos;
        OBJWORK *parent = work->m_cmd.m_parent;
        if (parent) {
            if (GameGbl.cam.ang[2] > -M_PI_2f && GameGbl.cam.ang[2] < M_PI_2f) {
                ee_copy_qword((f32 *)0x70000010, work->m_cmd.m_posi);
            } else {
                ee_scale_xyz((f32 *)0x70000010, work->m_cmd.m_posi, -1.0f);
            }
            ee_add_xyz(pos, parent->posi, (f32 *)0x70000010);
        } else {
            ee_copy_qword(pos, work->m_cmd.m_posi);
        }
        func_0026CA70(pos, work->m_cmd.m_len * 2.0f, work->m_color0, work->m_color1, work->m_offset, 0x48, 0x73001);
    }
}

void func_002570C8(OBJWORK *elvil) {
    sceVu0FVECTOR posi;
    posi[0] = 0;
    posi[1] = 0;
    posi[2] = 0;
    posi[3] = 0;
    sceVu0IVECTOR color0;
    color0[0] = 255;
    color0[1] = 255;
    color0[2] = 64;
    color0[3] = 32;
    sceVu0IVECTOR color1;
    color1[0] = 128;
    color1[1] = 128;
    color1[2] = 0;
    color1[3] = 0;
    func_00257180(elvil, 30.0f, 64, posi, color0, color1, -50.0f, 0);
}

void func_00257148(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilA *work;
    if (func_002589B0(&objw, &work, &elvil)) {
        func_00258AC0(objw);
    }
}

OBJWORK *func_00257180(OBJWORK *parent, f32 len, s32 create, sceVu0FVECTOR posi, sceVu0IVECTOR color0,
                       sceVu0IVECTOR color1, f32 offset, s32 life) {
    OBJWORK *objw;
    CObjElvilA *work;
    if (!CObjElvilA::Create(objw, work)) {
        return NULL;
    }
    objw->drmiref = objw->dreff = func_00258D30;
    func_00256B18(work, parent, len, create, posi, color0, color1, offset, life);
    return objw;
}

void thunk_FUN_00258ac0(OBJWORK *objw) {
    func_00258AC0(objw);
}

void func_002572A8() {
    OBJWORK *objw;
    CObjElvilA *work;
    OBJWORK *klonoa = abGetKlonoa(0);
    if (func_002589B0(&objw, &work, &klonoa)) {
        func_00258AC0(objw);
    }
    if (CObjElvilA::Create(objw, work)) {
        objw->drmiref = objw->dreff = func_00258D30;
        sceVu0FVECTOR posi;
        posi[0] = 0;
        posi[1] = -30.0f;
        posi[2] = 0;
        posi[3] = 0;
        sceVu0IVECTOR color0;
        color0[0] = 255;
        color0[1] = 255;
        color0[2] = 128;
        color0[3] = 64;
        sceVu0IVECTOR color1;
        color1[0] = 48;
        color1[1] = 48;
        color1[2] = 0;
        color1[3] = 0;
        func_00256B18(work, klonoa, 50.0f, 256, posi, color0, color1, -50.0f, 0);
    }
}

void func_002573D8() {
    OBJWORK *objw;
    CObjElvilA *work;
    OBJWORK *klonoa = abGetKlonoa(0);
    sceVu0IVECTOR color0;
    SETVEC(color0, 128, 128, 32, 128);
    sceVu0IVECTOR color1;
    SETVEC(color1, 64, 64, 0, 0);
    s32 *outer = color1;
    if (func_002589B0(&objw, &work, &klonoa)) {
        func_00256D60(work, 30.0f, 64, color0, outer, 90);
    }
}

void func_00257740(OBJWORK *);
void func_00258D20(OBJWORK *);
void func_002595C0(CObjElvilC *, sceVu0FMATRIX *, sceVu0FMATRIX *, s32, sceVu0FVECTOR, sceVu0IVECTOR, sceVu0IVECTOR);

static inline bool CreateElvilC(OBJWORK *&objw, CObjElvilC *&work) {
    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (!objw) {
        return false;
    }
    work = (CObjElvilC *)getmem(0x1C0);
    objw->work = work;
    objw->stat0 = 6;
    objw->stat1 = 37;
    objw->bun0 = 0;
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = NULL;
    return true;
}

void func_00257468(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilA *work;
    CObjElvilC *other;
    // The target list and the offset occupy the same scratch space at sp+0.
    union {
        OBJWORK *targets[2];
        sceVu0FVECTOR offset;
    };
    targets[0] = abGetKlonoa(0);
    targets[1] = elvil;
    sceVu0IVECTOR color0;
    SETVEC(color0, 255, 255, 128, 128);
    sceVu0IVECTOR color1;
    SETVEC(color1, 128, 128, 0, 0);
    sceVu0IVECTOR color[2];
    s32 *inner = color[0];
    for (s32 i = 0; i < 2; i++) {
        if (func_002589B0(&objw, &work, &targets[i])) {
            func_00256D60(work, 50.0f, 256, color0, color1, 0);
        }
    }
    func_00257740(elvil);
    if (CreateElvilC(objw, other)) {
        objw->drmiref = objw->dreff = func_00258D20;
        SETVEC(offset, 0.0f, -30.0f, 0.0f, 0.0f);
        SETVEC(color[0], 255, 255, 128, 128);
        SETVEC(color[1], 96, 96, 0, 0);
        s32 *outer = color[1];
        func_002595C0(other, (sceVu0FMATRIX *)abGetKlonoa(0), (sceVu0FMATRIX *)elvil, 256, offset, inner, outer);
    }
}

void func_00257638(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilA *work;
    CObjElvilC *other;
    OBJWORK *targets[2];
    targets[0] = abGetKlonoa(0);
    targets[1] = elvil;
    sceVu0IVECTOR color0;
    color0[0] = 128;
    color0[1] = 128;
    color0[2] = 32;
    color0[3] = 128;
    sceVu0IVECTOR color1;
    color1[0] = 64;
    color1[1] = 64;
    color1[2] = 0;
    color1[3] = 0;
    for (s32 i = 0; i < 2; i++) {
        if (func_002589B0(&objw, &work, &targets[i])) {
            func_00256D60(work, 30.0f, 64, color0, color1, 90);
        }
    }
    if (func_00258BA8(&objw, &other, &elvil)) {
        func_00258CB8(objw);
    }
}

struct CObjElvilD;
void func_00258D10(OBJWORK *);
void func_0025B6A8(CObjElvilD *, sceVu0FVECTOR, sceVu0FVECTOR, f32, s32, sceVu0IVECTOR, sceVu0IVECTOR);

static inline bool CreateElvilD(OBJWORK *&objw, CObjElvilD *&work) {
    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (!objw) {
        return false;
    }
    work = (CObjElvilD *)getmem(0x1D0);
    objw->work = work;
    objw->stat0 = 6;
    objw->stat1 = 38;
    objw->bun0 = 0;
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = NULL;
    return true;
}

void func_00257740(OBJWORK *elvil) {
    OBJWORK *objw;
    CObjElvilD *work;
    OBJWORK *klonoa = abGetKlonoa(0);
    if (CreateElvilD(objw, work)) {
        objw->drmiref = objw->dreff = func_00258D10;
        sceVu0FVECTOR end;
        sceVu0IVECTOR color0;
        color0[0] = 255;
        color0[1] = 255;
        color0[2] = 64;
        color0[3] = 32;
        sceVu0IVECTOR color1;
        color1[0] = 128;
        color1[1] = 128;
        color1[2] = 0;
        color1[3] = 0;
        s32 *inner = color0;
        s32 *outer = color1;
        sceVu0FVECTOR offset;
        offset[0] = 0.0f;
        offset[1] = -30.0f;
        offset[2] = 0.0f;
        offset[3] = 0.0f;
        ee_add_xyzw(end, klonoa->posi, offset);
        func_0025B6A8(work, elvil->posi, end, offset[0], 256, inner, outer);
    }
}
}

// The two loops at 0x00257890 and 0x002578B0 construct the position
// and perturbation vectors in the default particle before allocation.
struct ElvilASlot : CObject {
    struct Vector {
        sceVu0FVECTOR value;
        Vector() {}
    };
    Vector posi[2];
    Vector puru[17];
    u8 tail[sizeof(CParticleElvilA) - 0x140];
};

extern "C" void func_00257870(ElvilAWork *work, s32 n) {
    ((ParticleStorage<ElvilASlot> *)work)->Reset(n);
}

extern "C" CParticleElvilA *func_00257958(ParticleStorage<CParticleElvilA> *pool, CParticleElvilA *top) {
    ParticleStorage<CParticleElvilA>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleElvilA *addr = p;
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
CParticleElvilA *CObjwork<CParticleElvilA>::Next(CParticleElvilA *top) {
    return ((ParticlePool<CParticleElvilA> *)this)->Next(top);
}

template <>
void CObjwork<CParticleElvilA>::CopyToSPAD(void *addr, CObjwork<CParticleElvilA> *dst) {
    ((ParticlePool<CParticleElvilA> *)this)->CopyToSPAD(addr, (ParticlePool<CParticleElvilA> *)dst);
}

#include "abe/ab_particle_draw.h"

extern "C" {
s32 func_002A6C10(CLightningModel *, CGifPacket *, CLightningModel::CParam *,
                  sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FMATRIX);
}

struct ElvilADraw {
    typedef CParticleElvilA Particle;
    typedef CLightningModel ModelType;
    typedef CObjwork<Particle> Pool;

    static void *Model() { return Particle::ptclModelData; }
    static Particle *Next(Pool *p, Particle *top) {
        return p->Next(top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_00256150(pp, model);
        return model;
    }
    static s32 MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_002A6C10(model, pp, &p->m_param, (s32 *)0x70000280, *(sceVu0FMATRIX *)0x70000190, GameGbl.wvm);
    }
};

extern "C" s32 func_00257B38(CObjElvilA *work, OBJWORK *objw) {
    ParticleDraw<ElvilADraw, 18, 19, 0x700003D0, 0x700003F0, 0x1370, 0x450> draw;
    return draw.Draw(work, objw);
}

extern "C" {
bool func_00258920(OBJWORK **objw, CObjElvilA **work, OBJWORK **parent, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 36, *index, index))) {
        *work = (CObjElvilA *)(*objw)->work;
        if ((*work)->m_cmd.m_parent == *parent) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_002589B0(OBJWORK **objw, CObjElvilA **work, OBJWORK **parent) {
    s32 index = 0;
    return func_00258920(objw, work, parent, &index);
}

void func_002589D0(void *ptr) {
    freemem(ptr);
}

void func_002589D8(WorkList *list) {
    ClearWork<func_00258D40, func_002589D0>(list);
}

void func_00258AB0(void *ptr) {
    freemem(ptr);
}

void func_00258AB8(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00258AC0(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_002589D8(list);
        func_00258AB0(list);
        abEraseObjwork(objw);
    }
}

bool func_00258B18(OBJWORK **objw, CObjElvilC **work, OBJWORK **parent, s32 *index) {
    while ((*objw = OkGetOBJWORKD(6, 37, *index, index))) {
        *work = (CObjElvilC *)(*objw)->work;
        if ((*work)->m_parent == *parent) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

bool func_00258BA8(OBJWORK **objw, CObjElvilC **work, OBJWORK **parent) {
    s32 index = 0;
    return func_00258B18(objw, work, parent, &index);
}

void func_00258BC8(void *ptr) {
    freemem(ptr);
}

void func_00258BD0(void *ptr) {
    freemem(ptr);
}

void func_00258BD8(WorkList *list) {
    ClearWork<func_00258BC8, func_00258BD0>(list);
}

void func_00258CB0(void *ptr) {
    freemem(ptr);
}

void func_00258CB8(OBJWORK *objw) {
    if (objw) {
        WorkList *list = (WorkList *)objw->work;
        func_00258BD8(list);
        func_00258CB0(list);
        abEraseObjwork(objw);
    }
}

void func_00258D10(OBJWORK *objw) {
    func_0025BAE8(objw->work, objw);
}

void func_00258D20(OBJWORK *objw) {
    func_00259AE0((CObjElvilC *)objw->work, objw);
}

void func_00258D30(OBJWORK *objw) {
    func_00256F90((CObjElvilA *)objw->work, objw);
}

void func_00258D40(void *ptr) {
    freemem(ptr);
}

void func_00258D48(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_00258DE8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00258E08(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
