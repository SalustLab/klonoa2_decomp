#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include <ee_qword.h>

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
}
