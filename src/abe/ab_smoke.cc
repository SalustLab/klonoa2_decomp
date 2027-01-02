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
#include "nakano/main.h"
#include "nakano/k_math.h"
extern sceVu0FMATRIX camrev;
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

struct SmokeAModel {
    u8 unk00[0x10];
    sceVu0FVECTOR point[4];
    sceVu0FVECTOR uv[4];
    unsigned long tex0;
    u8 unk98[8];
    s16 texid;
};

extern SmokeAModel *D_3FC7A4;
extern SmokeAModel *D_3FC7A8;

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

struct CGifPacketMfifo : CGifPacket {
    void SendFromSPAD();
};

extern s32 MfifoOn;
extern "C" SmokeParticle *func_002C56B8(ParticlePool<SmokeParticle> *, SmokeParticle *);

template <class Packet> struct SmokePacket : Packet {
    SmokePacket(void *buffer) { this->Init(buffer); }
};

struct SmokeColour {
    sceVu0IVECTOR v;

    void Set(s32 r, s32 g, s32 b, s32 alpha) {
        v[0] = r;
        v[1] = g;
        v[2] = b;
        v[3] = alpha;
    }
};

struct SmokeDraw {
    static const s32 &Projected(s32 i) {
        return ((s32 *)0x70000060)[i];
    }

    static bool Visible(sceVu0FMATRIX mtx) {
        abVu0RotTransPers((s32 *)0x70000060, mtx, (f32 *)0x70000070, 0);
        const s32 &x = Projected(0), &y = Projected(1);
        bool inside = x > 0x6800 && x < 0x9800 && y > 0x7500 && y < 0x8B00;
        return inside;
    }

    static s32 CheckBox() {
        f32 *pos = (f32 *)0x70000070;
        f32 *low = (f32 *)0x70000040;
        f32 *high = (f32 *)0x70000050;
        s32 *v = (s32 *)0x70000060;
        ee_copy_qword(pos, low);
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 8;
        }
        pos[0] = high[0];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 7;
        }
        pos[1] = high[1];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 6;
        }
        pos[0] = low[0];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 5;
        }
        pos[2] = high[2];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 4;
        }
        pos[1] = low[1];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 3;
        }
        pos[0] = high[0];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 2;
        }
        // The last corner really copies max.y to x (0x2C1214).
        pos[0] = high[1];
        if (Visible(*(sceVu0FMATRIX *)0x70000000)) {
            bool positive = v[3] > 0;
            if (positive) return 1;
        }
        return 0;
    }

    static void Reset(CGifPacket *pp, void *buffer) {
        pp->m_buf = (CGifPacket::CData *)buffer;
        pp->m_end = pp->m_buf + 2;
        pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
    }

    static SmokeParticle *Begin(CWorkSmokeA *work) {
        CWorkSmokeA::Cursor prev;
        CWorkSmokeA::Cursor start = work->data;
        prev.ptr = start.ptr - 1;
        return func_002C56B8((ParticlePool<SmokeParticle> *)work, prev.ptr);
    }

    static void Rotate(sceVu0FMATRIX dst, sceVu0FMATRIX src, f32 angle) {
        sceVu0FMATRIX rot;
        sceVu0FVECTOR *rows = rot;
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rows, cs, -sn, sn);
        ee_mul_matrix(dst, rot, src);
    }

    static bool Project(CGifPacket *pp, SmokeAModel *model, ParticleMatrix &matrix, s32 *rgba) {
        struct Regs {
            sceVu0FVECTOR uv;
            sceVu0IVECTOR rgba;
            sceVu0IVECTOR xyz;
        };
        Regs *regs = (Regs *)pp->m_end;
        bool visible = false;
        for (s32 i = 0; i < 4; i++) {
            ee_copy_qword(regs->uv, model->uv[i]);
            ee_copy_qword(regs->rgba, rgba);
            s32 *v = regs->xyz;
            abVu0RotTransPers(v, matrix.Get(), model->point[i], 0);
            v[3] = 0;
            if (((v[0] | v[1] | (v[2] >> 4)) >> 16) != 0) return false;
            bool inside = v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
            if (inside) visible = true;
            regs++;
        }
        if (visible) {
            pp->m_end = (CGifPacket::CData *)regs;
            pp->Terminate(0x412, 3, 0x254);
        }
        return visible;
    }

    static void Billboard(ParticleMatrix &lsm, SmokeParticle *p) {
        sceVu0FVECTOR *view = lsm.Get();
        ee_premul_matrix(view, camrev);
        ee_translate_matrix(lsm.Get(), lsm.Get(), p->pos);
        sceVu0FVECTOR *screen = GameGbl.wsm;
        ee_mul_matrix(lsm.Get(), screen, lsm.Get());
    }

    static bool Draw(SmokeParticle *p, CGifPacket *pp, s32 *color) {
        SmokeColour rgba;
        ParticleMatrix lsm;
        ee_unit_matrix(lsm.Get());
        lsm.rows[0].v[0] = lsm.rows[1].v[1] = lsm.rows[2].v[2] = p->scale;
        Rotate(lsm.Get(), lsm.Get(), p->rot);
        Billboard(lsm, p);
        s32 alpha = p->life >> color[3];
        if (p->alpha < alpha) alpha = p->alpha;
        rgba.Set(color[0], color[1], color[2], alpha);
        return Project(pp, D_3FC7A8, lsm, rgba.v);
    }
};

