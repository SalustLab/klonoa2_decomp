#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

struct CParticleExp01 : CObject {
    sceVu0FVECTOR m_posi[2];
    sceVu0FVECTOR m_stq[2];
    sceVu0IVECTOR m_color;
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_dzoom2;
    f32 m_zoom2;
    u16 m_alpha;
    u16 m_dalpha;
};

typedef ParticlePool<CParticleExp01> ExpPool;
typedef ExpPool::iterator ExpIterator;

extern "C" {
s32 OkFire00HitCheckPos(f32 *pos);
CParticleExp01 *func_00263740(ExpPool *pool, CParticleExp01 *top);
void func_00263998(void *obj);
void func_002639A0(void *data);
void func_00262B28(ExpPool *obj, OBJWORK *objw);
void func_00262EC0(ExpPool *obj, OBJWORK *objw);

static inline CParticleExp01 *ExpBegin(ExpPool *pool) {
    return func_00263740(pool, ExpIterator(pool->begin) + (-1));
}

s32 func_00261490(CParticleExp01 *p) {
    p->m_zoom += p->m_dzoom;
    p->m_dzoom += p->m_dzoom2;
    p->m_zoom2 += 10.0f;
    p->m_alpha -= p->m_dalpha;
    if (p->m_alpha <= p->m_dalpha) {
        p->Delete();
        return 0;
    }
    for (s32 i = 0; i < 2; i++) {
        p->m_stq[i][0] += p->m_stq[i][2];
        if (p->m_stq[i][0] < 1.0f) {
            p->m_stq[i][0] += 1.0f;
        } else if (p->m_stq[i][0] > 2.0f) {
            p->m_stq[i][0] -= 1.0f;
        }
        p->m_stq[i][1] += p->m_stq[i][3];
        if (p->m_stq[i][1] < 1.0f) {
            p->m_stq[i][1] += 1.0f;
        } else if (p->m_stq[i][1] > 2.0f) {
            p->m_stq[i][1] -= 1.0f;
        }
    }
    return 1;
}

CParticleExp01 *func_00263798(ExpPool *pool, CParticleExp01 *top);

struct ExpCommand {
    ExpPool m_pool;
    sceVu0FVECTOR m_posi;
    sceVu0FVECTOR m_speed;
    sceVu0IVECTOR m_color;
    f32 m_gravity;
    f32 m_zoom;
    f32 m_dzoom;
    s16 m_count;
    s16 m_frame;

    CParticleExp01 *Search() {
        return func_00263798(&m_pool, ExpIterator(m_pool.begin));
    }
};

void func_00262A08(ExpCommand *cmd, s32 count, f32 *pos, f32 *speed, s32 *color, f32 gravity, f32 zoom, f32 dzoom) {
    ee_copy_qword(cmd->m_posi, pos);
    ee_copy_qword(cmd->m_speed, speed);
    cmd->m_speed[3] = 0.0f;
    ee_copy_qword(cmd->m_color, color);
    cmd->m_gravity = gravity;
    cmd->m_zoom = zoom;
    cmd->m_dzoom = dzoom;
    cmd->m_count = count;
    cmd->m_frame = 0;
}

void func_00262A50(ExpPool *obj, OBJWORK *objw) {
    objw->bun0 = 1;
}

void func_00262A60(ExpPool *obj, OBJWORK *objw) {
    s32 count = 0;
    for (CParticleExp01 *p = ExpBegin(obj); p; p = func_00263740(obj, p)) {
        count += func_00261490(p);
    }
    if (!count) {
        ClearPool<func_002639A0>((WorkList::Node *)obj);
        func_00263998(obj);
        abEraseObjwork(objw);
    }
}

void func_00263278(ExpPool *obj, OBJWORK *objw) {
    func_00262A60(obj, objw);
    OkFire00HitCheckPos(objw->posi);
}

void func_002632A0(ExpPool *obj, OBJWORK *objw) {
    func_00262B28(obj, objw);
    OkFire00HitCheckPos(objw->posi);
}

CParticleExp01 *func_00263740(ExpPool *pool, CParticleExp01 *top) {
    return pool->Next(top);
}

void func_00263790(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00263828(ExpPool *pool) {
    for (CParticleExp01 *p = ExpBegin(pool); p; p = func_00263740(pool, p)) {
        func_00261490(p);
    }
}

void func_00263978(OBJWORK *objw) {
    func_00262EC0((ExpPool *)objw->work, objw);
}

void func_00263988(OBJWORK *objw) {
    func_00262EC0((ExpPool *)objw->work, objw);
}

void func_00263998(void *obj) {
    freemem(obj);
}

void func_002639A0(void *data) {
    freemem(data);
}

void func_00262B28(ExpPool *obj, OBJWORK *objw) {
    ExpCommand *cmd = (ExpCommand *)obj;
    if (--cmd->m_frame <= 0) {
        cmd->m_frame = 4;
        CParticleExp01 *p = cmd->Search();
        if (p) {
            sceVu0FVECTOR v;
            v[0] = abFRand() - 0.5f;
            v[1] = abFRand() - 0.5f;
            v[2] = abFRand() - 0.5f;
            v[3] = 0.0f;
            ee_mul_xyzw(p->m_posi[0], v, cmd->m_posi);
            ee_add_xyzw(p->m_posi[0], p->m_posi[0], objw->posi);
            ee_add_xyzw(p->m_posi[1], p->m_posi[0], cmd->m_speed);
            ee_copy_qword(p->m_color, cmd->m_color);
            p->m_zoom = cmd->m_gravity;
            p->m_dzoom = (abFRand() * 0.1f + 1.0) * cmd->m_zoom;
            p->m_alpha = 0xff00;
            p->m_dalpha = 0xa00;
            p->m_dzoom2 = cmd->m_dzoom;
            p->m_zoom2 = 0.0f;
            f32 z0 = abFRand();
            f32 w0 = abFRand();
            p->m_stq[0][0] = 1.0f;
            p->m_stq[0][1] = 1.0f;
            p->m_stq[0][3] = 0.04f + w0 * 0.04f;
            p->m_stq[0][2] = -0.04f + z0 * 0.08f;
            f32 z1 = abFRand();
            f32 w1 = abFRand();
            p->m_stq[1][0] = 1.0f;
            p->m_stq[1][1] = 1.0f;
            p->m_stq[1][3] = 0.04f + w1 * 0.04f;
            p->m_stq[1][2] = -0.04f + z1 * 0.08f;
        }
        if (--cmd->m_count < 0 && objw) {
            objw->bun0 = 2;
        }
    }
    func_00263828(obj);
}

struct ExpModel {
    u64 data[30];
};

struct ExpLayer {
    u64 data[22];
};

extern ExpModel *D_3FBEC0;
extern ExpLayer *D_3FBEBC;
bool func_002615A0(CParticleExp01 *, CGifPacket *);

void func_00262EC0(ExpPool *obj, OBJWORK *objw) {
    CGifPacket pack;
    s32 flip = 0;
    // Initialize at 0x00260E98 allocates the 0xf0 and 0xb0 byte models.
    *(ExpModel *)0x70002000 = *D_3FBEC0;
    *(ExpLayer *)0x700020f0 = *D_3FBEBC;
    pack.Init((void *)0x70000000);
    CGifPacket *pp = &pack;
    for (CParticleExp01 *p = ExpBegin(obj); p; p = func_00263740(obj, p)) {
        pp->m_buf = (CGifPacket::CData *)(0x70000000 + flip * 0x1000);
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
        if (func_002615A0(p, pp)) {
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
            flip ^= 1;
        }
    }
    pp->m_buf = (CGifPacket::CData *)(0x70000000 + flip * 0x1000);
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}
}
