#include "tk_effect.h"
#include "tk_gif.h"

extern f32 sinTable[4096];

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
    void Init();
    void Execute(s32 tick);
    f32 CalcHeight(f32 x, f32 y, f32 *phase);
};

struct CWaveBase {
    s32 id;
    u8 unk04[0x2C];
    struct {
        u8 unk00[12];
        s32 life;
        u8 unk10[4];
        s32 delay;
    } *timing;
    struct {
        u8 unk00[12];
        f32 radius;
        f32 amplitude;
        f32 wavelength;
        f32 speed;
        u8 unk1C[8];
        f32 falloff;
    } *params;
    s32 age;
    u8 unk3C[0x7C0];

    virtual void Init(s32 id) = 0;
    virtual s32 Execute(s32 tick) = 0;
    virtual void Draw() = 0;
    virtual void SetParam(s32 mode) = 0;
    virtual void OnHeight(s32 i, s32 j, f32 phase) = 0;
};

struct CWave : CWaveBase {
    COneWave waves[4];
    u8 unk8C0[0x50];
    sceVu0FVECTOR origin;
    u32 columns;
    u32 rows;
    s32 vertical;
    f32 halfWidth;
    f32 halfHeight;
    f32 stepX;
    f32 stepY;
    f32 heights[38][38];

    s32 AddWave(f32 x, f32 y, f32 radius);
    void CalcAllWaveHeight();
    f32 GetGridHeight(s32 i, s32 j);
};

void COneWave::Init() {
    wavelength = 1.0f;
    active = 0;
    x = 0.0f;
    y = 0.0f;
    amplitude = 0.0f;
    distance = 0.0f;
    age = 0;
}

f32 COneWave::CalcHeight(f32 x, f32 y, f32 *phase) {
    f32 maxDist = radius;
    *phase = 0.0f;
    if (active) {
        f32 dx = this->x - x;
        f32 dy = this->y - y;
        f32 dist = sqrtf(dx * dx + dy * dy);
        if (dist >= maxDist) {
            return 0.0f;
        }
        *phase = distance - dist;
        if (*phase >= 0.0f) {
            s32 angle = (s32)(*phase * 4096.0f / wavelength) % 4096;
            f32 scale = falloff > 1.0f ? (falloff - dist) / falloff : 1.0f;
            return sinTable[angle] * amplitude * scale;
        }
    }
    return 0.0f;
}

void COneWave::Execute(s32 tick) {
    if (IsActive()) {
        distance += tick * speed;
        age += tick;
        amplitude = DecayedAmplitude();
        if (life > 0 && age > life) {
            active = 0;
        }
    }
}

s32 CWave::AddWave(f32 x, f32 y, f32 radius) {
    f32 amplitude = params->amplitude;
    f32 wavelength = params->wavelength;
    f32 speed = params->speed;
    x -= origin[0];
    y -= !vertical ? origin[2] : origin[1];
    if (radius == 0.0f) {
        radius = params->radius;
    }
    for (s32 i = 0; i < 4; i++) {
        if (!waves[i].active) {
            waves[i].wavelength = wavelength;
            waves[i].x = x;
            waves[i].y = y;
            waves[i].radius = radius;
            waves[i].speed = speed;
            waves[i].amplitude = amplitude;
            waves[i].falloff = params->falloff;
            s32 life = timing->life;
            waves[i].active = 1;
            waves[i].life = life;
            if (life > 0) {
                waves[i].decay = amplitude / life;
            } else {
                waves[i].decay = 0.0f;
            }
            waves[i].distance = 0.0f;
            waves[i].age = 0;
            return 1;
        }
    }
    return 0;
}

void CWave::CalcAllWaveHeight() {
    s32 i, j;
    for (j = 0; j < rows; j++) {
        for (i = 0; i < columns; i++) {
            heights[i + 1][j + 1] = 0.0f;
        }
    }

    for (s32 n = 0; n < 4; n++) {
        if (waves[n].IsActive()) {
            for (j = 0; j < rows; j++) {
                for (i = 0; i < columns; i++) {
                    f32 phase;
                    f32 height = waves[n].CalcHeight(stepX * i - halfWidth, stepY * j - halfHeight, &phase);
                    heights[i + 1][j + 1] += height;
                    OnHeight(i, j, phase);
                }
            }
        }
    }
}

extern "C" {

GifAD *func_002FBC80(GifPacket *packet) {
    return packet->Add(SCE_GS_TEXFLUSH);
}

GifAD *func_002FBD18(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX0_1);
}

GifAD *func_002FBDB0(GifPacket *packet) {
    return packet->Add(SCE_GS_ALPHA_1);
}

GifAD *func_002FBE48(GifPacket *packet) {
    return packet->Add(SCE_GS_CLAMP_1);
}

GifAD *func_002FBEE0(GifPacket *packet) {
    return packet->Add(SCE_GS_PRIM);
}

GifAD *func_002FBF78(GifPacket *packet, u16 prim, s32 vertices) {
    func_002E3C18(packet)->data = prim | 0x114;
    return packet->Begin<24, 0x3400000000008000UL, 0x531>(vertices);
}

GifAD *func_002FC038(GifPacket *packet) {
    return packet->Add(SCE_GS_TEST_1);
}

GifAD *func_002FC0D0(GifPacket *packet) {
    return packet->Add(SCE_GS_TEX1_1);
}

GifAD *func_002FC168(GifPacket *packet) {
    return packet->Add(SCE_GS_FBA_1);
}

}

f32 CWave::GetGridHeight(s32 i, s32 j) {
    return heights[i + 1][j + 1];
}

extern "C" {

void func_002FC228(CWave *wave, s32 i, s32 j, f32 phase) {
}

s32 func_002FC300(CWave *wave) {
    for (s32 i = 0; i < 4; i++) {
        if (wave->waves[i].active) {
            return 1;
        }
    }
    return 0;
}

}
