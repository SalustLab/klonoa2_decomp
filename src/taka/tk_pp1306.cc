#include "tk_partman.h"

struct CPp1306Part : CPart {
    u8 unk38[0x28];

    virtual s32 Execute(s32 tick);
};

struct CPp1306Man : CPartMan {
    CPp1306Part parts[2048] __attribute__((aligned(16)));

    CPp1306Man();
    virtual void Init(s32 id);
    virtual s32 Execute(s32 tick);
    virtual CPart *GetPart(s32 index);
    virtual s32 GetCount();
};

CPp1306Man::CPp1306Man() {
    unk800 = 8;
}

extern "C" s32 func_002F4260(CPp1306Man *man) {
    return 2048;
}

extern "C" CPart *func_002F4268(CPp1306Man *man, s32 index) {
    return &man->parts[index];
}
