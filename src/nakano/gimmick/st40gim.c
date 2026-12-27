#include "nakano/main.h"

void func_00226D08(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226D20(s32 vision) {
    if ((vision & 0xFF) == 1) {
        vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
        vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
        vtMovieAdr[2] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
    }
}
