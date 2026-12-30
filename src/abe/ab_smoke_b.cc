#include "abe/ab_worklist.h"
#include "abe/ab_particle_draw.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
}

struct PtEffect;
class PtEffectManager {
    PtEffect *m_table;

public:
    static PtEffectManager *Instance();
    void Initialize();
    PtEffect *Search(s32);
    PtEffect *Search(s32 id, u16 active);
    void Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data);
    void Delete(PtEffect *effect);
    void SearchAndDelete(void *obj);
};

struct SmokeBVector {
    sceVu0FVECTOR v;
    SmokeBVector() {}
};

struct CParticleSmokeB {
    u16 m_stat0;
    sceVu0FVECTOR pos;
    SmokeBVector stq[2];
    sceVu0FVECTOR speed;
    f32 decay;
    f32 zoom;
    f32 dzoom;
    u16 alpha;
    u16 fade;

    static void Initialize();
    s32 Func();

    void Delete() { m_stat0 = 0; }

    bool IsReserved() { return m_stat0 != 0; }
};

typedef ParticlePool<CParticleSmokeB> SmokePool;

extern "C" CParticleSmokeB *func_002C89A8(SmokePool *, CParticleSmokeB *);
extern "C" void func_002AADE8(void *);
extern "C" void func_002AADF0(void *);

struct SmokeUVRect {
    f32 x, y, w, h, tw, th;
};

struct SmokeTex0 {
    unsigned long : 26;
    unsigned long TW : 4;
    unsigned long TH : 4;
    unsigned long TCC : 1;
    unsigned long TFX : 2;
    unsigned long : 18;
    unsigned long CSM : 1;
    unsigned long CSA : 5;
    unsigned long CLD : 3;
};

struct SmokeUV {
    f32 u, v, q, pad;

    void Set(f32 x, f32 y) {
        u = x;
        v = y;
        q = 1.0f;
    }
};

struct SmokeModel {
    u128 m_primitive;
    sceVu0FVECTOR m_point[2];

    SmokeUV m_texel[2][2];
    u64 m_tex0[2];
    s16 m_texid[2];

    void Init(s32 id0, s32 id1) {
        s32 ids[2];
        ids[0] = id0;
        ids[1] = id1;
        for (s32 i = 0; i < 2; i++) {
            m_texid[i] = ids[i];
            s32 id = ids[i];
            CTexManager *manager = &CTexManager::m_instance;
            TEXINFO *info = &texinfo[manager->Index(id)];
            m_tex0[i] = info->tex0;
            SmokeUVRect env;
            SmokeTex0 *source = (SmokeTex0 *)&info->tex0;
            env.tw = 1 << source->TW;
            env.th = 1 << source->TH;
            env.x = info->px / env.tw;
            env.y = info->py / env.th;
            env.w = Pw(manager->Index(id)) / env.tw;
            env.h = Ph(manager->Index(id)) / env.th;
            f32 w = env.w;
            f32 h = env.h;
            m_texel[i][0].Set(env.x + 0.0f, env.y + 0.0f);
            m_texel[i][1].Set(env.x + w, env.y + h);
            SmokeTex0 *tex = (SmokeTex0 *)&m_tex0[i];
            tex->TCC = (1 >> i) & 1;
            tex->TFX = 0;
            tex->CSM = 0;
            tex->CSA = 1;
            tex->CLD = 1;
        }
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = 0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
    }

    bool MakePacket2(CGifPacket *, CGifPacket::CData *, sceVu0FMATRIX, s32 *, SmokeBVector *, unsigned long);

