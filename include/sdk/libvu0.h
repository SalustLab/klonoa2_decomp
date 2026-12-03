/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_LIBVU0_H
#define KL2_SDK_LIBVU0_H

#include <eetypes.h>

/*
 * Four 32-bit lanes, 16-byte aligned. include/gbl.h places GAME_WORK.wsm at 0x470, after a field that
 * ends at 0x468, and cam six matrices later at 0x5f0. nkVu0ClipScreen (GameGbl.wsm, and an
 * sceVu0IVECTOR on its stack) and hSePan (GameGbl.cam) are EXACT with these definitions.
 */
typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FMATRIX[4][4] __attribute__((aligned(16)));
typedef int sceVu0IVECTOR[4] __attribute__((aligned(16)));

#endif
