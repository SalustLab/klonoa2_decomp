/* Clean-room EE VU0 helpers derived from retail SLUS_201.51. */
#ifndef KL2_EE_VU0_H
#define KL2_EE_VU0_H

#include <libvu0.h>

/* DrawSfxKlonoa_SS 0x0019B844..0x0019B850 loads the four matrix columns. */
static inline void ee_load_matrix(sceVu0FMATRIX mtx) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%0)\n"
        "lqc2 $vf5, 16(%0)\n"
        "lqc2 $vf6, 32(%0)\n"
        "lqc2 $vf7, 48(%0)\n"
    : : "r" (mtx));
}

/* DrawSfxKlonoa_SS 0x0019B85C..0x0019B880 sets w to one, transforms
 * with vf4..vf7 and divides xyz by the resulting w. */
static inline void ee_project_vector(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vmove.w $vf8, $vf0\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vdiv Q, $vf0w, $vf12w\n"
        "vwaitq\n"
        "vmulq.xyz $vf12, $vf12, Q\n"
        "sqc2 $vf12, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* MichiPosi 0x001B20C0..0x001B20C8. */
static inline void ee_itof12(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vitof12.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* ChkHitPol 0x001B07F0..0x001B07F8. */
static inline void ee_itof4(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vitof4.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* HeroKabeCheck3 0x0019E02C..0x0019E034. */
static inline void ee_ftoi12(sceVu0IVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vftoi12.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* DrawEvRt 0x0018E250..0x0018E258. */
static inline void ee_ftoi4(sceVu0IVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vftoi4.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* SupRet 0x001AE45C..0x001AE464. */
static inline void ee_square(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vmul.xyzw $vf5, $vf8, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* CamCCD2 0x001BE5AC..0x001BE5C0 and CamCCD4 0x001BEBF8..0x001BEC0C
 * transfer both operands through a2. The compiler moves them to and from COP1. */
static inline float ee_sqrt(float x) {
    register float q __asm__("$6");
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (x));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

/* GetDistanceXZ 0x001B26B4..0x001B26C0 uses a2 for the entire
 * operation. GCC moves the result straight into the return register. */
static inline float ee_sqrt_a2(float x) {
    register float q __asm__("$6");
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (q) : "0" (x));
    return q;
}

/* CamInitNml 0x0018B738..0x0018B740 and CamFollow 0x0018BF84..0x0018BF8C. */
static inline void ee_itof0(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vitof0.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* The C++ compiler attributes each asm statement to its closing line. */
/* Pool A segment-plane intersection at 0x002A2444..0x002A2450. */
static inline void ee_sub_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf3, 0(%2)\nlqc2 $vf2, 0(%1)\nvsub.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* abJigenDraw +0xC24..0xC30. The second face edge overwrites its endpoint.
 * Both the input and the result use the endpoint address. */
static inline void ee_sub_assign_xyzw(sceVu0FVECTOR point, const sceVu0FVECTOR origin) {
    __asm__ volatile("lqc2 $vf3, 0(%2)\nlqc2 $vf2, 0(%1)\nvsub.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)\n" : : "r" (point), "r" (point), "r" (origin));
}

/* Pool A at 0x002A2488..0x002A2494 broadcasts the scale in vf3.x. */
static inline void ee_scale_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, float scale) {
    __asm__ volatile("qmtc2 %2, $vf3\nlqc2 $vf2, 0(%1)\nvmulx.xyzw $vf1, $vf2, $vf3x\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (scale));
}

/* 0x002A7958..0x002A796C broadcasts -1.0f through vf3.x to generate
 * the opposite edge of the lightning strip, including its w component. */
static inline void ee_negate_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a) {
    float scale = -1.0f;
    __asm__ volatile("qmtc2 %3, $vf3\nlqc2 $vf2, 0(%2)\nvmulx.xyzw $vf1, $vf2, $vf3x\nsqc2 $vf1, 0(%1)\n" : "=m" (*(u_long128 *)dst) : "r" (dst), "r" (a), "r" (scale), "m" (*(const u_long128 *)a));
}

/* Pool A at 0x002A2498..0x002A24A4. */
static inline void ee_add_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf3, 0(%2)\nlqc2 $vf2, 0(%1)\nvadd.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* Pool A at 0x002A29C4..0x002A29D0 multiplies the difference by itself. */
static inline void ee_mul_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf3, 0(%2)\nlqc2 $vf2, 0(%1)\nvmul.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* Pool A at 0x002A2A44..0x002A2A5C uses 0.5 for both weights. */
static inline void ee_blend_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b, float wa, float wb) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nlqc2 $vf3, 0(%2)\nqmtc2 %3, $vf4\nqmtc2 %4, $vf5\nvmulax.xyzw ACC, $vf2, $vf4x\nvmaddx.xyzw $vf1, $vf3, $vf5x\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b), "r" (wa), "r" (wb));
}

/* func_002FA658, 0x002FA6AC..0x002FA6C0. */
static inline void ee_cross(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf4, 0(%1)\nlqc2 $vf5, 0(%2)\nvopmula.xyz ACC, $vf4, $vf5\nvopmsub.xyz $vf6, $vf5, $vf4\nvsub.w $vf6, $vf6, $vf6\nsqc2 $vf6, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* func_002FA658, 0x002FA6D0..0x002FA6F4. */
static inline void ee_normalize(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf4, 0(%1)\nvmul.xyz $vf5, $vf4, $vf4\nvaddy.x $vf5, $vf5, $vf5y\nvaddz.x $vf5, $vf5, $vf5z\nvrsqrt Q, $vf0w, $vf5x\nvsub.xyzw $vf7, $vf0, $vf0\nvaddw.xyzw $vf7, $vf7, $vf4w\nvwaitq\nvmulq.xyz $vf7, $vf4, Q\nsqc2 $vf7, 0(%0)\n" : : "r" (dst), "r" (src));
}

/* Shabon A, 0x002B2C40..0x002B2C5C. */
static inline void ee_unit_matrix(sceVu0FMATRIX dst) {
    __asm__ volatile("vmove.xyzw $vf6, $vf0\nsqc2 $vf6, 48(%0)\nvmr32.xyzw $vf6, $vf6\nsqc2 $vf6, 32(%0)\nvmr32.xyzw $vf6, $vf6\nsqc2 $vf6, 16(%0)\nvmr32.xyzw $vf6, $vf6\nsqc2 $vf6, 0(%0)\n" : : "r" (dst));
}

/* Shabon A, 0x002B2C84..0x002B2CF0 and 0x002B2D28..0x002B2D94. */
static inline void ee_mul_matrix(sceVu0FMATRIX dst, sceVu0FMATRIX a, sceVu0FMATRIX b) {
    __asm__ volatile("lqc2 $vf8, 0(%1)\nlqc2 $vf9, 16(%1)\nlqc2 $vf10, 32(%1)\nlqc2 $vf11, 48(%1)\nlqc2 $vf12, 0(%2)\nlqc2 $vf13, 16(%2)\nlqc2 $vf14, 32(%2)\nlqc2 $vf15, 48(%2)\nvmulax.xyzw ACC, $vf8, $vf12x\nvmadday.xyzw ACC, $vf9, $vf12y\nvmaddaz.xyzw ACC, $vf10, $vf12z\nvmaddw.xyzw $vf4, $vf11, $vf12w\nvmulax.xyzw ACC, $vf8, $vf13x\nvmadday.xyzw ACC, $vf9, $vf13y\nvmaddaz.xyzw ACC, $vf10, $vf13z\nvmaddw.xyzw $vf5, $vf11, $vf13w\nvmulax.xyzw ACC, $vf8, $vf14x\nvmadday.xyzw ACC, $vf9, $vf14y\nvmaddaz.xyzw ACC, $vf10, $vf14z\nvmaddw.xyzw $vf6, $vf11, $vf14w\nvmulax.xyzw ACC, $vf8, $vf15x\nvmadday.xyzw ACC, $vf9, $vf15y\nvmaddaz.xyzw ACC, $vf10, $vf15z\nvmaddw.xyzw $vf7, $vf11, $vf15w\nsqc2 $vf4, 0(%0)\nsqc2 $vf5, 16(%0)\nsqc2 $vf6, 32(%0)\nsqc2 $vf7, 48(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* Smoke A +0xDE8..0xE54 and +0x20A4..0x2110. The right matrix
 * supplies all four input rows before the result replaces them. */
static inline void ee_premul_matrix(sceVu0FMATRIX dst, const sceVu0FMATRIX left) {
    __asm__ volatile("lqc2 $vf8, 0(%1)\nlqc2 $vf9, 16(%1)\nlqc2 $vf10, 32(%1)\nlqc2 $vf11, 48(%1)\nlqc2 $vf12, 0(%2)\nlqc2 $vf13, 16(%2)\nlqc2 $vf14, 32(%2)\nlqc2 $vf15, 48(%2)\nvmulax.xyzw ACC, $vf8, $vf12x\nvmadday.xyzw ACC, $vf9, $vf12y\nvmaddaz.xyzw ACC, $vf10, $vf12z\nvmaddw.xyzw $vf4, $vf11, $vf12w\nvmulax.xyzw ACC, $vf8, $vf13x\nvmadday.xyzw ACC, $vf9, $vf13y\nvmaddaz.xyzw ACC, $vf10, $vf13z\nvmaddw.xyzw $vf5, $vf11, $vf13w\nvmulax.xyzw ACC, $vf8, $vf14x\nvmadday.xyzw ACC, $vf9, $vf14y\nvmaddaz.xyzw ACC, $vf10, $vf14z\nvmaddw.xyzw $vf6, $vf11, $vf14w\nvmulax.xyzw ACC, $vf8, $vf15x\nvmadday.xyzw ACC, $vf9, $vf15y\nvmaddaz.xyzw ACC, $vf10, $vf15z\nvmaddw.xyzw $vf7, $vf11, $vf15w\nsqc2 $vf4, 0(%0)\nsqc2 $vf5, 16(%0)\nsqc2 $vf6, 32(%0)\nsqc2 $vf7, 48(%0)\n" : : "r" (dst), "r" (left), "r" (dst));
}

/* Shabon A, 0x002B2CF8..0x002B2D1C. */
static inline void ee_translate_matrix(sceVu0FMATRIX dst, sceVu0FMATRIX src, sceVu0FVECTOR pos) {
    __asm__ volatile("lqc2 $vf8, 0(%1)\nlqc2 $vf9, 16(%1)\nlqc2 $vf10, 32(%1)\nlqc2 $vf11, 48(%1)\nlqc2 $vf1, 0(%2)\nvadd.xyz $vf11, $vf11, $vf1\nsqc2 $vf8, 0(%0)\nsqc2 $vf9, 16(%0)\nsqc2 $vf10, 32(%0)\nsqc2 $vf11, 48(%0)\n" : : "r" (dst), "r" (src), "r" (pos));
}

/* Kiryu A, 0x0028B934..0x0028B958 and 0x0028BA7C..0x0028BAA0. */
static inline void ee_apply_matrix(sceVu0FVECTOR dst, sceVu0FMATRIX mtx, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%2)\nlqc2 $vf8, 0(%1)\nlqc2 $vf9, 16(%1)\nlqc2 $vf10, 32(%1)\nlqc2 $vf11, 48(%1)\nvmulax.xyzw ACC, $vf8, $vf2x\nvmadday.xyzw ACC, $vf9, $vf2y\nvmaddaz.xyzw ACC, $vf10, $vf2z\nvmaddw.xyzw $vf1, $vf11, $vf2w\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (mtx), "r" (src));
}

/* Kiryu A, 0x0028BAF4..0x0028BB04 keeps the first vector's w. */
static inline void ee_add_xyz(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf3, 0(%2)\nlqc2 $vf2, 0(%1)\nvadd.xyz $vf1, $vf2, $vf3\nvmove.w $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b));
}

