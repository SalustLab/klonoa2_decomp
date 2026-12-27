#include "nakano/main.h"

void func_00226838(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226850(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            vtMovieAdr[2] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            break;
        case 1:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
        case 2:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
        case 3:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
        case 4:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
    }
}
