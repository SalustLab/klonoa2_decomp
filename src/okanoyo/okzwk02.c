#include "okanoyo/okzwk.h"
#include "okanoyo/okio.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"

extern s32 OkGetKloDefMcn(OBJWORK *objw);
extern s32 OkSetRouteNo(RT_WRK *rtw, s32 rtn);

s32 OkWalk02WalkCore(OBJWORK *objw, ZAKO_COMMON *zakow, s32 type) {
    f32 work;
    s32 mcn;
    s32 time;
    s32 ret = 0;

    time = zakow->tekipic == 49 ? 28 : 14;
    if (objw->reg6 != -1) {
        if (type == 1) {
            work = sinf(M_PIf * (zakow->count - time * 2) / (time * 2));
        } else {
            work = cosf(M_PIf * (zakow->count - time * 2) / (time * 2));
        }
        mcn = objw->reg1 * work;
        zakow->michinori = objw->reg7 + mcn;
        SetMichinori(&objw->rtw, objw->reg7);
        MichiMove(&objw->rtw, mcn);
        if (type == 1) {
            MichiPosi(&objw->rtw, objw->posi);
        } else {
            MichiPosiXZ(&objw->rtw, objw->posi);
        }
    } else {
        if (type == 1) {
            work = sinf(M_PIf * (zakow->count - time * 2) / (time * 2));
        } else {
            work = cosf(M_PIf * (zakow->count - time * 2) / (time * 2));
        }
        objw->posi[0] += objw->spd[0] * work;
        objw->posi[2] += objw->spd[2] * work;
    }

    if (zakow->count >= time * 4) {
        zakow->count = 0;
    }
    if (type != 1 && (zakow->count == time * 2 || zakow->count == 0)) {
        objw->posi[1] = objw->posi[3];
        objw->spd[1] = objw->freg4;
    }
    if (type != 1) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += objw->freg5;
    }
    if (objw->freg1 - work < 0.0f) {
        ret = 1;
    }
    if (objw->freg1 - work > 0.0f) {
        ret = -1;
    }
    objw->freg1 = work;
    if (objw->reg0 == ret) {
        objw->reg0 = ret;
        return 0;
    }
    objw->reg0 = ret;
    return ret;
}

s32 OkWalk02WalkCore2(OBJWORK *objw, ZAKO_COMMON *zakow, s32 type) {
    f32 work;
    s32 time;
    s32 ret = 0;

    time = zakow->tekipic == 49 ? 28 : 14;
    if (objw->reg6 != -1) {
        // Retail leaves work unset on this path.
        MichiMove(&objw->rtw, objw->reg1);
        MichiPosiXZ(&objw->rtw, objw->posi);
    } else {
        if (type == 1) {
            work = sinf(M_PIf * (zakow->count - time * 2) / (time * 2));
        } else {
            work = cosf(M_PIf * (zakow->count - time * 2) / (time * 2));
        }
        objw->posi[0] += objw->spd[0] * work;
        objw->posi[2] += objw->spd[2] * work;
    }

    if (zakow->count >= time * 4) {
        objw->reg1 = -objw->reg1;
        zakow->count = 0;
    }
    if (zakow->count == time * 2) {
        objw->reg1 = -objw->reg1;
    }
    if (type != 1 && (zakow->count == time * 2 || zakow->count == 0)) {
        objw->posi[1] = objw->posi[3];
        objw->spd[1] = objw->freg4;
        ZMOTSET(zakow, 2);
    }
    if (type != 1) {
        objw->posi[1] += objw->spd[1];
        objw->spd[1] += objw->freg5;
    }
    if (objw->freg1 - work < 0.0f) {
        ret = 1;
    }
    if (objw->freg1 - work > 0.0f) {
        ret = -1;
    }
    objw->freg1 = work;
    if (objw->reg0 == ret) {
        objw->reg0 = ret;
        return 0;
    }
    objw->reg0 = ret;
    return ret;
}

void OkWalkStandby02Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    if (objw->reg5 == 1) {
        objw->bun0 = 2;
        ZMOTSET(zakow, 14);
        zakow->timer = -1 * zakow->bomtimer;
        objw->spd[1] = objw->freg4;
    }
}

void OkWalkWalk02Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 time;
    s32 dir;

    if (zakow->tekipic == 49) {
        time = 28;
        dir = OkWalk02WalkCore2(objw, zakow, 0);
    } else {
        time = 14;
        dir = OkWalk02WalkCore(objw, zakow, 0);
    }
    if (dir * objw->reg4 == 1) {
        ZMOTSET(zakow, 14);
    } else if (dir * objw->reg4 == -1) {
        ZMOTSET(zakow, 15);
    }
    dir = OkGetKloDefMcn(objw) < 0 ? -1 : 1;
    if (dir != objw->reg4 && objw->reg6 != -1) {
        objw->bun0 = 4;
        ZMOTSET(zakow, 3);
        zakow->count = 0;
        return;
    }
    if (zakow->count == time && !objw->reg5) {
        objw->bun0 = 1;
        ZMOTSET(zakow, 0);
        return;
    }
    zakow->count++;
    if (zakow->timer >= objw->reg3) {
        objw->bun0 = 3;
        zakow->timer = -1;
    }
}

void OkWalkTurn02Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    sceVu0FVECTOR rot;

    zakow->timer--;
    if (zakow->count >= 30) {
        objw->reg4 = -objw->reg4;
        zakow->count = 0;
        objw->bun0 = 2;
        ZMOTSET(zakow, 14);
        GetMichiVec(&objw->rtw, objw->muki);
        if ((zakow->look & 1) && objw->reg4 < 0) {
            objw->muki[0] = -objw->muki[0];
            objw->muki[1] = -objw->muki[1];
            objw->muki[2] = -objw->muki[2];
        }
        GetMichiRotXY(objw->muki, rot);
        objw->rot[1] = rot[1];
    } else {
        zakow->count++;
    }
}

