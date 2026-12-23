#include "nakano/k_math.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"

typedef struct {
    s32 r_num;
    s32 r_pos;
    s32 r_clip[2];
    f32 height;
} wBLOWUP_DATA;

static wBLOWUP_DATA wbup0203[] = {
    { 1, 672, { 592, 752 }, -500.0f }
};

void func_00229458(OBJWORK *objw, HERO_WORK *herow) {
    wBLOWUP_DATA *kaze_dp = wbup0203;
    s32 rtcnt;
    f32 myposy;
    f32 yspeed;
    sceVu0FVECTOR posi;
    RT_WRK rtw;
    f32 fuwa;

    if (GameGbl.vision != 0x203) {
        return;
    }

    SetRouteNo(&rtw, kaze_dp->r_num);
    SetMichinori(&rtw, kaze_dp->r_pos << 12);
    MichiPosi(&rtw, posi);
    posi[1] = 0.0f;
    if (GetMichiNo(objw->rtw.rtp) != kaze_dp->r_num) {
        return;
    }

    rtcnt = objw->rtw.mcn >> 12;
    if (rtcnt >= kaze_dp->r_clip[0] && rtcnt <= kaze_dp->r_clip[1] && objw->posi[1] < 500.0f) {
        fuwa = (SysGbl.irqc & 0x3F) / 32.0f * M_PIf;
        fuwa = nkRadMask(fuwa);
        myposy = objw->posi[1];
        yspeed = kaze_dp->height - myposy;
        yspeed += _sin(fuwa) * 16.0f;
        if (yspeed < -8.0f) {
            yspeed = -8.0f;
        }
        if (objw->spd[1] > yspeed) {
            objw->spd[1] = yspeed;
            objw->bun0 = 2;
        }
    }
}
