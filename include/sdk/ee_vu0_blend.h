/* Clean-room VU0 blends from SLUS_201.51. */
#ifndef KL2_EE_VU0_BLEND_H
#define KL2_EE_VU0_BLEND_H

#include <libvu0.h>

/* 0x00111F70 loads four column-major matrices into vf16 through vf31.
 * The vertex operation below consumes them across repeated calls. */
static inline void ee_load_envelope_matrices(sceVu0FMATRIX m0, sceVu0FMATRIX m1,
                                             sceVu0FMATRIX m2, sceVu0FMATRIX m3) {
    __asm__ volatile(
        "lqc2 $vf16, 0(%0)\n"
        "lqc2 $vf17, 16(%0)\n"
        "lqc2 $vf18, 32(%0)\n"
        "lqc2 $vf19, 48(%0)\n"
        "lqc2 $vf20, 0(%1)\n"
        "lqc2 $vf21, 16(%1)\n"
        "lqc2 $vf22, 32(%1)\n"
        "lqc2 $vf23, 48(%1)\n"
        "lqc2 $vf24, 0(%2)\n"
        "lqc2 $vf25, 16(%2)\n"
        "lqc2 $vf26, 32(%2)\n"
        "lqc2 $vf27, 48(%2)\n"
        "lqc2 $vf28, 0(%3)\n"
        "lqc2 $vf29, 16(%3)\n"
        "lqc2 $vf30, 32(%3)\n"
        "lqc2 $vf31, 48(%3)\n"
    : : "r" (m0), "r" (m1), "r" (m2), "r" (m3) : "memory");
}

/* 0x00111FB8 transforms one vertex by all four matrices, then blends
 * the four results by weight. Three VU cycles precede the store. */
static inline void ee_blend_vertex(sceVu0FVECTOR dst, sceVu0FVECTOR v, sceVu0FVECTOR weights) {
    __asm__ volatile(
        "lqc2 $vf1, 0(%1)\n"
        "lqc2 $vf2, 0(%2)\n"
        "vmulax.xyzw ACC, $vf16, $vf1x\n"
        "vmadday.xyzw ACC, $vf17, $vf1y\n"
        "vmaddaz.xyzw ACC, $vf18, $vf1z\n"
        "vmaddw.xyzw $vf4, $vf19, $vf1w\n"
        "vmulax.xyzw ACC, $vf20, $vf1x\n"
        "vmadday.xyzw ACC, $vf21, $vf1y\n"
        "vmaddaz.xyzw ACC, $vf22, $vf1z\n"
        "vmaddw.xyzw $vf5, $vf23, $vf1w\n"
        "vmulax.xyzw ACC, $vf24, $vf1x\n"
        "vmadday.xyzw ACC, $vf25, $vf1y\n"
        "vmaddaz.xyzw ACC, $vf26, $vf1z\n"
        "vmaddw.xyzw $vf6, $vf27, $vf1w\n"
        "vmulax.xyzw ACC, $vf28, $vf1x\n"
        "vmadday.xyzw ACC, $vf29, $vf1y\n"
        "vmaddaz.xyzw ACC, $vf30, $vf1z\n"
        "vmaddw.xyzw $vf7, $vf31, $vf1w\n"
        "vmulax.xyzw ACC, $vf4, $vf2x\n"
        "vmadday.xyzw ACC, $vf5, $vf2y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf2z\n"
        "vmaddw.xyzw $vf1, $vf7, $vf2w\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "sqc2 $vf1, 0(%0)\n"
    : : "r" (dst), "r" (v), "r" (weights) : "memory");
}

/* 0x002898FC and 0x00289928 blend xyz and preserve the first input's w. */
static inline void ee_blend_xyz(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b, float wa, float wb) {
    __asm__ volatile(
        "lqc2 $vf2, 0(%1)\n"
        "lqc2 $vf3, 0(%2)\n"
        "qmtc2 %3, $vf4\n"
        "qmtc2 %4, $vf5\n"
        "vmulax.xyz ACC, $vf2, $vf4x\n"
        "vmaddx.xyz $vf1, $vf3, $vf5x\n"
        "vmove.w $vf1, $vf2\n"
        "sqc2 $vf1, 0(%0)\n"
    : : "r" (dst), "r" (a), "r" (b), "r" (wa), "r" (wb) : "memory");
}

#endif
