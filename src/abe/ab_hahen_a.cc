#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_packet.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
void func_0026EE48(OBJWORK *);
void func_0026F7C0(void *);
void func_0026F7C8(void *);

struct HahenParticle : CObject {
    sceVu0FVECTOR pos;
    sceVu0FVECTOR vel;
    sceVu0FVECTOR rot;
};

struct HahenWork : ParticleStorage<HahenParticle> {
    sceVu0IVECTOR color;
    f32 gravity;
    s16 timer;
    HahenParticle *First();
};

typedef ParticlePool<HahenParticle>::iterator HahenCursor;
HahenParticle *func_0026F6C8(ParticlePool<HahenParticle> *, HahenParticle *);

inline HahenParticle *HahenWork::First() {
    return func_0026F6C8((ParticlePool<HahenParticle> *)this, HahenCursor(data) + (-1));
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

extern "C" void abSetHahenA(sceVu0FVECTOR pos, sceVu0IVECTOR color, f32 gravity) {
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

struct HahenModel {
    u8 unk00[0x10];
    sceVu0FVECTOR point[4];
    sceVu0FVECTOR uv[4];
    unsigned long tex0;
    u8 unk98[8];
    s16 texid;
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

extern "C" void abInitHahenA() {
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
