/* Clean-room EE quadword copies derived from retail SLUS_201.51. */
#ifndef KL2_EE_QWORD_H
#define KL2_EE_QWORD_H

#include "types.h"

/* CObjPoolA::OnDrEff 0x002A36FC..0x002A3718 copies the display matrix. */
static inline void ee_copy_matrix(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\nlq $6, 16(%1)\nsq $6, 16(%0)\nlq $6, 32(%1)\nsq $6, 32(%0)\nlq $6, 48(%1)\nsq $6, 48(%0)\n" : : "r" (dst), "r" (src) : "$6", "memory");
}

/* CObjPoolA::OnDrEff 0x002A3724..0x002A3728 copies the camera position. */
static inline void ee_copy_qword(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst), "r" (src) : "$6", "memory");
}

/* 0x0027694C..0x00276950 copies one aligned velocity vector. Only the two
 * quadwords participate, so unrelated state can stay in registers. */
static inline void ee_copy_vector_qword(float *dst, const float *src) { __asm__ volatile("lq $6, 0(%2)\nsq $6, 0(%1)\n" : "=m" (*(u128 *)dst) : "r" (dst), "r" (src), "m" (*(const u128 *)src) : "$6"); }

/* 0x002805C8..CC copies the colour one quadword past the Jetimo command base. */
static inline void ee_copy_following_qword(u128 *dst, const u128 *src) { __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst), "r" (src + 1) : "$6", "memory"); }

/* 0x002F9C34..0x002F9C38 copies a single vector through t6. */
static inline void ee_copy_vector_qword_t6(float *dst, const float *src) { __asm__ volatile("lq $14, 0(%2)\nsq $14, 0(%1)\n" : "=m" (*(u128 *)dst) : "r" (dst), "r" (src), "m" (*(const u128 *)src) : "$14"); }

/* CWave::CalcNorm 0x002FB22C..0x002FB230 copies the normal through t6. */
static inline void ee_copy_qword_t6(void *dst, const void *src) {
    __asm__ volatile("lq $14, 0(%1)\nsq $14, 0(%0)\n" : : "r" (dst), "r" (src) : "$14", "memory");
}

/* func_002FC620 at 0x2FC6D8..0x2FC6DC copies the direction just before
 * rand. Its delay slot is the high half of the scale at 0x2FC6E4. */
static inline void ee_copy_qword_t6_noreorder(void *dst, const void *src) {
    __asm__ volatile(".set noreorder\nlq $14, 0(%1)\nsq $14, 0(%0)\n" : : "r" (dst), "r" (src) : "$14", "memory");
}

/* func_002F2FB0 at 0x002F2FB0..0x002F2FCC reads all four columns before storing. */
static inline void ee_copy_matrix_gpr(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nlq $7, 16(%1)\nlq $8, 32(%1)\nlq $9, 48(%1)\nsq $6, 0(%0)\nsq $7, 16(%0)\nsq $8, 32(%0)\nsq $9, 48(%0)\n" : : "r" (dst), "r" (src) : "$6", "$7", "$8", "$9", "memory");
}

/* func_0027CA40 at 0x0027CE78..0x0027CE88 copies the next vector to the current one. */
static inline void ee_copy_next_qword(void *dst) {
    __asm__ volatile("lq $6, 0(%0)\nsq $6, 0(%1)\n" : : "r" ((const unsigned char *)dst + 16), "r" (dst) : "$6", "memory");
}

/* 0x002BDE7C..0x002BDE98 copies the three basis vectors through a2. */
static inline void ee_copy_basis_rows(float (*dst)[4], const void *x, const void *y, const void *z) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst[0]), "r" (x) : "$6", "memory");
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst[1]), "r" (y) : "$6", "memory");
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst[2]), "r" (z) : "$6", "memory");
}

/* abSetPtEffect 0x002A7F78..0x002A7F84 copies the last two basis vectors through a2. */
static inline void ee_copy_qword_pair(void *dst0, const void *src0, void *dst1, const void *src1) { __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\nlq $6, 0(%3)\nsq $6, 0(%2)\n" : : "r" (dst0), "r" (src0), "r" (dst1), "r" (src1) : "$6", "memory"); }

/* 0x002B07F0..0x002B07F4 emits one aligned RGBA quadword for DMA.
 * Only the device consumes this write. Use ee_copy_qword if the CPU
 * will read the destination, since the asm declares no memory output. */
static inline void ee_emit_rgba(volatile int *dst, const int *src) { __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst), "r" (src), "m" (*(const u128 *)src) : "$6"); }

/* CObjTakiB::OnDrEff copies the screen matrix at 0x002D31E4..0x002D3200,
 * the bounds at 0x002D320C and 0x002D321C, and the camera at 0x002D32A0.
 * These scratchpad writes expose the input quadwords only. Retail loads
 * the old X values at 0x002D3170 and 0x002D317C before either update.
 * Use ee_copy_qword / ee_copy_matrix when the CPU needs the new values. */
static inline void ee_spad_copy_qword(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst), "r" (src), "m" (*(const u128 *)src) : "$6");
}

static inline void ee_spad_copy_matrix(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\nlq $6, 16(%1)\nsq $6, 16(%0)\nlq $6, 32(%1)\nsq $6, 32(%0)\nlq $6, 48(%1)\nsq $6, 48(%0)\n" : : "r" (dst), "r" (src), "m" (((const u128 *)src)[0]), "m" (((const u128 *)src)[1]), "m" (((const u128 *)src)[2]), "m" (((const u128 *)src)[3]) : "$6");
}

/* The spawn loop at 0x0026EF88..0x0026EF8C seeds each Hahen A position
 * from the object's fixed origin. Only for an immutable, already visible
 * source. Use ee_copy_vector_qword if the caller writes the source. */
static inline void ee_copy_qword_output(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%2)\nsq $6, 0(%1)\n" : "=m" (*(u128 *)dst) : "r" (dst), "r" (src) : "$6");
}

/* 0x20C3CC..0x20C3EC. Copy only xyz, keeping the destination w. */
static inline void ee_store_xyz(float dst[4], u128 value) {
    __asm__ volatile("sd %0, %1\npexew %0, %0\nsw %0, %2"
                     : "+&r" (value), "=m" (*(u64 *)dst), "=m" (dst[2]));
}

#endif
