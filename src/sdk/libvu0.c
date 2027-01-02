/* Clean-room reconstruction from SLUS_201.51. The XYZ product at 0x00304B98
 * uses the same VU0 sequence as kitVu0InnerProduct at 0x00233728. */
#include <types.h>
#include <ee_vu_control.h>
#include <ee_interrupt.h>
#include <libvu0.h>
#include <ee_vu0.h>
#include <ee_vu0_geometry.h>
#include <ee_vu0_vectors.h>

extern void sceVu0MulMatrix(sceVu0FMATRIX out, sceVu0FMATRIX a, sceVu0FMATRIX b);

void sceVu0ApplyMatrix(sceVu0FVECTOR out, sceVu0FMATRIX matrix, sceVu0FVECTOR v) {
    ee_load_matrix(matrix);
    ee_transform_homogeneous(out, v);
}

void sceVu0OuterProduct(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    ee_cross(out, a, b);
}

float sceVu0InnerProduct(sceVu0FVECTOR a, sceVu0FVECTOR b) {
    return ee_inner_product_xyz_result(a, b);
}

void sceVu0Normalize(sceVu0FVECTOR out, sceVu0FVECTOR src) {
    ee_unit_direction(out, src);
}

void sceVu0TransposeMatrix(sceVu0FMATRIX out, sceVu0FMATRIX src) {
    ee_transpose_columns(out, src, 0);
}

void sceVu0InversMatrix(sceVu0FMATRIX out, sceVu0FMATRIX src) {
    ee_transpose_columns(out, src, 1);
}

void sceVu0DivVector(sceVu0FVECTOR out, sceVu0FVECTOR src, float scale) {
    ee_load_vf4(src);
    ee_div_vf4_xyzw(out, scale);
}

void sceVu0DivVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR src, float scale) {
    ee_load_vf4(src);
    ee_div_vf4_xyz(out, scale);
}

void sceVu0InterVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t) {
    ee_load_vf4_vf5(a, b);
    ee_lerp_vf4_vf5_xyzw(out, t);
}

void sceVu0AddVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    ee_add_vf4_vf5(out, a, b);
}

void sceVu0SubVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    ee_sub_vf4_vf5(out, a, b);
}

void sceVu0MulVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    ee_mul_vf4_vf5(out, a, b);
}

void sceVu0ScaleVector(sceVu0FVECTOR out, sceVu0FVECTOR src, float scale) {
    ee_load_vf4(src);
    ee_scale_vf4_xyzw(out, scale);
}

void sceVu0TransMatrix(sceVu0FMATRIX out, sceVu0FMATRIX src, sceVu0FVECTOR offset) {
    ee_translate_columns(out, src, offset);
}

/* 0x00304DA8 uses a2 for the aligned quadword. The compiler emits
 * both transfers, placing the store in the return delay slot. */
void sceVu0CopyVector(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    register u128 vector __asm__("$6") = *(const u128 *)src;

    *(u128 *)dest = vector;
}

/* At 0x00304DB8..0x00304DD8 all four columns are in a2, a3, t0 and
 * t1 before any store. The same register sequence occurs in
 * ee_copy_matrix_gpr, with a different schedule for the final store.
 * At -O2 the scheduler moves the last load/store pair to the front. */
void sceVu0CopyMatrix(sceVu0FMATRIX dest, sceVu0FMATRIX src) {
    const u128 *in = (const u128 *)src;
    u128 *out = (u128 *)dest;
    register u128 col1 __asm__("$7") = in[1];
    register u128 col2 __asm__("$8") = in[2];
    register u128 col3 __asm__("$9") = in[3];
    register u128 col0 __asm__("$6") = in[0];

    out[1] = col1;
    out[2] = col2;
    out[3] = col3;
    out[0] = col0;
}

void sceVu0FTOI4Vector(sceVu0IVECTOR out, sceVu0FVECTOR src) {
    ee_ftoi4_vf4(out, src);
}

void sceVu0FTOI0Vector(sceVu0IVECTOR out, sceVu0FVECTOR src) {
    ee_ftoi0_vf4(out, src);
}

