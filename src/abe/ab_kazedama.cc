#include "nakano/main.h"
#include "abe/ab_drawenv.h"
#include "abe/ab_trail.h"
#include "abe/ab_heap.h"
#include "abe/ab_object.h"
#include "abe/ab_random.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
#include "nakano/objfunc.h"

extern s32 game_count;
extern OBJWORK *Kazedama;
void abSetEbWaveA2(sceVu0FVECTOR, sceVu0FMATRIX, CIVector *, f32, s32);
void func_00263408(f32 *, f32 *);
void func_00270498(OBJWORK *);
OBJWORK *func_00287F78(f32 *, s32 *, s32 *, s32 *, s32);
void func_00288328(void *);
void func_00289FD0(OBJWORK *, f32);
void abLocateKazedama(OBJWORK *, sceVu0FVECTOR);
}

static inline f32 abFRand(f32 min, f32 max) {
    return min + abFRand() * (max - min);
}

struct KazedamaAWork {
    sceVu0FMATRIX matrix;
    sceVu0FVECTOR prev;
    sceVu0IVECTOR color[3];
    OBJWORK *objw;
    f32 radii[2];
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
        TrailPoint points[32];
        s16 index;
        u16 count;

        s16 Count() { return (s16)count; }
        s32 Next(s32 i) { return (i + 1) & (Count() - 1); }
    } trail;
};

static KazedamaAModel *D_003FC694;
static KazedamaAModel *D_003FC698;

struct KazedamaAPacket : CGifPacket {
    KazedamaAPacket() { Init((void *)0x70000000); }

    void Reset(void *buf) {
        m_buf = (CData *)buf;
        m_end = m_buf + 2;
        m_giftag1 = m_giftag0 = m_buf + 1;
    }
};

static inline void DrawKazeDisk(s32 *tint, CGifPacket *pp, TrailMatrix &disk) {
    bool visible = false;
    KazedamaAModel *model = D_003FC698;
    CGifPacket::CData *r = pp->m_end;

    ee_copy_qword(r, tint);
    TrailVertex *v = (TrailVertex *)(r + 1);
    sceVu0FVECTOR *src = model->points;
    for (s32 j = 0; j < 18; j++, src++) {
        abVu0RotTransPers(v->v, disk.Get(), *src, 0);
        if (!v->Valid()) {
            return;
        }
        if (v->Visible()) {
            visible = true;
        }
        v->v[3] = 0;
        v += 2;
        r += 2;
        ee_copy_qword(r, tint);
        r->word[3] = 0;
    }
    if (visible) {
        pp->m_end = r;
        pp->Terminate(0x41, 2, 0x24D);
    }
}

