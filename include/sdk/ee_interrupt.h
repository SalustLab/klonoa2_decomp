/* Clean-room EE interrupt operations observed in SLUS_201.51. */
#ifndef KL2_EE_INTERRUPT_H
#define KL2_EE_INTERRUPT_H

/* _sceSifCmdIntrHdlr issues ei at 0x32A6A4 and again at 0x32A798,
 * after the sync at 0x32A794. */
static inline void ee_enable_interrupts(void) {
    __asm__ volatile("ei" : : : "memory");
}

/* DisableIntc at 0x328934 reads COP0.Status. Its retry at 0x328948
 * issues di and sync.p before reading Status again at 0x328950.
 * The same three operations occur at 0x32B790..0x32B798 in new_iob. */
static inline void ee_disable_interrupts(void) {
    __asm__ volatile("di" : : : "memory");
}

static inline void ee_sync_p(void) {
    __asm__ volatile("sync.p" : : : "memory");
}

static inline unsigned int ee_read_status(void) {
    unsigned int status;

    __asm__ volatile("mfc0 %0, $12" : "=r" (status));
    return status;
}

#endif
