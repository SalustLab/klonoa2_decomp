/* Independent reconstruction from SLUS_201.51, 0x0030E038..0x00310DAF. */
#include <types.h>
#include <libcdvd.h>
#include <ee_cd_publish.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int count;
    int maxCount;
    int initCount;
    int waitThreads;
    int attributes;
    int option;
} CdSema;

extern int iSignalSema(int sema);
extern int SignalSema(int sema);
extern int WaitSema(int sema);
extern int CreateSema(CdSema *sema);
extern int DeleteSema(int sema);
extern int SetAlarm(unsigned short delay, void (*handler)(int, int, int), int arg);
extern void sceSifWriteBackDCache(void *p, int size);
extern int sceCdStream(unsigned int lsn, int count, void *buf, int mode, sceCdRMode *readMode);

typedef struct {
    int headLength;
    int tailLength;
    u8 *head;
    u8 *tail;
    u8 headData[64];
    u8 tailData[64];
} CdReadEdges;

typedef struct {
    u32 lsn;
    int count;
    void *buf;
    int mode;
    sceCdRMode readMode;
} CdStreamRequest;

typedef void (*CdCallback)(int);

/* 0x3D9778..0x3D97D3. sceCdInit resets the bind flags starting at
 * 0x30FAB8. The four-word callback group ends just before the stream mode.
 * The file-scope count at 0x3D97BC corresponds to local c_cnt.84. */
int cdDebug = 0;
int scmd_sema_keep_cmd = 0;
int ncmd_sema_keep_cmd = 0;
int cb_thid = 0;
int ncmd_semid = -1;
int _sceCd_scmd_semid = -1;
int cb_semid = -1;
int c_cb_sem = 0;
int Init_seq = 0;
int _icmd_bind = -1;
int searchFileBind = -1;
int _rd_bind = -1;
int D_3D97A8 = -1;
int _scmd_bind = -1;
int diskReadyBind = -1;
int D_3D97B4 = -1;
int D_3D97B8 = -1;
static int cd_init_count = 0;
int streamActive = 0;
CdCallback sceCdCbfunc = 0;
int sceCdCbfunc_num = 0;
int sceCdCbfunc_number = 0;
sceCdRMode streamMode = {0, 0, 0, 0};

/* N- and S-command clients and the observed minimum extents of their
 * arguments and replies. _sceCdRM requests 24 bytes at 0x65F480.
 * sceCdStream sends the 20-byte block at 0x65FA70. */
extern int D_65E4C0[2];
extern sceSifClientData D_65E740;
extern int D_65EC00;
extern int D_65F480[6];
extern sceSifClientData D_65F8A0;
extern sceSifClientData D_65F8C8;
extern int D_65F990;
extern int D_65F9B0;
extern int D_65F9C0;
extern int D_65FA60;
extern CdStreamRequest D_65FA70;

typedef struct {
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gp;
    int priority;
    int other[6];
} CdThread;

extern char _gp[];
extern int GetThreadId(void);
extern int ReferThreadStatus(int id, CdThread *thread);
extern int CreateThread(CdThread *thread);
extern int StartThread(int id, void *arg);
extern int ChangeThreadPriority(int id, int priority);
extern int PollSema(int sema);
extern void cmd_sem_init(void);
extern void _Cdvd_cbLoop(void *arg);
extern int sceCdSyncS(int mode);

static int my_thid;
static CdThread caller __attribute__((aligned(8)));
static CdThread callbackThread;

/* Calls to PollSema and SignalSema sample the current ID before the
 * call instruction, as in 0x30EC08 and 0x310048. */
static inline int currentCdValue(int *word) {
    return *(volatile int *)word;
}

static inline void publishCdValue(int *word, int value) {
    *(volatile int *)word = value;
}

/* At 0x0030E070..0x0030E080 sceCdDelayThread
 * passes the semaphore created at 0x0030E064 as SetAlarm's callback argument.
 * The callback at 0x0030E038 forwards it to iSignalSema. */
void CB_DelayTh(int arg0, int arg1, int sema) {
    iSignalSema(sema);
}

void sceCdDelayThread(unsigned short delay) {
    CdSema sem;
    int id;

    sem.maxCount = 1;
    sem.initCount = 0;
    sem.option = 0;
    id = CreateSema(&sem);
    SetAlarm(delay, CB_DelayTh, id);
    WaitSema(id);
    DeleteSema(id);
}

CdCallback sceCdCallback(CdCallback func) {
    CdCallback previous;

    if (sceCdSync(1)) {
        return 0;
    }
    previous = sceCdCbfunc;
    sceCdCbfunc = func;
    return previous;
}

