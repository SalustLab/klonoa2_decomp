#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "harada/hr_mapdr.h"
#include "nakano/route.h"

typedef struct { // 0x60
    ZAKO_BORN zgene;
    s32 walkspd;
    s16 type;
    s16 scale;
    s16 rotx0;
    s16 rotx1;
    s16 rotz0;
    s16 rotz1;
    s16 roty0;
    s16 roty1;
    s16 gaccnt;
    s16 id;
    f32 ypos0;
    f32 ypos1;
    u32 target0;
    u32 target1;
    s32 wait;
    s32 pmcn;
    s32 mcnlim0;
    s32 mcnlim1;
    s32 mdl;
    s32 ytype;
    sceVu0FVECTOR rot;
} GIMM_BASE11;

typedef struct {
    u8 unk00[0x7C];
    GIMM_BASE11 *gimm_base11;
    u8 unk80[0x60];
} TEKI_DATA;

typedef struct {
    VPOINFO vpo;
    sceVu0FMATRIX hpo_mat;
    sceVu0FVECTOR scale;
    s32 tblidx;
    s32 time;
    u32 *hpo;
    ROUTE *rtp;
    s32 type;
    f32 ph_dist;
    s32 pad0;
    s32 pad1;
} GIMWORK;

// Retail's moving platform work extends past the demo's GIMM_COMMON.
typedef struct {
    u8 unk00[4];
    u16 ztimer;
    u8 unk06[4];
    s16 flag2;
    s16 flag3;
    s16 tekipic;
    u8 unk10[8];
    s32 motno;
    u8 unk1C[0x2C];
    OBJWORK *gmp;
    s32 gimspd;
    LT_WORK ltw;
    s32 id;
    u8 unk84[8];
    s32 gtype;
    u8 unk90[4];
    s32 oldspd;
    u8 unk98[0x3C];
    s32 wspd;
    s32 michinori;
} BASE11_WORK;

extern TEKI_DATA tekidata;
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern void OkKloLimGimMove(OBJWORK *objw, BASE11_WORK *zakow, s32 *lim0, s32 *lim1);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern s32 OkGetKlorno1(void);
extern u32 *hmp02;
extern u32 *hmp03;
extern u32 *hmp05;
extern u32 *rtp01;
extern u32 *rtp02;
extern u32 *rtp04;
extern ROUTE *GimInitMichi(u32 *adr);
extern u32 *GetGimWork(void);
extern void nkObjPhInit(GIMWORK *gim);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralTG(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkDrawHrVpo(OBJWORK *objw);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE11_WORK *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern f32 OkAngDef(f32 ang, f32 rot);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 no);
extern void OkZSe(OBJWORK *objw, s32 no);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern void OkChkKloRouteYset(OBJWORK *objw, ROUTE *rtp);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern f32 OkGetMcnRadItp(s32 mcn0, s32 mcn1, s32 now, f32 rad0, f32 rad1);
extern f32 func_002208A8(RT_WRK *rtw, OBJWORK *gim);

// OkBASE11MoveSub
void func_001C5420(OBJWORK *objw, BASE11_WORK *zakow) {
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    s32 brake = 0;

    zakow->michinori += zakow->wspd;
    MichiMove(&objw->rtw, zakow->wspd);
    MichiPosi(&objw->rtw, objw->posi);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    OkKloLimGimMove(objw, zakow, &objw->reg0, &objw->reg5);
    if (zakow->wspd < 0 && gimv->target0 != -1 &&
        ((zakow->michinori + zakow->wspd) >> 12) < gimv->target0 + objw->reg4) {
        brake = 1;
    } else if (zakow->wspd > 0 && gimv->target1 != -1 &&
               ((zakow->michinori + zakow->wspd) >> 12) > gimv->target1 - objw->reg4) {
        brake = 1;
    }
    if (brake) {
        if (GameGbl.vision != 0x606 && GameGbl.vision != 0x604) {
            OkSeOffReq(objw, 34);
            OkSeOnReq(objw, 35);
        }
        objw->bun0 = 4;
        zakow->ztimer = -1;
    }
}

// OkBASE11StopSub
void func_001C5590(OBJWORK *objw, BASE11_WORK *zakow) {
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    s32 wait = gimv->wait;

    if (zakow->ztimer > wait) {
        objw->bun0 = 7;
        zakow->ztimer = -1;
        zakow->wspd *= -1;
    }
}