static inline void SmokeDrawMfifo(CWorkSmokeA *work, OBJWORK *objw) {
    void *buffer[2] = {(void *)0x70000000, (void *)0x70001000};
    s32 flip = 0;
    ee_copy_matrix((void *)0x70000000, GameGbl.wsm);
    ee_add_xyzw((f32 *)0x70000040, objw->posi, &D_65C2C0.x);
    ee_add_xyzw((f32 *)0x70000050, objw->posi, &D_65C2B0.x);
    work->enabled = SmokeDraw::CheckBox();
    if (!work->enabled) {
        ee_add_xyzw((f32 *)0x70000040, objw->posi, &D_65C2A0.x);
        ee_add_xyzw((f32 *)0x70000050, objw->posi, &D_65C290.x);
        work->enabled = SmokeDraw::CheckBox();
        if (!work->enabled) return;
    }
    D_3FC7A8 = (SmokeAModel *)0x70002000;
    *D_3FC7A8 = *D_3FC7A4;
    SmokePacket<CGifPacketMfifo> pack(buffer[flip]);
    pack.Add(SCE_GS_ALPHA_2, 0x44);
    pack.Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pack.Add(SCE_GS_TEST_2, 0x70001);
    pack.Add(SCE_GS_TEXFLUSH, 0);
    pack.Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(D_3FC7A8->tex0));
    pack.Add(SCE_GS_TEX1_2, 0x60);
    IENV env;
    Get(&env, D_3FC7A8->texid);
    unsigned long clamp = SCE_GS_SET_CLAMP(2, 2, env.x, env.x + env.w - 1, env.y, env.y + env.h - 1);
    pack.Add(SCE_GS_CLAMP_2, clamp);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    flip ^= 1;
    CGifPacketMfifo *pp = &pack;
    pp->SendFromSPAD();

    SmokeParticle *p = SmokeDraw::Begin(work);
    SmokeDraw::Reset(&pack, buffer[flip]);
    // The MFIFO back edge at 0x2C1EB4 reuses the first particle.
    while (p) {
        if (SmokeDraw::Draw(p, pp, work->color)) {
            flip ^= 1;
            abMfifoSync(0);
            pp->SendFromSPAD();
            SmokeDraw::Reset(pp, buffer[flip]);
        }
    }
    SmokeDraw::Reset(pp, buffer[flip]);
    SetDrawEnv(pp);
    sceDmaSync(DmaChfromSPR, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChfromSPR, 0, 0);
}

static inline void SmokeDrawGif(CWorkSmokeA *work, OBJWORK *objw) {
    void *buffer[2] = {(void *)0x70000000, (void *)0x70001000};
    s32 flip = 0;
    s32 count;
    ee_copy_matrix((void *)0x70000000, GameGbl.wsm);
    ee_add_xyzw((f32 *)0x70000040, objw->posi, &D_65C2C0.x);
    ee_add_xyzw((f32 *)0x70000050, objw->posi, &D_65C2B0.x);
    work->enabled = SmokeDraw::CheckBox();
    if (!work->enabled) {
        ee_add_xyzw((f32 *)0x70000040, objw->posi, &D_65C2A0.x);
        ee_add_xyzw((f32 *)0x70000050, objw->posi, &D_65C290.x);
        work->enabled = SmokeDraw::CheckBox();
        if (!work->enabled) return;
    }
    D_3FC7A8 = (SmokeAModel *)0x70002000;
    sceDmaSync(DmaChtoSPR, 0, 0);
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = (u32)D_3FC7A8 | 0x80000000;
    dma[0x10 / 4] = (u32)D_3FC7A4;
    dma[0x20 / 4] = sizeof(SmokeAModel) / 16;
    dma[0] = 0x100;
    sceDmaSync(DmaChtoSPR, 0, 0);
    SmokePacket<CGifPacket> pack(buffer[flip]);
    pack.Add(SCE_GS_ALPHA_2, 0x42);
    pack.Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pack.Add(SCE_GS_TEST_2, 0x73001);
    pack.Add(SCE_GS_TEXFLUSH, 0);
    pack.Add(SCE_GS_TEX0_2, ParticleTex0<1, 0>(D_3FC7A8->tex0));
    pack.Add(SCE_GS_TEX1_2, 0x60);
    IENV env;
    Get(&env, D_3FC7A8->texid);
    unsigned long clamp = SCE_GS_SET_CLAMP(2, 2, env.x, env.x + env.w - 1, env.y, env.y + env.h - 1);
    pack.Add(SCE_GS_CLAMP_2, clamp);
    pack.Terminate(SCE_GIF_PACKED_AD, 1, 0);
    flip ^= 1;
    CGifPacket *pp = &pack;
    pp->SendFromSPAD();

    SmokeParticle *p = SmokeDraw::Begin(work);
    count = 0;
    while (p) {
        SmokeDraw::Reset(pp, buffer[flip]);
        do {
            if (SmokeDraw::Draw(p, pp, work->color)) count++;
            p = func_002C56B8((ParticlePool<SmokeParticle> *)work, p);
            if (!p) break;
        } while (count < 10);
        flip ^= 1;
        sceDmaSync(DmaChGIF, 0, 0);
        count = 0;
        pp->SendFromSPAD();
    }
    SmokeDraw::Reset(pp, buffer[flip]);
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_002C0DD8(OBJWORK *objw) {
    CWorkSmokeA *work = (CWorkSmokeA *)objw->work;
    if (MfifoOn) {
        SmokeDrawMfifo(work, objw);
    } else {
        SmokeDrawGif(work, objw);
    }
}

extern "C" {
SmokeParticle *func_002C5828(ParticleStorage<SmokeParticle> *, SmokeParticle *);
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

extern "C" void abInitSmokeA(s8 *buffer) {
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