/* The IOP completion path samples shared callback state at 0x30E108
 * and 0x30E11C. It always clears the pending command before return. */
void cd_callback(void *arg) {
    publishCdValue(&sceCdCbfunc_num, *(int *)arg);
    publishCdValue(&sceCdCbfunc_number, currentCdValue(&sceCdCbfunc_num));
    if (currentCdValue(&Init_seq) && currentCdValue(&sceCdCbfunc_num) == 11) {
        publishCdValue(&sceCdCbfunc_num, 0);
        publishCdValue(&c_cb_sem, 0);
        return;
    }
    iSignalSema(currentCdValue(&ncmd_semid));
    if (cb_thid && sceCdCbfunc) {
        iSignalSema(currentCdValue(&cb_semid));
    } else {
        publishCdValue(&c_cb_sem, 0);
    }
    publishCdValue(&sceCdCbfunc_num, 0);
}

int sceCdInitEeCB(int priority, void *stack, int size) {
    int created = 1;

    if (!cb_thid) {
        my_thid = GetThreadId();
        ReferThreadStatus(my_thid, &caller);
        callbackThread.stackSize = size;
        callbackThread.gp = _gp;
        callbackThread.entry = _Cdvd_cbLoop;
        callbackThread.stack = stack;
        callbackThread.priority = priority;
        cb_thid = CreateThread(&callbackThread);
        StartThread(cb_thid, 0);
    } else {
        ChangeThreadPriority(cb_thid, priority);
        created = 0;
    }
    return created;
}

void cd_read_intr(void *arg) {
    CdReadEdges *edges = (CdReadEdges *)((u32)arg | 0x20000000);
    u8 *dst;
    int i;

    if (edges->headLength > 0) {
        dst = edges->head;
        for (i = 0; i < edges->headLength; i++) {
            dst[i] = edges->headData[i];
        }
    }
    if (edges->tailLength > 0) {
        dst = edges->tail;
        for (i = 0; i < edges->tailLength; i++) {
            dst[i] = edges->tailData[i];
        }
    }
    cd_callback((void *)&sceCdCbfunc_num);
}

void cdvd_exit(void) {
    if (cb_thid) {
        sceCdCbfunc_num = -1;
        cdPublishBeforeSignal(&cb_semid);
        SignalSema(cb_semid);
    }
    DeleteSema(ncmd_semid);
    DeleteSema(_sceCd_scmd_semid);
    DeleteSema(cb_semid);
}

/* Separate entry after cdvd_exit tail-calls DeleteSema at 0x30E4D0.
 * The following function performs the inverse MSF conversion. */
#define CD_BCD(x) ((((x) / 10) * 16) + ((x) % 10))
u8 *func_0030E4D8(int lba, u8 *msf) {
    int second, minute;

    msf[2] = CD_BCD((lba + 150) % 75);
    second = (lba + 150) / 75;
    msf[1] = CD_BCD(second % 60);
    minute = second / 60;
    msf[0] = CD_BCD(minute);
    return msf;
}
#undef CD_BCD

int func_0030E5A0(const u8 *msf) {
    int minute = (msf[0] >> 4) * 10 + (msf[0] & 15);
    int second = (msf[1] >> 4) * 10 + (msf[1] & 15);
    int frame = (msf[2] >> 4) * 10 + (msf[2] & 15);
    return (minute * 60 + second) * 75 + frame - 150;
}

extern sceSifClientData D_65E520;
extern int D_65E548;

/* The bind retry waits run through zero at 0x30E654 and 0x30E6CC. */
static inline void cdBindDelay(void) {
    int i;

    for (i = 0x100000; i != -1; i--) {
    }
}