// OkBASE11WaitSub
void func_001C55E0(OBJWORK *objw, BASE11_WORK *zakow) {
    OBJWORK *klonoa = GameGbl.klonoa;

    if (zakow->gtype & 2) {
        if (OkGetGimRideKlo(objw) != NULL) {
            objw->bun0 = 6;
            zakow->ztimer = -1;
            if (objw->reg0 != -1 && klonoa->rtw.mcn < objw->reg0) {
                SetMichinori(&klonoa->rtw, objw->reg0);
            }
            if (objw->reg5 != -1 && klonoa->rtw.mcn > objw->reg5) {
                SetMichinori(&klonoa->rtw, objw->reg5);
            }
        }
    } else {
        objw->bun0 = 5;
        zakow->ztimer = -1;
        OkSeOnReq(objw, 33);
        OkSeOnReq(objw, 34);
    }
}

// OkBASE11BreakeSub
void func_001C56E8(OBJWORK *objw, BASE11_WORK *zakow) {
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = cosf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096;

    zakow->michinori += spd;
    MichiMove(&objw->rtw, spd);
    MichiPosi(&objw->rtw, objw->posi);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    OkKloLimGimMove(objw, zakow, &objw->reg0, &objw->reg5);
    if (zakow->ztimer == accnt) {
        if (GameGbl.vision == 0x606 || GameGbl.vision == 0x604) {
            OkSeOnReq(objw, 35);
            OkSeOffReq(objw, 34);
        }
        objw->bun0 = 3;
        zakow->ztimer = -1;
    }
}

void OkBASE11AcceleSub(OBJWORK *objw, BASE11_WORK *zakow) {
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = sinf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096;

    zakow->michinori += spd;
    MichiMove(&objw->rtw, spd);
    MichiPosi(&objw->rtw, objw->posi);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    OkKloLimGimMove(objw, zakow, &objw->reg0, &objw->reg5);
    if (zakow->ztimer == accnt) {
        objw->bun0 = 2;
        zakow->ztimer = -1;
    }
}

// OkBASE11VibrateSub
void func_001C5950(OBJWORK *objw, BASE11_WORK *zakow) {
    objw->posi[1] += cosf(zakow->ztimer * M_PIf * 20.0f / 30.0f) * (30 - zakow->ztimer) * 4.0f / 30.0f;
    OkKloLimGimMove(objw, zakow, &objw->reg0, &objw->reg5);
    if (zakow->ztimer == 30) {
        objw->bun0 = 5;
        zakow->ztimer = -1;
        OkSeOnReq(objw, 33);
        OkSeOnReq(objw, 34);
    }
}

// OkBASE11EndSub
void func_001C5A60(OBJWORK *objw, BASE11_WORK *zakow) {
    if (zakow->gtype & 2) {
        if (OkGetGimRideKlo(objw) == NULL && OkGetKlorno1() != -1) {
            if (zakow->ztimer > 30) {
                objw->bun0 = 1;
                zakow->ztimer = -1;
            }
        } else {
            zakow->ztimer = -1;
        }
    }
}

void OkBASE11SmsSub(OBJWORK *objw, BASE11_WORK *zakow) {
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = sinf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096 + (4096 - rate) * zakow->oldspd / 4096;

    zakow->michinori += spd;
    MichiMove(&objw->rtw, spd);
    MichiPosi(&objw->rtw, objw->posi);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    OkKloLimGimMove(objw, zakow, &objw->reg0, &objw->reg5);
    if (zakow->ztimer == accnt) {
        objw->bun0 = 2;
        zakow->ztimer = -1;
    }
}

