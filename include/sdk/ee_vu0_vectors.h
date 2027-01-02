/* EE VU0 operations derived from SLUS_201.51. The out-of-line vector
 * routines use vf4 and vf5 for inputs, unlike the inlined game versions. */
#ifndef KL2_EE_VU0_VECTORS_H
#define KL2_EE_VU0_VECTORS_H

#include <libvu0.h>

/* 0x304BC0 takes the square root and then its reciprocal, writing w = 0.
 * ee_normalize in the game uses vrsqrt and preserves w. */
static inline void ee_unit_direction(sceVu0FVECTOR out, sceVu0FVECTOR in) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "vmul.xyz $vf5, $vf4, $vf4\n"
        "vaddy.x $vf5, $vf5, $vf5y\n"
        "vaddz.x $vf5, $vf5, $vf5z\n"
        "vsqrt Q, $vf5x\n"
        "vwaitq\n"
        "vaddq.x $vf5, $vf0, Q\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vsub.xyzw $vf6, $vf0, $vf0\n"
        "vwaitq\n"
        "vmulq.xyz $vf6, $vf4, Q\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (in) : "memory");
}

/* 0x304CB0, 0x304CD0, 0x304D60 and 0x305690 load the source before
 * transferring the scalar from f12 through t0. */
static inline void ee_load_vf4(sceVu0FVECTOR in) {
    __asm__ volatile("lqc2 $vf4, 0(%0)" : : "r" (in) : "memory");
}

static inline void ee_div_vf4_xyzw(sceVu0FVECTOR out, float scale) {
    register float scalar __asm__("$8") = scale;

    __asm__ volatile(
        "qmtc2 %1, $vf5\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2 $vf4, 0(%0)\n"
    : : "r" (out), "r" (scalar) : "memory");
}

static inline void ee_div_vf4_xyz(sceVu0FVECTOR out, float scale) {
    register float scalar __asm__("$8") = scale;

    __asm__ volatile(
        "qmtc2 %1, $vf5\n"
        "vdiv Q, $vf0w, $vf5x\n"
        "vwaitq\n"
        "vmulq.xyz $vf4, $vf4, Q\n"
        "sqc2 $vf4, 0(%0)\n"
    : : "r" (out), "r" (scalar) : "memory");
}

static inline void ee_scale_vf4_xyzw(sceVu0FVECTOR out, float scale) {
    register float scalar __asm__("$8") = scale;

    __asm__ volatile(
        "qmtc2 %1, $vf5\n"
        "vmulx.xyzw $vf6, $vf4, $vf5x\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (scalar) : "memory");
}

static inline void ee_scale_vf4_xyz(sceVu0FVECTOR out, float scale) {
    register float scalar __asm__("$8") = scale;

    __asm__ volatile(
        "qmtc2 %1, $vf5\n"
        "vmulx.xyz $vf4, $vf4, $vf5x\n"
        "sqc2 $vf4, 0(%0)\n"
    : : "r" (out), "r" (scalar) : "memory");
}

/* The binary vector operations at 0x304D18, 0x304D30 and 0x304D48
 * read both inputs before writing the result, allowing in-place use. */
static inline void ee_add_vf4_vf5(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 0(%2)\n"
        "vadd.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (a), "r" (b) : "memory");
}

static inline void ee_sub_vf4_vf5(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 0(%2)\n"
        "vsub.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (a), "r" (b) : "memory");
}

static inline void ee_mul_vf4_vf5(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "lqc2 $vf5, 0(%2)\n"
        "vmul.xyzw $vf6, $vf4, $vf5\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (a), "r" (b) : "memory");
}

/* At 0x304D78 the orientation columns pass through GPRs. VU0
 * adds the translation to xyz only, leaving the original w. */
static inline void ee_translate_columns(sceVu0FMATRIX out, sceVu0FMATRIX src, sceVu0FVECTOR offset) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%2)\n"
        "lqc2 $vf5, 48(%1)\n"
        "lq $7, 0(%1)\n"
        "lq $8, 16(%1)\n"
        "lq $9, 32(%1)\n"
        "vadd.xyz $vf5, $vf5, $vf4\n"
        "sq $7, 0(%0)\n"
        "sq $8, 16(%0)\n"
        "sq $9, 32(%0)\n"
        "sqc2 $vf5, 48(%0)\n"
    : : "r" (out), "r" (src), "r" (offset) : "$7", "$8", "$9", "memory");
}

/* Conversions at 0x304DE0..0x304E1C use vf4 as the input. */
static inline void ee_ftoi4_vf4(sceVu0IVECTOR out, sceVu0FVECTOR in) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "vftoi4.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (out), "r" (in) : "memory");
}

static inline void ee_ftoi0_vf4(sceVu0IVECTOR out, sceVu0FVECTOR in) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "vftoi0.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (out), "r" (in) : "memory");
}

