#include "okanoyo/okalc.h"
#include "nakano/route.h"
#include "nakano/main.h"
#include "sdk/ee_vu0.h"
#include "sdk/ee_vu0_noreorder.h"

// Retail moving platform work, as in okgbs11.c.
typedef struct {
    u8 unk00[0x48];
    OBJWORK *gmp;
    u8 unk4C[0x8C];
    s32 michinori;
} ROUTE_GIMM_WORK;

typedef struct {
    u16 heroot;
    u16 stat;
    s32 myroot;
    s16 dis;
    s16 ydis;
    s16 option;
    s16 index;
    sceVu0FVECTOR posi;
    s16 tekipic;
    s16 myrootno;
    s16 stage;
    s16 res0;
    s16 res1;
    s16 rev;
    s16 mode;
    s16 reflag;
} ZAKO_SHUTUGEN;

extern struct {
    u8 unk[0x14];
    ZAKO_JALC00 *zako_jalc00;
    ZAKO_FALC00 *zako_falc00;
} tekidata;

extern ROUTE *pOKRoute[64];
extern s32 OkGetGimRouteAdr(s32 gmn);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern void GimMichiPosiXZ(RT_WRK *rtw, sceVu0FVECTOR pos, OBJWORK *objw);

s32 OkInitMichi(u32 *top) {
    s32 i;
    s32 rdatcnt;
    u32 *p = top;

    rdatcnt = *p++;
    for (i = 0; i < 64; i++)
        pOKRoute[i] = NULL;
    for (i = 0; i < rdatcnt; i++)
        pOKRoute[i] = (ROUTE *)((u8 *)top + *p++);
    pOKRoute[i] = NULL;
    return rdatcnt;
}

// The two projected endpoints are local to this retail debug loop.
void func_001F8E88(ROUTE *rtp) {
    sceVu0IVECTOR vi;
    sceVu0FVECTOR vf;
    sceVu0FVECTOR vf0;
    sceVu0FVECTOR vf1;

    for (; rtp->co != 0x7FFF && rtp->co != 0x7FFE; rtp++) {
        vi[0] = rtp->posi.x;
        vi[1] = rtp->posi.y;
        vi[2] = rtp->posi.z;
        ee_itof12(vf, vi);
        vf[3] = 1.0f;
        ee_load_matrix(GameGbl.wsm);
        ee_project_vector(vf0, vf);
        SETVEC(vf0, vf[0], vf[1], vf[2], vf[3]);
        vi[0] = rtp->posi.x + rtp->vec.x * rtp->co;
        vi[1] = rtp->posi.y + rtp->vec.y * rtp->co;
        vi[2] = rtp->posi.z + rtp->vec.z * rtp->co;
        ee_itof12(vf, vi);
        vf[3] = 1.0f;
        ee_load_matrix(GameGbl.wsm);
        ee_project_vector(vf1, vf);
        SETVEC(vf1, vf[0], vf[1], vf[2], vf[3]);
    }
}

ROUTE *OkGetMichiAdrs(s32 rno) {
    if (rno & 0x4000)
        return pOKRoute[rno & ~0x4000];
    if (rno & 0x2000)
        return (ROUTE *)OkGetGimRouteAdr(rno);
    return GetMichiAdrs(rno);
}

s32 OkSetRouteNo(RT_WRK *rtw, s32 rtn) {
    rtw->rtn = rtn;
    return (s32)(rtw->rtp = OkGetMichiAdrs(rtn));
}

s32 OkGetMichiNo(RT_WRK *rtw) {
    s32 i;

    if (rtw->rtn & 0x4000) {
        for (i = 0; pOKRoute[i] != NULL; i++) {
            if (pOKRoute[i] == rtw->rtp)
                return i | 0x4000;
        }
        return -1;
    }
    return GetMichiNo(rtw->rtp);
}

