#include "tk_rtti.h"
#include "tk_effects.h"
#include "sdk/ee_qword.h"

CBezierMan::CBezierMan() {
    unk800 = 8;
}

extern "C" {

void func_002F1BD0(CPartMan *man, s32 id);
s32 func_002F2C10(CPartMan *man);
s32 rand();
s32 func_002F1C48(CPartMan *man, s32 tick);

struct BezierVector {
    sceVu0FVECTOR v;

    f32 &operator[](s32 i) { return v[i]; }
    void operator=(const BezierVector &rhs) {
        ee_copy_qword_t6(v, rhs.v);
    }

    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
    }

    f32 Distance(const f32 &x, const f32 &y, const f32 &z) {
        f32 dx = v[0] - x;
        f32 dy = v[1] - y;
        f32 dz = v[2] - z;
        return sqrtf(dx * dx + dy * dy + dz * dz);
    }
};

struct BezierParticle {
    u8 unk00[6];
    u16 life;
    u8 unk08[8];
    BezierVector pos;
    RadioColor colors[2];
    u8 unk30[0x10];

    void SetColor(s32 index, const RadioColor &c) { colors[index] = c; }
};

static inline f32 BezierCoord(f32 a, f32 b, f32 c, f32 d, f32 t) {
    f32 u = 1.0f - t;
    return u * u * u * a + u * 3.0f * u * t * b + u * 3.0f * t * t * c + t * t * t * d;
}

struct BezierState {
    u8 base[sizeof(CPartMan)];
    BezierParticle parts[128];
    f32 size;
    f32 limit;
    RadioColor colors[4];
    BezierVector points[4];
};

struct BezierEmitter {
    void Start(CPart *part, BezierVector p, s32 flags, u16 mode, f32 size) {
        ee_copy_qword_t6((u8 *)part + 0x10, p.v);
        part->unk30 = size;
        part->unk03[1] = mode;
        part->age = 0;
        part->active = 1;
        part->unk03[0] = rand() % 255 + 1;
        part->unk03[2] = flags;
        *(f32 *)part->unk1C = 1.0f;
    }

    CPart *Emit(CPartMan *man, BezierVector point, u16 mode, f32 size) {
        s32 i = func_002F2C10(man);
        if (i != -1) {
            CPart *part = man->GetPart(i);
            Start(part, point, man->unk804, mode, size);
            return man->GetPart(i);
        }
        return NULL;
    }
};

static inline u8 BezierChannel(u8 from, u8 to, s32 i, s32 count) {
    s32 value = (to - from) * i / count + from;
    if (value > 255) value = 255;
    if (value < 0) value = 0;
    return value;
}

static inline RadioColor BezierColor(RadioColor from, RadioColor to, s32 i, s32 count) {
    RadioColor color;
    color.r = BezierChannel(from.r, to.r, i, count);
    color.g = BezierChannel(from.g, to.g, i, count);
    color.b = BezierChannel(from.b, to.b, i, count);
    color.a = BezierChannel(from.a, to.a, i, count);
    return color;
}

void func_002E5818(BezierState *man, s32 id) {
    CPartMan *base = (CPartMan *)man;
    func_002F1BD0(base, id);
    man->size = base->params->unk00[0];
    man->limit = base->params->unk00[1];
    man->points[0].Set(0.0f, 0.0f, 0.0f);
    man->points[1] = man->points[0];
    man->points[2] = man->points[1];
    man->points[3] = man->points[2];
    man->colors[0].Set(base->timing->unk00[0], base->timing->unk00[1], base->timing->unk00[2], base->timing->life);
    man->colors[1].Set(base->timing->unk10, base->timing->delay, base->timing->unk18[0], base->timing->unk18[1]);
    man->colors[2].Set(base->timing->unk18[2], base->timing->unk18[3], base->timing->unk18[4], base->timing->unk18[5]);
    man->colors[3].Set(base->timing->unk18[6], base->timing->unk18[7], base->timing->unk18[8], base->timing->unk18[9]);

    for (s32 i = 0; i < base->GetCount(); i++) {
        if (base->GetPart(i)->active) {
            base->GetPart(i)->active = 0;
        }
    }
    RadioColor color;
    for (s32 i = 0; i < 128; i++) {
        BezierParticle *part = (BezierParticle *)BezierEmitter().Emit(base, man->points[0], 0, man->size);
        if (part) {
            part->life = 0;
            color = BezierColor(man->colors[0], man->colors[2], i, 128);
            part->SetColor(0, color);
            color = BezierColor(man->colors[1], man->colors[3], i, 128);
            part->SetColor(1, color);
        }
    }
}

void func_002E5DB8(BezierState *man) {
    f32 distance = man->points[0].Distance(man->points[1][0], man->points[1][1], man->points[1][2]);
    distance += man->points[1].Distance(man->points[2][0], man->points[2][1], man->points[2][2]);
    distance += man->points[2].Distance(man->points[3][0], man->points[3][1], man->points[3][2]);
    if (distance <= man->limit) {
        distance = man->limit;
    }

    for (s32 i = 0; i < 128; ++i) {
        f32 t = man->limit / distance * i / 128.0f;
        man->parts[i].pos[0] = BezierCoord(man->points[0][0], man->points[1][0], man->points[2][0], man->points[3][0], t);
        man->parts[i].pos[1] = BezierCoord(man->points[0][1], man->points[1][1], man->points[2][1], man->points[3][1], t);
        man->parts[i].pos[2] = BezierCoord(man->points[0][2], man->points[1][2], man->points[2][2], man->points[3][2], t);
    }
}

s32 func_002E6048(CBezierMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    func_002F1C48(man, tick);
    func_002E5DB8((BezierState *)man);
    return 1;
}

f32 func_002E6080(f32 a, f32 b, f32 c, f32 d, f32 t) {
    return BezierCoord(a, b, c, d, t);
}

s32 func_002E60D8(CBezierMan *man) {
    return 128;
}

CPart *func_002E60E0(CBezierMan *man, s32 index) {
    return &man->parts[index].part;
}

extern DerivedTypeInfo D_665768;

TypeInfo *func_002E60F0() {
    if (!D_665768.name) {
        func_002F2E00();
        __rtti_si(&D_665768, "10CBezierMan", &D_665838);
    }
    return &D_665768;
}

}
