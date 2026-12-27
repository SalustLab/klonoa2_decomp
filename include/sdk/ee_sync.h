/* Clean-room EE hardware helper, derived from retail SLUS_201.51. */
#ifndef KL2_EE_SYNC_H
#define KL2_EE_SYNC_H

/* _mk1DmaTagToIPU at 0x00238634 and vtIPU_IDCT at 0x002395E8 issue sync. */
static inline void ee_sync(void) {
    __asm__ volatile("sync" : : : "memory");
}

#endif