/* CObjFixedModel::Init at 0x0026BF9C and 0x0026BFE8 uses vf2 and vf1. */
static inline void ee_itof4_vf2(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvitof4.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src));
}

/* abSetKazedamaB2 at 0x00289324..0x00289350 preserves the input w. */
static inline void ee_normalize_vf2(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvmove.xyzw $vf31, $vf2\nvmul.xyz $vf16, $vf2, $vf31\nvmr32.xyzw $vf31, $vf16\nvadd.x $vf29, $vf16, $vf31\nvmr32.xyzw $vf30, $vf31\nvadd.x $vf16, $vf29, $vf30\nvrsqrt Q, $vf0w, $vf16x\nvwaitq\nvmulq.xyzw $vf1, $vf2, Q\nvmove.w $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src));
}

/* Buppy B at 0x00247A24..0x00247A34 preserves the input w. */
static inline void ee_scale_xyz(sceVu0FVECTOR dst, sceVu0FVECTOR src, float scale) {
    __asm__ volatile("qmtc2 %2, $vf3\nlqc2 $vf2, 0(%1)\nvmulx.xyz $vf1, $vf2, $vf3x\nvmove.w $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src), "r" (scale));
}

/* BuppyStone A, 0x0024A818..0x0024A86C. */
static inline void ee_rotation_z(sceVu0FMATRIX dst, float c, float neg_s, float s) {
    __asm__ volatile("vmove.xyzw $vf9, $vf0\nvmr32.xyzw $vf8, $vf9\nvmr32.xyzw $vf7, $vf8\nqmtc2 %3, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.y $vf7, $vf5\nqmtc2 %2, $vf5\nvmove.x $vf7, $vf5\nvmr32.xyzw $vf6, $vf8\nqmtc2 %1, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.y $vf6, $vf5\nqmtc2 %3, $vf5\nvmove.x $vf6, $vf5\nsqc2 $vf6, 0(%0)\nsqc2 $vf7, 16(%0)\nsqc2 $vf8, 32(%0)\nsqc2 $vf9, 48(%0)\n" : : "r" (dst), "r" (s), "r" (neg_s), "r" (c));
}

/* abMirrorBegin 0x0025266C..0x002526C8. */
static inline void ee_rotation_x(sceVu0FMATRIX dst, float c, float neg_s, float s) {
    __asm__ volatile("vmove.xyzw $vf9, $vf0\nvmr32.xyzw $vf8, $vf9\nvmr32.xyzw $vf7, $vf8\nvmr32.xyzw $vf6, $vf7\nqmtc2 %2, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.w $vf4, $vf5\nqmtc2 %3, $vf5\nvmove.x $vf4, $vf5\nvmr32.xyzw $vf4, $vf4\nvmr32.xyzw $vf4, $vf4\nvmove.yz $vf8, $vf4\nqmtc2 %3, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.w $vf4, $vf5\nqmtc2 %1, $vf5\nvmove.x $vf4, $vf5\nvmr32.xyzw $vf4, $vf4\nvmr32.xyzw $vf4, $vf4\nvmove.yz $vf7, $vf4\nsqc2 $vf6, 0(%0)\nsqc2 $vf7, 16(%0)\nsqc2 $vf8, 32(%0)\nsqc2 $vf9, 48(%0)\n" : : "r" (dst), "r" (s), "r" (neg_s), "r" (c));
}

/* abMirrorBegin 0x00252768..0x002527B4. */
static inline void ee_rotation_y(sceVu0FMATRIX dst, float c, float neg_s, float s) {
    __asm__ volatile("vmove.xyzw $vf9, $vf0\nvmr32.xyzw $vf8, $vf9\nvmr32.xyzw $vf7, $vf8\nqmtc2 %3, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.z $vf8, $vf5\nqmtc2 %1, $vf5\nvmove.x $vf8, $vf5\nvmr32.xyzw $vf6, $vf7\nqmtc2 %2, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.z $vf6, $vf5\nqmtc2 %3, $vf5\nvmove.x $vf6, $vf5\nsqc2 $vf6, 0(%0)\nsqc2 $vf7, 16(%0)\nsqc2 $vf8, 32(%0)\nsqc2 $vf9, 48(%0)\n" : : "r" (dst), "r" (s), "r" (neg_s), "r" (c));
}

/* CEffectTable::Position 0x002559F4..0x002559FC converts vf2 into vf1. */
static inline void ee_itof0_vf2(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvitof0.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src));
}

