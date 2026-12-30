#include "nakano/main.h"
#include "abe/ab_packet.h"
#include "abe/ab_heap.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"

extern s32 game_count;
extern OBJWORK *Kazedama;
void func_00263408(f32 *, f32 *);
void func_00286A88(OBJWORK *);
void func_00288328(void *);
void func_00289FD0(OBJWORK *, f32);
void abLocateKazedama(OBJWORK *, sceVu0FVECTOR);
}

struct KazedamaAWork {
    sceVu0FMATRIX matrix;
    sceVu0FVECTOR prev;
    sceVu0IVECTOR color[3];
    OBJWORK *objw;
    f32 radius;
    f32 width;
    f32 zoom;
    f32 zoom2;
    f32 speed;
    f32 accel;
    s16 active;
};

struct KazedamaAModel {
    u8 header[0x10];
    sceVu0FVECTOR points[18];
    struct Trail {
        u8 header[0x10];
        sceVu0FVECTOR points[32];
        s16 index;
        u16 count;
    } trail;
};

static KazedamaAModel *D_003FC694;
static KazedamaAModel *D_003FC698;

extern "C" {
void func_00287968(OBJWORK *) {
}

void func_00287970(OBJWORK *objw) {
    KazedamaAWork *work = (KazedamaAWork *)objw->work;
    work->zoom += work->speed;
    work->zoom2 -= work->speed;
}

void func_00287998(OBJWORK *objw) {
    KazedamaAWork *work = (KazedamaAWork *)objw->work;
    if (work->objw->bun0 == 4) {
        objw->bun0 = 0;
        work->active = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->drmiref = NULL;
        objw->dreff = NULL;
    } else {
        abLocateKazedama(objw, work->objw->posi);
        if (game_count % 2 == 0)
            func_00289FD0(work->objw, 1.0f);
        func_00287970(objw);
    }
}

void func_00287A30(OBJWORK *objw) {
    func_00288328(objw->work);
    abEraseObjwork(objw);
}

static void (*handlers[])(OBJWORK *) = {
    func_00287968, func_00287998, func_00287A30, func_00287970
};

void abObjKazedamaA(OBJWORK *objw) {
    handlers[objw->bun0](objw);
}

void func_00287A98() {
    if (((KazedamaAWork *)Kazedama->work)->active)
        func_00286A88(Kazedama);
}

void func_00287AC0(OBJWORK *objw) {
    func_00263408(objw->posi, objw->muki);
}

void func_002880A0(OBJWORK *objw) {
    KazedamaAWork *work = (KazedamaAWork *)objw->work;
    objw->bun0 = 0;
    work->active = 0;
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->drmiref = NULL;
    objw->dreff = NULL;
}

void abLocateKazedama(OBJWORK *objw, sceVu0FVECTOR pos) {
    KazedamaAWork *work = (KazedamaAWork *)objw->work;
    f32 *p = (f32 *)0x70000000;
    ee_copy_qword((void *)0x70000000, pos);
    p[3] = 1.0f;
    ee_copy_qword(work->prev, objw->posi);
    ee_copy_qword(objw->posi, (void *)0x70000000);
    KazedamaAModel::Trail *trail = &D_003FC698->trail;
    s32 mask = trail->count - 1;
    trail->index = (mask + trail->index) & mask;
    ee_copy_qword(trail->points[trail->index], p);
}

void abKazdKabeHit(OBJWORK *objw) {
    for (s32 i = 0; i < 16; i++)
        func_00289FD0(objw, 2.0f);
}

void abKazdTekiHit(OBJWORK *objw) {
}

void abKazdGumiHit(OBJWORK *objw) {
    for (s32 i = 0; i < 16; i++)
        func_00289FD0(objw, 2.0f);
}

void abInitKazedamaA() {
    D_003FC698 = D_003FC694 = (KazedamaAModel *)getBuff(1, sizeof(KazedamaAModel), NULL, NULL);
    KazedamaAModel *m = D_003FC694;
    m->points[0][0] = 0.0f;
    m->points[0][1] = 0.0f;
    m->points[0][2] = 0.0f;
    m->points[0][3] = 1.0f;
    f32 a = -M_PIf;
    sceVu0FVECTOR *start = m->points + 1;
    sceVu0FVECTOR *p = start;
    s32 i;
    for (i = 1; i <= 16; i++, p++) {
        f32 x = _cos(a);
        f32 y = _sin(a);
        (*p)[0] = x;
        (*p)[1] = y;
        (*p)[2] = 0.0f;
        (*p)[3] = 1.0f;
        a += M_TWOPIf / 16;
    }
    ee_copy_qword(m->points[i], *start);
    Kazedama = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (Kazedama) {
        KazedamaAWork *work = (KazedamaAWork *)getmem(sizeof(KazedamaAWork));
        Kazedama->work = work;
        Kazedama->stat0 = 6;
        Kazedama->stat1 = 19;
        Kazedama->bun0 = 0;
        work->active = 0;
        Kazedama->draw = NULL;
        Kazedama->drmiref = NULL;
        Kazedama->drmir = NULL;
        Kazedama->dreff = NULL;
    }
}

void func_00288308(s32 *a, s32 *b) {
    s32 tmp = *a;
    *a = *b;
    *b = tmp;
}

void func_00288320(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00288328(void *ptr) {
    freemem(ptr);
}
}

extern "C" void func_00288330(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002883D0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002883F0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002883F8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
