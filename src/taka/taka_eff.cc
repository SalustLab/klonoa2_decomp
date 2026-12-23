#include "taka.h"
#include "objwork.h"
#include "gbl.h"
#include "taka_spr.h"
#include "taka_mem.h"
#include "abe/ab_packet.h"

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

extern "C" void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);
extern "C" void sceVu0Normalize(sceVu0FVECTOR dst, sceVu0FVECTOR src);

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
};

typedef TakaEffectBase TakaEffect;

inline void *operator new(size_t size, TakaMemManager *manager) {
    return func_002DE5D0(size, manager);
}

struct TakaEffJishin2 : TakaEffectBase {
    TakaBillSprite sprites[8];
    s32 age[8];
    s32 current;
    s32 frame;

    TakaEffJishin2();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
};

struct TakaEffSphere : TakaEffectBase {
    sceVu0FVECTOR velocity[44];
    TakaBillSprite2 sprites[44];
    s16 age[44];
    s16 life[44];
    s32 current;
    s32 frame;

    TakaEffSphere();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
};

struct TakaEffRing : TakaEffectBase {
    TakaGenkiRing sprite;
    s32 frame;

    TakaEffRing();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
};

struct TakaEffBachi : TakaEffectBase {
    TakaBachi2 sprites[4];
    s32 frame;

    TakaEffBachi();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
};

struct TakaEffHitBit : TakaEffectBase {
    TakaHitBit sprite;
    s32 frame;

    TakaEffHitBit();
    virtual void Init(s32 id);
    virtual void Main();
    virtual void AddPrim(TakaOT *ot);
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffHitBit;
    }
};

extern "C" void func_002DBBF8(TakaEffect *effect) {
    taka_Mem.Free(effect);
}

TakaEffJishin2::TakaEffJishin2() {
}

extern sceVu0FVECTOR D_3C0300[2];
extern TakaSprUV D_3C0368[8][2];

static inline u64 HitTex0(s32 index) {
    u64 tex = texinfo[CTexManager::m_instance.Index(index)].tex0;
    tex |= 1UL << 34;
    tex &= ~(3UL << 35);
    return tex;
}

extern "C" void func_002DBC90(TakaEffJishin2 *effect, s32 id) {
    IENV env;
    Get(&env, 388);
    u64 tex = HitTex0(388);
    for (s32 i = 0; i < 8; i++) {
        effect->sprites[i].alpha.Set(0, 2, 0, 1, 128);
        effect->sprites[i].points = D_3C0300;
        effect->sprites[i].tex = tex;
        s32 x = (i * 16 + (u16)env.x) * 16 + 8;
        s32 y = (u16)env.y * 16 + 8;
        for (s32 j = 0; j < 2; j++) {
            D_3C0368[i][j].Set(x, y);
            x += 16 * 16;
            y += 32 * 16;
        }
        effect->sprites[i].uv = D_3C0368[i];
        effect->age[i] = -1;
    }
    effect->type = 1;
    effect->frame = 0;
    effect->current = 0;
}

static inline f32 &GetX(sceVu0FVECTOR pos) {
    return pos[0];
}

static inline f32 &GetY(sceVu0FVECTOR pos) {
    return pos[1];
}

static inline f32 &GetZ(sceVu0FVECTOR pos) {
    return pos[2];
}

static inline f32 &GetW(sceVu0FVECTOR pos) {
    return pos[3];
}

extern "C" void func_002DBE80(TakaEffJishin2 *effect) {
    if (effect->param.ring.mode == 2) {
        effect->type = 0;
        return;
    }
    if (effect->param.ring.mode == 1) {
        s32 active = 0;
        for (s32 i = 0; i < 8; i++) {
            if (effect->age[i] != -1) {
                active = 1;
                break;
            }
        }
        if (!active) {
            effect->type = 0;
            return;
        }
    }

    f32 scale = effect->param.ring.size / 40.0f;
    if (!(effect->frame & 3) && !effect->param.ring.mode) {
        sceVu0CopyVector(effect->sprites[effect->current].pos, effect->pos);
        GetW(effect->sprites[effect->current].pos) = 1.0f;
        GetY(effect->sprites[effect->current].scale) = scale * 0.5f;
        effect->age[effect->current] = 0;
        effect->current = (effect->current + 1) % 8;
    }
    effect->frame++;

    for (s32 i = 0; i < 8; i++) {
        if (effect->age[i] >= 0) {
            if (effect->age[i] < 8) {
                GetY(effect->sprites[i].scale) = scale * (effect->age[i] * 0.0625f + 0.5f);
            } else {
                GetY(effect->sprites[i].scale) = scale * (1.0f - (effect->age[i] - 8) * (1.0f / 24.0f));
            }
            if (effect->age[i] >= 32) {
                effect->age[i] = -1;
            } else {
                ++effect->age[i];
            }
        }
    }
}

extern "C" void func_002DC068(TakaEffJishin2 *effect, TakaOT *ot) {
    for (s32 i = 0; i < 8; i++) {
        if (effect->age[i] >= 0) {
            ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
        }
    }
}