/* LinerInterPolateMatrix 0x0020A2A8 and InterPolateMatrixLightTmp2
 * 0x0020A370 set vf1.x = t, vf2.w = 1 - t through a3. */
static inline void ee_blend_weights(float t) {
    register float weight __asm__("$7") = t;
    __asm__ volatile(
        "qmtc2 %0, $vf1\n"
        "vsubx.w $vf2, $vf0, $vf1x\n"
    : : "r" (weight));
}

/* 0x0020A2B4..0x0020A2F0 and 0x0020A37C..0x0020A3B8 blend all four
 * columns into vf11..vf14 with the weights in vf2.w and vf1.x. */
static inline void ee_blend_matrix(sceVu0FMATRIX a, sceVu0FMATRIX b) {
    __asm__ volatile(
        "lqc2 $vf3, 0(%0)\n"
        "lqc2 $vf4, 16(%0)\n"
        "lqc2 $vf5, 32(%0)\n"
        "lqc2 $vf6, 48(%0)\n"
        "lqc2 $vf7, 0(%1)\n"
        "lqc2 $vf8, 16(%1)\n"
        "lqc2 $vf9, 32(%1)\n"
        "lqc2 $vf10, 48(%1)\n"
        "vmulaw.xyzw ACC, $vf3, $vf2w\n"
        "vmaddx.xyzw $vf11, $vf7, $vf1x\n"
        "vmulaw.xyzw ACC, $vf4, $vf2w\n"
        "vmaddx.xyzw $vf12, $vf8, $vf1x\n"
        "vmulaw.xyzw ACC, $vf5, $vf2w\n"
        "vmaddx.xyzw $vf13, $vf9, $vf1x\n"
        "vmulaw.xyzw ACC, $vf6, $vf2w\n"
        "vmaddx.xyzw $vf14, $vf10, $vf1x\n"
    : : "r" (a), "r" (b) : "memory");
}

