#include "nakano/main.h"
#include "harada/hr_main.h"

void func_00226068(void) {
    u32 *pack = nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    hr_hpmk_init((u32 *)((u8 *)pack + pack[1]));
}

void nkArea02GimInit(s32 vision) {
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
    }
}
