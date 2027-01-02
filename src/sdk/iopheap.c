/* Independent reconstruction from SLUS_201.51, 0x0032C4A0..0x0032C6FF.
 * sceSifInitIopHeap at 0x32C4DC binds a client at 0x665100.
 * Its 4-byte reply and requests begin on successive 64-byte boundaries. */
#include <types.h>
#include <sifrpc.h>

typedef struct {
    void *destination;
    char path[252];
} IopHeapLoad;

int heapBind = -1;
static sceSifClientData D_665100 __attribute__((aligned(64)));
static int reply __attribute__((aligned(64)));
static int allocationSize __attribute__((aligned(64)));
static void *releaseAddress __attribute__((aligned(64)));
static IopHeapLoad load __attribute__((aligned(64)));

int sceSifInitIopHeap(void) {
    int i;

    for (;;) {
        if (sceSifBindRpc(&D_665100, 0x80000003, 0) < 0) {
            return -1;
        }
        if (D_665100.serve) {
            heapBind = 0;
            break;
        }
        for (i = 0x100000; i != -1; i--) {
        }
    }
    return 0;
}

u8 *sceSifAllocIopHeap(int size) {
    if (heapBind < 0) {
        return 0;
    }
    allocationSize = size;
    if (sceSifCallRpc(&D_665100, 1, 0, &allocationSize, 4, &reply, 4, 0, 0) < 0) {
        return 0;
    }
    return (u8 *)reply;
}

int sceSifFreeIopHeap(void *address) {
    if (heapBind < 0) {
        return 0;
    }
    releaseAddress = address;
    if (sceSifCallRpc(&D_665100, 2, 0, &releaseAddress, 4, &reply, 4, 0, 0) < 0) {
        return -1;
    }
    return reply;
}

int sceSifLoadIopHeap(const char *path, void *destination) {
    int i;

    if (heapBind < 0) {
        return 0;
    }
    for (i = 0; i < 252; i++) {
        if (!(load.path[i] = path[i])) {
            break;
        }
    }
    if (i == 252) {
        load.path[251] = 0;
        i = 251;
    }
    load.destination = destination;
    load.path[251] = 0;
    if (sceSifCallRpc(&D_665100, 3, 0, &load, i + 5, &reply, 4, 0, 0) < 0) {
        return -1;
    }
    return reply;
}
