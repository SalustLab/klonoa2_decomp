#include "nakano/main.h"

void func_00226BE8(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226C00(s32 vision) {
    if ((vision & 0xFF) == 1) {
        vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
    }
}
