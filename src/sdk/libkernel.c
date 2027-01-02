/* Independent reconstruction from SLUS_201.51, 0x00328310..0x003297DF.
 * topThread identifies the archive as libkernl.a at 0x3F5AF8. */
#include <types.h>
#include <ee_mmio.h>
#include <ee_sync.h>
#include <ee_interrupt.h>
#include <ee_syscall.h>

typedef struct {
    int count;
    int maxCount;
    int initCount;
    int waitThreads;
    int attributes;
    int option;
} KernelSema;

typedef struct {
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gp;
    int priority;
    int other[6];
} KernelThread;

typedef struct {
    u8 operation;
    u8 id;
} ThreadCommand;

typedef struct {
    int read;
    int write;
    ThreadCommand commands[512];
} ThreadQueue;

typedef struct {
    int capacity;
    volatile int count;
    u8 *read;
    u8 *write;
    u8 buffer[256];
} TtyQueue;

typedef struct {
    u16 length;
    u16 reserved;
    u16 protocol;
    char source;
    char target;
    u32 stream;
    char text[308];
} TtyPacket;

typedef struct {
    volatile int handle;
    volatile int writeLength;
    volatile int readLength;
    volatile int busy;
    char *writePtr;
    char *readPtr;
    TtyQueue *queue;
    u8 unknown1C[0x14];
} TtyInfo;

typedef struct {
    u32 device;
    u32 mode;
    u8 unknown08[0x40];
    u64 unknown48;
} KernelStat;

typedef struct {
    u32 size;
    int unknown04;
    int unknown08;
} MemoryInfo;

/* Address only. The loader at 0x100034/0x100048 and InitThread at
 * 0x328D7C/0x328D88 form the same 0x003FE070 global pointer. */
extern char _gp[];
extern int *__errno(void);
extern void Exit(int status);
extern void print(const char *text);
extern int sceTtyInit(void);
extern int sceTtyRead(char *dst, int size);
extern int sceTtyWrite(const char *src, int size);
extern void sceTtyHandler(int event, int value, void *info);
extern void kprintf(const char *fmt, ...);
extern int WaitSema(int sema);
extern int iSignalSema(int sema);
extern int CreateSema(KernelSema *sem);
extern int DeleteSema(int sema);
extern int CreateThread(KernelThread *thread);
extern int StartThread(int thread, void *arg);
extern int ChangeThreadPriority(int thread, int priority);
extern int GetThreadId(void);
extern int WakeupThread(int thread);
extern int _iWakeupThread(int thread);
extern int _iSuspendThread(int thread);
extern int SuspendThread(int thread);
extern int RotateThreadReadyQueue(int priority);
extern int Deci2Call(int operation, void *args);
extern void FlushCache(int mode);
extern void serialPutchar(int c);
extern void *EndOfHeap(void);

static int ttyInitialized = 0;
/* 0x3DBBE4 holds the first address after .bss (0x3FC900 + 0x269144).
 * The map identifies the original sbrk local as heap_ptr.30. */
static u8 *heap = (u8 *)0x00665A44;
int topId = 0;
static int count = 0;
void (*_putchar)(int) = serialPutchar;

/* 0x661B30..0x6627BF. topSema at 0x661F30 precedes the thread queue
 * (InitThread 0x328DCC) and the adjacent Deci2 and TTY work areas. */
static u8 topStack[1024] __attribute__((aligned(16)));
static int topSema;
static ThreadQueue threadQueue __attribute__((aligned(8)));
static u8 deci2Work[64];
static TtyQueue inputQueue;
static TtyInfo tty;
static TtyPacket outgoing;
static TtyPacket incoming;
static char outputBuffer[128];

static inline int suspendInterrupts(void) {
    int enabled = ee_read_status();

    enabled &= 0x10000;
    if (enabled) {
        do {
            ee_disable_interrupts();
            ee_sync_p();
        } while (ee_read_status() & 0x10000);
    }
    return enabled;
}

void sceResetttyinit(void) {
    ttyInitialized = 0;
    sceTtyInit();
}

