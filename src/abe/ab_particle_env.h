#ifndef AB_PARTICLE_ENV_H
#define AB_PARTICLE_ENV_H

#include "abe/ab_packet.h"

static inline unsigned long ParticleClamp(s32 index) {
    IENV env;
    Get(&env, index);
    return SCE_GS_SET_CLAMP(2, 2, env.x, env.x + env.w - 1, env.y, env.y + env.h - 1);
}

static inline unsigned long ParticleRepeat(s32 index) {
    IENV env;
    Get(&env, index);
    return SCE_GS_SET_CLAMP(3, 3, env.w - 1, env.x, env.h - 1, env.y);
}

template<int tcc, int tfx>
static inline unsigned long ParticleTex0(unsigned long tex0) {
    struct TEX0 {
        unsigned long : 34;
        unsigned long TCC : 1;
        unsigned long TFX : 2;
        unsigned long : 18;
        unsigned long CSM : 1;
        unsigned long CSA : 5;
        unsigned long CLD : 3;
    };
    TEX0 *tex = (TEX0 *)&tex0;
    tex->TCC = tcc;
    tex->TFX = tfx;
    tex->CSM = 0;
    tex->CSA = 1;
    tex->CLD = 1;
    return tex0;
}

#endif