    // The scrolling pass loads NREG before REGS at 0x002C6930.
    static void FinishLayer(CGifPacket *pp, CGifPacket::CData *end, s32 nreg, unsigned long regs, long prim) {
        pp->m_end = end;
        pp->m_giftag1->dword[0] &= ~0x8000UL;
        pp->m_giftag1 = pp->m_giftag0;
        s32 count = pp->m_end - pp->m_giftag0 - 1;
        if (nreg != 1) {
            count /= nreg;
        }
        pp->m_giftag0->dword[0] = SCE_GIF_SET_TAG(count, 1, 1, prim, SCE_GIF_PACKED, nreg);
        pp->m_giftag0->dword[1] = regs;
        pp->m_giftag0 = pp->m_end++;
        pp->Add(SCE_GS_TEST_2, 0x70000);
        pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    }

    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }

    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

struct SmokeObject : SmokePool {
    SmokeObject();
    f32 radius;
    s16 fade;
    sceVu0IVECTOR color;
    sceVu0FVECTOR direction;
    unsigned long alpha;
    f32 zoom;
    f32 dzoom;
    sceVu0FVECTOR speed;
    s16 count;
    s16 frame;
};

extern "C" SmokeModel *D_3FC014;
extern "C" sceVu0FMATRIX camrev;

static inline void ResetPacket(CGifPacket *pp, s32 flip) {
    pp->m_buf = (CGifPacket::CData *)(0x70000000 + flip * 0x1800);
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

struct SmokeE : SmokeObject {
    f32 *offset;
    s16 timer;
};

void CParticleSmokeB::Initialize() {
    D_3FC014 = (SmokeModel *)getBuff(1, sizeof(SmokeModel), NULL, NULL);
    D_3FC014->Init(20, 19);
}

s32 CParticleSmokeB::Func() {
    ee_add_xyz(pos, pos, speed);
    ee_scale_xyzw(speed, speed, decay);
    zoom += dzoom;
    // Retail multiplies the growth in double precision at 0x002C5F24.
    dzoom *= 0.98;
    alpha -= fade;
    if (alpha <= fade) {
        Delete();
        return 0;
    }
    // The two scroll rates occupy the last two lanes of each UV layer.
    SmokeBVector *layer = stq;
    for (s32 i = 0; i < 2; i++, layer++) {
        stq[i].v[0] += stq[i].v[2];
        if (stq[i].v[0] < 1.0f) {
            stq[i].v[0] += 1.0f;
        } else if (stq[i].v[0] > 2.0f) {
            stq[i].v[0] -= 1.0f;
        }
        stq[i].v[1] += stq[i].v[3];
        if (stq[i].v[1] < 1.0f) {
            stq[i].v[1] += 1.0f;
        } else if (stq[i].v[1] > 2.0f) {
            stq[i].v[1] -= 1.0f;
        }
        layer->v[2] *= 0.97f;
        layer->v[3] *= 0.97f;
    }
    return 1;
}

inline bool SmokeModel::MakePacket2(CGifPacket *pp, CGifPacket::CData *first, sceVu0FMATRIX matrix, s32 *rgba, SmokeBVector *scroll, unsigned long alpha) {
    first->dword[0] = 0x4A;
    pp->m_end->dword[1] = SCE_GS_ALPHA_2;
    pp->m_end++;
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_tex0[0]);
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleClamp(m_texid[0]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CGifPacket::CData *r = pp->m_end;
    CGifPacket::CData *start = r;
    s32 visible = 0;
    for (s32 i = 0; i < 2; i++) {
        ee_copy_qword(&r[0], &m_texel[0][i]);
        ee_copy_qword(&r[1], rgba);
        s32 *v = (s32 *)r[2].word;
        abVu0RotTransPers(v, matrix, m_point[i], 0);
        v[3] = 0;
        if (!Valid(v)) {
            return false;
        }
        visible |= Visible(v);
        r += 3;
    }
    {
        sceVu0IVECTOR corner;
        ee_copy_qword(corner, &r[-4]);
        corner[0] = r[-1].word[0];
        // Retail tests 0x70000040 for this corner at 0x002C6540.
        visible |= Visible((s32 *)0x70000040);
        corner[0] = r[-4].word[0];
        corner[1] = r[-1].word[1];
        visible |= Visible(corner);
    }
    if (!visible) {
        return false;
    }
    SmokeBVector *layer = scroll;
    pp->m_end = r;
    pp->Terminate(0x412, 3, 0x256);
    pp->Add(SCE_GS_ALPHA_2, alpha);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, m_tex0[1]);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(m_texid[1]));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    SmokeUVRect env;
    s32 id = m_texid[1];
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(id)];
    SmokeTex0 *source = (SmokeTex0 *)&info->tex0;
    env.tw = 1 << source->TW;
    env.th = 1 << source->TH;
    env.x = info->px / env.tw;
    env.y = info->py / env.th;
    env.w = Pw(manager->Index(id)) / env.tw;
    env.h = Ph(manager->Index(id)) / env.th;
    for (s32 i = 0; i < 2; i++, layer++) {
        f32 u = layer->v[0] * env.w;
        f32 v = layer->v[1] * env.h;
        r = pp->m_end;
        ((SmokeUV *)r)->u = u + m_texel[1][0].u;
        ((SmokeUV *)r)->v = v + m_texel[1][0].v;
        ((SmokeUV *)r)->q = 1.0f;
        ee_copy_qword(&r[2], &start[2]);
        r += 3;
        ((SmokeUV *)r)->u = u + m_texel[1][1].u;
        ((SmokeUV *)r)->v = v + m_texel[1][1].v;
        ((SmokeUV *)r)->q = 1.0f;
        ee_copy_qword(&r[1], rgba);
        r[1].word[3] = 0;
        ee_copy_qword(&r[2], &start[5]);
        r += 3;
        FinishLayer(pp, r, 3, 0x412, 0x256);
    }
    return true;
}

