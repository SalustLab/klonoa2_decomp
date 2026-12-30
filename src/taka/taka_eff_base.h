#ifndef TAKA_EFF_BASE_H
#define TAKA_EFF_BASE_H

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

    TakaEffectBase();
    s32 IsDead();
    void SetUid(s32 value);
    void SetType(s32 value);
    s32 GetUid();
    s32 GetType();
    TakaEffectBase *GetWork();
};

typedef TakaEffectBase TakaEffect;

#endif
