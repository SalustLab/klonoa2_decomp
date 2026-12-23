#include "taka.h"
#include "objwork.h"

class TakaOT;

class TakaEffect {
public:
    s32 type;
    s32 uid;
    u8 unk08[0x38];

    virtual void Init(s32 id);
    virtual void Main();
    virtual void Draw(TakaOT *ot);
    virtual void Release();

    s32 GetUid() { return uid; }
    s32 IsDead() {
        if (!type || uid <= 0) {
            return 1;
        }
        return 0;
    }
};

class TakaEffectManager {
    TakaEffect *effects[32];
    u8 unk80[0x40];
    s32 nextUid;
    s32 unkC4;
    OBJWORK *objw;

public:
    void ReleaseEff(s32 uid);
    void Clear();
    TakaEffect *GetWork(s32 uid);
    s32 IsAlive(s32 uid);
    void Main();
};

extern TakaEffectManager taka_effman;

void TakaEffectManager::ReleaseEff(s32 uid) {
    if (uid < 0) {
        return;
    }
    for (s32 i = 0; i < 32; i++) {
        if (effects[i] && effects[i]->uid == uid) {
            effects[i]->Release();
            effects[i] = NULL;
            break;
        }
    }
}

void TakaEffectManager::Clear() {
    for (s32 i = 0; i < 32; i++) {
        if (effects[i]) {
            effects[i]->Release();
            effects[i] = NULL;
        }
    }
}

TakaEffect *TakaEffectManager::GetWork(s32 uid) {
    for (s32 i = 0; i < 32; i++) {
        if (effects[i] && effects[i]->uid == uid) {
            return effects[i];
        }
    }
    return NULL;
}

s32 TakaEffectManager::IsAlive(s32 uid) {
    for (s32 i = 0; i < 32; i++) {
        if (effects[i] && effects[i]->GetUid() == uid && !effects[i]->IsDead()) {
            return 1;
        }
    }
    return 0;
}

void TakaEffectManager::Main() {
    for (s32 i = 0; i < 32; i++) {
        if (effects[i]) {
            if (!effects[i]->IsDead()) {
                effects[i]->Main();
                if (!effects[i]->IsDead()) {
                    continue;
                }
            }
            effects[i]->Release();
            effects[i] = NULL;
        }
    }
}

extern "C" {

TakaEffect *taka_EffGetWork(s32 uid) {
    return taka_effman.GetWork(uid);
}

s32 taka_EffIsAlive(s32 uid) {
    return taka_effman.IsAlive(uid);
}

void taka_EffMain() {
    taka_effman.Main();
}

void taka_EffRelease(s32 uid) {
    taka_effman.ReleaseEff(uid);
}

}