extern "C" bool func_002C6048(CParticleSmokeB *p, CGifPacket *pp, s32 *color, unsigned long alpha) {
    ParticleMatrix lsm;
    u16 opacity = p->alpha;
    f32 scale = p->zoom;
    // The first ALPHA_2 write uses the packet cursor fetched at 0x002C6094.
    CGifPacket::CData *first = pp->m_end;
    sceVu0IVECTOR rgba;
    ee_copy_qword(rgba, color);
    rgba[3] = opacity >> 8;
    ee_unit_matrix(lsm.Get());
    lsm.Get()[2][2] = lsm.Get()[1][1] = lsm.Get()[0][0] = scale;
    ee_mul_matrix(lsm.Get(), camrev, lsm.Get());
    ee_translate_matrix(lsm.Get(), lsm.Get(), p->pos);
    ee_mul_matrix(lsm.Get(), GameGbl.wsm, lsm.Get());

    return ((SmokeModel *)0x70003000)->MakePacket2(pp, first, lsm.Get(), rgba, p->stq, alpha);
}

extern "C" void func_002C6B60(SmokeObject *work, f32 radius, s32 count, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha) {
    work->radius = radius;
    work->fade = fade;
    f32 *src = speed;
    ee_copy_qword(work->speed, src);
    work->zoom = zoom;
    work->dzoom = dzoom;
    work->count = count;
    work->frame = 0;
    ee_copy_qword(work->color, color);
    work->alpha = alpha;
}

extern "C" void func_002C6BA0(SmokePool *, OBJWORK *objw) {
    objw->bun0 = 1;
}

extern "C" CParticleSmokeB *func_002C8AB0(ParticleStorage<CParticleSmokeB> *, CParticleSmokeB *);
extern "C" void func_002C8A58(OBJWORK *);

extern "C" void func_002C6BB0(SmokeObject *work, OBJWORK *objw) {
    s32 count = 0;
    SmokePool::iterator first = SmokePool::iterator(work->begin) + (-1);
    for (CParticleSmokeB *p = func_002C89A8(work, first); p; p = func_002C89A8(work, p)) {
        count += p->Func();
    }
    if (!count) {
        func_002C8A58(objw);
        PtEffectManager::Instance()->SearchAndDelete(objw);
    }
}

