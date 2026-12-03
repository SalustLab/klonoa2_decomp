/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 */
#ifndef KL2_SDK_EESTRUCT_H
#define KL2_SDK_EESTRUCT_H

#include <eetypes.h>

/* A 64-bit GS register value; fields get added when a function needs them. */
typedef struct {
    u_long data;
} sceGsTex0;

/* Opaque, 0x330 bytes: GAME_WORK.db spans 0x010..0x340 in include/gbl.h. */
typedef struct {
    u_long128 opaque[0x330 / 16];
} sceGsDBuffDc;

#endif
