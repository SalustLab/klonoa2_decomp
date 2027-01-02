#include "nakano/main.h"
#include "abe/ab_packet.h"
#include "abe/ab_object.h"
#include "abe/ab_drawenv.h"
#include "abe.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
#include "take/object.h"
#include "nakano/objfunc.h"
#include "nakano/raycrs.h"
f32 nkObjPolyHit(sceVu0FVECTOR, sceVu0FVECTOR, OBJWORK **);
}

struct CShadowTable {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    };
    struct Matrix {
        Row rows[4];
        sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
    } matrix[128];
    s32 draw_num;
    bool Full() { return draw_num == 128; }
    Matrix *Next() { return matrix + draw_num++; }
    void Clear() { draw_num = 0; }
};

struct CShadowModel {
    struct Point {
        f32 x, y, z, w;
        Point() {}

        void Set(f32 x, f32 y, f32 z, f32 w) {
            this->x = x;
            this->y = y;
            this->z = z;
            this->w = w;
        }
    } point[2][16] __attribute__((aligned(16)));

    struct Color {
        s32 r, g, b, a;
        Color() {}

        void Set(s32 red, s32 green, s32 blue, s32 alpha) {
            r = red;
            g = green;
            b = blue;
            a = alpha;
        }
    } color[3];

    void Init();
};

static CShadowModel shadow_model;
static CShadowTable matrix_table[2];
static CShadowTable *D_3FC764;
static CShadowTable *D_3FC768;

inline void CShadowModel::Init() {
    f32 r = 1.0f;
    f32 rot;
    s32 i, j;

    for (j = 0; j < 2; j++) {
        rot = -M_PIf;
        for (i = 0; i < 16; i++) {
            point[j][i].Set(r * _sin(rot), 1.0f - r, r * _cos(rot), 1.0f);
            rot += M_TWOPIf / 16;
        }
        r -= 0.5f;
    }
    for (i = 0; i < 3; i++) {
        color[i].Set(128, 128, 128, (i + 1) * 64);
    }
}

extern "C" void abInitializeShadow() {
    shadow_model.Init();
    for (s32 i = 0; i < 2; i++) {
        matrix_table[i].Clear();
    }
    D_3FC764 = &matrix_table[0];
    D_3FC768 = &matrix_table[1];
}

void func_002B4520(CShadowTable *&a, CShadowTable *&b);

extern "C" void abClearShadowMatrixTable() {
    func_002B4520(D_3FC764, D_3FC768);
    D_3FC764->Clear();
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);

#define SHADOW_POS ((f32 *)0x70000000)
#define SHADOW_NORMAL ((f32 *)0x70000010)
#define SHADOW_MATRIX ((sceVu0FVECTOR *)0x70000080)

struct CShadowParam {
    union {
        struct { f32 width, height, depth; } dimensions;
        f32 size[3];
    };
    s32 type;

    void Basis(sceVu0FMATRIX m, sceVu0FVECTOR normal) {
        sceVu0FVECTOR dir[3];
        ee_normalize_vf2(dir[1], normal);
        dir[2][0] = 0.0f;
        dir[2][1] = 0.9999f;
        dir[2][2] = 0.001f;
        func_00243508(dir[0], dir[1], dir[2]);
        ee_normalize_vf2(dir[0], dir[0]);
        func_00243508(dir[2], dir[0], dir[1]);
        f32 *z = dir[2];
        ee_unit_matrix(m);
        ee_copy_qword(m[0], dir[0]);
        ee_copy_qword(m[1], dir[1]);
        ee_copy_qword(m[2], z);
        m[0][3] = m[1][3] = m[2][3] = 0.0f;
    }

    void Rotate(sceVu0FMATRIX dst, sceVu0FMATRIX src, sceVu0FVECTOR normal) {
        sceVu0FMATRIX m;
        Basis(m, normal);
        ee_mul_matrix(dst, m, src);
    }

    void Init(SFXOBJ *obj, sceVu0FVECTOR v) {
        type = GetObjShadowData(obj, v);
        size[0] = v[0];
        size[1] = -v[1] - 1.0f;
        size[2] = v[2];
    }
};

