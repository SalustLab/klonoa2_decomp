/* VIF1 reset sequence in sceGsResetPath, SLUS_201.51. */
#ifndef KL2_EE_GS_FIFO_H
#define KL2_EE_GS_FIFO_H

#include <types.h>

/* 0x002FF89C..0x002FF8A8 clears a0, orders the VIF writes, then reads FBRST. */
static inline u32 ee_sync_read_fbrst(void) {
    register u32 status __asm__("$4") = 0;
    __asm__ volatile("sync\ncfc2 %0, $vi28" : "+r" (status) : : "memory");
    return status;
}

/* 0x002FF8DC submits the last quadword before the GIF reset at 0x002FF8E4. */
static inline void ee_vif1_end_packet(volatile u128 *fifo, u128 value) {
    __asm__ volatile("sq %1, 0(%2)" : "=m" (*fifo) : "r" (value), "r" (fifo) : "memory");
}

#endif
