#include "taka.h"
#include "objwork.h"
#include "gbl.h"
#include "tk_gif.h"
#include "taka_mem.h"

extern "C" void *getmem(s32 bytes);
extern "C" void *func_002DE5D0(u32 bytes, TakaMemManager *manager);

struct TakaPrim;

class TakaOT {
    TakaPrim **table;
    s32 size;

public:
    TakaOT();
    void Create(s32 count);
    void Clear();
    void AddPrim(s32 index, TakaPrim *prim);
    void Draw(GifPacket *packet);
    void Release();
};

class TakaEffect {
public:
    s32 type;
    s32 uid;
    u8 unk08[8];
    sceVu0FVECTOR pos;
    u8 unk20[0x20];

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
    GifPacket packet;
    u8 unkA8[8];
    TakaOT ot;
    u8 unkB8[8];
    s32 nextUid;

public:
    s32 lastUid;
    OBJWORK *objw;

    template<class T> s32 CreatePtEff(s32 id) {
        lastUid = nextUid;
        return CreateEff<T>(id);
    }
    void Init();
    void Draw();
    void Release();
    template<class T> s32 CreateEff(s32 id);
    void ReleaseEff(s32 uid);
    void Clear();
    TakaEffect *GetWork(s32 uid);
    s32 IsAlive(s32 uid);
    void Main();
};

extern TakaEffectManager taka_effman;

void TakaEffectManager::Init() {
    for (s32 i = 31; i >= 0; i--) {
        effects[i] = NULL;
    }
    nextUid = 1;
    lastUid = 1;
    ot.Create(32);
    GifPacket *p = &packet;
    p->pos = 1;
    p->base = (GifAD *)0x70000000;
    p->unkC = 0x70000000;
    p->size = 0;
    p->tag = NULL;
    p->loops = 0;
    objw = NULL;
}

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

void TakaEffectManager::Draw() {
    ot.Clear();
    for (s32 i = 0; i < 32; i++) {
        if (effects[i]) {
            effects[i]->Draw(&ot);
        }
    }
    ot.Draw(&packet);
}

void TakaEffectManager::Release() {
    Clear();
    ot.Release();
    if (objw) {
        objw->stat0 = 0;
        objw = NULL;
    }
    taka_Mem.Free(this);
}

// Each factory passes its allocation straight to the retail constructor.
// CreateEff checks the constructor result, not the allocation.
extern "C" TakaEffect *func_002DBC08(void *mem);