TakaEffSphere::TakaEffSphere() {
}

extern TakaSprUV D_3C0340[10];

void TakaEffSphere::Main() {
    s32 i;
    if (param.ring.mode == 2) {
        type = 0;
        return;
    }
    if (param.ring.mode == 1) {
        s32 active = 0;
        for (i = 0; i < 44; i++) {
            if (age[i] != -1) {
                active = 1;
                break;
            }
        }
        if (!active) {
            type = 0;
            return;
        }
    }

    if (frame % 3 == 0 && !param.ring.mode) {
        sceVu0FVECTOR v, dir;
        sceVu0CopyVector(sprites[current].pos, pos);
        v[0] = (rand() % 1000) - 500.0f;
        v[1] = (rand() % 1000) - 500.0f;
        v[2] = (rand() % 1000) - 500.0f;
        sceVu0Normalize(dir, v);
        dir[0] *= 400.0f;
        dir[1] *= 400.0f;
        dir[2] *= 400.0f;
        GetX(sprites[current].pos) += dir[0];
        GetY(sprites[current].pos) += dir[1];
        GetZ(sprites[current].pos) += dir[2];
        GetW(sprites[current].pos) = 1.0f;
        if ((sprites[current].uv - D_3C0340) / 2 >= 3) {
            life[current] = 90;
        } else {
            life[current] = (rand() & 31) + 96;
        }
        velocity[current][0] = -dir[0] / life[current];
        velocity[current][1] = -dir[1] / life[current];
        velocity[current][2] = -dir[2] / life[current];
        GetY(sprites[current].scale) = 1.0f;
        GetX(sprites[current].scale) = 1.0f;
        sprites[current].color.Set(128, 128, 128, 0);
        age[current] = 0;
        current = (current + 1) % 44;
    }
    frame++;

    for (i = 0; i < 44; i++) {
        if (age[i] >= 0) {
            GetX(sprites[i].pos) += velocity[i][0];
            GetY(sprites[i].pos) += velocity[i][1];
            GetZ(sprites[i].pos) += velocity[i][2];
            if (age[i] <= 16) {
                sprites[i].color.a = age[i] * 8;
            } else if (age[i] >= life[i] - 64) {
                sprites[i].color.a = (128 - age[i]) * 2;
            }
            if (age[i] >= life[i]) {
                age[i] = -1;
            } else {
                age[i]++;
            }
        }
    }
}

void TakaEffSphere::AddPrim(TakaOT *ot) {
    for (s32 i = 0; i < 44; i++) {
        if (age[i] >= 0) {
            ot->AddPrim(0, (TakaPrim *)&sprites[i]);
        }
    }
}

TakaEffRing::TakaEffRing() {
}

void TakaEffRing::Main() {
    if (param.ring.mode == 2) {
        type = 0;
        return;
    }
    if (param.ring.mode == 1) {
        if (sprite.color.a > 0) {
            sprite.color.a -= 4;
        } else {
            type = 0;
            return;
        }
    }
    sceVu0CopyVector(sprite.pos, pos);
    sprite.radius = param.ring.size;
}

extern "C" void func_002DCAE8(TakaEffRing *effect, TakaOT *ot) {
    ot->AddPrim(0, (TakaPrim *)&effect->sprite);
}

TakaEffBachi::TakaEffBachi() {
}

extern "C" void func_002E1E88(TakaBachi2 *spr);

extern "C" void func_002DCB80(TakaEffBachi *effect, s32 id) {
    effect->type = 4;
    for (s32 i = 0; i < 4; i++) {
        func_002E1E88(&effect->sprites[i]);
    }
    effect->finished = 0;
    effect->frame = 0;
}

extern "C" void func_002DCCB0(TakaEffBachi *effect, TakaOT *ot) {
    for (s32 i = 0; i < 4; i++) {
        ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
    }
}

TakaEffHitBit::TakaEffHitBit() {
}

extern "C" void func_002DCEA8(TakaEffHitBit *effect) {
    if (effect->param.stop) {
        effect->type = 0;
        return;
    }
    sceVu0CopyVector(effect->sprite.pos, effect->pos);
    if (effect->frame < 20) {
        effect->sprite.radius += 2.0f;
        effect->sprite.inner -= 2.0f;
        effect->sprite.color.a -= 6;
        effect->frame++;
    } else {
        effect->type = 0;
    }
}

extern "C" void func_002DCF28(TakaEffHitBit *effect, TakaOT *ot) {
    ot->AddPrim(0, (TakaPrim *)&effect->sprite);
}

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
    TakaEffectManager();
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

TakaEffectManager::TakaEffectManager() {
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
            effects[i]->AddPrim(&ot);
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

struct TakaEffHitJishin2 {
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffJishin2;
    }
};

struct TakaEffHitSphere {
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffSphere;
    }
};

struct TakaEffHitRing {
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffRing;
    }
};

struct TakaEffHitBachi {
    static TakaEffect *Create() {
        return new (&taka_Mem) TakaEffBachi;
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
