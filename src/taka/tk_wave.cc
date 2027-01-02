#include "tk_rtti.h"
extern "C" {
#include <libvu0.h>
#include "nakano/camera.h"
}
#include "tk_wave.h"
#include "tk_sprbuffers.h"
#include "tk_wave_packet.h"
#include "taka_spr.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_geometry.h"
#include "sdk/ee_vu0_effects.h"

extern f32 sinTable[4096];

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

CWave::CWave() {
    columns = 32;
    rows = 32;
    halfWidth = 320.0f;
    halfHeight = 224.0f;
    stepX = 640.0f / columns;
    stepY = 448.0f / rows;
}

extern "C" void func_002E6860(CTkEffect *effect, s32 id);
extern "C" void func_002FA658(CWave *wave, WaveVector normal, WaveVector right, f32 radius);

extern "C" void func_002FA178(CWave *wave, s32 id) {
    WaveVector normal(0.0f, 1.0f, 0.0f);
    WaveVector right(1.0f, 0.0f, 0.0f);
    func_002E6860(wave, id);
    wave->vertical = wave->timing->unk00[0];
    wave->halfWidth = wave->Params()->halfWidth;
    wave->halfHeight = wave->Params()->halfHeight;
    s32 cols = wave->timing->unk00[1];
    if (cols < 2) {
        cols = 2;
    }
    if (cols > 36) {
        cols = 36;
    }
    wave->columns = cols;
    s32 rows = wave->timing->unk00[2];
    if (rows < 2) {
        rows = 2;
    }
    if (rows > 36) {
        rows = 36;
    }
    wave->rows = rows;
    wave->stepX = wave->halfWidth * 2.0f / (wave->columns - 1);
    wave->stepY = wave->halfHeight * 2.0f / (wave->rows - 1);
    for (s32 j = 0; j < 36; j++) {
        for (s32 i = 0; i < 36; i++) {
            wave->alpha[i][j] = 128;
        }
    }
    wave->unk24DC = 0;
    wave->frameMode = CWave::CopyFrame;
    switch (id) {
        case 1:
        case 2:
            normal.Set(0.0f, -1.0f, 0.0f);
            wave->unk24DC = 1;
            wave->SetOrigin();
            func_002FA658(wave, normal, right, wave->params->radius);
            wave->AddWave(EffectParamObj.pos[0][0], EffectParamObj.pos[0][2], wave->params->radius);
            break;
        case 3:
            wave->unk24DC = 1;
            right.Set(cosf(wave->Params()->unk28), 0.0f, sinf(wave->Params()->unk28));
            normal.Set(-sinf(wave->Params()->unk28), 0.0f, cosf(wave->Params()->unk28));
            wave->SetOrigin();
            func_002FA658(wave, normal, right, wave->params->radius);
            wave->AddWave(wave->origin[0], wave->origin[2], wave->params->radius);
            break;
        case 26:
        case 27:
        case 28:
        case 36:
        case 37:
            wave->frameMode = CWave::KeepFrame;
        case 25:
        case 30:
        case 34:
            normal.Set(0.0f, 0.0f, 1.0f);
            wave->SetOrigin();
            func_002FA658(wave, normal, right, wave->params->radius);
            if (id == 25) {
                wave->params->amplitude = EffectParamObj.eggWarpDeg;
                wave->params->speed = EffectParamObj.eggWarpSpeed;
            }
            if (id == 30) {
                wave->params->amplitude = wave->Params()->unk28;
                wave->params->speed = wave->Params()->unk2C;
                wave->AddWave(-140.0f, -60.0f, 400.0f);
                wave->params->amplitude = wave->Params()->unk28 * 1.3f;
                wave->params->speed = wave->Params()->unk2C * 1.2f;
                wave->AddWave(20.0f, -20.0f, 400.0f);
                break;
            }
            if (id == 34) {
                f32 speed = wave->params->speed;
                wave->params->speed = 1.9f;
                wave->AddWave(-180.0f, -60.0f, wave->params->radius);
                wave->params->speed = speed;
            }
            wave->AddWave(wave->origin[0], wave->origin[1], wave->params->radius);
            break;
    }
}

