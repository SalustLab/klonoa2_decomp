/* EE VU0 geometry operations derived from SLUS_201.51. */
#ifndef KL2_EE_VU0_GEOMETRY_H
#define KL2_EE_VU0_GEOMETRY_H

#include <libvu0.h>

/* 0x101854..0x10185C. Read the accumulated zero and sign flags. */
static inline int ee_read_clip_flags(void) {
    register int status __asm__("$2");
    __asm__ volatile("cfc2 %0, $vi16\nandi %0, %0, 0xC0" : "=r" (status));
    return status;
}

/* 0x1017D0..0x101854. The two differences set the VU status flags. */
static inline int ee_clip_deltas(sceVu0FMATRIX matrix, sceVu0FVECTOR offset,
                                 sceVu0FVECTOR cmax, sceVu0FVECTOR cmin,
                                 sceVu0FVECTOR hmax, sceVu0FVECTOR hmin,
                                 sceVu0FVECTOR *out) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%0)\n"
        "lqc2 $vf5, 16(%0)\n"
        "lqc2 $vf6, 32(%0)\n"
        "lqc2 $vf7, 48(%0)\n"
        "lqc2 $vf8, 0(%1)\n"
        "lqc2 $vf9, 0(%2)\n"
        "lqc2 $vf10, 0(%3)\n"
        "lqc2 $vf11, 0(%4)\n"
        "lqc2 $vf12, 0(%5)\n"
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
        "sqc2 $vf20, 0(%6)\n"
        "sqc2 $vf21, 16(%6)\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
    : : "r" (matrix), "r" (offset), "r" (cmax), "r" (cmin),
      "r" (hmax), "r" (hmin), "r" (out) : "memory");
    return ee_read_clip_flags();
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

/* htRotTrans, 0x00129E50..0x00129E64. Use the columns in vf4..vf7
 * loaded by ee_load_matrix and retain the input w component. */
static inline void ee_transform_homogeneous(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf8, 0(%1)\nvmulax.xyzw ACC, $vf4, $vf8x\nvmadday.xyzw ACC, $vf5, $vf8y\nvmaddaz.xyzw ACC, $vf6, $vf8z\nvmaddw.xyzw $vf9, $vf7, $vf8w\nsqc2 $vf9, 0(%0)\n" : : "r" (dst), "r" (src) : "memory");
}

/* htNormalVectorFromPos3, 0x00129E70..0x00129ED0. Normalize both
 * differences with separate square roots and divisions. */
static inline void ee_load_unit_edges(sceVu0FVECTOR p0, sceVu0FVECTOR p1, sceVu0FVECTOR p2) {
    __asm__ volatile("lqc2 $vf4, 0(%0)\nlqc2 $vf5, 0(%1)\nlqc2 $vf6, 0(%2)\nvsub.xyzw $vf10, $vf4, $vf5\nvsub.xyzw $vf13, $vf4, $vf6\n" : : "r" (p0), "r" (p1), "r" (p2) : "memory");
    __asm__ volatile("vmul.xyz $vf11, $vf10, $vf10\nvaddy.x $vf11, $vf11, $vf11y\nvaddz.x $vf11, $vf11, $vf11z\nvsqrt Q, $vf11x\nvwaitq\nvaddq.x $vf11, $vf0, Q\nvdiv Q, $vf0w, $vf11x\nvsub.xyzw $vf12, $vf0, $vf0\nvwaitq\nvmulq.xyz $vf12, $vf10, Q\n" : :);
    __asm__ volatile("vmul.xyz $vf14, $vf13, $vf13\nvaddy.x $vf14, $vf14, $vf14y\nvaddz.x $vf14, $vf14, $vf14z\nvsqrt Q, $vf14x\nvwaitq\nvaddq.x $vf14, $vf0, Q\nvdiv Q, $vf0w, $vf14x\nvsub.xyzw $vf15, $vf0, $vf0\nvwaitq\nvmulq.xyz $vf15, $vf13, Q\n" : :);
}

/* htNormalVectorFromPos3, 0x00129ED4..0x00129F08. Store the unit
 * cross product of vf12 and vf15 with w cleared. */
static inline void ee_store_unit_cross(sceVu0FVECTOR dst) {
    __asm__ volatile("vopmula.xyz ACC, $vf12, $vf15\nvopmsub.xyz $vf16, $vf15, $vf12\nvsub.w $vf16, $vf16, $vf16\n" : :);
    __asm__ volatile("vmul.xyz $vf17, $vf16, $vf16\nvaddy.x $vf17, $vf17, $vf17y\nvaddz.x $vf17, $vf17, $vf17z\nvsqrt Q, $vf17x\nvwaitq\nvaddq.x $vf17, $vf0, Q\nvdiv Q, $vf0w, $vf17x\nvsub.xyzw $vf7, $vf0, $vf0\nvwaitq\nvmulq.xyz $vf7, $vf16, Q\nsqc2 $vf7, 0(%0)\n" : : "r" (dst) : "memory");
}

/* kitVu0InnerProduct 0x00233728..0x0023373C returns the xyz dot
 * product through v0. GCC transfers its low word to the caller's f0. */
static inline float ee_inner_product_xyz_result(const sceVu0FVECTOR a, const sceVu0FVECTOR b) {
    register float dot __asm__("$2");
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 0(%2)\n"
        "vmul.xyz $vf5, $vf4, $vf5\n"
        "vaddy.x $vf5, $vf5, $vf5y\n"
        "vaddz.x $vf5, $vf5, $vf5z\n"
        "qmfc2 %0, $vf5\n"
    : "=r" (dot) : "r" (a), "r" (b) : "memory");
    return dot;
}

/* Store the minimum and maximum calculated by the VU0 microprogram.
 * 0x214778..0x214780 records a cycle after the two stores. */
static inline void ee_store_bounds(sceVu0FVECTOR min, sceVu0FVECTOR max) {
    __asm__ volatile("sqc2 $vf7, 0(%0)\nsqc2 $vf8, 0(%1)\nnop" : : "r" (min), "r" (max) : "memory");
}

#endif
