#include "abe.h"

extern "C" {
#include "nakano/k_math.h"
}

struct CShadowTable {
    sceVu0FMATRIX matrix[128];
    s32 draw_num;
    void Clear() { draw_num = 0; }
};

struct CShadowModel {
    struct Point {
        f32 x, y, z, w;

        void Set(f32 x, f32 y, f32 z, f32 w) {
            this->x = x;
            this->y = y;
            this->z = z;
            this->w = w;
        }
    } point[2][16] __attribute__((aligned(16)));

    struct Color {
        s32 r, g, b, a;

        void Set(s32 red, s32 green, s32 blue, s32 alpha) {
            r = red;
            g = green;
            b = blue;
            a = alpha;
        }
    } color[3];

    void Init();
};

static CShadowTable matrix_table[2];
static CShadowModel shadow_model;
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

void func_002B4520(CShadowTable *&a, CShadowTable *&b) {
    CShadowTable *tmp = a;
    a = b;
    b = tmp;
}