extern "C" void abSetShadow(sceVu0FVECTOR pos, SFXOBJ *obj) {
    if (D_3FC764->Full())
        return;
    CShadowParam d;
    union {
        sceVu0FVECTOR v;
        struct { f32 x, y, z, w; } axis;
    } up;

    d.Init(obj, up.v);
    if (!d.type)
        return;

    CShadowTable *table = D_3FC764;
    up.axis.x = 0.0f;
    s32 slot = table->draw_num;
    up.axis.y = 1.0f;
    up.axis.z = 0.0f;
    up.axis.w = 0.0f;
    sceVu0FVECTOR *dst = (sceVu0FVECTOR *)&table->matrix[slot];
    table->draw_num = slot + 1;

    sceVu0FVECTOR top, axis, off;
    f32 dist = 65535.0f;
    ee_normalize_vf2(axis, up.v);
    ee_scale_xyzw(off, axis, d.dimensions.height);
    ee_add_xyz(SHADOW_POS, pos, off);
    ee_copy_qword(SHADOW_NORMAL, up.v);

    if (d.type != 1) {
        ee_scale_xyzw(top, axis, -20.0f);
        ee_add_xyz(top, pos, top);
        OBJWORK *objw;
        u32 color;
        if (d.type == 3)
            dist = nkObjPolyHit(top, SHADOW_POS, &objw);
        if (dist == 65535.0f)
            dist = RayCrsJudgzNLcol(top, SHADOW_POS, &color, SHADOW_NORMAL);
        if (dist != 65535.0f) {
            ee_scale_xyzw(axis, axis, dist - 1.0f);
            ee_add_xyz(SHADOW_POS, top, axis);
        }
    }

    sceVu0FVECTOR *scale = SHADOW_MATRIX;
    ee_unit_matrix(SHADOW_MATRIX);
    scale[0][0] = d.dimensions.width;
    SHADOW_MATRIX[1][1] = d.dimensions.depth;
    SHADOW_MATRIX[2][2] = d.dimensions.width;
    d.Rotate(SHADOW_MATRIX, SHADOW_MATRIX, SHADOW_NORMAL);
    ee_translate_matrix(dst, SHADOW_MATRIX, SHADOW_POS);
}

extern "C" void abSetShadow2(sceVu0FVECTOR pos, sceVu0FVECTOR up, SFXOBJ *obj) {
    if (D_3FC764->Full())
        return;
    CShadowParam d;
    sceVu0FVECTOR result;

    d.Init(obj, result);
    if (!d.type)
        return;

    CShadowTable *table = D_3FC764;
    s32 slot = table->draw_num;
    sceVu0FVECTOR *dst = (sceVu0FVECTOR *)&table->matrix[slot];
    table->draw_num = slot + 1;

    sceVu0FVECTOR top, axis, off;
    f32 dist = 65535.0f;
    ee_normalize_vf2(axis, up);
    ee_scale_xyzw(off, axis, d.dimensions.height);
    ee_add_xyz(SHADOW_POS, pos, off);
    ee_copy_qword(SHADOW_NORMAL, up);

    if (d.type != 1) {
        ee_scale_xyzw(top, axis, -20.0f);
        ee_add_xyz(top, pos, top);
        OBJWORK *objw;
        u32 color;
        if (d.type == 3)
            dist = nkObjPolyHit(top, SHADOW_POS, &objw);
        if (dist == 65535.0f)
            dist = RayCrsJudgzNLcol(top, SHADOW_POS, &color, SHADOW_NORMAL);
        if (dist != 65535.0f) {
            ee_scale_xyzw(axis, axis, dist - 1.0f);
            ee_add_xyz(SHADOW_POS, top, axis);
        }
    }

    sceVu0FVECTOR *scale = SHADOW_MATRIX;
    ee_unit_matrix(SHADOW_MATRIX);
    scale[0][0] = d.dimensions.width;
    SHADOW_MATRIX[1][1] = d.dimensions.depth;
    SHADOW_MATRIX[2][2] = d.dimensions.width;
    d.Rotate(SHADOW_MATRIX, SHADOW_MATRIX, SHADOW_NORMAL);
    ee_translate_matrix(dst, SHADOW_MATRIX, SHADOW_POS);
}

#undef SHADOW_POS
#undef SHADOW_NORMAL
#undef SHADOW_MATRIX

