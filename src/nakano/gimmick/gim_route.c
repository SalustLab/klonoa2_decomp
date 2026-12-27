#include "sdk/ee_vu0.h"
#include "nakano/gimmick/gimsys.h"
#include "nakano/route.h"

ROUTE *GimInitMichi(u32 *adr) {
    return (ROUTE *)((u32)adr + adr[1]);
}

s32 GimMichiBunki(RT_WRK *rtw, sceVu0FVECTOR pos, sceVu0FMATRIX mat, ROUTE *rtp) {
    sceVu0FVECTOR vw1;
    sceVu0FVECTOR vw2;
    sceVu0FVECTOR vf;
    sceVu0FVECTOR vf2;
    sceVu0FVECTOR rpf;
    sceVu0FVECTOR rvf;
    sceVu0IVECTOR vi;
    ROUTE *lrtp;
    ROUTE *crtp;
    s32 lp2;
    s32 plc;
    f32 cntf;
    f32 workf;
    f32 minf;
    f32 lcof;
    f32 af;
    f32 bf;
    f32 cof;

    crtp = rtw->rtp;
    plc = rtw->plc;
    minf = 100000000.0f;
    vi[3] = 4096;
    vf[3] = 1.0f;
    lrtp = rtp;
    for (lp2 = 0; lrtp->co != 0x7FFF && lrtp->co != 0x7FFE; lp2++, lrtp++) {
        vi[0] = lrtp->posi.x;
        vi[1] = lrtp->posi.y;
        vi[2] = lrtp->posi.z;
        rpf[0] = vi[0] / 4096.0f;
        rpf[1] = vi[1] / 4096.0f;
        rpf[2] = vi[2] / 4096.0f;
        rpf[3] = 1.0f;
        vi[0] = lrtp->vec.x;
        vi[1] = lrtp->vec.y;
        vi[2] = lrtp->vec.z;
        rvf[0] = vi[0] / 4096.0f;
        rvf[1] = vi[1] / 4096.0f;
        rvf[2] = vi[2] / 4096.0f;
        rvf[3] = 1.0f;
        cof = lrtp->co;
        rvf[0] = cof * rvf[0] + rpf[0];
        rvf[1] = cof * rvf[1] + rpf[1];
        rvf[2] = cof * rvf[2] + rpf[2];
        sceVu0ApplyMatrix(rpf, mat, rpf);
        sceVu0ApplyMatrix(rvf, mat, rvf);

        vf[0] = pos[0] - rpf[0];
        vf[1] = pos[1] - rpf[1];
        vf[2] = pos[2] - rpf[2];
        vw1[0] = vf[0] * vf[0];
        vw1[1] = vf[1] * vf[1];
        vw1[2] = vf[2] * vf[2];
        bf = vw1[0] + vw1[1] + vw1[2];
        if (!(bf > 1048576.0f)) {
            cof = lrtp->co;
            vf[0] = pos[0] - rvf[0];
            vf[1] = pos[1] - rvf[1];
            vf[2] = pos[2] - rvf[2];
            vw1[0] = vf[0] * vf[0];
            vw1[1] = vf[1] * vf[1];
            vw1[2] = vf[2] * vf[2];
            af = vw1[0] + vw1[1] + vw1[2];
            lcof = (bf + cof * cof - af) / (2.0f * cof);
            if (!(lcof < -16.0f) && !(lcof > cof + 16.0f)) {
                // Retail ranks segments by distance to the transformed endpoint.
                vf2[0] = pos[0] - rvf[0];
                vf2[1] = pos[1] - rvf[1];
                vf2[2] = pos[2] - rvf[2];
                vw2[0] = vf2[0] * vf2[0];
                vw2[1] = vf2[1] * vf2[1];
                vw2[2] = vf2[2] * vf2[2];
                workf = vw2[0] + vw2[1] + vw2[2];
                if (workf < minf) {
                    plc = lp2;
                    cntf = lcof;
                    minf = workf;
                    crtp = rtp;
                }
            }
        }
    }

    if (crtp != rtw->rtp) {
        rtw->plc = plc;
        vf[0] = cntf;
        vi[0] = vf[0] * 4096.0f;
        rtw->cnt = vi[0];
        rtw->rtp = crtp;
        return 0;
    } else {
        return -1;
    }
}

void GimMichiPosiXZ(RT_WRK *rtw, sceVu0FVECTOR pos, OBJWORK *objw) {
    s32 cnt = (s16)(rtw->cnt >> 12);
    ROUTE *rtp = &rtw->rtp[rtw->plc];
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR vf;

    if (gim != NULL) {
        vi[0] = rtp->posi.x + rtp->vec.x * cnt;
        vi[1] = rtp->posi.y + rtp->vec.y * cnt;
        vi[2] = rtp->posi.z + rtp->vec.z * cnt;
        ee_itof12(vf, vi);
        vf[3] = 1.0f;
        sceVu0ApplyMatrix(vf, gim->hpo_mat, vf);
        pos[0] = vf[0];
        pos[2] = vf[2];
    }
}

f32 func_002208A8(RT_WRK *rtw, OBJWORK *objw) {
    s32 cnt = (s16)(rtw->cnt >> 12);
    ROUTE *rtp = &rtw->rtp[rtw->plc];
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR vf;

    if (gim != NULL) {
        vi[0] = rtp->posi.x + rtp->vec.x * cnt;
        vi[1] = rtp->posi.y + rtp->vec.y * cnt;
        vi[2] = rtp->posi.z + rtp->vec.z * cnt;
        ee_itof12(vf, vi);
        vf[3] = 1.0f;
        sceVu0ApplyMatrix(vf, gim->hpo_mat, vf);
        return vf[1];
    }
    /* Retail leaves the return register untouched without a gimmick. */
}

s32 GimGetMichiNo(OBJWORK *objw) {
    HERO_WORK *herow = objw->work;

    if (objw->reg0 & 0x200) {
        return GetMichiNo(herow->okuyuka->rtw.rtp);
    } else {
        return -1;
    }
}

s32 GimGetMichinori(OBJWORK *objw) {
    HERO_WORK *herow = objw->work;

    if (objw->reg0 & 0x200) {
        return GetMichinori(&herow->okuyuka->rtw);
    } else {
        return -1;
    }
}

void GimGetMichiVec(RT_WRK *rtw, sceVu0FVECTOR vec, OBJWORK *objw) {
    ROUTE *rtp = &rtw->rtp[rtw->plc];
    GIMWORK *gim = (GIMWORK *)objw->gimmick;
    sceVu0IVECTOR vi;
    sceVu0FVECTOR vf;

    if (gim != NULL) {
        vi[0] = rtp->vec.x;
        vi[1] = rtp->vec.y;
        vi[2] = rtp->vec.z;
        ee_itof12(vf, vi);
        vf[3] = 0.0f;
        sceVu0ApplyMatrix(vec, gim->hpo_mat, vf);
    }
}

OBJWORK *nkObjRouteBunki(OBJWORK *objw) {
    OBJWORK *obj;
    OBJWORK *hit;
    s32 i;

    obj = SysGbl.objwork;
    hit = NULL;
    for (i = 0; i < SysGbl.n_objw; i++, obj++) {
        GIMWORK *gim = (GIMWORK *)obj->gimmick;

        if (gim != NULL && gim->rtp != NULL) {
            if (GimMichiBunki(&objw->rtw, objw->posi, gim->hpo_mat, gim->rtp) != -1) {
                hit = obj;
            }
        }
    }
    return hit;
}