/* InterPolateMatrixLightTmp2 0x0020A3BC..0x0020A3C8. */
static inline void ee_store_blend(sceVu0FMATRIX dst) {
    __asm__ volatile(
        "sqc2 $vf11, 0(%0)\n"
        "sqc2 $vf12, 16(%0)\n"
        "sqc2 $vf13, 32(%0)\n"
        "sqc2 $vf14, 48(%0)\n"
    : : "r" (dst) : "memory");
}

/* LinerInterPolateMatrix 0x0020A2F4..0x0020A310 normalises vf11 into vf15. */
static inline void ee_normalize_blend_x(void) {
    __asm__ volatile(
        "vmul.xyz $vf3, $vf11, $vf11\n"
        "vaddy.x $vf3, $vf3, $vf3y\n"
        "vaddz.x $vf3, $vf3, $vf3z\n"
        "vrsqrt Q, $vf0w, $vf3x\n"
        "vsub.xyzw $vf15, $vf0, $vf0\n"
        "vaddw.xyzw $vf15, $vf15, $vf11w\n"
        "vwaitq\n"
        "vmulq.xyz $vf15, $vf11, Q\n"
    );
}

/* 0x0020A314..0x0020A344 removes the projection of vf12 onto vf15
 * before normalising the second axis into vf16. */