struct TakaEffHitJishin2 {
    static TakaEffect *Create() {
        return func_002DBC08(func_002DE5D0(0x400, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DC0D8(void *mem);

struct TakaEffHitSphere {
    static TakaEffect *Create() {
        return func_002DC0D8(func_002DE5D0(0x1710, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DC8F0(void *mem);

struct TakaEffHitRing {
    static TakaEffect *Create() {
        return func_002DC8F0(func_002DE5D0(0xC0, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DCAF8(void *mem);

struct TakaEffHitBachi {
    static TakaEffect *Create() {
        return func_002DCAF8(func_002DE5D0(0x4E0, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DCD10(void *mem);

struct TakaEffHitBit {
    static TakaEffect *Create() {
        return func_002DCD10(func_002DE5D0(0xC0, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DEA30(void *mem);

struct TakaEffElement {
    static TakaEffect *Create() {
        return func_002DEA30(func_002DE5D0(0x1240, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DF120(void *mem);

struct TakaEffVeil {
    static TakaEffect *Create() {
        return func_002DF120(func_002DE5D0(0x230, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DF730(void *mem);

struct TakaEffElmCol {
    static TakaEffect *Create() {
        return func_002DF730(func_002DE5D0(0x350, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002DFC48(void *mem);

struct TakaEffEngineSmoke {
    static TakaEffect *Create() {
        return func_002DFC48(func_002DE5D0(0xAA0, &taka_Mem));
    }
};

extern "C" TakaEffect *func_002E02F0(void *mem);

struct TakaEffBarrier {
    static TakaEffect *Create() {
        return func_002E02F0(func_002DE5D0(0x190, &taka_Mem));
    }
};

template<class T>
s32 TakaEffectManager::CreateEff(s32 id) {
    s32 uid = 0;
    s32 i;
    for (i = 0; i < 32 && effects[i]; i++) {
    }
    if (i >= 32) {
        return 0;
    }
    TakaEffect *effect = T::Create();
    if (effect) {
        uid = nextUid;
        effect->uid = uid;
        nextUid++;
        effect->Init(id);
        effects[i] = effect;
    }
    return uid;
}

extern "C" {

void taka_EffInit(OBJWORK *objw) {
    void *heap = getmem(0x2000);
    taka_Mem.InitHeap(heap, 0x2000);
    taka_effman.Init();
    taka_effman.objw = objw;
}

s32 taka_EffCreate(s32 type) {
    switch (type) {
        case 1:
            return taka_effman.CreateEff<TakaEffHitJishin2>(0);
        case 2:
            return taka_effman.CreateEff<TakaEffHitSphere>(0);
        case 3:
            return taka_effman.CreateEff<TakaEffHitRing>(0);
        case 4:
            return taka_effman.CreateEff<TakaEffHitBachi>(0);
        case 5:
            return taka_effman.CreateEff<TakaEffHitBit>(0);
        case 6:
            return taka_effman.CreatePtEff<TakaEffElement>(0);
        case 7:
            return taka_effman.CreatePtEff<TakaEffElement>(1);
        case 8:
            return taka_effman.CreatePtEff<TakaEffElement>(2);
        case 9:
            return taka_effman.CreatePtEff<TakaEffElement>(3);
        case 10:
            return taka_effman.CreatePtEff<TakaEffElement>(4);
        case 11:
            return taka_effman.CreatePtEff<TakaEffElement>(5);
        case 12:
            return taka_effman.CreatePtEff<TakaEffElement>(6);
        case 13:
            return taka_effman.CreatePtEff<TakaEffElement>(7);
        case 14:
            return taka_effman.CreatePtEff<TakaEffVeil>(0);
        case 15:
            return taka_effman.CreatePtEff<TakaEffElmCol>(0);
        case 16:
            return taka_effman.CreatePtEff<TakaEffElmCol>(1);
        case 17:
        case 18:
            return taka_effman.CreatePtEff<TakaEffElmCol>(2);
        case 19:
            return taka_effman.CreatePtEff<TakaEffEngineSmoke>(0);
        case 20:
            return taka_effman.CreatePtEff<TakaEffBarrier>(0);
        default:
            return 0;
    }
}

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

void taka_EffDraw() {
    taka_effman.Draw();
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);
OBJWORK *htSetTakaEffect();
s32 freemem(void *ptr);

OBJWORK *taka_SetPtEffect(s32 id) {
    OBJWORK *objw;
    if (((GameGbl.vision >> 8) & 0xFF) != 27) {
        objw = htSetTakaEffect();
        if (!objw) {
            return NULL;
        }
    } else {
        objw = taka_effman.objw;
    }

    switch (id) {
        case 30:
        case 90:
            taka_EffCreate(6);
            break;
        case 88:
            taka_EffCreate(8);
            break;
        case 89:
            taka_EffCreate(10);
            break;
        case 108:
            taka_EffCreate(12);
            break;
        case 102:
        case 105:
            taka_EffCreate(7);
            break;
        case 103:
            taka_EffCreate(9);
            break;
        case 104:
            taka_EffCreate(11);
            break;
        case 109:
            taka_EffCreate(13);
            break;
        case 106:
            taka_EffCreate(14);
            break;
        case 35:
            taka_EffCreate(15);
            break;
        case 36:
            taka_EffCreate(16);
            break;
        case 37:
            taka_EffCreate(17);
            break;
        case 38:
            taka_EffCreate(18);
            break;
        case 132:
            taka_EffCreate(19);
            break;
        case 55:
            taka_EffCreate(20);
            break;
        default:
            return NULL;
    }
    taka_effman.objw = objw;
    return objw;
}

void taka_DeletePtEffect() {
    if (((GameGbl.vision >> 8) & 0xFF) != 27) {
        taka_effman.Release();
        freemem(taka_Mem.base);
    } else {
        taka_effman.Clear();
    }
}

void taka_LocatePtEffect(OBJWORK *objw, sceVu0FVECTOR pos) {
    TakaEffect *effect = taka_EffGetWork(taka_effman.lastUid);
    if (effect) {
        sceVu0CopyVector(effect->pos, pos);
    }
}

}
