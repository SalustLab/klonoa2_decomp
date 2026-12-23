#ifndef TK_EFFECTS_H
#define TK_EFFECTS_H

#include "tk_line.h"
#include "tk_partman.h"
#include "tk_wave.h"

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

struct CRadioPart : CPart {
    u8 unk38[0x28];

    virtual s32 Execute(s32 tick);
};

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

struct CRadioMan : CPartMan {
    CRadioPart parts[64] __attribute__((aligned(16)));
    s32 emitting;
    s32 fadeOut;
    s32 spread;
    s32 life;
    f32 size;
    RadioColor colors[2];

    CRadioMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CPp1306Part : CPart {
    u8 unk38[0x28];

    virtual s32 Execute(s32 tick);
};

struct CPp1306Man : CPartMan {
    CPp1306Part parts[2048] __attribute__((aligned(16)));
    f32 offsets[512];

    CPp1306Man();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CPp2601Part : CPart {
    u8 unk38[0x18];

    virtual s32 Execute(s32 tick);
};

struct CPp2601Man : CPartMan {
    CPp2601Part parts[192] __attribute__((aligned(16)));

    CPp2601Man();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CPp2700Part : CPart {
    u8 unk38[0x28];

    virtual s32 Execute(s32 tick);
};

struct CPp2700Man : CPartMan {
    CPp2700Part parts[600] __attribute__((aligned(16)));
    f32 offsets[512];
    s32 emitted;

    CPp2700Man();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CSsmkPart : CPart {
    u8 unk38[0x18];

    virtual s32 Execute(s32 tick);
};

struct CSsmkMan : CPartMan {
    CSsmkPart parts[64] __attribute__((aligned(16)));

    s32 emitting;

    CSsmkMan();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CTone : CTkEffect {
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CScreen : CTkEffect {
    s32 r, g, b, a;

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CWarpMan : CTkEffect {
    s32 unk800;
    s32 unk804;
    s32 unk808;
    s32 unk80C;
    sceVu0FVECTOR start;
    sceVu0FVECTOR end;

    CWarpMan() {
        unk800 = 0;
        unk804 = 0;
    }
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
};

struct CFlash : CTkEffect {
    struct {
        u8 r, g, b, a;
        f32 q;
    } color, target;
    s32 fadeIn;
    s32 hold;
    s32 fadeOut;

    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CMirror : CTkEffect {
    s32 frame;
    s32 active;
    BezierPoint pos[4] __attribute__((aligned(16)));
    s32 width, height, u, v;
    u64 tex;

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CWline : CLine {
    sceVu0FVECTOR velocity;
    sceVu0FVECTOR acceleration;

    virtual s32 Execute(s32 tick);
};

struct CWsmkMan : CLineMan {
    CWline lines[256] __attribute__((aligned(16)));

    virtual s32 Execute(s32 tick);
    virtual void SetParam(s32 mode);
    virtual CLine *GetLine(s32 index);
    virtual s32 GetCount();
};

struct CWpline : CLine {
    sceVu0FVECTOR velocity;
    f32 acceleration;

    virtual s32 Execute(s32 tick);
};

struct CWpoleMan : CLineMan {
    CWpline lines[1400] __attribute__((aligned(16)));
    sceVu0FVECTOR pos;

    CWpoleMan() {
        unk808 = 0;
    }

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CLine *GetLine(s32 index);
    virtual s32 GetCount();
};

struct CSmokePart : CPart {
    u8 unk38[0x18];

    virtual s32 Execute(s32 tick);
};

struct CSmokeMan : CPartMan {
    CSmokePart parts[64] __attribute__((aligned(16)));

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void SetParam(s32 mode);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CFlamePart : CPart {
    u8 unk38[8];

    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CFlameMan : CPartMan {
    CFlamePart parts[2] __attribute__((aligned(16)));

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

struct CStartPlate : CWave {
    u64 plateTex;
    s32 plateU, plateV;
    s32 plateWidth, plateHeight;
    s32 state, duration, opacity;

    CStartPlate() {
        state = 0;
        duration = 0;
        opacity = 128;
    }
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual void OnHeight(s32 i, s32 j, f32 phase);
};

struct CPp0105 : CBezierMan {
    BezierPoint points2[128];
    CPart part;
    virtual void Init(s32 id);
};

struct CLoadPlate : CStartPlate {
    virtual s32 Execute(s32 tick);
    virtual void SetParam(s32 mode);
};

struct CTile : CTkEffect {
    virtual void Draw();
};

struct CBlur : CTkEffect {
    virtual void Init(s32 id);
    virtual void Draw();
};

#endif
