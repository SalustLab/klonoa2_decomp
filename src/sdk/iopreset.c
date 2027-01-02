/* Independent reconstruction from SLUS_201.51, 0x0032CFD0..0x0032D26F.
 * Both status checks read register 4. The sync path acknowledges bit 18. */
#include <types.h>
#include <sif.h>
#include <sifdev.h>
#include <sifrpc.h>
#include <stdio.h>

extern void sceSifExitRpc(void);
extern u32 sceSifGetReg(u32 reg);
extern int sceSifSetReg(int reg, u32 value);
extern void sceResetttyinit(void);
extern void sceSifStopDma(void);
extern void sceSifWriteBackDCache(void *ptr, int size);

typedef struct {
    u64 packetSize : 8;
    u64 dataSize : 24;
    void *data;
    u32 command;
    u32 option;
    int length;
    int mode;
    char argument[80];
} IopResetPacket;

static IopResetPacket D_665540 __attribute__((aligned(64)));

/* sceSifRebootIop checks the combined argument fits the 80-byte
 * payload at 0x32D1C4 before calling this entry at 0x32D254. */
int sceSifResetIop(const char *arg, int mode) {
    sceSifDmaData transfer;
    u32 address;
    int length;

    sceSifStopDma();
    address = sceSifGetReg(0x80000000);
    D_665540.mode = mode;
    for (length = 0; arg[length]; length++) {
        D_665540.argument[length] = arg[length];
    }
    D_665540.length = length;
    D_665540.data = 0;
    D_665540.command = 0x80000003;
    D_665540.dataSize = 0;
    D_665540.packetSize = sizeof(D_665540);
    transfer.data = (u32)&D_665540;
    transfer.addr = address;
    transfer.size = sizeof(D_665540);
    transfer.mode = 0x44;
    sceSifWriteBackDCache(&D_665540, sizeof(D_665540));
    if (sceSifSetDma(&transfer, 1)) {
        sceSifSetReg(4, 0x10000);
        sceSifSetReg(4, 0x20000);
        sceSifSetReg(0x80000002, 0);
        sceSifSetReg(0x80000000, 0);
        return 1;
    }
    return 0;
}

int sceSifIsAliveIop(void) {
    if (sceSifGetReg(4) & 0x10000) {
        return 1;
    }
    return 0;
}

int sceSifSyncIop(void) {
    if (sceSifGetReg(4) & 0x40000) {
        sceSifSetReg(4, 0x40000);
        sceResetttyinit();
        return 1;
    }
    return 0;
}

int sceSifRebootIop(const char *arg) {
    char command[80];
    const char *prefix = "rom0:UDNL ";
    register char *out __asm__("$4");
    register const char *start __asm__("$16") = arg;
    const char *end = arg;

    while (*end) {
        end++;
    }

    /* 0x32D194 and 0x32D1BC subtract eleven from the original
     * argument address. Include the terminator once in the total. */
    if ((u32)end + sizeof("rom0:UDNL ") - (u32)arg > sizeof(command)) {
        printf("too long parameter '%s'\n", start);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    out = command;
    while (*prefix) {
        *out++ = *prefix++;
    }
    while (*start) {
        *out++ = *start++;
    }
    *out = 0;
    return sceSifResetIop(command, 0);
}
