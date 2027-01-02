/* Clean-room reconstruction from SLUS_201.51, 0x00301900..0x0030241F.
 * sceDmaReset clears its 20-byte environment with memclr at 0x003019F4. */
#include <types.h>
#include <ee_mmio.h>
#include <libdma.h>
#include <stdio.h>

/* The public channel layout exposes CHCR, QWC and TADR. In sceDmaReset
 * the other stores land at +0x10, +0x40, +0x50 and +0x80. */
#define DMA_MADR(ch) ((ch)->p0[3])
#define DMA_ASR0(ch) ((ch)->p2[3])
#define DMA_ASR1(ch) ((ch)->p2[7])
#define DMA_SADR(ch) ((ch)->p2[19])
#define DMA_TIMEOUT 0x1000000

/* sceDmaGetChan indexes this table at 0x003D9550. */
static sceDmaChan *channels[10] = {
    (sceDmaChan *)0x10008000, (sceDmaChan *)0x10009000, (sceDmaChan *)0x1000A000,
    (sceDmaChan *)0x1000B000, (sceDmaChan *)0x1000B400, (sceDmaChan *)0x1000C000,
    (sceDmaChan *)0x1000C400, (sceDmaChan *)0x1000C800, (sceDmaChan *)0x1000D000,
    (sceDmaChan *)0x1000D400
};
int sceDmaDebugMode __attribute__((section(".data"))) = 0;

/* sceDmaPutEnv reads four bytes, four halfwords and two words (the
 * middle four bytes supply the D_SQWC skip and transfer counts). The
 * word at +0xC is the address written to D_RBOR, followed by D_RBSR. */
typedef struct {
    u8 stallSource;
    u8 stallDestination;
    u8 mfifo;
    u8 release;
    u16 priority;
    u16 condition;
    u16 skip;
    u16 transfer;
    void *ringOrigin;
    u32 ringSize;
} DmaConfig;

/* The 16-byte identifier at 0x003D9580 precedes the reset mask at
 * 0x003D9590 and three byte tables at 0x003D95B8, 0x003D95C8 and
 * 0x003D95D8. sceDmaGetEnv reads the saved block at 0x003D95E8. */
static char version[16] __attribute__((section(".data"), aligned(16))) = "PsIIlibdma  2100";
static int enabled[10] = { 1, 1, 1, 1, 1, 0, 0, 0, 1, 1 };
static u8 stallSource[10] = { 0, 0, 0, 3, 0, 1, 0, 0, 2, 0 };
static u8 stallDestination[10] = { 0, 1, 2, 0, 0, 0, 3, 0, 0, 0 };
static u8 mfifo[10] = { 0, 2, 3, 0, 0, 0, 0, 0, 0, 0 };
static DmaConfig currentEnv __attribute__((section(".data"))) = { 0 };

void memclr(u8 *dest, int count) {
    if (count--) {
        do {
            *dest = 0;
            --count;
            ++dest;
        } while (count != -1);
    }
}

sceDmaChan *sceDmaGetChan(int channel) {
    if ((u32)channel < 10) {
        return channels[channel];
    }
    return NULL;
}

extern int sceDmaPutEnv(DmaConfig *env);

int sceDmaReset(int mode) {
    DmaConfig env;
    int previous = *D_CTRL & 1;
    int i;

    for (i = 0; i < 10; ++i) {
        if (enabled[i]) {
            sceDmaChan *ch = channels[i];

            *(u32 *)&ch->chcr = 0;
            ch->tadr = NULL;
            DMA_MADR(ch) = 0;
            DMA_ASR1(ch) = 0;
            DMA_ASR0(ch) = 0;
            DMA_SADR(ch) = 0;
        }
    }
    *D_STAT = 0xFF1F;
    /* The mask write at 0x003019F8 fills the call delay slot. */
    *(u32 *)D_STAT = *D_STAT & 0xFF1F0000;
    memclr((u8 *)&env, sizeof(env));
    sceDmaPutEnv(&env);
    if (mode == 1) {
        *D_CTRL |= 1;
    }
    return previous;
}

int sceDmaDebug(int mode) {
    int previous = sceDmaDebugMode;

    sceDmaDebugMode = mode;
    return previous;
}

int sceDmaPutEnv(DmaConfig *env) {
    /* Retail reads every register before validating the selectors. */
    u32 ctrl = *D_CTRL;
    u32 pcr = *D_PCR;
    u32 sqwc = *(vu32 *)0x1000E030;
    u32 rbor = *D_RBOR;
    u32 rbsr = *D_RBSR;

    if (env->stallSource >= 10) {
        return -1;
    }
    if (env->stallDestination >= 10) {
        return -2;
    }
    if (env->mfifo >= 10) {
        return -3;
    }
    if (env->release >= 7) {
        return -4;
    }
    ctrl = (ctrl & 0xFFFFFFCF) | (stallSource[env->stallSource] << 4);
    ctrl = (ctrl & 0xFFFFFF3F) | (stallDestination[env->stallDestination] << 6);
    ctrl = (ctrl & 0xFFFFFFF3) | (mfifo[env->mfifo] << 2);
    if (env->release) {
        ctrl |= 2;
        ctrl = (ctrl & 0xFFFFFCFF) | ((env->release - 1) << 8);
    } else {
        ctrl &= 0xFFFFFFFD;
    }
    pcr = ((u32)env->priority << 16) | env->condition;
    sqwc = ((u32)env->transfer << 16) | env->skip;
    rbor = (u32)env->ringOrigin;
    rbsr = env->ringSize;
    *D_CTRL = ctrl;
    *D_PCR = pcr;
    *(vu32 *)0x1000E030 = sqwc;
    *D_RBOR = rbor;
    *D_RBSR = rbsr;
    currentEnv = *env;
    return 0;
}

