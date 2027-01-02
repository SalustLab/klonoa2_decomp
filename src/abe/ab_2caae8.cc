#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_draw.h"

extern "C" {
#include "nakano/k_math.h"
}

// The initializer and the draw call at 0x2CAEF0 both use 0x3BE530.
// The constructor table points to 0x2CBEB0 for 16 points and two colours.
struct BeamModel {
    struct Point {
        sceVu0FVECTOR v;
        Point() {}
    } point[16];

    struct Colour {
        sceVu0IVECTOR v;
        Colour() {}
        void Set(s32 r, s32 g, s32 b) {
            v[0] = r;
            v[1] = g;
            v[2] = b;
        }
    } colour[2];

    f32 height[2];

    static BeamModel *Scratch() { return (BeamModel *)0x700001A0; }

    static void *operator new(unsigned int, void *address) { return address; }
};

extern BeamModel D_3BE530;

extern "C" void func_002CAAE8() {
    BeamModel *model = &D_3BE530;
    f32 angle = -M_PIf;
    s32 i;
    for (i = 0; i < 16; i++) {
        f32 x = _sin(angle);
        f32 z = _cos(angle);
        model->point[i].v[0] = x;
        model->point[i].v[1] = 0.0f;
        model->point[i].v[2] = z;
        model->point[i].v[3] = 1.0f;
        angle += M_TWOPIf / 16;
    }
    model->height[0] = 0.0f;
    model->height[1] = 1.0f;
    for (i = 0; i < 2; i++) {
        model->colour[i].v[3] = 64 + 64 * i;
        model->colour[i].Set(128, 128, 128);
    }
}

extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void func_002CAF30(BeamModel *, sceVu0FMATRIX, s32 *, s32);

struct BeamDraw {
    static void ZAxis() {
        ((f32 *)0x70000010)[0] = 0.0f;
        ((f32 *)0x70000010)[1] = 0.0f;
        ((f32 *)0x70000010)[2] = 1.0f;
        ((f32 *)0x70000010)[3] = 0.0f;
    }

    static void SetScale(f32 *p, f32 x, f32 y, f32 z) {
        p[0] = x;
        p[1] = y;
        p[2] = z;
    }

    static void BuildBasis(sceVu0FMATRIX dst, f32 *x, f32 *y) {
        sceVu0FVECTOR right, up, forward;
        ee_normalize_vf2(right, x);
        ee_normalize_vf2(up, y);
        func_00243508(forward, right, up);
        f32 *z = forward;
        ee_unit_matrix(dst);
        ee_copy_qword(dst[0], right);
        ee_copy_qword(dst[1], up);
        ee_copy_qword(dst[2], z);
    }

    static void ApplyScale(sceVu0FMATRIX dst, f32 *scale) {
        sceVu0FMATRIX m;
        ee_unit_matrix(m);
        m[0][0] = scale[0];
        m[1][1] = scale[1];
        m[2][2] = scale[2];
        ee_mul_matrix(dst, dst, m);
    }

};

extern "C" void func_002CABD0(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length) {
    ee_copy_qword((void *)0x70000190, dir);
    ((f32 *)0x70000190)[3] = 0.0f;
    BeamDraw::ZAxis();
    func_00243508((f32 *)0x70000180, (f32 *)0x70000010, (f32 *)0x70000190);
    BeamDraw::SetScale((f32 *)0x70000010, width, length, width);
    {
        f32 *scale = (f32 *)0x70000010;
        sceVu0FVECTOR *rows = (sceVu0FVECTOR *)0x70000080;
        sceVu0FVECTOR *basis = (sceVu0FVECTOR *)0x70000080;
        BeamDraw::BuildBasis(basis, (f32 *)0x70000180, (f32 *)0x70000190);
        rows[2][3] = 0.0f;
        rows[1][3] = 0.0f;
        rows[0][3] = 0.0f;
        BeamDraw::ApplyScale(basis, scale);
    }
    ee_translate_matrix(*(sceVu0FMATRIX *)0x70000080, *(sceVu0FMATRIX *)0x70000080, pos);
    ee_mul_matrix(*(sceVu0FMATRIX *)0x70000080, GameGbl.wvm, *(sceVu0FMATRIX *)0x70000080);
    func_002CAF30(&D_3BE530, *(sceVu0FMATRIX *)0x70000080, colour, 0);
}

