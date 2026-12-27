#include "sdk/ee_vu0.h"
#include "nakano/calc3d.h"
#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

typedef struct { // 0x40
    ZAKO_BORN zgene;
    sceVu0FVECTOR posi;
    s16 type;
    s16 rootno;
    s32 root;
    f32 spd;
    s16 time;
    s16 pad2;
    s64 lno0;
    s64 lno1;
} GIMM_GUN00;

typedef struct {
    u8 unk0[0x70];
    GIMM_GUN00 *gimm_gun00;
    u8 unk74[0x6C];
} TEKI_DATA;

typedef struct ITEM_WORK3 ITEM_WORK3;

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))
#define ZTargetP muki
#define ZmoveP ang
#define ZnorigimmStat reg0
#define Ztype reg1
#define Zinflag reg3
#define Zintime reg4
#define CamIFace reg5
#define GUN_TARGET(objw) ((OBJWORK *)(objw)->pers)

extern TEKI_DATA tekidata;
extern s32 OkSetRouteNo(RT_WRK *rtw, s32 rtn);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *hit);
extern OBJWORK *OkGetKloPtr2(void);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern void func_00263408(sceVu0FVECTOR pos, sceVu0FVECTOR spd);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_WORK *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void Gun_KloSpin(OBJWORK *objw, ITEM_WORK3 *itemw);

void func_001CB1D8(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR vec, rot, pow;
    f32 div;

    if (nkVu0ClipScreen(objw->posi))
        return;
    if (objw->bun0 == 2) {
        vec[0] = objw->spd[0];
        vec[1] = objw->spd[1];
        vec[2] = objw->spd[2];
        vec[3] = 1.0f;
        sceVu0Normalize(vec, vec);
        div = zakow->tekipic == 66 ? 8.0f : 2.0f;
        rot[1] = atan2(vec[0], vec[2]) + M_PIf;
        NORMRAD(rot[1]);
        objw->rot[1] += (rot[1] - objw->rot[1]) / div;
        ee_square(pow, vec);
        vec[3] = ee_sqrt(pow[0] + pow[2]);
        rot[0] = atan2(vec[1], vec[3]);
        NORMRAD(rot[0]);
        objw->rot[0] += (rot[0] - objw->rot[0]) / div;
        if (objw->reg1 == 0 && zakow->tekipic == 66 && objw->reg4 == 30) {
            zakow->motno = 0x80000101;
            OkSeOnReq(objw, 19);
        }
    }
    objw->rot[2] = 0.0f;
    objw->rot[3] = 1.0f;
}

void OkOBJCamReset(OBJWORK *objw) {
    s32 i;
    OBJWORK *cam;

    objw->CamIFace = 2;
    i = 0;
    while ((cam = OkGetOBJWORKD(3, 0x3000, i, &i)) != NULL) {
        if (cam->bun0 == 3 || cam->bun0 == 1) {
            ((OBJWORK *)cam->reg4)->CamIFace = 2;
            ((OBJWORK *)cam->reg4)->bun0 = 1;
        }
    }
    i = 0;
    while ((cam = OkGetOBJWORKD(3, 0x3001, i, &i)) != NULL) {
        if (cam->bun0 == 3 || cam->bun0 == 1) {
            ((OBJWORK *)cam->reg4)->CamIFace = 2;
            ((OBJWORK *)cam->reg4)->bun0 = 1;
        }
    }
    i = 0;
    while ((cam = OkGetOBJWORKD(3, 0x3002, i, &i)) != NULL) {
        if (cam->bun0 == 3 || cam->bun0 == 1) {
            ((OBJWORK *)cam->reg4)->CamIFace = 2;
            ((OBJWORK *)cam->reg4)->bun0 = 1;
        }
    }
}

f32 OkgetSpd(s32 cnt, f32 *start, f32 *end, f32 *spd, f32 upspd) {
    f32 div = cnt;
    f32 grav = -upspd / (div / 2.0f);

    spd[0] = (end[0] - start[0]) / div;
    spd[1] = (end[1] - start[1]) / div + upspd;
    spd[2] = (end[2] - start[2]) / div;
    return grav;
}

