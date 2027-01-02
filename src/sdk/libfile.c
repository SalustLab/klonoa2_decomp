/* Reconstructed from SLUS_201.51 at 0x32B788..0x32C49F.
 * Commands 0..5 share the request buffer at 0x664280 and the word
 * returned at 0x664EC0. Data written by the IOP is read uncached. */
#include <types.h>
#include <ee_interrupt.h>
#include <sifdev.h>
#include <sifrpc.h>
#include <string.h>
#include <stdarg.h>

typedef struct {
    int fd, flags;
    int unknown[2];
} FsIob;

typedef struct {
    int firstSize, lastSize;
    u8 *first, *last;
    u8 firstData[64], lastData[64];
} FsCompletion;

typedef struct {
    FsCompletion *completion;
    int semid;
} FsReadUser;

typedef struct {
    int flags, mode;
    char name[1024];
} FsOpen;

typedef struct { int fd; } FsClose;
typedef struct { int fd, offset, whence; } FsSeek;

/* sceRead sends two EE addresses in the 16-byte request. */
typedef struct {
    int fd;
    u32 data;
    int size;
    u32 completion;
} FsRead;

typedef struct {
    int fd;
    const void *data;
    int size, headSize;
    u8 head[16];
} FsWrite;

typedef struct {
    int fd, command;
    u8 arg[1024];
} FsIoctl;

extern void sceSifWriteBackDCache(void *, int);
extern const char D_3DBBDC[4];

/* 0x3DBBFC..0x3DBC07 includes an explicitly stored zero, -1 and the
 * pointer to the wildcard at 0x3F5CE8. */
int _fs_init __attribute__((section(".data"))) = 0;
int _fs_semid = -1;
char *_fswildcard = "....";

/* Largest view used by these commands is 0x408 bytes. The full size
 * of the shared send buffer is unknown. */
extern union {
    FsOpen open;
    FsClose close;
    FsSeek seek;
    FsRead read;
    FsWrite write;
    FsIoctl ioctl;
} _send_data;

/* sceFsInit clears flags at +4 in all 16 slots at 0x664F90 and
 * binds the client at 0x665090. sceRead writes back 0x90 bytes of
 * completion data at 0x664F00 before submitting the request. */
static int reply __attribute__((aligned(64)));
static FsCompletion _intr_data __attribute__((aligned(64)));
static FsIob iobs[16];
static sceSifClientData client;
static char _fsversion[4];
static FsReadUser _riu __attribute__((aligned(64)));

#define UNCACHED(p) ((void *)((u32)(p) | 0x20000000))
#define FS_REPLY (*(int *)UNCACHED(&reply))
#define FS_NOWAIT 0x8000
#define FS_NOCACHE 0x20000000

FsIob *new_iob(void) {
    FsIob *f;

    /* Retry while EE Status.EIE is still set. The reservation bit
     * keeps another opener from taking this slot during the RPC. */
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    for (f = iobs; f < iobs + 16; ++f) {
        if (!f->flags) {
            f->flags = 0x10000000;
            ee_enable_interrupts();
            return f;
        }
    }
    ee_enable_interrupts();
    return NULL;
}

FsIob *get_iob(int fd) {
    if ((u32)fd >= 16) return NULL;
    return &iobs[fd];
}

/* The semaphore entry points at 0x32B820..0x32B847 are stubs in retail. */
void _sceFsSemInit(void) {}
void _sceFsSemExit(void) {}
int _sceFsDbChk(int command, int flags) { return 0; }
void _sceFsSigSema(void) {}
void _sceFsIntrSigSema(void *arg) {}

