#include "tk_rtti.h"
#include "taka_eff.h"
#include "abe/ab_packet.h"

extern "C" void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

struct ElementTex0 {
    u64 : 34;
    u64 tcc : 1;
    u64 tfx : 2;
};

extern sceVu0FVECTOR D_3C03D0[2];
extern TakaSprUV D_3FC100[2];

extern "C" void func_002DE630(ElementParticles *particles) {
    s32 i;
    IENV env;
    Get(&env, 17);
    ElementTex0 tex = *(ElementTex0 *)&texinfo[CTexManager::m_instance.Index(17)].tex0;
    tex.tcc = 1;
    tex.tfx = 0;
    s32 y = env.y & 0xFFFF;
    s32 x = env.x & 0xFFFF;
    for (i = 0; i < 2; i++) {
        D_3FC100[i].u = (x << 4) + 8;
        D_3FC100[i].v = (y << 4) + 8;
        y = env.h - 1 + y;
        x = env.w - 1 + x;
    }
    for (i = 0; i < 32; i++) {
        particles->sprites[i].alpha.Set(0, 2, 0, 1, 128);
        particles->sprites[i].points = D_3C03D0;
        *(ElementTex0 *)&particles->sprites[i].tex = tex;
        particles->sprites[i].uv = D_3FC100;
        particles->age[i] = -1;
    }
}

extern "C" void func_002DE7C8(ElementParticles *particles, TakaOT *ot) {
    for (s32 i = 0; i < 32; i++) {
        if (particles->age[i] >= 0)
            ot->AddPrim(1, (TakaPrim *)&particles->sprites[i]);
    }
}

extern sceVu0FVECTOR D_3C03F0[3][2];
extern TakaSprUV D_3FC0F8[2];

extern "C" void func_002DE838(TakaBillSprite *sprites) {
    s32 i;
    IENV env;
    Get(&env, 16);
    ElementTex0 tex = *(ElementTex0 *)&texinfo[CTexManager::m_instance.Index(16)].tex0;
    tex.tcc = 1;
    tex.tfx = 0;
    s32 y = env.y & 0xFFFF;
    s32 x = env.x & 0xFFFF;
    for (i = 0; i < 2; i++) {
        D_3FC0F8[i].u = (x << 4) + 8;
        D_3FC0F8[i].v = (y << 4) + 8;
        y = env.h - 1 + y;
        x = env.w - 1 + x;
    }
    for (i = 0; i < 3; i++) {
        sprites[i].alpha.Set(0, 2, 0, 1, 128);
        sprites[i].points = D_3C03F0[i];
        sprites[i].uv = D_3FC0F8;
        *(ElementTex0 *)&sprites[i].tex = tex;
        sprites[i].test = (sprites[i].test & ~0x60000UL) | 0x20000;
    }
}

extern "C" void func_002DE9D0(TakaBillSprite *sprites, TakaOT *ot) {
    for (s32 i = 0; i < 3; i++)
        ot->AddPrim(0, (TakaPrim *)&sprites[i]);
}

TakaEffElement::TakaEffElement() {
}

extern "C" void func_002DEAE0(TakaEffElement *effect, s32 id) {
    func_002DE630(&effect->particles);
    func_002DE838(effect->glow);
    effect->type = 6;
    effect->current = effect->frame = 0;
    effect->glow[0].color.Set(128, 128, 128, 100);
    switch (id) {
    default:
    case 0:
    case 1:
        effect->glow[1].color.Set(40, 128, 40, 100);
        effect->glow[2].color.Set(40, 128, 40, 60);
        break;
    case 2:
    case 3:
        effect->glow[1].color.Set(100, 100, 20, 100);
        effect->glow[2].color.Set(100, 100, 20, 60);
        break;
    case 4:
    case 5:
        effect->glow[1].color.Set(128, 40, 40, 100);
        effect->glow[2].color.Set(128, 40, 40, 60);
        break;
    case 6:
    case 7:
        effect->glow[1].color.Set(100, 40, 100, 100);
        effect->glow[2].color.Set(100, 40, 100, 60);
        break;
    }
    effect->glow[0].scale[0] = effect->glow[0].scale[1] = 4.0f;
    effect->glow[2].scale[0] = effect->glow[2].scale[1] = 0.0f;
    if (id & 1) {
        effect->glow[0].color.a = 20;
        effect->glow[0].scale[0] = 1.0f;
        effect->glow[0].scale[1] = 1.0f;
        effect->param.particle.flags |= 1;
    }
}

extern "C" void func_002DF0E0(TakaEffElement *effect, TakaOT *ot) {
    func_002DE7C8(&effect->particles, ot);
    func_002DE9D0(effect->glow, ot);
}

TakaEffVeil::TakaEffVeil() {
}

extern "C" void func_002DF568(TakaEffVeil *effect, TakaOT *ot) {
    for (s32 i = 0; i < 4; i++) {
        if (effect->age[i] >= 0)
            ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
    }
}

extern "C" void func_002DF6D0(TakaElmes *sprites, TakaOT *ot) {
    for (s32 i = 0; i < 4; i++)
        ot->AddPrim(0, (TakaPrim *)&sprites[i]);
}

