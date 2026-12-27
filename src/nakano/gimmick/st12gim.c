#include "nakano/main.h"
#include "harada/hr_main.h"

void func_002266A0(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    hr_hpmk_init((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]));
}

void func_002266C0(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 2:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 4:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 8:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
    }
}