int PowerOffCB(void) {
    int retries;

    sceSifInitRpc(0);
    if (_icmd_bind < 0) {
        retries = 0;
        for (;;) {
            if (sceSifBindRpc(&D_65E520, 0x80000596, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err PowerOffCB\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65E520.serve) {
                _icmd_bind = 0;
                break;
            }
            cdBindDelay();
            if (retries++ > 16) {
                return 0;
            }
        }
    }
    D_65E548 = 11;
    if (sceSifCallRpc(&D_65E520, 1, SIF_RPCM_NOWAIT, 0, 0, 0, 0, cd_callback, &D_65E548) < 0) {
        return 0;
    }
    return 1;
}

typedef struct {
    sceCdlFILE file;
    char name[256];
    sceCdlFILE *result;
} CdSearchRequest;

extern CdSearchRequest D_65E5C0;
extern int D_65E700;
extern sceSifClientData D_65E768;

int sceCdSearchFile(sceCdlFILE *file, const char *name) {
    int id;
    int index;
    int result;

    cmd_sem_init();
    id = PollSema(currentCdValue(&ncmd_semid));
    if (ncmd_semid != id) {
        return 0;
    }
    ncmd_sema_keep_cmd = 1;
    ReferThreadStatus(my_thid, &caller);
    if (sceCdSync(1)) {
        SignalSema(currentCdValue(&ncmd_semid));
        return 0;
    }
    sceSifInitRpc(0);
    if (searchFileBind < 0) {
        for (;;) {
            if (sceSifBindRpc(&D_65E768, 0x80000597, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err CdSearchFile\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65E768.serve) {
                searchFileBind = 0;
                break;
            }
            cdBindDelay();
        }
    }
    for (index = 0; index < 256; index++) {
        if (!(D_65E5C0.name[index] = name[index])) {
            break;
        }
    }
    if (index == 256) {
        D_65E5C0.name[255] = 0;
    }
    D_65E5C0.result = &D_65E5C0.file;
    if (cdDebug > 0) {
        printf("ee call cmd search %s\n", D_65E5C0.name);
    }
    sceSifWriteBackDCache(&D_65E5C0, sizeof(D_65E5C0));
    if (sceSifCallRpc(&D_65E768, 0, 0, &D_65E5C0, sizeof(D_65E5C0), &D_65E700, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&ncmd_semid));
        return 0;
    }
    memcpy(file, (void *)((u32)&D_65E5C0 | 0x20000000), sizeof(*file));
    if (cdDebug > 0) {
        printf("search name %s\n", file->p0);
    }
    if (cdDebug > 0) {
        printf("search size %d\n", file->size);
    }
    if (cdDebug > 0) {
        printf("search loc lbn %d\n", file->lsn);
    }
    result = *(int *)((u32)&D_65E700 | 0x20000000);
    SignalSema(currentCdValue(&ncmd_semid));
    return result;
}

int ncmd_prechk(int command) {
    int id;

    cmd_sem_init();
    id = PollSema(currentCdValue(&ncmd_semid));
    if (ncmd_semid != id) {
        if (cdDebug > 0) {
            printf("Ncmd fail sema cur_cmd:%d keep_cmd:%d\n", command, ncmd_sema_keep_cmd);
        }
        return 0;
    }
    ncmd_sema_keep_cmd = command;
    ReferThreadStatus(my_thid, &caller);
    if (sceCdSync(1)) {
        SignalSema(currentCdValue(&ncmd_semid));
        return 0;
    }
    sceSifInitRpc(0);
    if (_rd_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&D_65E740, 0x80000595, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err N CMD\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65E740.serve) {
                break;
            }
            cdBindDelay();
        }
        _rd_bind = 0;
    }
    return 1;
}
static const char readChainStart[] = "call CdReadChain cmd 0\n";
static const char readChainRequest[] = "call CdReadChain cmd 1\n";
static const char readChainFlush[] = "sceSifWriteBackDCache addr= 0x%08x size= %d\n";
static const char readChainSend[] = "call CdReadChain cmd 2\n";

int sceCdNcmdDiskReady(void) {
    if (!ncmd_prechk(2)) {
        return 0;
    }
    if (sceSifCallRpc(&D_65E740, 14, 0, 0, 0, D_65E4C0, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&ncmd_semid));
        return 0;
    }
    SignalSema(currentCdValue(&ncmd_semid));
    return *(int *)((u32)D_65E4C0 | 0x20000000);
}

/* Separate leaf after sceCdNcmdDiskReady restores its 0x30-byte frame.
 * sceCdRead zeroes this progress word at 0x30F02C. */
int func_0030EC40(void) {
    if (sceCdCbfunc_num == 1) {
        return *(int *)((u32)&D_65EC00 | 0x20000000);
    }
    return 0;
}

static const char readEnd[] = "cdread end\n";
static const char readCommand[] = "call cdread cmd\n";

typedef struct {
    u32 words[65 * 3];
    sceCdRMode mode;
    int *progress;
} CdChainRequest;

extern CdChainRequest D_65E8C0;

