#include "nakano/main.h"

void func_00226C28(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
}

void func_00226C40(s32 vision) {
    switch (vision & 0xFF) {
        case 2:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 3:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 4:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 6:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
    }
}
