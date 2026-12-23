#ifndef AB_RANDOM_H
#define AB_RANDOM_H

#include "types.h"

extern u16 rndnum;

static inline u16 abRand() {
    return rndnum = rndnum * 109 + 1021;
}

static inline f32 abFRand(s32 base = 256) {
    return (f32)(abRand() % (base + 1)) / base;
}

#endif