static inline void ee_orthogonalize_blend_y(void) {
    __asm__ volatile(
        "vmul.xyz $vf1, $vf12, $vf15\n"
        "vaddy.x $vf1, $vf1, $vf1y\n"
        "vaddz.x $vf1, $vf1, $vf1z\n"
        "vmulx.xyzw $vf2, $vf15, $vf1x\n"
        "vsub.xyzw $vf2, $vf12, $vf2\n"
        "vmul.xyz $vf3, $vf2, $vf2\n"
        "vaddy.x $vf3, $vf3, $vf3y\n"
        "vaddz.x $vf3, $vf3, $vf3z\n"
        "vrsqrt Q, $vf0w, $vf3x\n"
        "vsub.xyzw $vf16, $vf0, $vf0\n"
        "vaddw.xyzw $vf16, $vf16, $vf2w\n"
        "vwaitq\n"
        "vmulq.xyz $vf16, $vf2, Q\n"
    );
}

/* 0x0020A348..0x0020A364 forms the third axis from vf15 x vf16 and
 * stores the orthonormal basis with the translation from vf14. */
static inline void ee_store_blend_basis(sceVu0FMATRIX dst) {
    __asm__ volatile(
        "vopmula.xyz ACC, $vf15, $vf16\n"
        "vopmsub.xyz $vf17, $vf16, $vf15\n"
        "vsub.w $vf17, $vf17, $vf17\n"
        "vmove.xyzw $vf18, $vf14\n"
        "sqc2 $vf15, 0(%0)\n"
        "sqc2 $vf16, 16(%0)\n"
        "sqc2 $vf17, 32(%0)\n"
        "sqc2 $vf18, 48(%0)\n"
    : : "r" (dst) : "memory");
}

/* __sin 0x0020AB38..0x0020AB54 starts the series at x, with -x*x in vf10. */
static inline void ee_sine_angle(float angle) {
    register float x __asm__("$6") = angle;
    __asm__ volatile("qmtc2 %0, $vf8\n" : : "r" (x));
}

static inline void ee_sine_seed(float *coeff) {
    register float *table __asm__("$6") = coeff;
    __asm__ volatile(
        "lqc2 $vf11, 0(%0)\n"
        "vmove.x $vf9, $vf8\n"
        "vmul.x $vf10, $vf8, $vf8\n"
        "vsub.x $vf10, $vf0, $vf10\n"
    : : "r" (table) : "memory");
}

/* __cos 0x0020AB98..0x0020ABB8 starts the same recurrence at one. */
static inline void ee_cosine_angle(float angle) {
    register float x __asm__("$6") = angle;
    __asm__ volatile("qmtc2 %0, $vf10\n" : : "r" (x));
}

static inline void ee_cosine_seed(float *coeff) {
    register float *table __asm__("$6") = coeff;
    __asm__ volatile(
        "lqc2 $vf11, 0(%0)\n"
        "vaddw.x $vf8, $vf0, $vf0w\n"
        "vaddw.x $vf9, $vf0, $vf0w\n"
        "vmul.x $vf10, $vf10, $vf10\n"
        "vsub.x $vf10, $vf0, $vf10\n"
    : : "r" (table) : "memory");
}

/* 0x0020AB58..0x0020AB8C and 0x0020ABBC..0x0020ABF0 accumulate four
 * terms in vf8.x, scaling the last term in vf9.x by -x*x and a coefficient. */
static inline float ee_trig_series(void) {
    register float result __asm__("$6");
    __asm__ volatile(
        "vmul.x $vf9, $vf9, $vf10\n"
        "vmulx.x $vf9, $vf9, $vf11x\n"
        "vadd.x $vf8, $vf8, $vf9\n"
        "vmul.x $vf9, $vf9, $vf10\n"
        "vmuly.x $vf9, $vf9, $vf11y\n"
        "vadd.x $vf8, $vf8, $vf9\n"
        "vmul.x $vf9, $vf9, $vf10\n"
        "vmulz.x $vf9, $vf9, $vf11z\n"
        "vadd.x $vf8, $vf8, $vf9\n"
        "vmul.x $vf9, $vf9, $vf10\n"
        "vmulw.x $vf9, $vf9, $vf11w\n"
        "vadd.x $vf8, $vf8, $vf9\n"
        "qmfc2 %0, $vf8\n"
    : "=r" (result));
    return result;
}

/* __cos 0x0020ABF4 also exports vf8 in v0. */
static inline void ee_export_vf8(void) {
    __asm__ volatile("qmfc2 $2, $vf8\n" : : : "$2");
}

/* VU1 register dumps at 0x0022BB64, 0x0022BC4C and 0x0022BCC8 set vi1. */
static inline void ee_vu1_seek(int offset) {
    __asm__ volatile("ctc2 %0, $vi1" : : "r" (offset));
}

/* 0x0022BCD0..D8 forms the destination address between the VU1 read and store. */
static inline void ee_vu1_fetch(void) {
    __asm__ volatile("vlqi.xyzw $vf2, ($vi1++)");
}