extern "C" void func_002F2FA8(sceVu0FMATRIX matrix);

struct WaveAxis {
    sceVu0FVECTOR vec;

    WaveAxis() {}
    WaveAxis(f32 x, f32 y, f32 z, f32 w) {
        func_002F2FE0((WaveVector *)vec, x, y, z, w);
    }

    void operator=(const WaveAxis &rhs) {
        ee_copy_qword_t6(vec, rhs.vec);
    }

    WaveAxis operator+(const WaveAxis &rhs) const {
        return WaveAxis(vec[0] + rhs.vec[0], vec[1] + rhs.vec[1], vec[2] + rhs.vec[2], vec[3]);
    }

    WaveAxis Cross(WaveVector &a, WaveVector &b) {
        ee_cross(vec, &a.x, &b.x);
        return *this;
    }
} __attribute__((aligned(16)));

struct WaveAxes {
    sceVu0FMATRIX matrix;

    void SetAxis(s32 col, WaveVector v) {
        matrix[col][0] = v.x;
        matrix[col][1] = v.y;
        matrix[col][2] = v.z;
    }
};

extern "C" void func_002FA658(CWave *wave, WaveVector normal, WaveVector right, f32 radius) {
    WaveAxis up;
    WaveAxes *axes = (WaveAxes *)(wave->unk8C4 + 12);

    func_002F2FA8(axes->matrix);
    up.Cross(normal, right);
    ee_normalize(&right.x, &right.x);
    ee_normalize(up.vec, up.vec);
    ee_normalize(&normal.x, &normal.x);
    axes->SetAxis(0, right);
    axes->SetAxis(1, *(WaveVector *)up.vec);
    axes->SetAxis(2, normal);
    axes->SetAxis(3, *(WaveVector *)wave->origin);
    for (u32 j = 0; j <= wave->rows + 1; j++) {
        for (u32 i = 0; i <= wave->columns + 1; i++) {
            wave->heights[i][j] = 0.0f;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        wave->waves[i].Init();
    }
}

s32 CWave::Execute(s32 tick) {
    if (tick <= 0) {
        return 1;
    }
    s32 elapsed = age + tick;
    age = elapsed < 0x3FFFFFFF ? elapsed : 0x3FFFFFFF;
    for (s32 i = 0; i < 4; i++) {
        waves[i].Execute(tick);
    }
    CalcAllWaveHeight();
    if (type == 25 && age > 16 && waves[0].amplitude <= 0.0f) {
        return 0;
    }
    if (type == 3 && age > timing->delay) {
        if (!EffectManObj.IsExistEffect(29)) {
            EffectManObj.AddEffect(29);
        }
    }
    return 1;
}

extern "C" {
GifAD *func_002E3888(GifPacket *packet);
GifAD *func_002E6550(GifPacket *packet);
GifAD *func_002E64B8(GifPacket *packet);
GifAD *func_002E6CF0(GifPacket *packet);
GifAD *func_002E4030(GifPacket *packet, u16 prim, s32 vertices);
}

struct WavePoint {
    sceVu0IVECTOR v;

    s32 &operator[](s32 n) { return v[n]; }

    SpriteXYZ XYZ() const {
        SpriteXYZ xyz;
        xyz.Set(v[0], v[1], v[2]);
        return xyz;
    }
};

// Same packed register view as the uploader at 0x002E44E0.
struct SpriteTex0 {
    u64 tbp : 14;
    u64 tbw : 6;
    u64 psm : 6;
    u64 tw : 4;
    u64 th : 4;
    u64 tcc : 1;
    u64 tfx : 2;
    u64 cbp : 14;
    u64 cpsm : 4;
    u64 csm : 1;
    u64 csa : 5;
    u64 cld : 3;
};

struct WaveVertex {
    SpriteColor color;
    TakaSprUV uv;
    u32 pad;
    SpriteXYZ xyz;
};

void CWave::CreateWavePacket(sceVu0IVECTOR *xyz0, sceVu0IVECTOR *xyz1,
                             sceVu0FVECTOR *uv0, sceVu0FVECTOR *uv1, s32 row) {
    func_002E3888(&packet);
    func_002E6550(&packet)->data = SCE_GS_SET_TEX0(0x1680, 10, 0, 10, 10, 1, 0, 0, 0, 0, 0, 0);
    ((SpriteAlpha *)func_002E64B8(&packet))->Set(0, 1, 0, 1, 0);
    func_002E6CF0(&packet)->data = SCE_GS_SET_CLAMP_1(2, 2, 0, 639, 0, 223);
    WaveVertex *out;
    if (frameMode) {
        out = (WaveVertex *)func_002E4030(&packet, 0, columns * 2);
    } else {
        out = (WaveVertex *)func_002E4030(&packet, 0x40, columns * 2);
    }
    // Interleave adjacent rows and displace screen UVs with the wave normals.
    WavePoint *p0 = (WavePoint *)xyz0;
    WavePoint *p1 = (WavePoint *)xyz1;
    s32 i;
    for (i = 0; i < columns; i++) {
        out->xyz = p0[i].XYZ();
        out->uv.Set(p0[i][0] - 0x6C00 + (s32)(uv0[i][0] * 1280.0f) > 0
                     ? p0[i][0] - 0x6C00 + (s32)(uv0[i][0] * 1280.0f) : 0,
                     p0[i][1] - 0x7900 + (s32)(uv0[i][1] * 1280.0f) > 0
                     ? p0[i][1] - 0x7900 + (s32)(uv0[i][1] * 1280.0f) : 0);
        out->color.Set(128, 128, 128, alpha[i][row]);
        out++;
        out->xyz = p1[i].XYZ();
        out->uv.Set(p1[i][0] - 0x6C00 + (s32)(uv1[i][0] * 1280.0f) > 0
                     ? p1[i][0] - 0x6C00 + (s32)(uv1[i][0] * 1280.0f) : 0,
                     p1[i][1] - 0x7900 + (s32)(uv1[i][1] * 1280.0f) > 0
                     ? p1[i][1] - 0x7900 + (s32)(uv1[i][1] * 1280.0f) : 0);
        out->color.Set(128, 128, 128, alpha[i][row]);
        out++;
    }
    // The optional second strip uses the wave texture and its own alpha.
    if (timing->unk10) {
        func_002E3888(&packet);
        SpriteTex0 *tex0 = (SpriteTex0 *)func_002E6550(&packet);
        *tex0 = *(SpriteTex0 *)&tex;
        if (frameMode) {
            ((SpriteAlpha *)func_002E64B8(&packet))->Set(0, 2, 0, 1, 0);
        } else {
            ((SpriteAlpha *)func_002E64B8(&packet))->Set(0, 2, 1, 1, 0);
        }
        out = (WaveVertex *)func_002E4030(&packet, 0x40, columns * 2);
        for (i = 0; i < columns; i++) {
            out->xyz = p0[i].XYZ();
            out->uv.Set((s32)((u << 4) + uv0[i][0] * 1023.0f + 1024.0f),
                        (s32)((v << 4) + uv0[i][1] * 1023.0f + 1024.0f));
            out->color.Set(128, 128, 128, timing->unk10);
            out++;
            out->xyz = p1[i].XYZ();
            out->uv.Set((s32)((u << 4) + uv1[i][0] * 1023.0f + 1024.0f),
                        (s32)((v << 4) + uv1[i][1] * 1023.0f + 1024.0f));
            out->color.Set(128, 128, 128, timing->unk10);
            out++;
        }
    }
}

struct WaveGrid {
    s32 Active(CWave *wave) {
        for (s32 i = 0; i < 4; i++) {
            if (wave->waves[i].active) {
                return 1;
            }
        }
        return 0;
    }
};

void CWave::CalcNorm(WaveVector *normal, s32 i, s32 j) {
    WaveAxis x, y;
    WaveAxis a, b;

    if (!WaveGrid().Active(this)) {
        normal->Set(0.0f, 0.0f, 0.0f);
        return;
    }
    f32 h0 = GetGridHeight(i, j);
    x.vec[0] = -stepX;
    x.vec[1] = 0.0f;
    x.vec[2] = GetGridHeight(i - 1, j) - h0;
    WaveVector *dy = (WaveVector *)y.vec;
    y.vec[0] = 0.0f;
    y.vec[1] = -stepY;
    y.vec[2] = GetGridHeight(i, j - 1) - h0;
    a.Cross(*dy, *(WaveVector *)x.vec);
    x.vec[0] = stepX;
    x.vec[1] = 0.0f;
    x.vec[2] = GetGridHeight(i + 1, j) - h0;
    y.vec[0] = 0.0f;
    y.vec[1] = stepY;
    y.vec[2] = GetGridHeight(i, j + 1) - h0;
    b.Cross(*dy, *(WaveVector *)x.vec);
    *(WaveAxis *)normal = a + b;
    ee_normalize(&normal->x, &normal->x);
}

extern "C" {
void func_002E4488(GifPacket *packet, sceDmaChan *channel);
GifAD *func_002E6420(GifPacket *packet);
GifAD *func_002E65E8(GifPacket *packet);
void func_002E69D0(CTkEffect *effect);
GifAD *func_002ED768(GifPacket *packet);
void func_002EDDD8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
void thunk_FUN_002eddd8(sceVu0FMATRIX dst, sceVu0FMATRIX src);
}

struct WaveScratch : SprBuffers {
    WaveScratch() { func_002F6688(this); }

    u128 *Current() { return buffers[current]; }

    void Swap() {
        if (++current > last) {
            current = first;
        }
    }
};

struct WaveMatrix {
    sceVu0FMATRIX matrix;

    WaveMatrix(sceVu0FMATRIX m) { func_002EDDD8(matrix, m); }
};

struct SpriteTexture {
    u8 unk[0x1C];
    u16 width, height;

    s32 Width() { return width; }
    s32 Height() { return height; }
};
extern "C" s32 func_002E44E0(SpriteTexture *texture, GifPacket *packet, s32 tbp, s32 cbp, u64 *tex0);

// 0x002FB534..0x002FB550 passes this GIM to the texture uploader.
// At +0x1C the size is 128x128, with 4-bit pixels from +0x20.
// The 8x2 RGBA palette at +0x2020 ends at sinTable (0x003D2CD0).
extern SpriteTexture D_3D0C60;

void CWave::Draw() {
    sceVu0FMATRIX matrix;
    WaveScratch scratch;
    f32 *pos = (f32 *)func_002F6710(&scratch, sizeof(sceVu0FVECTOR));
    sceVu0IVECTOR *xyz = (sceVu0IVECTOR *)func_002F6710(&scratch, 2 * columns * sizeof(sceVu0IVECTOR));
    WaveVector *normals = (WaveVector *)func_002F6710(&scratch, 2 * columns * sizeof(WaveVector));
    scratch.current = scratch.first = scratch.count;
    func_002F6710(&scratch, columns * 96 + 512);
    func_002F6710(&scratch, columns * 96 + 512);
    scratch.last = scratch.count - 1;

    if (!vertical) {
        WaveMatrix world(GameGbl.wsm);
        thunk_FUN_002eddd8(matrix, world.matrix);
        ee_apply_columns_v1_noreorder(matrix, ((WaveAxes *)(unk8C4 + 12))->matrix);
    } else {
        f32 z = GameGbl.cam.scr_z;
        GameGbl.cam.scr_z = origin[2];
        CamCalMatrix(&GameGbl.cam);
        WaveMatrix view(GameGbl.vsm);
        thunk_FUN_002eddd8(matrix, view.matrix);
        ee_apply_columns_v1_noreorder(matrix, ((WaveAxes *)(unk8C4 + 12))->matrix);
        GameGbl.cam.scr_z = z;
        CamCalMatrix(&GameGbl.cam);
    }

    pos[3] = 1.0f;
    sceGsSyncPath(0, 0);
    ((WavePacket *)&packet)->Begin(scratch.Current());
    if (frameMode) {
        func_002E69D0(this);
    }
    if (!unk24DC) {
        func_002E6420(&packet)->data = SCE_GS_SET_TEST_1(1, 0, 0, 1, 0, 0, 1, 1);
    }
    func_002E65E8(&packet)->data = 0x61;
    func_002ED768(&packet)->data = 0;
    if (timing->unk10) {
        SpriteTexture *surface = &D_3D0C60;
        func_002E44E0(surface, &packet, 0x3E40, 0x3E00, &tex);
        w = surface->Width();
        h = surface->Height();
        u = 0;
        v = 0;
        ((SpriteTex0 *)&tex)->tcc = 1;
        ((SpriteTex0 *)&tex)->tfx = 0;
    }
    ((WavePacket *)&packet)->End(0x8000);
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    func_002E4488(&packet, sceDmaGetChan(SCE_DMA_GIF));
    scratch.Swap();

    pos[1] = -halfHeight;
    for (s32 j = 0; j < rows; j++) {
        s32 row = (j % 2) * columns;
        pos[0] = -halfWidth;
        for (s32 i = 0; i < columns; i++) {
            pos[2] = GetGridHeight(i, j);
            ee_project_corner(xyz[row + i], matrix, pos);
            CalcNorm(&normals[row + i], i, j);
            pos[0] += stepX;
        }
        if (j) {
            s32 prev = ((j - 1) % 2) * columns;
            ((WavePacket *)&packet)->Begin(scratch.Current());
            CreateWavePacket(&xyz[prev], &xyz[row], (sceVu0FVECTOR *)&normals[prev],
                             (sceVu0FVECTOR *)&normals[row], j - 1);
            ((WavePacket *)&packet)->End(0x8000);
            sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
            func_002E4488(&packet, sceDmaGetChan(SCE_DMA_GIF));
            scratch.Swap();
        }
        pos[1] += stepY;
    }

    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
    ((WavePacket *)&packet)->Begin(scratch.Current());
    ((SpriteAlpha *)func_002E64B8(&packet))->Set(0, 1, 0, 1, 0);
    func_002E6CF0(&packet)->data = 0;
    func_002E65E8(&packet)->data = 0;
    ((WavePacket *)&packet)->End(0x8000);
    func_002E4488(&packet, sceDmaGetChan(SCE_DMA_GIF));
    sceDmaSync(sceDmaGetChan(SCE_DMA_GIF), 0, 0);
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

void func_002FC230(CWave *wave, s32 mode) {
    if (mode == 2) {
        if (!wave->vertical) {
            wave->AddWave(EffectParamObj.pos[0][0], EffectParamObj.pos[0][2], 0.0f);
        } else {
            wave->AddWave(EffectParamObj.pos[0][0], EffectParamObj.pos[0][1], 0.0f);
        }
    } else {
        if (wave->type != 25) {
            return;
        }
        if (EffectParamObj.isDestroy == 1) {
            for (s32 i = 0; i < 4; i++) {
                if (wave->waves[i].IsActive()) {
                    wave->waves[i].decay = wave->waves[i].amplitude / 30.0f;
                }
            }
            EffectParamObj.isDestroy = 0;
        } else {
            wave->AddWave(EffectParamObj.pos[0][0], EffectParamObj.pos[0][1], EffectParamObj.floatParam[0]);
        }
    }
}

s32 func_002FC300(CWave *wave) {
    for (s32 i = 0; i < 4; i++) {
        if (wave->waves[i].active) {
            return 1;
        }
    }
    return 0;
}

extern DerivedTypeInfo D_665928;

TypeInfo *func_002FC338() {
    if (!D_665928.name) {
        func_002E74F8();
        __rtti_si(&D_665928, "5CWave", &D_3FC8D0);
    }
    return &D_665928;
}

void func_002FC388(sceVu0FMATRIX m) {
    sceVu0UnitMatrix(m);
}

void func_002FC390(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    ee_copy_matrix_gpr(dst, src);
}

void func_002EDDD8(sceVu0FMATRIX dst, sceVu0FMATRIX src);

void func_002FC3B8(sceVu0FMATRIX dst, sceVu0FMATRIX src) {
    func_002EDDD8(dst, src);
}

void func_002FC3C0(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    vec[0] = x;
    vec[1] = y;
    vec[2] = z;
    vec[3] = w;
}

void func_002FC3D8(GifPacket *packet, sceDmaChan *channel) {
    u32 addr = (u32)packet->base;
    if (addr >= 0x70000000) {
        addr = (addr & 0x0FFFFFFF) | 0x80000000;
    }
    sceDmaSend(channel, (void *)addr);
}

}
