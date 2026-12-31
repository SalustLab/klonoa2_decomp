#include "nakano/main.h"
#include "abe/ab_packet.h"
#include "abe.h"
#include <ee_qword.h>
#include <ee_vu0.h>

extern "C" {
#include "nakano/k_math.h"
}

struct CShadowTable {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    };
    struct Matrix {
        Row rows[4];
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
