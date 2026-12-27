#include "nakano/main.h"

void func_002265C8(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_002265E0(s32 vision) {
    switch (vision & 0xFF) {
        case 12:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            vtMovieAdr[2] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
        case 13:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            vtMovieAdr[2] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[6]);
            break;
        case 14:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[7]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[8]);
            break;
    }
}
