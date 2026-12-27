#include "nakano/main.h"

void func_002268D8(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_002268F0(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
        case 3:
        case 4:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 2:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[6]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
        case 8:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
    }
}