int sceFsInit(void) {
    FsIob *f;
    int i;

    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&client, 0x80000001, 0) < 0) return -1;
        if (client.serve) break;
        for (i = 0x100000; i--; ) {
        }
    }
    for (f = iobs; f < iobs + 16; ++f) {
        f->flags = 0;
    }
    sceSifWriteBackDCache(&_intr_data, 64);
    if (sceSifCallRpc(&client, 0xFF, 0, NULL, 0, &reply, 4, NULL, NULL) < 0) {
        return -0x10001;
    }
    memcpy(_fsversion, UNCACHED(&reply), 4);
    _fs_init = 1;
    return 0;
}

int _fs_version(void) {
    return memcmp(_fsversion, D_3DBBDC, 4) && memcmp(_fsversion, _fswildcard, 4);
}

int sceFsReset(void) {
    _fs_init = 0;
    memset(_fsversion, 0, 4);
    return 0;
}

int sceOpen(const char *file, int flags, ...) {
    FsOpen *args = &_send_data.open;
    FsIob *f;
    va_list ap;
    int mode, i, result;

    if (!_fs_init) sceFsInit();
    if (_fs_version()) return -0x10004;
    if (_sceFsDbChk(0, 0)) return -16;
    f = new_iob();
    if (!f) {
        _sceFsSigSema();
        return -19;
    }
    /* 0x32BADC reads the saved third argument even when creating no file. */
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
    for (i = 0; i < 1024 && (args->name[i] = file[i]); ++i) {
    }
    if (i == 1024) {
        args->name[1023] = 0;
        i = 1023;
    }
    args->flags = flags & 0x0FFFFFFF;
    args->mode = mode;
    if (sceSifCallRpc(&client, 0, 0, &_send_data, i + 9, &reply, 4, NULL, NULL) < 0) {
        _sceFsSigSema();
        return -1;
    }
    result = FS_REPLY;
    _sceFsSigSema();
    if (result < 0) {
        f->flags = 0;
        return result;
    }
    f->fd = result;
    f->flags |= flags;
    return f - iobs;
}

int sceClose(int fd) {
    FsClose *args = &_send_data.close;
    FsIob *f = get_iob(fd);
    int result;

    if (!_fs_init) return -1;
    if (_sceFsDbChk(1, 0)) return -16;
    if (!f || !f->flags) {
        _sceFsSigSema();
        return -9;
    }
    args->fd = f->fd;
    if (sceSifCallRpc(&client, 1, 0, args, sizeof(*args), &reply, 4, NULL, NULL) < 0) {
        _sceFsSigSema();
        return -1;
    }
    f->flags = 0;
    result = FS_REPLY;
    _sceFsSigSema();
    return result;
}

/* The seek, read, write and ioctl paths read flags for _sceFsDbChk
 * before the explicit descriptor check. Their callers must supply a
 * descriptor in range for that access. */