extern "C" void thunk_FUN_002cabd0(f32 *pos, f32 *dir, s32 *colour, f32 width, f32 length) {
    func_002CABD0(pos, dir, colour, width, length);
}

// The two XYOFFSET_2 fields at draw_env + 0x20 occupy the low 16 bits
// of successive words. The sprite samples the centre of each texel.
struct BeamOffset {
    unsigned long x : 16;
    unsigned long : 16;
    unsigned long y : 16;
    unsigned long : 16;
};

static inline bool BeamClipped(const CIVector &q) {
    return ((q.x | q.y | (q.z >> 4)) >> 16) != 0;
}

struct BeamVertex {
    BeamModel::Colour rgba;
    CIVector xyz __attribute__((aligned(16)));

    BeamVertex operator=(const BeamVertex &v) {
        ee_copy_qword(rgba.v, v.rgba.v);
        ee_copy_qword(&xyz, &v.xyz);
        return *this;
    }
};

struct BeamPacket : CGifPacket {
    BeamPacket() { Init((void *)0x700002D0); }
};

struct BeamCursor {
    CGifPacket::CData *data;
    BeamCursor(CGifPacket *pp) : data(pp->m_end) {}
    CGifPacket::CData *Get() { return data; }
    static BeamVertex *Begin(CGifPacket *pp) { return (BeamVertex *)BeamCursor(pp).Get(); }
};

static inline BeamVertex *DrawRing(CGifPacket *pp, BeamModel *model, sceVu0FMATRIX m, s32 ring) {
    // Each packed vertex has one RGBAQ and one XYZF2 quadword.
    BeamVertex *first = BeamCursor::Begin(pp);
    s32 *colour = model->colour[ring].v;
    BeamVertex *v = first;
    s32 i = 0;
    f32 y = model->height[ring];
    BeamModel::Point *point = model->point;
    CIVector *xyz = &first->xyz;
    for (; i < 16; xyz += 2, v++, point++, i++) {
        ee_copy_qword(v->rgba.v, colour);
        CFVector *p = (CFVector *)point->v;
        p->y = y;
        abVu0RotTransPers(&xyz->x, m, &p->x, 0);
        xyz->w = 0;
        if (BeamClipped(*xyz)) return NULL;
    }
    pp->m_end = (CGifPacket::CData *)v;
    pp->Terminate(0x41, 2, 0x24D);
    return first;
}

static inline BeamVertex *DrawSideRing(BeamVertex *&v, BeamModel *model, sceVu0FMATRIX m,
                                       s32 ring, BeamVertex *previous, s32 stride, s32 *colour) {
    f32 y = model->height[ring];
    BeamVertex *next = v + 1;
    for (s32 i = 0; i < 16; i++) {
        *v = *previous;
        previous += stride;
        v++;
        ee_copy_qword(v->rgba.v, colour);
        CFVector *p = (CFVector *)BeamModel::Scratch()->point[i].v;
        p->y = y;
        abVu0RotTransPers(&v->xyz.x, m, &p->x, 0);
        v->xyz.w = 0;
        if (BeamClipped(v->xyz)) return NULL;
        v++;
    }
    return next;
}

static inline bool DrawModel(CGifPacket *pp, BeamModel *model, sceVu0FMATRIX m) {
    // The strip starts on the last bottom vertex and closes on the first top vertex.
    BeamVertex *bottom = DrawRing(pp, model, m, 0);
    if (!bottom) return false;
    BeamVertex *cursor = (BeamVertex *)pp->m_end;
    *cursor++ = bottom[15];
    for (s32 ring = 1, stride = 1; ring < 2; ring++, stride = 2) {
        bottom = DrawSideRing(cursor, model, m, ring, bottom, stride, model->colour[ring].v);
        if (!bottom) return false;
    }
    BeamVertex *last = cursor++;
    BeamVertex *end = cursor;
    *last = *bottom;
    pp->m_end = (CGifPacket::CData *)end;
    pp->Terminate(0x41, 2, 0x24C);
    return DrawRing(pp, model, m, 1) != NULL;
}

