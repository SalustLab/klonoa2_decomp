#ifndef TAKA_EFF_BASE_H
#define TAKA_EFF_BASE_H

// Private to taka_eff.cc. Keep the declarations identical to taka_eff.h,
// which is also used by the particle effects in tk_2de630.cc.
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

    // This TU supplies the out-of-line copies of the three inline methods.
    // The virtual members above leave the base vtable external.
#pragma interface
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

#endif