static inline CParticleSmokeB *ReserveSmoke(SmokeObject *work) {
    ParticleStorage<CParticleSmokeB> *pool = (ParticleStorage<CParticleSmokeB> *)work;
    ParticleStorage<CParticleSmokeB>::Cursor start = pool->data;
    return func_002C8AB0(pool, start);
}

template <int index>
static inline void InitLayer(CParticleSmokeB *p, f32 range) {
    f32 lo = -range;
    f32 span = range - lo;
    f32 du = lo + span * abFRand();
    f32 dv = lo + span * abFRand();
    p->stq[index].v[0] = 1.0f;
    p->stq[index].v[1] = 1.0f;
    p->stq[index].v[2] = du;
    p->stq[index].v[3] = dv;
}

static inline void InitSmoke(SmokeObject *work, CParticleSmokeB *p, bool flicker) {
    p->dzoom = (abFRand() + 1.0) * work->zoom;
    p->alpha = work->color[3] << 8;
    p->fade = flicker ? work->fade + abRand() % (work->fade * 2) : work->fade;
    InitLayer<0>(p, work->dzoom);
    InitLayer<1>(p, work->dzoom);
}

static inline void PlaceSmoke(SmokeObject *work, CParticleSmokeB *p, sceVu0FVECTOR delta) {
    delta[0] = abFRand() - 0.5f;
    delta[1] = abFRand() - 0.5f;
    delta[2] = abFRand() - 0.5f;
    delta[3] = 0.0f;
    ee_scale_xyzw(p->pos, delta, work->radius);
}

extern "C" void func_002C6C60(SmokeObject *work, OBJWORK *objw) {
    CParticleSmokeB *p;
    if (--work->frame > 0) {
        goto advance;
    }
    work->frame = 4;
    p = ReserveSmoke(work);
    sceVu0FVECTOR delta;
    if (p) {
        PlaceSmoke(work, p, delta);
        ee_add_xyzw(p->pos, p->pos, objw->posi);
        ee_copy_qword(p->speed, work->speed);
        p->decay = 1.0f;
        p->zoom = 0.0f;
        InitSmoke(work, p, false);
    }
    if (--work->count < 0 && objw) {
        objw->bun0 = 2;
    }
advance:
    for (CParticleSmokeB *it = func_002C89A8(work, SmokePool::iterator(work->begin) + (-1));
         it; it = func_002C89A8(work, it)) {
        it->Func();
    }
}

