/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_EETYPES_H
#define KL2_SDK_EETYPES_H

/* Both are used by eestruct.h. */
typedef unsigned long u_long; /* 64-bit: ee-gcc 2.9 uses EABI64, sizeof(long) == 8 (measured) */
typedef unsigned int u_long128 __attribute__((mode(TI))); /* 128-bit, 16-byte aligned (measured) */

/*
 * A quadword as four 32-bit words. The code indexes it [0..3] and divides sizes by sizeof(qword) to count
 * DMA quadwords (src/harada/hr_mapdr.c). 16-byte aligned: vpmINFO in include/harada.h puts fog_col at
 * 0x2030 after a field that ends at 0x2024. Signedness: measured, see docs/status.md (Phase 1).
 */
typedef int qword[4] __attribute__((aligned(16)));

#endif
