/* VU0 operations in the Taka effect managers. Retail keeps the following
 * compare and branch or call and delay instruction together. */
#ifndef KL2_EE_VU0_EFFECTS_H
#define KL2_EE_VU0_EFFECTS_H

#include <libvu0.h>

/* Smoke direction at 0x002F6AF4..0x002F6B18. The first zero test at
 * 0x002F6B24 is followed immediately by bc1f. */
static inline void ee_normalize_noreorder(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile(".set noreorder\nlqc2 $vf4, 0(%1)\nvmul.xyz $vf5, $vf4, $vf4\nvaddy.x $vf5, $vf5, $vf5y\nvaddz.x $vf5, $vf5, $vf5z\nvrsqrt Q, $vf0w, $vf5x\nvsub.xyzw $vf7, $vf0, $vf0\nvaddw.xyzw $vf7, $vf7, $vf4w\nvwaitq\nvmulq.xyz $vf7, $vf4, Q\nsqc2 $vf7, 0(%0)\n" : : "r" (dst), "r" (src));
}

/* Smoke movement at 0x002F7080..0x002F708C precedes the size clamp.
 * The c.lt.s at 0x002F70A4 and bc1tl at 0x002F70A8 are consecutive. */
static inline void ee_accum_xyz_noreorder(sceVu0FVECTOR dst, sceVu0FVECTOR velocity) {
    __asm__ volatile(".set noreorder\nlqc2 $vf4, 0(%0)\nlqc2 $vf5, 0(%1)\nvadd.xyz $vf4, $vf4, $vf5\nsqc2 $vf4, 0(%0)\n" : : "r" (dst), "r" (velocity));
}

/* Water line at 0x002FC448..0x002FC454. The rand call at 0x002FC458
 * has the arithmetic shift in its delay slot. */
static inline void ee_add_xyz_vf4_noreorder(sceVu0FVECTOR dst, const sceVu0FVECTOR a, const sceVu0FVECTOR b) {
    __asm__ volatile(".set noreorder\nlqc2 $vf4, 0(%1)\nlqc2 $vf5, 0(%2)\nvadd.xyz $vf4, $vf4, $vf5\nsqc2 $vf4, 0(%0)\n" : : "r" (dst), "r" (a), "r" (b) : "memory");
}

/* Wave projection at 0x002FB360 and 0x002FB410. Both column loads
 * address the right matrix through v1. The branch at 0x002FB3D0
 * has lui s0, 0x36 in its delay slot. */
static inline void ee_apply_columns_v1_noreorder(sceVu0FMATRIX m, sceVu0FMATRIX columns) {
    register sceVu0FVECTOR *src __asm__("$3") = columns;
    __asm__ volatile(".set noreorder\nlqc2 $vf4, 0(%0)\nlqc2 $vf5, 16(%0)\nlqc2 $vf6, 32(%0)\nlqc2 $vf7, 48(%0)\nlqc2 $vf8, 0(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 0(%0)\nlqc2 $vf8, 16(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 16(%0)\nlqc2 $vf8, 32(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 32(%0)\nlqc2 $vf8, 48(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 48(%0)\n" : : "r" (m), "r" (src) : "memory");
}

#endif
