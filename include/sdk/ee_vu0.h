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

/* Pool A at 0x002A2488..0x002A2494 broadcasts the scale in vf3.x. */
static inline void ee_scale_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR a, float scale) {
    __asm__ volatile("qmtc2 %2, $vf3\nlqc2 $vf2, 0(%1)\nvmulx.xyzw $vf1, $vf2, $vf3x\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (a), "r" (scale));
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

#endif
