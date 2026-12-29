#include "nakano/main.h"

extern void nkKeyFrameSet(u32 *adr);

void nkSt05GimInit(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    if (GameGbl.playdemo_flag) {
        nkKeyFrameSet((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]));
        GameGbl.playdemo_time = 1800;
    }
}

void nkArea05GimInit(s32 vision) {
    switch (vision & 0xFF) {
        case 3:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 0:
        case 1:
        case 4:
        case 5:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            vtMovieAdr[1] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            vtMovieAdr[2] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            break;
    }
}