TakaEffElmCol::TakaEffElmCol() {
}

extern "C" void func_002DFBF0(TakaEffElmCol *effect, TakaOT *ot) {
    func_002DE9D0(effect->glow, ot);
    if (effect->active)
        func_002DF6D0(effect->sprites, ot);
}

TakaEffEngineSmoke::TakaEffEngineSmoke() {
}

extern "C" s32 rand();
extern "C" void func_002E0578(sceVu0FMATRIX m);

static inline f32 &GetX(sceVu0FVECTOR pos) {
    return pos[0];
}

static inline f32 &GetY(sceVu0FVECTOR pos) {
    return pos[1];
}

static inline f32 &GetZ(sceVu0FVECTOR pos) {
    return pos[2];
}

extern "C" void func_002DFF98(TakaEffEngineSmoke *effect) {
    if (effect->param.particle.flags) {
        effect->type = 0;
        return;
    }
    s32 i;
    for (i = 0; i < 20; i++) {
        if (effect->age[i] >= 0) {
            effect->age[i]++;
            GetX(effect->sprites[i].pos) += GetX(effect->velocity[i]);
            GetY(effect->sprites[i].pos) += GetY(effect->velocity[i]);
            GetZ(effect->sprites[i].pos) += GetZ(effect->velocity[i]);
            if (effect->age[i] >= 14) {
                effect->sprites[i].color.a = (20 - effect->age[i]) * 21;
            }
            if (effect->age[i] >= 20)
                effect->age[i] = -1;
        }
    }
    for (i = 0; i < 1; i++) {
        sceVu0FVECTOR rot;
        sceVu0FMATRIX m;
        sceVu0CopyVector(effect->sprites[effect->current].pos, effect->pos);
        rot[0] = ((rand() % 500) - 250.0f) * 1.5707964f / 900.0f;
        rot[1] = ((rand() % 500) - 250.0f) * 1.5707964f / 900.0f;
        func_002E0578(m);
        sceVu0RotMatrixX(m, m, rot[0]);
        sceVu0RotMatrixY(m, m, rot[1]);
        sceVu0ApplyMatrix(&GetX(effect->velocity[effect->current]), m, effect->unkA80);
        effect->age[effect->current] = 0;
        GetX(effect->velocity[effect->current]) *= 12.0f;
        GetY(effect->velocity[effect->current]) *= 12.0f;
        GetZ(effect->velocity[effect->current]) *= 12.0f;
        effect->sprites[effect->current].color.a = 128;
        effect->current = (effect->current + 1) % 20;
    }
}

extern "C" void func_002E0280(TakaEffEngineSmoke *effect, TakaOT *ot) {
    for (s32 i = 0; i < 20; i++) {
        if (effect->age[i] >= 0)
            ot->AddPrim(0, (TakaPrim *)&effect->sprites[i]);
    }
}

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

extern "C" void func_002E0340(BarrierEffect *effect, s32 id) {
    effect->type = 20;
    effect->sprite.radius = 128.0f;
    effect->frame = 0;
    effect->sprite.angle = 0.0f;
}

extern "C" void func_002E0360(BarrierEffect *effect) {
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

extern "C" void func_002E03D8(BarrierEffect *effect, TakaOT *ot) {
    ot->AddPrim(0, (TakaPrim *)&effect->sprite);
}

extern "C" {

extern DerivedTypeInfo D_6656B8;
extern const char D_3F1E28[]; // "14TakaEffBarrier"

TypeInfo *func_002E03E8() {
    if (!D_6656B8.name) {
        func_002DE2E8();
        __rtti_si(&D_6656B8, D_3F1E28, &D_3FC8C0);
    }
    return &D_6656B8;
}

extern DerivedTypeInfo D_665678;
extern const char D_3F1E40[]; // "18TakaEffEngineSmoke"

TypeInfo *func_002E0438() {
    if (!D_665678.name) {
        func_002DE2E8();
        __rtti_si(&D_665678, D_3F1E40, &D_3FC8C0);
    }
    return &D_665678;
}

extern DerivedTypeInfo D_6656A8;
extern const char D_3F1E58[]; // "13TakaEffElmCol"

TypeInfo *func_002E0488() {
    if (!D_6656A8.name) {
        func_002DE2E8();
        __rtti_si(&D_6656A8, D_3F1E58, &D_3FC8C0);
    }
    return &D_6656A8;
}

extern DerivedTypeInfo D_665698;
extern const char D_3F1E68[]; // "11TakaEffVeil"

TypeInfo *func_002E04D8() {
    if (!D_665698.name) {
        func_002DE2E8();
        __rtti_si(&D_665698, D_3F1E68, &D_3FC8C0);
    }
    return &D_665698;
}

extern DerivedTypeInfo D_665688;
extern const char D_3F1E78[]; // "14TakaEffElement"

TypeInfo *func_002E0528() {
    if (!D_665688.name) {
        func_002DE2E8();
        __rtti_si(&D_665688, D_3F1E78, &D_3FC8C0);
    }
    return &D_665688;
}

}
