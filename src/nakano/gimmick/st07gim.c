#include "nakano/main.h"
#include "harada/hr_main.h"

void nkSt07GimInit(void) {
    u32 *pack = nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    hr_hpmk_init((u32 *)((u8 *)pack + pack[1]));
    hr_hpmk_init((u32 *)((u8 *)pack + pack[2]));
}

void func_00226370(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            break;
        case 1:
        case 2:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            vtMovieAdr[7] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
        case 3:
        case 5:
            vtMovieAdr[7] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
    }
}