static inline void ee_vu1_store(void *dst) {
    __asm__ volatile("sqc2 $vf2, 0(%0)\n" : : "r" (dst) : "memory");
}

/* 0x0022BB78..7C and 0x0022BC58..5C read one quadword and advance vi1. */
static inline void ee_vu1_read(void *dst) {
    __asm__ volatile("vlqi.xyzw $vf2, ($vi1++)");
    __asm__ volatile("sqc2 $vf2, 0(%0)\n" : : "r" (dst) : "memory");
}

/* Retail 0x002F4A00 advances a particle by its velocity, preserving W. */
static inline void ee_accum_xyz(sceVu0FVECTOR dst, sceVu0FVECTOR velocity) {
    __asm__ volatile("lqc2 $vf4, 0(%0)\nlqc2 $vf5, 0(%1)\nvadd.xyz $vf4, $vf4, $vf5\nsqc2 $vf4, 0(%0)\n" : : "r" (dst), "r" (velocity));
}

/* Retail 0x0022C7FC loads a transform for the fire vertex pipeline. */
static inline void ee_load_matrix_vf1(sceVu0FMATRIX m) {
    __asm__ volatile("lqc2 $vf1, 0(%0)\nlqc2 $vf2, 16(%0)\nlqc2 $vf3, 32(%0)\nlqc2 $vf4, 48(%0)\n" : : "r" (m));
}

/* Retail 0x0022CC4C assembles a packet from shared and indexed scratchpad slots. */
static inline void ee_fire_packet(void *dst, const void *base, const void *slot) {
    __asm__ volatile(
        "lqc2 $vf31, 256(%1)\n"
        "sqc2 $vf31, 0(%0)\n"
        "lqc2 $vf31, 128(%2)\n"
        "sqc2 $vf31, 16(%0)\n"
        "lqc2 $vf31, 272(%2)\n"
        "sqc2 $vf31, 32(%0)\n"
        "lqc2 $vf31, 80(%1)\n"
        "sqc2 $vf31, 48(%0)\n"
    : : "r" (dst), "r" (base), "r" (slot));
}

/* Retail 0x002340C0 multiplies a vector by the matrix loaded at 0x002340A8. */
static inline void ee_apply_matrix_vf1(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%1)\n"
        "vmulax.xyzw ACC, $vf1, $vf8x\n"
        "vmadday.xyzw ACC, $vf2, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf4, $vf8w\n"
        "sqc2 $vf12, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* KloSlideSide 0x001AB07C..0x001AB09C sums the squared X and Z components
 * in f12 and transfers the VU square root through a2 back to f12. */
static inline float ee_sqrt_xz_f12(const float *squares) {
    register float x __asm__("$f12") = squares[0];
    register float q __asm__("$6");
    x += squares[2];
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (x));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

/* RayCrsObj 0x00223080..0x00223094 and nkBalloonHit 0x00228D28..0x00228D3C
 * use vf4 and read Q through a2. Keep the result transfer even if unused. */
static inline float ee_sqrt_f0_transfer(float x) {
    float ret;
    __asm__ volatile(
        "mfc1 $6, %1\n"
        "qmtc2 $6, $vf4\n"
        "vsqrt Q, $vf4x\n"
        "vwaitq\n"
        "cfc2 $6, $vi22\n"
        "mtc1 $6, %0\n"
    : "=f" (ret) : "f" (x) : "$6");
    return ret;
}

/* KloSlideSide 0x001AB184..0x001AB198 returns the VU result via a2 to f1. */
static inline float ee_sqrt_f1(float value) {
    register float x __asm__("$f1");
    register float q __asm__("$6");
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (value));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

/* GetMichiRotXY4 0x001E1E94..0x001E1EB4 passes the XZ length to _atan2 in f13. */
static inline float ee_sqrt_xz_f13(const float *squares) {
    register float x __asm__("$f13") = squares[0];
    register float q __asm__("$6");
    x += squares[2];
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (x));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