extern "C" void func_002B41F0(f32 *pos, f32 *x, f32 *y, f32 *scale) {
    CShadowTable *table = D_3FC764;
    if (table->Full())
        return;
    sceVu0FMATRIX &dst = ((sceVu0FMATRIX *)table->matrix)[table->draw_num++];
    sceVu0FVECTOR z;
    func_00243508(z, x, y);
    ee_normalize_vf2(z, z);
    ee_scale_xyzw(x, x, scale[0]);
    ee_scale_xyzw(y, y, scale[1]);
    ee_scale_xyzw(z, z, scale[2]);
    ee_unit_matrix(*(sceVu0FMATRIX *)0x70000080);
    ee_copy_qword((void *)0x70000080, x);
    ee_copy_qword((void *)0x70000090, y);
    ee_copy_qword((void *)0x700000A0, z);
    ee_translate_matrix(dst, *(sceVu0FMATRIX *)0x70000080, pos);
}

extern "C" void func_002B4368(sceVu0FMATRIX src) {
    CShadowTable *table = D_3FC764;
    if (table->Full())
        return;
    ee_copy_matrix(table->Next(), src);
}

template<class T> class CMatrix;

template<>
struct CMatrix<f32> {
    sceVu0FMATRIX m;
    void MakePacket();
};

extern "C" void func_002B4538(CShadowModel *, CMatrix<f32> *, CShadowModel::Color *, s32);

void CMatrix<f32>::MakePacket() {
    CShadowModel::Color color;
    color.Set(128, 128, 128, 96);
    func_002B4538(&shadow_model, this, &color, 1);
}

extern "C" void abDrawAllShadows() {
    ee_copy_matrix((void *)0x700003F0, GameGbl.d_wvm);
    for (CShadowTable::Matrix *p = D_3FC768->matrix; p < D_3FC768->matrix + D_3FC768->draw_num; p++) {
        ee_mul_matrix(((CMatrix<f32> *)0x700003B0)->m, *(sceVu0FMATRIX *)0x700003F0, *(sceVu0FMATRIX *)p->rows);
        ((CMatrix<f32> *)0x700003B0)->MakePacket();
    }
}

void func_002B4520(CShadowTable *&a, CShadowTable *&b) {
    CShadowTable *tmp = a;
    a = b;
    b = tmp;
}

extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);
extern "C" void func_002D9A38(sceVu0FVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

struct ShadowOffset {
    unsigned long x : 16;
    unsigned long : 16;
    unsigned long y : 16;
    unsigned long : 16;
};

struct ShadowPacket : CGifPacket {
    ShadowPacket() { Init((void *)0x70000440); }
};

// The GIF register list 0x41 pairs an RGBAQ with an XYZF2. The packet
// stores each register in its own qword.
struct ShadowVertex {
    CShadowModel::Color rgba;
    CIVector xyz __attribute__((aligned(16)));

    ShadowVertex operator=(const ShadowVertex &from) {
        ee_copy_qword(&rgba, &from.rgba);
        ee_copy_qword(&xyz, &from.xyz);
        return *this;
    }

    static bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }

    static bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

static inline s32 ShadowCap(CGifPacket *pp, ShadowVertex *&first, sceVu0FMATRIX lsm, CShadowModel *model) {
    CShadowModel::Point *points = model->point[0];
    CShadowModel::Color *color = model->color;
    s32 visible = 0;
    ShadowVertex *out = (ShadowVertex *)pp->m_end;
    first = out;
    for (s32 i = 0; i < 16; i++, out++, points++) {
        ee_copy_qword(&out->rgba, color);
        s32 *v = &out->xyz.x;
        abVu0RotTransPers(v, lsm, &points->x, 0);
        out->xyz.w = 0;
        if (!ShadowVertex::Valid(v)) return -1;
        visible |= ShadowVertex::Visible(v);
    }
    pp->m_end = (CGifPacket::CData *)out;
    pp->Terminate(0x41, 2, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRIFAN, 1, 0, 0, 1, 0, 0, 1, 0));
    return visible;
}

struct ShadowStrip {
    ShadowVertex *first;

    void Begin(ShadowVertex *const &start) { first = start; }

    void Close(ShadowVertex *&cursor, CGifPacket *pp) {
        ShadowVertex *last = cursor++;
        ShadowVertex *end = cursor;
        *last = *first;
        pp->m_end = (CGifPacket::CData *)end;
    }
};

