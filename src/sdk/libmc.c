/* Independently reconstructed from retail SLUS_201.51.
 * All commands share the SIF client at 0x65FAC0 and reply at 0x661080.
 * The game-side signatures follow src/kazuya/mcard.c. */
#include <types.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

extern void sceSifWriteBackDCache(void *, int);
extern void FlushCache(int);

typedef struct {
    int fd, port, slot;
    int size, offset;
    unsigned int mode;
    void *data;
    void *completion;
    u8 head[16];
} McOrd;

typedef struct {
    int port, slot, mode, max;
    void *table;
    char path[1024];
} McPath;

typedef struct {
    u32 metadata[8];
    char name[32];
} McEntry;

/* The read and get-info callbacks use the uncached alias of this
 * 192-byte DMA buffer. The format flag is read at +0x90. */
typedef union {
    struct {
        int startSize, endSize;
        u8 *start, *end;
        u8 first[64], last[64];
    } read;
    struct {
        int type, space;
        u8 unknown[136];
        int formatted;
    } info;
    u8 bytes[192];
} McCompletion;

static int mcRunCmdNo __attribute__((section(".data"))) = 0;
static sceSifClientData client __attribute__((aligned(64)));
static int *cardType;
static int *freeSpace;
static int *cardFormat;
static McEntry fileInfo __attribute__((aligned(64)));
static McOrd sifParamOrd;
static McPath pathArgs;
static McCompletion completion __attribute__((aligned(64)));
/* Address gap from 0x660080 to reply. Only the first 1024 bytes
 * are written back by sceMcChdir. */
static char currentPath[4096] __attribute__((aligned(64)));
static int reply[3] __attribute__((aligned(64)));

static inline int submit(int rpc, int command, void *args, int size) {
    int rc = sceSifCallRpc(&client, rpc, SIF_RPCM_NOWAIT, args, size, reply, 4, NULL, NULL);
    if (!rc) {
        mcRunCmdNo = command;
    }
    return rc;
}

int sceMcInit(void) {
    int rc, i;
    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&client, 0x80000400, 0) < 0) {
            printf("bind error libmc \n");
            for (;;) {
            }
        }
        if (client.serve) break;
        for (i = 0x100000; i; i--) {
        }
    }
    rc = sceSifCallRpc(&client, 0xFE, 0, &sifParamOrd, sizeof(sifParamOrd), reply, 12, NULL, NULL);
    if (rc < 0) {
        client.serve = NULL;
        return rc - 100;
    }
    if (reply[1] < 0x20A) {
        printf("libmc: too old release of mcserv.irx\n");
        client.serve = NULL;
        return -120;
    }
    if (reply[2] < 0x20E) {
        printf("libmc: too old release of mcman.irx\n");
        client.serve = NULL;
        return -121;
    }
    return reply[0];
}

/* The initial lui at 0x310F08 supplies the base of reply for the
 * addiu at 0x310F10, after sceMcInit has returned. */
sceSifClientData *_lmcGetClientPtr(int **result, int **command) {
    *result = reply;
    *command = &mcRunCmdNo;
    return &client;
}

int sceMcChangeThreadPriority(int priority) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.mode = priority;
    return submit(20, 20, &sifParamOrd, sizeof(sifParamOrd));
}

int sceMcGetSlotMax(int port) {
    int rc;
    if (mcRunCmdNo) return -100 - mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.port = port;
    rc = sceSifCallRpc(&client, 21, 0, &sifParamOrd, sizeof(sifParamOrd), reply, 4, NULL, NULL);
    if (rc) return rc;
    return reply[0];
}

int sceMcOpen(int port, int slot, const char *name, int mode) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    strncpy(pathArgs.path, name, 1023);
    pathArgs.port = port;
    pathArgs.mode = mode;
    pathArgs.slot = slot;
    pathArgs.path[1023] = 0;
    return submit(2, 2, &pathArgs, sizeof(pathArgs));
}

