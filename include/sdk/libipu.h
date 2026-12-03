/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_LIBIPU_H
#define KL2_SDK_LIBIPU_H

/* Only used through pointers so far (include/), so the layouts stay unknown. */
typedef struct sceIpuRGB32 sceIpuRGB32;
typedef struct sceIpuRAW16 sceIpuRAW16;
typedef struct sceIpuINDX4 sceIpuINDX4;

#endif
