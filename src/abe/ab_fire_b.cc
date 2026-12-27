#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "sdk/ee_qword.h"
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

typedef ParticleSlot<0x50> FireParticle;
typedef ParticleSlot<0x30> FireSlot;

class CObjFireB {
    u8 m_data[0xF0] __attribute__((aligned(16)));

public:
    static bool Create(OBJWORK *&objw, CObjFireB *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjFireB *)getmem(sizeof(CObjFireB));
        objw->stat0 = 6;
        objw->stat1 = 3;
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

typedef void (CObjFireB::*FireAction)(OBJWORK *);
extern FireAction D_3BC780[3];

extern "C" {
void func_0026BE38(OBJWORK *);
void func_0026BEA0(void *);
s32 func_00269200(ParticlePool<FireParticle> *, OBJWORK *);
OBJWORK *func_00268EA0(f32 *, f32 *, f32, f32, s32 *);
void func_00268530(void *, f32, f32);

OBJWORK *func_00268E40(f32 *pos) {
    sceVu0FVECTOR direction;
    sceVu0IVECTOR color;
    direction[0] = 0;
    direction[1] = -1.0f;
    direction[2] = 0;
    direction[3] = 0;
    color[0] = 255;
    color[1] = 96;
    color[2] = 64;
    return func_00268EA0(pos, direction, 100.0f, 20.0f, color);
}

void func_0026BE90(OBJWORK *);
void func_002685F8(CObjFireB *, OBJWORK *, f32 *, f32 *, f32, f32, s32 *, s32);

OBJWORK *func_00268EA0(f32 *pos, f32 *direction, f32 size, f32 speed, s32 *color) {
    OBJWORK *objw;
    CObjFireB *work;
    if (CObjFireB::Create(objw, work, pos)) {
        objw->dreff = func_0026BE90;
        objw->drmiref = func_0026BE90;
        func_002685F8(work, objw, pos, direction, size, speed, color, 1);
    }
    // Retail reaches this store even if SearchOBJWORK fails (0x00268F48).
    objw->bun0 = 1;
    return objw;
}

void func_00268FB8(OBJWORK *objw) {
    if (objw) {
        objw->bun0 = 2;
    }
}

void func_00268FD0(OBJWORK *objw, f32 value) {
    func_00268530(objw->work, value, objw->freg2);
}


void abObjFireB(OBJWORK *objw) {
    func_0026BE38(objw);
}

void func_002690B0(ParticlePool<FireParticle> *pool, void *addr, ParticlePool<FireParticle> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireParticle *func_002691B0(ParticlePool<FireParticle> *pool, FireParticle *top) {
    return pool->Next(top);
}
}

#include "abe/ab_particle_draw.h"

extern "C" {
extern void *D_3FBEB8;
void func_0025E7A0(CGifPacket *, void *);
bool func_0025EB48(void *, void *, void *, CGifPacket *);
}

struct FireBDraw {
    typedef FireParticle Particle;
    typedef void ModelType;
    struct Pool : ParticlePool<Particle> {
        Pool();
        Pool *CopyToSPAD(void *addr, Pool *dst) {
            func_002690B0(this, addr, dst);
            return dst;
        }
    };

    static void *Model() { return D_3FBEB8; }
    static Particle *Next(Pool *p, Particle *top) {
        return func_002691B0(p, top);
    }
    static ModelType *DrawEnv(CGifPacket *pp, void *addr) {
        ModelType *model = (ModelType *)addr;
        func_0025E7A0(pp, model);
        return model;
    }
    static bool MakePacket(Particle *p, void *cmd, ModelType *model, CGifPacket *pp) {
        return func_0025EB48(p, cmd, model, pp);
    }
};

extern "C" s32 func_00269200(ParticlePool<FireParticle> *work, OBJWORK *objw) {
    ParticleDraw<FireBDraw, 5, 9, 0x70000260, 0x70000280, 0x1910, 0x230> draw;
    return draw.Draw(work, objw);
}

extern "C" {
void func_0026A2C8(void *node) {
    freemem(node);
}

void func_0026A2D0(WorkList *list) {
    ClearWork<func_0026BEA0, func_0026A2C8>(list);
}

void func_0026A3A8(OBJWORK *objw) {
    objw->stat0 = 0;
}

FireSlot *func_0026A4E8(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}

void func_0026A670(ParticlePool<FireSlot> *pool, void *addr, ParticlePool<FireSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

FireSlot *func_0026A770(ParticlePool<FireSlot> *pool, FireSlot *top) {
    return pool->Next(top);
}

void func_0026BD60(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

void func_0026BE38(OBJWORK *objw) {
    CObjFireB *obj = (CObjFireB *)objw->work;
    (obj->*D_3BC780[objw->bun0])(objw);
}

void func_0026BE80(void *ptr) {
    freemem(ptr);
}

void func_0026BE88(void *ptr) {
    freemem(ptr);
}

void func_0026BE90(OBJWORK *objw) {
    func_00269200((ParticlePool<FireParticle> *)objw->work + 1, objw);
}

void func_0026BEA0(void *ptr) {
    freemem(ptr);
}

void func_0026BEA8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_0026BF48(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
}

struct FireLayer {
    f32 u, v, du, dv;
};

struct FireBParticle : CObject {
    s16 alpha;
    f32 size;
    sceVu0FVECTOR pos;
    FireLayer layers[2];
    f32 age;
};

struct FireBCommand {
    u8 unk0[16];
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR speed;
    f32 size;
    u8 unk44[0x4C];
    s16 time, delay;
    u8 unk94[4];
    f32 length, start, t;
};

struct FireBState {
    u8 unk[0x40];
    FireBCommand cmd;
};

extern "C" {
s32 func_002683D0(FireBParticle *p, FireBCommand *cmd) {
    ee_add_xyz(p->pos, p->pos, cmd->speed);
    p->size *= 0.996f;
    if (p->age < 1.0f) {
        p->age += 0.125f;
        p->alpha = p->age * 128.0f;
    } else if (p->age < 1.95f) {
        p->age += 0.025f;
        p->alpha = (2.0f - p->age) * 128.0f;
    } else {
        p->Delete();
        return 0;
    }
    // 0x00268498 reads each UV pair at +0x20 and advances the base by 16.
    struct LayerView {
        u8 prefix[0x20];
        FireLayer uv;
    };
    for (int i = 0; i < 2; i++) {
        LayerView *row = (LayerView *)((u8 *)p + i * sizeof(FireLayer));
        row->uv.u += row->uv.du;
        if (row->uv.u < 1.0f) row->uv.u += 1.0f;
        else if (row->uv.u > 2.0f) row->uv.u -= 1.0f;
        row->uv.v += row->uv.dv;
        if (row->uv.v < 1.0f) row->uv.v += 1.0f;
        else if (row->uv.v > 2.0f) row->uv.v -= 1.0f;
    }
    return 1;
}

void func_00268530(void *work, f32 length, f32 start) {
    FireBState *w = (FireBState *)work;
    f32 scale = length * (1.0f / 32);
    f32 *dir = w->cmd.speed;
    ee_normalize_vf2((f32 *)0x70000000, dir);
    ee_scale_xyzw(dir, (f32 *)0x70000000, scale);
    w->cmd.speed[3] = 0;
    w->cmd.time = 0;
    w->cmd.delay = w->cmd.size * 3.5f / scale * 0.4f;
    w->cmd.delay = w->cmd.delay < 24 ? w->cmd.delay : 24;
    w->cmd.length = length * 1.2f;
    w->cmd.start = start;
    w->cmd.t = 0;
}

}
