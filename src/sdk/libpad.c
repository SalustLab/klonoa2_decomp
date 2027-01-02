/* Independent reconstruction from retail SLUS_201.51, 0x00303758..0x00304AFF.
 * The repeated stride calculation is port * 0x70 + slot * 0x1C.
 * scePadGetDmaStr chooses one of two 128-byte records by frame at offset 0x58.
 * scePadGetPortMax passes 0x65D100 as both 128-byte RPC buffers. */
#include <types.h>
#include <libpad.h>
#include <sif.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    u8 data[0x30];
    u8 actuator[4][4];
    u8 combination[4][4];
    u16 mode[4];
    int frame;
    int unknown5C;
    int length;
    u8 phase;
    u8 id;
    u8 version;
    u8 unknown67;
    u8 modeCount;
    u8 modeIndex;
    u8 actuatorCount;
    u8 combinationCount;
    u8 unknown6C[4];
    u8 state;
    u8 request;
    u8 ready;
    u8 unknown73[6];
    u8 buttonMask[4];
    u8 unknown7D[3];
} PadDma;

typedef struct {
    u32 sequence;
    int action;
    int size;
    u8 value[20];
} PadDirect;

typedef struct {
    PadDma *dma;
    PadDirect *direct;
    PadDirect *iop;
    unsigned int dmaId;
    int open;
    int unk14;
    int unk18;
} PadPort;

/* The open call sends the EE DMA address at +0x10. The reply at +0x14
 * is the IOP buffer used by _send_to_iop for the direct command pair. */
typedef struct {
    int command;
    int port;
    int slot;
    int result;
    PadDma *dma;
    PadDirect *iop;
} PadOpen;

typedef struct {
    int command;
    int port;
    int slot;
    u8 bytes[6];
    int result;
} PadAct;

/* .bss from the RPC calls and the address calculations in scePadPortOpen.
 * Four tables at 0x65CDC0, 0x65CE10, 0x65CF00 and 0x65D100 respectively. */
static sceSifClientData clients[2] __attribute__((aligned(64)));
static PadPort ports[2][4] __attribute__((aligned(4)));
static PadDirect directBuffers[2][4][2] __attribute__((aligned(64)));
static int buffer[32] __attribute__((aligned(64)));

extern void SyncDCache(void *start, void *end);
extern int scePadGetModVersion(void);
extern int scePadInit2(int mode);

static int initialized __attribute__((section(".data"))) = 0;
static int showWarnings __attribute__((section(".data"))) = 1;

static inline int callPadRpc(void) {
    return sceSifCallRpc(&clients[0], 1, 0, buffer, 128, buffer, 128, NULL, NULL);
}

void _send_to_iop(int port, int slot) {
    sceSifDmaData transfers[16];
    unsigned int id;
    PadDirect *direct = ports[port][slot].direct;
    PadDirect *dest;

    if (sceSifDmaStat(ports[port][slot].dmaId) >= 0) {
        if (showWarnings) {
            printf("libpad: sceSifSetDma faild\n");
        }
        return;
    }
    ++direct->sequence;
    dest = ports[port][slot].iop + (direct->sequence & 1);
    SyncDCache(direct, direct + 1);
    transfers[0].data = (u32)direct;
    transfers[0].addr = (u32)dest;
    transfers[0].size = 32;
    transfers[0].mode = 0;
    id = sceSifSetDma(transfers, 1);
    if (id == 0 && showWarnings) {
        printf("libpad: sceSifSetDma faild\n");
    }
    ports[port][slot].dmaId = id;
}

int scePadInit(int mode) {
    int version;
    int i;

    /* Diagnostic at 0x3F3568, between the transfer and version errors. */
    static const char invalidDma[] = "libpad: tPadDma Structure Invalid\n";

    initialized = 1;
    for (;;) {
        sceSifBindRpc(&clients[0], 0x80000100, 0);
        if (clients[0].serve) {
            break;
        }
        for (i = 0x10000; i != -1; --i) {
        }
    }
    for (;;) {
        sceSifBindRpc(&clients[1], 0x80000101, 0);
        if (clients[1].serve) {
            break;
        }
        for (i = 0x10000; i != -1; --i) {
        }
    }
    version = scePadGetModVersion();
    if ((version >> 8) != 4) {
        if (showWarnings) {
            printf("libpad: Module version mismatch ");
            printf("[libpad.a = %d.%d, padman.irx = %d.%d]\n", 4, 0, version >> 8, version & 255);
        }
        return 0;
    }
    return scePadInit2(mode);
}