int sceCdReadChain(const u32 *chain, sceCdRMode *mode) {
    int i;
    int count;
    int bytes;

    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(3)) {
        return 0;
    }
    if (cdDebug > 0) {
        printf(readChainStart);
    }
    for (i = 0; i < 192 && *chain != 0xFFFFFFFF; i++) {
        D_65E8C0.words[i] = *chain++;
    }
    count = (i / 3) * 3;
    D_65E8C0.words[count] = 0xFFFFFFFF;
    D_65E8C0.words[count + 1] = 0xFFFFFFFF;
    D_65E8C0.words[count + 2] = 0xFFFFFFFF;
    D_65E8C0.mode.trycount = mode->trycount;
    D_65E8C0.mode.spindlctrl = mode->spindlctrl;
    D_65E8C0.mode.datapattern = mode->datapattern;
    D_65E8C0.progress = &D_65EC00;
    switch (mode->datapattern) {
    case 0:
        bytes = 2048;
        break;
    case 1:
        bytes = 2328;
        break;
    case 2:
        bytes = 2340;
        break;
    default:
        bytes = 2048;
        break;
    }
    D_65EC00 = 0;
    if (cdDebug > 0) {
        printf(readChainRequest);
    }
    for (i = 1; i < count; i += 3) {
        if (!(D_65E8C0.words[i + 1] & 1)) {
            if (cdDebug > 0) {
                printf(readChainFlush,
                       D_65E8C0.words[i + 1], D_65E8C0.words[i] * bytes);
            }
            sceSifWriteBackDCache((void *)D_65E8C0.words[i + 1], D_65E8C0.words[i] * bytes);
        }
    }
    sceSifWriteBackDCache(&D_65E8C0, 24);
    sceSifWriteBackDCache(&D_65EC00, 4);
    if (cdDebug > 0) {
        printf(readChainSend);
    }
    publishCdValue(&sceCdCbfunc_num, 1);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 15, SIF_RPCM_NOWAIT, &D_65E8C0, sizeof(D_65E8C0),
                      0, 0, cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    if (cdDebug > 0) {
        printf(readEnd);
    }
    return 1;
}

/* RPC command 1 and command 13 carry three 32-bit EE addresses. */
typedef struct {
    u32 lsn;
    u32 count;
    u32 buf;
    sceCdRMode mode;
    u32 edges;
    u32 progress;
} CdReadRequest;

extern CdReadEdges D_65E7C0;
extern CdReadRequest D_65E880;

int sceCdRead(u32 lsn, u32 count, void *buf, sceCdRMode *mode) {
    u32 bytes;

    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(4)) {
        return 0;
    }
    D_65E880.lsn = lsn;
    D_65E880.count = count;
    D_65E880.buf = (u32)buf;
    D_65E880.mode.trycount = mode->trycount;
    D_65E880.mode.spindlctrl = mode->spindlctrl;
    D_65E880.mode.datapattern = mode->datapattern;
    D_65E880.edges = (u32)&D_65E7C0;
    D_65E880.progress = (u32)&D_65EC00;

    switch (mode->datapattern) {
    case 0:
        bytes = count * 2048;
        break;
    case 1:
        bytes = count * 2328;
        break;
    case 2:
        bytes = count * 2340;
        break;
    default:
        bytes = count * 2048;
        break;
    }
    D_65EC00 = 0;
    sceSifWriteBackDCache(buf, bytes);
    sceSifWriteBackDCache(&D_65E7C0, sizeof(D_65E7C0));
    sceSifWriteBackDCache(&D_65E880, sizeof(D_65E880));

    sceSifWriteBackDCache(&D_65EC00, sizeof(D_65EC00));
    if (cdDebug > 0) {
        printf(readCommand);
    }

    publishCdValue(&sceCdCbfunc_num, 1);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 1, SIF_RPCM_NOWAIT, &D_65E880, sizeof(D_65E880), 0, 0,
                      cd_read_intr, &D_65E7C0) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    if (cdDebug > 0) {
        printf(readEnd);
    }
    return 1;
}

int sceCdReadIOPm(u32 lsn, u32 count, void *buf, sceCdRMode *mode) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(5)) {
        return 0;
    }
    D_65E880.lsn = lsn;
    D_65E880.count = count;
    D_65E880.buf = (u32)buf;
    D_65E880.mode.trycount = mode->trycount;
    D_65E880.mode.spindlctrl = mode->spindlctrl;
    D_65E880.mode.datapattern = mode->datapattern;
    D_65E880.edges = (u32)&D_65E7C0;
    D_65E880.progress = (u32)&D_65EC00;
    sceSifWriteBackDCache(&D_65E880, sizeof(D_65E880));

    publishCdValue(&sceCdCbfunc_num, 1);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 13, SIF_RPCM_NOWAIT, &D_65E880, sizeof(D_65E880), 0, 0,
                      cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    if (cdDebug > 0) {
        printf(readEnd);
    }
    return 1;
}

