/*
 * Clean-room compatibility header, not Sony's: it declares only what this repository's code
 * needs to compile with tools/kl2.py, each item with its evidence. Never copy definitions from
 * SDK headers into include/sdk. See docs/toolchain.md ("SDK headers").
 *
 * Remote procedure calls to the IOP, as src/hoshino/h_rpc.c uses them. hRpc passes 1 as the call mode for
 * SIF_RPCM_NOWAIT (tools/kl2.py asm hRpc).
 */
#ifndef KL2_SDK_SIFRPC_H
#define KL2_SDK_SIFRPC_H

#include <eetypes.h>

#define SIF_RPCM_NOWAIT 0x01

/* The library's own bookkeeping; the game only passes its address (hRpcSync passes &gCd.rpcd, the start of
 * gCd). Opaque. Its size, 16 bytes, is an inference: serve's offset below bounds it but does not fix it. */
typedef struct {
    unsigned int opaque[4];
} sceSifRpcData;

/*
 * A client: the game reads serve, nonzero once bound, at +0x24 (hRpcInit: lw 0x24 of gCd). What lies between
 * the RPC data and serve is the library's own (opaque here); nothing after serve is known, so the size
 * (0x28) is an inference.
 */
typedef struct {
    sceSifRpcData rpcd;
    unsigned int opaque[5];
    void *serve;
} sceSifClientData;

void sceSifInitRpc(unsigned int mode);
/* hRpcInit binds server 0x12346; hRpc passes its own cmd, mode, send, ssize, receive and rsize, then NULL, NULL. */
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int cmd, unsigned int mode, void *send, int ssize,
                  void *receive, int rsize, void (*func)(void *), void *arg);
int sceSifCheckStatRpc(sceSifRpcData *rpcd);

#endif
