#ifndef TK_LINE_H
#define TK_LINE_H

#include "tk_tkeffect.h"

struct GifPacket;

struct CLine {
    u16 age;
    s8 active;
    s8 unk03;
    u16 life;
    sceVu0FVECTOR start;
    sceVu0FVECTOR end;
    struct {
        u8 r, g, b, a;
        f32 q;
    } colors[2];

    CLine();

    virtual s32 Execute(s32 tick);
    virtual void Draw(GifPacket *packet);
};

struct CLineMan : CTkEffect {
    u32 batchSize;
    s32 unk804;
    s32 unk808;

    CLineMan();

    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual void Draw();
    virtual CLine *GetLine(s32 index) = 0;
    virtual s32 GetCount() = 0;
};

extern "C" s32 func_002ECF00(CLineMan *man, s32 tick);

#ifndef TK_LINE_IMPLEMENTATION
// Derived effects inline the constructors emitted out of line in tk_line.cc.
#pragma interface
inline CLine::CLine() {
    active = 0;
    age = 0;
    life = 0;
    unk03 = 0;
}

inline CLineMan::CLineMan() {
    batchSize = 16;
}

#endif
#endif