extern "C" void func_002C7020(SmokeObject *work, OBJWORK *) {
    CGifPacket pack;
    s32 flip = 0;
    *(SmokeModel *)0x70003000 = *D_3FC014;
    pack.Init((void *)(0x70000000 + flip * 0x1800));
    CGifPacket *pp = &pack;
    SmokePool::iterator first = SmokePool::iterator(work->begin) + (-1);
    for (CParticleSmokeB *p = func_002C89A8(work, first); p; p = func_002C89A8(work, p)) {
        ResetPacket(pp, flip);
        if (func_002C6048(p, pp, work->color, work->alpha)) {
            flip ^= 1;
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
        }
    }
    ResetPacket(pp, flip);
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_002C73A0(SmokeObject *work, OBJWORK *objw) {
    for (s32 i = 0; i < work->count; i++) {
        CParticleSmokeB *p = ReserveSmoke(work);
        if (p) {
            sceVu0FVECTOR delta;
            PlaceSmoke(work, p, delta);
            ee_add_xyzw(p->pos, p->pos, objw->posi);
            ee_copy_qword(p->speed, work->speed);
            p->decay = 1.0f;
            p->zoom = 30.0f;
            InitSmoke(work, p, false);
        }
    }
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void func_002C7720(SmokeObject *work, f32 radius, f32 *direction, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha) {
    work->radius = radius;
    work->fade = fade;
    ee_copy_qword(work->direction, direction);
    work->zoom = zoom;
    work->dzoom = dzoom;
    ee_copy_qword(work->speed, speed);
    ee_copy_qword(work->color, color);
    work->alpha = alpha;
}

static inline void RotateX(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 neg = -sn;
    f32 cs = _cos(angle);
    ee_rotation_x(rot, cs, neg, sn);
    ee_mul_matrix(dst, rot, src);
}

static inline void RotateY(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
    sceVu0FMATRIX rot;
    f32 sn = _sin(angle);
    f32 neg = -sn;
    f32 cs = _cos(angle);
    ee_rotation_y(rot, cs, neg, sn);
    ee_mul_matrix(dst, rot, src);
}

extern "C" void func_002C7760(SmokeObject *work, OBJWORK *objw) {
    ee_copy_qword((f32 *)0x700030D0, work->direction);
    sceVu0FVECTOR *scratch = (sceVu0FVECTOR *)0x70000000;
    scratch[0x30E][1] = _atan2(scratch[0x30D][0],
                               _sqrt(scratch[0x30D][1] * scratch[0x30D][1] + scratch[0x30D][2] * scratch[0x30D][2]));
    scratch[0x30E][0] = -_atan2(scratch[0x30D][1], scratch[0x30D][2]);
    sceVu0FVECTOR *mat = (sceVu0FVECTOR *)0x70003090;
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70003090);
    mat[0][0] = (*(sceVu0FMATRIX *)0x70003090)[1][1] = (*(sceVu0FMATRIX *)0x70003090)[2][2] =
        (work->speed[0] + work->speed[1] + work->speed[2]) * (1.0f / 3.0f);
    RotateY(*(sceVu0FMATRIX *)0x70003090, *(sceVu0FMATRIX *)0x70003090, scratch[0x30E][1]);
    RotateX(*(sceVu0FMATRIX *)0x70003090, *(sceVu0FMATRIX *)0x70003090, scratch[0x30E][0]);
    f32 angle = -M_PIf;
    for (s32 i = 0; i < 32; i++) {
        CParticleSmokeB *p = ReserveSmoke(work);
        if (p) {
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ((f32 *)0x700030D0)[0] = sn;
            ((f32 *)0x700030D0)[1] = cs;
            ((f32 *)0x700030D0)[2] = 0.0f;
            ((f32 *)0x700030D0)[3] = 1.0f;
            ee_apply_matrix(p->speed, *(sceVu0FMATRIX *)0x70003090, ((f32 *)0x700030D0));
            ee_scale_xyzw(((f32 *)0x700030D0), p->speed, 15.0f);
            ee_add_xyzw(p->pos, objw->posi, ((f32 *)0x700030D0));
            p->decay = 1.0f;
            p->zoom = 0.0f;
            InitSmoke(work, p, false);
        }
        angle += M_PIf / 16.0f;
    }
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void func_002C7D40(SmokeE *work, f32 radius, s32 count, f32 zoom, f32 dzoom, f32 *speed, s32 *color, s32 fade, unsigned long alpha, f32 *offset) {
    func_002C6B60(work, radius, count, zoom, dzoom, speed, color, fade, alpha);
    work->offset = offset;
    work->timer = 0;
}

extern "C" void func_002C7D78(SmokeE *work, OBJWORK *objw) {
    CParticleSmokeB *p;
    if (--work->timer >= 0) {
        goto advance;
    }
    work->timer = 3;
    p = ReserveSmoke(work);
    sceVu0FVECTOR delta;
    if (p) {
        PlaceSmoke(work, p, delta);
        if (work->offset) {
            ee_add_xyzw(p->pos, p->pos, work->offset);
        } else {
            ee_add_xyzw(p->pos, p->pos, objw->posi);
        }
        ee_copy_qword(p->speed, work->speed);
        p->decay = 0.98f;
        p->zoom = 30.0f;
        InitSmoke(work, p, true);
    }
advance:
    for (CParticleSmokeB *it = func_002C89A8(work, SmokePool::iterator(work->begin) + (-1));
         it; it = func_002C89A8(work, it)) {
        it->Func();
    }
}

extern "C" void func_002C8B40(ParticleStorage<CParticleSmokeB> *, s32);
extern "C" void func_002C8C08(OBJWORK *);
extern "C" unsigned long gs_alpha[3];

template <class T, int id>
struct SmokeCreator {
    static bool Create(OBJWORK *&objw, T *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (T *)getmem(sizeof(T));
        objw->stat0 = 6;
        objw->stat1 = id;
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
};

extern "C" void func_002C8C18(OBJWORK *);
extern "C" void func_002C8C28(OBJWORK *);
extern "C" void func_002C8C38(OBJWORK *);

extern "C" void func_002C8168(f32 *pos, f32 *area, f32 scale, s32 life) {
    OBJWORK *objw;
    SmokeObject *work;
    if (SmokeCreator<SmokeObject, 5>::Create(objw, work, pos)) {
        objw->dreff = func_002C8C38;
        objw->drmiref = func_002C8C38;
        sceVu0FVECTOR speed;
        speed[0] = 0;
        speed[1] = -2.0f;
        speed[2] = 0;
        speed[3] = 0;
        sceVu0IVECTOR color;
        color[0] = 48;
        color[1] = 48;
        color[2] = 48;
        color[3] = 128;
        func_002C6B60(work, (area[0] + area[1] + area[2]) * (1.0f / 3.0f), life, scale, 0.1f, speed, color, 288, 0x52);
        func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, life);
    }
}

extern "C" OBJWORK *_abSetSmokeC2(f32 *pos, f32 *speed, f32 scale, s32 count, s32 *color, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeObject *work;
    if (!SmokeCreator<SmokeObject, 6>::Create(objw, work, pos)) {
        return NULL;
    }
    objw->dreff = func_002C8C28;
    objw->drmiref = func_002C8C28;
    func_002C6B60(work, scale * 12.0f, count, scale, 0.1f, speed, color, (s32)((f32)color[3] / life * 256.0f), gs_alpha[mode]);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, count);
    return objw;
}

extern "C" OBJWORK *func_002C87E8(f32 *, f32 *, f32, s32 *, s32, s32);

extern "C" void func_002C8440(f32 *posi) {
    sceVu0FVECTOR speed;
    speed[0] = 0;
    speed[1] = -0.5f;
    speed[2] = 0;
    speed[3] = 0;
    sceVu0IVECTOR color;
    color[0] = 32;
    color[1] = 32;
    color[2] = 32;
    color[3] = 128;
    _abSetSmokeC2(posi, speed, 1.5f, 4, color, 114, 0);
}

extern "C" void func_002C84A8(f32 *posi, s32 *color, f32 len) {
    sceVu0FVECTOR speed;
    speed[0] = 0;
    speed[1] = -0.5f;
    speed[2] = 0;
    speed[3] = 0;
    _abSetSmokeC2(posi, speed, len * 0.5f, 1, color, 36, 0);
}

extern "C" OBJWORK *func_002C84F8(f32 *pos, f32 *direction, f32 scale, s32 *color, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeObject *work;
    if (!SmokeCreator<SmokeObject, 7>::Create(objw, work, pos)) {
        return NULL;
    }
    s32 fade = (s32)((f32)((CIVector *)color)->a / life * 256.0f);
    objw->dreff = func_002C8C18;
    objw->drmiref = func_002C8C18;
    sceVu0FVECTOR speed;
    CFVector *v = (CFVector *)speed;
    v->x = v->y = v->z = -scale;
    func_002C7720(work, 0, direction, scale * 1.5f, 0.1f, speed, color, fade, gs_alpha[mode]);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, 32);
    return objw;
}