/* InvRotMatrixZYX 0x001A4A78..0x001A4AA0 passes the length to atan2f in f13. */
static inline float ee_length2_f13(const float *v, int i, int j) {
    register float x __asm__("$f13") = v[i];
    register float q __asm__("$6");
    x *= x;
    x += v[j] * v[j];
    __asm__ volatile(
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (x));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

/* At 0x20ABF0..0x20ABF4 the scalar reaches the FPU before the
 * second copy of vf8 is exported in v0. Keep that dependency in
 * the operand list so the caller needs no fixed register. */
static inline float ee_export_cosine(float scalar) {
    __asm__ volatile("qmfc2 $2, $vf8\n" : : "f" (scalar) : "$2", "$6");
    return scalar;
}

/* 0x0022CBF8..0x0022CC30 emits the previous vertex and transforms the next.
 * 0x0022C5F0 stages the matrix at 0x70000000 and 0x0022C7FC loads vf1..vf4.
 * Retail materialises that base again at entry, then uses the resident
 * columns. The register input models the observed setup. No instruction
 * reads the GPR before the packet return replaces it at 0x0022CC38. */
static inline void ee_fire_vertex(void *dst, const void *pos, const void *data, const sceVu0FMATRIX matrix) {
    __asm__ volatile("vmulq.xyzw $vf8, $vf7, Q" : : "r" (matrix));
    __asm__ volatile("lqc2 $vf5, 0(%0)" : : "r" (pos));
    __asm__ volatile("vdiv Q, $vf0w, $vf6w");
    __asm__ volatile("lqc2 $vf28, 0(%0)" : : "r" (data));
    __asm__ volatile("lqc2 $vf29, 16(%0)" : : "r" (data));
    __asm__ volatile("vftoi4.xyzw $vf8, $vf8");
    __asm__ volatile("vmove.xyzw $vf7, $vf6");
    __asm__ volatile("sqc2 $vf28, 0(%0)" : : "r" (dst) : "memory");
    __asm__ volatile("sqc2 $vf29, 16(%0)" : : "r" (dst) : "memory");
    __asm__ volatile("sqc2 $vf8, 32(%0)" : : "r" (dst) : "memory");
    __asm__ volatile("vmulax.xyzw ACC, $vf1, $vf5x");
    __asm__ volatile("vmadday.xyzw ACC, $vf2, $vf5y");
    __asm__ volatile("vmaddaz.xyzw ACC, $vf3, $vf5z");
    __asm__ volatile("vmaddw.xyzw $vf6, $vf4, $vf5w");
}

/* RegisterInit_EFF, 0x00218148..0x00218164. The VU0 transform consumes
 * the matrix, clip and subtraction vectors with the two 16-bit masks. */
static inline void ee_load_effect_transform(sceVu0FMATRIX mtx, sceVu0FVECTOR *clip,
                                           unsigned short adc, unsigned short mac, sceVu0FVECTOR *sub) {
    __asm__ volatile("lqc2 $vf16, 0(%0)" : : "r" (mtx));
    __asm__ volatile("lqc2 $vf17, 16(%0)" : : "r" (mtx));
    __asm__ volatile("lqc2 $vf18, 32(%0)" : : "r" (mtx));
    __asm__ volatile("lqc2 $vf19, 48(%0)" : : "r" (mtx));
    __asm__ volatile("lqc2 $vf9, 0(%0)" : : "r" (clip));
    __asm__ volatile("ctc2 %0, $vi4" : : "r" (adc));
    __asm__ volatile("ctc2 %0, $vi5" : : "r" (mac));
    __asm__ volatile("lqc2 $vf11, 0(%0)" : : "r" (sub));
}

/* Shadow clamps both bounds at 0x002B515C..0x002B5168 and 0x002B5188..0x002B5194. */
static inline void ee_max_xyzw(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) { __asm__ volatile("lqc2 $vf2, 0(%1)\nlqc2 $vf3, 0(%2)\nvmax.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)" : : "r" (dst), "r" (a), "r" (b) : "memory"); }
static inline void ee_min_xyzw(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) { __asm__ volatile("lqc2 $vf2, 0(%1)\nlqc2 $vf3, 0(%2)\nvmini.xyzw $vf1, $vf2, $vf3\nsqc2 $vf1, 0(%0)" : : "r" (dst), "r" (a), "r" (b) : "memory"); }

/* Shadow 0x002B519C..0x002B51B4 and Hanabitama A 0x00275A40..0x00275A48, 0x00275A88..0x00275A90. */
static inline void ee_ftoi4_vf2(sceVu0IVECTOR dst, const sceVu0FVECTOR src) { __asm__ volatile("lqc2 $vf2, 0(%1)\nvftoi4.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)" : : "r" (dst), "r" (src) : "memory"); }

/* kitCalcInnerVal at 0x002327E0..0x002327F8 and 0x00232804..0x0023281C
 * reserves v0 for the transfer of vf5.x while both vector addresses are live. */
static inline float ee_inner_product_xyz(const sceVu0FVECTOR a, const sceVu0FVECTOR b) { float dot; __asm__ volatile("lqc2 $vf4, 0(%0)\nlqc2 $vf5, 0(%1)\nvmul.xyz $vf5, $vf4, $vf5\nvaddy.x $vf5, $vf5, $vf5y\nvaddz.x $vf5, $vf5, $vf5z" : : "r" (a), "r" (b) : "$2", "memory"); __asm__ volatile("qmfc2 %0, $vf5" : "=r" (dot)); return dot; }

/* func_002DFCD0 at 0x002DFF44..0x002DFF64 normalises XYZ in place and clears W. */
static inline void ee_normalize_xyz(sceVu0FVECTOR v) { __asm__ volatile("lqc2 $vf4, 0(%0)\nvmul.xyz $vf5, $vf4, $vf4\nvaddy.x $vf5, $vf5, $vf5y\nvaddz.x $vf5, $vf5, $vf5z\nvrsqrt Q, $vf0w, $vf5x\nvsub.xyzw $vf7, $vf0, $vf0\nvwaitq\nvmulq.xyz $vf7, $vf4, Q\nsqc2 $vf7, 0(%0)" : : "r" (v) : "memory"); }

/* 0x002E4E98..B4 advances position and velocity while preserving W.
 * Both loads and the store cover a full quadword. The scale stays live across the loop. */
static inline void ee_add_xyz_qword(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) { __asm__ volatile("lqc2 $vf4, 0(%2)\nlqc2 $vf5, 0(%3)\nvadd.xyz $vf4, $vf4, $vf5\nsqc2 $vf4, 0(%1)" : "=m" (*(u_long128 *)dst) : "r" (dst), "r" (a), "r" (b), "m" (*(const u_long128 *)a), "m" (*(const u_long128 *)b)); }

/* 0x002F4020..0x002F403C and 0x002F52DC..0x002F52F8 add XYZ,
 * retaining the first input's W when storing the whole of vf4. */
static inline void ee_add_xyz_vf4(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) { __asm__ volatile("lqc2 $vf4, 0(%1)\nlqc2 $vf5, 0(%2)\nvadd.xyz $vf4, $vf4, $vf5\nsqc2 $vf4, 0(%0)" : : "r" (dst), "r" (a), "r" (b) : "memory"); }

/* 0x002DB8F8..0x002DB900. The source is a four-word temporary.
 * The C++ compiler attributes the block to the closing line. */
static inline void ee_itof0_words(float *dst, const int *src) {
    __asm__ volatile("lqc2 $vf8, 0(%1)\nvitof0.xyzw $vf5, $vf8\nsqc2 $vf5, 0(%0)" : : "r" (dst), "r" (src) : "memory");
}

/* 0x002DBBA4..0x002DBBB0 transfers both input and result through a2. */
static inline float ee_sqrt_scalar_a2(float x) {
    register float q __asm__("$6");
    __asm__ volatile("qmtc2 %0, $vf4\nvsqrt Q, $vf4x\nvwaitq\ncfc2 %0, $vi22" : "=r" (q) : "0" (x));
    return q;
}

/* 0x0022AB1C..0x0022AB38. Both final rotations read vf5. */
static inline void ee_clip_basis(sceVu0FMATRIX dst) {
    __asm__ volatile("vmul.xyzw $vf4, $vf0, $vf0\nvmr32.xyzw $vf5, $vf0\nvmr32.xyzw $vf6, $vf5\nvmr32.xyzw $vf7, $vf5\nsqc2 $vf7, 0(%0)\nsqc2 $vf6, 16(%0)\nsqc2 $vf5, 32(%0)\nsqc2 $vf4, 48(%0)" : : "r" (dst) : "memory");
}

/* 0x0022B9A4..0x0022B9B8. The caller consumes only the X component. */
static inline void ee_dist_squared_xz(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) {
    __asm__ volatile("lqc2 $vf4, 0(%1)\nlqc2 $vf5, 0(%2)\nvsub.xz $vf6, $vf4, $vf5\nvmul.xz $vf7, $vf6, $vf6\nvaddz.x $vf8, $vf7, $vf7z\nsqc2 $vf8, 0(%0)" : : "r" (dst), "r" (a), "r" (b) : "memory");
}

/* CObjTakiB::OnDrEff 0x002D38C0..0x002D3914 writes the rotated
 * XY axes and the unchanged Z and W axes through the same base. */
static inline void ee_rotation_z_pairs(sceVu0FMATRIX dst, float c, float neg_s, float s) {
    __asm__ volatile("vmove.xyzw $vf9, $vf0\nvmr32.xyzw $vf8, $vf9\nvmr32.xyzw $vf7, $vf8\nqmtc2 %3, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.y $vf7, $vf5\nqmtc2 %2, $vf5\nvmove.x $vf7, $vf5\nvmr32.xyzw $vf6, $vf8\nqmtc2 %1, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmr32.xyzw $vf5, $vf5\nvmove.y $vf6, $vf5\nqmtc2 %3, $vf5\nvmove.x $vf6, $vf5\nsqc2 $vf6, 0(%0)\nsqc2 $vf7, 16(%0)\n" : : "r" (dst), "r" (s), "r" (neg_s), "r" (c));
    __asm__ volatile("sqc2 $vf8, 32(%0)\nsqc2 $vf9, 48(%0)\n" : : "r" (dst));
}

/* CPacketStrip::DrawNormal reloads the scratchpad words at 0x70000040
 * after stores through a separate view. See 0x2AB120, 0x2AB16C and 0x2AB198. */
static inline void ee_spad_itof4(sceVu0FVECTOR dst, const sceVu0IVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvitof4.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src) : "memory");
}

static inline void ee_spad_itof12(sceVu0FVECTOR dst, const sceVu0IVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvitof12.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src) : "memory");
}

#endif
