#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_mfifo.h"
#include "abe/ab_ripple_draw.h"

#include "abe/ab_random.h"
#include <ee_vu0.h>
#include <ee_ftoi0.h>
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
}

class CParticle;

// The iterator steps by 0x60 at 0x002C5728. The expiry flag is at offset zero.
struct SmokeParticle : CObject {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR accel;
    s16 life;
    s16 alpha;
    u8 unk44[0xC];
    f32 scale;
    f32 dscale;
    f32 rot;
    f32 drot;
};

namespace ntl {
template<class T> struct allocator {
    static void deallocate(T *p);
};
}

template <> void ntl::allocator<CParticle>::deallocate(CParticle *);

struct CWorkSmokeA {
    struct Cursor {
        SmokeParticle *ptr;
        Cursor(const Cursor &i) : ptr(i.ptr) {}
        Cursor() {}
        Cursor operator=(SmokeParticle *p) { ptr = p; return *this; }
    };
    Cursor data;
    Cursor end;
    s32 capacity;
    Cursor available;
    s16 life;
    s16 life_range;
    s16 rate;
    s16 enabled;
    f32 radius;
    sceVu0IVECTOR color;
    sceVu0FVECTOR speed;
    sceVu0FVECTOR speed_range;
    sceVu0FVECTOR accel;
    sceVu0FVECTOR accel_range;