static void func_001CB5F8(OBJWORK *objw, ITEM_WORK3 *itemw) {
    GIMM_GUN00 *zmovetbl = &tekidata.gimm_gun00[objw->option];
    RT_WRK rtw;
    sceVu0FVECTOR pos;
    OBJWORK *p = GUN_TARGET(objw);

    if (zmovetbl->rootno == -1 || p->bun1 == 3) {
        SETVECTOR(objw->ZTargetP, zmovetbl->posi[0], zmovetbl->posi[1], zmovetbl->posi[2], 1.0f);
        COPYVECTOR(pos, objw->ZTargetP);
        if (p->bun1 == 3) {
            pos[1] -= 50.0f;
        }
    } else {
        OkSetRouteNo(&rtw, zmovetbl->rootno);
        SetMichinori(&rtw, zmovetbl->root * 4096);
        MichiPosi(&rtw, objw->ZTargetP);
        COPYVECTOR(pos, objw->ZTargetP);
        pos[1] -= 100.0f;
    }
    objw->freg0 = pos[0];
    objw->freg1 = pos[1];
    objw->freg2 = pos[2];
    if (zmovetbl->rootno == -1 || p->bun1 == 3) {
        objw->spd[3] = OkgetSpd(zmovetbl->time, objw->posi, pos, objw->spd, zmovetbl->spd);
    } else {
        objw->spd[3] = OkgetSpd(zmovetbl->time + 10, objw->posi, pos, objw->spd, zmovetbl->spd);
    }
    okCwork.preflag = 1;
    COPYVECTOR(okCwork.spd, objw->spd);
}

static void Gun_Standby(OBJWORK *objw, ITEM_WORK3 *itemw) {
    ZAKO_COMMON *zakow = (ZAKO_COMMON *)itemw;
    HITTBL2 *hit = OkZakoDefHITTBL2(zakow->tekipic);
    HERO_WORK *klw;
    HITTBL2 tmp;

    if (GameGbl.kloLife[0] == 0) {
        return;
    }
    tmp = *hit;
    if (GameGbl.vision == 0x505) {
        tmp.len += 4.0f;
        tmp.ysize += 10.0f;
    }
    if (OkZakoKLHitCheck4(objw, &tmp)) {
        objw->pers = (void *)OkGetKloPtr2();
        objw->bun0 = 2;
        objw->Zintime = 0;
        klw = GUN_TARGET(objw)->work;
        klw->gimm_flag |= 1;
        klw->norigimm = objw;
        objw->CamIFace = 1;
        objw->ZnorigimmStat = 0;
        if (klw->mochifuku != NULL && ((ZAKO_WORK *)klw->mochifuku->work)->flag && klw->mochifuku->bun0 < 3) {
            klw->mochifuku->hitram |= 1;
        }
        func_001CB5F8(objw, itemw);
        klw->gimm_flag |= 0x10;
        if (zakow->tekipic == 66) {
            OkSeOnReq(objw, 17);
        }
    }
}

static void Gun_Inside(OBJWORK *objw, ITEM_WORK3 *itemw) {
    OBJWORK *p = GUN_TARGET(objw);
    ZAKO_COMMON *zakow = objw->work;
    HERO_WORK *klw;

    p->posi[0] += (objw->posi[0] - p->posi[0]) / 8.0f;
    p->posi[1] += (objw->posi[1] - p->posi[1]) / 8.0f;
    p->posi[2] += (objw->posi[2] - p->posi[2]) / 8.0f;
    klw = GUN_TARGET(objw)->work;
    if (klw->mochifuku != NULL && ((ZAKO_WORK *)klw->mochifuku->work)->flag && klw->mochifuku->bun0 < 3) {
        klw->mochifuku->hitram |= 1;
    }
    if (objw->Ztype == 0 && zakow->tekipic == 66) {
        if (objw->Zintime >= 60) {
            COPYVECTOR(p->posi, objw->posi);
            objw->bun0 = 4;
            klw->gimm_flag |= 0x20;
            return;
        }
    } else if (objw->Zintime >= 15) {
        ZMOTSET(zakow, 257);
        COPYVECTOR(p->posi, objw->posi);
        objw->bun0 = 4;
        klw->gimm_flag |= 0x20;
        return;
    }
    objw->Zintime++;
}

