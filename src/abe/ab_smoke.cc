#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include "abe/ab_mfifo.h"
#include "abe/ab_ripple_draw.h"

#include <ee_vu0.h>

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
    u8 unk10[0x60];

    void Free() {
        if (data.ptr) {
            ntl::allocator<CParticle>::deallocate((CParticle *)data.ptr);
        }
        data = end = NULL;
        capacity = 0;
    }
};

extern "C" {
void func_002C5708(CWorkSmokeA *);
void func_002C58B8(OBJWORK *);

void func_002C33D0(OBJWORK *) {
}

void func_002C33D8(OBJWORK *);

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

typedef ParticleSlot<0x30> SmokeSlot;

SmokeSlot *func_002C3D68(ParticlePool<SmokeSlot> *pool, SmokeSlot *top) {
    return pool->Next(top);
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

void func_002C58B8(OBJWORK *objw) {
    objw->stat0 = 0;
}
}

template<class T> void ntl::allocator<T>::deallocate(T *p) {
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
