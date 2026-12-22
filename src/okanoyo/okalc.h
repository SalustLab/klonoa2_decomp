#ifndef OKALC_H
#define OKALC_H

#include "okanoyo.h"

typedef struct {
    ZAKO_BORN zgene;
    s16 pad0;
    s16 pad1;
    f32 juryoku;
    s16 time;
    s16 wait;
    s16 res0;
    s16 width;
    sceVu0FVECTOR posi;
    s64 lno0;
    s64 lno1;
} ZAKO_JALC00;

typedef struct {
    ZAKO_BORN zgene;
    s16 pad2;
    s16 pad3;
    s16 time;
    s16 wait;
    s16 width;
    s16 height;
    s16 pad0;
    s16 pad1;
    f32 ypos1;
    s32 juryoku;
    s32 pad5;
    s32 pad6;
    sceVu0FVECTOR posi;
    s64 lno0;
    s64 lno1;
} ZAKO_FALC00;

extern void SetTekiJump2(OBJWORK *teki, sceVu0FVECTOR pos, ZAKO_JALC00 *zakom, sceVu0FVECTOR g);
extern void SetTekiSpd(OBJWORK *teki, ZAKO_FALC00 *zakom, sceVu0FVECTOR g);

#endif