static void Gun_Launch(OBJWORK *objw, ITEM_WORK3 *itemw) {
    OBJWORK *p = GUN_TARGET(objw);
    HERO_WORK *klw = p->work;
    ZAKO_COMMON *zakow = objw->work;
    sceVu0FVECTOR spd;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR tmp; // Demo Gun_Launch local at sp+0x20, unused in retail.

    if (klw->mochifuku != NULL && ((ZAKO_WORK *)klw->mochifuku->work)->flag && klw->mochifuku->bun0 < 3) {
        klw->mochifuku->hitram |= 1;
    }
    okCwork.preflag = 0;
    COPYVECTOR(p->spd, objw->spd);
    if (p->bun1 == 3) {
        p->rot[1] = p->freg1;
    }
    COPYVECTOR(spd, objw->spd);
    spd[3] = 1.0f;
    sceVu0Normalize(spd, spd);
    COPYVECTOR(pos, p->posi);
    pos[0] += spd[0] * 100.0f;
    pos[1] += spd[1] * 100.0f;
    pos[2] += spd[2] * 100.0f;
    func_00263408(pos, spd);
    objw->bun0 = 6;
    objw->Zinflag = 1;
    objw->Zintime = 0;
    if (zakow->tekipic == 66) {
        OkSeOnReq(objw, 16);
    } else {
        OkSeOnReq(objw, 18);
    }
}

static void Gun_Reaction(OBJWORK *objw, ITEM_WORK3 *itemw) {
    OBJWORK *p = GUN_TARGET(objw);
    GIMM_GUN00 *zmovetbl = &tekidata.gimm_gun00[objw->option];
    RT_WRK rtw;
    sceVu0FVECTOR tmp;
    f32 rot;
    HERO_WORK *klw = p->work;

    if (objw->Zintime == zmovetbl->time - 15 && zmovetbl->rootno == -1) {
        klw->gimm_flag |= 0x10;
    }
    klw->gimm_flag &= ~0x18000;
    if (objw->Zintime < zmovetbl->time) {
        p->spd[1] += objw->spd[3];
        p->posi[0] += p->spd[0];
        p->posi[1] += p->spd[1];
        p->posi[2] += p->spd[2];
        if (p->bun1 == 3) {
            SETVECTOR(tmp, p->spd[0], 0.0f, p->spd[2], 1.0f);
            sceVu0Normalize(tmp, tmp);
            rot = 0.0 - atan2(tmp[0], tmp[2]);
            NORMRAD(rot);
            p->rot[1] = rot;
            NORMRAD(p->rot[1]);
        }
    } else {
        if (zmovetbl->rootno == -1) {
            objw->ZnorigimmStat = 0;
            objw->Zinflag = 0;
            p->spd[0] = 0.0f;
            p->spd[1] = 0.0f;
            p->spd[2] = 0.0f;
            SETVECTOR(p->posi, zmovetbl->posi[0], zmovetbl->posi[1], zmovetbl->posi[2], 1.0f);
            objw->bun0 = 3;
            objw->Zintime = 0;
            return;
        }
        if (p->bun1 == 3) {
            OkOBJCamReset(objw);
            p->spd[1] = 0.0f;
            rtw.rtp = GetMichiAdrs(zmovetbl->rootno);
            SetMichinori(&rtw, zmovetbl->root * 4096);
            p->rtw = rtw;
            objw->bun0 = 8;
            COPYVECTOR(objw->ZmoveP, p->posi);
            return;
        }
        OkOBJCamReset(objw);
        rtw.rtp = GetMichiAdrs(zmovetbl->rootno);
        SetMichinori(&rtw, zmovetbl->root * 4096);
        p->rtw = rtw;
        objw->bun0 = 8;
        COPYVECTOR(objw->ZmoveP, p->posi);
    }
    if (objw->Zintime == zmovetbl->time - (38 + 8 * zmovetbl->pad2) && zmovetbl->rootno != -1) {
        objw->ZnorigimmStat = 0x1000;
    }
    objw->Zintime++;
}