/* 0x00328320 clears INTC_STAT bit 2 before and after polling.
 * The final acknowledge uses v0 and a signed offset from 0x10010000
 * in at, with the store in the return delay slot at 0x0032835C. */
void VSync(void) {
    vu32 *status = (vu32 *)0x1000F000;

    *status = 4;
    while (!(*status & 4)) {
    }
    {
        register int acknowledge __asm__("$2") = 4;
        register int base __asm__("$1") = 0x10010000;

        *(u32 *)(base - 0x1000) = acknowledge;
    }
}

extern void SetVSyncFlag(u32 *ready, u64 *value);

/* At 0x00328360, SetVSyncFlag receives the flag at sp and a saved
 * 64-bit result at sp+8. INTC_STAT bit 2 or the kernel flag ends the wait. */
long VSync2(void) {
    vu32 *status = (vu32 *)0x1000F000;
    volatile u32 ready;
    volatile u64 value;

    SetVSyncFlag((u32 *)&ready, (u64 *)&value);
    ready = 0;
    *status = 4;
    while (!(*status & 4) && !ready) {
    }
    ((qword_uni *)status)->u_u32[0] = 4;
    return value;
}

int write(int fd, const char *src, int size) {
    if (fd == 1 || fd == 2) {
        if (!ttyInitialized) {
            if (!sceTtyInit()) {
                return -1;
            }
            ttyInitialized = 1;
        }
        return sceTtyWrite(src, size);
    }
    return -1;
}

int read(int fd, char *dst, int size) {
    if (fd == 0) {
        if (!ttyInitialized) {
            if (!sceTtyInit()) {
                return -1;
            }
            ttyInitialized = 1;
        }
        return sceTtyRead(dst, size);
    }
    return -1;
}

int open(const char *path, int flags, int mode) {
    *__errno() = 5;
    return -1;
}

int close(int fd) {
    return -1;
}

int ioctl(int fd, int cmd, void *arg) {
    return -1;
}

int lseek(int fd, int offset, int whence) {
    return -1;
}

void *sbrk(int increment) {
    int enabled = suspendInterrupts();
    u8 *next = heap + increment;
    u8 *old;

    if (next > (u8 *)EndOfHeap()) {
        *__errno() = 12;
        if (enabled) {
            ee_enable_interrupts();
        }
        return (void *)-1;
    }
    old = heap;
    heap = next;
    if (enabled) {
        ee_enable_interrupts();
    }
    return old;
}

int isatty(int fd) {
    return 1;
}

int fstat(int fd, KernelStat *info) {
    info->mode = 0x2000;
    info->unknown48 = 0;
    return 0;
}

int getpid(void) {
    return 1;
}

int kill(int pid, int signal) {
    if (pid == 1) {
        Exit(signal);
    }
    return 0;
}

int func_003285F8(void) {
    *__errno() = 5;
    return -1;
}

int stat(const char *path, KernelStat *info) {
    *__errno() = 5;
    return -1;
}

void putnum(u32 value) {
    char buffer[9];
    char *out = buffer;
    int i;

    for (i = 7; i >= 0; i--) {
        int nibble = (value >> (i * 4)) & 15;
        if (nibble < 10) {
            nibble += '0';
        } else {
            nibble += 'a' - 10;
        }
        *out++ = nibble;
    }
    *out = 0;
    print(buffer);
}

void get_mem_info(MemoryInfo *info) {
    info->size = 0x200000;
    info->unknown04 = 0;
    info->unknown08 = 0;
}
extern void _sceSDC(void *start, void *end);
extern void _sceIDC(void *start, void *end);

void SyncDCache(void *start, void *end) {
    int enabled = suspendInterrupts();

    _sceSDC((void *)((u32)start & ~63), (void *)((u32)end & ~63));
    if (enabled) {
        ee_enable_interrupts();
    }
}

void iSyncDCache(void *start, void *end) {
    _sceSDC((void *)((u32)start & ~63), (void *)((u32)end & ~63));
}

