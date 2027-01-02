#include "abe/ab_worklist.h"
#include "abe/ab_trail.h"
#include "abe/ab_heap.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

struct KazedamaTrail {
    u8 unk[0x10];
    sceVu0IVECTOR points[4];
    u16 index;

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        if (v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00) {
            return true;
        }
        return false;
    }
};

struct KazedamaParticle : CObject {
    KazedamaTrail *trail;
    s16 type;
    s16 alpha;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR dir;
};

struct KazedamaModel {
    u8 unk[0x10];
    sceVu0FVECTOR points[8];

    void Init() {
        points[0][0] = 0.0f;
        points[0][1] = 0.0f;
        points[0][2] = 0.0f;
        points[0][3] = 1.0f;
        f32 a = -M_PIf;
        sceVu0FVECTOR *start = points + 1;
        sceVu0FVECTOR *p = start;
        s32 i;
        for (i = 1; i <= 6; i++, p++) {
            f32 x = _cos(a);
            f32 y = _sin(a);
            (*p)[0] = x;
            (*p)[1] = y;
            (*p)[2] = 0.0f;
            (*p)[3] = 1.0f;
            a += M_TWOPIf / 6;
        }
        ee_copy_qword(points[i], *start);
    }

    s32 Draw(KazedamaTrail *trail, CGifPacket *pp, CGifPacket::CData *start, sceVu0FMATRIX lsm, s32 *color) {
        CGifPacket::CData *r = start;
        s32 visible = 0;
        ee_copy_qword(r, color);
        CGifPacket::CData *vertex = r + 1;
        for (s32 i = 0; i < 8; i++) {
            s32 *v = (s32 *)vertex->word;
            abVu0RotTransPers(v, lsm, points[i], 0);
            if (!trail->Valid(v)) {
                return false;
            }
            if (trail->Visible(v)) {
                visible = true;
            }
            v[3] = 0;
            vertex += 2;
            r += 2;
            ee_copy_qword(r, color);
            r->word[3] = 0;
        }
        if (visible) {
            pp->m_end = r;
            pp->Terminate(0x41, 2, 0x24D);
        }
        return visible;
    }
};

struct KazedamaMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

// CreateInstance stores the same allocation at gp-0x19C8 and gp-0x19CC.
static KazedamaModel *model;
static KazedamaModel *modelData;
static OBJWORK *Objw;

extern void (*AbKazedamaB_ObjFuncTbl[3])(OBJWORK *);

extern "C" bool MimizuDraw(KazedamaTrail *trail, CGifPacket *pp, f32 *pos, s32 *color) {
    s32 step = 1;

    TrailRegs *regs = (TrailRegs *)pp->m_end;
    TrailRegs *top = regs;
    s32 a = color[3];
    s32 da = a / 4;

    ee_copy_qword(regs->rgba, color);
    abVu0RotTransPers(regs->xyz, GameGbl.wsm, pos, 0);
    s32 flg_z = trail->Valid(regs->xyz) << 1;
    s32 flg_xy = trail->Visible(regs->xyz) << 1;
    if (flg_z & flg_xy) {
        regs->SetADC(0);
        regs++;
        pp->m_end = (CGifPacket::CData *)regs;
        pp->Terminate(0x41, 2, 0x340);
        regs = (TrailRegs *)pp->m_end;
        ee_copy_qword(regs->rgba, top->rgba);
        ee_copy_qword(regs->xyz, top->xyz);
        regs++;
    } else {
        regs->SetADC(0x8000);
        regs++;
    }

    s32 head = trail->index = (trail->index + 3) & 3;
    ee_copy_qword(trail->points[head], top->xyz);
    s32 offset = head;
    for (s32 i = 3; i >= 0; i--) {
        flg_z = (flg_z >> 1) | (trail->Valid(trail->points[offset]) << 1);
        flg_xy = (flg_xy >> 1) | (trail->Visible(trail->points[offset]) << 1);
        a -= da;
        s32 red = color[0];
        s32 green = color[1];
        s32 blue = color[2];
        SETVEC(regs->rgba, red, green, blue, a);
        ee_copy_qword(regs->xyz, trail->points[offset]);
        regs->SetADC((flg_z != 3 || !flg_xy) << 15);
        offset = (offset + step) & 3;
        regs++;
    }

    pp->m_end = (CGifPacket::CData *)regs;
    pp->Terminate(0x41, 2, 0x24A);
    return true;
}

