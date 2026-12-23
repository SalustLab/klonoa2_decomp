#include "tk_partman.h"

struct CPp2700Part : CPart {
    u8 unk38[0x28];

    virtual s32 Execute(s32 tick);
};

struct CPp2700Man : CPartMan {
    CPp2700Part parts[600] __attribute__((aligned(16)));

    CPp2700Man();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

CPp2700Man::CPp2700Man() {
    unk800 = 8;
}

extern "C" s32 func_002F53D8(CPp2700Man *man) {
    return 600;
}

extern "C" CPart *func_002F53E0(CPp2700Man *man, s32 index) {
    return &man->parts[index];
}
