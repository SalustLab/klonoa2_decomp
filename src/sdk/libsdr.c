/* Independent reconstruction from SLUS_201.51, 0x0030DAD0..0x0030DE17.
 * sceSdCallBack stores the pointer at 0x003D9710. sceSdRemote reads
 * it at 0x0030DC8C as the asynchronous completion handler. */
#include <types.h>
#include <libsdr.h>
#include <sif.h>
#include <sifrpc.h>
#include <stdio.h>

typedef void (*SoundCallback)(void *);

extern void FlushCache(int mode);

static SoundCallback D_3D9710 __attribute__((section(".data"))) = 0;
sceSifClientData sceSd_gCd __attribute__((aligned(8))) = {0};

static sceSifDmaData transData;

int sceSdRemoteInit(void) {
    int i;

    sceSifInitRpc(0);
    do {
        if (sceSifBindRpc(&sceSd_gCd, 0x80000701, 0) < 0) {
            printf("error \n");
            for (;;) {
            }
        }
        /* The loop at 0x30DB40 runs down to -1 before checking serve. */
        for (i = 10000; i != -1; i--) {
        }
    } while (!sceSd_gCd.serve);
    FlushCache(0);
    return 1;
}

int sceSdTransToIOP(void *data, unsigned int addr, unsigned int size, unsigned int wait) {
    u32 id;

    transData.data = (u32)data;
    transData.addr = addr;
    transData.size = size;
    transData.mode = 0;
    id = sceSifSetDma(&transData, 1);
    if (wait == 1) {
        while (sceSifDmaStat(id) >= 0) {
        }
    }
    return id ? 0 : -1;
}

void sceSdCallBack(SoundCallback callback) {
    D_3D9710 = callback;
}