int scePadInit2(int mode) {
    int i;

    for (i = 0; i < 4; ++i) {
        ports[0][i].open = 0;
        ports[0][i].unk18 = 0;
        ports[0][i].unk14 = 0;
        ports[1][i].open = 0;
        ports[1][i].unk18 = 0;
        ports[1][i].unk14 = 0;
    }
    buffer[0] = 16;
    buffer[4] = 0;
    if (callPadRpc() < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadEnd(void) {
    buffer[0] = 15;
    if (callPadRpc() < 0) {
        return 0;
    }
    if (buffer[3] == 1) {
        initialized = 0;
    }
    return buffer[3];
}

int scePadPortOpen(int port, int slot, u_long128 *buf) {
    int i;
    PadDma *dma;
    PadDirect *direct;

    if ((u32)buf & 63) {
        if (showWarnings) {
            printf("libpad: buffer addr is not 64 byte align. %08x\n", (u32)buf);
        }
        return 0;
    }
    if (ports[port][slot].open == 1) {
        if (showWarnings) {
            printf("libpad: pad port is already open [%d][%d]\n", port, slot);
        }
        return 0;
    }
    dma = (PadDma *)buf;
    for (i = 0; i < 2; ++i) {
        dma->frame = 0;
        dma->state = 5;
        dma->request = 2;
        dma->unknown67 = 0;
        memset(dma->data, 0xFF, 32);
        dma->length = 0;
        ++dma;
    }
    buffer[0] = 1;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[4] = (int)buf;
    if (callPadRpc() < 0) {
        return 0;
    }
    direct = directBuffers[port][slot];
    ports[port][slot].open = 1;
    ports[port][slot].dma = (PadDma *)buf;
    ports[port][slot].iop = ((PadOpen *)buffer)->iop;
    ports[port][slot].direct = direct;
    direct->sequence = 0;
    ports[port][slot].dmaId = 0;
    return buffer[3];
}

int scePadPortClose(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    buffer[0] = 14;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[4] = 1;
    if (callPadRpc() < 0) {
        return 0;
    }
    ports[port][slot].open = 0;
    return buffer[3];
}

PadDma *scePadGetDmaStr(int port, int slot) {
    PadDma *dma = ports[port][slot].dma;
    int index;

    SyncDCache(dma, dma + 2);
    index = dma[0].frame < dma[1].frame;
    return &dma[index];
}

/* A fresh 16-byte frame follows the return at 0x00303DE0..0x00303DE4.
 * The call at 0x00303E20 goes back to scePadGetDmaStr for the frame count. */
int func_00303DE8(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    return scePadGetDmaStr(port, slot)->frame;
}

int scePadRead(int port, int slot, u8 *buf) {
    PadDma *dma;

    if (!ports[port][slot].open) {
        return 0;
    }
    dma = scePadGetDmaStr(port, slot);
    memcpy(buf, dma->data, dma->length);
    return dma->length;
}

int scePadGetState(int port, int slot) {
    PadDma *dma;

    if (!ports[port][slot].open) {
        return 99;
    }
    dma = scePadGetDmaStr(port, slot);
    if (dma->state == 6) {
        if (dma->request == 2) {
            return 5;
        }
    }
    return dma->state;
}

static const char *padStates[] = {
    "DISCONNECT", "", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR"
};

void scePadStateIntToStr(int state, char *text) {
    if ((unsigned)state < 8) {
        strcpy(text, padStates[state]);
    } else {
        strcpy(text, "");
    }
}

int scePadSetReqState(int port, int slot, int state) {
    PadDma *dma;

    if (!ports[port][slot].open) {
        return 0;
    }
    dma = scePadGetDmaStr(port, slot);
    dma->request = state;
    return 1;
}

int scePadGetReqState(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    return scePadGetDmaStr(port, slot)->request;
}

static const char *requestStates[] = {
    "COMPLETE", "FAILED", "BUSY", NULL
};

void scePadReqIntToStr(int request, char *text) {
    if ((unsigned)request < 4) {
        strcpy(text, requestStates[request]);
    } else {
        strcpy(text, "");
    }
}

int scePadInfoAct(int port, int slot, int actuator, int kind) {
    PadDma *dma;

    if (ports[port][slot].open) {
        dma = scePadGetDmaStr(port, slot);
        if (dma->ready != 1 || dma->phase < 2) {
            return 0;
        }
        if (actuator < dma->actuatorCount) {
            if (actuator == -1) {
                return dma->actuatorCount;
            }
            switch (kind) {
            case 1:
                return dma->actuator[actuator][0];
            case 2:
                return dma->actuator[actuator][1];
            case 3:
                return dma->actuator[actuator][2];
            case 4:
                return dma->actuator[actuator][3];
            }
        }
    }
    return 0;
}

int scePadInfoComb(int port, int slot, int combination, int kind) {
    PadDma *dma;

    if (!ports[port][slot].open) {
        return 0;
    }
    dma = scePadGetDmaStr(port, slot);
    if (dma->ready != 1 || dma->phase < 2) {
        return 0;
    }
    if (combination == -1) {
        return dma->combinationCount;
    }
    if (combination < dma->combinationCount) {
        switch (kind) {
        case -1:
            return dma->combination[combination][0];
        case 0:
            return dma->combination[combination][1];
        case 1:
            return dma->combination[combination][2];
        case 2:
            return dma->combination[combination][3];
        }
    }
    return 0;
}

int scePadInfoMode(int port, int slot, int kind, int index) {
    PadDma *dma;

    if (ports[port][slot].open) {
        dma = scePadGetDmaStr(port, slot);
        if (dma->ready != 1 || dma->request == 2) {
            return 0;
        }
        switch (kind) {
        case 1:
            if (dma->id == 0xF3) {
                return 0;
            }
            return dma->id >> 4;
        case 2:
            if (dma->phase != 1) {
                return dma->mode[dma->modeIndex];
            }
            return 0;
        case 3:
            if (dma->phase != 1) {
                return dma->modeIndex;
            }
            return 0;
        case 4:
            if (dma->phase != 1) {
                if (index == -1) {
                    return dma->modeCount;
                }
                if (index < dma->modeCount) {
                    return dma->mode[index];
                }
            }
        }
    }
    return 0;
}

int scePadSetMainMode(int port, int slot, int mode, int lock) {
    buffer[0] = 6;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[3] = mode;
    buffer[4] = lock;
    if (callPadRpc() < 0) {
        return 0;
    }
    if (buffer[5] == 1) {
        scePadSetReqState(port, slot, 2);
    }
    return buffer[5];
}

int scePadSetActDirect(int port, int slot, unsigned char *buf) {
    int i;
    PadDirect *direct;

    if (scePadGetDmaStr(port, slot)->ready != 1) {
        return 0;
    }
    direct = ports[port][slot].direct;
    for (i = 0; i < 6; ++i) {
        direct->value[i] = buf[i];
    }
    direct->size = 6;
    direct->action = 1;
    _send_to_iop(port, slot);
    return 1;
}

int scePadSetActAlign(int port, int slot, u8 *buf) {
    int i;
    PadAct *args = (PadAct *)buffer;

    args->command = 8;
    args->port = port;
    args->slot = slot;
    for (i = 0; i < 6; ++i) {
        args->bytes[i] = buf[i];
    }
    if (sceSifCallRpc(&clients[0], 1, 0, args, 128, args, 128, NULL, NULL) < 0) {
        return 0;
    }
    if (args->result == 1) {
        scePadSetReqState(port, slot, 2);
    }
    return args->result;
}

int scePadGetButtonMask(int port, int slot) {
    PadDma *dma;

    if (!ports[port][slot].open) {
        return 0;
    }
    dma = scePadGetDmaStr(port, slot);
    if (dma->ready != 1) {
        return 0;
    }
    if (dma->phase < 2 || dma->version < 2) {
        return 0;
    }
    return dma->buttonMask[0] + ((long)dma->buttonMask[1] << 8) +
           ((long)dma->buttonMask[2] << 16) + ((long)dma->buttonMask[3] << 24);
}

int scePadSetButtonInfo(int port, int slot, int mask) {
    buffer[0] = 10;
    buffer[1] = port;
    buffer[2] = slot;
    buffer[3] = mask;
    if (callPadRpc() < 0) {
        return 0;
    }
    if (buffer[4] == 1) {
        scePadSetReqState(port, slot, 2);
    }
    return buffer[4];
}

int scePadInfoPressMode(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    return scePadGetButtonMask(port, slot) == 0x3FFFF;
}

int scePadEnterPressMode(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    return scePadSetButtonInfo(port, slot, 0xFFF);
}

int scePadExitPressMode(int port, int slot) {
    if (!ports[port][slot].open) {
        return 0;
    }
    return scePadSetButtonInfo(port, slot, 0);
}

int scePadSetVrefParam(int port, int slot, u8 *values) {
    buffer[0] = 11;
    buffer[1] = port;
    buffer[2] = slot;
    memcpy(&buffer[3], values, 12);
    if (callPadRpc() < 0) {
        return 0;
    }
    if (buffer[7] == 1) {
        scePadSetReqState(port, slot, 2);
    }
    return buffer[7];
}

int scePadGetPortMax(void) {
    buffer[0] = 12;
    if (callPadRpc() < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadGetSlotMax(int port) {
    buffer[0] = 13;
    buffer[1] = port;
    if (callPadRpc() < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadGetModVersion(void) {
    buffer[0] = 18;
    if (callPadRpc() < 0) {
        return 0;
    }
    return buffer[3];
}

int scePadSetWarningLevel(int level) {
    buffer[0] = 20;
    buffer[1] = level;
    if (callPadRpc() < 0) {
        return 0;
    }
    return buffer[2];
}
