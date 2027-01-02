/* Independent reconstruction from SLUS_201.51, 0x327A80..0x32830F.
 * The selector and its sign come from the instruction before each trap.
 * The public PS2SDK syscall number and EE kernel API references establish
 * signatures where the executable has no direct caller.
 * https://ps2dev.github.io/ps2sdk/syscallnr_8h.html
 * https://ps2dev.github.io/ps2sdk/kernel_8h.html */
#include <types.h>
#include <eekernel.h>
#include <sif.h>
#include <ee_syscall.h>

typedef void (*SbusHandler)(int);
typedef int (*InterruptHandler)(int);
typedef int (*ExtendedHandler)(int, void *, void *);
typedef void (*TimerHandler)(void);

/* The EE alarm wrappers at 0x328B0C and 0x328C28 pass a single word
 * of callback context. CB_DelayTh uses this word as a semaphore ID. */
typedef void (*AlarmHandler)(int, int, int);

/* Only the pointers cross the trap. libkernel.c and libcdvd.c describe
 * the records constructed by the callers. */
typedef struct KernelThread KernelThread;
typedef struct KernelThreadStatus KernelThreadStatus;
typedef struct KernelSema KernelSema;

void ResetEE(u32 mask) {
    ee_syscall1(1, mask);
}

/* The SetGsCrt call at 0x2FF83C passes three masked integer values. */
void func_00327AA0(int interlace, int mode, int frame) {
    ee_syscall3(2, interlace, mode, frame);
}

void Exit(int status) {
    ee_syscall1(4, status);
}

void LoadExecPS2(const char *path, int count, char **args) {
    ee_syscall3(6, (u32)path, count, (u32)args);
}

int ExecPS2(void *entry, void *gp, int count, char **args) {
    return ee_syscall4(7, (u32)entry, (u32)gp, count, (u32)args);
}

void RFU009(u32 first, u32 second) {
    ee_syscall2(9, first, second);
}

int AddSbusIntcHandler(int line, SbusHandler handler) {
    return ee_syscall2(10, line, (u32)handler);
}

int RemoveSbusIntcHandler(int line) {
    return ee_syscall1(11, line);
}

int Interrupt2Iop(int line) {
    return ee_syscall1(12, line);
}

void SetVTLBRefillHandler(int index, void *handler) {
    ee_syscall2(13, index, (u32)handler);
}

void SetVCommonHandler(int index, void *handler) {
    ee_syscall2(14, index, (u32)handler);
}

void SetVInterruptHandler(int index, void *handler) {
    ee_syscall2(15, index, (u32)handler);
}

/* The two registrations for each controller share a selector.
 * The extended form also supplies the caller context in a3. */
int AddIntcHandler(int source, InterruptHandler handler, int next) {
    return ee_syscall3(16, source, (u32)handler, next);
}

int AddIntcHandler2(int source, ExtendedHandler handler, int next, void *arg) {
    return ee_syscall4(16, source, (u32)handler, next, (u32)arg);
}

int RemoveIntcHandler(int source, int handler) {
    return ee_syscall2(17, source, handler);
}

int AddDmacHandler(int channel, InterruptHandler handler, int next) {
    return ee_syscall3(18, channel, (u32)handler, next);
}

int AddDmacHandler2(int channel, ExtendedHandler handler, int next, void *arg) {
    return ee_syscall4(18, channel, (u32)handler, next, (u32)arg);
}

int RemoveDmacHandler(int channel, int handler) {
    return ee_syscall2(19, channel, handler);
}

int _EnableIntc(int source) {
    return ee_syscall1(20, source);
}

int _DisableIntc(int source) {
    return ee_syscall1(21, source);
}

int _EnableDmac(int channel) {
    return ee_syscall1(22, channel);
}

int _DisableDmac(int channel) {
    return ee_syscall1(23, channel);
}

int _SetAlarm(u16 delay, AlarmHandler handler, int arg) {
    return ee_syscall3_u16(24, delay, (u32)handler, arg);
}

int _ReleaseAlarm(int alarm) {
    return ee_syscall1(25, alarm);
}

int _iEnableIntc(int source) {
    return ee_syscall1(-26, source);
}

int _iDisableIntc(int source) {
    return ee_syscall1(-27, source);
}

int _iEnableDmac(int channel) {
    return ee_syscall1(-28, channel);
}

int _iDisableDmac(int channel) {
    return ee_syscall1(-29, channel);
}

int _iSetAlarm(u16 delay, AlarmHandler handler, int arg) {
    return ee_syscall3_u16(-30, delay, (u32)handler, arg);
}

int _iReleaseAlarm(int alarm) {
    return ee_syscall1(-31, alarm);
}

