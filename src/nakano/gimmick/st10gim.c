#include "nakano/main.h"

void func_00226588(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_002265A0(s32 vision) {
    if ((vision & 0xFF) == 2) {
        vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
    }
}
