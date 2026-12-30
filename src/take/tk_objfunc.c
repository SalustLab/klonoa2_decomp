#include "take.h"

static void func_00219910(OBJWORK *objw);

static void (*D_3BAD10[])(OBJWORK *) = {
    NULL,
    func_00219910
};

// Slot 9 of nakanoObjJTbl at 0x00375C24 uses the same dispatch pattern as kzObjFunc.
void func_002198D8(OBJWORK *objw) {
    if (objw->stat1 != 0) {
        D_3BAD10[objw->stat1](objw);
    }
}

static void func_00219910(OBJWORK *objw) {
}