/* Thread management. The interrupt variants use negative selectors. */
int CreateThread(KernelThread *thread) {
    return ee_syscall1(32, (u32)thread);
}

int DeleteThread(int id) {
    return ee_syscall1(33, id);
}

int StartThread(int id, void *arg) {
    return ee_syscall2(34, id, (u32)arg);
}

void ExitThread(void) {
    ee_syscall0(35);
}

void ExitDeleteThread(void) {
    ee_syscall0(36);
}

int TerminateThread(int id) {
    return ee_syscall1(37, id);
}

int iTerminateThread(int id) {
    return ee_syscall1(-38, id);
}

int ChangeThreadPriority(int id, int priority) {
    return ee_syscall2(41, id, priority);
}

int iChangeThreadPriority(int id, int priority) {
    return ee_syscall2(-42, id, priority);
}

int RotateThreadReadyQueue(int priority) {
    return ee_syscall1(43, priority);
}

int _iRotateThreadReadyQueue(int priority) {
    return ee_syscall1(-44, priority);
}

int ReleaseWaitThread(int id) {
    return ee_syscall1(45, id);
}

int iReleaseWaitThread(int id) {
    return ee_syscall1(-46, id);
}

int GetThreadId(void) {
    return ee_syscall0(47);
}

int ReferThreadStatus(int id, KernelThreadStatus *status) {
    return ee_syscall2(48, id, (u32)status);
}

int iReferThreadStatus(int id, KernelThreadStatus *status) {
    return ee_syscall2(-49, id, (u32)status);
}

int SleepThread(void) {
    return ee_syscall0(50);
}

int WakeupThread(int id) {
    return ee_syscall1(51, id);
}

int _iWakeupThread(int id) {
    return ee_syscall1(-52, id);
}

int CancelWakeupThread(int id) {
    return ee_syscall1(53, id);
}

int iCancelWakeupThread(int id) {
    return ee_syscall1(-54, id);
}

int SuspendThread(int id) {
    return ee_syscall1(55, id);
}

int _iSuspendThread(int id) {
    return ee_syscall1(-56, id);
}

int ResumeThread(int id) {
    return ee_syscall1(57, id);
}

int iResumeThread(int id) {
    return ee_syscall1(-58, id);
}

void *SetupThread(void *gp, void *stack, int size, void *args, void *root) {
    return (void *)ee_syscall5(60, (u32)gp, (u32)stack, size, (u32)args, (u32)root);
}

void SetupHeap(void *start, int size) {
    ee_syscall2(61, (u32)start, size);
}

void *EndOfHeap(void) {
    return (void *)ee_syscall0(62);
}

/* Semaphore operations. The first CreateSema in libcdvd is at 0x30E064. */
int CreateSema(KernelSema *sema) {
    return ee_syscall1(64, (u32)sema);
}

int DeleteSema(int id) {
    return ee_syscall1(65, id);
}

int SignalSema(int id) {
    return ee_syscall1(66, id);
}

int iSignalSema(int id) {
    return ee_syscall1(-67, id);
}

int WaitSema(int id) {
    return ee_syscall1(68, id);
}

int PollSema(int id) {
    return ee_syscall1(69, id);
}

int iPollSema(int id) {
    return ee_syscall1(-70, id);
}

int ReferSemaStatus(int id, KernelSema *status) {
    return ee_syscall2(71, id, (u32)status);
}

int iReferSemaStatus(int id, KernelSema *status) {
    return ee_syscall2(-72, id, (u32)status);
}

/* OSD and display parameters. */
void SetOsdConfigParam(void *config) {
    ee_syscall1(74, (u32)config);
}

void GetOsdConfigParam(void *config) {
    ee_syscall1(75, (u32)config);
}

void GetGsHParam(void *first, void *second, void *third) {
    ee_syscall3(76, (u32)first, (u32)second, (u32)third);
}

int GetGsVParam(void) {
    return ee_syscall0(77);
}

void SetGsHParam(void *first, void *second, void *third, void *fourth) {
    ee_syscall4(78, (u32)first, (u32)second, (u32)third, (u32)fourth);
}

void SetGsVParam(int value) {
    ee_syscall1(79, value);
}

/* Address translation. The fifth word, when present, arrives in t0. */
int iPutTLBEntry(u32 mask, u32 high, u32 low0, u32 low1) {
    return ee_syscall4(-85, mask, high, low0, low1);
}

int SetTLBEntry(u32 index, u32 mask, u32 high, u32 low0, u32 low1) {
    return ee_syscall5(86, index, mask, high, low0, low1);
}

