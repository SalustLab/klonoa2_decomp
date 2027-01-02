/* Independent reconstruction from SLUS_201.51, 0x0032A860..0x0032B787.
 * RPC requests are 64-byte commands, with the allocator flag at +0x10
 * and the request number at +0x18. Client serve is at +0x24. */
#include <types.h>
#include <sifrpc.h>
#include <sif.h>
#include <ee_interrupt.h>

typedef struct RpcPacket RpcPacket;
typedef struct RpcClient RpcClient;
typedef struct RpcQueue RpcQueue;
typedef struct RpcServer RpcServer;

/* Layout recovered from sceSifBindRpc, sceSifCallRpc and _request_end.
 * sceSifClientData in sifrpc.h exposes these as opaque words to callers. */
typedef struct {
    RpcPacket *packet;
    u32 request;
    int semaphore;
    int unused;
} RpcHeader;

struct RpcClient {
    RpcHeader rpc;
    u32 command;
    void *buffer;
    void *callbackBuffer;
    void (*done)(void *);
    void *argument;
    RpcServer *serve;
};

struct RpcPacket {
    u32 commandHeader[4];
    u32 flags;
    RpcPacket *origin;
    u32 request;
    RpcClient *client;
    union {
        struct {
            u32 command;
            RpcServer *server;
            void *buffer;
            void *callbackBuffer;
        } response;
        struct {
            u32 function;
            int sendSize;
            void *recv;
            int recvSize;
            int reply;
            RpcServer *server;
        } call;
        struct {
            void *source;
            void *destination;
            int size;
        } copy;
        u32 service;
    } body;
    u32 unused[2];
};

struct RpcServer {
    u32 service;
    void *(*handler)(u32, void *, int);
    void *buffer;
    int sendSize;
    void *callback;
    void *callbackBuffer;
    int unused;
    RpcClient *client;
    RpcPacket *origin;
    u32 function;
    void *recv;
    int recvSize;
    int reply;
    u32 flags;
    RpcServer *next;
    RpcServer *requestNext;
    RpcQueue *queue;
};

struct RpcQueue {
    int thread;
    int active;
    RpcServer *servers;
    RpcServer *first;
    RpcServer *last;
    RpcQueue *next;
};

typedef struct {
    u32 requestCount;
    RpcPacket *requests;
    int requestLimit;
    u32 unused[2];
    RpcPacket *replies;
    int replyLimit;
    RpcPacket *direct;
    int directLimit;
    int replyIndex;
    RpcQueue *queues;
} RpcState;

typedef struct {
    int count;
    int maxCount;
    int initCount;
    int waitThreads;
    int attributes;
    int option;
} RpcSema;

extern int CreateSema(RpcSema *sema);
extern int DeleteSema(int sema);
extern int WaitSema(int sema);
extern int iSignalSema(int sema);
extern int iWakeupThread(int thread);
extern int SleepThread(void);
extern void sceSifExitCmd(void);
extern void sceSifWriteBackDCache(void *ptr, int size);
extern u32 sceSifSendCmd(u32 command, void *packet, int packetSize, void *src, void *dst, int size);
extern u32 func_0032A650(u32 command, void *packet, int packetSize, void *src, void *dst, int size);

int _sceSifInitCheck = 0;
/* 0x664240 is passed to the allocator at 0x32ACD4 and 0x32AF1C.
 * Its queues field at +0x28 is traversed by _search_svdata. */
static RpcState _data_table;

void sceSifExitRpc(void) {
    sceSifExitCmd();
    _sceSifInitCheck = 0;
}

RpcPacket *_sceRpcGetPacket(RpcState *state) {
    RpcPacket *packets = state->requests;
    int limit = state->requestLimit;
    int i;
    RpcPacket *p;

    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    for (i = 0, p = packets; i < limit; i++, p++) {
        if (!(p->flags & 1)) {
            u32 num;

            p->flags = (i << 16) | 5;
            state->requestCount++;
            if (state->requestCount == 1) {
                num = state->requestCount++;
            } else {
                num = state->requestCount;
            }
            p->request = num;
            p->origin = p;
            ee_enable_interrupts();
            return p;
        }
    }
    ee_enable_interrupts();
    return 0;
}

void _sceRpcFreePacket(RpcPacket *packet) {
    packet->flags &= ~1;
    packet->request = 0;
}

RpcPacket *_sceRpcGetFPacket(RpcState *state) {
    state->replyIndex %= state->replyLimit;
    return state->replies + state->replyIndex++;
}

RpcPacket *_sceRpcGetFPacket2(RpcState *state, int index) {
    if (index < 0 || index >= state->directLimit) {
        return _sceRpcGetFPacket(state);
    }
    return state->direct + index;
}

