#ifndef TK_WAVE_H
#define TK_WAVE_H

#include "tk_tkeffect.h"

struct COneWave {
    s32 active;
    f32 amplitude;
    f32 wavelength;
    f32 x;
    f32 y;
    f32 radius;
    f32 speed;
    f32 decay;
    f32 falloff;
    u32 age;
    f32 distance;
    s32 life;

    s32 IsActive() { return active; }
    f32 DecayedAmplitude() {
        f32 height = amplitude - decay;
        return height < 0.0f ? 0.0f : height;
    }
    COneWave() { Init(); }
    void Init();
    void Execute(s32 tick);
    f32 CalcHeight(f32 x, f32 y, f32 *phase);
};

struct WaveVector;
extern "C" void func_002F2FE0(WaveVector *v, f32 x, f32 y, f32 z, f32 w);

struct WaveVector {
    f32 x, y, z, w;
    WaveVector(f32 x, f32 y, f32 z) {
        func_002F2FE0(this, x, y, z, 1.0f);
    }
    void Set(f32 x, f32 y, f32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
        w = 1.0f;
    }
} __attribute__((aligned(16)));

struct WaveParams {
    f32 x, y, z;
    f32 radius;
    f32 amplitude;
    f32 wavelength;
    f32 speed;
    f32 halfWidth;
    f32 halfHeight;
    f32 falloff;
    f32 unk28;
    f32 unk2C;
};

struct CWave : CTkEffect {
    COneWave waves[4];
    enum FrameMode { KeepFrame, CopyFrame } frameMode;
    u8 unk8C4[0x4C];
    sceVu0FVECTOR origin;
    u32 columns;
    u32 rows;
    s32 vertical;
    f32 halfWidth;
    f32 halfHeight;
    f32 stepX;
    f32 stepY;
    f32 heights[38][38];

    u8 alpha[36][36];
    s32 unk24DC;
    u64 tex;
    s32 w, h, u, v;

    WaveParams *Params() { return (WaveParams *)params; }
    void SetOrigin() {
        ((WaveVector *)origin)->Set(Params()->x, Params()->y, Params()->z);
    }
    CWave();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual void SetParam(s32 mode);
    virtual void OnHeight(s32 i, s32 j, f32 phase);
    s32 AddWave(f32 x, f32 y, f32 radius);
    // Draw at 0x2FB798 passes two pairs of rows (16-byte elements)
    // and the row index. CreateWavePacket reads XYZ and UV at 0x2FAAB4..0x2FAB3C.
    void CreateWavePacket(sceVu0IVECTOR *xyz0, sceVu0IVECTOR *xyz1,
                          sceVu0FVECTOR *uv0, sceVu0FVECTOR *uv1, s32 row);
    void CalcAllWaveHeight();
    void CalcNorm(WaveVector *normal, s32 i, s32 j);
    f32 GetGridHeight(s32 i, s32 j);
};

#endif
