#include "abe/ab_packet.h"
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"

struct HamonModel {
    struct Point {
        f32 x, y, z, w;
    } __attribute__((aligned(16))) point[13];
};

struct HamonWork {
    sceVu0IVECTOR color;
    f32 size;
    f32 count;
    f32 speed;
    f32 scale;
    s16 alpha;
};

extern HamonModel *D_3FBF10;
extern HamonModel *D_3FBF14;
void func_00270728(void *);

static void func_002703E8(OBJWORK *objw) {
}

static void func_002703F0(OBJWORK *objw) {
    HamonWork *work = (HamonWork *)objw->work;
    work->count += work->speed;
    if (work->count > 2.5f && objw) {
        objw->bun0 = 2;
    }
}

static void func_00270430(OBJWORK *objw) {
    func_00270728(objw->work);
    abEraseObjwork(objw);
}

void abObjHamonA(OBJWORK *objw) {
    static void (*table[])(OBJWORK *) = {func_002703E8, func_002703F0, func_00270430};
    table[objw->bun0](objw);
}

void func_00270530(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 speed, f32 scale);

void func_00270498(OBJWORK *buki) {
    sceVu0IVECTOR color;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR dir;

    SETVEC(color, 0, 16, 16, 0);
    ee_scale_xyzw(pos, buki->muki, 24.0f);
    ee_add_xyzw(pos, buki->posi, pos);
    pos[3] = 1.0f;
    ee_copy_qword(dir, buki->muki);
    dir[1] = 0.0f;
    dir[3] = 0.0f;
    func_00270530(pos, dir, color, 0.035f, 0.5f);
}

void abInitHamonA(s8 *buffer) {
    HamonModel *model = (HamonModel *)getBuff(1, sizeof(HamonModel), NULL, NULL);
    D_3FBF10 = model;
    D_3FBF14 = model;
    f32 a = -M_PIf;
    HamonModel::Point *point = model->point;
    for (s32 i = 0; i < 12; i++, point++) {
        f32 x = _cos(a);
        f32 y = _sin(a);
        point->x = x;
        point->y = y;
        point->z = 0.0f;
        point->w = 1.0f;
        a += M_TWOPIf / 12;
    }
    model->point[12] = model->point[0];
}

void func_00270720(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00270728(void *data) {
    freemem(data);
}
}

extern "C" void func_00270730(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002707D0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002707F0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002707F8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
