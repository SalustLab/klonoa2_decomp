#ifndef HT_BCOMMON_H
#define HT_BCOMMON_H

#include "hato.h"

extern void htInitRand(s32 seed);
extern s32 htGetRand();
extern OBJWORK *htGetObjworkMem(s32 size);
extern void htDeleteObjwork(OBJWORK *objw);
extern void htHuttobiKlonoa(OBJWORK *objw, OBJWORK *klo, s32 rt_leng);
extern s32 htHitCheckKlonoaMe(sceVu0FVECTOR pos, f32 range);
extern s32 htHitCheckBalloonCmnC(sceVu0FVECTOR pos, f32 range);
extern s32 htCheckActEnd(SFXOBJ *sfx);
extern s32 htSearchKlonoa(OBJWORK *objw, s32 spd, s32 rt_max);
extern f32 htRotateRot(f32 org, f32 dd);
extern f32 htReviseRot(f32 now, f32 tar, f32 div);
extern s32 htCheckKloRtMuki(OBJWORK *objw, s32 cam, s32 prev_spd);
extern void htDrawModel2(OBJWORK *objw, SFXOBJ *sfx, sceVu0FVECTOR pos, sceVu0FVECTOR rot, f32 scale, s32 condition);
extern f32 htVec2RotY(sceVu0FVECTOR vec);
extern f32 htCalcHeightInter2SpdY(f32 y_st, f32 y_ed, f32 gg, s32 inter);
extern void htCalcRotTarget(sceVu0FVECTOR me_pos, sceVu0FVECTOR tar, sceVu0FVECTOR me_rot);
extern s32 htDeleteZakoCmn(void);
extern void htBezPointSet3(sceVu0FVECTOR *bez, sceVu0FVECTOR sta, sceVu0FVECTOR tar, f32 off1, f32 off2);

#endif
