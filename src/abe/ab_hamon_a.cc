#include "abe/ab_packet.h"
#include <ee_qword.h>
#include <ee_vu0.h>
#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_trail.h"

struct HamonPoint {
    sceVu0FVECTOR v;

    HamonPoint() {}
    f32 *Get() { return v; }
    f32 &operator[](s32 i) { return v[i]; }
    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
    }
};

extern "C" {
#include "nakano/main.h"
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

struct HamonPacket : CGifPacket {
    HamonPacket() { Init((void *)0x70000000); }

    void Reset(void *buffer) {
        m_buf = (CData *)buffer;
        m_end = m_buf + 2;
        m_giftag1 = m_giftag0 = m_buf + 1;
    }
};

static inline void SetScale(f32 *p, f32 x, f32 y, f32 z) {
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

static inline void BuildHamonBasis(sceVu0FMATRIX mtx, f32 *dir, f32 *size) {
    f32 *up = (f32 *)0x70000000;
    sceVu0FVECTOR basis[3];
    sceVu0FMATRIX zoom;
    ee_normalize_vf2(basis[2], dir);
    ee_normalize_vf2(basis[0], up);
    func_00243508(basis[1], basis[2], basis[0]);
    f32 *x = basis[0];
    f32 *y = basis[1];
    f32 *z = basis[2];
    ee_unit_matrix(mtx);
    ee_copy_basis_rows(mtx, x, y, z);
    mtx[0][3] = mtx[1][3] = mtx[2][3] = 0.0f;
    ee_unit_matrix(zoom);
    zoom[0][0] = size[0];
    zoom[1][1] = size[1];
    zoom[2][2] = size[2];
    ee_mul_matrix(mtx, mtx, zoom);
}

static inline bool DrawHamon(HamonModel *model, CGifPacket *pp, TrailMatrix &base, s32 *color,
                             f32 initial, f32 depth, f32 alpha) {
    struct Regs {
        sceVu0IVECTOR rgba, xyz;
    };
    f32 count = initial;
    TrailMatrix transform;
    HamonPoint point;
    TrailVertex screen[13];
    Regs *r = (Regs *)pp->m_end;
    bool visible = false;

    f32 limit = 1.0f;
    f32 scale = initial > limit ? limit : initial;
    ee_unit_matrix(transform.Get());
    transform.rows[1].v[1] = scale;
    transform.rows[0].v[0] = scale;
    transform.rows[2].v[2] = limit;
    ee_mul_matrix(transform.Get(), base.Get(), transform.Get());

    f32 z = initial * -depth;
    s32 i;
    TrailVertex *vi = screen;
    for (i = 0; i < 13; i++) {
        point.Set(model->point[i].x, model->point[i].y, z);
        point[3] = 1.0f;
        abVu0RotTransPers(screen[i].Data(), transform.Get(), point.Get(), 0);
        vi[i].v[3] = 0;
    }

    for (s32 j = 0; j < 6; ++j) {
        count -= 0.1f;
        scale = count > 0.0f ? (count > 1.0f ? 1.0f : count) : 0.0f;
        u32 sizeZ = 1;
        z *= 0.95f;
        ee_unit_matrix(transform.Get());
        transform.rows[1].v[1] = scale;
        transform.rows[0].v[0] = scale;
        transform.rows[2].v[2] = sizeZ;
        ee_mul_matrix(transform.Get(), base.Get(), transform.Get());

        for (s32 k = 0; k < 13; k++) {
            s32 a = (1.0f - scale) * alpha;
            ee_copy_qword(r->rgba, color);
            r->rgba[3] = 0;
            ee_copy_qword(r->xyz, &screen[k]);
            r++;

            point.Set(model->point[k].x, model->point[k].y, ((j + 1) & 1) * 0.05f + z);
            point[3] = 1.0f;
            abVu0RotTransPers(screen[k].Data(), transform.Get(), point.Get(), 0);
            TrailVertex *v = &screen[k];
            v->v[3] = 0;
            if (!screen[k].Valid()) {
                return false;
            }
            if (screen[k].Visible()) {
                visible = true;
            }

            ee_copy_qword(r->rgba, color);
            r->rgba[3] = ((j + 1) & 1) * a;
            ee_copy_qword(r->xyz, &screen[k]);
            r++;
        }
    }

    if (visible) {
        pp->m_end = (CGifPacket::CData *)r;
        pp->Terminate(0x41, 2, 0x24C);
    }
    return visible;
}

static void func_0026F898(OBJWORK *objw) {
    HamonWork *work = (HamonWork *)objw->work;
    HamonModel *model;
    f32 *pos, *dir;
    dir = objw->muki;
    pos = objw->posi;
    void *buffer[2] = {(void *)0x70000000, (void *)0x70001000};
    HamonPacket pack;
    HamonPacket *pp = &pack;
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);

    f32 scale = work->size;
    pp->Reset(buffer[1]);
    TrailMatrix mat;
    sceVu0FVECTOR *mtx = mat.Get();
    f32 radius = scale * 1.2f;
    SETVEC(((f32 *)0x70000000), 0.0f, 1.0f, 0.0f, 0.0f);
    SetScale((f32 *)0x70000010, radius, radius, radius);
    f32 *size = (f32 *)0x70000010;
    func_00243508((f32 *)0x70000000, (f32 *)0x70000000, dir);
    BuildHamonBasis(mtx, dir, size);
    ee_translate_matrix(mat.Get(), mat.Get(), pos);
    ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());

    model = D_3FBF14;
    if (DrawHamon(model, pp, mat, work->color, work->count, work->scale, work->alpha)) {
        SetDrawEnv(pp);
        sceDmaSync(DmaChGIF, 0, 0);
        pp->SendFromSPAD();
        sceDmaSync(DmaChGIF, 0, 0);
    }
}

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

void func_00270530(sceVu0FVECTOR pos, sceVu0FVECTOR dir, sceVu0IVECTOR color, f32 speed, f32 scale) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    if (objw) {
        void *buffer = getmem(sizeof(HamonWork));
        HamonWork *work = (HamonWork *)buffer;
        objw->work = buffer;
        objw->stat0 = 6;
        objw->stat1 = 18;
        objw->bun0 = 1;
        ee_copy_qword(objw->posi, pos);
        f32 *spd = objw->spd;
        SETVEC(spd, 0.0f, 0.0f, 0.0f, 0.0f);
        f32 *rot = objw->rot;
        SETVEC(rot, 0.0f, 0.0f, 0.0f, 0.0f);
        ee_copy_qword(objw->muki, dir);
        ee_copy_qword(work->color, color);
        work->size = 48.0f;
        work->alpha = 255;
        work->speed = speed;
        work->count = 0.0f;
        work->scale = scale;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->drmiref = objw->dreff = func_0026F898;
    }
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
