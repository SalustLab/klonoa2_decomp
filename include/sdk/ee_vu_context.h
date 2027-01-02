/* Clean-room EE VU0 context operations observed in SLUS_201.51. */
#ifndef KL2_EE_VU_CONTEXT_H
#define KL2_EE_VU_CONTEXT_H

#include <types.h>

/* EE control register transfers at 0x003025FC..0x003026AC and
 * 0x00302764..0x00302810. Each snapshot reads the idle VU through $3.
 * The VI number is a constant instruction field. */
static inline u32 ee_vu_read_vi(unsigned int index) {
    register u32 value __asm__("$3");
    __asm__("cfc2 %0, $vi%1" : "=r" (value) : "i" (index) : "memory");
    return value;
}

static inline void ee_vu_write_vi(unsigned int index, u32 value) {
    __asm__ volatile("ctc2 %0, $vi%1" : : "r" (value), "i" (index));
}

/* 0x003026E4..0x00302760 snapshots the full VU0 floating point register file. */
static inline void ee_vu_save_vf(u128 *out, unsigned int index) {
    __asm__ volatile("sqc2 $vf%1, %2(%0)" : : "r" (out), "i" (index), "i" (index * 16) : "memory");
}

/* 0x00302874..0x00302894 and 0x003028A0..0x003028C0 preserve VI1 and
 * VF1 while indexing VU memory. The snapshots are for one transfer only.
 * VLQI and VSQI increment VI1, so both paths restore the saved pair. */
static inline u32 ee_vu_save_vi1(void) { u32 saved; __asm__("cfc2 %0, $vi1" : "=r" (saved)); return saved; }

static inline u128 ee_vu_save_vf1(void) { u128 saved; __asm__("qmfc2 %0, $vf1" : "=r" (saved)); return saved; }

static inline void ee_vu_write_qword(u32 addr, u128 value, u32 vi, u128 vf) {
    __asm__ volatile("qmtc2 %0, $vf1" : : "r" (value) : "memory");
    __asm__ volatile("ctc2 %0, $vi1" : : "r" (addr) : "memory");
    __asm__ volatile("vsqi.xyzw $vf1, ($vi1++)\nctc2 %0, $vi1\nqmtc2 %1, $vf1" : : "r" (vi), "r" (vf) : "memory");
}

static inline u128 ee_vu_read_qword(u32 addr, u32 vi, u128 vf) {
    u128 value;
    __asm__ volatile("ctc2 %0, $vi1" : : "r" (addr) : "memory");
    __asm__ volatile("vlqi.xyzw $vf1, ($vi1++)\nqmfc2 %0, $vf1\nctc2 %1, $vi1\nqmtc2 %2, $vf1" : "=&r" (value) : "r" (vi), "r" (vf) : "memory");
    return value;
}

#endif
