#ifndef TK_PARTMAN_H
#define TK_PARTMAN_H

#include "tk_tkeffect.h"

struct CPart {
    u16 age;
    s8 active;
    u8 unk03[3];
    u16 life;
    u8 unk08[0x10];
    f32 z;
    u8 unk1C[7];
    u8 alpha;
    u8 unk24[0xC];
    f32 unk30;

    CPart() {
        active = 0;
        age = 0;
        life = 0;
    }

    virtual s32 Execute(s32 tick);
    virtual void Draw();
};

struct CPartMan : CTkEffect {
    s32 unk800;
    s32 unk804;

    CPartMan() {
        unk800 = 8;
        unk804 = 0;
    }

    virtual void Init(s32 id);
    virtual CPart *GetPart(s32 index) = 0;
    virtual s32 GetCount() = 0;
};

#endif