// Retail skips the return-value load for route -1 here and in the position setters.
s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type) {
    ROUTE_GIMM_WORK *gmc;

    if (rno != -1) {
        if (gmp != NULL && gmp != (OBJWORK *)-2) {
            if (gmp->stat1 != 0x2006 && gmp->stat1 != 0x2010) {
                gmc = gmp->work;
                OkSetRouteNo(rtw, gmp->reg6);
                SetMichinori(rtw, mcn + gmc->michinori);
                MichiPosiXZ(rtw, pos);
                pos[1] += gmp->posi[1];
            } else {
                OkSetRouteNo(rtw, rno);
                SetMichinori(rtw, mcn);
                GimMichiPosiXZ(rtw, pos, gmp);
            }
        } else {
            OkSetRouteNo(rtw, rno);
            SetMichinori(rtw, mcn);
            if (type == 1)
                MichiPosi(rtw, pos);
            else
                MichiPosiXZ(rtw, pos);
        }
        return mcn;
    }
}

s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type) {
    ROUTE_GIMM_WORK *gmc;
    OBJWORK *ggmp;
    RT_WRK tmp;

    if (gmp != NULL && gmp != (OBJWORK *)-2) {
        if (gmp->stat1 != 0x2006 && gmp->stat1 != 0x2010) {
            gmc = gmp->work;
            ggmp = gmc->gmp;
            if (ggmp != NULL) {
                tmp.rtp = gmp->rtw.rtp;
                SetMichinori(&tmp, mcn);
                GimMichiPosiXZ(&tmp, pos, ggmp);
                return mcn;
            } else {
                tmp.rtp = gmp->rtw.rtp;
                SetMichinori(&tmp, mcn + spd);
                if (type == 1) {
                    MichiPosi(&tmp, pos);
                } else {
                    MichiPosiXZ(&tmp, pos);
                }
                return mcn;
            }
        } else {
            SetMichinori(rtw, mcn);
            MichiMove(rtw, spd);
            GimMichiPosiXZ(rtw, pos, gmp);
        }
    } else {
        SetMichinori(rtw, mcn);
        MichiMove(rtw, spd);
        if (type == 1)
            MichiPosi(rtw, pos);
        else
            MichiPosiXZ(rtw, pos);
    }
    return mcn;
}

void OkMichiPosi2(RT_WRK *rtw, sceVu0FVECTOR vf) {
    s32 cnt = (s16)(rtw->cnt >> 12);
    ROUTE *rtp = &rtw->rtp[rtw->plc];
    f32 tmp = vf[1];
    sceVu0IVECTOR vi;

    vi[0] = rtp->posi.x + rtp->vec.x * cnt;
    vi[2] = rtp->posi.z + rtp->vec.z * cnt;
    ee_itof12(vf, vi);
    vf[1] = tmp;
}

f32 OkMichiPosiY(RT_WRK *rtw) {
    s32 cnt = (s16)(rtw->cnt >> 12);
    ROUTE *rtp = &rtw->rtp[rtw->plc];

    return rtp->posi.y + rtp->vec.y * cnt;
}

s32 OkSetPosition(OBJWORK *objw) {
    if (objw->reg6 != -1) {
        objw->rtw.rtp = GetMichiAdrs(objw->reg6);
        SetMichinori(&objw->rtw, objw->reg7);
        MichiPosiXZ(&objw->rtw, objw->posi);
        return objw->reg7;
    }
}

s32 OkSetPosition2(OBJWORK *objw) {
    if (objw->reg6 != -1) {
        SetRouteNo(&objw->rtw, objw->reg6);
        SetMichinori(&objw->rtw, objw->reg7);
        MichiPosi(&objw->rtw, objw->posi);
        return objw->reg7;
    }
}

s32 OkSetRoutePos(OBJWORK *objw, s32 type) {
    if (objw->reg6 != -1) {
        objw->rtw.rtp = GetMichiAdrs(objw->reg6);
        SetMichinori(&objw->rtw, objw->reg7);
        if (type == 1)
            MichiPosi(&objw->rtw, objw->posi);
        else
            MichiPosiXZ(&objw->rtw, objw->posi);
        return objw->reg7;
    }
}

s32 OkGetOutPos(ZAKO_SHUTUGEN *zakot, sceVu0FVECTOR pos) {
    s32 ret = 0;
    RT_WRK rtw;

    if (zakot->myrootno != -1) {
        ret = OkSetRouteNo(&rtw, zakot->myrootno);
        if (ret == -2)
            return ret;
        OkRoute2World2(OkGetGimOBJWORK(zakot->myrootno), &rtw, pos, zakot->myrootno, zakot->myroot << 12, 0);
    } else {
        pos[0] = zakot->posi[0];
        pos[2] = zakot->posi[2];
    }
    pos[1] = zakot->posi[1];
    pos[3] = 1.0f;
    return ret;
}

