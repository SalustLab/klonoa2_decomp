/* Clean-room EE VU control transfers observed in SLUS_201.51. */
#ifndef KL2_EE_VU_CONTROL_H
#define KL2_EE_VU_CONTROL_H

/* 0x003025D0 reads the program counter and 0x00302420 reads the VU status. */
static inline unsigned int ee_vu_tpc(void) {
    unsigned int pc;
    __asm__ volatile("cfc2 %0, $vi26" : "=r" (pc));
    return pc;
}

static inline unsigned int ee_vu_status(void) {
    unsigned int status;
    __asm__ volatile("cfc2 %0, $vi29" : "=r" (status));
    return status;
}

/* sceGsSyncPath reads VPU_STAT through a2 before testing VU1 activity. */
static inline unsigned int ee_vu_status_a2(void) {
    register unsigned int status __asm__("$6");
    __asm__ volatile("cfc2 %0, $vi29" : "=r" (status));
    return status;
}

/* 0x00302438 and 0x003028E8 read and update the shared reset register. */
static inline unsigned int ee_vu_fbrst(void) {
    unsigned int control;
    __asm__ volatile("cfc2 %0, $vi28" : "=r" (control));
    return control;
}

/* At 0x00305808 sceVpu0Reset reads the same FBRST register through t0. */
static inline unsigned int ee_vu_fbrst_t0(void) {
    register unsigned int control __asm__("$8");
    __asm__ volatile("cfc2 %0, $vi28" : "=r" (control));
    return control;
}

static inline void ee_vu_write_fbrst(unsigned int control) {
    __asm__ volatile("ctc2 %0, $vi28" : : "r" (control));
}

/* 0x00302A78 writes the microprogram address to start VU1. */
static inline void ee_vu_start(unsigned int pc) {
    __asm__ volatile("ctc2 %0, $vi31" : : "r" (pc) : "memory");
}

#endif