void Gun_KloSpin(OBJWORK *objw, ITEM_WORK3 *itemw) {
}

static void Gun_KloSpin0(OBJWORK *objw, ITEM_WORK3 *itemw) {
    GIMM_GUN00 *zmovetbl = &tekidata.gimm_gun00[objw->option];
    OBJWORK *p = GUN_TARGET(objw);
    HERO_WORK *klw;
    f32 time = objw->Zintime - zmovetbl->time;
    f32 cosv;

    if (p->bun1 == 3) {
        objw->Zinflag = 0;
        klw = p->work;
        klw->norigimm = NULL;
        klw->gimm_flag &= ~1;
        objw->Zintime = 0;
        objw->bun0 = 3;
        return;
    }
    if (objw->Zintime < zmovetbl->time + 25) {
        cosv = sin(M_PI_2f * (time / 25.0f));
        p->posi[0] = objw->ZmoveP[0] * (1.0f - cosv) + objw->freg0 * cosv;
        p->posi[1] = objw->ZmoveP[1] * (1.0f - cosv) + objw->freg1 * cosv;
        p->posi[2] = objw->ZmoveP[2] * (1.0f - cosv) + objw->freg2 * cosv;
    } else {
        objw->Zinflag = 0;
        if (p->bun1 != 3) {
            p->spd[0] = 0.0f;
            p->spd[1] = 0.0f;
            p->spd[2] = 0.0f;
        }
        klw = p->work;
        klw->norigimm = NULL;
        klw->gimm_flag &= ~1;
        MichiPosiXZ(&p->rtw, p->posi);
        objw->Zintime = 0;
        objw->bun0 = 3;
    }
    objw->Zintime++;
}

static void Gun_Wait(OBJWORK *objw, ITEM_WORK3 *itemw) {
    if (objw->Zintime > 10) {
        objw->bun0 = 1;
    }
    objw->Zintime++;
}

static void Gun_CamWait(OBJWORK *objw, ITEM_WORK3 *itemw) {
    objw->CamIFace = 2;
    objw->bun0 = 1;
}

static void (*delegateGGun00Array[])(OBJWORK *, ITEM_WORK3 *) = {
    NULL, Gun_Standby, Gun_Inside, Gun_Wait, Gun_Launch, Gun_CamWait, Gun_Reaction, Gun_KloSpin, Gun_KloSpin0
};

void G_Gun00(OBJWORK *objw) {
    GIMM_GUN00 *zmovetbl = &tekidata.gimm_gun00[objw->option];
    ITEM_WORK3 *itemw = objw->work;
    ZAKO_COMMON *zakow = objw->work;

    objw->CamIFace = 0;
    if (objw->bun0 == 0) {
        objw->ZnorigimmStat = 0;
        if (objw->reg6 != -1) {
            OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
            objw->Ztype = 0;
        } else {
            objw->Ztype = 1;
        }
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        objw->Zinflag = 0;
        objw->pers = (void *)-1;
        objw->bun0 = 1;
        OkSetLight(objw, zmovetbl->lno0, zmovetbl->lno1, -1, 0, objw->posi[1], 0);
        ZMOTSET(zakow, 256);
    }
    delegateGGun00Array[objw->bun0](objw, itemw);
    OkZakoPoseCheck(zmovetbl->zgene.bake, zmovetbl->zgene.nbake, objw, (ZAKO_WORK *)zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (!objw->Zinflag && objw->bun0 && OkDisappearChk(objw) == -1) {
        OkKillObj(objw, NULL);
        return;
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    func_001CB1D8(objw);
    objw->posi[1] += sinf(M_TWOPIf * (f32)objw->pad1 / 120.0f) * 0.25f;
    objw->pad1++;
    if (objw->pad1 == 120) {
        objw->pad1 = 0;
    }
}
