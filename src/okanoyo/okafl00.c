#include "okanoyo/okalc.h"
#include "okanoyo/okzfl00.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "nakano/k_math.h"
#include "nakano/route.h"

extern struct {
    u8 unk[0x18];
    ZAKO_FALC00 *zako_falc00;
} tekidata;

extern f32 OkGetDistanceXZ(sceVu0FVECTOR p0, sceVu0FVECTOR p1);
extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern s32 OkSetRouteNo(RT_WRK *rtw, s32 rtn);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern void func_002570C8(OBJWORK *objw);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern void OkgimInit(OBJWORK *objw, s32 tekipic);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 tekipic, s32 spd);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void func_00257148(OBJWORK *objw);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkhobjScaleUp(OBJWORK *objw, f32 target, f32 div);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

void SetTekiSpd(OBJWORK *teki, ZAKO_FALC00 *zakom, sceVu0FVECTOR g) {
    sceVu0FVECTOR pos;

    pos[0] = teki->ang[0];
    pos[1] = teki->ang[1];
    pos[2] = teki->ang[2];
    teki->spd[0] = (pos[0] - teki->posi[0]) / zakom->time;
    teki->spd[1] = (pos[1] - teki->posi[1]) / zakom->time;
    teki->spd[2] = (pos[2] - teki->posi[2]) / zakom->time;
    if (zakom->width | zakom->height) {
        sceVu0FVECTOR vec;
        sceVu0FVECTOR sang;
        sceVu0FMATRIX mat;

        vec[0] = zakom->width * 2.0f / (zakom->time / 2);
        vec[1] = zakom->height * 2.0f / (zakom->time / 2);
        vec[2] = 0.0f;
        sang[0] = -_atan2(pos[1] - teki->posi[1], OkGetDistanceXZ(teki->posi, pos));
        sang[1] = _atan2(pos[0] - teki->posi[0], pos[2] - teki->posi[2]);
        sang[2] = 0.0f;
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, sang[1]);
        sceVu0RotMatrixX(mat, mat, sang[0]);
        sceVu0RotMatrixZ(mat, mat, sang[2]);
        sceVu0ApplyMatrix(vec, mat, vec);
        g[0] = -vec[0] / (zakom->time / 2);
        g[1] = -vec[1] / (zakom->time / 2);
        g[2] = -vec[2] / (zakom->time / 2);
        teki->spd[0] += vec[0];
        teki->spd[1] += vec[1];
        teki->spd[2] += vec[2];
    } else {
        g[0] = g[1] = g[2] = 0.0f;
    }
}

static void Fhai11_Stop_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FALC00 *zakom = zakow->movetbl;

    if (zakom->zgene.herootno < 0 || OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

static void Fhai11_Stop2_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FALC00 *zakom = zakow->movetbl;
    s64 mcndef;

    if (zakow->timer <= zakom->wait) {
        return;
    }
    if ((objw->reg6 & 0x2000) || (zakom->pad2 & 0x2000)) {
        SetTekiSpd(objw, zakom, zakow->vec1);
        objw->muki[0] = objw->spd[0];
        objw->muki[1] = objw->spd[1];
        objw->muki[2] = objw->spd[2];
        objw->bun0 = 3;
        zakow->timer = 0;
    } else if (objw->reg6 == -1 || zakom->pad2 == -1) {
        SetTekiSpd(objw, zakom, zakow->vec1);
        objw->muki[0] = objw->spd[0];
        objw->muki[1] = objw->spd[1];
        objw->muki[2] = objw->spd[2];
        objw->bun0 = 3;
        zakow->timer = 0;
    } else {
        mcndef = (s64)zakom->pad3 << 12;
        mcndef -= objw->reg7;
        objw->reg0 = mcndef / zakom->time;
        objw->spd[1] = (objw->ang[1] - objw->posi[1]) / zakom->time;
        objw->bun0 = 5;
        zakow->timer = 0;
        OkSetRouteNo(&objw->rtw, objw->reg6);
        SetMichinori(&objw->rtw, objw->reg7);
    }
}

static void func_001B9780(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FALC00 *zakom = zakow->movetbl;
    ZSUB_WORK *zsub = objw->prim;

    objw->spd[0] += zakow->vec1[0];
    objw->spd[1] += zakow->vec1[1];
    objw->spd[2] += zakow->vec1[2];
    zsub->zltw.lip = 4096.0f * zakow->timer / zakom->time;
    if (zakow->timer > zakom->time) {
        objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
        objw->bun0 = 4;
    }
}

