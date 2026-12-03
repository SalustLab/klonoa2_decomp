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

#endif
