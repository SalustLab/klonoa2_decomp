#include "nakano/main.h"

void func_00226740(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226758(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 1:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 2:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[7] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 3:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[6]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 4:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[7]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 5:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[8]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[9]);
            break;
        case 6:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[10]);
            break;
    }
}
