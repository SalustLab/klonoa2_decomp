#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_drawenv.h"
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

struct ShougrdEnv {
    f32 x, y, w, h, tw, th;

    void Load(s32 id) {
        CTexManager *mgr = &CTexManager::m_instance;
        TEXINFO *info = &texinfo[mgr->Index(id)];
        tw = 1 << ((info->tex0 >> 26) & 15);
        th = 1 << ((info->tex0 >> 30) & 15);
        x = info->px / tw;
        y = info->py / th;
        s32 t = mgr->Index(id);
        w = Pw(t) / tw;
        h = Ph(t) / th;
    }
};

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

extern "C" {
extern void (*D_3BE4E0[])(OBJWORK *);
extern ShougrdModel *D_3FC794;
void func_002C0BB0(ShougrdPool *);
void func_002C0C60(ShougrdStorage *, s32);
void func_002C0D00(void *);
void func_002C0D08(void *);

extern ShougrdModel *D_3FC798;

struct ShougrdMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];
    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

struct ShougrdPacket : CGifPacket {
    ShougrdPacket(void *buffer) { Init(buffer); }
};

struct ShougrdStrip {
    bool Draw(ShougrdModel *model, CGifPacket *pp, sceVu0FMATRIX mat, s32 *color) {
        bool visible = false;
        ShougrdEnv env;
        env.Load(model->texid);
        CGifPacket::CData *r = pp->m_end;
        for (s32 i = 0; i < 1; i++) {
            f32 u = env.x;
            for (s32 j = 0; j < 10; j++) {
                f32 t = env.y;
                for (s32 k = 0; k < 2; k++) {
                    s32 *v = (s32 *)r[2].word;
                    abVu0RotTransPers(v, mat, model->point[i + k][j], 0);
                    // Retail tests W at +0x80C and reloads it for Q at +0x858.
                    if (((volatile s32 *)v)[3] > 0)
                        return false;
                    if (v[0] > 0x6C00 && v[0] < 0x9400 && v[1] > 0x7900 && v[1] < 0x8700)
                        visible = true;
                    f32 q = 16.0f / v[3];
                    f32 *st = (f32 *)r[0].word;
                    st[1] = t * q;
                    st[0] = u * q;
                    st[2] = q;
                    ee_copy_qword(r + 1, color);
                    r[1].word[3] = j == 0 || j == 9 ? 0 : color[3];
                    t += env.h;
                    r += 3;
                }
                u += env.w * (1.0f / 9);
            }
        }
        if (visible) {
            pp->m_end = r;
            pp->Terminate(0x412, 3, 0x25C);
        }
        return visible;
    }
};

void func_002BF828(OBJWORK *objw) {
    ShougrdWork *work = (ShougrdWork *)objw->work;
    void *buffers[2] = {(void *)0x70000000, (void *)0x70001000};
    s32 index = 0;
    D_3FC798 = (ShougrdModel *)0x70002000;
    *D_3FC798 = *D_3FC794;
    ShougrdPacket pack((void *)0x70000000);
    pack.Add(SCE_GS_ALPHA_2, 0x48);
    pack.Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pack.Add(SCE_GS_TEST_2, 0x70000);
    pack.Add(SCE_GS_TEXFLUSH, 0);
    pack.Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(D_3FC798->tex0));
    pack.Add(SCE_GS_TEX1_2, 0x60);
    IENV env;
    Get(&env, D_3FC798->texid);
    pack.Add(SCE_GS_CLAMP_2, SCE_GS_SET_CLAMP(2, 2, env.x, env.x + env.w - 1, env.y, env.y + env.h - 1));
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pack.SendFromSPAD();
    index ^= 1;
    CGifPacket *pp = &pack;
    Cursor prev = Cursor(work->pool.begin) + (-1);
    for (ShougrdParticle *p = func_002C0AD0(&work->pool, prev); p; p = func_002C0AD0(&work->pool, p)) {
        pp->m_buf = (CGifPacket::CData *)buffers[index];
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
        ShougrdMatrix mat;
        ee_unit_matrix(mat.Get());
        mat.rows[0].v[0] = mat.rows[2].v[2] = p->x;
        mat.rows[1].v[1] = p->y;
        {
            sceVu0FMATRIX rot;
            sceVu0FVECTOR *dst = mat.Get();
            sceVu0FVECTOR *src = mat.Get();
            sceVu0FVECTOR *tmp = rot;
            f32 angle = p->rot;
            f32 sn = _sin(angle);
            f32 cs = _cos(angle);
            ee_rotation_y(tmp, cs, -sn, sn);
            ee_mul_matrix(dst, rot, src);
        }
        ee_translate_matrix(mat.Get(), mat.Get(), p->pos);
        ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());
        sceVu0IVECTOR color;
        s32 alpha = p->alpha;
        color[0] = 128;
        color[1] = 128;
        color[2] = 128;
        color[3] = alpha;
        ShougrdStrip strip;
        if (strip.Draw(D_3FC798, pp, mat.Get(), color)) {
            index ^= 1;
            sceDmaSync(DmaChGIF, 0, 0);
            pp->SendFromSPAD();
        }
    }
    pp->m_buf = (CGifPacket::CData *)buffers[index];
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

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