void _request_end(RpcPacket *packet, RpcState *state) {
    RpcClient *client;

    switch (packet->body.response.command) {
    case 0x8000000A:
        client = packet->client;
        if (client->done) {
            client->done(client->argument);
        }
        break;
    case 0x80000009:
        client = packet->client;
        client->serve = packet->body.response.server;
        client->buffer = packet->body.response.buffer;
        client->callbackBuffer = packet->body.response.callbackBuffer;
        break;
    case 0x8000000C:
        break;
    }
    client = packet->client;
    if (client->rpc.semaphore >= 0) {
        iSignalSema(client->rpc.semaphore);
    }
    _sceRpcFreePacket(client->rpc.packet);
    client->rpc.packet = 0;
}

void func_0032AC38(RpcPacket *packet, RpcState *state) {
    RpcPacket *reply = _sceRpcGetFPacket(state);

    reply->origin = packet->origin;
    reply->client = packet->client;
    reply->body.response.command = 0x8000000C;
    func_0032A650(0x80000008, reply, sizeof(*reply),
                  packet->body.copy.source, packet->body.copy.destination, packet->body.copy.size);
}

int sceSifGetOtherData(RpcClient *request, void *source, void *destination, int size, u32 mode) {
    RpcSema sem;
    RpcPacket *packet = _sceRpcGetPacket(&_data_table);

    if (!packet) {
        return -1;
    }
    request->rpc.packet = packet;
    request->rpc.request = packet->request;
    packet->body.copy.source = source;
    packet->body.copy.destination = destination;
    packet->body.copy.size = size;
    packet->origin = packet;
    packet->client = request;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sem.maxCount = 1;
        sem.initCount = 0;
        request->rpc.semaphore = CreateSema(&sem);
        if (request->rpc.semaphore < 0) {
            _sceRpcFreePacket(packet);
            return -3;
        }
        if (!sceSifSendCmd(0x8000000C, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            DeleteSema(request->rpc.semaphore);
            return -2;
        }
        WaitSema(request->rpc.semaphore);
        DeleteSema(request->rpc.semaphore);
    } else {
        request->rpc.semaphore = -1;
        if (!sceSifSendCmd(0x8000000C, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            return -2;
        }
    }
    return 0;
}

RpcServer *_search_svdata(u32 service, RpcState *state) {
    RpcQueue *q;
    RpcServer *server;

    for (q = state->queues; q; q = q->next) {
        for (server = q->servers; server; server = server->next) {
            if (server->service == service) {
                return server;
            }
        }
    }
    return 0;
}

void _request_bind(RpcPacket *packet, RpcState *state) {
    RpcPacket *reply = _sceRpcGetFPacket(state);
    RpcServer *server;

    reply->origin = packet->origin;
    reply->client = packet->client;
    reply->body.response.command = 0x80000009;
    server = _search_svdata(packet->body.service, state);
    if (!server) {
        reply->body.response.server = 0;
        reply->body.response.buffer = 0;
        reply->body.response.callbackBuffer = 0;
    } else {
        reply->body.response.server = server;
        reply->body.response.buffer = server->buffer;
        reply->body.response.callbackBuffer = server->callbackBuffer;
    }
    func_0032A650(0x80000008, reply, sizeof(*reply), 0, 0, 0);
}

int sceSifBindRpc(sceSifClientData *client, u32 service, u32 mode) {
    RpcSema sem;
    RpcClient *request = (RpcClient *)client;
    RpcPacket *packet;

    request->command = 0;
    request->serve = 0;
    packet = _sceRpcGetPacket(&_data_table);
    if (!packet) {
        return -1;
    }
    request->rpc.packet = packet;
    request->rpc.request = packet->request;
    packet->body.service = service;
    packet->origin = packet;
    packet->client = request;
    if (!(mode & SIF_RPCM_NOWAIT)) {
        sem.maxCount = 1;
        sem.initCount = 0;
        request->rpc.semaphore = CreateSema(&sem);
        if (request->rpc.semaphore < 0) {
            _sceRpcFreePacket(packet);
            return -3;
        }
        if (!sceSifSendCmd(0x80000009, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            DeleteSema(request->rpc.semaphore);
            return -2;
        }
        WaitSema(request->rpc.semaphore);
        DeleteSema(request->rpc.semaphore);
    } else {
        request->rpc.semaphore = -1;
        if (!sceSifSendCmd(0x80000009, packet, sizeof(*packet), 0, 0, 0)) {
            _sceRpcFreePacket(packet);
            return -2;
        }
    }
    return 0;
}

void func_0032B030(volatile RpcPacket *packet, RpcState *state) {
    RpcServer *server = packet->body.call.server;
    RpcQueue *q = server->queue;

    if (!q->first) {
        q->first = server;
    } else {
        q->last->requestNext = server;
    }
    /* 0x32B050 publishes the new tail before copying request fields. */
    *(RpcServer *volatile *)&q->last = server;
    server->origin = packet->origin;
    server->client = packet->client;
    server->function = packet->body.call.function;
    server->sendSize = packet->body.call.sendSize;
    server->recv = packet->body.call.recv;
    server->recvSize = packet->body.call.recvSize;
    server->reply = packet->body.call.reply;
    server->flags = packet->flags;
    if (q->thread >= 0 && !q->active) {
        iWakeupThread(q->thread);
    }
}

int sceSifCallRpc(sceSifClientData *client, u32 function, u32 mode, void *send, int sendSize,
                  void *recv, int recvSize, void (*done)(void *), void *arg) {
    RpcSema sem;
    RpcClient *request = (RpcClient *)client;
    RpcPacket *packet = _sceRpcGetPacket(&_data_table);

    if (!packet) {
        return -1;
    }
    request->argument = arg;
    request->rpc.packet = packet;
    request->rpc.request = packet->request;
    request->done = done;
    packet->body.call.function = function;
    packet->body.call.sendSize = sendSize;
    packet->body.call.recv = recv;
    packet->body.call.recvSize = recvSize;
    packet->origin = packet;
    packet->client = request;
    packet->body.call.server = request->serve;
    if (!(mode & 2)) {
        if (send == recv) {
            sceSifWriteBackDCache(send, sendSize < recvSize ? recvSize : sendSize);
        } else {
            if (sendSize > 0) {
                sceSifWriteBackDCache(send, sendSize);
            }
            if (recvSize > 0) {
                sceSifWriteBackDCache(recv, recvSize);
            }
        }
    }
    if (mode & SIF_RPCM_NOWAIT) {
        if (!done) {
            packet->body.call.reply = 0;
        } else {
            packet->body.call.reply = 1;
        }
        request->rpc.semaphore = -1;
        if (!sceSifSendCmd(0x8000000A, packet, sizeof(*packet), send, request->buffer, sendSize)) {
            _sceRpcFreePacket(packet);
            return -2;
        }
    } else {
        sem.maxCount = 1;
        sem.initCount = 0;
        request->rpc.semaphore = CreateSema(&sem);
        if (request->rpc.semaphore < 0) {
            _sceRpcFreePacket(packet);
            return -3;
        }
        packet->body.call.reply = 1;
        if (!sceSifSendCmd(0x8000000A, packet, sizeof(*packet), send, request->buffer, sendSize)) {
            DeleteSema(request->rpc.semaphore);
            _sceRpcFreePacket(packet);
            return -2;
        }
        WaitSema(request->rpc.semaphore);
        DeleteSema(request->rpc.semaphore);
    }
    return 0;
}

int sceSifCheckStatRpc(sceSifRpcData *data) {
    RpcHeader *header = (RpcHeader *)data;
    RpcPacket *packet = header->packet;

    if (!packet || header->request != packet->request || !(packet->flags & 1)) {
        return 0;
    }
    return 1;
}

RpcServer *sceSifGetNextRequest(RpcQueue *q) {
    RpcServer *server = q->first;

    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    if (!server) {
        q->active = 0;
    } else {
        q->active = 1;
        q->first = server->requestNext;
    }
    ee_enable_interrupts();
    return server;
}

static inline void initReply(RpcPacket *reply, RpcClient *client) {
    reply->body.response.command = 0x8000000A;
    reply->client = client;
}

/* At 0x32B5FC, bit 2 selects a direct packet using the high halfword
 * as its index. The flags were captured before interrupts were disabled. */
static inline int useDirect(const u32 *flags) {
    return *flags & 4;
}

void sceSifExecRequest(RpcServer *server) {
    sceSifDmaData transfer[2];
    void *result;
    int length = 0;
    RpcPacket *reply;
    u32 flags;
    int count;
    int i;
    u32 id;

    result = server->handler(server->function, server->buffer, server->sendSize);
    if (result) {
        length = server->recvSize;
    }
    if (server->sendSize > 0) {
        sceSifWriteBackDCache(server->buffer, server->sendSize);
    }
    if (length > 0) {
        sceSifWriteBackDCache(result, length);
    }
    flags = server->flags;
    do {
        ee_disable_interrupts();
        ee_sync_p();
    } while (ee_read_status() & 0x10000);
    if (useDirect(&flags)) {
        reply = _sceRpcGetFPacket2(&_data_table, flags >> 16);
    } else {
        reply = _sceRpcGetFPacket(&_data_table);
    }
    ee_enable_interrupts();
    initReply(reply, server->client);
    if (server->reply) {
        while (!sceSifSendCmd(0x80000008, reply, sizeof(*reply), result, server->recv, length)) {
        }
    } else {
        reply->request = 0;
        count = 0;
        reply->flags = 0;
        if (length > 0) {
            transfer[count].data = (u32)result;
            transfer[count].addr = (u32)server->recv;
            transfer[count].size = length;
            transfer[count].mode = 0;
            count++;
        }
        transfer[count].data = (u32)reply;
        transfer[count].addr = (u32)server->origin;
        transfer[count].size = sizeof(*reply);
        transfer[count].mode = 0;
        count++;
        do {
            id = sceSifSetDma(transfer, count);
            if (!id) {
                for (i = 0x100000; i != -1; i--) {
                }
            }
        } while (!id);
    }
}

void sceSifRpcLoop(RpcQueue *q) {
    RpcServer *server;

    for (;;) {
        while ((server = sceSifGetNextRequest(q)) != 0) {
            sceSifExecRequest(server);
        }
        SleepThread();
    }
}
