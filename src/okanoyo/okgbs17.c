#include "okanoyo/okgbs.h"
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
} GIMM_BASE17;

typedef struct {
    u8 unk00[0x94];
    GIMM_BASE17 *gimm_base17;
    u8 unk98[0x48];
} TEKI_DATA;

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
} BASE17_WORK;

extern TEKI_DATA tekidata;
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern OBJWORK *OkGetGimRideKlo(OBJWORK *objw);
extern s32 OkGetKlorno1(void);
extern u32 *hmpp0;
extern u32 *hmp00;
extern u32 *hmp01;
extern u32 *radr3;
extern u32 *rtp00;
extern u32 *rtp03;
extern ROUTE *GimInitMichi(u32 *adr);
extern void OkVModelSet(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkGetLight(SFXOBJ *sfx, RT_WRK *rtw, sceVu0FVECTOR pos, ZLT_WORK *zltw, sceVu0FMATRIX *nlx, sceVu0FMATRIX *lcx, s32 flag);
extern void OkDrawHrVpoX(OBJWORK *objw);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, BASE17_WORK *zakow);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern f32 OkAngDef(f32 ang, f32 rot);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 no);
extern void OkZSe(OBJWORK *objw, s32 no);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern void OkChkKloRouteYset(OBJWORK *objw, ROUTE *rtp);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern f32 OkGetMcnRadItp(s32 mcn0, s32 mcn1, s32 now, f32 rad0, f32 rad1);

// OkKloLimGimMove2
void func_001C7FC8(OBJWORK *objw, BASE17_WORK *zakow, s32 *lim0, s32 *lim1, s32 type) {
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *klw = klo->work;
    RT_WRK rtw;
    s32 ofs = klw->mispd >= 0 ? 65536 : -65536;
    f32 cy;
    f32 fy;

    if (type) {
        return;
    }
    rtw.rtp = klo->rtw.rtp;
    SetMichinori(&rtw, klo->rtw.mcn);
    cy = MichiPosiY(&rtw);
    SetMichinori(&rtw, klo->rtw.mcn + klw->mispd + ofs);
    fy = MichiPosiY(&rtw);
    if (cy + 16.0f < fy) {
        if (*lim0 == -1) {
            *lim0 = klo->rtw.mcn;
        } else if (*lim1 == -1 && abs(*lim0 - klo->rtw.mcn) > 65536) {
            *lim1 = klo->rtw.mcn;
        }
        if (abs(*lim0 - klo->rtw.mcn) < abs(*lim1 - klo->rtw.mcn)) {
            SetMichinori(&klo->rtw, *lim0);
        } else {
            SetMichinori(&klo->rtw, *lim1);
        }
    }
}

// OkDrawHrVpoMG
void func_001C8120(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    ZSUB_WORK *zsub = objw->prim;
    // As in OkDrawHrVpoX, the model matrix starts at sp+0x80 after two light matrices.
    sceVu0FMATRIX nlx;
    sceVu0FMATRIX lcx;
    sceVu0FMATRIX mx;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR pos;

    rot[1] = objw->rot[1] + M_PI_2f;
    NORMRAD(rot[1]);
    OkGetLight(NULL, &objw->rtw, objw->posi, &zsub->zltw, &zsub->zltw.nlx, &zsub->zltw.lcx, zakow->flag & 0x80);
    sceVu0UnitMatrix(mx);
    sceVu0RotMatrixY(mx, mx, rot[1]);
    SETVECTOR(pos, objw->posi[0], objw->posi[1] + objw->freg6, objw->posi[2], 1.0f);
    sceVu0TransMatrix(mx, mx, pos);
    sceVu0MulMatrix(mx, GameGbl.wsm, mx);
    hrDrawVpoi(mx, hrget_vpoinfo(objw->sflag), 0);
}

