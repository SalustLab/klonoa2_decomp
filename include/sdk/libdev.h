/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Device resets as the game calls them: no arguments, except sceDevGifPutImtMode, which nkInitDma calls
 * with 0 (tools/kl2.py asm nkInitDma). The setter at 0x00302DF0 leaves the mode write or a
 * comparison in $v0. nkInitDma ignores that register and requests the VIF0 channel next.
 */
#ifndef KL2_SDK_LIBDEV_H
#define KL2_SDK_LIBDEV_H

#include <eetypes.h>

int sceDevVu0Reset(void);
int sceDevVu1Reset(void);
int sceDevVif0Reset(void);
int sceDevVif1Reset(void);
/* 0x00302D88 leaves the GIF_CTRL address in v0. All nine callers
 * immediately invoke sceDevVif1Reset and ignore v0, including the JALs
 * at 0x100E18, 0x101270, 0x17B50C, 0x18FC50, 0x1A410C, 0x2060D8,
 * 0x216D2C, 0x2176FC and 0x21C5E4. */
void sceDevGifReset(void);
void sceDevGifPutImtMode(int a0);

#endif
