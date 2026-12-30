#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
}

struct ShougrdParticle {
    u16 status;
    sceVu0FVECTOR pos;
    f32 x, y, dx, dy, rot;
    s16 alpha;

    bool IsReserved() { return status != 0; }
    void Delete() { status = 0; }

    s32 Update() {
        x += dx;
        y += dy;
        if (alpha < 32)
            alpha--;
        else
            alpha -= 3;
        if (alpha < 4) {
            status = 0;
            return 0;
        }
        return 1;
    }
};

typedef ParticlePool<ShougrdParticle> ShougrdPool;
typedef ParticleStorage<ShougrdParticle> ShougrdStorage;
typedef ShougrdPool::iterator Cursor;

extern "C" ShougrdParticle *func_002C0B20(ShougrdStorage *, ShougrdParticle *);
extern "C" ShougrdParticle *func_002C0AD0(ShougrdPool *, ShougrdParticle *);

struct ShougrdWork {
    ShougrdPool pool;
    f32 area;
    s16 life;
    s16 rate;

    ShougrdParticle *Search() {
        return func_002C0B20((ShougrdStorage *)&pool, Cursor(pool.begin));
    }
    ShougrdParticle *Begin() {
        return func_002C0AD0(&pool, Cursor(pool.begin) + (-1));
    }
};

struct ShougrdModel {
    sceVu0FVECTOR point[2][10];
    u64 tex0;
    s16 texid;
};

extern "C" {
extern void (*D_3BE4E0[])(OBJWORK *);
extern ShougrdModel *D_3FC794;
void func_002C0BB0(ShougrdPool *);
void func_002C0C60(ShougrdStorage *, s32);
void func_002C0D00(void *);
void func_002C0D08(void *);

void func_002C0440(OBJWORK *objw) {
    objw->bun0 = 1;
}

void func_002C0450(OBJWORK *objw) {
    ShougrdWork *w = (ShougrdWork *)objw->work;
    if (abRand() % 256 < w->rate) {
        ShougrdParticle *p = w->Search();
        if (p) {
            sceVu0FVECTOR v;
            f32 x = -1.0f + abFRand() * 2.0f;
            f32 y = -1.0f + abFRand() * 2.0f;
            f32 z = -1.0f + abFRand() * 2.0f;
            v[0] = x;
            v[1] = y;
            v[2] = z;
            v[3] = 0.0f;
            ee_scale_xyzw(p->pos, v, w->area);
            ee_add_xyzw(p->pos, p->pos, objw->posi);
            p->y = 0.0f;
            p->x = 0.0f;
            p->dx = abFRand() * 10.0f + 10.0f;
            p->dy = abFRand() * 4.0f + 4.0f;
            p->rot = -M_PIf + abFRand() * M_TWOPIf;
            p->alpha = 127;
            if (--w->life < 0 && objw)
                objw->bun0 = 2;
        }
    }
    func_002C0BB0(&w->pool);
}

void func_002C06D8(OBJWORK *objw) {
    ShougrdPool *pool = (ShougrdPool *)objw->work;
    s32 count = 0;
    for (ShougrdParticle *p = ((ShougrdWork *)pool)->Begin(); p; p = func_002C0AD0(pool, p))
        count += p->Update();
    if (!count) {
        ClearPool<func_002C0D08>((WorkList::Node *)pool);
        func_002C0D00(pool);
        abEraseObjwork(objw);
    }
}

void abObjShougrdA(OBJWORK *objw) {
    D_3BE4E0[objw->bun0](objw);
}

void func_002BF828(OBJWORK *);

struct ShougrdTemp {
    struct It {
        ShougrdParticle *ptr;
        It() {}
        It(const It &i) : ptr(i.ptr) {}
        It operator=(ShougrdParticle *p) { ptr = p; return *this; }
    } begin, end;
    s32 capacity;
    It free;
    f32 area;
    s16 life, rate;
    ShougrdTemp() {
        begin = end = NULL;
        capacity = 0;
    }
    ~ShougrdTemp() {
        if (begin.ptr)
            func_002C0D08(begin.ptr);
        begin = end = NULL;
        capacity = 0;
    }
};

void abSetShougrdA(f32 *vf, s32 life, f32 area) {
    OBJWORK tmp;
    tmp.posi[0] = vf[0];
    tmp.posi[1] = vf[1];
    tmp.posi[2] = vf[2];
    tmp.posi[3] = 1.0f;
    ShougrdTemp w;
    w.life = life;
    w.area = area;
    w.rate = 48;
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw) {
        ShougrdTemp *work = (ShougrdTemp *)getmem(sizeof(ShougrdTemp));
        objw->stat0 = 6;
        objw->stat1 = 17;
        objw->work = work;
        objw->bun0 = 0;
        ee_copy_qword(objw->posi, tmp.posi);
        f32 *speed = objw->spd;
        speed[0] = 0.0f;
        speed[1] = 0.0f;
        speed[2] = 0.0f;
        speed[3] = 0.0f;
        f32 *rot = objw->rot;
        rot[0] = 0.0f;
        rot[1] = 0.0f;
        rot[2] = 0.0f;
        rot[3] = 0.0f;
        *work = w;
        func_002C0C60((ShougrdStorage *)work, 32);
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = func_002BF828;
    }
}

void abInitShougrdA(s8 *buffer) {
    ShougrdModel *m = (ShougrdModel *)getBuff(1, sizeof(ShougrdModel), NULL, NULL);
    D_3FC794 = m;
    m->texid = 24;
    m->tex0 = texinfo[CTexManager::m_instance.Index(24)].tex0;
    f32 a = 0.0f;
    for (s32 i = 0; i < 2; i++) {
        f32 r = _cos(a);
        f32 z = -_sin(a);
        f32 aa = 0.0f;
        for (s32 j = 0; j < 10; j++) {
            f32 x = _cos(aa) * r;
            f32 y = _sin(aa) * r;
            m->point[i][j][0] = x;
            m->point[i][j][1] = z;
            m->point[i][j][2] = y;
            m->point[i][j][3] = 1.0f;
            aa += M_TWOPIf / 32;
        }
        a += M_TWOPIf / 16;
    }
}

ShougrdParticle *func_002C0AD0(ShougrdPool *pool, ShougrdParticle *p) {
    return pool->Next(p);
}

ShougrdParticle *func_002C0B20(ShougrdStorage *pool, ShougrdParticle *top) {
    ShougrdStorage::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ShougrdParticle *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    addr->status = 1;
    return addr;
}

void func_002C0BB0(ShougrdPool *pool) {
    for (ShougrdParticle *p = ((ShougrdWork *)pool)->Begin(); p; p = func_002C0AD0(pool, p))
        p->Update();
}

void func_002C0C58(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002C0C60(ShougrdStorage *pool, s32 n) {
    pool->Reset(n);
}

void func_002C0D00(void *work) {
    freemem(work);
}

void func_002C0D08(void *data) {
    freemem(data);
}

void func_002C0D10(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

void func_002C0DB0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002C0DD0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