extern "C" void func_002C8680(f32 *posi, f32 *direction) {
    func_002C8440(posi);
    sceVu0IVECTOR color;
    color[0] = 64;
    color[1] = 64;
    color[2] = 64;
    color[3] = 96;
    func_002C84F8(posi, direction, 1.0f, color, 85, 0);
}

extern "C" void func_002C86E8(f32 *posi, f32 power) {
    sceVu0FVECTOR direction;
    direction[0] = 0;
    direction[1] = -1.0f;
    direction[2] = 0;
    direction[3] = 1.0f;
    sceVu0IVECTOR color;
    color[0] = 48;
    color[1] = 48;
    color[2] = 48;
    color[3] = (s32)((1.0f - (1.0f - power) * 0.7f) * 96.0f);
    func_002C84F8(posi, direction, power, color, 120 + (s32)((power - 1.0f) * 150.0f), 0);
}

extern "C" OBJWORK *func_002C8780(f32 *posi) {
    sceVu0FVECTOR speed;
    speed[0] = 8;
    speed[1] = -4;
    speed[2] = 0;
    speed[3] = 0;
    sceVu0IVECTOR color;
    color[0] = 32;
    color[1] = 32;
    color[2] = 32;
    color[3] = 128;
    return func_002C87E8(posi, speed, 2.5f, color, 320, 1);
}