extern "C" bool HebiDraw(KazedamaTrail *trail, CGifPacket *pp, f32 *pos, s32 *color) {
    KazedamaModel *src = model;
    CGifPacket::CData *start = pp->m_end;
    KazedamaMatrix mat;
    ee_unit_matrix(mat.Get());
    mat.rows[0].v[0] = mat.rows[1].v[1] = mat.rows[2].v[2] = 2.5f;
    ee_mul_matrix(mat.Get(), camrev, mat.Get());
    ee_translate_matrix(mat.Get(), mat.Get(), pos);
    ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());
    sceVu0FVECTOR *lsm = mat.Get();
    return src->Draw(trail, pp, start, lsm, color);
}

extern "C" KazedamaParticle *func_00289458(ParticlePool<KazedamaParticle> *, KazedamaParticle *);
extern "C" void func_002895D8(void *);

extern "C" KazedamaParticle *func_00289548(ParticleStorage<KazedamaParticle> *, KazedamaParticle *);

struct KazedamaPool : ParticlePool<KazedamaParticle> {
    KazedamaPool();
    void Draw();
    KazedamaParticle *Begin() { return func_00289458(this, iterator(begin) + (-1)); }
    KazedamaParticle *Alloc() { return func_00289548((ParticleStorage<KazedamaParticle> *)this, iterator(begin)); }
};

// The table at gp-0x20F8 holds MimizuDraw and HebiDraw, in that order.
static bool (*KazedamaDraw[2])(KazedamaTrail *, CGifPacket *, f32 *, s32 *) = {
    MimizuDraw, HebiDraw
};

struct KazedamaPacket : CGifPacket {
    KazedamaPacket() { Init((void *)0x70000000); }
    void Reset(void *buf) {
        m_buf = (CData *)buf;
        m_end = m_buf + 2;
        m_giftag1 = m_giftag0 = m_buf + 1;
    }
};

inline void KazedamaPool::Draw() {
    void *buf[2] = { (void *)0x70000000, (void *)0x70002000 };
    s32 index = 1;
    KazedamaPacket storage;
    KazedamaPacket *pp = &storage;
    pp->Reset(buf[0]);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x30000);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pp->SendFromSPAD();
    KazedamaParticle *p = Begin();
    while (p) {
        sceDmaSync(DmaChGIF, 0, 0);
        KazedamaTrail *trail = p->trail;
        pp->Reset(buf[index]);
        sceVu0IVECTOR color;
        s32 alpha = p->alpha;
        color[0] = 0;
        color[1] = 255;
        color[2] = 255;
        color[3] = alpha;
        bool empty = !KazedamaDraw[p->type](trail, pp, p->pos, color);
        if (!empty) {
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
            index ^= 1;
        }
        p = func_00289458(this, p);
    }
    pp->Reset(buf[index]);
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void AbKazedamaB_ObjDraw(OBJWORK *objw) {
    ((KazedamaPool *)objw->work)->Draw();
}

static void ObjInit(OBJWORK *objw) {}

static void ObjMain(OBJWORK *objw) {
    KazedamaPool *pool = (KazedamaPool *)objw->work;
    KazedamaParticle *p = pool->Begin();
    for (; p; p = func_00289458(pool, p)) {
        p->alpha -= 4;
        if (p->alpha <= 0) {
            func_002895D8(p->trail);
            p->Delete();
        }
        ee_add_xyzw(p->pos, p->pos, p->speed);
        sceVu0FVECTOR v;
        func_00243508(v, p->speed, p->dir);
        ee_add_xyzw(p->speed, p->speed, v);
        ee_scale_xyzw(p->speed, p->speed, 0.94f);
    }
}

