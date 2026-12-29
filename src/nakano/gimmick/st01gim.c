#include "nakano/main.h"

extern void nkKeyFrameSet(u32 *adr);

void nkSt01GimInit(void) {
    nkGimPackAdr = (u32 *)((u8 *)NakanoPackAdr + NakanoPackAdr[3]);
    if (GameGbl.playdemo_flag) {
        nkKeyFrameSet((u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[11]));
        GameGbl.playdemo_time = 1800;
    }
}

void nkArea01GimInit(s32 vision) {
    switch (vision & 0xFF) {
        case 0:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[5]);
            vtSprayAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[3]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 1:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[6]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 2:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[7]);
            vtSprayAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[4]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 3:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[8]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[2]);
            break;
        case 4:
            vtWaveAdr = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[9]);
            vtMovieAdr[6] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[1]);
            break;
        case 5:
            vtMovieAdr[0] = (u32 *)((u8 *)nkGimPackAdr + nkGimPackAdr[12]);
            break;
    }
}