void sceVu0ITOF4Vector(sceVu0FVECTOR out, sceVu0IVECTOR src) {
    ee_itof4_vf4(out, src);
}

void sceVu0ITOF0Vector(sceVu0FVECTOR out, sceVu0IVECTOR src) {
    ee_itof0_vf4(out, src);
}

void sceVu0UnitMatrix(sceVu0FMATRIX out) {
    ee_identity_columns(out);
}

void sceVu0RotMatrix(sceVu0FMATRIX dest, sceVu0FMATRIX src, sceVu0FVECTOR rotation) {
    sceVu0RotMatrixZ(dest, src, rotation[2]);
    sceVu0RotMatrixY(dest, dest, rotation[1]);
    sceVu0RotMatrixX(dest, dest, rotation[0]);
}

void sceVu0ClampVector(sceVu0FVECTOR out, sceVu0FVECTOR src, float min, float max) {
    ee_clamp_xyzw(out, src, min, max);
}

void sceVu0CameraMatrix(sceVu0FMATRIX out, sceVu0FVECTOR position, sceVu0FVECTOR forward,
                        sceVu0FVECTOR up) {
    sceVu0FMATRIX camera;
    sceVu0FVECTOR right;

    sceVu0UnitMatrix(camera);
    sceVu0OuterProduct(right, up, forward);
    sceVu0Normalize(camera[0], right);
    sceVu0Normalize(camera[2], forward);
    sceVu0OuterProduct(camera[1], camera[2], camera[0]);
    sceVu0TransMatrix(camera, camera, position);
    sceVu0InversMatrix(out, camera);
}

void sceVu0NormalLightMatrix(sceVu0FMATRIX out, sceVu0FVECTOR first, sceVu0FVECTOR second,
                             sceVu0FVECTOR third) {
    sceVu0FVECTOR incoming;

    sceVu0ScaleVector(incoming, first, -1.0f);
    sceVu0Normalize(out[0], incoming);
    sceVu0ScaleVector(incoming, second, -1.0f);
    sceVu0Normalize(out[1], incoming);
    sceVu0ScaleVector(incoming, third, -1.0f);
    sceVu0Normalize(out[2], incoming);
    out[3][0] = out[3][1] = out[3][2] = 0.0f;
    out[3][3] = 1.0f;
    sceVu0TransposeMatrix(out, out);
}

void sceVu0LightColorMatrix(sceVu0FMATRIX lights, sceVu0FVECTOR light0, sceVu0FVECTOR light1,
                            sceVu0FVECTOR light2, sceVu0FVECTOR ambient) {
    sceVu0CopyVector(lights[0], light0);
    sceVu0CopyVector(lights[1], light1);
    sceVu0CopyVector(lights[2], light2);
    sceVu0CopyVector(lights[3], ambient);
}

void sceVu0ViewScreenMatrix(sceVu0FMATRIX out, float screenZ, float sx, float sy, float cx, float cy,
                            float minZ, float maxZ, float nearZ, float farZ) {
    sceVu0FMATRIX screen;
    float offsetZ = (-maxZ * nearZ + minZ * farZ) / (-nearZ + farZ);
    float scaleZ = farZ * nearZ * (-minZ + maxZ) / (-nearZ + farZ);

    sceVu0UnitMatrix(out);
    out[0][0] = screenZ;
    out[1][1] = screenZ;
    out[2][2] = 0.0f;
    out[3][3] = 0.0f;
    out[2][3] = out[3][2] = 1.0f;
    sceVu0UnitMatrix(screen);
    screen[0][0] = sx;
    screen[1][1] = sy;
    screen[2][2] = scaleZ;
    screen[3][0] = cx;
    screen[3][1] = cy;
    screen[3][2] = offsetZ;
    sceVu0MulMatrix(out, screen, out);
}

