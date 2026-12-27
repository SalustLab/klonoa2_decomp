#include "ab_util.h"
#include "abe/ab_random.h"

s32 MfifoOn = 0;

struct RandomTable;
extern RandomTable D_3BF2A0;
extern "C" void func_002DB928(RandomTable *, u32);

extern "C" void func_002D8558(s32 seed) {
    rndnum = seed;
    func_002DB928(&D_3BF2A0, SysGbl.irqc);
}