static inline s32 ShadowRing(ShadowVertex *&out, ShadowVertex *&base, ShadowStrip &strip, s32 step,
                             sceVu0FMATRIX lsm, CShadowModel::Point *points, CShadowModel::Color *color) {
    // The strip alternates the preceding ring and the new vertices.
    // Keep its first new vertex for the closing edge and the centre fan.
    ShadowVertex *prev = base;
    base = out + 1;
    ShadowVertex *head = base;
    strip.Begin(head);
    s32 visible = 0;
    for (s32 i = 0; i < 16; i++, points++) {
        *out = *prev;
        prev += step;
        ShadowVertex *vertex = ++out;
        ee_copy_qword(&vertex->rgba, color);
        abVu0RotTransPers(&vertex->xyz.x, lsm, &points->x, 0);
        out->xyz.w = 0;
        s32 *v = &out->xyz.x;
        if (!ShadowVertex::Valid(v)) return -1;
        visible |= ShadowVertex::Visible(v);
        out++;
    }
    return visible;
}

static inline s32 ShadowFan(CGifPacket *pp, ShadowVertex *prev, sceVu0FMATRIX lsm, f32 *center, CShadowModel *model) {
    ShadowVertex *out = (ShadowVertex *)pp->m_end;
    ee_copy_qword(&out->rgba, &model->color[2]);
    s32 *v = &out->xyz.x;
    abVu0RotTransPers(v, lsm, center, 0);
    out->xyz.w = 0;
    if (!ShadowVertex::Valid(v)) return -1;
    s32 visible = 0;
    visible |= ShadowVertex::Visible(v);
    out++;
    for (s32 i = 0; i < 16; prev += 2, i++, out++) {
        *out = *prev;
    }
    *out = prev[-32];
    out++;
    pp->m_end = (CGifPacket::CData *)out;
    pp->Terminate(0x41, 2, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRIFAN, 1, 0, 0, 1, 0, 0, 1, 0));
    return visible;
}

static inline f32 ShadowDistance(f32 *a, f32 *b) {
    sceVu0FVECTOR d, sq;
    ee_sub_xyzw(d, a, b);
    ee_mul_xyzw(sq, d, d);
    return _sqrt(sq[0] + sq[1] + sq[2]);
}

struct ShadowPoint : CShadowModel::Point {} __attribute__((aligned(16)));

static inline void ShadowBounds(sceVu0FVECTOR *projection, CMatrix<f32> *world, sceVu0IVECTOR *bounds, ShadowPoint origin) {
    f32 extent = 2.0f;
    // The projection workspace spans sp+0xC0..0xFF. Both GS sprites
    // (PRIM 0x206 and 0x356) use two opposite corners of the quad.
    sceVu0FVECTOR viewCenter, offset, sprite[4];
    f32 *center = viewCenter;
    f32 *start = &origin.x;
    ee_apply_matrix(center, world->m, start);
    ee_copy_qword(offset, start);
    offset[0] += extent;
    ee_apply_matrix(offset, world->m, offset);
    f32 radius = ShadowDistance(center, offset);
    center[0] -= radius;
    center[1] -= radius;
    func_002D9A38(sprite[0], projection, center);
    radius += radius;
    center[0] += radius;
    center[1] += radius;
    func_002D9A38(sprite[1], projection, center);
    ee_max_xyzw(sprite[0], sprite[0], center);
    f32 *limit = center;
    *limit++ = 2368.0f;
    *limit = 2160.0f;
    ee_min_xyzw(sprite[1], sprite[1], center);
    sceVu0IVECTOR *corner = bounds;
    ee_ftoi4_vf2(*corner, sprite[0]);
    corner++;
    ee_ftoi4_vf2(*corner, sprite[1]);
}

static inline s32 ShadowDraw(CGifPacket *pp, CShadowModel *model, CMatrix<f32> *world, sceVu0IVECTOR *bounds) {
    sceVu0FVECTOR *projection = GameGbl.d_vsm;
    CShadowTable::Matrix matrix;
    ee_mul_matrix(matrix.Get(), projection, world->m);
    bounds[0][1] = bounds[0][0] = 0x7FFFFFFF;
    bounds[1][1] = bounds[1][0] = 0;
    ShadowVertex *row;
    s32 flag = ShadowCap(pp, row, matrix.Get(), model);
    if (flag < 0) return 0;
    s32 visible = flag;

    ShadowVertex *cursor = (ShadowVertex *)pp->m_end;
    *cursor++ = row[15];
    ShadowStrip strip;
    for (s32 j = 1, step = 1; j < 2; j++, step = 2) {
        flag = ShadowRing(cursor, row, strip, step, matrix.Get(), model->point[j], &model->color[j]);
        if (flag < 0) return 0;
        visible |= flag;
    }
    strip.Close(cursor, pp);
    pp->Terminate(0x41, 2, SCE_GS_SET_PRIM(SCE_GS_PRIM_TRISTRIP, 1, 0, 0, 1, 0, 0, 1, 0));

    // Fan centre (0, 1, 0, 1), written in YW and XZ pairs.
    sceVu0FVECTOR center;
    f32 *vtop = center + 1;
    vtop[2] = vtop[0] = 1.0f;
    --vtop;
    vtop[2] = vtop[0] = 0.0f;
    flag = ShadowFan(pp, strip.first, matrix.Get(), center, model);
    if (flag < 0) return 0;
    visible |= flag;

    ShadowPoint origin;
    origin.Set(0.0f, 0.0f, 0.0f, 1.0f);
    ShadowBounds(projection, world, bounds, origin);
    return visible != 0;
}

