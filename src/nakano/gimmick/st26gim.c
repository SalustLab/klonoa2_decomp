#include "nakano/main.h"
#include "harada/hr_main.h"

void func_00226BA0(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]));
}

void func_00226BC0(s32 vision) {
    if ((vision & 0xFF) == 1) {
        vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
    }
}
