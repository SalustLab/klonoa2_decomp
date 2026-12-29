#include "okanoyo/randmt.h"
#include "tk_effect.h"

extern f32 sinTable[4096];
SEffectParam EffectParamObj = {};

inline void *operator new(unsigned int, void *address) { return address; }

extern "C" {

// TkSetPpEffectParam (0x002FCDC0) copies a vector to EffectParamObj.pos[0].
void sceVu0CopyVector(sceVu0FVECTOR a0, sceVu0FVECTOR a1);
void func_002EA878(CEffectMan *man, s32 id);
void func_002FCE80(CEffectMan *man, s32 id);
void func_002FCE88(CEffectMan *man, s32 id);

void TkInit(u32 *dat_addr) {
    EffectManObj.Init(dat_addr);
    for (s32 i = 0; i < 4096; i++) {
        f32 angle = i * 2.0f * 3.141592f / 4096.0f;
        if (angle > 3.141592f) {
            angle -= 6.283184f;
        }
        sinTable[i] = sinf(angle);
    }
}

void TkMainLoop(s32 tick) {
    EffectManObj.MainLoop(tick);
}

s32 TkAddEffect(s32 id) {
    return EffectManObj.AddEffect(id) != NULL;
}

void func_002FCB60(s32 id) {
    if (EffectManObj.IsExistEffect(id)) {
        func_002FCE80(&EffectManObj, id);
    } else if (id != 25) {
        EffectManObj.AddEffect(id);
    }
}

void TkRemoveEffect(s32 id) {
    func_002EA878(&EffectManObj, id);
}

void TkRemoveAllEffect() {
    EffectManObj.RemoveAllEffect();
}

s32 TkIsExistEffect(s32 id) {
    return EffectManObj.IsExistEffect(id) != 0;
}

s32 ConvertIdFromHarada(s32 id) {
    switch (id) {
        case 19:
        case 20:
        case 21:
        case 22:
            return id - 8;
        case 100: return 5;
        case 99: return 4;
        case 101: return 19;
        case 40: return 15;
        case 56: return 20;
        case 91: return 1;
        case 92: return 2;
        case 57: return 3;
        case 110: return 21;
        case 134: return 30;
        case 137: return 31;
        case 138: return 32;
        case 140: return 33;
        case 141: return 34;
        case 98: return 35;
        default: return 39;
    }
}

s32 TkAddPpEffect(s32 id, sceVu0FVECTOR pos) {
    s32 effect = ConvertIdFromHarada(id);
    if (effect != 39) {
        sceVu0CopyVector(EffectParamObj.pos[0], pos);
        if ((effect == 2 || effect == 3) && EffectManObj.IsExistEffect(effect)) {
            sceVu0CopyVector(EffectParamObj.pos[0], pos);
            EffectManObj.SetParam(effect, 2);
            return 1;
        }
        if (EffectManObj.AddEffect(effect)) {
            func_002FCE88(&EffectManObj, effect);
            return 1;
        }
    }
    return 0;
}

void TkSetPpEffectParam(s32 id, sceVu0FVECTOR pos) {
    s32 effect = ConvertIdFromHarada(id);
    if (effect != 39) {
        sceVu0CopyVector(EffectParamObj.pos[0], pos);
        func_002FCE80(&EffectManObj, effect);
    }
}

void TkRemovePpEffect(s32 id) {
    s32 effect = ConvertIdFromHarada(id);
    if (effect != 39) {
        TkRemoveEffect(effect);
    }
}

extern class randMT commRandObj;

typedef class randMT CommonRandom;

void srandMT(u32 seed) {
    commRandObj.srand(seed);
}

u32 randMT() {
    return commRandObj.rand();
}

void func_002FCE58() {
    new (&commRandObj) CommonRandom;
}

void func_002FCE80(CEffectMan *man, s32 id) {
    man->SetParam(id, 1);
}

void func_002FCE88(CEffectMan *man, s32 id) {
    man->SetParam(id, 0);
}

}
