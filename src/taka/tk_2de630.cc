#include "taka_spr.h"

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

struct ElementParticles {
    sceVu0FVECTOR velocity[32];
    TakaBillSprite sprites[32];
    s32 age[32];
};

struct ElementEffect {
    s32 type;
    u8 unk04[0xC];
    sceVu0FVECTOR pos;
    s32 unk20;
    s32 flags;
    u8 unk28[0x28];
    ElementParticles particles;
    TakaBillSprite glow[3];
    u8 unk1220[0x10];
    s32 current;
    s32 frame;
};

struct VeilEffect {
    s32 type;
    u8 unk04[0xC];
    sceVu0FVECTOR pos;
    s32 unk20;
    s32 stop;
    u8 unk28[0x28];
    TakaBillSprite sprites[4];
    s32 age[4];
};

struct ElmColEffect {
    u8 unk00[0x50];
    TakaElmes sprites[4];
    u8 unk1D0[0x10];
    TakaBillSprite glow[3];
    u8 unk330[0x18];
    s32 active;
};

struct EngineSmokeEffect {
    u8 unk00[0x50];
    TakaSmoke sprites[20];
    s16 age[20];
};

struct BarrierEffect {
    s32 type;
    u8 unk04[0xC];
    sceVu0FVECTOR pos;
    s32 unk20;
    s32 stop;
    u8 unk28[0x28];
    TakaBarrier sprite;
    s32 frame;
};

extern "C" {

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002DE7C8(ElementParticles *particles, TakaOT *ot) {
    for (s32 i = 0; i < 32; i++) {
        if (particles->age[i] >= 0)
            ot->AddPrim(1, (TakaPrim *)&particles->sprites[i]);
    }
}

void func_002DE9D0(TakaBillSprite *sprites, TakaOT *ot) {
    for (s32 i = 0; i < 3; i++)
        ot->AddPrim(0, (TakaPrim *)&sprites[i]);
}

void func_002DF0E0(ElementEffect *effect, TakaOT *ot) {
    func_002DE7C8(&effect->particles, ot);
    func_002DE9D0(effect->glow, ot);
}

void func_002DF568(VeilEffect *effect, TakaOT *ot) {
    for (s32 i = 0; i < 4; i++) {
        if (effect->age[i] >= 0)
            ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
    }
}

void func_002DF6D0(TakaElmes *sprites, TakaOT *ot) {
    for (s32 i = 0; i < 4; i++)
        ot->AddPrim(0, (TakaPrim *)&sprites[i]);
}

void func_002DFBF0(ElmColEffect *effect, TakaOT *ot) {
    func_002DE9D0(effect->glow, ot);
    if (effect->active)
        func_002DF6D0(effect->sprites, ot);
}

void func_002E0280(EngineSmokeEffect *effect, TakaOT *ot) {
    for (s32 i = 0; i < 20; i++) {
        if (effect->age[i] >= 0)
            ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
    }
}

void func_002E0340(BarrierEffect *effect, s32 id) {
    effect->type = 20;
    effect->sprite.radius = 128.0f;
    effect->frame = 0;
    effect->sprite.angle = 0.0f;
}

void func_002E0360(BarrierEffect *effect) {
    if (effect->stop) {
        effect->type = 0;
        return;
    }
    sceVu0CopyVector(effect->sprite.pos, effect->pos);
    if (effect->frame >= 60)
        effect->sprite.angle = 3.1415927f;
    else
        effect->sprite.angle = effect->frame * 0.05235988f;
    effect->frame++;
}

void func_002E03D8(BarrierEffect *effect, TakaOT *ot) {
    ot->AddPrim(0, (TakaPrim *)&effect->sprite);
}

}
