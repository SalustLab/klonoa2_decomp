/* EE kernel trap, independently reconstructed from SLUS_201.51.
 * The 16-byte entries at 0x327A80..0x32830F put a signed selector in
 * v1 and pass the caller's arguments in place. CreateThread at 0x327CA0
 * returns its ID in v0 to the caller at 0x30E2E4. SetupThread uses a0..t0.
 * The GS IMR interfaces carry a full 64-bit register. */
#ifndef KL2_EE_SYSCALL_H
#define KL2_EE_SYSCALL_H

#include <types.h>

/* iWakeupThread and iSuspendThread read the interrupted thread ID
 * at 0x328E1C..0x328E20 and 0x328F34..0x328F38 respectively. */
static inline int ee_interrupted_thread_id(void) {
    register int result __asm__("$2");

    __asm__ volatile("addiu $3, $0, -47\nsyscall" : "=r" (result) : : "$3", "memory");
    return result;
}

static inline int ee_syscall0(int selector) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number)
                     : "memory");
    return result;
}

static inline int ee_syscall1(int selector, u32 arg0) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u32 a0 __asm__("$4") = arg0;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0)
                     : "memory");
    return result;
}

static inline int ee_syscall2(int selector, u32 arg0, u32 arg1) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u32 a0 __asm__("$4") = arg0;
    register u32 a1 __asm__("$5") = arg1;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0), "r" (a1)
                     : "memory");
    return result;
}

static inline int ee_syscall3(int selector, u32 arg0, u32 arg1, u32 arg2) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u32 a0 __asm__("$4") = arg0;
    register u32 a1 __asm__("$5") = arg1;
    register u32 a2 __asm__("$6") = arg2;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0), "r" (a1), "r" (a2)
                     : "memory");
    return result;
}

/* _SetAlarm and _iSetAlarm take a 16-bit delay in a0. */
static inline int ee_syscall3_u16(int selector, u16 arg0, u32 arg1, u32 arg2) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u16 a0 __asm__("$4") = arg0;
    register u32 a1 __asm__("$5") = arg1;
    register u32 a2 __asm__("$6") = arg2;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0), "r" (a1), "r" (a2)
                     : "memory");
    return result;
}

static inline int ee_syscall4(int selector, u32 arg0, u32 arg1, u32 arg2, u32 arg3) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u32 a0 __asm__("$4") = arg0;
    register u32 a1 __asm__("$5") = arg1;
    register u32 a2 __asm__("$6") = arg2;
    register u32 a3 __asm__("$7") = arg3;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0), "r" (a1), "r" (a2), "r" (a3)
                     : "memory");
    return result;
}

static inline int ee_syscall5(int selector, u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4) {
    register int number __asm__("$3") = selector;
    register int result __asm__("$2");
    register u32 a0 __asm__("$4") = arg0;
    register u32 a1 __asm__("$5") = arg1;
    register u32 a2 __asm__("$6") = arg2;
    register u32 a3 __asm__("$7") = arg3;
    register u32 t0 __asm__("$8") = arg4;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0), "r" (a1), "r" (a2), "r" (a3), "r" (t0)
                     : "memory");
    return result;
}

static inline u64 ee_syscall0_u64(int selector) {
    register int number __asm__("$3") = selector;
    register u64 result __asm__("$2");

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number)
                     : "memory");
    return result;
}

static inline u64 ee_syscall1_u64(int selector, u64 arg0) {
    register int number __asm__("$3") = selector;
    register u64 result __asm__("$2");
    register u64 a0 __asm__("$4") = arg0;

    __asm__ volatile("syscall" : "=r" (result)
                     : "r" (number), "r" (a0)
                     : "memory");
    return result;
}

#endif
