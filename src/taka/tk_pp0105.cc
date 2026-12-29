extern "C" {
#include <libvu0.h>
}

#include "tk_rtti.h"
#include "tk_gif.h"
#include "tk_effects.h"
#include "tk_effect.h"
#include "sdk/ee_qword.h"

extern "C" {

GifAD *func_002F3260(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002F32F8(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002F3390(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002F3428(GifPacket *packet) {
    return packet->Add(SCE_GS_PABE);
}

GifAD *func_002F34C0(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

GifAD *func_002F3558(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXA);
}

GifAD *func_002F35F0(GifPacket *packet) {
    return packet->Add(SCE_GS_FRAME_1);
}

GifAD *func_002F3688(GifPacket *packet) {
    return packet->Add(SCE_GS_SCISSOR_1);
}

static inline void SetPoint(void *dst, const SmokeVector &point) {
    ee_copy_qword_t6(dst, point.vec);
}

void func_002F3720(CPp0105 *man, s32 mode) {
    SetPoint((u8 *)&man->part + 0x10, EffectParamObj.pos[0]);
    if (!mode) {
        s32 i;
        for (i = 0; i < 128; i++) {
            SetPoint(&man->points2[i], EffectParamObj.pos[0]);
        }
        for (i = 0; i < 4; i++) {
            SetPoint(&man->points[i], EffectParamObj.pos[0]);
        }
    } else {
        s32 i;
        for (i = 127; i > 0; i--) {
            ee_copy_qword_t6(&man->points2[i], &man->points2[i - 1]);
        }
        SetPoint(&man->points2[0], EffectParamObj.pos[0]);
        for (i = 0; i < 4; i++) {
            ee_copy_qword_t6(&man->points[i], &man->points2[i * 32]);
        }
    }
}

struct BezierState;
void func_002E5818(BezierState *man, s32 id);
s32 rand();

static inline void InitParticle(CPart *part, WaveVector pos, s32 flags, u16 mode, f32 size) {
    ee_copy_qword_t6((u8 *)part + 0x10, &pos);
    part->unk30 = size;
    part->unk03[1] = mode;
    part->age = 0;
    part->active = 1;
    part->unk03[0] = rand() % 255 + 1;
    part->unk03[2] = flags;
}

void func_002F3860(CPp0105 *man, s32 id) {
    func_002E5818((BezierState *)man, id);
    WaveVector pos(0, 0, 0);
    InitParticle(&man->part, pos, 1, 0, 2.0f);
    *(f32 *)man->part.unk1C = 1.0f;
    RadioColor *colors = (RadioColor *)((u8 *)&man->part + 0x20);
    colors[0].Set(128, 128, 128, 128);
    colors[1].Set(128, 128, 128, 32);
    man->part.life = 0;
}

extern DerivedTypeInfo D_665768;
TypeInfo *func_002E60F0();
extern DerivedTypeInfo D_665848;

TypeInfo *func_002F3960() {
    if (!D_665848.name) {
        func_002E60F0();
        __rtti_si(&D_665848, "7CPp0105", &D_665768);
    }
    return &D_665848;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002F39B0(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

void func_002F39B8(sceVu0FMATRIX m) {
    sceVu0UnitMatrix(m);
}

void func_002F39C0(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    vec[0] = x;
    vec[1] = y;
    vec[2] = z;
    vec[3] = w;
}

void func_002F39D8(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
