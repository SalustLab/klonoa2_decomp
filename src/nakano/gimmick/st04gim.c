#include "nakano/main.h"
#include "harada/hr_main.h"

void nkSt04GimInit(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]));
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]));
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]));
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]));
}

void func_00226138(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
        case 3:
            vtMovieAdr[7] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[7]);
            break;
        case 11:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
        case 12:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            break;
        case 9:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[6]);
            break;
    }
}
