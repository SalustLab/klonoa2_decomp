#ifndef OKZFL00_H
#define OKZFL00_H

#include "okanoyo.h"

typedef struct { // 0x100
    s16 xzdis;
    s16 ydis;
    u16 timer;
    u16 count;
    s16 flag;
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    void *movetbl;
    s16 look;
    s16 bomtimer;
    s32 motno;
    OBJWORK *prt;
    s32 seno[4];
    s32 sedat[4];
    OBJWORK *movebox;
    f32 gspd;
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    void *mp0;
    void *mp1;
    s16 tstatA;
    s16 tekipicA;
    s16 res0;
    s16 res1;
    s64 jumpspd;
    s64 juryoku;
    s64 otoM;
    s16 plc;
    s16 rtn;
    s32 mcn;
    s16 timer2;
    s16 pad0;
    s32 pad;
    sceVu0FVECTOR vec1;
    sceVu0FVECTOR vec2;
    sceVu0FVECTOR vec3;
    sceVu0FVECTOR tmp;
} ZAKO_WORK3;

typedef struct {
    s32 rno;
    s32 ofs;
    s32 mcn;
    s32 dummy;
    s32 time;
    s32 wait;
    s32 type;
    s16 ofsmove;
    s16 pad;
    s64 lno0;
    s64 lno1;
} FLY_RCOMMON;

extern void Fly00_Stop_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow);
extern void Fly00_Wait_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow);
extern void func_001F1358(OBJWORK *objw);

#endif