extern "C" void func_002B4538(CShadowModel *src, CMatrix<f32> *world, CShadowModel::Color *color, s32 mode) {
    sceVu0IVECTOR *bounds;
    ShadowPacket pack;
    CGifPacket *pp = &pack;
    sceGsDrawEnv2 *env = draw_env;
    CShadowModel *model = (CShadowModel *)0x70000180;
    sceDmaSync(DmaChtoSPR, 0, 0);
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = (u32)model | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = sizeof(CShadowModel) / 16;
    dma[0] = 0x100;

    SetDrawEnv(pp);
    pp->Add(SCE_GS_FRAME_2, SCE_GS_SET_FRAME(0xB4, 10, 0, 0));
    pp->Add(SCE_GS_ZBUF_2, SCE_GS_SET_ZBUF(0x8C, SCE_GS_PSMZ16S & 0xF, 1));
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 1, 1));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    CShadowModel::Color *fill = (CShadowModel::Color *)pp->m_end;
    bounds = (sceVu0IVECTOR *)(fill + 1);
    fill->Set(128, 128, 128, 0);
    pp->m_end = (CGifPacket::CData *)(bounds + 2);
    pp->Terminate(0x441, 3, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 1, 0));
    pp->Add(SCE_GS_ALPHA_2, 0x42);
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST_2(0, 0, 0, 0, 0, 0, 1, 2));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    sceDmaSync(DmaChtoSPR, 0, 0);

    if (!ShadowDraw(pp, model, world, bounds)) return;

    CIVector *corners = (CIVector *)bounds;
    if (corners[0].x < 0x6C00) corners[0].x = 0x6C00;
    else if (corners[1].x > 0x9400) corners[1].x = 0x9400;
    if (corners[0].y < 0x7900) corners[0].y = 0x7900;
    else if (corners[1].y > 0x8700) corners[1].y = 0x8700;

    pp->Add(SCE_GS_FRAME_2, *(unsigned long *)&env->frame2);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, SCE_GS_SET_TEX0_2(0x1680, 10, 0, 10, 8, 1, 0, 0, 0, 0, 0, 0));
    pp->Add(SCE_GS_TEX1_2, 0);
    pp->Add(SCE_GS_CLAMP_2, 0);
    unsigned long alpha[2] = {0x48, 0x42};
    pp->Add(SCE_GS_ALPHA_2, alpha[mode]);
    pp->Add(SCE_GS_TEST_2, SCE_GS_SET_TEST_2(1, 7, 0, 0, 0, 0, 1, 1));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    pp->Add(SCE_GS_UV, SCE_GS_SET_UV((long)corners[0].x - ((ShadowOffset *)&env->xyoffset2)->x + 8,
                                    (long)corners[0].y - ((ShadowOffset *)&env->xyoffset2)->y + 8));
    pp->Add(SCE_GS_XYZ2, SCE_GS_SET_XYZ(corners[0].x, corners[0].y, 0));
    pp->Add(SCE_GS_RGBAQ, SCE_GS_SET_RGBAQ(color->r, color->g, color->b, color->a, 0));
    pp->Add(SCE_GS_UV, SCE_GS_SET_UV((long)corners[1].x - ((ShadowOffset *)&env->xyoffset2)->x + 8,
                                    (long)corners[1].y - ((ShadowOffset *)&env->xyoffset2)->y + 8));
    pp->Add(SCE_GS_XYZ2, SCE_GS_SET_XYZ(corners[1].x, corners[1].y, 0));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, SCE_GS_SET_PRIM(SCE_GS_PRIM_SPRITE, 0, 1, 0, 1, 0, 1, 1, 0));
    corners[1].x += 16;
    corners[1].y += 16;
    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_002B5830(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002B58D0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002B58F0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002B58F8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