    void Free() {
        if (data.ptr) {
            ntl::allocator<CParticle>::deallocate((CParticle *)data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

template <> void Heap::Delete<CWorkSmokeA>(CWorkSmokeA *);

template <> class CObjwork<CParticle> : public ParticleStorage<SmokeParticle> {
public:
    void Reset(s32 n);
};

extern "C" {
SmokeParticle *func_002C5828(ParticleStorage<SmokeParticle> *, SmokeParticle *);
void func_002C0DD8(OBJWORK *);
void func_002C5708(CWorkSmokeA *);
void func_002C58B8(OBJWORK *);

void func_002C33D0(OBJWORK *) {
}

static inline SmokeParticle *ReserveSmoke(CWorkSmokeA *work) {
    CWorkSmokeA::Cursor start = work->data;
    return func_002C5828((ParticleStorage<SmokeParticle> *)work, start.ptr);
}

void func_002C33D8(OBJWORK *objw) {
    CWorkSmokeA *work = (CWorkSmokeA *)objw->work;
    if (work->enabled) {
        sceVu0FVECTOR delta;
        sceVu0IVECTOR offset;
        ee_sub_xyzw(delta, GameGbl.cam.posi, objw->posi);
        ee_ftoi0(offset, delta);
        s32 x = offset[0];
        s32 y = offset[1];
        s32 z = offset[2];
        s32 distance = x < 0 ? -x : x;
        distance += y < 0 ? -y : y;
        distance += z < 0 ? -z : z;
        s32 rate;
        if (distance < 1000) {
            rate = work->rate;
        } else {
            rate = work->rate - work->rate * (distance - 1000) / 8000;
        }
        if (abRand() % 256 < rate) {
            SmokeParticle *p = ReserveSmoke(work);
            if (p) {
                sceVu0FVECTOR v, random;
                f32 x = random[0] = abFRand() * 2.0f + (-1.0f);
                random[1] = abFRand();
                random[2] = abFRand() * 2.0f + (-1.0f);
                ee_copy_qword(p->pos, objw->posi);
                p->pos[0] += x * work->radius;
                p->pos[2] += random[2] * work->radius;
                ee_mul_xyzw(v, work->speed_range, random);
                ee_add_xyzw(p->speed, work->speed, v);
                ee_mul_xyzw(v, work->accel_range, random);
                ee_add_xyzw(p->accel, work->accel, v);
                p->life = work->life + abRand() % work->life_range;
                p->rot = abFRand() * M_TWOPIf + (-M_PIf);
                p->drot = abFRand() * 0.01f + (-0.005f);
                p->scale = (abFRand() * (1.0f - 0.6f) + 0.6f) * 180.0f;
                p->dscale = abFRand() * (0.25f - 0.05f) + 0.05f;
                p->alpha = 0;
            }
        }
        func_002C5708(work);
    }
}

void func_002C37A0(OBJWORK *objw) {
    CWorkSmokeA *work = (CWorkSmokeA *)objw->work;
    func_002C5708(work);
    work->Free();
    Heap::Delete(work);
    func_002C58B8(objw);
}

void abObjSmokeA(OBJWORK *objw) {
    static void (*table[])(OBJWORK *) = {func_002C33D0, func_002C33D8, func_002C37A0};
    table[objw->bun0](objw);
}

static inline void InitSmoke(CWorkSmokeA *work, sceVu0IVECTOR color, sceVu0FVECTOR speed, sceVu0FVECTOR speed_range,
                             sceVu0FVECTOR accel, sceVu0FVECTOR accel_range,
                             s16 life, s16 life_range, s16 rate, f32 radius) {
    ee_copy_qword(work->color, color);
    ee_copy_qword(work->speed, speed);
    ee_copy_qword(work->speed_range, speed_range);
    ee_copy_qword(work->accel, accel);
    ee_copy_qword(work->accel_range, accel_range);
    work->life = life;
    work->life_range = life_range;
    work->radius = radius;
    work->rate = rate;
}

OBJWORK *abSetSmokeA(sceVu0FVECTOR pos) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (!objw) {
        return NULL;
    }
    CWorkSmokeA *work = (CWorkSmokeA *)getmem(sizeof(CWorkSmokeA));
    objw->stat0 = 6;
    objw->stat1 = 4;
    objw->bun0 = 1;
    objw->work = work;
    ee_copy_qword(objw->posi, pos);
    objw->spd[0] = 0.0f;
    objw->spd[1] = 0.0f;
    objw->rot[0] = 0.0f;
    objw->rot[1] = 0.0f;
    objw->rot[2] = 0.0f;
    sceVu0IVECTOR color;
    sceVu0FVECTOR speed, speed_range, accel, accel_range;
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = 1;
    speed[0] = 0.4f;
    speed[1] = -1.2f;
    speed[2] = 0.0f;
    speed[3] = 0.0f;
    speed_range[0] = 0.1f;
    speed_range[1] = -0.3f;
    speed_range[2] = 0.2f;
    speed_range[3] = 0.0f;
    accel[0] = 0.0002f;
    accel[1] = 0.001f;
    accel[2] = 0.0002f;
    accel[3] = 0.0f;
    accel_range[0] = 0.0003f;
    accel_range[1] = 0.0f;
    accel_range[2] = 0.0f;
    accel_range[3] = 0.0f;
    InitSmoke(work, color, speed, speed_range, accel, accel_range, 320, 128, 16, 20.0f);
    ((CObjwork<CParticle> *)work)->Reset(30);
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = func_002C0DD8;
    return objw;
}

}

struct SmokeAModel {
    u8 unk00[0x10];
    sceVu0FVECTOR point[4];
    sceVu0FVECTOR uv[4];
    unsigned long tex0;
    u8 unk98[8];
    s16 texid;
};

struct SmokeAUV {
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

extern SmokeAModel *D_3FC7A4;
extern SmokeAModel *D_3FC7A8;

extern "C" void abInitSmokeA() {
    SmokeAModel *model = (SmokeAModel *)getBuff(1, sizeof(SmokeAModel), NULL, NULL);
    D_3FC7A4 = model;
    D_3FC7A8 = model;
    model->texid = 21;
    s32 id = CTexManager::m_instance.Index(21);
    // Retail loads TEX0 once for the model and again for the texture dimensions.
    model->tex0 = *(volatile unsigned long *)&texinfo[id].tex0;
    SmokeAUV uv;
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
typedef ParticleSlot<0x30> SmokeSlot;

void func_002C3C30(ParticleStorage<SmokeSlot> *pool, s32 n) {
    pool->Reset(n);
}

SmokeSlot *func_002C3CD8(ParticleStorage<SmokeSlot> *pool, SmokeSlot *top) {
    ParticleStorage<SmokeSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    SmokeSlot *addr = p;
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

SmokeSlot *func_002C3D68(ParticlePool<SmokeSlot> *pool, SmokeSlot *top) {
    return pool->Next(top);
}

void func_002C3DB8(ParticleStorage<SmokeSlot> *pool, s32 n) {
    pool->Reset(n);
}

SmokeSlot *func_002C3E60(ParticleStorage<SmokeSlot> *pool, SmokeSlot *top) {
    ParticleStorage<SmokeSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    SmokeSlot *addr = p;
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

void func_002C3EF0(ParticlePool<SmokeSlot> *pool, void *addr, ParticlePool<SmokeSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

SmokeSlot *func_002C3FF0(ParticlePool<SmokeSlot> *pool, SmokeSlot *top) {
    return pool->Next(top);
}

s32 func_002C4040(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

void func_002C55D0(void *p) {
    freemem(p);
}

void func_002C55D8(void *p) {
    freemem(p);
}

void func_002551C8(void *);
void func_002551D0(void *);

void func_002C55E0(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

SmokeParticle *func_002C56B8(ParticlePool<SmokeParticle> *pool, SmokeParticle *top) {
    return pool->Next(top);
}

void func_002C5708(CWorkSmokeA *work) {
    CWorkSmokeA::Cursor prev;
    CWorkSmokeA::Cursor start = work->data;
    prev.ptr = start.ptr - 1;
    SmokeParticle *p = func_002C56B8((ParticlePool<SmokeParticle> *)work, prev.ptr);
    while (p) {
        ee_add_xyzw(p->pos, p->pos, p->speed);
        ee_add_xyzw(p->speed, p->speed, p->accel);
        if (--p->life < 0) {
            p->Delete();
        }
        p->rot += p->drot;
        p->scale += p->dscale;
        if (p->rot > M_PIf) {
            p->rot -= M_TWOPIf;
        } else if (p->rot < -M_PIf) {
            p->rot += M_TWOPIf;
        }
        if (p->alpha < 128) {
            p->alpha += 4;
        }
        p = func_002C56B8((ParticlePool<SmokeParticle> *)work, p);
    }
}

SmokeParticle *func_002C5828(ParticleStorage<SmokeParticle> *pool, SmokeParticle *top) {
    ParticleStorage<SmokeParticle>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    SmokeParticle *addr = p;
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

void func_002C58B8(OBJWORK *objw) {
    objw->stat0 = 0;
}

}

void CObjwork<CParticle>::Reset(s32 n) {
    ParticleStorage<SmokeParticle>::Reset(n);
}

struct SmokeAVector {
    f32 x, y, z, w;

    void Set(f32 a, f32 b, f32 c, f32 d) {
        x = a;
        y = b;
        z = c;
        w = d;
    }
};

extern SmokeAVector D_65C2C0;
extern SmokeAVector D_65C2B0;
extern SmokeAVector D_65C2A0;
extern SmokeAVector D_65C290;

extern "C" void abObjSmokeA__ctor() {
    D_65C2C0.Set(-20.0f, -800.0f, -111.0f, 0.0f);
    D_65C2B0.Set(550.0f, 0.0f, 230.0f, 0.0f);
    D_65C2A0.Set(-10.0f, -400.0f, -56.0f, 0.0f);
    D_65C290.Set(275.0f, 0.0f, 115.0f, 0.0f);
}

template <> void Heap::Delete<CWorkSmokeA>(CWorkSmokeA *work) {
    freemem(work);
}

template <> void ntl::allocator<CParticle>::deallocate(CParticle *p) {
    freemem(p);
}

struct CGifPacketMfifo : CGifPacket {
    void SendFromSPAD();
};

void CGifPacketMfifo::SendFromSPAD() {
    m_buf->quad = 0;
    m_buf->word[0] = (m_end - m_buf - 2) | 0x10000000;
    FlushCache(0);
    abMfifoSend(m_buf, m_end - m_buf - 1);
}

// Local copies of CGifPacket::SendFromSPAD and CGifPacket::Init.
extern "C" void func_002C5A98(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002C5B38(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002C5B58(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void abVu0OuterProduct(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