int sceLseek(int fd, int offset, int whence) {
    FsSeek *args = &_send_data.seek;
    int mode = 0, semid = -1;
    FsIob *f = get_iob(fd);
    int result;

    if (!_fs_init) return -1;
    if (_sceFsDbChk(4, f->flags)) return -16;
    if (!f || !f->flags) {
        _sceFsSigSema();
        return -9;
    }
    args->fd = f->fd;
    args->offset = offset;
    args->whence = whence;
    if (f->flags & FS_NOWAIT) {
        mode = SIF_RPCM_NOWAIT;
        semid = _fs_semid;
    }
    if (sceSifCallRpc(&client, 4, mode, args, sizeof(*args), &reply, 4,
                      _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (f->flags & FS_NOWAIT) return 0;
    result = FS_REPLY;
    _sceFsSigSema();
    return result;
}

void fs_read_intr(void *arg) {
    FsReadUser *user = (FsReadUser *)arg;
    FsCompletion *c = UNCACHED(user->completion);
    int i;
    u8 *out;

    if (c->firstSize > 0) {
        out = c->first;
        for (i = 0; i < c->firstSize; i++) out[i] = c->firstData[i];
    }
    if (c->lastSize > 0) {
        out = c->last;
        for (i = 0; i < c->lastSize; i++) out[i] = c->lastData[i];
    }
}

int sceRead(int fd, void *data, int size) {
    FsRead *args = &_send_data.read;
    int mode = 0;
    FsIob *f = get_iob(fd);
    int result;

    if (!_fs_init) return -1;
    if (_sceFsDbChk(2, f->flags)) return -16;
    if (!f || !f->flags) {
        _sceFsSigSema();
        return -9;
    }
    _riu.completion = &_intr_data;
    _riu.semid = -1;
    args->fd = f->fd;
    args->data = (u32)data;
    args->size = size;
    args->completion = (u32)&_intr_data;
    if (f->flags & FS_NOWAIT) {
        mode = SIF_RPCM_NOWAIT;
        _riu.semid = _fs_semid;
    }
    if (!(f->flags & FS_NOCACHE)) sceSifWriteBackDCache(data, size);
    sceSifWriteBackDCache(&_intr_data, sizeof(_intr_data));
    sceSifWriteBackDCache(args, sizeof(*args));
    if (sceSifCallRpc(&client, 2, mode, args, sizeof(*args), &reply, 4, fs_read_intr, &_riu) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (f->flags & FS_NOWAIT) return 0;
    result = FS_REPLY;
    _sceFsSigSema();
    return result;
}

int sceWrite(int fd, const void *data, int size) {
    FsWrite *args = &_send_data.write;
    int mode = 0, semid = -1;
    FsIob *f = get_iob(fd);
    int result, head, i;

    if (!_fs_init) return -1;
    if (_sceFsDbChk(3, f->flags)) return -16;
    if (!f || !f->flags) {
        _sceFsSigSema();
        return -9;
    }
    args->fd = f->fd;
    args->size = size;
    args->data = data;
    /* Send the prefix before the next aligned DMA address inline. */
    if (((u32)data & 15) == 0) head = 0;
    else head = (((u32)data >> 4) << 4) + 16 - (u32)data;
    if (head > size) head = size;
    if (f->flags & FS_NOWAIT) {
        mode = SIF_RPCM_NOWAIT;
        semid = _fs_semid;
    }
    if (!(f->flags & FS_NOCACHE)) sceSifWriteBackDCache((void *)data, size);
    data = UNCACHED(data);
    args->headSize = head;
    for (i = 0; i < head; ++i) args->head[i] = ((const u8 *)data)[i];
    if (sceSifCallRpc(&client, 3, mode, &_send_data, sizeof(*args), &reply, 4,
                      _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (f->flags & FS_NOWAIT) return 0;
    result = FS_REPLY;
    _sceFsSigSema();
    return result;
}

int sceIoctl(int fd, int command, void *arg) {
    FsIoctl *args = &_send_data.ioctl;
    int mode = 0, semid = -1;
    FsIob *f = get_iob(fd);
    int result;

    if (!_fs_init) sceFsInit();
    if (command != 1 && _sceFsDbChk(5, f->flags)) return -16;
    if (!f || !f->flags) {
        if (command != 1) _sceFsSigSema();
        return -9;
    }
    if (command == 1) {
        if (!sceSifCheckStatRpc(&client.rpcd)) {
            *(int *)arg = 0;
        } else {
            *(int *)arg = 1;
        }
        return 0;
    }
    args->fd = f->fd;
    args->command = command;
    memcpy(args->arg, arg, sizeof(args->arg));
    if (f->flags & FS_NOWAIT) {
        mode = SIF_RPCM_NOWAIT;
        semid = _fs_semid;
    }
    if (sceSifCallRpc(&client, 5, mode, &_send_data, sizeof(*args), &reply, 4,
                      _sceFsIntrSigSema, (void *)semid) < 0) {
        _sceFsSigSema();
        return -1;
    }
    if (f->flags & FS_NOWAIT) return 0;
    result = FS_REPLY;
    _sceFsSigSema();
    return result;
}