void OkWalkFire02Sub(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ZAKO_WALK02 *zakom = zakow->movetbl;
    OBJWORK *misl;
    s32 mcndef;
    s32 dir;

    dir = OkWalk02WalkCore(objw, zakow, 0);
    if (dir * objw->reg4 == 1) {
        ZMOTSET(zakow, 14);
    } else if (dir * objw->reg4 == -1) {
        ZMOTSET(zakow, 15);
    }
    zakow->count++;
    if (zakow->timer == 60) {
        OkSeOnReq(objw, 16);
        ZMOTSET(zakow, 17);
        misl = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (misl != NULL) {
            ZAKO_WORK *work;
            s32 i;

            InitObjWork(misl);
            misl->stat0 = 3;
            misl->stat1 = 0x3800;
            misl->work = getmem(0x100);
            work = misl->work;
            misl->bun0 = 0;
            misl->bun1 = zakom->f_prm.m_cnt;
            misl->reg6 = objw->reg6;
            misl->reg7 = objw->reg7;
            misl->spd[1] = zakom->f_prm.yv0;
            misl->reg1 = zakom->f_prm.rnd_w;
            if (zakow->gspd < 0.0f) {
                misl->spd[1] = -misl->spd[1];
            }
            for (i = 0; i < 4; i++) {
                work->seno[i] = 0;
            }
            misl->reg0 = 0;
            if (misl->reg6 != -1) {
                mcndef = zakom->f_prm.tmcn * 4096;
                if (objw->reg4 < 0) {
                    mcndef *= -1;
                }
                misl->reg3 = objw->reg7 + mcndef;
                misl->reg2 = objw->reg6;
            } else {
                misl->reg3 = objw->reg7;
                misl->reg2 = objw->reg2;
            }
            misl->posi[0] = objw->posi[0];
            misl->posi[1] = objw->posi[1];
            misl->posi[2] = objw->posi[2];
            misl->htblid = -1;
        }
    }
    if (zakow->timer == 120) {
        objw->bun0 = 2;
        zakow->timer = -1;
    }
}

void OkZWalkSetRotR(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR rot;

    if ((zakow->look & 1) && objw->reg4 < 0) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    GetMichiRotXY(objw->muki, rot);
    rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf;
    NORMRAD(rot[1]);
    objw->rot[0] += (rot[0] - objw->rot[0]) / 16.0f;
    objw->rot[1] += (rot[1] - objw->rot[1]) / 16.0f;
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    } else {
        objw->rot[2] = 0.0f;
    }
}

void OkZWalkSetRotF(OBJWORK *objw) {
    sceVu0FVECTOR rot;

    rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf;
    NORMRAD(rot[1]);
    objw->rot[1] += (rot[1] - objw->rot[1]) / 16.0f;
    objw->rot[2] = 0.0f;
}

static void (*Z_Walk02_Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
    NULL, OkWalkStandby02Sub, OkWalkWalk02Sub, OkWalkFire02Sub, OkWalkTurn02Sub
};

void Z_Walk02(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_WALK02 *zakom;
    sceVu0FVECTOR pos;
    f32 def;

    if (objw->bun0 == 0) {
        zakow->movetbl = &tekidata.zako_walk02[objw->option];
        zakom = zakow->movetbl;
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        if (zakom->f_prm.pad0 == -1) {
            zakow->gspd = -1.0f;
        } else {
            zakow->gspd = 1.0f;
        }
        if (objw->reg6 != -1) {
            zakow->look = zakom->zgene.look;
            objw->reg1 = zakom->f_prm.mcn_w;
        } else {
            objw->reg7 = zakom->f_prm.tmcn * 4096;
            objw->reg2 = zakom->f_prm.trno;
            OkSetRouteNo(&objw->rtw, objw->reg2);
            SetMichinori(&objw->rtw, objw->reg7);
            MichiPosi(&objw->rtw, pos);
            SETVECTOR(objw->muki, pos[0] - objw->posi[0], pos[1] - objw->posi[1], pos[2] - objw->posi[2], 1.0f);
            sceVu0Normalize(objw->spd, objw->muki);
            def = zakom->f_prm.mcn_w / 4096.0f;
            objw->spd[0] *= def;
            objw->spd[2] *= def;
        }
        objw->posi[3] = objw->posi[1];
        zakow->flag &= ~0x8F;
        zakow->flag &= ~0x20;
        zakow->flag2 = -1;
        zakow->timer = 0;
        zakow->bomtimer = zakom->f_prm.fwait;
        objw->reg3 = zakom->f_prm.inter;
        objw->reg4 = -1;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        objw->freg4 = 0.0f;
        objw->freg5 = 0.0f;
        ZMOTSET(zakow, 240);
        objw->bun0 = 1;
    }
    if (objw->bun0 == 63) {
        return;
    }
    zakom = zakow->movetbl;
    if (OkChkKloScope(zakom->f_prm.tbl2, zakom->f_prm.ntbl2, -1, objw)) {
        objw->reg5 = 1;
    } else {
        objw->reg5 = 0;
    }
    if (objw->reg6 != -1) {
        GetMichiVec(&objw->rtw, objw->muki);
    }
    Z_Walk02_Move_Sub[objw->bun0](objw, zakow);
    if (OkZHitJob(objw, zakow, zakom) == -1) {
        return;
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    if (objw->reg6 != -1) {
        OkZWalkSetRotR(objw);
    } else {
        OkZWalkSetRotF(objw);
    }
    zakow->timer++;
}
