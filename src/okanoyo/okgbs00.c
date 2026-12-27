#include "okanoyo/okio.h"
#include "nakano/route.h"
#include "nakano/objfunc.h"
#include "nakano/main.h"

typedef struct {
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 jumphigh;
    s16 jumptime;
    s16 mizo;
    u8 unk1A[6];
    s16 target0;
    s16 target1;
    s32 wait;
} GIMM_BASE00;

// G_Base00 indexes 0x28-byte records at tekidata + 0x74.
extern struct {
    u8 unk00[0x74];
    GIMM_BASE00 *gimm_base00;
    u8 unk78[0x68];
} tekidata;

// Retail keeps the platform's dist and distance at 0xD4 and 0xD8.
typedef struct {
    s16 xzdis;
    s16 ydis;
    u16 timer;
    u16 count;
    s16 flag;
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    u8 unk10[8];
    s32 motno;
    u8 unk1C[0x64];
    s32 id;
    u8 unk84[4];
    f32 jumpspd;
    u8 unk8C[4];
    f32 juryoku;
    u8 unk94[0x40];
    s32 wspd;
    s32 michinori;
} BASE00_WORK;

extern void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf);
extern s32 OkRouteHitEZ(OBJWORK *objw, s32 tekipic, s32 zwspd, s64 mcn);
extern s32 OkPolHit(OBJWORK *objw, s64 mcn, u32 *col, f32 *dy);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern s32 OkSetPosition(OBJWORK *objw);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkSetZakoNomJumpSpd(s16 jumphigh, s16 jumptime, f32 *jumpspd, f32 *juryoku);
extern void OkgimInit(OBJWORK *objw, s32 tekipic);
extern void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 tekipic, s32 spd);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern void OkHitKloFlick(OBJWORK *objw, HITTBL2 *hit);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *hit);
extern s32 OkDisappearChk(OBJWORK *objw);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE00_WORK *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZMot(OBJWORK *objw, s32 tekipic);

void WalkAndMapHit(OBJWORK *objw, ZAKO_COMMON *zakow) {
    zakow->michinori += zakow->wspd + objw->reg5;
    SetMichinori(&objw->rtw, zakow->michinori);
    if (objw->bun0 == 2) {
        MichiPosi(&objw->rtw, objw->posi);
    } else {
        OkMichiPosi2(&objw->rtw, objw->posi);
    }
}

void func_001C25C8(OBJWORK *objw, BASE00_WORK *zakow) {
    objw->reg3 = zakow->wspd + objw->reg5;
    zakow->michinori += objw->reg3;
    MichiMove(&objw->rtw, objw->reg3);
    if (objw->bun0 == 2) {
        MichiPosi(&objw->rtw, objw->posi);
    } else {
        OkMichiPosi2(&objw->rtw, objw->posi);
    }
}

void func_001C2650(OBJWORK *objw, BASE00_WORK *zakow) {
    GIMM_BASE00 *gimv = &tekidata.gimm_base00[objw->option];
    s32 dist, turn, mcn;
    s32 ret;

    turn = 0;
    dist = zakow->wspd * 30;
    mcn = zakow->michinori;

    if (zakow->wspd < 0 && gimv->target0 != -1 && ((mcn + dist) >> 12) < gimv->target0) {
        turn = 1;
    } else if (zakow->wspd > 0 && gimv->target1 != -1 && ((mcn + dist) >> 12) > gimv->target1) {
        turn = 1;
    }
    if (turn) {
        objw->reg5 -= zakow->wspd / 60;
    } else if (objw->reg5 != 0) {
        dist = objw->reg5;
        objw->reg5 += zakow->wspd / 60;
        if ((objw->reg5 ^ dist) < 0) {
            objw->reg5 = 0;
        }
    }
    ret = OkRouteHitEZ(objw, 22, zakow->wspd + objw->reg5, zakow->michinori);
    if (!ret) {
        return;
    }
    if (ret == 1) {
        zakow->wspd = -zakow->wspd;
        zakow->timer = -1;
        return;
    }
    switch (gimv->mizo) {
        case 0:
            zakow->wspd = -zakow->wspd;
            zakow->timer = -1;
            break;
        case 1:
            objw->spd[1] = -zakow->jumpspd;
            objw->spd[3] = -zakow->jumpspd;
            objw->bun0 = 3;
            zakow->flag |= 4;
            zakow->timer = -1;
            objw->reg5 = zakow->wspd;
            break;
        case 2:
        default:
            objw->spd[1] = 0.0001f;
            objw->bun0 = 3;
            zakow->flag |= 4;
            zakow->timer = -1;
            break;
    }
}

void func_001C2838(OBJWORK *objw, BASE00_WORK *zakow) {
    u32 col;
    f32 dy;
    s32 rtn;
    s32 hit;

    if (zakow->flag & 4) {
        objw->spd[1] += 0.25;
        zakow->flag &= ~4;
    }
    objw->spd[1] += zakow->juryoku;
    if (objw->spd[1] >= 8.0f) {
        objw->spd[1] = 7.99975f;
    }
    hit = OkPolHit(objw, zakow->michinori, &col, &dy);
    objw->freg4 = 0.0f;
    if (hit) {
        switch (col) {
            case 0xFFFF00:
                objw->freg4 = 1.0f;
                break;
            case 0xFF0000:
                objw->reg2 = -1;
                break;
            default:
                rtn = MichiBunki(&objw->rtw, objw->posi);
                if (rtn != -1) {
                    objw->rtw.rtp = GetMichiAdrs(rtn);
                    zakow->michinori = GetMichinori(&objw->rtw);
                }
                objw->spd[0] = objw->spd[2] = 0.0f;
                objw->posi[1] = dy;
                objw->spd[3] *= 0.5f;
                objw->spd[1] = objw->spd[3];
                objw->reg5 /= 2;
                if (objw->spd[1] > -zakow->juryoku) {
                    objw->bun0 = 2;
                    objw->spd[1] = 0.0f;
                    objw->reg5 = 0;
                } else {
                    objw->bun0 = 3;
                }
                zakow->timer = -1;
                break;
        }
    }
}

