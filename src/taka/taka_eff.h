#ifndef TAKA_EFF_H
#define TAKA_EFF_H

#include "taka_spr.h"
#include "taka_mem.h"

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

class TakaEffectBase {
public:
    s32 type;
    s32 uid;
    u8 unk08[8];
    sceVu0FVECTOR pos;
    union {
        struct {
            f32 size;
            s32 mode;
        } ring;
        sceVu0FVECTOR direction;
        s32 stop;
        struct {
            s32 unk20;
            s32 flags;
        } particle;
    } param;
    s32 finished;
    u8 unk34[0xC];

    virtual void Init(s32 id) = 0;
    virtual void Main() = 0;
    virtual void AddPrim(TakaOT *ot) = 0;
    virtual void Release();

    TakaEffectBase() {
        // Retail clears the work area immediately before the vptr at +0x40.
        memset(this, 0, 0x40);
    }

    s32 GetUid() { return uid; }
    s32 IsDead() {
        if (!type || uid <= 0) {
            return 1;
        }
        return 0;
    }

    void SetUid(s32 value);
    void SetType(s32 value);
    s32 GetType();
    TakaEffectBase *GetWork();
};

typedef TakaEffectBase TakaEffect;

inline void *operator new(size_t size, TakaMemManager *manager) {
    return func_002DE5D0(size, manager);
}

struct ElementParticles {
    sceVu0FVECTOR velocity[32];
    TakaBillSprite sprites[32];
    s32 age[32];
};

struct TakaEffElement : TakaEffectBase {
    ElementParticles particles;
    TakaBillSprite glow[3];
    u8 unk1220[0x10];
    s32 current;
    s32 frame;

    TakaEffElement();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffElement;
    }
};

struct TakaEffVeil : TakaEffectBase {
    TakaBillSprite sprites[4];
    s32 age[4];
    s32 unk220;

    TakaEffVeil();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffVeil;
    }
};

struct TakaEffElmCol : TakaEffectBase {
    TakaElmes sprites[4];
    u8 unk1D0[0x10];
    TakaBillSprite glow[3];
    u8 unk330[0x18];
    s32 active;

    TakaEffElmCol();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffElmCol;
    }
};

struct TakaEffEngineSmoke : TakaEffectBase {
    TakaSmoke sprites[20];
    s16 age[20];
    sceVu0FVECTOR velocity[20];
    sceVu0FVECTOR unkA80;
    s32 current;

    TakaEffEngineSmoke();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffEngineSmoke;
    }
};

#endif
