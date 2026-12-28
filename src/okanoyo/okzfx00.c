#include "okanoyo/okio.h"
#include "okanoyo/okzfl00.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct {
    ZAKO_BORN zgene;
    f32 height;
    s32 lno0;
    s32 lno1;
    s32 pad0;
} GIMM_FIX00;

extern struct {
    u8 unk[0xCC];
    GIMM_FIX00 *gimm_fix00;
} tekidata;

extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern OBJWORK *OkGetKloPtr(void);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern s32 OkZakoKLHitCheck4(OBJWORK *objw, HITTBL2 *zhit);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *zhit);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkModelSetV(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkDrawHrVpo0(OBJWORK *objw);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

void func_001F2F80(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX00 *zakom = &tekidata.gimm_fix00[objw->option];

    if (zakom->zgene.look & 1) {
        if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
            objw->bun0 = 6;
            zakow->timer = 0;
        }
    } else {
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

void func_001F2FF8(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    HITTBL2 *hittbl;
    HITTBL2 hit;
    s16 hitflag;
    OBJWORK *klo = OkGetKloPtr();

    hittbl = OkZakoDefHITTBL2(zakow->tekipic);
    hit.len = hittbl->len;
    hit.yoff = hittbl->yoff;
    hit.ysize = hittbl->ysize;
    if ((hitflag = OkZakoKLHitCheck4(objw, &hit)) != 0) {
        klo->hitram |= hitflag;
    }
    if (OkBalloonHitCheck3(objw, &hit) != NULL) {
        hitflag |= 1;
    }
    if (hitflag) {
        switch (zakow->tekipic) {
            case 72:
            case 74:
            case 76:
            case 78:
            case 80:
            case 81:
            case 82:
            case 83:
            case 84:
            case 86:
                objw->bun0 = 3;
                objw->spd[0] = 0.0f;
                objw->spd[2] = 0.0f;
                zakow->timer = 0;
                break;
        }
    }
}

void func_001F30E8(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    GIMM_FIX00 *zakom = &tekidata.gimm_fix00[objw->option];
    tOBJECT2 *tOp;

    if (objw->_hOp != NULL) {
        tOp = (tOBJECT2 *)objw->_hOp;
        if (tOp->pSfx != NULL) {
            EraseSfxObject(tOp->pSfx);
        }
        if (tOp->pMir != NULL) {
            EraseSfxObject(tOp->pMir);
        }
        freemem(objw->_hOp);
        objw->_hOp = NULL;
    }
    switch (zakow->tekipic) {
        case 80:
            OkModelSetT(objw, 73, OkDrawGeneralT, OkDrawGeneralMirT);
            break;
        case 81:
            OkModelSetT(objw, 75, OkDrawGeneralT, OkDrawGeneralMirT);
            break;
        case 82:
            OkModelSetT(objw, 77, OkDrawGeneralT, OkDrawGeneralMirT);
            break;
        case 83:
            OkModelSetT(objw, 79, OkDrawGeneralT, OkDrawGeneralMirT);
            break;
        case 86:
            OkModelSetT(objw, 85, OkDrawGeneralT, OkDrawGeneralMirT);
            zakow->tekipic = 85;
            break;
        default:
            OkModelSetT(objw, zakow->tekipic + 1, OkDrawGeneralT, OkDrawGeneralMirT);
            zakow->tekipic++;
            break;
    }
    OkSetLight(objw, zakom->lno0, zakom->lno1, -1, 0, objw->posi[1], 0);
    SetActIp(((tOBJECT2 *)objw->_hOp)->pSfx, 2);
    zakow->timer = 0;
    objw->bun0 = 4;
    objw->spd[1] = 0.05f;
    OkSeOnReq(objw, 16);
    objw->reg1 = 1;
}

void func_001F32A0(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    if (zakow->timer >= 60) {
        objw->bun0 = 5;
        zakow->timer = 0;
    }
    if (zakow->timer >= 2) {
        objw->reg1 = 0;
    }
    objw->spd[1] += 0.5f;
    zakow->timer++;
}

void func_001F32F0(OBJWORK *objw, ZAKO_WORK3 *zakow) {
}

void func_001F32F8(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    objw->posi[0] = objw->ang[0] + ((64 - rand()) & 31) / 4.0f;
    objw->posi[2] = objw->ang[2] + ((64 - rand()) & 31) / 4.0f;
    objw->spd[1] = objw->spd[3];
    if (zakow->timer >= 120) {
        zakow->timer = 0;
        objw->bun0 = 2;
        objw->spd[1] = 0.0f;
    } else {
        zakow->timer++;
    }
}

void func_001F33C0(OBJWORK *objw) {
}

static void (*Move_Sub[])(OBJWORK *, ZAKO_WORK3 *) = {
    NULL, func_001F2F80, func_001F2FF8, func_001F30E8, func_001F32A0, func_001F32F0, func_001F32F8
};

void func_001F33C8(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    GIMM_FIX00 *zakom = &tekidata.gimm_fix00[objw->option];

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        switch (zakow->tekipic) {
            default:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                break;
            case 80:
            case 81:
            case 82:
            case 83:
            case 86:
                OkModelSetV(objw, zakow->tekipic, OkDrawHrVpo0, NULL);
                break;
        }
        switch (zakow->tekipic) {
            case 72:
            case 74:
            case 76:
            case 78:
            case 80:
            case 81:
            case 82:
            case 83:
                objw->spd[3] = -3.0f;
                break;
            default:
                objw->spd[3] = 3.0f;
                break;
        }
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        COPYVECTOR(objw->ang, objw->posi);
        objw->spd[1] = 0.0f;
        objw->rot[1] = M_TWOPIf * zakom->pad0 / 360.0f;
        NORMRAD(objw->rot[1]);
        zakow->gspd = 1.0f;
        objw->bun0 = 1;
        OkSetLight(objw, zakom->lno0, zakom->lno1, -1, 0, objw->posi[1], 0);
        objw->reg1 = 0;
    }
    if (objw->bun0 == 63) {
        return;
    }
    Move_Sub[objw->bun0](objw, zakow);
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        return;
    }
    if (objw->reg1 == 0) {
        OkPoseZako1(objw, zakow->flag2);
        if (OkDisappearChk(objw) == -1) {
            OkKillObj(objw, NULL);
            return;
        }
    }
    objw->posi[1] += objw->spd[1];
    objw->posi[0] += objw->spd[0];
    objw->posi[2] += objw->spd[2];
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
}
