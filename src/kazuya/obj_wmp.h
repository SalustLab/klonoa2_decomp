#ifndef KZ_OBJ_WMP_H
#define KZ_OBJ_WMP_H

#include "kazuya.h"

typedef struct {
    s32 outline;
    s32 obj_no;
    s32 chr_no;
    s32 act_basic;
    s32 act_move;
    s32 act_decide;
    s32 act_clear;
    OBJWORK *objw;
    SFXOBJ *pObj;
    f32 *pos;
    f32 *rot;
    f32 *scale;
    s32 route_no;
    s32 route_len;
    s32 move_spd;
} OBJ_WMP_INFO;

extern OBJ_WMP_INFO *kzOWM_Get_Info(s32 obj_no);
extern void kzOWM_Set_Rot(s32 obj_no, sceVu0FVECTOR rot);
extern void kzOWM_Set_ActIp(s32 obj_no, s32 act_no);
extern void kzOWM_Start_Move(s32 obj_no, s32 route_no, s32 move_spd);

#endif
