#include "tk_rtti.h"
extern "C" {
#include <libvu0.h>
}
#include "tk_partman.h"
#include "tk_wave.h"
#include "tk_effect.h"
#include "sdk/ee_qword.h"
#pragma implementation "tk_warp.cc"

// Keep this definition in sync with tk_effects.h. AddEffect inlines the
// constructor, and this TU supplies the standalone copy at 0x002F9E00.
struct CWarpMan : CTkEffect {
    s32 unk800;
    s32 unk804;
    s32 unk808;
    s32 unk80C;
    sceVu0FVECTOR start;
    sceVu0FVECTOR end;

#pragma interface "tk_warp.cc"
    CWarpMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
};

#pragma interface ""
// The effect at +0x800 stays at the start while the one at +0x804 travels.
struct RadioColor {
    u8 r, g, b, a;
    f32 q;

    void Set(u8 red, u8 green, u8 blue, u8 alpha) {
        r = red;
        g = green;
        b = blue;
        a = alpha;
        q = 0.0f;
    }
};

struct WarpRadio : CPartMan {
    u8 parts[0x1800] __attribute__((aligned(16)));
    s32 emitting;
    s32 fadeOut;
    s32 spread;
    s32 life;
    f32 size;
    RadioColor colors[2];
    sceVu0FVECTOR origin;

    u32 Handle() { return (subId << 16) + id; }
};

struct WarpFlash : CTkEffect {
    RadioColor color, target;
    s32 fadeIn;
    s32 hold;
    s32 fadeOut;
};

struct WarpVector {
    sceVu0FVECTOR v;

    WarpVector(f32 x, f32 y, f32 z, f32 w) {
        func_002F2FE0((WaveVector *)v, x, y, z, w);
    }
    WarpVector operator-(const WarpVector &b) {
        return WarpVector(v[0] - b.v[0], v[1] - b.v[1], v[2] - b.v[2], v[3]);
    }
    WarpVector operator+(const WarpVector &b) {
        return WarpVector(v[0] + b.v[0], v[1] + b.v[1], v[2] + b.v[2], v[3]);
    }
};

struct WarpState : CTkEffect {
    WarpRadio *source;
    WarpRadio *moving;
    u32 sourceId;
    u32 movingId;
    WarpVector start;
    WarpVector end;
};

extern "C" void func_002E6860(CTkEffect *effect, s32 id);

// CWarpMan vtable at 0x003F2A38, Init and Execute at +0xC and +0x14.
extern "C" void func_002F99C0(WarpState *man, s32 id) {
    func_002E6860(man, id);
    man->source = man->moving = NULL;
    man->sourceId = 0;
    man->movingId = 0;
    ee_copy_qword_t6(man->start.v, SmokeVector(EffectParamObj.warpStartPos).vec);
    ee_copy_qword_t6(man->end.v, SmokeVector(EffectParamObj.warpEndPos).vec);
}

extern "C" s32 func_002F9A38(WarpState *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    s32 age = man->age + tick;
    man->age = age > 0x3FFFFFFF ? 0x3FFFFFFF : age;
    if (EffectManObj.IsExistSameEffect(man->sourceId)) {
        s32 spread = man->source->spread - man->timing->unk18[17];
        man->source->spread = spread < 4000 ? 4000 : spread;
    }
    if (EffectManObj.IsExistSameEffect(man->movingId)) {
        WarpVector delta = man->end - man->start;
        sceVu0ScaleVector(delta.v, delta.v, (f32)man->moving->age / man->timing->unk18[12]);
        ee_copy_qword_t6(man->moving->origin, (man->start + delta).v);
    }

    if (!man->source && man->age < man->timing->unk18[11]) {
        man->source = (WarpRadio *)EffectManObj.AddEffect(9);
        if (man->source) {
            man->sourceId = man->source->Handle();
            man->source->colors[0].Set(man->timing->unk00[0], man->timing->unk00[1],
                                       man->timing->unk00[2], man->timing->life);
            man->source->colors[1].Set(man->timing->unk10, man->timing->delay,
                                       man->timing->unk18[0], man->timing->unk18[1]);
            WarpRadio *source = man->source;
            EffectTiming *timing = man->timing;
            source->life = timing->unk18[2];
            source->spread = timing->unk18[3];
            ee_copy_vector_qword_t6(source->origin, man->start.v);
            source->size = man->params->unk00[0];
        }
    }
    if (man->age == man->timing->unk18[11]) {
        WarpFlash *flash = (WarpFlash *)EffectManObj.AddEffect(8);
        if (flash) {
            flash->target.Set(man->timing->unk18[4], man->timing->unk18[5],
                              man->timing->unk18[6], man->timing->unk18[7]);
            flash->fadeIn = man->timing->unk18[8];
            flash->hold = man->timing->unk18[9];
            flash->fadeOut = man->timing->unk18[10];
        }
        if (man->source) {
            man->source->emitting = 0;
        }
        man->moving = (WarpRadio *)EffectManObj.AddEffect(9);
        if (man->moving) {
            man->movingId = man->moving->Handle();
            man->moving->colors[0].Set(man->timing->unk18[13], man->timing->unk18[14],
                                       man->timing->unk18[15], man->timing->unk18[16]);
            man->moving->colors[1].Set(128, 128, 128, 64);
            man->moving->life = 30;
            man->moving->size = man->params->unk00[1];
            man->moving->fadeOut = 1;
            man->moving->spread = 0;
            ee_copy_qword_t6(man->moving->origin, man->start.v);
        }
    }

    if (man->age >= man->timing->unk18[11] + man->timing->unk18[12]) {
        if (man->moving) {
            man->moving->emitting = 0;
        }
        if (!EffectManObj.IsExistSameEffect(man->movingId)) {
            man->moving = NULL;
        }
        if (!EffectManObj.IsExistSameEffect(man->sourceId)) {
            man->source = NULL;
        }
        if (!man->moving && !man->source) {
            return 0;
        }
    }
    return 1;
}

CWarpMan::CWarpMan() {
    unk800 = 0;
    unk804 = 0;
}

extern "C" {

extern DerivedTypeInfo D_665918;

TypeInfo *func_002F9E50() {
    if (!D_665918.name) {
        func_002E74F8();
        __rtti_si(&D_665918, "8CWarpMan", &D_3FC8D0);
    }
    return &D_665918;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002F9EA0(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}

extern "C" void func_002F9EA8(sceVu0FVECTOR vec, f32 x, f32 y, f32 z, f32 w) {
    vec[0] = x;
    vec[1] = y;
    vec[2] = z;
    vec[3] = w;
}
