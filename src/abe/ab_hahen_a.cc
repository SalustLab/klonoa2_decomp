#include <ee_ftoi0.h>
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_packet.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_worklist.h"
#include "abe/ab_random.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
void func_0026F7C0(void *);
void func_0026F7C8(void *);

struct HahenParticle : CObject {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vel;
    sceVu0FVECTOR rot;
};

struct HahenWork : ParticleStorage<HahenParticle> {
    sceVu0FVECTOR color;
    f32 gravity;
    s16 timer;
    HahenParticle *First();
};

typedef ParticlePool<HahenParticle>::iterator HahenCursor;
HahenParticle *func_0026F6C8(ParticlePool<HahenParticle> *, HahenParticle *);

inline HahenParticle *HahenWork::First() {
    return func_0026F6C8((ParticlePool<HahenParticle> *)this, HahenCursor(data) + (-1));
}

HahenParticle *func_0026F638(HahenWork *pool, HahenParticle *top);

static inline HahenParticle *SearchHahen(HahenWork *work) {
    return func_0026F638(work, HahenCursor(work->data));
}

static inline f32 HahenRand(f32 lo, f32 hi) {
    return lo + abFRand() * (hi - lo);
}

static inline void InitHahen(HahenWork *work, OBJWORK *objw) {
    for (s32 i = 0; i < 32; i++) {
        HahenParticle *p = SearchHahen(work);
        if (p) {
            sceVu0FVECTOR vrand;
            vrand[0] = abFRand() * 2.0f - 1.0f;
            vrand[1] = -abFRand();
            vrand[2] = abFRand() * 2.0f - 1.0f;
            vrand[3] = 1.0f;
            const f32 *v1 = objw->posi;
            f32 *v0 = p->pos;
            ee_copy_qword_output(v0, v1);
            ee_scale_xyzw(p->vel, vrand, 12.0f);
            f32 x = HahenRand(-M_PIf, M_PIf);
            f32 y = HahenRand(-M_PIf, M_PIf);
            f32 z = HahenRand(-M_PIf, M_PIf);
            p->rot[0] = x;
            p->rot[1] = y;
            p->rot[2] = z;
        }
    }
}

void func_0026EE48(OBJWORK *objw) {
    InitHahen((HahenWork *)objw->work, objw);
    objw->bun0 = 1;
}

void func_0026F0B0(OBJWORK *objw) {
    HahenWork *work = (HahenWork *)objw->work;
    if (--work->timer <= 0 && objw) {
        objw->bun0 = 2;
    }
    HahenParticle *p = work->First();
    for (; p; p = func_0026F6C8((ParticlePool<HahenParticle> *)work, p)) {
        f32 gravity = work->gravity;
        ee_add_xyzw(p->pos, p->pos, p->vel);
        p->vel[1] += gravity;
        sceVu0FVECTOR step;
        step[0] = 0.1f;
        step[1] = 0.1f;
        step[2] = 0.1f;
        step[3] = 0.0f;
        ee_add_xyzw(p->rot, p->rot, step);
        if (p->rot[0] > M_PIf) {
            p->rot[0] -= M_TWOPIf;
        }
        if (p->rot[1] > M_PIf) {
            p->rot[1] -= M_TWOPIf;
        }
        if (p->rot[2] > M_PIf) {
            p->rot[2] -= M_TWOPIf;
        }
    }
}

void func_0026F1F0(OBJWORK *objw) {
    WorkList::Node *work = (WorkList::Node *)objw->work;
    ClearPool<func_0026F7C8>(work);
    func_0026F7C0(work);
    abEraseObjwork(objw);
}

void abObjHahenA(OBJWORK *objw) {
    static void (*table[])(OBJWORK *) = {func_0026EE48, func_0026F0B0, func_0026F1F0};
    table[objw->bun0](objw);
}
}

extern "C" void func_0026E4A8(OBJWORK *);
extern "C" void func_0026F720(HahenWork *, s32);

