#include "okanoyo/okio.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 rno;
    s32 mcn0;
    s32 mcn1;
    s32 spd;
} GIMM_BASE20;

typedef struct {
    u8 unk00[0x84];
    GIMM_BASE20 *gimm_base20;
    u8 unk88[0x58];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern HERO_WORK *OkGetKloWork(void);
extern s32 OkGetKlomcn(void);
extern s32 OkGetKlorno(void);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 no);

// G_Base20
void func_001C9508(OBJWORK *objw) {
    GIMM_BASE20 *gimv = &tekidata.gimm_base20[objw->option];
    ZAKO_COMMON *zakow = objw->work;
    HERO_WORK *klw = OkGetKloWork();
    s32 active = 0;
    s32 mcn;

    if (!objw->bun0) {
        zakow->flag2 = -1;
        objw->prty = 0x81;
        objw->reg0 = gimv->mcn0;
        objw->reg1 = gimv->mcn1;
        objw->reg2 = gimv->rno;
        objw->reg4 = gimv->spd;
        objw->reg5 = 0;
        objw->bun0++;
    }
    if (GameGbl.kloLife[0] == 0) {
        klw->miexspd = 0;
        klw->mispd_buf = 0;
        return;
    }
    mcn = OkGetKlomcn() >> 12;
    if (OkGetKlorno() == objw->reg2 && mcn > objw->reg0 && mcn < objw->reg1 && klw->yuka_hit == 2) {
        objw->reg5 = 1;
        active = 1;
    }
    if (active) {
        klw->miexspd = objw->reg4;
        klw->mispd_buf = objw->reg4;
    } else if (objw->reg5 == 1) {
        klw->miexspd = 0;
        objw->reg5 = 0;
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        if (objw->gimmick) {
            freemem(objw->gimmick);
            objw->gimmick = NULL;
        }
        OkKillObj(objw, NULL);
        return;
    }
    OkZSe(objw, zakow->tekipic);
}
