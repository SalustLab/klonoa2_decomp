/* EE VU0 geometry operations derived from SLUS_201.51. */
#ifndef KL2_EE_VU0_GEOMETRY_H
#define KL2_EE_VU0_GEOMETRY_H

#include <libvu0.h>

/* 0x1017D0..0x101854. The two differences set the VU status flags.
 * The caller selects the accumulated zero and sign bits. */
static inline int ee_clip_deltas(sceVu0FMATRIX matrix, sceVu0FVECTOR offset,
                                 sceVu0FVECTOR cmax, sceVu0FVECTOR cmin,
                                 sceVu0FVECTOR hmax, sceVu0FVECTOR hmin,
                                 sceVu0FVECTOR *out) {
    int status;
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 16(%1)\n"
        "lqc2 $vf6, 32(%1)\n"
        "lqc2 $vf7, 48(%1)\n"
        "lqc2 $vf8, 0(%2)\n"
        "lqc2 $vf9, 0(%3)\n"
        "lqc2 $vf10, 0(%4)\n"
        "lqc2 $vf11, 0(%5)\n"
        "lqc2 $vf12, 0(%6)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf8w\n"
        "vnop\n"
        "vnop\n"
        "vadda.xy ACC, $vf0, $vf11\n"
        "vmaddz.xy $vf11, $vf9, $vf13z\n"
        "vadda.xy ACC, $vf0, $vf12\n"
        "vmaddz.xy $vf12, $vf10, $vf13z\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyz $vf20, $vf11, $vf13\n"
        "vsub.xyz $vf21, $vf13, $vf12\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "sqc2 $vf20, 0(%7)\n"
        "sqc2 $vf21, 16(%7)\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "cfc2 %0, $vi16\n"
    : "=r" (status) : "r" (matrix), "r" (offset), "r" (cmax), "r" (cmin),
      "r" (hmax), "r" (hmin), "r" (out) : "memory");
    return status;
}

/* 0x1AFB70..0x1AFBA8. XY have four fractional bits, ZW are integers. */
static inline void ee_project_xyz(sceVu0IVECTOR dst, sceVu0FMATRIX m, sceVu0FVECTOR v) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 16(%1)\n"
        "lqc2 $vf6, 32(%1)\n"
        "lqc2 $vf7, 48(%1)\n"
        "lqc2 $vf8, 0(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vdiv Q, $vf0w, $vf12w\n"
        "vwaitq\n"
        "vmulq.xyz $vf12, $vf12, Q\n"
        "vftoi4.xyz $vf13, $vf12\n"
        "vftoi0.zw $vf13, $vf12\n"
        "sqc2 $vf13, 0(%0)\n"
    : : "r" (dst), "r" (m), "r" (v) : "memory");
}

/* 0x214520..0x214548. Lighting, scale, clip bounds and control values. */
static inline void ee_load_draw_state(sceVu0FMATRIX light, sceVu0FVECTOR *clamp,
                                      sceVu0FVECTOR *scale, sceVu0FVECTOR *clip,
                                      sceVu0FVECTOR *min, sceVu0FVECTOR *max,
                                      unsigned short adc, unsigned short mac) {
    __asm__ volatile(
        "lqc2 $vf12, 0(%0)\n"
        "lqc2 $vf13, 16(%0)\n"
        "lqc2 $vf14, 32(%0)\n"
        "lqc2 $vf15, 48(%0)\n"
        "lqc2 $vf11, 0(%1)\n"
        "lqc2 $vf10, 0(%2)\n"
        "lqc2 $vf9, 0(%3)\n"
        "lqc2 $vf7, 0(%4)\n"
        "lqc2 $vf8, 0(%5)\n"
        "ctc2 %6, $vi4\n"
        "ctc2 %7, $vi5\n"
    : : "r" (light), "r" (clamp), "r" (scale), "r" (clip), "r" (min), "r" (max),
        "r" (adc), "r" (mac) : "memory");
}

/* 0x214558..0x214564. Single-matrix variant of the envelope load. */
static inline void ee_load_matrix_vf16(sceVu0FMATRIX m) {
    __asm__ volatile(
        "lqc2 $vf16, 0(%0)\n"
        "lqc2 $vf17, 16(%0)\n"
        "lqc2 $vf18, 32(%0)\n"
        "lqc2 $vf19, 48(%0)\n"
    : : "r" (m) : "memory");
}

/* 0x1B4DDC..0x1B4DE0. Seed the random register from the low lane. */
static inline void ee_seed_random(float seed) {
    __asm__ volatile("qmtc2 %0, $vf4\nvrinit R, $vf4x\n" : : "r" (seed));
}

/* nkStageInit1 at 0x001B4DD4..0x001B4DE0 transfers the float via a2.
 * A tied operand lets GCC load the literal in COP1 and emit the move. */
static inline void ee_seed_random_a2(float seed) {
    register float value __asm__("$6");
    __asm__ volatile("qmtc2 %0, $vf4\nvrinit R, $vf4x\n" : "=r" (value) : "0" (seed));
}

/* 0x2F1970..0x2F19DC. Transform the four columns in place. */
static inline void ee_apply_columns(sceVu0FMATRIX m, sceVu0FMATRIX columns) {
    __asm__ volatile("lqc2 $vf4, 0(%0)\nlqc2 $vf5, 16(%0)\nlqc2 $vf6, 32(%0)\nlqc2 $vf7, 48(%0)\nlqc2 $vf8, 0(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 0(%0)\nlqc2 $vf8, 16(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 16(%0)\nlqc2 $vf8, 32(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 32(%0)\nlqc2 $vf8, 48(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nsqc2 $vf12, 48(%0)\n" : : "r" (m), "r" (columns) : "memory");
}

/* 0x2F19E0 and 0x2F1A1C. Both corners use the full XYZW conversion
 * before the ZW integer conversion. */
static inline void ee_project_corner(int *dst, sceVu0FMATRIX m, sceVu0FVECTOR point) {
    __asm__ volatile("lqc2 $vf4, 0(%1)\nlqc2 $vf5, 16(%1)\nlqc2 $vf6, 32(%1)\nlqc2 $vf7, 48(%1)\nlqc2 $vf8, 0(%2)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf12, $vf7, $vf8w\nvdiv Q, $vf0w, $vf12w\nvwaitq\nvmulq.xyz $vf12, $vf12, Q\nvftoi4.xyzw $vf13, $vf12\nvftoi0.zw $vf13, $vf12\nsqc2 $vf13, 0(%0)\n" : : "r" (dst), "r" (m), "r" (point) : "memory");
}

#endif