extern "C" void func_00286A88(OBJWORK *objw) {
    KazedamaAWork *work = (KazedamaAWork *)objw->work;
    void *buffers[2] = {(void *)0x70000000, (void *)0x70002000};
    KazedamaAPacket pack;
    KazedamaAPacket *pp = &pack;
    pp->Reset(buffers[0]);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x70000);
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    s32 layer;
    TrailMatrix disk;
    sceVu0FVECTOR from, to, dir;
    TrailVertex left, right;
    abVu0RotTransPers(left.v, GameGbl.wsm, work->prev, 0);
    ee_itof4_vf2(from, left.v);
    abVu0RotTransPers(right.v, GameGbl.wsm, objw->posi, 0);
    ee_itof4_vf2(to, right.v);
    ee_sub_xyzw(dir, to, from);
    sceVu0FMATRIX rot;

    for (layer = 0; layer < 2; layer++) {
        ee_unit_matrix(disk.Get());
        disk.rows[0].v[0] = work->radii[layer] * work->zoom;
        disk.rows[1].v[1] = work->radii[layer] * work->zoom2;
        disk.rows[2].v[2] = work->radii[layer];
        f32 angle = _atan2(dir[1], dir[0]);
        f32 sn = _sin(angle);
        f32 cs = _cos(angle);
        ee_rotation_z(rot, cs, -sn, sn);
        ee_mul_matrix(disk.Get(), rot, disk.Get());
        ee_premul_matrix(disk.Get(), camrev);
        ee_translate_matrix(disk.Get(), disk.Get(), objw->posi);
        ee_mul_matrix(disk.Get(), GameGbl.wsm, disk.Get());

        DrawKazeDisk(work->color[layer], pp, disk);
    }

    s32 *color = work->color[2];
    KazedamaAModel::Trail *trail = &D_003FC698->trail;
    s32 curr, next;
    f32 size = work->radii[0] * 0.75f;
    TrailVertex vertices[2][3];
    TrailVertex *a = vertices[0];
    TrailVertex *b = vertices[1];
    // The fade uses the alpha sampled before the projection calls. The
    // starting vertex pair reads it again after the projections.
    s32 initialAlpha = ((const volatile s32 *)color)[3];
    sceVu0FVECTOR delta, point, start, end;
    TrailMatrix mat;
    s32 alpha[2];
    s32 fade = initialAlpha / (s16)trail->count;

    // Measure the projected width at the head of the trail.
    ee_unit_matrix(mat.Get());
    mat.rows[0].v[0] = mat.rows[1].v[1] = mat.rows[2].v[2] = size;
    ee_mul_matrix(mat.Get(), camrev, mat.Get());
    ee_translate_matrix(mat.Get(), mat.Get(), trail->points[trail->index]);
    ee_mul_matrix(mat.Get(), GameGbl.wsm, mat.Get());
    {
        sceVu0FVECTOR origin;
        origin[0] = 0.0f;
        origin[1] = 0.0f;
        origin[2] = 0.0f;
        origin[3] = 1.0f;
        ProjectTrailPoint(delta, mat.Get(), origin);
    }
    {
        TrailPoint unitX;
        unitX.v[0] = 1.0f;
        unitX.v[1] = 0.0f;
        unitX.v[2] = 0.0f;
        unitX.v[3] = 1.0f;
        ProjectTrailPoint(point, mat.Get(), unitX);
    }
    ee_sub_xyzw(delta, delta, point);
    ee_mul_xyzw(delta, delta, delta);
    f32 width = _sqrt(delta[0] + delta[1] + delta[3]);
    f32 step = width / (s16)trail->count;

    abVu0RotTransPers(a[0].v, GameGbl.wsm, trail->points[trail->index], 0);
    TrailVertex *head = a;
    ee_copy_qword(head[1].Data(), head[0].Data());
    ee_copy_qword(head[2].Data(), head[0].Data());
    alpha[0] = color[3];
    alpha[1] = color[3] - fade;
    curr = trail->index;
    next = trail->Next(curr);

    for (s32 i = 1; i < (s16)trail->count; i++) {
        CGifPacket::CData *r = pp->m_end;
        abVu0RotTransPers(b[1].v, GameGbl.wsm, trail->points[next], 0);
        ProjectTrailPoint(start, GameGbl.wsm, trail->points[curr]);
        ProjectTrailPoint(end, GameGbl.wsm, trail->points[next]);
        ee_sub_xyzw(delta, end, start);
        {
            sceVu0FVECTOR axis;
            axis[0] = 0.0f;
            axis[1] = 0.0f;
            axis[2] = 1.0f;
            axis[3] = 1.0f;
            ee_normalize_vf2(delta, TrailCross(delta, axis));
        }
        width -= step;
        delta[0] *= width;
        delta[1] *= width * 0.5f;
        ee_add_xyzw(point, end, delta);
        TrailVertex *vtx = b;
        ee_ftoi4_vf2(vtx[0].v, point);
        s32 z = vtx[1].v[2];
        vtx[0].v[2] = z;
        ee_scale_xyzw(delta, delta, -1.0f);
        ee_add_xyzw(point, end, delta);
        ee_ftoi4_vf2(vtx[2].v, point);
        vtx[2].v[2] = z;

        // The strip draws a triangle only if all three vertices are valid and at least one is visible.
        s32 visible = 0, valid = 0;
        for (s32 j = 0; j < 3; j++) {
            TrailVertex *v = a;
            for (s32 k = 0; k < 2; k++) {
                valid = (valid >> 1) | (v[j].Valid() << 2);
                visible = (visible >> 1) | (v[j].Visible() << 2);
                ee_copy_qword(&r[0], color);
                r[0].word[3] = j == 1 ? alpha[k] : 0;
                ee_copy_qword(&r[1], v[j].v);
                r[1].word[3] = (valid != 7 || !visible) << 15;
                r += 2;
                v = b;
            }
        }
        pp->m_end = r;
        pp->Terminate(0x41, 2, 0x34C);
        func_00276008(a, b);
        alpha[0] = alpha[1];
        alpha[1] -= fade;
        curr = next;
        next = trail->Next(next);
    }

    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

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