// GimDraw
static void func_001C5C38(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

s32 OkGetGimRouteAdr(s32 gmn) {
    OBJWORK *gim;
    BASE11_WORK *gmc;
    GIMWORK *gmw;
    s32 next = 0;

    gmn &= 0xFFF;
    while ((gim = OkGetOBJWORKD(3, 0x2006, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmw = (GIMWORK *)gim->gimmick;
        gmc = gim->work;
        if (gmc->id == gmn) {
            return (s32)gmw->rtp;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2005, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmw = (GIMWORK *)gim->gimmick;
        gmc = gim->work;
        if (gmc->id == gmn) {
            return (s32)gmw->rtp;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2010, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmw = (GIMWORK *)gim->gimmick;
        gmc = gim->work;
        if (gmc->id == gmn) {
            return (s32)gmw->rtp;
        }
    }
    return -2;
}

OBJWORK *OkGetGimOBJWORK(s32 gmn) {
    OBJWORK *gim;
    BASE11_WORK *gmc;
    s32 next = 0;

    gmn &= 0xFFF;
    while ((gim = OkGetOBJWORKD(3, 0x2006, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2005, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2010, next, &next)) != NULL) {
        if (gim->bun0 == 0) {
            continue;
        }
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    return (OBJWORK *)-2;
}

// OkGetGimOBJWORK2
OBJWORK *func_001C5E60(s32 gmn) {
    OBJWORK *gim;
    BASE11_WORK *gmc;
    s32 next = 0;

    gmn &= 0xFFF;
    while ((gim = OkGetOBJWORKD(3, 0x2006, next, &next)) != NULL) {
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2005, next, &next)) != NULL) {
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    next = 0;
    while ((gim = OkGetOBJWORKD(3, 0x2010, next, &next)) != NULL) {
        gmc = gim->work;
        if (gmc->id == gmn) {
            return gim;
        }
    }
    return (OBJWORK *)-2;
}

// G_Base11
void func_001C5F38(OBJWORK *objw) {
    // Retail dispatch table at 0x00376120.
    static void (*sub[])(OBJWORK *, BASE11_WORK *) = {
        NULL, func_001C55E0, func_001C5420, func_001C5590, func_001C56E8,
        OkBASE11AcceleSub, func_001C5950, func_001C5A60, OkBASE11SmsSub
    };
    GIMM_BASE11 *gimv = &tekidata.gimm_base11[objw->option];
    BASE11_WORK *zakow = objw->work;
    GIMWORK *gmw;
    sceVu0FVECTOR ang;
    s32 i;
    s32 absspd;
    f32 ybak;
    OBJWORK *klonoa = GameGbl.klonoa;

    if (objw->bun0 == 0) {
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        if (objw->gimmick == NULL) {
            objw->gimmick = GetGimWork();
            objw->bun0 = 1;
        } else {
            zakow->oldspd = zakow->wspd;
            objw->bun0 = 8;
        }
        gmw = (GIMWORK *)objw->gimmick;
        zakow->id = gimv->id;
        zakow->flag2 = 0;
        zakow->wspd = gimv->walkspd;
        zakow->gtype = gimv->type;
        objw->prty = 129;
        objw->reg3 = 0;
        objw->freg3 = 0.0f;
        objw->ang[0] = gimv->rotx0 / 360.0f * 2.0f * M_PIf;
        objw->ang[1] = gimv->rotx1 / 360.0f * 2.0f * M_PIf;
        objw->ang[2] = gimv->rotz0 / 360.0f * 2.0f * M_PIf;
        objw->ang[3] = gimv->rotz1 / 360.0f * 2.0f * M_PIf;
        objw->freg1 = gimv->roty0 / 360.0f * 2.0f * M_PIf;
        objw->freg2 = gimv->roty1 / 360.0f * 2.0f * M_PIf;
        objw->freg4 = objw->freg1;
        if (objw->draw == NULL) {
            GetMichiVec(&objw->rtw, objw->muki);
            objw->freg4 = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->freg1, objw->freg2);
            objw->rot[1] = atan2(objw->muki[0], objw->muki[2]) + objw->freg4;
            NORMRAD(objw->rot[1]);
            objw->rot[0] = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[0], objw->ang[1]);
            objw->rot[2] = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[2], objw->ang[3]);
        }
        SETVECTOR(gmw->scale, 1.0f, 1.0f, gimv->scale / 4096.0f, 1.0f);
        objw->spd[1] = 0.0f;
        absspd = abs(zakow->wspd);
        objw->reg4 = 0;
        for (i = 0; i < gimv->gaccnt; i++) {
            objw->reg4 += (s64)(sinf(M_PI_2f * i / gimv->gaccnt) * 4096.0f) * absspd / 4096;
        }
        objw->reg4 >>= 12;
        objw->reg2 = 0;
        objw->reg1 = 0;
        zakow->ztimer = 0;
        objw->reg0 = -1;
        objw->reg5 = -1;
        switch (gimv->mdl) {
            case 0:
                switch (zakow->tekipic) {
                    case 564:
                        gmw->hpo = hmp05;
                        gmw->rtp = GimInitMichi(rtp04);
                        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralTG, OkDrawGeneralMirT);
                        zakow->motno = 0x800000F0;
                        SETVECTOR(gmw->scale, 1.0f, 1.0f, 1.0f, 1.0f);
                        nkObjPhInit((GIMWORK *)objw->gimmick);
                        objw->reg0 = 104 << 12;
                        objw->reg5 = 296 << 12;
                        break;
                    case 2151:
                    case 2152:
                    case 2153:
                    case 2202:
                    case 2203:
                    case 2204:
                    case 2211:
                        gmw->hpo = hmp02;
                        gmw->rtp = GimInitMichi(rtp01);
                        OkVModelSet(objw, zakow->tekipic, OkDrawHrVpo, NULL);
                        SETVECTOR(gmw->scale, 1.0f, 1.0f, 1.0f, 1.0f);
                        gmw->ph_dist *= 2.5f;
                        objw->reg0 = 182 << 12;
                        objw->reg5 = 234 << 12;
                        break;
                }
                break;
            case 1:
                if (zakow->tekipic == 228) {
                    gmw->hpo = hmp03;
                    gmw->rtp = GimInitMichi(rtp02);
                    OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                    zakow->motno = 0x800000F0;
                    SETVECTOR(gmw->scale, 1.0f, 1.0f, 1.0f, 1.0f);
                    gmw->ph_dist *= 2.5f;
                    OkSeOnReqOnly(objw, 34);
                    objw->reg0 = 192 << 12;
                    objw->reg5 = 480 << 12;
                }
                break;
        }
        switch (gimv->ytype) {
            case 1:
                gmw->type = 2;
                break;
            case 2:
                gmw->type = 4;
                break;
        }
    } else {
        gmw = (GIMWORK *)objw->gimmick;
    }

    sceVu0CopyVector(objw->spd, objw->posi);
    if (zakow->tekipic == 228) {
        objw->rot[0] *= -1.0f;
        NORMRAD(objw->rot[0]);
        objw->rot[2] *= -1.0f;
        NORMRAD(objw->rot[2]);
    }
    objw->rot[1] -= M_PIf;
    NORMRAD(objw->rot[1]);
    objw->reg3 = 0;
    ybak = objw->posi[1];
    sub[objw->bun0](objw, zakow);

    ang[0] = (OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[0], objw->ang[1]) - objw->rot[0]) / 32.0f;
    ang[2] = (OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[2], objw->ang[3]) - objw->rot[2]) / 32.0f;
    GetMichiVec(&objw->rtw, objw->muki);
    objw->freg4 = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->freg1, objw->freg2);
    ang[1] = OkAngDef(objw->rot[1], atan2(objw->muki[0], objw->muki[2]) + objw->freg4) / 32.0f;
    objw->rot[1] += ang[1];
    NORMRAD(objw->rot[1]);
    objw->rot[0] += ang[0];
    objw->rot[2] += ang[2];

    if (objw->reg2) {
        objw->reg1++;
        if (objw->reg1 >= 60) {
            objw->spd[1] += 0.25;
        }
        objw->posi[1] += objw->spd[1];
    }
    objw->posi[3] = 1.0f;
    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, objw->rot[2]);
    sceVu0RotMatrixX(gmw->hpo_mat, gmw->hpo_mat, objw->rot[0]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    objw->freg3 = objw->posi[1] - ybak;

    if (zakow->tekipic == 228 && GameGbl.vision == 0xF08 && objw->bun0 != 1) {
        sceVu0FVECTOR pos;
        sceVu0FVECTOR vec; // Inferred third vector. Retail saves s0 at sp+0x30 after ang and pos.

        pos[1] = func_002208A8(&klonoa->rtw, objw);
        if (klonoa->posi[1] > pos[1] && (klonoa->bun0 == 27 || klonoa->bun0 == 2)) {
            klonoa->posi[1] = pos[1];
            if (klonoa->bun0 == 2) {
                klonoa->bun0 = 11;
            }
        }
    }
    if (gmw->type & 2) {
        OkChkKloRouteYset(objw, gmw->rtp);
    }
    sceVu0SubVector(objw->spd, objw->posi, objw->spd);
    if (OkDisappearChk(objw) == -1) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        OkKillObj(objw, NULL);
        return;
    }
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (objw->stat0 == 0) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        OkKillObj(objw, NULL);
        return;
    }
    zakow->ztimer++;
    if (!(zakow->tekipic & 0x800)) {
        OkZMot(objw, zakow->tekipic);
    }
    OkZSe(objw, zakow->tekipic);
    objw->rot[1] += M_PIf;
    NORMRAD(objw->rot[1]);
    if (zakow->tekipic == 228) {
        objw->rot[0] *= -1.0f;
        NORMRAD(objw->rot[0]);
        objw->rot[2] *= -1.0f;
        NORMRAD(objw->rot[2]);
    }
}