void func_001C29D0(OBJWORK *objw, BASE00_WORK *zakow) {
    objw->bun0 = 2;
    zakow->timer = -1;
    zakow->wspd = -zakow->wspd;
    objw->reg5 = -objw->reg5;
}

void func_001C2A00(OBJWORK *objw, BASE00_WORK *zakow) {
    GIMM_BASE00 *gimv = &tekidata.gimm_base00[objw->option];

    s32 wait = gimv->wait;
    if (zakow->timer > wait) {
        objw->bun0 = 2;
        zakow->timer = -1;
        zakow->wspd = -zakow->wspd;
        objw->reg5 = -objw->reg5;
    }
}

void func_001C2A60(OBJWORK *objw, s32 tekipic) {
    BASE00_WORK *parent = objw->work;
    OBJWORK *child = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    ZAKO_COMMON *zakow;

    if (child) {
        InitObjWork(child);
        child->stat0 = 3;
        child->stat1 = 0x800;
        child->work = getmem(0xC0);
        child->prim = getmem(0x100);
        zakow = child->work;
        child->reg6 = parent->id | 0x2000;
        child->reg7 = 0;
        child->posi[0] = objw->posi[0];
        child->posi[2] = objw->posi[2];
        child->posi[1] = objw->posi[1];
        child->posi[3] = 1.0f;
        child->option = -1;
        child->htblid = -1;
        zakow->flag2 = -1;
        zakow->flag3 = 0;
        zakow->tekipic = tekipic;
        zakow->res0 = 0;
        zakow->res1 = 0;
        zakow->xzdis = parent->xzdis;
        zakow->ydis = parent->ydis;
        zakow->mp0 = NULL;
        zakow->flag = 0;
        zakow->seno[0] = 0;
        zakow->seno[1] = 0;
        zakow->seno[2] = 0;
        zakow->seno[3] = 0;
        zakow->motno = 0;
        zakow->gmp = OkGetGimOBJWORK(objw->reg6);
        child->pad1 = 1;
    }
}

// The five callbacks at 0x003760E0 follow the platform's bun0 states.
static void (*G_Base00_MoveSub[])(OBJWORK *, BASE00_WORK *) = {
    NULL, func_001C29D0, func_001C2650, func_001C2838, func_001C2A00
};

void G_Base00(OBJWORK *objw) {
    GIMM_BASE00 *gimv = &tekidata.gimm_base00[objw->option];
    BASE00_WORK *zakow = objw->work;
    sceVu0FVECTOR pos;
    HITTBL2 *hit;
    s32 mcnbak, mcn;
    s32 turn;
    double dy;

    if (objw->bun0 == 0) {
        zakow->michinori = OkSetPosition(objw);
        objw->bun0 = 1;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        zakow->wspd = gimv->walkspd;
        OkSetZakoNomJumpSpd(gimv->jumphigh, gimv->jumptime, &zakow->jumpspd, &zakow->juryoku);
        objw->reg5 = 0;
        OkgimInit(objw, zakow->tekipic);
        MichiPosi(&objw->rtw, pos);
        dy = pos[1] - objw->posi[1];
        if (dy < 0.0) {
            dy = 0.0 - dy;
        }
        if (dy > 16.0) {
            objw->spd[1] = 0.0001f;
            objw->bun0 = 3;
            zakow->flag |= 4;
            zakow->wspd = -zakow->wspd;
            zakow->timer = 0;
        }
        GetMichiVec(&objw->rtw, objw->muki);
        GetMichiRotXY(objw->muki, objw->rot);
        objw->rot[0] = 0.0f;
        objw->reg2 = 0;
        zakow->motno = 0x80000000;
        objw->freg4 = 0.0f;
        objw->freg5 = 0.0f;
    }
    mcnbak = GetMichinori(&objw->rtw);
    G_Base00_MoveSub[objw->bun0](objw, zakow);
    if (objw->bun0 == 2 || objw->bun0 == 3) {
        turn = 0;
        if (zakow->wspd < 0 && gimv->target0 != -1 && (zakow->michinori >> 12) < gimv->target0) {
            turn = 1;
        } else if (zakow->wspd > 0 && gimv->target1 != -1 && (zakow->michinori >> 12) > gimv->target1) {
            turn = 1;
        }
        if (turn) {
            objw->bun0 = 4;
            zakow->timer = -1;
            objw->spd[1] = 0.0f;
        }
        func_001C25C8(objw, zakow);
    } else {
        objw->reg3 = 0;
    }
    hit = OkZakoDefHITTBL2(zakow->tekipic);
    OkHitKloFlick(objw, hit);
    OkBalloonHitCheck3(objw, hit);
    mcn = GetMichinori(&objw->rtw);
    OkgimHit(objw, objw->posi, zakow->tekipic, mcn - mcnbak);
    if (OkDisappearChk(objw) != -1 && objw->reg2 != -1) {
        zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
        OkPoseZako1(objw, zakow->flag2);
    } else {
        goto kill;
    }
    if (!objw->stat0) {
kill:
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        OkKillObj(objw, NULL);
        return;
    }
    OkZMot(objw, zakow->tekipic);
    objw->freg5 += objw->freg4;
    if (objw->freg4 != 0.0f) {
        objw->freg3 -= objw->freg5 * 4.0f;
    }
    objw->posi[1] += objw->spd[1] + objw->freg5;
    zakow->timer++;
}
