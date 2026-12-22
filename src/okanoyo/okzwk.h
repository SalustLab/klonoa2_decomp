#ifndef OKZWK_H
#define OKZWK_H

#include "okanoyo.h"

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

typedef struct {
    ZAKO_BORN zgene;
    WALK_COMMON walkpara;
} ZAKO_WALK01;

typedef struct {
    s16 tbl2;
    s16 ntbl2;
    s32 mcn_w;
    s16 m_cnt;
    s16 trno;
    s32 tmcn;
    s16 fwait;
    s16 inter;
    s32 yv0;
    s32 rnd_w;
    s16 pad0;
    s8 lno0;
    s8 lno1;
} FIRE_COMMON;

typedef struct {
    ZAKO_BORN zgene;
    FIRE_COMMON f_prm;
} ZAKO_WALK02;

typedef struct { // 0x30
    s16 tbl2;
    s16 ntbl2;
    s16 m_cnt;
    s16 trno;
    s32 tmcn;
    s16 time;
    s16 inter;
    f32 g;
    f32 x;
    f32 y;
    f32 z;
    s32 rndw;
    s32 rndh;
    s16 pad0;
    s16 live;
    s8 lno0;
    s8 lno1;
} FIRE_COMMON2;

typedef struct { // 0x58
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 juryoku;
    s16 wait;
    s16 jumphigh;
    s16 jumptime;
    s32 t_ypos;
    s16 target0;
    s16 target1;
    s32 pad0;
    FIRE_COMMON2 fire;
} ZAKO_WALK03;

typedef struct {
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 jumphigh;
    s16 wait;
    s16 mizo;
    s16 tachido;
    s32 t_ypos;
    s16 target0;
    s16 target1;
    s32 pad0;
} ZAKO_WALK04;

typedef struct {
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 juryoku;
    s16 wait;
    s16 jumphigh;
    s16 jumptime;
    s32 t_ypos;
    s16 target0;
    s16 target1;
    s32 pad0;
} ZAKO_WALK05;

typedef struct {
    ZAKO_BORN zgene;
    WALK_COMMON walkpara;
} ZAKO_WALK06;

typedef struct { // 0x58
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 juryoku;
    s16 wait;
    s16 jumphigh;
    s16 jumptime;
    s32 t_ypos;
    s16 target0;
    s16 target1;
    s32 pad0;
    FIRE_COMMON2 fire;
} ZAKO_WALK07;

typedef struct {
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 wait;
    s16 jyuryoku;
    s16 target0;
    s16 target1;
    s16 tbl2;
    s16 ntbl2;
} ZAKO_WALK08;

typedef struct {
    ZAKO_BORN zgene;
    WALK_COMMON walkpara;
    s32 lim0;
    s32 lim1;
    s32 spd0;
    s32 spd1;
} ZAKO_WALK10;

// Walk records in the retail tekidata table at 0x00394F00.
extern struct {
    u8 unk[0x20];
    ZAKO_WALK01 *zako_walk01;
    ZAKO_WALK02 *zako_walk02;
    ZAKO_WALK03 *zako_walk03;
    ZAKO_WALK04 *zako_walk04;
    ZAKO_WALK05 *zako_walk05;
    ZAKO_WALK06 *zako_walk06;
    ZAKO_WALK07 *zako_walk07;
    ZAKO_WALK08 *zako_walk08;
    ZAKO_WALK10 *zako_walk10;
} tekidata;

extern f32 _atan2(f32 y, f32 x);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkChkKloScope(s16 tbl, s16 ntbl, s16 res0, OBJWORK *objw);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void OkZBornMislSub(OBJWORK *objw, s32 trno, s32 tmcn, s32 cnt, f32 g, s32 time,
                           s32 itv, s32 rndw, s16 live, s32 type);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern void OkSetZakoNomJumpSpd(s16 jumphigh, s16 jumptime, f32 *jumpspd, f32 *juryoku);
extern s32 OkGetKlomcn(void);
extern s32 OkSeCheck(OBJWORK *objw, s32 se_no);
extern void abSetBoardEffectA(sceVu0FVECTOR posi, sceVu0FVECTOR normal, s32 material);

#endif
