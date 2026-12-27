#include "nakano/main.h"

void func_00226B20(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226B38(s32 vision) {
    if ((vision & 0xFF) == 0) {
        vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
    }
}