extern "C" void abSetHahenA(sceVu0FVECTOR pos, sceVu0FVECTOR color, f32 gravity) {
    OBJWORK source;
    source.posi[0] = pos[0];
    source.posi[1] = pos[1];
    source.posi[2] = pos[2];
    source.posi[3] = 1.0f;
    HahenWork initial;
    initial.data = initial.end = (HahenParticle *)NULL;
    initial.capacity = 0;
    HahenWork *init = &initial;
    ee_copy_qword(initial.color, color);
    initial.gravity = gravity;
    init->timer = 120;
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw) {
        HahenWork *work = (HahenWork *)getmem(sizeof(HahenWork));
        objw->stat0 = 6;
        objw->work = work;
        objw->stat1 = 16;
        objw->bun0 = 0;
        ee_copy_qword(objw->posi, source.posi);
        f32 *spd = objw->spd;
        SETVEC(spd, 0.0f, 0.0f, 0.0f, 0.0f);
        f32 *rot = objw->rot;
        SETVEC(rot, 0.0f, 0.0f, 0.0f, 0.0f);
        *work = initial;
        func_0026F720(work, 32);
        objw->draw = func_0026E4A8;
        objw->drmir = NULL;
        objw->dreff = NULL;
    }
    if (initial.data) {
        func_0026F7C8(initial.data);
    }
    initial.data = initial.end = (HahenParticle *)NULL;
    initial.capacity = 0;
}

struct HahenVector {
    f32 x, y, z, w;
    HahenVector() {}
};

struct __attribute__((aligned(16))) HahenMatrix {
    HahenVector rows[4];
    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

struct HahenModel {
    u8 unk00[0x10];
    sceVu0FVECTOR point[4];
    sceVu0FVECTOR uv[4];
    unsigned long tex0;
    u8 unk98[8];
    s16 texid;

    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

struct HahenUV {
    f32 x, y, w, h, tw, th;

    void Init(s32 id) {
        TEXINFO *info = &texinfo[id];
        unsigned long tex = *(volatile unsigned long *)&info->tex0;
        tw = 1 << ((tex >> 26) & 15);
        th = 1 << ((tex >> 30) & 15);
        x = info->px / tw;
        y = info->py / th;
        w = Pw(id) / tw;
        h = Ph(id) / th;
    }
};

extern HahenModel *D_3FC61C;
extern HahenModel *D_3FC620;

struct HahenPacket : CGifPacket {
    HahenPacket(void *buffer) { Init(buffer); }