extern "C" void func_002CAF30(BeamModel *src, sceVu0FMATRIX world, s32 *color, s32 mode) {
    sceVu0IVECTOR *bounds;
    BeamPacket pack;
    CGifPacket *pp = &pack;
    sceGsDrawEnv2 *env = draw_env;
    BeamModel *model = BeamModel::Scratch();
    sceDmaSync(DmaChtoSPR, 0, 0);
    volatile u32 *dma = D9_CHCR;
    dma[0x80 / 4] = (u32)model | 0x80000000;
    dma[0x10 / 4] = (u32)src;
    dma[0x20 / 4] = sizeof(BeamModel) / 16;
    dma[0] = 0x100;

    SetDrawEnv(pp);
    pp->Add(SCE_GS_FRAME_2, SCE_GS_SET_FRAME(0xB4, 10, 0, 0));
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_TEST_2, 0x30000);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    BeamModel::Colour *fill = (BeamModel::Colour *)pp->m_end;
    bounds = (sceVu0IVECTOR *)(fill + 1);
    fill->Set(128, 128, 128);
    fill->v[3] = 0;
    pp->m_end = (CGifPacket::CData *)(bounds + 2);
    pp->Terminate(0x441, 3, 0x206);
    pp->Add(SCE_GS_ALPHA_2, 0x42);
    pp->Add(SCE_GS_TEST_2, 0x50000);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
    sceDmaSync(DmaChtoSPR, 0, 0);

    {
        sceVu0FVECTOR *proj = GameGbl.d_vsm;
        ParticleMatrix mat;
        sceVu0FVECTOR *m = mat.Get();
        bounds[0][0] = 0x6C00;
        bounds[0][1] = 0x7900;
        bounds[1][0] = 0x9400;
        bounds[1][1] = 0x8700;
        ee_mul_matrix(m, proj, world);
        if (!DrawModel(pp, model, m)) return;
    }

    CIVector *corners = (CIVector *)bounds;
    if (corners[0].x < 0x6C00) corners[0].x = 0x6C00;
    else if (corners[1].x > 0x9400) corners[1].x = 0x9400;
    if (corners[0].y < 0x7900) corners[0].y = 0x7900;
    else if (corners[1].y > 0x8700) corners[1].y = 0x8700;

    pp->Add(SCE_GS_FRAME_2, *(unsigned long *)&env->frame2);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, 0x628029680UL);
    pp->Add(SCE_GS_TEX1_2, 0);
    pp->Add(SCE_GS_CLAMP_2, 0);
    unsigned long alpha[2] = {0x48, 0x42};
    pp->Add(SCE_GS_ALPHA_2, alpha[mode]);
    pp->Add(SCE_GS_TEST_2, 0x3000F);
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);

    pp->Add(SCE_GS_UV, SCE_GS_SET_UV((long)corners[0].x - ((BeamOffset *)&env->xyoffset2)->x + 8,
                                      (long)corners[0].y - ((BeamOffset *)&env->xyoffset2)->y + 8));
    pp->Add(SCE_GS_XYZ2, SCE_GS_SET_XYZ(corners[0].x, corners[0].y, 0));
    pp->Add(SCE_GS_RGBAQ, SCE_GS_SET_RGBAQ(color[0], color[1], color[2], color[3], 0));
    pp->Add(SCE_GS_UV, SCE_GS_SET_UV((long)corners[1].x - ((BeamOffset *)&env->xyoffset2)->x + 8,
                                      (long)corners[1].y - ((BeamOffset *)&env->xyoffset2)->y + 8));
    pp->Add(SCE_GS_XYZ2, SCE_GS_SET_XYZ(corners[1].x, corners[1].y, 0));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0x356);
    corners[1].x += 16;
    corners[1].y += 16;

    SetDrawEnv(pp);
    sceDmaSync(DmaChGIF, 0, 0);
    pp->SendFromSPAD();
    sceDmaSync(DmaChGIF, 0, 0);
}

extern "C" void func_002CBEB0() {
    new (&D_3BE530) BeamModel;
}

extern "C" void func_002CBF00(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002CBFA0(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002CBFC0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002CBFC8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