// OkBASE17MoveSub
void func_001C8248(OBJWORK *objw, BASE17_WORK *zakow) {
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    s32 brake = 0;

    zakow->michinori += zakow->wspd;
    if (zakow->tekipic != 2210) {
        MichiMove(&objw->rtw, zakow->wspd);
        MichiPosi(&objw->rtw, objw->posi);
    }
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    if (zakow->tekipic != 226) {
        func_001C7FC8(objw, zakow, &objw->reg0, &objw->reg5, objw->stat);
    }
    if (zakow->wspd < 0 && gimv->target0 != -1 &&
        ((zakow->michinori + zakow->wspd) >> 12) < gimv->target0 + objw->reg4) {
        brake = 1;
    } else if (zakow->wspd > 0 && gimv->target1 != -1 &&
               ((zakow->michinori + zakow->wspd) >> 12) > gimv->target1 - objw->reg4) {
        brake = 1;
    }
    if (brake) {
        objw->bun0 = 4;
        zakow->ztimer = -1;
        OkSeOffReq(objw, 34);
        OkSeOnReq(objw, 35);
    }
}

// OkBASE17StopSub
void func_001C83D8(OBJWORK *objw, BASE17_WORK *zakow) {
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    s32 wait = gimv->wait;

    if (zakow->ztimer > wait) {
        objw->bun0 = 7;
        zakow->ztimer = -1;
        zakow->wspd *= -1;
    }
}

// OkBASE17WaitSub
void func_001C8428(OBJWORK *objw, BASE17_WORK *zakow) {
    if (zakow->gtype & 2) {
        if (OkGetGimRideKlo(objw) != NULL) {
            objw->bun0 = 6;
            zakow->ztimer = -1;
        }
    } else {
        objw->bun0 = 5;
        zakow->ztimer = -1;
        OkSeOnReq(objw, 33);
        OkSeOnReqOnly(objw, 34);
    }
}

// OkBASE17BreakeSub
void func_001C84B8(OBJWORK *objw, BASE17_WORK *zakow) {
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = cosf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096;

    zakow->michinori += spd;
    if (zakow->tekipic != 2210) {
        MichiMove(&objw->rtw, spd);
        MichiPosi(&objw->rtw, objw->posi);
        objw->rtw.mcn = GetMichinori(&objw->rtw);
    }
    if (zakow->tekipic != 226) {
        func_001C7FC8(objw, zakow, &objw->reg0, &objw->reg5, objw->stat);
    }
    if (zakow->ztimer == accnt) {
        objw->bun0 = 3;
        zakow->ztimer = -1;
    }
}

// OkBASE17AcceleSub
void func_001C85F0(OBJWORK *objw, BASE17_WORK *zakow) {
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = sinf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096;

    zakow->michinori += spd;
    if (zakow->tekipic != 2210) {
        MichiMove(&objw->rtw, spd);
        MichiPosi(&objw->rtw, objw->posi);
        objw->rtw.mcn = GetMichinori(&objw->rtw);
    }
    if (zakow->tekipic != 226) {
        func_001C7FC8(objw, zakow, &objw->reg0, &objw->reg5, objw->stat);
    }
    if (zakow->ztimer == accnt) {
        objw->bun0 = 2;
        zakow->ztimer = -1;
    }
}

// OkBASE17VibrateSub
void func_001C8728(OBJWORK *objw, BASE17_WORK *zakow) {
    objw->posi[1] += cosf(zakow->ztimer * M_PIf * 20.0f / 30.0f) * (30 - zakow->ztimer) * 4.0f / 30.0f;
    if (zakow->tekipic != 226) {
        func_001C7FC8(objw, zakow, &objw->reg0, &objw->reg5, objw->stat);
    }
    if (zakow->ztimer == 30) {
        objw->bun0 = 5;
        zakow->ztimer = -1;
        OkSeOnReq(objw, 33);
        OkSeOnReqOnly(objw, 34);
    }
}