int sceMcMkdir(int port, int slot, const char *path) {
    int rc = sceMcOpen(port, slot, path, 0x40);
    if (!rc) mcRunCmdNo = 11;
    return rc;
}

int sceMcClose(int fd) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.fd = fd;
    return submit(3, 3, &sifParamOrd, sizeof(sifParamOrd));
}

int sceMcSeek(int fd, int offset, int origin) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.fd = fd;
    sifParamOrd.offset = offset;
    sifParamOrd.mode = origin;
    return submit(4, 4, &sifParamOrd, sizeof(sifParamOrd));
}

static void mceIntrReadFixAlign(void *arg) {
    McCompletion *c = (McCompletion *)((u32)arg | 0x20000000);
    int i;
    u8 *out;
    if (c->read.startSize) {
        out = c->read.start;
        for (i = 0; i < c->read.startSize; ++i) *out++ = c->read.first[i];
    }
    if (c->read.endSize) {
        out = c->read.end;
        for (i = 0; i < c->read.endSize; ++i) *out++ = c->read.last[i];
    }
}

int sceMcRead(int fd, void *data, int size) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.fd = fd;
    sifParamOrd.data = data;
    sifParamOrd.size = size;
    sifParamOrd.completion = &completion;
    sceSifWriteBackDCache(data, size);
    sceSifWriteBackDCache(&completion, sizeof(completion));
    {
        int rc = sceSifCallRpc(&client, 5, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd),
                               reply, 4, mceIntrReadFixAlign, &completion);
        if (!rc) mcRunCmdNo = 5;
        return rc;
    }
}

int sceMcWrite(int fd, const void *data, int size) {
    unsigned int i;
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.fd = fd;
    if (size <= 16) {
        sifParamOrd.mode = size;
        sifParamOrd.size = 0;
        sifParamOrd.data = NULL;
    } else {
        /* Put only the unaligned prefix in the request. */
        u32 count = ((((u32)data - 1) & ~15) + 16) - (u32)data;
        sifParamOrd.size = size - count;
        sifParamOrd.mode = count;
        sifParamOrd.data = (u8 *)data + count;
    }
    for (i = 0; i < sifParamOrd.mode; i++) sifParamOrd.head[i] = ((const u8 *)data)[i];
    FlushCache(0);
    return submit(6, 6, &sifParamOrd, sizeof(sifParamOrd));
}


int sceMcSync(int mode, int *command, int *result) {
    int active, i;
    if (!mcRunCmdNo) return -1;
    active = sceSifCheckStatRpc(&client.rpcd);
    if (!mode && active) {
        while (sceSifCheckStatRpc(&client.rpcd)) {
            for (i = 100000; i; i--) {
            }
        }
        active = 0;
    }
    active = !active;
    if (command) *command = mcRunCmdNo;
    if (active) {
        mcRunCmdNo = 0;
        if (result) *result = reply[0];
    }
    return active;
}

/* sceMcGetInfo forms this address at 0x311744 and 0x311758. */
static void func_00311618(void *arg) {
    McCompletion *c = (McCompletion *)((u32)arg | 0x20000000);
    if (cardType) *cardType = c->info.type;
    if (freeSpace) *freeSpace = c->info.space;
    if (cardFormat) *cardFormat = c->info.formatted;
}

int sceMcGetInfo(int port, int slot, int *type, int *space, int *format) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    sifParamOrd.completion = &completion;
    if (type) sifParamOrd.mode = 1; else sifParamOrd.mode = 0;
    if (space) sifParamOrd.offset = 1; else sifParamOrd.offset = 0;
    if (format) sifParamOrd.size = 1; else sifParamOrd.size = 0;
    cardType = type;
    freeSpace = space;
    cardFormat = format;
    sceSifWriteBackDCache(&completion, sizeof(completion));
    {
        int rc = sceSifCallRpc(&client, 1, SIF_RPCM_NOWAIT, &sifParamOrd, sizeof(sifParamOrd),
                               reply, 4, func_00311618, &completion);
        if (!rc) mcRunCmdNo = 1;
        return rc;
    }
}

