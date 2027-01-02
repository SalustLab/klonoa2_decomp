#ifndef AB_TRAIL_H
#define AB_TRAIL_H

#include <libvu0.h>
#include "types.h"
#include "abe/ab_packet.h"

struct TrailRegs {
    union {
        sceVu0IVECTOR rgba;
        CGifPacket::CData color;
    };
    union {
        sceVu0IVECTOR xyz;
        CGifPacket::CData position;
    };
    void SetADC(u32 adc) { position.word[3] = adc; }
    void Set(s32 r, s32 g, s32 b, s32 a) {
        rgba[0] = r;
        rgba[1] = g;
        rgba[2] = b;
        rgba[3] = a;
    }
    bool Valid(s32 *v) {
        return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0;
    }
    bool Visible(s32 *v) {
        return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00;
    }
};

struct TrailPoint {
    sceVu0FVECTOR v;
    operator f32 *() { return v; }
};

extern "C" sceVu0FMATRIX camrev;
extern "C" void func_002D9A38(f32 *, sceVu0FMATRIX, f32 *);
extern "C" void func_00243508(f32 *, f32 *, f32 *);
extern "C" void abVu0RotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR, s32);

struct TrailVertex {
    sceVu0IVECTOR v;
    TrailVertex() {}
    s32 *Data() { return v; }
    bool Valid() { return ((v[0] | v[1] | (v[2] >> 4)) >> 16) == 0; }
    bool Visible() { return v[0] > 0x6800 && v[0] < 0x9800 && v[1] > 0x7500 && v[1] < 0x8B00; }
};

struct TrailMatrix {
    struct Row {
        sceVu0FVECTOR v;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }
};

extern "C" void func_00276008(TrailVertex *&a, TrailVertex *&b);

static inline f32 *ProjectTrailPoint(sceVu0FVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    func_002D9A38(dst, matrix, src);
    return dst;
}

static inline f32 *TrailCross(sceVu0FVECTOR delta, sceVu0FVECTOR axis) {
    func_00243508(delta, delta, axis);
    return delta;
}

#endif