// OkBASE17EndSub
void func_001C8840(OBJWORK *objw, BASE17_WORK *zakow) {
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

// OkBASE17SmsSub
void func_001C88C0(OBJWORK *objw, BASE17_WORK *zakow) {
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    s32 accnt = gimv->gaccnt;
    s64 rate = sinf(M_PI_2f * zakow->ztimer / accnt) * 4096.0f;
    s32 spd = rate * zakow->wspd / 4096 + (4096 - rate) * zakow->oldspd / 4096;

    zakow->michinori += spd;
    if (zakow->tekipic != 2210) {
        MichiMove(&objw->rtw, spd);
        MichiPosi(&objw->rtw, objw->posi);
        objw->rtw.mcn = GetMichinori(&objw->rtw);
    }
    if (zakow->tekipic != 226) {
        func_001C7FC8(objw, zakow, &objw->reg0, &objw->reg5, objw->stat);
    }
    if (zakow->ztimer == accnt) {
        objw->bun0 = 2;
        zakow->ztimer = -1;
    }
}

// GimDraw
static void func_001C8A38(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gmw = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gmw->hpo_mat);
    hrDrawVpoi(mat, &gmw->vpo, 0);
}

// G_Base17
void func_001C8A80(OBJWORK *objw) {
    // Retail dispatch table at 0x00376170.
    static void (*sub[])(OBJWORK *, BASE17_WORK *) = {
        NULL, func_001C8428, func_001C8248, func_001C83D8, func_001C84B8,
        func_001C85F0, func_001C8728, func_001C8840, func_001C88C0
    };
    GIMM_BASE17 *gimv = &tekidata.gimm_base17[objw->option];
    BASE17_WORK *zakow = objw->work;
    GIMWORK *gmw;
    sceVu0FVECTOR ang;
    s32 i;
    s32 absspd;
    f32 ybak;

    if (objw->bun0 == 0) {
        objw->freg6 = objw->posi[1];
        zakow->michinori = OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        zakow->id = gimv->id;
        zakow->flag2 = -1;
        zakow->wspd = gimv->walkspd;
        zakow->gtype = gimv->type;
        objw->prty = 129;
        objw->reg3 = 0;
        objw->freg3 = 0.0f;
        objw->spd[1] = 0.0f;
        objw->posi[3] = 1.0f;
        objw->ang[0] = gimv->rotx0 / 360.0f * 2.0f * M_PIf;
        objw->ang[1] = gimv->rotx1 / 360.0f * 2.0f * M_PIf;
        objw->ang[2] = gimv->rotz0 / 360.0f * 2.0f * M_PIf;
        objw->ang[3] = gimv->rotz1 / 360.0f * 2.0f * M_PIf;
        objw->freg1 = gimv->roty0 / 360.0f * 2.0f * M_PIf;
        objw->freg2 = gimv->roty1 / 360.0f * 2.0f * M_PIf;
        objw->freg4 = objw->freg1;
        if (objw->gimmick == NULL) {
            objw->gimmick = (u32 *)GetGimWork();
            objw->bun0 = 1;
            GetMichiVec(&objw->rtw, objw->muki);
            objw->rot[1] = atan2(objw->muki[0], objw->muki[2]);
            objw->rot[0] = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[0], objw->ang[1]);
            objw->rot[2] = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[2], objw->ang[3]);
        } else {
            zakow->oldspd = zakow->wspd;
            objw->bun0 = 8;
        }
        gmw = (GIMWORK *)objw->gimmick;
        SETVECTOR(gmw->scale, 1.0f, 1.0f, gimv->scale / 4096.0f, 1.0f);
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
        objw->stat = 1;
        if (zakow->tekipic == 2148) {
            objw->stat = 0;
            gmw->hpo = hmp00;
            gmw->rtp = GimInitMichi(radr3);
            OkVModelSet(objw, zakow->tekipic, OkDrawHrVpoX, NULL);
            SETVECTOR(gmw->scale, 1.0f, 1.0f, 1.0f, 1.0f);
        } else if (zakow->tekipic == 2210) {
            gmw->hpo = hmp01;
            gmw->rtp = GimInitMichi(rtp00);
            OkVModelSet(objw, zakow->tekipic, OkDrawHrVpoX, NULL);
            SETVECTOR(gmw->scale, 1.0f, 1.0f, 1.0f, 1.0f);
            gimv->ytype = 0;
        } else {
            gmw->hpo = hmpp0;
            gmw->rtp = GimInitMichi(rtp03);
            OkVModelSet(objw, 2185, func_001C8120, NULL);
        }
        switch (gimv->ytype) {
            case 1:
                gmw->type = 2;
                break;
            case 2:
                gmw->type = 4;
                break;
        }
        objw->freg0 = 0.0f;
        objw->rot[1] = atan2(objw->muki[0], objw->muki[2]) + M_PIf;
        if (GameGbl.vision == 0xB10) {
            objw->rot[1] += objw->freg1;
        }
    }

    gmw = (GIMWORK *)objw->gimmick;
    ybak = objw->posi[1];
    objw->reg3 = 0;
    objw->rot[1] -= M_PIf;
    NORMRAD(objw->rot[1]);
    sub[objw->bun0](objw, zakow);

    objw->freg4 = OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->freg1, objw->freg2);
    if (zakow->tekipic != 2210) {
        GetMichiVec(&objw->rtw, objw->muki);
    }
    ang[0] = (OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[0], objw->ang[1]) - objw->rot[0]) / 32.0f;
    ang[2] = (OkGetMcnRadItp(gimv->target0, gimv->target1, zakow->michinori >> 12, objw->ang[2], objw->ang[3]) - objw->rot[2]) / 32.0f;
    objw->freg4 += objw->freg0;
    ang[1] = OkAngDef(objw->rot[1], atan2(objw->muki[0], objw->muki[2]) + objw->freg4) / 8.0f;
    objw->rot[1] += ang[1];
    objw->rot[0] += ang[0];
    objw->rot[2] += ang[2];
    // Retail normalises Y, X and Z twice at 0x001C90F4 and 0x001C91BC.
    NORMRAD(objw->rot[1]);
    NORMRAD(objw->rot[0]);
    NORMRAD(objw->rot[2]);
    NORMRAD(objw->rot[1]);
    NORMRAD(objw->rot[0]);
    NORMRAD(objw->rot[2]);
    if (gimv->rot[1] != 0.0f) {
        objw->freg0 += 2.0f * M_PIf / (3600.0f * gimv->rot[1]);
    }
    NORMRAD(objw->freg0);

    sceVu0UnitMatrix(gmw->hpo_mat);
    sceVu0RotMatrixZ(gmw->hpo_mat, gmw->hpo_mat, objw->rot[2]);
    sceVu0RotMatrixX(gmw->hpo_mat, gmw->hpo_mat, objw->rot[0]);
    sceVu0RotMatrixY(gmw->hpo_mat, gmw->hpo_mat, objw->rot[1]);
    if (zakow->tekipic == 2210) {
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);
    }
    if (zakow->tekipic == 2148) {
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[0], gmw->hpo_mat[0], gmw->scale[0]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[1], gmw->hpo_mat[1], gmw->scale[1]);
        sceVu0ScaleVectorXYZ(gmw->hpo_mat[2], gmw->hpo_mat[2], gmw->scale[2]);
    }
    sceVu0TransMatrix(gmw->hpo_mat, gmw->hpo_mat, objw->posi);
    objw->freg3 = objw->posi[1] - ybak;

    if (gmw->type & 2) {
        OkChkKloRouteYset(objw, gmw->rtp);
    }
    if (!(zakow->tekipic & 0x800)) {
        OkZMot(objw, zakow->tekipic);
    }
    OkZSe(objw, zakow->tekipic);
    zakow->flag2 = OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        freemem(objw->gimmick);
        objw->gimmick = NULL;
        OkKillObj(objw, NULL);
        return;
    }
    objw->rot[1] += M_PIf;
    NORMRAD(objw->rot[1]);
    zakow->ztimer++;
}