static inline void ee_itof4_vf4(sceVu0FVECTOR out, sceVu0IVECTOR in) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "vitof4.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (out), "r" (in) : "memory");
}

static inline void ee_itof0_vf4(sceVu0FVECTOR out, sceVu0IVECTOR in) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%1)\n"
        "vitof0.xyzw $vf5, $vf4\n"
        "sqc2 $vf5, 0(%0)\n"
    : : "r" (out), "r" (in) : "memory");
}

/* 0x304E20 rotates the w basis vector into z, y and x before
 * storing the columns in reverse order. */
static inline void ee_identity_columns(sceVu0FMATRIX out) {
    __asm__ volatile(
        "vsub.xyzw $vf4, $vf0, $vf0\n"
        "vadd.w $vf4, $vf4, $vf0\n"
        "vmr32.xyzw $vf5, $vf4\n"
        "vmr32.xyzw $vf6, $vf5\n"
        "vmr32.xyzw $vf7, $vf6\n"
        "sqc2 $vf4, 48(%0)\n"
        "sqc2 $vf5, 32(%0)\n"
        "sqc2 $vf6, 16(%0)\n"
        "sqc2 $vf7, 0(%0)\n"
    : : "r" (out) : "memory");
}

/* Interpolation at 0x304CF0 and 0x305660. The XYZ path copies w
 * from the first vector before evaluating a*t + b*(1-t). */
static inline void ee_load_vf4_vf5(sceVu0FVECTOR a, sceVu0FVECTOR b) {
    __asm__ volatile(
        "lqc2 $vf4, 0(%0)\n"
        "lqc2 $vf5, 0(%1)\n"
    : : "r" (a), "r" (b) : "memory");
}

static inline void ee_lerp_vf4_vf5_xyzw(sceVu0FVECTOR out, float t) {
    register float weight __asm__("$8") = t;

    __asm__ volatile(
        "qmtc2 %1, $vf6\n"
        "vaddw.x $vf7, $vf0, $vf0w\n"
        "vsub.x $vf8, $vf7, $vf6\n"
        "vmulax.xyzw ACC, $vf4, $vf6x\n"
        "vmaddx.xyzw $vf9, $vf5, $vf8x\n"
        "sqc2 $vf9, 0(%0)\n"
    : : "r" (out), "r" (weight) : "memory");
}

static inline void ee_lerp_vf4_vf5_xyz(sceVu0FVECTOR out, float t) {
    register float weight __asm__("$8") = t;

    __asm__ volatile(
        "qmtc2 %1, $vf6\n"
        "vmove.w $vf9, $vf4\n"
        "vaddw.x $vf7, $vf0, $vf0w\n"
        "vsub.x $vf8, $vf7, $vf6\n"
        "vmulax.xyz ACC, $vf4, $vf6x\n"
        "vmaddx.xyz $vf9, $vf5, $vf8x\n"
        "sqc2 $vf9, 0(%0)\n"
    : : "r" (out), "r" (weight) : "memory");
}

/* 0x305108 passes the lower and upper bounds through t0 and t1. */
static inline void ee_clamp_xyzw(sceVu0FVECTOR out, sceVu0FVECTOR src, float min, float max) {
    register float lower __asm__("$8") = min;
    register float upper __asm__("$9") = max;

    __asm__ volatile(
        "lqc2 $vf6, 0(%1)\n"
        "qmtc2 %2, $vf4\n"
        "qmtc2 %3, $vf5\n"
        "vmaxx.xyzw $vf6, $vf6, $vf4x\n"
        "vminix.xyzw $vf6, $vf6, $vf5x\n"
        "sqc2 $vf6, 0(%0)\n"
    : : "r" (out), "r" (src), "r" (lower), "r" (upper) : "memory");
}

/* 0x3056A8 and 0x3056F0 use both zero and sign in the sticky
 * status bits. The lower bound also applies to w. */
static inline void ee_clear_vf4(void) {
    __asm__ volatile("vsub.xyzw $vf4, $vf0, $vf0");
}

static inline int ee_screen_flags(sceVu0FVECTOR p, unsigned long long limit) {
    int status;

    __asm__ volatile(
        "lqc2 $vf7, 0(%1)\n"
        "qmtc2 %2, $vf6\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyw $vf5, $vf7, $vf4\n"
        "vsub.xy $vf5, $vf6, $vf7\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "cfc2 %0, $vi16\n"
    : "=r" (status) : "r" (p), "0" (limit) : "memory");
    return status;
}