DmaConfig *sceDmaGetEnv(DmaConfig *env) {
    *env = currentEnv;
    return env;
}

/* The six send/receive entries update DIR in bit 0, MOD in bits 2..3
 * and STR in bit 8. Both loops test STR without rewriting other flags. */
typedef union {
    tD_CHCR chcr;
    struct {
        unsigned direction : 1;
        unsigned : 1;
        unsigned mode : 2;
        unsigned : 4;
        unsigned start : 1;
        unsigned : 23;
    } bits;
} DmaControl;

/* 0x00301C60 reads D_STADR before testing the query-only sentinel. */
u32 sceDmaPutStallAddr(u32 addr) {
    u32 previous = *ee_d_stadr();

    if (addr != 0xFFFFFFFF) {
        *(u32 *)0x1000E060 = addr;
    }
    return previous;
}

static inline void dma_timeout(sceDmaChan *channel) {
    DmaControl control;

    printf("libdma: sync timeout\n");
    control.chcr = channel->chcr;

    /* Clear the local copy before writing it back. The outer wait
     * loop polls the actual STR bit again after this operation. */
    while (control.bits.start) {
        control.bits.start = 0;
        channel->chcr = control.chcr;
    }
}

static inline void dma_wait(sceDmaChan *channel) {
    int count = DMA_TIMEOUT;

    while (*(vu32 *)channel & D_CHCR_STR_M) {
        if (--count < 0) {
            dma_timeout(channel);
        }
    }
}

static inline void dma_start(sceDmaChan *channel, int qwc, int mode, int direction) {
    DmaControl control;

    control.chcr = channel->chcr;
    channel->qwc = qwc;
    control.bits.mode = mode;
    control.bits.direction = direction;
    control.bits.start = 1;
    channel->chcr = control.chcr;
}

void sceDmaSend(sceDmaChan *channel, void *data) {
    dma_wait(channel);
    if ((u32)channel->tadr != 0xFFFFFFFF) {
        channel->tadr = (sceDmaTag *)data;
    }
    dma_start(channel, 0, 1, 1);
}

void sceDmaSendN(sceDmaChan *channel, void *data, int qwc) {
    dma_wait(channel);
    if (DMA_MADR(channel) != 0xFFFFFFFF) {
        DMA_MADR(channel) = (u32)data;
    }
    dma_start(channel, qwc, 0, 1);
}

void sceDmaSendI(sceDmaChan *channel, void *data, int qwc) {
    dma_wait(channel);
    if (DMA_MADR(channel) != 0xFFFFFFFF) {
        DMA_MADR(channel) = (u32)data;
    }
    dma_start(channel, qwc, 2, 1);
}

void sceDmaRecv(sceDmaChan *channel) {
    dma_wait(channel);
    dma_start(channel, 0, 1, 0);
}

void sceDmaRecvN(sceDmaChan *channel, void *data, int qwc) {
    dma_wait(channel);
    if (DMA_MADR(channel) != 0xFFFFFFFF) {
        DMA_MADR(channel) = (u32)data;
    }
    dma_start(channel, qwc, 0, 0);
}

void sceDmaRecvI(sceDmaChan *channel, void *data, int qwc) {
    dma_wait(channel);
    if (DMA_MADR(channel) != 0xFFFFFFFF) {
        DMA_MADR(channel) = (u32)data;
    }
    dma_start(channel, qwc, 2, 0);
}

void sceDmaSendM(void) {
    printf("DSendM: not installed yet. sorry\n");
}

int sceDmaSync(sceDmaChan *channel, int mode, int count) {
    if (mode == 1) {
        return channel->chcr.STR;
    }
    if (!count) {
        count = DMA_TIMEOUT;
    }
    while (*(vu32 *)channel & D_CHCR_STR_M) {
        if (--count < 0) {
            dma_timeout(channel);
        }
    }
    return 0;
}

int sceDmaWatch(sceDmaChan *channel, u32 target, int mode, int count) {
    if (mode == 1) {
        return DMA_MADR((volatile sceDmaChan *)channel) < target;
    }
    if (!count) {
        count = DMA_TIMEOUT;
    }
    while (DMA_MADR((volatile sceDmaChan *)channel) < target) {
        if (--count < 0) {
            dma_timeout(channel);
        }
    }
    return 0;
}

int sceDmaSyncN(void) {
    printf("DSyncN: not installed yet. sorry\n");
    return 0;
}

void sceDmaLastSyncTime(void) {
    printf("DLastSyncTime: not installed yet. sorry\n");
}

int sceDmaPause(sceDmaChan *channel) {
    s32 mode = *(vs32 *)channel;
    int stopped = mode & ~D_CHCR_STR_M;
    int running = (u32)mode >> 8;

    *(vs32 *)channel = stopped;
    return running & 1;
}

/* Both entries clear STR and return its previous value. */
int sceDmaRestart(sceDmaChan *channel) {
    s32 mode = *(vs32 *)channel;
    int stopped = mode & ~D_CHCR_STR_M;
    int running = (u32)mode >> 8;

    *(vs32 *)channel = stopped;
    return running & 1;
}

int sceDmaCallback(void) {
    printf("DCallback: not installed yet. sorry\n");
    return 0;
}
