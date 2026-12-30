#include "abe/ab_packet.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

struct ExpVector {
    sceVu0FVECTOR v;
    ExpVector() {}
};

struct CParticleExp01 : CObject {
    static void Initialize();
    ExpVector m_posi[2];
    ExpVector m_stq[2];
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

struct FENV {
    f32 x, y, w, h, tw, th;
};

struct ExpTex0 {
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

static inline void Get(FENV *env, s32 index) {
    CTexManager *manager = &CTexManager::m_instance;
    TEXINFO *info = &texinfo[manager->Index(index)];
    ExpTex0 *tex = (ExpTex0 *)&info->tex0;
    env->tw = 1 << tex->TW;
    env->th = 1 << tex->TH;
    env->x = info->px / env->tw;
    env->y = info->py / env->th;
    env->w = Pw(manager->Index(index)) / env->tw;
    env->h = Ph(manager->Index(index)) / env->th;
}

struct ExpUV {
    f32 u, v, q, pad;

    void Set(f32 x, f32 y) {
        u = x;
        v = y;
        q = 1.0f;
    }
};

struct ExpQuad {
    u128 m_primitive;
    sceVu0FVECTOR m_point[4];

    void InitPoints() {
        m_point[0][0] = -0.5f;
        m_point[0][1] = -0.5f;
        m_point[0][2] = 0;
        m_point[0][3] = 1;
        m_point[1][0] = 0.5f;
        m_point[1][1] = -0.5f;
        m_point[1][2] = 0;
        m_point[1][3] = 1;
        m_point[2][0] = -0.5f;
        m_point[2][1] = 0.5f;
        m_point[2][2] = 0;
        m_point[2][3] = 1;
        m_point[3][0] = 0.5f;
        m_point[3][1] = 0.5f;
        m_point[3][2] = 0;
        m_point[3][3] = 1;
    }
};

struct ExpModel : ExpQuad {
    ExpUV m_texel[2][4];
    u64 m_tex0[2];
    s16 m_texid[2];

    void Init(s32 *ids) {
        for (s32 i = 0; i < 2; i++) {
            m_texid[i] = ids[i];
            s32 id = ids[i];
            m_tex0[i] = texinfo[CTexManager::m_instance.Index(id)].tex0;
            FENV env;
            CTexManager *manager = &CTexManager::m_instance;
            TEXINFO *info = &texinfo[manager->Index(id)];
            ExpTex0 *source = (ExpTex0 *)&info->tex0;
            env.tw = 1 << source->TW;
            env.th = 1 << source->TH;
            env.x = info->px / env.tw;
            env.y = info->py / env.th;
            env.w = Pw(manager->Index(id)) / env.tw;
            env.h = Ph(manager->Index(id)) / env.th;
            f32 w = env.w;
            f32 h = env.h;
            m_texel[i][0].Set(env.x + 0.0f, env.y + 0.0f);
            m_texel[i][1].Set(env.x + w, env.y + 0.0f);
            m_texel[i][2].Set(env.x + 0.0f, env.y + h);
            m_texel[i][3].Set(env.x + w, env.y + h);
            ExpTex0 *tex = (ExpTex0 *)&m_tex0[i];
            tex->TCC = 1 >> i;
            tex->TFX = 0;
            tex->CSM = 0;
            tex->CSA = 1;
            tex->CLD = 1;
        }
        InitPoints();
    }
};

struct ExpLayer : ExpQuad {
    sceVu0FVECTOR m_texel[4];
    u64 m_tex0;
    u64 m_clamp;
    s16 m_texid;