typedef struct {
    void *dst;
    int reserved[2];
} CdTocRequest;

extern CdTocRequest D_65EC10;
extern u8 D_65EC40[0x810];

int sceCdGetToc(void *dst) {
    int result;

    if (!ncmd_prechk(8)) {
        return 0;
    }
    D_65EC10.dst = D_65EC40;
    sceSifWriteBackDCache(D_65EC40, sizeof(D_65EC40));
    sceSifWriteBackDCache(&D_65EC10, sizeof(D_65EC10));
    sceCdCbfunc_num = 3;
    if (sceSifCallRpc(&D_65E740, 4, 0, &D_65EC10, sizeof(D_65EC10),
                      D_65E4C0, 8, 0, 0) < 0) {
        sceCdCbfunc_num = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    sceCdCbfunc_num = 0;
    result = D_65E4C0[0];
    if (!D_65E4C0[1]) {
        memcpy(dst, (void *)((u32)D_65EC40 | 0x20000000), 0x400);
    } else {
        memcpy(dst, (void *)((u32)D_65EC40 | 0x20000000), 0x810);
    }
    SignalSema(ncmd_semid);
    return result;
}

extern u32 D_65F450;

int sceCdSeek(u32 lsn) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(9)) {
        return 0;
    }
    D_65F450 = lsn;
    sceSifWriteBackDCache(&D_65F450, 4);
    publishCdValue(&sceCdCbfunc_num, 4);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 5, SIF_RPCM_NOWAIT, &D_65F450, 4, 0, 0,
                      cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    return 1;
}

int sceCdStandby(void) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(10)) {
        return 0;
    }
    publishCdValue(&sceCdCbfunc_num, 5);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 6, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    return 1;
}

int sceCdStop(void) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(11)) {
        return 0;
    }
    publishCdValue(&sceCdCbfunc_num, 6);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 7, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    return 1;
}

int sceCdPause(void) {
    if (sceCdNcmdDiskReady() == 6) {
        return 0;
    }
    if (!ncmd_prechk(12)) {
        return 0;
    }
    publishCdValue(&sceCdCbfunc_num, 7);
    publishCdValue(&c_cb_sem, 1);
    if (sceSifCallRpc(&D_65E740, 8, SIF_RPCM_NOWAIT, 0, 0, 0, 0,
                      cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        c_cb_sem = 0;
        cdPublishBeforeSignal(&ncmd_semid);
        SignalSema(ncmd_semid);
        return 0;
    }
    return 1;
}

int sceCdSync(int mode) {
    if (mode == 0) {
        if (cdDebug > 0) {
            printf("N cmd wait\n");
        }
        while (c_cb_sem || sceSifCheckStatRpc(&D_65E740.rpcd)) {
            sceCdDelayThread(60);
        }
        return 0;
    }
    if (c_cb_sem || sceSifCheckStatRpc(&D_65E740.rpcd)) {
        return 1;
    }
    return 0;
}

int sceCdSyncS(int mode) {
    if (mode == 0) {
        if (cdDebug > 0) {
            printf("S cmd wait\n");
        }
        while (sceSifCheckStatRpc(&D_65F8A0.rpcd)) {
            sceCdDelayThread(120);
        }
        return 0;
    }
    return sceSifCheckStatRpc(&D_65F8A0.rpcd);
}

int scmd_prechk(int command) {
    int id;

    cmd_sem_init();
    id = PollSema(currentCdValue(&_sceCd_scmd_semid));
    if (_sceCd_scmd_semid != id) {
        if (cdDebug > 0) {
            printf("Scmd fail sema cur_cmd:%d keep_cmd:%d\n", command, scmd_sema_keep_cmd);
        }
        return 0;
    }
    scmd_sema_keep_cmd = command;
    ReferThreadStatus(my_thid, &caller);
    if (sceCdSyncS(1)) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return 0;
    }
    sceSifInitRpc(0);
    if (_scmd_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&D_65F8A0, 0x80000593, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err S cmd\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65F8A0.serve) {
                break;
            }
            cdBindDelay();
        }
        _scmd_bind = 0;
    }
    return 1;
}

/* 0x30FAEC forms the 0x28-byte client between the S-command and
 * disk-ready clients. The four-byte mode at 0x65F990 is written back
 * at 0x30FB94 and sent to 0x80000592. The reply is read uncached. */
