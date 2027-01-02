/* These VU0 operations leave the assembler in noreorder mode through
 * the next compiler-generated delay slot. Use only at verified sites. */
#ifndef KL2_EE_VU0_NOREORDER_H
#define KL2_EE_VU0_NOREORDER_H

#include <libvu0.h>

/* CamAngFollow 0x001C2184..0x001C218C precedes the call at 0x001C2190. */
static inline void ee_square_noreorder(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        ".set noreorder\n"
        "lqc2 $vf8, 0(%1)\n"
        "vmul.xyzw $vf5, $vf8, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* DrawSfxKlonoa_SS 0x0019B85C..0x0019B880. */
static inline void ee_project_vector_noreorder(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(
        ".set noreorder\n"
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

/* nkGetGimDist 0x00222E48, before the maximum-distance comparison. */
static inline void ee_itof4_noreorder(sceVu0FVECTOR dst, sceVu0IVECTOR src) {
    __asm__ volatile(
        ".set noreorder\n"
        "lqc2 $vf8, 0(%1)\n"
        "vitof4.xyzw $vf5, $vf8\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (dst), "r" (src));
}

/* kzOWM_Get_Rot_OnMove, branch at 0x0017A008. */
static inline float ee_sqrt_a2_noreorder(float x) {
    register float q __asm__("$6");
    __asm__ volatile(
        ".set noreorder\n"
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (q) : "0" (x));
    return q;
}

/* CamCCD 0x001C1C68..0x001C1C90. */
static inline float ee_sqrt_xz_f12_noreorder(const float *squares) {
    register float x __asm__("$f12") = squares[0];
    register float q __asm__("$6");
    x += squares[2];
    __asm__ volatile(
        ".set noreorder\n"
        "qmtc2 %0, $vf4\n"
        "vsqrt Q, $vf4x\n"
    : "=r" (q) : "0" (x));
    __asm__ volatile(
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
    : "=r" (x) : "0" (q));
    return x;
}

#endif