    void Init(s32 id) {
        CTexManager *manager = &CTexManager::m_instance;
        m_texid = id;
        m_tex0 = texinfo[manager->Index(id)].tex0;
        FENV env;
        Get(&env, id);
        f32 w = env.w;
        f32 h = env.h;
        {
            f32 x = env.x + 0.0f;
            f32 y = env.y + 0.0f;
            m_texel[0][0] = x;
            m_texel[0][1] = y;
            m_texel[0][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + 0.0f;
            m_texel[1][0] = x;
            m_texel[1][1] = y;
            m_texel[1][2] = 1.0f;
        }
        {
            f32 x = env.x + 0.0f;
            f32 y = env.y + h;
            m_texel[2][0] = x;
            m_texel[2][1] = y;
            m_texel[2][2] = 1.0f;
        }
        {
            f32 x = env.x + w;
            f32 y = env.y + h;
            m_texel[3][0] = x;
            m_texel[3][1] = y;
            m_texel[3][2] = 1.0f;
        }
        InitPoints();
    }
};

extern "C" ExpModel *D_3FBEC0;
extern "C" ExpLayer *D_3FBEBC;

void CParticleExp01::Initialize() {
    D_3FBEC0 = (ExpModel *)getBuff(1, sizeof(ExpModel), NULL, NULL);
    {
        s32 ids[2];
        ids[0] = 20;
        ids[1] = 19;
        D_3FBEC0->Init(ids);
    }
    D_3FBEBC = (ExpLayer *)getBuff(1, sizeof(ExpLayer), NULL, NULL);
    D_3FBEBC->Init(23);
}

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
        p->m_stq[i].v[0] += p->m_stq[i].v[2];
        if (p->m_stq[i].v[0] < 1.0f) {
            p->m_stq[i].v[0] += 1.0f;
        } else if (p->m_stq[i].v[0] > 2.0f) {
            p->m_stq[i].v[0] -= 1.0f;
        }
        p->m_stq[i].v[1] += p->m_stq[i].v[3];
        if (p->m_stq[i].v[1] < 1.0f) {
            p->m_stq[i].v[1] += 1.0f;
        } else if (p->m_stq[i].v[1] > 2.0f) {
            p->m_stq[i].v[1] -= 1.0f;
        }
    }
    return 1;
}

CParticleExp01 *func_00263798(ParticleStorage<CParticleExp01> *pool, CParticleExp01 *top);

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
        return func_00263798((ParticleStorage<CParticleExp01> *)&m_pool, ExpIterator(m_pool.begin));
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

void func_00263828(ExpPool *pool);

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
            ee_mul_xyzw(p->m_posi[0].v, v, cmd->m_posi);
            ee_add_xyzw(p->m_posi[0].v, p->m_posi[0].v, objw->posi);
            ee_add_xyzw(p->m_posi[1].v, p->m_posi[0].v, cmd->m_speed);
            ee_copy_qword(p->m_color, cmd->m_color);
            p->m_zoom = cmd->m_gravity;
            p->m_dzoom = (abFRand() * 0.1f + 1.0) * cmd->m_zoom;
            p->m_alpha = 0xff00;
            p->m_dalpha = 0xa00;
            p->m_dzoom2 = cmd->m_dzoom;
            p->m_zoom2 = 0.0f;
            f32 z0 = abFRand();
            f32 w0 = abFRand();
            p->m_stq[0].v[0] = 1.0f;
            p->m_stq[0].v[1] = 1.0f;
            p->m_stq[0].v[3] = 0.04f + w0 * 0.04f;
            p->m_stq[0].v[2] = -0.04f + z0 * 0.08f;
            f32 z1 = abFRand();
            f32 w1 = abFRand();
            p->m_stq[1].v[0] = 1.0f;
            p->m_stq[1].v[1] = 1.0f;
            p->m_stq[1].v[3] = 0.04f + w1 * 0.04f;
            p->m_stq[1].v[2] = -0.04f + z1 * 0.08f;
        }
        if (--cmd->m_count < 0 && objw) {
            objw->bun0 = 2;
        }
    }
    func_00263828(obj);
}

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

CParticleExp01 *func_00263798(ParticleStorage<CParticleExp01> *pool, CParticleExp01 *top) {
    ParticleStorage<CParticleExp01>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    CParticleExp01 *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

void func_00263828(ExpPool *pool) {
    for (CParticleExp01 *p = ExpBegin(pool); p; p = func_00263740(pool, p)) {
        func_00261490(p);
    }
}

void func_00263890(ParticleStorage<CParticleExp01> *pool, s32 n) {
    pool->Reset(n);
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

extern "C" void func_002639A8(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00263A48(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_00263A68(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}