int sceCdInit(int mode) {
    /* 0x30FAAC loads the counter into a1. The initialisation flag
     * takes a3 at 0x30FABC. Both temporaries expire before the bind. */
    register int active __asm__("$7");
    register int count __asm__("$5");
    int bind;
    int status;
    int version;
    int revision;
    int result;
    int *reply;

    if (sceCdSyncS(1)) {
        return 0;
    }
    sceSifInitRpc(0);
    my_thid = GetThreadId();
    active = 1;
    count = cd_init_count;

    _icmd_bind = -1;
    Init_seq = active;
    searchFileBind = -1;
    _rd_bind = -1;
    D_3D97A8 = -1;
    _scmd_bind = -1;
    diskReadyBind = -1;
    D_3D97B4 = -1;
    cd_init_count = count + 1;
    D_3D97B8 = -1;

    for (;;) {
        bind = sceSifBindRpc(&D_65F8C8, 0x80000592, 0);
        if (bind < 0) {
            if (cdDebug > 0) {
                printf("Libcdvd bind err %d CD_Init %d\n", bind, cd_init_count);
            }
            cdBindDelay();
            continue;
        }
        if (D_65F8C8.serve) {
            reply = D_65F480;
            D_3D97B8 = 0;
            D_65F990 = mode;
            sceSifWriteBackDCache(&D_65F990, 4);
            if (sceSifCallRpc(&D_65F8C8, 0, 0, &D_65F990, 4, reply, 16, 0, 0) < 0) {
                publishCdValue(&Init_seq, 0);
                return 0;
            }
        } else {
            cdBindDelay();
            continue;
        }
        break;
    }

    version = *(int *)((u32)&reply[1] | 0x20000000);
    revision = *(int *)((u32)&reply[2] | 0x20000000);
    status = *(int *)((u32)&reply[3] | 0x20000000);
    result = 1;
    if (status != 0xFF) {
        if (status == 0xFE) {
            cdDebug = 1;
        } else if (version / 256 < 2 || revision / 256 < 2) {
            result = 2;
        }
    }
    publishCdValue(&Init_seq, 0);

    switch (mode) {
    case 5:
        if (cdDebug > 0) {
            printf("Libcdvd Exit\n");
        }
        cdvd_exit();
        publishCdValue(&ncmd_semid, -1);
        publishCdValue(&_sceCd_scmd_semid, -1);
        publishCdValue(&cb_semid, -1);
        break;
    case 0:
    case 1:
    default:
        cmd_sem_init();
        PowerOffCB();
        break;
    }
    return result;
}

extern sceSifClientData D_65F8F0;
extern int D_65F9A0;

