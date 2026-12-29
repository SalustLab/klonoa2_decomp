/* Clean-room EE VU0 vector conversion derived from retail SLUS_201.51. */
#ifndef KL2_EE_FTOI0_H
#define KL2_EE_FTOI0_H

#include <libvu0.h>

/* Smoke A at 0x002C3418..0x002C3420 converts all four components
 * of the camera displacement to integers with no fractional bits. */
static inline void ee_ftoi0(sceVu0IVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvftoi0.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src));
}

#endif
