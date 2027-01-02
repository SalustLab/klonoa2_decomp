#ifndef SDK_EE_CD_PUBLISH_H
#define SDK_EE_CD_PUBLISH_H

/* On the EE, publish callback state before loading the semaphore ID
 * for SignalSema. In sceCdStandby (0x30F5C0), for example, the two
 * reset stores precede the ID load in the call's delay slot. This is
 * a compiler ordering constraint. It emits no cache or CPU operation. */
static inline void cdPublishBeforeSignal(const int *id) {
    __asm__ volatile("" : : "m"(*id) : "memory");
}

#endif
