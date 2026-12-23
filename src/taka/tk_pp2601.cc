#include "tk_partman.h"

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

CPp2601Man::CPp2601Man() {
    unk800 = 8;
}

extern "C" s32 func_002F4A50(CPp2601Man *man) {
    return 192;
}

extern "C" CPart *func_002F4A58(CPp2601Man *man, s32 index) {
    return &man->parts[index];
}