s32 OkGetOutPos2(ZAKO_SHUTUGEN *ztbl) {
    s32 ret = 0;
    RT_WRK rtw;
    s32 rno;
    ZAKO_FALC00 *tbl;

    switch (ztbl->stat) {
        default:
            return 0;
        case 0x803:
            tbl = &((ZAKO_FALC00 *)tekidata.zako_jalc00)[ztbl->option];
            break;
        case 0x804:
            tbl = &tekidata.zako_falc00[ztbl->option];
            break;
    }
    rno = tbl->pad2;
    if (rno != -1) {
        ret = OkSetRouteNo(&rtw, rno);
        if (ret == -2)
            return ret;
    }
    return ret;
}

s32 OkR2W(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type) {
    ROUTE_GIMM_WORK *gmc;

    if (rno != -1) {
        if (gmp != NULL && gmp != (OBJWORK *)-2 && gmp->stat1 == 0x2005) {
            gmc = gmp->work;
            OkSetRouteNo(rtw, gmp->reg6);
            SetMichinori(rtw, mcn + gmc->michinori);
            MichiPosiXZ(rtw, pos);
            pos[1] += gmp->posi[1];
            return mcn + gmc->michinori;
        } else {
            OkSetRouteNo(rtw, rno);
            SetMichinori(rtw, mcn);
            if (rno & 0x2000)
                GimMichiPosiXZ(rtw, pos, gmp);
            else if (type == 1)
                MichiPosi(rtw, pos);
            else
                MichiPosiXZ(rtw, pos);
        }
        return mcn;
    }
}

// This variant of MichiBunki1 keeps the closest segment in the supplied route.
s32 func_001F9800(RT_WRK *rtw, sceVu0FVECTOR pos, ROUTE *rtp) {
    sceVu0FVECTOR vw1, vw2, vf, vf2, rpf, rvf;
    sceVu0IVECTOR vi;
    ROUTE *crtp;
    s32 flag = 0;
    s32 lp2, plc;
    f32 cntf, workf, minf, lcof;
    f32 af, bf, cf, cof;

    crtp = rtw->rtp;
    plc = rtw->plc;
    minf = 100000000.0f;
    vi[3] = 4096;
    vf[3] = 1.0f;
    for (lp2 = 0; rtp->co != 0x7FFF && rtp->co != 0x7FFE; lp2++, rtp++) {
        vi[0] = rtp->posi.x;
        vi[1] = rtp->posi.y;
        vi[2] = rtp->posi.z;
        ee_itof12(rpf, vi);
        vi[0] = rtp->vec.x;
        vi[1] = rtp->vec.y;
        vi[2] = rtp->vec.z;
        ee_itof12(rvf, vi);
        sceVu0SubVector(vf, pos, rpf);
        ee_square(vw1, vf);
        bf = vw1[0] + vw1[1] + vw1[2];
        cof = rtp->co;
        vf[0] = pos[0] - (rpf[0] + rvf[0] * cof);
        vf[1] = pos[1] - (rpf[1] + rvf[1] * cof);
        vf[2] = pos[2] - (rpf[2] + rvf[2] * cof);
        ee_square(vw1, vf);
        af = vw1[0] + vw1[1] + vw1[2];
        cf = cof;
        lcof = (bf + cf * cf - af) / (2.0f * cf);
        vf2[0] = pos[0] - (rpf[0] + rvf[0] * lcof);
        vf2[1] = pos[1] - (rpf[1] + rvf[1] * lcof);
        vf2[2] = pos[2] - (rpf[2] + rvf[2] * lcof);
        ee_square_noreorder(vw2, vf2);
        workf = vw2[0] + vw2[1] + vw2[2];
        if (workf < minf) {
            flag = 1;
            plc = lp2;
            cntf = lcof;
            minf = workf;
            crtp = rtp;
        }
    }

    if (flag == 1) {
        rtw->plc = plc;
        vf[0] = cntf;
        vi[0] = vf[0] * 4096.0f;
        rtw->cnt = vi[0];
        rtw->rtp = crtp;
        return 0;
    }
    return -1;
}