int sceMcGetDir(int port, int slot, const char *path, int mode, int max, McEntry *table) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    pathArgs.port = port;
    pathArgs.slot = slot;
    pathArgs.mode = mode;
    pathArgs.max = max;
    pathArgs.table = table;
    strncpy(pathArgs.path, path, 1023);
    pathArgs.path[1023] = 0;
    sceSifWriteBackDCache(table, max * sizeof(*table));
    return submit(13, 13, &pathArgs, sizeof(pathArgs));
}

static void mceStorePwd(void *data) {
    char *out = data;
    if (out) {
        int len = strlen((char *)((u32)currentPath | 0x20000000)) < 1024 ?
                  strlen((char *)((u32)currentPath | 0x20000000)) : 1023;
        memcpy(out, (char *)((u32)currentPath | 0x20000000), len);
        out[len] = 0;
    }
}

int sceMcChdir(int port, int slot, const char *path, char *oldPath) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    pathArgs.port = port;
    pathArgs.slot = slot;
    pathArgs.table = currentPath;
    strncpy(pathArgs.path, path, 1023);
    pathArgs.path[1023] = 0;
    sceSifWriteBackDCache(currentPath, 1024);
    {
        int rc = sceSifCallRpc(&client, 12, SIF_RPCM_NOWAIT, &pathArgs, sizeof(pathArgs),
                               reply, 4, mceStorePwd, oldPath);
        if (!rc) mcRunCmdNo = 12;
        return rc;
    }
}

int sceMcFormat(int port, int slot) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    return submit(16, 16, &sifParamOrd, sizeof(sifParamOrd));
}

int sceMcDelete(int port, int slot, const char *name) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    strncpy(pathArgs.path, name, 1023);
    pathArgs.port = port;
    pathArgs.slot = slot;
    pathArgs.path[1023] = 0;
    pathArgs.mode = 0;
    return submit(15, 15, &pathArgs, sizeof(pathArgs));
}

int sceMcFlush(int fd) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.fd = fd;
    return submit(10, 10, &sifParamOrd, sizeof(sifParamOrd));
}

int sceMcSetFileInfo(int port, int slot, const char *name, const McEntry *entry, int flags) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    pathArgs.port = port;
    pathArgs.slot = slot;
    flags &= 7;
    pathArgs.mode = flags;
    fileInfo = *entry;
    pathArgs.table = &fileInfo;
    strncpy(pathArgs.path, name, 1023);
    pathArgs.path[1023] = 0;
    FlushCache(0);
    return submit(14, 14, &pathArgs, sizeof(pathArgs));
}

int sceMcRename(int port, int slot, const char *name, const char *newName) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    pathArgs.port = port;
    pathArgs.slot = slot;
    pathArgs.mode = 16;
    strncpy(pathArgs.path, name, 1023);
    pathArgs.path[1023] = 0;
    strncpy(fileInfo.name, newName, 32);
    fileInfo.name[31] = 0;
    pathArgs.table = &fileInfo;
    FlushCache(0);
    return submit(14, 19, &pathArgs, sizeof(pathArgs));
}

int sceMcUnformat(int port, int slot) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    return submit(17, 17, &sifParamOrd, sizeof(sifParamOrd));
}

int sceMcGetEntSpace(int port, int slot, const char *path) {
    if (mcRunCmdNo) return mcRunCmdNo;
    if (!client.serve) return -100;
    pathArgs.port = port;
    pathArgs.slot = slot;
    strncpy(pathArgs.path, path, 1023);
    pathArgs.path[1023] = 0;
    return submit(18, 18, &pathArgs, sizeof(pathArgs));
}
