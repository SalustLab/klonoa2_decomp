/* Clean-room EE quadword copies derived from retail SLUS_201.51. */
#ifndef KL2_EE_QWORD_H
#define KL2_EE_QWORD_H

/* CObjPoolA::OnDrEff 0x002A36FC..0x002A3718 copies the display matrix. */
static inline void ee_copy_matrix(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\nlq $6, 16(%1)\nsq $6, 16(%0)\nlq $6, 32(%1)\nsq $6, 32(%0)\nlq $6, 48(%1)\nsq $6, 48(%0)\n" : : "r" (dst), "r" (src) : "$6", "memory");
}

/* CObjPoolA::OnDrEff 0x002A3724..0x002A3728 copies the camera position. */
static inline void ee_copy_qword(void *dst, const void *src) {
    __asm__ volatile("lq $6, 0(%1)\nsq $6, 0(%0)\n" : : "r" (dst), "r" (src) : "$6", "memory");
}

/* CWave::CalcNorm 0x002FB22C..0x002FB230 copies the normal through t6. */
static inline void ee_copy_qword_t6(void *dst, const void *src) {
    __asm__ volatile("lq $14, 0(%1)\nsq $14, 0(%0)\n" : : "r" (dst), "r" (src) : "$14", "memory");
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

#endif
