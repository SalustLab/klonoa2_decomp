/* Independent reconstruction from SLUS_201.51, 0x0030DE18..0x0030E037.
 * The streaming diagnostic at 0x3F45C0 and the table at 0x3F45F0
 * begin a separate 16-byte-aligned constant section. */
#include <types.h>
#include <stdio.h>

typedef void (*InterruptHandler)(void);
typedef void (*TransferHandler)(int, void *);

typedef struct {
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gp;
    int priority;
    int unknown18[2];
    int id;
    int other[3];
} SoundThread;

/* Sizes of the queue and server follow the layouts used by sifrpc.c.
 * The server pointer is sp + 0x20 at 0x30DF34. */
typedef struct {
    int words[6];
} SoundQueue;

typedef struct {
    int words[17];
} SoundRpcServer;

extern int sceSdRemote(int mode, ...);
extern char _gp[];
extern int CreateThread(SoundThread *thread);
extern int StartThread(int id, void *arg);
extern int GetThreadId(void);
extern void sceSifSetRpcQueue(SoundQueue *queue, int thread);
extern void sceSifRegisterRpc(SoundRpcServer *server, u32 service, void *(*handler)(u32, void *, int),
                             void *buffer, void *callback, void *cbBuffer, SoundQueue *queue);
extern void sceSifRpcLoop(SoundQueue *queue);
extern void func_0030DEF0(void *);
extern void *func_0030DF58(u32 id, void *packet, int size);

/* sceSdRemote stores these callbacks and arguments from 0x30DCB4
 * through 0x30DD48. Events 1..3 and 11..13 dispatch them below. */
InterruptHandler D_3D9740 = 0;
InterruptHandler soundIrq1 = 0;
InterruptHandler soundIrq = 0;
TransferHandler soundTransfer0 = 0;
TransferHandler soundTransfer1 = 0;
TransferHandler soundTransfer = 0;
void *soundArg0 = 0;
void *soundArg1 = 0;
void *soundArgument = 0;

/* CreateThread receives a 0x1000-byte stack at 0x30DE8C..0x30DEA4.
 * The RPC registration passes D_65E400 without a size. The handler
 * reads words at +0 and +4, giving its minimum observed extent. */
static u8 D_65D300[0x1000] __attribute__((aligned(64)));
extern u32 D_65E400[2];

int func_0030DE18(int priority) {
    SoundThread thread;

    D_3D9740 = 0;
    soundIrq1 = 0;
    soundIrq = 0;
    soundTransfer0 = 0;
    soundTransfer1 = 0;
    soundTransfer = 0;
    soundArg0 = 0;
    soundArg1 = 0;
    soundArgument = 0;
    sceSdRemote(1, 0xE620);
    thread.entry = func_0030DEF0;
    thread.stack = D_65D300;
    thread.stackSize = 0x1000;
    thread.priority = priority;
    thread.gp = _gp;
    thread.id = CreateThread(&thread);
    if (StartThread(thread.id, 0) < 0) {
        printf("Can't start thread for streaming.\n");
        return -1;
    }
    return thread.id;
}

void func_0030DEF0(void *arg) {
    SoundQueue queue;
    SoundRpcServer server;

    sceSifInitRpc(0);
    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, 0x80000704, func_0030DF58, D_65E400, 0, 0, &queue);
    sceSifRpcLoop(&queue);
}

void *func_0030DF58(u32 id, void *packet, int size) {
    u32 *words = packet;

    switch (words[0]) {
    case 1:
        if (D_3D9740) {
            D_3D9740();
        }
        break;
    case 2:
        if (soundIrq1) {
            soundIrq1();
        }
        break;
    case 3:
        if (soundIrq) {
            soundIrq();
        }
        break;
    case 11:
        if (soundTransfer0) {
            soundTransfer0(0, soundArg0);
        }
        break;
    case 12:
        if (soundTransfer1) {
            soundTransfer1(1, soundArg1);
        }
        break;
    case 13:
        if (soundTransfer) {
            soundTransfer(words[1], soundArgument);
        }
        break;
    }
    return 0;
}
