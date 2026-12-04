/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_EEKERNEL_H
#define KL2_SDK_EEKERNEL_H

#include <eetypes.h>

/* FlushCache's mode: nkPathFlush passes 0 for WRITEBACK_DCACHE (tools/kl2.py asm nkPathFlush). */
#define WRITEBACK_DCACHE 0

/* DMA channel numbers for the kernel calls; the same numbering as SCE_DMA_* in libdma.h. nkPathBlock
 * passes 1 for DMAC_VIF1. */
#define DMAC_VIF0     0
#define DMAC_VIF1     1
#define DMAC_GIF      2
#define DMAC_FROM_SPR 8
#define DMAC_TO_SPR   9

/* Kernel calls (syscall stubs in retail: FlushCache is `addiu $v1, 0x64; syscall`). C linkage under C++:
 * the demo's symbol table names them unmangled (FlushCache 0x002DA8A0, DisableDmac 0x002DB178). */
#ifdef __cplusplus
extern "C" {
#endif
void FlushCache(int mode);
int DisableDmac(int channel);
#ifdef __cplusplus
}
#endif

#endif
