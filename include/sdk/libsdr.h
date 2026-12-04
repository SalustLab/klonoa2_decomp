/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Sound remote calls. sceSdRemoteInit (0x0030DAD0) takes no argument; sceSdTransToIOP (0x0030DB90) takes four
 * words. h_str.c passes a buffer, a word from one of its tables (aD->field_0xB4[aD->field_0xB0], loaded with
 * lw at 0x0016F840), 0x10000 or 0x8000, and 1. That the second is the destination and the third the size is
 * an inference from the function's name and those values. Both set $v0 before they return.
 */
#ifndef KL2_SDK_LIBSDR_H
#define KL2_SDK_LIBSDR_H

int sceSdRemoteInit(void);
int sceSdTransToIOP(void *buf, unsigned int dst, unsigned int size, unsigned int flag);

#endif