    void Reset(void *buffer) {
        m_buf = (CData *)buffer;
        m_end = m_buf + 2;
        m_giftag1 = m_giftag0 = m_buf + 1;
    }
};

static inline bool MakePacket(HahenModel *model, CGifPacket *pp, HahenMatrix &mtx, s32 *color) {
    struct Regs {
        sceVu0FVECTOR uv;
        sceVu0IVECTOR rgba, xyz;
    };
    bool visible = false;
    Regs *regs = (Regs *)pp->m_end;
    for (s32 i = 0; i < 4; regs++, i++) {
        ee_copy_qword(regs->uv, model->uv[i]);
        ee_copy_qword(regs->rgba, color);
        s32 *v = regs->xyz;
        abVu0RotTransPers(v, mtx.Get(), model->point[i], 0);
        v[3] = 0;
        if (((v[0] | v[1] | (v[2] >> 4)) >> 16) != 0) return false;
        if (model->Visible(v)) visible = true;
    }
    if (visible) {
        pp->m_end = (CGifPacket::CData *)regs;
        pp->Terminate(0x412, 3, 0x304);
    }
    return visible;
}

extern "C" void func_0026E4A8(OBJWORK *objw) {
    HahenWork *work = (HahenWork *)objw->work;
    s32 current = 1;
    void *buffer[2] = {(void *)0x70000000, (void *)0x70001000};
    HahenPacket pack(buffer[0]);
    pack.Add(SCE_GS_ALPHA_2, 0x48);
    pack.Add(SCE_GS_ZBUF_2, 0x0A00008C);
    pack.Add(SCE_GS_TEST_2, 0x70000);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    HahenPacket *pp = &pack;
    HahenParticle *p = func_0026F6C8((ParticlePool<HahenParticle> *)work, HahenCursor(work->data) + (-1));
    for (; p; p = func_0026F6C8((ParticlePool<HahenParticle> *)work, p)) {
        pp->Reset(buffer[current]);
        sceVu0IVECTOR color;
        HahenMatrix mat;
        // Keep the source address loop-invariant through the three rotations.
        f32 *const tint = work->color;
        ee_unit_matrix(mat.Get());
        mat.rows[0].x = mat.rows[1].y = mat.rows[2].z = 4.0f;
        f32 *v = p->rot;
        sceVu0FMATRIX tmp;
        sceVu0FVECTOR *dst = mat.Get();
        sceVu0FVECTOR *src = mat.Get();
        sceVu0FVECTOR *rot = tmp;
        f32 angle = v[2];
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
        angle = v[1];
        sn = _sin(angle);
        cs = _cos(angle);
        ee_rotation_y(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, dst);
        angle = v[0];
        sn = _sin(angle);
        cs = _cos(angle);
        ee_rotation_x(rot, cs, -sn, sn);
        ee_mul_matrix(dst, rot, dst);
        ee_translate_matrix(mat.Get(), mat.Get(), p->pos);
        ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());
        f32 *fv = tint;
        ee_ftoi0(color, fv);
        if (MakePacket(D_3FC620, pp, mat, color)) {
            current ^= 1;
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
        }
    }
    pp->Reset(buffer[current]);
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void abInitHahenA(s8 *buffer) {
    HahenModel *model = (HahenModel *)getBuff(1, sizeof(HahenModel), NULL, NULL);
    D_3FC61C = model;
    D_3FC620 = model;
    model->texid = 21;
    s32 id = CTexManager::m_instance.Index(21);
    // Retail loads TEX0 once for the model and again for the texture dimensions.
    model->tex0 = *(volatile unsigned long *)&texinfo[id].tex0;
    HahenUV uv;
    uv.Init(id);
    f32 w = uv.w;
    f32 h = uv.h;
    {
        f32 x = uv.x + 0.0f;
        f32 y = uv.y + 0.0f;
        model->uv[0][0] = x;
        model->uv[0][1] = y;
        model->uv[0][2] = 1.0f;
    }
    {
        f32 x = uv.x + w;
        f32 y = uv.y + 0.0f;
        model->uv[1][0] = x;
        model->uv[1][1] = y;
        model->uv[1][2] = 1.0f;
    }
    {
        f32 x = uv.x + 0.0f;
        f32 y = uv.y + h;
        model->uv[2][0] = x;
        model->uv[2][1] = y;
        model->uv[2][2] = 1.0f;
    }
    {
        f32 x = uv.x + w;
        f32 y = uv.y + h;
        model->uv[3][0] = x;
        model->uv[3][1] = y;
        model->uv[3][2] = 1.0f;
    }
    model->point[0][0] = -0.5f;
    model->point[0][1] = -0.5f;
    model->point[0][2] = 0.0f;
    model->point[0][3] = 1.0f;
    model->point[1][0] = 0.5f;
    model->point[1][1] = -0.5f;
    model->point[1][2] = 0.0f;
    model->point[1][3] = 1.0f;
    model->point[2][0] = -0.5f;
    model->point[2][1] = 0.5f;
    model->point[2][2] = 0.0f;
    model->point[2][3] = 1.0f;
    model->point[3][0] = 0.5f;
    model->point[3][1] = 0.5f;
    model->point[3][2] = 0.0f;
    model->point[3][3] = 1.0f;
}

extern "C" {
HahenParticle *func_0026F638(HahenWork *pool, HahenParticle *top) {
    ParticleStorage<HahenParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    HahenParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

HahenParticle *func_0026F6C8(ParticlePool<HahenParticle> *pool, HahenParticle *top) {
    return pool->Next(top);
}

void func_0026F718(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_0026F720(HahenWork *work, s32 n) {
    work->Reset(n);
}

void func_0026F7C0(void *work) {
    freemem(work);
}

void func_0026F7C8(void *data) {
    freemem(data);
}
}

extern "C" void func_0026F7D0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_0026F870(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0026F890(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