int GetTLBEntry(u32 index, u32 *mask, u32 *high, u32 *low0, u32 *low1) {
    return ee_syscall5(87, index, (u32)mask, (u32)high, (u32)low0, (u32)low1);
}

int iProbeTLBEntry(u32 high, u32 *mask, u32 *low0, u32 *low1) {
    return ee_syscall4(-88, high, (u32)mask, (u32)low0, (u32)low1);
}

int ExpandScratchPad(u32 value) {
    return ee_syscall1(89, value);
}

/* Interrupt handlers, cache control and timers. */
void EnableIntcHandler(u32 id) {
    ee_syscall1(92, id);
}

void iEnableIntcHandler(u32 id) {
    ee_syscall1(-92, id);
}

void DisableIntcHandler(u32 id) {
    ee_syscall1(93, id);
}

void iDisableIntcHandler(u32 id) {
    ee_syscall1(-93, id);
}

void EnableDmacHandler(u32 id) {
    ee_syscall1(94, id);
}

void iEnableDmacHandler(u32 id) {
    ee_syscall1(-94, id);
}

void DisableDmacHandler(u32 id) {
    ee_syscall1(95, id);
}

void iDisableDmacHandler(u32 id) {
    ee_syscall1(-95, id);
}

void KSeg0(int mode) {
    ee_syscall1(96, mode);
}

int EnableCache(int cache) {
    return ee_syscall1(97, cache);
}

int DisableCache(int cache) {
    return ee_syscall1(98, cache);
}

u32 GetCop0(int reg) {
    return ee_syscall1(99, reg);
}

void FlushCache(int mode) {
    ee_syscall1(100, mode);
}

u32 CpuConfig(u32 mode) {
    return ee_syscall1(102, mode);
}

u32 iGetCop0(int reg) {
    return ee_syscall1(-103, reg);
}

void iFlushCache(int mode) {
    ee_syscall1(-104, mode);
}

u32 iCpuConfig(u32 mode) {
    return ee_syscall1(-106, mode);
}

void sceSifStopDma(void) {
    ee_syscall0(107);
}

void SetCPUTimerHandler(TimerHandler handler) {
    ee_syscall1(108, (u32)handler);
}

void SetCPUTimer(int compare) {
    ee_syscall1(109, compare);
}

void SetOsdConfigParam2(void *config, int size, int offset) {
    ee_syscall3(110, (u32)config, size, offset);
}

void GetOsdConfigParam2(void *config, int size, int offset) {
    ee_syscall3(111, (u32)config, size, offset);
}

/* At 0x3009F4 the caller reads the GS interrupt mask, then sets bit 9. */
u64 GsGetIMR(void) {
    return ee_syscall0_u64(112);
}

u64 iGsGetIMR(void) {
    return ee_syscall0_u64(-112);
}

u64 GsPutIMR(u64 mask) {
    return ee_syscall1_u64(113, mask);
}

u64 iGsPutIMR(u64 mask) {
    return ee_syscall1_u64(-113, mask);
}

void SetPgifHandler(void *handler) {
    ee_syscall1(114, (u32)handler);
}

void SetVSyncFlag(u32 *ready, u64 *value) {
    ee_syscall2(115, (u32)ready, (u32)value);
}

void SetSyscall(int id, void *handler) {
    ee_syscall2(116, id, (u32)handler);
}

/* The DMA transfer ID from 0x16C9E8 feeds the status call at 0x16CA00. */
int sceSifDmaStat(u32 transfer) {
    return ee_syscall1(118, transfer);
}

int isceSifDmaStat(u32 transfer) {
    return ee_syscall1(-118, transfer);
}

u32 sceSifSetDma(sceSifDmaData *transfers, int count) {
    return ee_syscall2(119, (u32)transfers, count);
}

u32 isceSifSetDma(sceSifDmaData *transfers, int count) {
    return ee_syscall2(-119, (u32)transfers, count);
}

void sceSifSetDChain(void) {
    ee_syscall0(120);
}

void isceSifSetDChain(void) {
    ee_syscall0(-120);
}

int sceSifSetReg(int reg, u32 value) {
    return ee_syscall2(121, reg, value);
}

u32 sceSifGetReg(u32 reg) {
    return ee_syscall1(122, reg);
}

void ExecOSD(int count, char **args) {
    ee_syscall2(123, count, (u32)args);
}

int Deci2Call(int operation, void *args) {
    return ee_syscall2(124, operation, (u32)args);
}

void PSMode(void) {
    ee_syscall0(125);
}

int MachineType(void) {
    return ee_syscall0(126);
}

int GetMemorySize(void) {
    return ee_syscall0(127);
}
