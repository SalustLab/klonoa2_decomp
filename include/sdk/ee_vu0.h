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

#endif
