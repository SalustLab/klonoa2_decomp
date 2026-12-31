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
