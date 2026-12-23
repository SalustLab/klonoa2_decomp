#include "tk_partman.h"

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

CSsmkMan::CSsmkMan() {
    unk800 = 8;
    emitting = 0;
}

extern "C" s32 func_002F7198(CSsmkMan *man) {
    return 64;
}

extern "C" CPart *func_002F71A0(CSsmkMan *man, s32 index) {
    return &man->parts[index];
}

extern "C" void func_002F71B8(CSsmkMan *man) {
    man->emitting = 0;
}