extern "C" OBJWORK *func_002C87F8(f32 *, f32 *, f32, s32 *, f32, s32, s32);

extern "C" OBJWORK *func_002C87E8(f32 *pos, f32 *speed, f32 scale, s32 *color, s32 life, s32 mode) {
    // Retail tail-jumps at 0x002C87EC. The caller at 0x002A81C0
    // consumes the result left in v0. Falling through is undefined in C++.
    func_002C87F8(pos, speed, scale, color, 0.1f, life, mode);
}

extern "C" OBJWORK *func_002C87F8(f32 *pos, f32 *speed, f32 scale, s32 *color, f32 dzoom, s32 life, s32 mode) {
    OBJWORK *objw;
    SmokeE *work;
    if (!SmokeCreator<SmokeE, 8>::Create(objw, work, pos)) {
        return NULL;
    }
    objw->dreff = func_002C8C08;
    objw->drmiref = func_002C8C08;
    func_002C7D40(work, 0.0f, 80, scale, dzoom, speed, color, (s32)((f32)color[3] / life * 256.0f), gs_alpha[mode], pos);
    func_002C8B40((ParticleStorage<CParticleSmokeB> *)work, 80);
    return objw;
}

extern "C" void func_002C8978(OBJWORK *objw) {
    if (objw) {
        objw->bun0 = 2;
    }
}

extern "C" void abLocateSmokeE(OBJWORK *objw, f32 *pos) {
    ee_copy_qword(objw->posi, pos);
}

extern "C" CParticleSmokeB *func_002C89A8(SmokePool *pool, CParticleSmokeB *top) {
    return pool->Next(top);
}

extern "C" void func_002C89F8(void *data) {
    freemem(data);
}

extern "C" void func_002C8A00(WorkList::Node *node) {
    ClearPool<func_002AADE8>(node);
}

extern "C" void func_002C8A48(void *data) {
    freemem(data);
}

extern "C" void func_002C8A50(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002C8A58(OBJWORK *objw) {
    if (objw) {
        void *work = objw->work;
        func_002AADF0(work);
        func_002C8A48(work);
        abEraseObjwork(objw);
    }
}

extern "C" CParticleSmokeB *func_002C8AB0(ParticleStorage<CParticleSmokeB> *pool, CParticleSmokeB *top) {
    ParticleStorage<CParticleSmokeB>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleSmokeB *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    addr->m_stat0 = 1;
    return addr;
}

extern "C" void func_002C8B40(ParticleStorage<CParticleSmokeB> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" void func_002C8C08(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C18(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C28(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

extern "C" void func_002C8C38(OBJWORK *objw) {
    func_002C7020((SmokeObject *)objw->work, objw);
}

// 0x002C8C48 returns gp - 0x18B8. Only the address is known.
extern "C" u8 D_3FC7B8;

extern "C" void *func_002C8C48() {
    return &D_3FC7B8;
}

extern "C" void func_002C8C58(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002C8CF8(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002C8D18(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