static void ObjDelete(OBJWORK *objw) {}

extern "C" void abObjKazedamaB(OBJWORK *objw) {
    AbKazedamaB_ObjFuncTbl[objw->bun0](objw);
}

class AbKazedamaB {
public:
    static void CreateInstance();
    static void SetState(OBJWORK *objw, s16 type, s16 state, s16 group) {
        objw->stat0 = group;
        objw->stat1 = type;
        objw->bun0 = state;
    }
    static void Clear(f32 *v, f32 w) {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
        v[3] = w;
    }
};

extern "C" void func_002894A8(KazedamaPool *, s32);

void AbKazedamaB::CreateInstance() {
    model = modelData = (KazedamaModel *)getBuff(1, sizeof(KazedamaModel), NULL, NULL);
    model->Init();
    Objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (!Objw) {
        return;
    }
    KazedamaPool *pool = (KazedamaPool *)getBuff(1, sizeof(KazedamaPool), NULL, NULL);
    Clear(Objw->posi, 1.0f);
    Clear(Objw->spd, 0.0f);
    SetState(Objw, 20, 1, 6);
    Clear(Objw->rot, 0.0f);
    Objw->work = pool;
    func_002894A8(pool, 100);
    Objw->dreff = AbKazedamaB_ObjDraw;
    Objw->draw = NULL;
    Objw->drmir = NULL;
    Objw->drmiref = NULL;
}

extern "C" void abSetKazedamaB2(f32 *pos, f32 *dir, f32 scale) {
    if (!Objw) {
        AbKazedamaB::CreateInstance();
    }
    KazedamaPool *pool = (KazedamaPool *)Objw->work;
    KazedamaParticle *p = pool->Alloc();
    if (p) {
        sceVu0FVECTOR v, start, speed;
        f32 x = abFRand() + -0.5f;
        f32 y = abFRand() + -0.5f;
        f32 z = abFRand() + -0.5f;
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 0.0f;
        ee_add_xyzw(start, pos, v);
        ee_normalize_vf2(v, v);
        ee_scale_xyzw(speed, v, scale);
        KazedamaTrail *trail = (KazedamaTrail *)getmem(sizeof(KazedamaTrail));
        trail->index = 0;
        sceVu0IVECTOR point;
        abVu0RotTransPers(point, GameGbl.wsm, start, 0);
        sceVu0IVECTOR *points = trail->points;
        for (s32 i = 0; i < 4; i++) {
            points[i][0] = point[0];
            points[i][1] = point[1];
            points[i][2] = point[2];
        }
        ee_copy_qword(p->pos, start);
        ee_copy_qword(p->speed, speed);
        p->trail = trail;
        p->type = 0;
        ee_copy_qword(p->dir, dir);
        ee_scale_xyzw(p->dir, p->dir, 0.2f / scale);
        p->alpha = 128;
    }
}

extern "C" void abSetKazedamaB(OBJWORK *objw, f32 scale) {
    abSetKazedamaB2(objw->posi, objw->muki, scale);
}

extern "C" void abInitKazedamaB(s8 *buffer) {
    Objw = NULL;
}

extern "C" KazedamaParticle *func_00289458(ParticlePool<KazedamaParticle> *pool, KazedamaParticle *top) {
    return pool->Next(top);
}

extern "C" void func_002894A8(KazedamaPool *pool, s32 n) {
    ((ParticleStorage<KazedamaParticle> *)pool)->Reset(n);
}

extern "C" KazedamaParticle *func_00289548(ParticleStorage<KazedamaParticle> *pool, KazedamaParticle *top) {
    ParticleStorage<KazedamaParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    KazedamaParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_002895D8(void *data) {
    freemem(data);
}

extern "C" void func_002895E0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00289680(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002896A0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002896A8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