void sceVu0DropShadowMatrix(sceVu0FMATRIX out, sceVu0FVECTOR light, float a, float b, float c,
                            int point) {
    if (point) {
        float x = light[0];
        float y = light[1];
        float z = light[2];
        float dot = 1.0f - (a * x + b * y + c * z);

        out[0][0] = a * x + dot;
        out[1][0] = b * x;
        out[2][0] = c * x;
        out[3][0] = -x;
        out[0][1] = a * y;
        out[1][1] = b * y + dot;
        out[2][1] = c * y;
        out[3][1] = -y;
        out[0][2] = a * z;
        out[1][2] = b * z;
        out[2][2] = c * z + dot;
        out[3][2] = -z;
        out[0][3] = a;
        out[1][3] = b;
        out[2][3] = c;
        out[3][3] = dot - 1.0f;
    } else {
        float x = light[0];
        float y = light[1];
        float z = light[2];
        float dot = a * x + b * y + c * z;
        float scale = -1.0f / dot;

        out[0][0] = scale * (a * x - dot);
        out[1][0] = scale * (b * x);
        out[2][0] = scale * (c * x);
        out[3][0] = scale * -x;
        out[0][1] = scale * (a * y);
        out[1][1] = scale * (b * y - dot);
        out[2][1] = scale * (c * y);
        out[3][1] = scale * -y;
        out[0][2] = scale * (a * z);
        out[1][2] = scale * (b * z);
        out[2][2] = scale * (c * z - dot);
        out[3][2] = scale * -z;
        out[0][3] = 0.0f;
        out[1][3] = 0.0f;
        out[2][3] = 0.0f;
        out[3][3] = scale * -dot;
    }
}

void sceVu0RotTransPers(sceVu0IVECTOR out, sceVu0FMATRIX m, sceVu0FVECTOR src, int mode) {
    ee_load_matrix(m);
    ee_project_screen(out, src, mode);
}

void sceVu0CopyVectorXYZ(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    dest[0] = src[0];
    dest[1] = src[1];
    dest[2] = src[2];
}

void sceVu0InterVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t) {
    ee_load_vf4_vf5(a, b);
    ee_lerp_vf4_vf5_xyz(out, t);
}

void sceVu0ScaleVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR src, float scale) {
    ee_load_vf4(src);
    ee_scale_vf4_xyz(out, scale);
}

/* Two lanes of 4096.0f, the upper X and Y bounds. */
#define SCREEN_LIMIT_XY 0x4580000045800000ULL

int sceVu0ClipScreen(sceVu0FVECTOR p) {
    ee_clear_vf4();
    return ee_screen_flags(p, SCREEN_LIMIT_XY) & 0xC0;
}

int sceVu0ClipScreen3(sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c) {
    ee_clear_vf4();
    return ee_triangle_flags(a, b, c, SCREEN_LIMIT_XY) & 0xC0;
}

/* Two quadwords at 0x003D9660..0x003D967F. The VIF stream sets
 * CYCLE and MASK, then MODE and ITOP, with NOPs after the last command. */
static qword_uni resetCommands[2] = {
    { .u_u32 = {0x01000404, 0x20000000, 0, 0x05000000} },
    { .u_u32 = {0x04000000, 0, 0, 0} }
};

void sceVpu0Reset(void) {
    register vu32 *mark __asm__("$2") = (vu32 *)0x10003830;
    register vu32 *err __asm__("$4") = (vu32 *)0x10003820;
    register vu32 *fbrst __asm__("$3") = (vu32 *)0x10003810;
    register const qword_uni *stream __asm__("$4");
    register volatile u128 *fifo __asm__("$5");
    register u128 first __asm__("$2");
    register u128 second __asm__("$3");

    *mark = 0;
    *err = 0;
    *fbrst = 1;
    ee_vu_write_fbrst(ee_vu_fbrst_t0() | 2);
    ee_sync_p();
    stream = resetCommands;
    fifo = (volatile u128 *)0x10004000;
    first = stream[0].u_u128;
    *fifo = first;
    second = stream[1].u_u128;
    /* The volatile first write preserves both submissions. The last
     * write uses the return delay slot at 0x00305838. */
    *(u128 *)fifo = second;
}
