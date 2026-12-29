/* Clean-room EE VU0 vector absolute value derived from retail SLUS_201.51. */
#ifndef KL2_EE_ABS_H
#define KL2_EE_ABS_H

#include <libvu0.h>

/* Shibuki A at 0x002B6FD0..0x002B6FD8 takes the absolute
 * value of all four components of the displacement in place. */
static inline void ee_abs_xyzw(sceVu0FVECTOR dst, sceVu0FVECTOR src) {
    __asm__ volatile("lqc2 $vf2, 0(%1)\nvabs.xyzw $vf1, $vf2\nsqc2 $vf1, 0(%0)\n" : : "r" (dst), "r" (src));
}

#endif