static inline int ee_triangle_flags(sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c,
                                    unsigned long long limit) {
    int status;

    __asm__ volatile(
        "lqc2 $vf6, 0(%1)\n"
        "lqc2 $vf8, 0(%2)\n"
        "lqc2 $vf9, 0(%3)\n"
        "qmtc2 %4, $vf7\n"
        "ctc2 $0, $vi16\n"
        "vsub.xyw $vf5, $vf6, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf6\n"
        "vsub.xyw $vf5, $vf8, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf8\n"
        "vsub.xyw $vf5, $vf9, $vf4\n"
        "vsub.xy $vf5, $vf7, $vf9\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "vnop\n"
        "cfc2 %0, $vi16\n"
    : "=r" (status) : "r" (a), "r" (b), "r" (c), "0" (limit) : "memory");
    return status;
}

/* 0x3055F8 computes homogeneous projection and stores xy in 12.4
 * format. Nonzero mode requests integer z and w. */
static inline void ee_project_screen(sceVu0IVECTOR out, sceVu0FVECTOR src, int mode) {
    __asm__ volatile(
        "lqc2 $vf8, 0(%0)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n"
        "vdiv Q, $vf0w, $vf9w\n"
        "vwaitq\n"
        "vmulq.xyz $vf9, $vf9, Q\n"
    : : "r" (src) : "memory");
    /* GAS schedules the conversion into the branch delay slot at
     * 0x0030562C when no source-line label separates it from the test. */
    __asm__ volatile("vftoi4.xyzw $vf10, $vf9"); if (mode) {
        __asm__ volatile("vftoi0.zw $vf10, $vf9");
    }
    __asm__ volatile("sqc2 $vf10, 0(%0)" : : "r" (out) : "memory");
}

/* At 0x00304C08 and 0x00304C60, PEXT interleaves low and high
 * word pairs. PCPY joins their doublewords, forming transposed rows.
 * A rigid transform inverse needs only three rows. VU0 computes
 * the translation -R^T t from the saved fourth column in vf5.
 * The full matrix path follows the load/store order of CopyMatrix. */
static inline void ee_transpose_columns(sceVu0FMATRIX out, sceVu0FMATRIX src, int inverse) {
    const u128 *in = (const u128 *)src;
    u128 *dest = (u128 *)out;
    register u128 x __asm__("$8");
    register u128 y __asm__("$9");
    register u128 z __asm__("$10");
    register u128 w __asm__("$11");
    register u128 xyLo __asm__("$12");
    register u128 xyHi __asm__("$13");
    register u128 zwLo __asm__("$14");
    register u128 zwHi __asm__("$15");

    if (inverse) {
        x = in[0];
        y = in[1];
        z = in[2];
        __asm__ volatile(
            "lqc2 $vf4, 48(%1)\n"
            "vmove.xyzw $vf5, $vf4\n"
            "vsub.xyz $vf4, $vf4, $vf4\n"
            "vmove.xyzw $vf9, $vf4\n"
            "qmfc2 %0, $vf4\n"
        : "=r" (w) : "r" (src) : "memory");
    } else {
        y = in[1];
        z = in[2];
        w = in[3];
        x = in[0];
    }

    __asm__ volatile("pextlw %0, %1, %2" : "=r" (xyLo) : "r" (y), "r" (x));
    __asm__ volatile("pextuw %0, %1, %2" : "=r" (xyHi) : "r" (y), "r" (x));
    __asm__ volatile("pextlw %0, %1, %2" : "=r" (zwLo) : "r" (w), "r" (z));
    __asm__ volatile("pextuw %0, %1, %2" : "=r" (zwHi) : "r" (w), "r" (z));
    __asm__ volatile("pcpyld %0, %1, %2" : "=r" (x) : "r" (zwLo), "r" (xyLo));
    __asm__ volatile("pcpyud %0, %1, %2" : "=r" (y) : "r" (xyLo), "r" (zwLo));
    __asm__ volatile("pcpyld %0, %1, %2" : "=r" (z) : "r" (zwHi), "r" (xyHi));
    if (inverse) {
        __asm__ volatile(
            "qmtc2 %0, $vf6\n"
            "qmtc2 %1, $vf7\n"
            "qmtc2 %2, $vf8\n"
            "vmulax.xyz ACC, $vf6, $vf5x\n"
            "vmadday.xyz ACC, $vf7, $vf5y\n"
            "vmaddz.xyz $vf4, $vf8, $vf5z\n"
            "vsub.xyz $vf4, $vf9, $vf4\n"
        : : "r" (x), "r" (y), "r" (z) : "memory");
        dest[0] = x;
        dest[1] = y;
        dest[2] = z;
        __asm__ volatile("sqc2 $vf4, 48(%0)" : : "r" (out) : "memory");
    } else {
        __asm__ volatile("pcpyud %0, %1, %2" : "=r" (w) : "r" (xyHi), "r" (zwHi));
        dest[1] = y;
        dest[2] = z;
        dest[3] = w;
        dest[0] = x;
    }
}

#endif
