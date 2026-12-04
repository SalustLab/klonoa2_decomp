/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Device resets as the game calls them: no arguments, except sceDevGifPutImtMode, which nkInitDma calls
 * with 0 (tools/kl2.py asm nkInitDma). Each sets $v0 before it returns.
 */
#ifndef KL2_SDK_LIBDEV_H
#define KL2_SDK_LIBDEV_H

#include <eetypes.h>

int sceDevVu0Reset(void);
int sceDevVu1Reset(void);
int sceDevVif0Reset(void);
int sceDevVif1Reset(void);
int sceDevGifReset(void);
int sceDevGifPutImtMode(int mode);

#endif
