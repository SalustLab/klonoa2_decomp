#include "tk_partman.h"

struct BezierPoint {
    f32 x, y, z, w;

    BezierPoint() {}
};

struct CBezierMan : CPartMan {
    struct {
        CPart part __attribute__((aligned(16)));
    } parts[128];
    f32 unk2810;
    f32 unk2814;
    u8 colors[4][8];
    // The distance calculations at 0x002E5DB8 use four control points at +0x2840.
    BezierPoint points[4] __attribute__((aligned(16)));

    CBezierMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

CBezierMan::CBezierMan() {
    unk800 = 8;
}

extern "C" {

s32 func_002F1C48(CPartMan *man, s32 tick);
void func_002E5DB8(CBezierMan *man);

s32 func_002E6048(CBezierMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    func_002F1C48(man, tick);
    func_002E5DB8(man);
    return 1;
}

f32 func_002E6080(f32 a, f32 b, f32 c, f32 d, f32 t) {
    f32 u = 1.0f - t;
    return u * u * u * a + u * 3.0f * u * t * b + u * 3.0f * t * t * c + t * t * t * d;
}

s32 func_002E60D8(CBezierMan *man) {
    return 128;
}

CPart *func_002E60E0(CBezierMan *man, s32 index) {
    return &man->parts[index].part;
}

}