int sceCdDiskReady(int mode) {
    int id;

    if (cdDebug > 0) {
        printf("DiskReady 0\n");
    }
    cmd_sem_init();
    id = PollSema(currentCdValue(&_sceCd_scmd_semid));
    if (_sceCd_scmd_semid != id) {
        return 6;
    }
    if (sceCdSyncS(1)) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return mode != 8 ? 6 : -1;
    }
    sceSifInitRpc(0);
    if (diskReadyBind < 0) {
        for (;;) {
            if (sceSifBindRpc(&D_65F8F0, 0x8000059A, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err CdDiskReady\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65F8F0.serve) {
                diskReadyBind = 0;
                break;
            }
            cdBindDelay();
        }
    }
    D_65F9A0 = mode;
    sceSifWriteBackDCache(&D_65F9A0, 4);
    if (sceSifCallRpc(&D_65F8F0, 0, 0, &D_65F9A0, 4, D_65F480, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return mode != 8 ? 6 : -1;
    }
    if (cdDebug > 0) {
        printf("DiskReady ended\n");
    }
    SignalSema(currentCdValue(&_sceCd_scmd_semid));
    return *(int *)((u32)D_65F480 | 0x20000000);
}

int sceCdBreak(void) {
    if (!scmd_prechk(30)) {
        return 0;
    }
    sceCdCbfunc_num = 8;
    if (sceSifCallRpc(&D_65F8A0, 22, 0, 0, 0, D_65F480, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        sceCdCbfunc_num = 0;
        return 0;
    }
    publishCdValue(&sceCdCbfunc_num, 0);
    cdPublishBeforeSignal(&_sceCd_scmd_semid);
    SignalSema(_sceCd_scmd_semid);
    return *(int *)((u32)D_65F480 | 0x20000000);
}

int sceCdGetDiskType(void) {
    if (!scmd_prechk(1)) {
        return 0;
    }
    if (sceSifCallRpc(&D_65F8A0, 3, 0, 0, 0, D_65F480, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return 0;
    }
    SignalSema(currentCdValue(&_sceCd_scmd_semid));
    return *(int *)((u32)D_65F480 | 0x20000000);
}

int sceCdStatus(void) {
    int result;

    if (!scmd_prechk(2)) {
        return -1;
    }
    if (sceSifCallRpc(&D_65F8A0, 12, 0, 0, 0, D_65F480, 4, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return -1;
    }
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    if (cdDebug > 1) {
        printf("status called\n");
    }
    return result;
}

int sceCdGetError(void) {
    if (!scmd_prechk(3)) {
        return -1;
    }
    if (sceSifCallRpc(&D_65F8A0, 4, 0, 0, 0, D_65F480, 4, 0, 0) < 0) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return -1;
    }
    SignalSema(currentCdValue(&_sceCd_scmd_semid));
    return *(int *)((u32)D_65F480 | 0x20000000);
}

int _sceCdRI(void *dst, int *status) {
    int result;

    if (!scmd_prechk(4)) {
        return 0;
    }
    if (sceSifCallRpc(&D_65F8A0, 6, 0, 0, 0, D_65F480, 16, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    memcpy(dst, (void *)((u32)(D_65F480 + 2) | 0x20000000), 8);
    *status = *(int *)((u32)(D_65F480 + 1) | 0x20000000);
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

int _sceCdRM(void *dst, int *status) {
    int result;

    if (!scmd_prechk(5)) {
        return 0;
    }
    if (sceSifCallRpc(&D_65F8A0, 26, 0, 0, 0, D_65F480, 24, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    memcpy(dst, (void *)((u32)(D_65F480 + 2) | 0x20000000), 16);
    *status = *(int *)((u32)(D_65F480 + 1) | 0x20000000);
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

int sceCdMmode(int mode) {
    int result;

    if (!scmd_prechk(34)) {
        return 0;
    }
    D_65F9B0 = mode;
    sceSifWriteBackDCache(&D_65F9B0, 4);
    if (sceSifCallRpc(&D_65F8A0, 34, 0, &D_65F9B0, 4, D_65F480, 4, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

int sceCdChangeThreadPriority(int priority) {
    int result;

    if (!scmd_prechk(35)) {
        return -1;
    }
    D_65F9C0 = priority;
    sceSifWriteBackDCache(&D_65F9C0, 4);
    if (sceSifCallRpc(&D_65F8A0, 35, 0, &D_65F9C0, 4, D_65F480, 4, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return -1;
    }
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

int sceCdReadClock(void *clock) {
    int result;

    if (!scmd_prechk(15)) {
        return 0;
    }
    if (cdDebug > 0) {
        printf("Libcdvd call Clock read 1\n");
    }
    if (sceSifCallRpc(&D_65F8A0, 1, 0, 0, 0, D_65F480, 16, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    memcpy(clock, (void *)((u32)(D_65F480 + 1) | 0x20000000), 8);
    if (cdDebug > 0) {
        printf("Libcdvd call Clock read 2\n");
    }
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

typedef struct {
    u16 command;
    u16 size;
    u8 bytes[128];
} CdNCommand;

extern CdNCommand D_65F9D0;

int sceCdApplyNCmd(u8 command, const void *data, int size) {

    WaitSema(ncmd_semid);
    ncmd_sema_keep_cmd = 14;
    sceCdSync(0);
    if (cdDebug > 0) {
        printf("Apply_N_Cmd 0\n");
    }
    sceSifInitRpc(0);
    if (_rd_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&D_65E740, 0x80000595, 0) < 0) {
                if (cdDebug > 0) {
                    printf("Libcdvd bind err N cmd\n");
                }
                cdBindDelay();
                continue;
            }
            if (D_65E740.serve) {
                _rd_bind = 0;
                break;
            }
            cdBindDelay();
        }
    }
    D_65F9D0.command = command;
    D_65F9D0.size = size;
    memcpy(D_65F9D0.bytes, data, size);
    if (cdDebug > 0) {
        printf("Apply_N_Cmd 1\n");
    }
    sceSifWriteBackDCache(&D_65F9D0, sizeof(D_65F9D0));
    while (sceSifCallRpc(&D_65E740, 12, 0, &D_65F9D0, sizeof(D_65F9D0), D_65E4C0, 4, 0, 0) < 0) {
    }
    if (cdDebug > 0) {
        printf("Apply_N_Cmd 2\n");
    }
    SignalSema(ncmd_semid);
    return 1;
}

int sceCdTrayReq(int mode, int *tray) {
    int result;

    if (!scmd_prechk(26)) {
        return -1;
    }
    D_65FA60 = mode;
    sceSifWriteBackDCache(&D_65FA60, 4);
    if (sceSifCallRpc(&D_65F8A0, 5, 0, &D_65FA60, 4, D_65F480, 8, 0, 0) < 0) {
        SignalSema(currentCdValue(&_sceCd_scmd_semid));
        return -1;
    }
    if (tray) {
        *tray = *(int *)((u32)(D_65F480 + 1) | 0x20000000);
    }
    result = *(int *)((u32)D_65F480 | 0x20000000);
    SignalSema(currentCdValue(&_sceCd_scmd_semid));
    return result;
}

int sceCdStInit(int size, int banks, void *buffer) {
    streamActive = 0;
    return sceCdStream(size, banks, buffer, 5, &streamMode);
}

int sceCdStStart(u32 lsn, sceCdRMode *mode) {
    streamActive = 1;
    return sceCdStream(lsn, 0, 0, 1, mode);
}

int sceCdStSeekF(u32 lsn) {
    return sceCdStream(lsn, 0, 0, 9, &streamMode);
}

int sceCdStSeek(u32 lsn) {
    return sceCdStream(lsn, 0, 0, 4, &streamMode);
}

int sceCdStStop(void) {
    streamActive = 0;
    return sceCdStream(0, 0, 0, 3, &streamMode);
}

int sceCdStRead(u32 count, void *buffer, u32 mode, u32 *error) {
    u32 total;
    u32 current;
    u32 err;
    u32 result;
    u32 read;

    if (cdDebug > 0) {
        printf("sceCdStRead call read size= %d mode= %d\n", count, mode);
    }
    if (!streamActive) {
        return 0;
    }
    err = 0;
    total = 0;
    sceSifWriteBackDCache(buffer, count * 2048);
    if (mode) {
        do {
            result = sceCdStream(0, count - total, (u8 *)buffer + total * 2048, 2, &streamMode);
            read = result & 0xFFFF;
            current = result >> 16;
            total += read;
            if (current) {
                err = current;
                if (cdDebug > 0) {
                    printf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                           total, read, count, current);
                }
            }
        } while (total != count && (!current || read));
        if (cdDebug > 0) {
            printf("sceCdStRead BLK Read Ended\n");
        }
        *error = err;
    } else {
        u32 status;

        status = sceCdStream(0, count, buffer, 2, &streamMode);
        current = status >> 16;
        *error = current;
        total = status & 0xFFFF;
    }
    return total;
}

int sceCdStPause(void) {
    streamActive = 0;
    if (cdDebug > 0) {
        printf("sceCdStPause call\n");
    }
    return sceCdStream(0, 0, 0, 7, &streamMode);
}

int sceCdStResume(void) {
    streamActive = 1;
    if (cdDebug > 0) {
        printf("sceCdStResume call\n");
    }
    return sceCdStream(0, 0, 0, 8, &streamMode);
}

int sceCdStStat(void) {
    if (cdDebug > 0) {
        printf("sceCdStStat call\n");
    }
    return sceCdStream(0, 0, 0, 6, &streamMode);
}

int sceCdStream(u32 lsn, int count, void *buf, int mode, sceCdRMode *readMode) {
    int result;

    if (!ncmd_prechk(15)) {
        return 0;
    }
    if (cdDebug > 0) {
        printf("call cdreadstm call\n");
    }
    D_65FA70.lsn = lsn;
    D_65FA70.count = count;
    D_65FA70.buf = buf;
    D_65FA70.mode = mode;
    if (readMode) {
        D_65FA70.readMode.trycount = readMode->trycount;
        D_65FA70.readMode.spindlctrl = readMode->spindlctrl;
        D_65FA70.readMode.datapattern = readMode->datapattern;
    }
    if (cdDebug > 0) {
        printf("call cdreadstm cmd\n");
    }
    sceSifWriteBackDCache(&D_65FA70, sizeof(D_65FA70));
    if (sceSifCallRpc(&D_65E740, 9, 0, &D_65FA70, sizeof(D_65FA70), D_65E4C0, 4, 0, 0) < 0) {
        SignalSema(ncmd_semid);
        return 0;
    }
    if (cdDebug > 0) {
        printf(readEnd);
    }
    result = *(int *)((u32)D_65E4C0 | 0x20000000);
    SignalSema(ncmd_semid);
    return result;
}
