#include "okanoyo/okmain.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 wait;
    s32 pad0;
    s32 pad1;
    s32 pad2;
} EFCT_FIRE10;

extern struct {
    u8 unk0[0xB8];
    EFCT_FIRE10 *efct_fire10;
} tekidata;

extern void setZwalk00Jump(OBJWORK *objw);
extern void Born00ZBornCore(OBJWORK *objw);
extern void Born00ZStopCore(OBJWORK *objw);
extern void SetNextChildTarget(OBJWORK *objw, s32 stat, s32 rno, s32 mcn);
extern s32 Born00ChkChildCore(OBJWORK *objw);
extern void SetBalloonDownSpdTime(OBJWORK *objw, s32 time, f32 spd);
extern void SetBalloonDownSpdTimeDefault(OBJWORK *objw);
extern OBJWORK *OkGetOBJWORKS(s16 stat0, s32 start, s32 *next);

void OkSetZStatus(OBJWORK *objw, s32 stat) {
    if (objw->stat1 != 0x800) {
        return;
    }
    if (objw->bun0 != 1 && objw->bun0 != 5 && objw->bun0 != 6) {
        return;
    }
    if (stat != 2) {
        return;
    }
    objw->bun0 = stat;
    setZwalk00Jump(objw);
}

void OkSetZDie(OBJWORK *objw) {
    objw->hitram |= 1;
}

void OkSetZBorn(OBJWORK *objw) {
    Born00ZBornCore(objw);
}

void OkSetZRest(OBJWORK *objw) {
    Born00ZStopCore(objw);
}

void OkSetJChild(OBJWORK *objw, s32 stat, s32 rno, s32 mcn) {
    SetNextChildTarget(objw, stat, rno, mcn);
}

s32 OkChkJChild(OBJWORK *objw) {
    return Born00ChkChildCore(objw);
}

void OkSetBalloonSpdTme(OBJWORK *objw, s32 time, f32 spd) {
    SetBalloonDownSpdTime(objw, time, spd);
}

void OkReSetBalloonSpdTme(OBJWORK *objw) {
    SetBalloonDownSpdTimeDefault(objw);
}

void GetOkFire10PoseStat(OBJWORK *objw) {
    EFCT_FIRE10 *zakom = &tekidata.efct_fire10[objw->option];

    objw->reg1 = zakom->zgene.bake;
    objw->reg2 = zakom->zgene.nbake;
}

void GetOkFire10Data(OBJWORK *objw) {
    EFCT_FIRE10 *zakom = &tekidata.efct_fire10[objw->option];

    objw->reg0 = zakom->wait;
}

void OkBalloonDie(void) {
    OBJWORK *objw;
    s32 i = 0;

    while ((objw = OkGetOBJWORKS(2, i, &i)) != NULL) {
        if (objw->stat1 == 0 || objw->stat1 == 1) {
            objw->hitram |= 1;
        }
    }
}

void OkBalloonDieM(void) {
    OBJWORK *objw;
    HERO_WORK *herow = GameGbl.klonoa->work;
    s32 i = 0;

    while ((objw = OkGetOBJWORKS(2, i, &i)) != NULL) {
        if ((objw->stat1 == 0 || objw->stat1 == 1) && herow->mochifuku == objw) {
            ZAKO_WORK *zakow = objw->work;

            if (zakow->tekipic != 23 || objw->bun0 != 3) {
                objw->hitram |= 1;
            }
        }
    }
}

s32 OkFurorCnt(void) {
    return OkFurorLightCount;
}
