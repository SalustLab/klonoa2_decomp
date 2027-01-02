/* MMIO address formation in SLUS_201.51. These one-shot accesses use
 * the complete address in a GPR. Polling loops use volatile accesses. */
#ifndef KL2_EE_MMIO_H
#define KL2_EE_MMIO_H

#include <types.h>

/* D1_CHCR at 0x00300084. */
static inline u32 *ee_d1_chcr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x9000" : "+r" (p));
    return p;
}

/* D1_TADR at 0x0030009C. */
static inline u32 *ee_d1_tadr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x9030" : "+r" (p));
    return p;
}

/* D1_MADR at 0x003000B4. */
static inline u32 *ee_d1_madr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x9010" : "+r" (p));
    return p;
}

/* D1_QWC at 0x003000CC. */
static inline u32 *ee_d1_qwc(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x9020" : "+r" (p));
    return p;
}

/* D2_CHCR at 0x003000E4. */
static inline u32 *ee_d2_chcr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xA000" : "+r" (p));
    return p;
}

/* D2_TADR at 0x003000FC. */
static inline u32 *ee_d2_tadr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xA030" : "+r" (p));
    return p;
}

/* D2_MADR at 0x00300114. */
static inline u32 *ee_d2_madr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xA010" : "+r" (p));
    return p;
}

/* D2_QWC at 0x0030012C. */
static inline u32 *ee_d2_qwc(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xA020" : "+r" (p));
    return p;
}

/* VIF1_STAT at 0x00300144. */
static inline u32 *ee_vif1_stat(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3C00" : "+r" (p));
    return p;
}

/* GIF_STAT at 0x0030015C. */
static inline u32 *ee_gif_stat(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3020" : "+r" (p));
    return p;
}

/* GS_BUSDIR at 0x00300DD4. */
static inline u64 *ee_gs_busdir(void) {
    u64 *p = (u64 *)0x12000000;
    __asm__("ori %0, %0, 0x1040" : "+r" (p));
    return p;
}

/* D_STADR at 0x00301C68. */
static inline u32 *ee_d_stadr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xE060" : "+r" (p));
    return p;
}

/* GIF_CTRL at 0x00302D90, 0x00302DA8. */
static inline u32 *ee_gif_ctrl(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3000" : "+r" (p));
    return p;
}

/* VIF0_ERR at 0x00303054, 0x00303124, 0x00303134. */
static inline u32 *ee_vif0_err(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3820" : "+r" (p));
    return p;
}

/* VIF0_CYCLE at 0x0030319C. */
static inline u32 *ee_vif0_cycle(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3840" : "+r" (p));
    return p;
}

/* VIF1_ERR at 0x00303384, 0x00303454, 0x00303464. */
static inline u32 *ee_vif1_err(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3C20" : "+r" (p));
    return p;
}

/* VIF1_CYCLE at 0x003034CC. */
static inline u32 *ee_vif1_cycle(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x3C40" : "+r" (p));
    return p;
}

/* SIO_TXFIFO at 0x003296EC. */
static inline u8 *ee_sio_txfifo(void) {
    u8 *p = (u8 *)0x10000000;
    __asm__("ori %0, %0, 0xF180" : "+r" (p));
    return p;
}

/* D3_CHCR at 0x316238. */
static inline u32 *ee_d3_chcr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xB000" : "+r" (p));
    return p;
}

/* D4_CHCR at 0x312E6C and 0x3134A0. */
static inline u32 *ee_d4_chcr(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xB400" : "+r" (p));
    return p;
}

/* D4_QWC at 0x312030. */
static inline u32 *ee_d4_qwc(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xB420" : "+r" (p));
    return p;
}

/* IPU_CMD at 0x313468. */
static inline u32 *ee_ipu_cmd(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0x2000" : "+r" (p));
    return p;
}

/* D_STAT at 0x318720. */
static inline u32 *ee_d_stat(void) {
    u32 *p = (u32 *)0x10000000;
    __asm__("ori %0, %0, 0xE010" : "+r" (p));
    return p;
}

#endif