static inline void BuildBasis(sceVu0FMATRIX rows, f32 *normal, sceVu0FVECTOR *basis) {
    sceVu0FVECTOR *axes = basis;
    ee_normalize_vf2(basis[2], normal);
    basis[1][0] = 0.0f;
    axes[1][1] = 0.9999f;
    axes[1][2] = 0.001f;
    func_00243508(basis[0], basis[1], basis[2]);
    ee_normalize_vf2(basis[0], basis[0]);
    func_00243508(basis[1], basis[2], basis[0]);

    f32 *x = basis[0];
    f32 *y = basis[1];
    f32 *z = basis[2];
    ee_unit_matrix(rows);
    ee_copy_basis_rows(rows, x, y, z);
}

void abKazdSet(OBJWORK *buki) {
    KazedamaAWork *work = (KazedamaAWork *)Kazedama->work;
    buki->posi[3] = 1.0f;
    if (GameGbl.vision == 0x1B00) {
        f32 zoom[] = {0.4f, 0.5f, 0.6f, 0.7f};
        sceVu0IVECTOR color[4];
        SETVEC(color[0], 16, 255, 16, 96);
        SETVEC(color[1], 0, 48, 255, 96);
        SETVEC(color[2], 192, 192, 0, 96);
        SETVEC(color[3], 255, 0, 0, 192);
        union {
            sceVu0FVECTOR basis[3];
            sceVu0IVECTOR trail[3];
        } tmp;
        s32 *color0 = tmp.trail[0];
        for (s32 i = 0;;) {
            f32 x = abFRand(-1.0f, 1.0f);
            f32 y = abFRand(-1.0f, 1.0f);
            f32 z = abFRand(-1.0f, 1.0f);
            SETVEC(((f32 *)0x70000000), x, y, z, 0.0f);
            sceVu0FVECTOR *rows = work->matrix;
            BuildBasis(rows, (f32 *)0x70000000, tmp.basis);
            work->matrix[2][3] = 0.0f;
            work->matrix[1][3] = 0.0f;
            work->matrix[0][3] = 0.0f;
            abSetEbWaveA2(buki->posi, work->matrix, (CIVector *)color[i], zoom[i], 2);
            if (++i >= 4) break;
        }
        SETVEC(tmp.trail[0], 128, 255, 255, 128);
        SETVEC(tmp.trail[1], 0, 128, 128, 64);
        SETVEC(tmp.trail[2], 0, 200, 200, 96);
        func_00287F78(buki->posi, color0, tmp.trail[1], tmp.trail[2], 8);
        work->radii[0] = 8.75f;
        work->radii[1] = 28.0f;
    } else {
        func_00270498(buki);
        sceVu0IVECTOR color0;
        SETVEC(color0, 128, 255, 255, 128);
        sceVu0IVECTOR color1;
        SETVEC(color1, 0, 128, 128, 64);
        sceVu0IVECTOR color2;
        SETVEC(color2, 0, 200, 200, 96);
        func_00287F78(buki->posi, color0, color1, color2, 8);
        work->radii[0] = 7.0f;
        work->radii[1] = 14.0f;
    }

    Kazedama->bun0 = 1;
    work->zoom = 0.7f;
    work->zoom2 = 2.1f;
    work->speed = 0.03f;
    work->accel = 0.06f;
    work->objw = buki;
    for (s32 i = 0; i < 16; i++)
        func_00289FD0(buki, 3.0f);
}

OBJWORK *func_00287F78(sceVu0FVECTOR pos, sceVu0IVECTOR c0, sceVu0IVECTOR c1, sceVu0IVECTOR c2, s32 count) {
    Kazedama->bun0 = 1;
    KazedamaAWork *work = (KazedamaAWork *)Kazedama->work;
    KazedamaAModel::Trail *trail = &D_003FC694->trail;
    pos[3] = 1.0f;
    trail->count = count;
    trail->index = 0;
    for (s32 i = 0; i < (s16)trail->count; i++) {
        ee_copy_vector_qword(trail->points[i], pos);
    }
    work->objw = NULL;
    work->zoom2 = work->zoom = 1.2f;
    ee_copy_qword(work->prev, pos);
    OBJWORK *objw = Kazedama;
    ee_copy_qword(objw->posi, pos);
    work->radii[0] = 8.75f;
    work->radii[1] = 14.0f;
    work->speed = 0.0f;
    work->accel = 0.0f;
    ee_copy_qword(work->color[0], c0);
    ee_copy_qword(work->color[1], c1);
    ee_copy_qword(work->color[2], c2);
    objw->bun0 = 3;
    work->active = 1;
    objw->drmiref = func_00286A88;
    objw->draw = NULL;
    objw->drmir = NULL;
    objw->dreff = NULL;
    return objw;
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

void abInitKazedamaA(s8 *buffer) {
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
