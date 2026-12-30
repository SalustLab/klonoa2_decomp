#include "tk_rtti.h"
#include "tk_line.h"
#include "tk_effect.h"
#include "gbl.h"
#include "sdk/ee_qword.h"

#pragma implementation "tk_wpole.cc"

// Keep these definitions in sync with tk_effects.h. AddEffect inlines
// construction and this TU supplies the standalone copy at 0x002FCA08.
struct CWpline : CLine {
    sceVu0FVECTOR velocity;
    f32 acceleration;

    virtual s32 Execute(s32 tick);
};

struct CWpoleMan : CLineMan {
    CWpline lines[1400] __attribute__((aligned(16)));
    sceVu0FVECTOR pos;

#pragma interface "tk_wpole.cc"
    CWpoleMan() {
        unk808 = 0;
    }

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CLine *GetLine(s32 index);
    virtual s32 GetCount();
};

#pragma interface ""

extern s32 D_3FC110;
extern s32 D_3FC8B4;

extern "C" void func_002ECE88(CLineMan *man, s32 id);

struct PoleVector {
    sceVu0FVECTOR v;

    void Set(f32 x, f32 y, f32 z) {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = 1.0f;
    }
};

extern "C" void func_002FC620(CWpoleMan *man, PoleVector position, PoleVector direction);

// CWpoleMan vtable at 0x003F2B60, Init and Execute slots at +0xC and +0x14.
extern "C" void func_002FC4F8(CWpoleMan *man, s32 id) {
    func_002ECE88(man, id);
    SmokeVector src(EffectParamObj.pos[0]);
    f32 *pos = man->pos;
    ee_copy_qword_t6(pos, src.vec);
    pos[3] = 1.0f;
    D_3FC8B4 = man->timing->delay;
}

extern "C" s32 func_002FC558(CWpoleMan *man, s32 tick) {
    if (!tick) {
        return 1;
    }
    D_3FC110 = (s32)(GameGbl.cam.scr_z / 6.0f);
    func_002ECF00(man, tick);
    if (man->unk808 < 1400) {
        PoleVector pos, dir;
        ee_copy_qword_t6(pos.v, man->pos);
        dir.Set(0.0f, 1.0f, 0.0f);
        func_002FC620(man, pos, dir);
    }
    return 1;
}

extern "C" s32 func_002FC9E8(CWpoleMan *man) {
    return 1400;
}

extern "C" CLine *func_002FC9F0(CWpoleMan *man, s32 index) {
    return &man->lines[index];
}

extern "C" {

extern DerivedTypeInfo D_6657F8;
TypeInfo *func_002EDC80();
extern DerivedTypeInfo D_665938;

TypeInfo *func_002FCA90() {
    if (!D_665938.name) {
        func_002EDC80();
        __rtti_si(&D_665938, "9CWpoleMan", &D_6657F8);
    }
    return &D_665938;
}

extern DerivedTypeInfo D_665948;

TypeInfo *func_002FCAE0() {
    if (!D_665948.name) {
        func_002EDD98();
        __rtti_si(&D_665948, "7CWpline", &D_3FC8D8);
    }
    return &D_665948;
}

void sceVu0CopyVector(sceVu0FVECTOR dst, sceVu0FVECTOR src);

void func_002FCB30(sceVu0FVECTOR dest, sceVu0FVECTOR src) {
    sceVu0CopyVector(dest, src);
}

}