static void func_001B9820(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FALC00 *zakom = zakow->movetbl;

    MichiMove(&objw->rtw, objw->reg0);
    MichiPosiXZ(&objw->rtw, objw->posi);
    if (zakow->timer > zakom->time) {
        objw->bun0 = 4;
    }
}

static void func_001B9898(OBJWORK *objw, ZAKO_WORK3 *zakow) {
}

void func_001B98A0(OBJWORK *objw) {
    static void (*MoveSub[])(OBJWORK *, ZAKO_WORK3 *) = {
        NULL, Fhai11_Stop_Sub, Fhai11_Stop2_Sub, func_001B9780, func_001B9898, func_001B9820
    };
    ZAKO_WORK3 *zakow = objw->work;
    ZAKO_FALC00 *zakom = zakow->movetbl;
    s32 mcn;
    s32 mcnbak;

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        zakow->movetbl = &tekidata.zako_falc00[objw->option];
        zakom = zakow->movetbl;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        ZMOTSET(zakow, 17);
        if (objw->pad1 == 1) {
            OkhobjScaleSet(objw, 0.0f);
            objw->pad1 = 0;
        }
        switch (zakow->tekipic) {
            case 9:
            case 39:
            case 42:
                zakow->flag = 0x20;
                break;
            case 19:
                OkSeOnReqOnly(objw, 17);
                objw->stat = zakom->pad0;
                if (objw->stat < 2) {
                    objw->stat = 120;
                }
                break;
            case 23:
                OkSeOnReqOnly(objw, 16);
                func_002570C8(objw);
                break;
        }
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        COPYVECTOR(objw->ang, zakom->posi);
        if (zakom->pad2 != -1) {
            s32 mcn = zakom->pad3 << 12;
            s32 rno = zakom->pad2;
            sceVu0FVECTOR pos;

            zakow->rtn = rno;
            zakow->mcn = mcn;
            if (rno != -1 && (rno & 0x2000)) {
                zakow->gmp = OkGetGimOBJWORK(rno);
            }
            pos[1] = zakom->posi[1];
            zakow->jumpspd = OkRoute2World2(zakow->gmp, &objw->rtw, pos, rno, mcn, 0);
            zakow->mcn = zakow->jumpspd;
            objw->ang[0] = pos[0];
            objw->ang[2] = pos[2];
            if (rno != -1 && (rno & 0x2000)) {
                objw->ang[1] = pos[1] + zakow->gmp->posi[1];
            }
            COPYVECTOR(zakow->vec2, objw->ang);
        }
        objw->bun0 = 1;
        zakow->flag = 0;
        zakow->flag2 = -1;
        zakow->look = zakom->zgene.look;
        if (zakow->tekipic == 90) {
            OkgimInit(objw, zakow->tekipic);
        }
        OkSetLight(objw, zakom->lno0, zakom->lno1, zakom->pad2, zakom->pad3, objw->ang[1], 1);
        if (zakom->juryoku > 0.0f) {
            zakow->gspd = 1.0f;
        } else {
            zakow->gspd = -1.0f;
        }
    }
    mcnbak = GetMichinori(&objw->rtw);
    if (objw->bun0 == 63) {
        return;
    }
    MoveSub[objw->bun0](objw, zakow);
    mcn = GetMichinori(&objw->rtw);
    if (objw->gimmick != NULL) {
        OkgimHit(objw, objw->posi, zakow->tekipic, mcn - mcnbak);
    }
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        if (objw->stat0 == 0 && zakow->tekipic == 23) {
            func_00257148(objw);
        }
        return;
    }
    OkZMot(objw, zakow->tekipic);
    OkZSe(objw, zakow->tekipic);
    OkhobjScaleUp(objw, OkZakoDefScale(zakow->tekipic), 8.0f);
    func_001F1358(objw);
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    }
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (zakow->gmp != NULL) {
        s32 rno;

        objw->posi[0] += zakow->gmp->spd[0];
        objw->posi[1] += zakow->gmp->spd[1];
        objw->posi[2] += zakow->gmp->spd[2];
        rno = zakom->pad2;
        if (rno != -1 && (rno & 0x2000)) {
            zakow->jumpspd += zakow->gmp->reg3;
            SetMichinori(&objw->rtw, zakow->jumpspd);
        }
        if (GameGbl.vision == 0x40B) {
            sceVu0FVECTOR pos;
            mcn = zakom->pad3 << 12;
            rno = zakom->pad2;
            OkRoute2World2(zakow->gmp, &objw->rtw, pos, rno, mcn, 1);
            objw->posi[0] += pos[0] - zakow->vec2[0];
            objw->posi[2] += pos[2] - zakow->vec2[2];
            sceVu0CopyVector(zakow->vec2, pos);
        }
    }
    zakow->timer++;
}
