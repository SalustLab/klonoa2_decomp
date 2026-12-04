/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_SIF_H
#define KL2_SDK_SIF_H

#include <eetypes.h>

/* One EE-to-IOP transfer: hTrans2IOP stores data (the EE address) at +0, addr (the IOP address) at +4, size at
 * +8 and mode at +0xC (tools/kl2.py asm hTrans2IOP), and sceSifSetDma's result goes to sceSifDmaStat. */
typedef struct {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
} sceSifDmaData;

unsigned int sceSifSetDma(sceSifDmaData *dma, int len);
int sceSifDmaStat(unsigned int id);

#endif