void InvalidDCache(void *start, void *end) {
    int enabled = suspendInterrupts();

    _sceIDC((void *)((u32)start & ~63), (void *)((u32)end & ~63));
    if (enabled) {
        ee_enable_interrupts();
    }
}

void iInvalidDCache(void *start, void *end) {
    _sceIDC((void *)((u32)start & ~63), (void *)((u32)end & ~63));
}

extern int _DisableIntc(int channel);
extern int _EnableIntc(int channel);
extern int _DisableDmac(int channel);
extern int _EnableDmac(int channel);
extern int _SetAlarm(unsigned short delay, void (*handler)(int, int, int), int arg);
extern int _ReleaseAlarm(int alarm);
extern int _iEnableIntc(int channel);
extern int _iDisableIntc(int channel);
extern int _iEnableDmac(int channel);
extern int _iDisableDmac(int channel);
extern int _iSetAlarm(unsigned short delay, void (*handler)(int, int, int), int arg);
extern int _iReleaseAlarm(int alarm);

int DisableIntc(int channel) {
    int enabled = suspendInterrupts();
    int result = _DisableIntc(channel);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int EnableIntc(int channel) {
    int enabled = suspendInterrupts();
    int result = _EnableIntc(channel);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int DisableDmac(int channel) {
    int enabled = suspendInterrupts();
    int result = _DisableDmac(channel);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int EnableDmac(int channel) {
    int enabled = suspendInterrupts();
    int result = _EnableDmac(channel);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int SetAlarm(unsigned short delay, void (*handler)(int, int, int), int arg) {
    int enabled = suspendInterrupts();
    int result = _SetAlarm(delay, handler, arg);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int ReleaseAlarm(int alarm) {
    int enabled = suspendInterrupts();
    int result = _ReleaseAlarm(alarm);

    ee_sync();
    if (enabled) {
        ee_enable_interrupts();
    }
    return result;
}

int iEnableIntc(int channel) {
    int result = _iEnableIntc(channel);

    ee_sync();
    return result;
}

int iDisableIntc(int channel) {
    int result = _iDisableIntc(channel);

    ee_sync();
    return result;
}

int iEnableDmac(int channel) {
    int result = _iEnableDmac(channel);

    ee_sync();
    return result;
}

int iDisableDmac(int channel) {
    int result = _iDisableDmac(channel);

    ee_sync();
    return result;
}

int iSetAlarm(unsigned short delay, void (*handler)(int, int, int), int arg) {
    int result = _iSetAlarm(delay, handler, arg);

    ee_sync();
    return result;
}

int iReleaseAlarm(int alarm) {
    int result = _iReleaseAlarm(alarm);

    ee_sync();
    return result;
}

void topThread(void *arg) {
    ThreadQueue *queue = arg;
    int index;

    for (;;) {
        WaitSema(topSema);
        index = queue->read & 511;
        queue->read = index + 1;
        switch (queue->commands[index].operation) {
        case 0:
            WakeupThread(queue->commands[index].id);
            break;
        case 1:
            RotateThreadReadyQueue(queue->commands[index].id);
            break;
        case 2:
            SuspendThread(queue->commands[index].id);
            break;
        default:
            kprintf("## internel error in libkernl.a!\n");
            break;
        }
    }
}

int InitThread(void) {
    KernelThread thread;
    KernelSema sem;

    if (topId > 0) {
        return -1;
    }
    sem.maxCount = 255;
    sem.initCount = 0;
    topSema = CreateSema(&sem);
    if (topSema < 0) {
        return -1;
    }
    thread.entry = topThread;
    thread.stack = topStack;
    thread.stackSize = sizeof(topStack);
    thread.gp = _gp;
    thread.priority = 0;
    topId = CreateThread(&thread);
    if (topId < 0) {
        DeleteSema(topSema);
        return -1;
    }
    threadQueue.read = 0;
    threadQueue.write = 0;
    StartThread(topId, &threadQueue);
    ChangeThreadPriority(GetThreadId(), 1);
    return topId;
}

/* Service -47 returns the current thread in interrupt context at
 * 0x328E20 and 0x328F38. A request affecting that same thread goes
 * to topThread through the two-byte command ring. */
int iWakeupThread(int thread) {
    int current = ee_interrupted_thread_id();
    int index;

    if (current != thread) {
        return _iWakeupThread(thread);
    }
    if ((u32)current >= 256 || !topId) {
        return -1;
    }
    index = threadQueue.write & 511;
    threadQueue.write = index + 1;
    threadQueue.commands[index].operation = 0;
    threadQueue.commands[index].id = current;
    iSignalSema(topSema);
    return current;
}

int iRotateThreadReadyQueue(int priority) {
    int index;

    if ((u32)priority >= 128 || !topId) {
        return -1;
    }
    index = threadQueue.write & 511;
    threadQueue.write = index + 1;
    threadQueue.commands[index].operation = 1;
    threadQueue.commands[index].id = priority;
    iSignalSema(topSema);
    return priority;
}

int iSuspendThread(int thread) {
    int current = ee_interrupted_thread_id();
    int index;

    if (current != thread) {
        return _iSuspendThread(thread);
    }
    if ((u32)current >= 256 || !topId) {
        return -1;
    }
    index = threadQueue.write & 511;
    threadQueue.write = index + 1;
    threadQueue.commands[index].operation = 2;
    threadQueue.commands[index].id = current;
    iSignalSema(topSema);
    return current;
}

int sceDeci2Open(u16 protocol, void *arg, void (*handler)(int, int, void *)) {
    u32 args[4];

    args[0] = protocol;
    args[1] = (u32)arg;
    args[2] = (u32)handler;
    args[3] = (u32)deci2Work | 0x20000000;
    return Deci2Call(1, args);
}

int sceDeci2Close(int handle) {
    u32 args[1];

    args[0] = handle;
    return Deci2Call(2, args);
}

int sceDeci2ReqSend(int handle, char target) {
    u32 args[2];

    args[0] = handle;
    args[1] = target;
    return Deci2Call(3, args);
}

int sceDeci2Poll(int handle) {
    u32 args[1];

    args[0] = handle;
    return Deci2Call(4, args);
}

int sceDeci2ExRecv(int handle, void *data, u16 size) {
    u32 args[3];

    args[0] = handle;
    args[1] = (u32)data;
    args[2] = size;
    return Deci2Call(-5, args);
}

int sceDeci2ExSend(int handle, void *data, u16 size) {
    u32 args[3];

    args[0] = handle;
    args[1] = (u32)data;
    args[2] = size;
    return Deci2Call(-6, args);
}

int sceDeci2ExReqSend(int handle, char target) {
    u32 args[2];

    args[0] = handle;
    args[1] = target;
    return Deci2Call(-7, args);
}

int sceDeci2ExLock(int handle) {
    u32 args[1];

    args[0] = handle;
    return Deci2Call(-8, args);
}

int sceDeci2ExUnLock(int handle) {
    u32 args[1];

    args[0] = handle;
    return Deci2Call(-9, args);
}

int kputs(const char *text) {
    u32 args[1];

    args[0] = (u32)text;
    return Deci2Call(16, args);
}

TtyQueue *QueueInit(int size) {
    TtyQueue *queue = &inputQueue;

    queue->capacity = size;
    queue->count = 0;
    queue->write = queue->buffer;
    queue->read = queue->buffer;
    return queue;
}

void QueuePeekWriteDone(TtyQueue *queue) {
    queue->count++;
    if (++queue->write == queue->buffer + queue->capacity) {
        queue->write = queue->buffer;
    }
}

void QueuePeekReadDone(TtyQueue *queue) {
    queue->count--;
    if (++queue->read == queue->buffer + queue->capacity) {
        queue->read = queue->buffer;
    }
}

/* The Deci2 callback passed at 0x32962C shares one 0x40-byte frame.
 * 0x3292D0 tests the receive result set at 0x3292CC. All event paths
 * return through the same JR at 0x3293D4. */
void sceTtyHandler(int event, int value, void *info) {
    TtyInfo *ti = info;
    TtyPacket *packet;
    int result;

    switch (event) {
    case 1:
    case 2:
        if (value) {
            if (ti->readLength + value > sizeof(TtyPacket)) {
                kprintf("TTY: packet size larger than expect\n");
            }
            result = sceDeci2ExRecv(ti->handle, ti->readPtr + ti->readLength, value);
            if (result < 0) {
                kprintf("TTY: receive error");
            }
            ti->readLength += result;
        } else {
            packet = (TtyPacket *)ti->readPtr;
            for (result = 12; result < packet->length; result++) {
                *ti->queue->write = ti->readPtr[result];
                QueuePeekWriteDone(ti->queue);
            }
            ti->readLength = 0;
        }
        break;
    case 3: {
        int sent = sceDeci2ExSend(ti->handle, ti->writePtr, ti->writeLength);

        if (sent < 0) {
            kprintf("TTY: send err %d\n", sent);
            ti->busy = 0;
        } else {
            ti->writePtr += sent;
            ti->writeLength -= sent;
        }
        break;
    }
    case 4:
        if (ti->writeLength) {
            kprintf("TTY: err ti->wlen=%08x\n", ti->writeLength);
        }
        ti->busy = 0;
        break;
    }
}

int sceTtyWrite(const char *src, int size) {
    TtyInfo *ti;
    TtyPacket *packet;
    char *out;
    int length = 0;
    int consumed = 0;

    if (tty.busy) {
        return -1;
    }
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    packet = (TtyPacket *)((u32)&outgoing | 0x20000000);
    tty.writePtr = (char *)packet;
    tty.busy = 1;
    out = packet->text;
    while (size--) {
        if (*src == '\n') {
            *out++ = '\r';
            if (++length >= 256) {
                break;
            }
        }
        *out++ = *src++;
        consumed++;
        if (++length >= 256) {
            break;
        }
    }
    ti = &tty;
    ti->writeLength = length + 12;
    packet->length = ti->writeLength;
    if (sceDeci2ReqSend(tty.handle, packet->target) < 0) {
        tty.busy = 0;
        ee_enable_interrupts();
        return -1;
    }
    goto wait;
    do {
        sceDeci2Poll(tty.handle);
    wait:
        ;
    } while (ti->busy);
    ee_enable_interrupts();
    return consumed;
}

int sceTtyRead(char *dst, int size) {
    int i;

    for (i = 0; i < size; i++) {
        while (!tty.queue->count) {
        }
        dst[i] = *tty.queue->read;
        QueuePeekReadDone(tty.queue);
        if (dst[i] == '\n' || dst[i] == '\r') {
            return i + 1;
        }
    }
    return i;
}

int sceTtyInit(void) {
    TtyPacket *packet;

    FlushCache(0);
    tty.handle = sceDeci2Open(0x210, &tty, sceTtyHandler);
    if (tty.handle < 0) {
        return 0;
    }
    tty.busy = 0;
    tty.writeLength = 0;
    tty.readLength = 0;
    tty.readPtr = (char *)((u32)&incoming | 0x20000000);
    tty.writePtr = (char *)((u32)&outgoing | 0x20000000);
    packet = (TtyPacket *)tty.writePtr;
    packet->protocol = 0x210;
    packet->source = 'E';
    packet->target = 'H';
    packet->reserved = 0;
    packet->stream = 0;
    tty.queue = QueueInit(256);
    return 1;
}

/* 0x003296C0 polls SIO_ISR until the transmit FIFO has room. */
int kputchar(int c) {
    while (*(vu32 *)0x1000F130 & 0x8000) {
    }
    *ee_sio_txfifo() = c;
    return c;
}

void deci2Putchar(int c) {
    if (count >= 126) {
        count = 0;
        outputBuffer[127] = 0;
        kputs(outputBuffer);
    }
    if (c == '\n') {
        outputBuffer[count] = c;
        outputBuffer[count + 1] = 0;
        count = 0;
        kputs(outputBuffer);
    } else {
        outputBuffer[count++] = c;
    }
}

void serialPutchar(int c) {
    if (c == '\n') {
        kputchar('\r');
        kputchar('\n');
        return;
    }
    kputchar(c);
}
