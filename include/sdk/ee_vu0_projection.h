#ifndef KL2_EE_VU0_PROJECTION_H
#define KL2_EE_VU0_PROJECTION_H

/* EE g++ attributes each statement to its closing line in STABS.
 * Keep each VU0 operation on its own source line for provenance. */

/* All three projections at 0x2D9998, 0x2D9A38 and 0x2D9AD0
 * prepare vf16 and vf17 and clear the clip flags. The second
 * sequence writes vf1.x, which the matrix product replaces. */
static inline void ee_projection_limits(unsigned long upper, unsigned long lower) {
    __asm__ volatile("qmtc2 %0, $vf16\n" : : "r" (upper));
    __asm__ volatile("vmr32.xyzw $vf16, $vf16\n" : :);
    __asm__ volatile("qmtc2 %0, $vf31\n" : : "r" (upper));
    __asm__ volatile("vmove.x $vf16, $vf31\n" : :);
    __asm__ volatile("vmr32.xyzw $vf16, $vf16\n" : :);
    __asm__ volatile("qmtc2 %0, $vf31\n" : : "r" (upper));
    __asm__ volatile("vmove.x $vf16, $vf31\n" : :);
    __asm__ volatile("vmr32.xyzw $vf16, $vf16\n" : :);
    __asm__ volatile("vmr32.xyzw $vf16, $vf16\n" : :);
    __asm__ volatile("qmtc2 %0, $vf17\n" : : "r" (lower));
    __asm__ volatile("vmr32.xyzw $vf17, $vf17\n" : :);
    __asm__ volatile("qmtc2 %0, $vf31\n" : : "r" (lower));
    __asm__ volatile("vmove.x $vf17, $vf31\n" : :);
    __asm__ volatile("vmr32.xyzw $vf17, $vf17\n" : :);
    __asm__ volatile("qmtc2 %0, $vf31\n" : : "r" (lower));
    __asm__ volatile("vmove.x $vf1, $vf31\n" : :);
    __asm__ volatile("vmr32.xyzw $vf17, $vf17\n" : :);
    __asm__ volatile("vmr32.xyzw $vf17, $vf17\n" : :);
    __asm__ volatile("ctc2 $0, $vi18\n" : :);
}

/* 0x2D99F4..0x2D9A20. Project xyz in vf1, keeping the original w. */
static inline void ee_project_vf1(const void *matrix, const void *point) {
    __asm__ volatile("lqc2 $vf2, 0(%0)\n" : : "r" (point) : "memory");
    __asm__ volatile("lqc2 $vf4, 0(%0)\n" : : "r" (matrix) : "memory");
    __asm__ volatile("lqc2 $vf5, 16(%0)\n" : : "r" (matrix) : "memory");
    __asm__ volatile("lqc2 $vf6, 32(%0)\n" : : "r" (matrix) : "memory");
    __asm__ volatile("lqc2 $vf7, 48(%0)\n" : : "r" (matrix) : "memory");
    __asm__ volatile("vmulax.xyzw ACC, $vf4, $vf2x\n" : :);
    __asm__ volatile("vmadday.xyzw ACC, $vf5, $vf2y\n" : :);
    __asm__ volatile("vmaddaz.xyzw ACC, $vf6, $vf2z\n" : :);
    __asm__ volatile("vmaddw.xyzw $vf1, $vf7, $vf2w\n" : :);
    __asm__ volatile("vdiv Q, $vf0w, $vf1w\n" : :);
    __asm__ volatile("vwaitq\n" : :);
    __asm__ volatile("vmulq.xyz $vf1, $vf1, Q\n" : :);
}

/* 0x2D9A24 converts in place. 0x2D9B5C keeps both representations. */
static inline void ee_store_vf1_fixed(void *dst) {
    __asm__ volatile("vftoi4.xyzw $vf1, $vf1\nsqc2 $vf1, 0(%0)\n" : : "r" (dst) : "memory");
}

/* 0x2D9AC4 stores the projected floats without conversion. */
static inline void ee_store_vf1_float(void *dst) {
    __asm__ volatile("sqc2 $vf1, 0(%0)\n" : : "r" (dst) : "memory");
}

static inline void ee_store_vf1_pair(void *fixed, void *point) {
    __asm__ volatile("vftoi4.xyzw $vf2, $vf1\n" : :);
    __asm__ volatile("sqc2 $vf2, 0(%0)\n" : : "r" (fixed) : "memory");
    __asm__ volatile("sqc2 $vf1, 0(%0)\n" : : "r" (point) : "memory");
}

#endif
