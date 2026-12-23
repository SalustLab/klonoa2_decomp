#include "okanoyo/okmain.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "take/motsys.h"
#include "take/motsys2.h"
#include "take/object.h"

typedef struct { // 0x40
    ZAKO_BORN zgene;
    s32 rdat;
    s32 out;
    s32 cnt;
    s32 x_time;
    s32 o_rno;
    f32 o_yofs;
    s32 o_mcn;
    s32 o_time;
    s32 t_rno;
    f32 t_yofs;
    s32 t_mcn;
    s32 t_time;
} ITEM_SWIT00;

typedef struct { // 0x50
    tOBJECT2 *dsp;
    tOBJECT2 *dbp;
    s32 type;
    s32 pad1;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR tmp;
    OBJWORK *eff;
} SW_WORK;

extern void OkhObjScaleUpXZ(tOBJECT2 *hOp, f32 target, f32 div);
extern void OkTObjScaleffo(sceVu0FVECTOR out, f32 rad, f32 mult, f32 org);
extern OBJWORK *OkGetKloPtr(void);
extern void abSetItemptclA(sceVu0FVECTOR pos, f32 h, s32 type, s32 time);
extern void func_002B30D0(OBJWORK *objw, sceVu0FVECTOR scale);
extern OBJWORK *func_002CD750(OBJWORK *objw, sceVu0FVECTOR pos, s32 type, s32 time);
extern void OkSetSwitchID(s32 id);
extern void OkSwSwitchID(s32 id);
extern void OkReSetSwitchID(s32 id);
extern void OkSetCSwitchID(s32 id, s32 *flag, s32 count, s32 bit);
extern void OkReSetCSwitchID(s32 id, s32 *flag, s32 count, s32 bit);
extern void OkhObjScaleUp0(tOBJECT2 *hOp, f32 add);
extern void OkhObjScaleSet(tOBJECT2 *hOp, f32 scale);
extern void thunk_FUN_002cee58(OBJWORK *objw);
extern s32 OkSeOnReqI(sceVu0FVECTOR pos, s32 se_no, s32 *sebuf, s32 bufc);
extern s32 OkSeOffReqI(sceVu0FVECTOR pos, s32 se_no, s32 *sebuf, s32 bufc);

void OkM_ElfStdMot(OBJWORK *objw) {
    tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;
    SFXOBJ *sfx = tOp->pSfx;

    if (objw->stat0 && sfx != NULL) {
        SetAct(sfx, 2);
    }
}

void func_001CFE80(OBJWORK *objw, s32 type, s32 ret, s32 nextpic) {
    tOBJECT2 *tOp = (tOBJECT2 *)objw->_hOp;
    SFXOBJ *sfx;
    f32 h;
    sceVu0FVECTOR tmp;
    ZAKO_WORK *zakow = objw->work;

    if (ret == -1 && objw->reg2 == 0) {
        if (type == 17) {
            objw->posi[1] -= sinf(M_TWOPIf * objw->rot[3] / 30.0f) / 4.0f;
            objw->rot[3]++;
            if (objw->rot[3] > 120.0f) {
                objw->rot[3] = 0.0f;
            }
        } else {
            objw->rot[1] += M_PIf / 128.0f;
            NORMRAD(objw->rot[1]);
        }
    } else {
        switch (type) {
            case 2:
            case 3:
            case 5:
            case 9:
                switch (objw->reg2) {
                    case 0:
                        abSetItemptclA(objw->posi, 0.0f, 9, 30);
                        objw->rot[3] = 0.0f;
                        objw->reg2++;
                        break;
                    case 1:
                        if (objw->rot[3] < 60.0f) {
                            objw->rot[1] += M_PI_8f - M_PI_8f * objw->rot[3] / 30.0f;
                        }
                        NORMRAD(objw->rot[1]);
                        if (objw->rot[3] > 54.0f) {
                            OkhObjScaleUpXZ((tOBJECT2 *)objw->_hOp, 0.0f, 4.0f);
                            objw->posi[1]--;
                        }
                        objw->rot[3]++;
                        break;
                    case 2:
                        break;
                }
                break;
            case 17:
                switch (objw->reg2) {
                    case 0:
                        abSetItemptclA(objw->posi, 10.0f, 8, 20);
                        objw->rot[3] = 0.0f;
                        objw->reg2++;
                        break;
                    case 1:
                        if (objw->rot[3] < 60.0f) {
                            objw->rot[2] += M_PI_8f - M_PI_8f * objw->rot[3] / 30.0f;
                        }
                        NORMRAD(objw->rot[2]);
                        objw->rot[3]++;
                        break;
                    case 2:
                        break;
                }
                break;
            case 32:
            case 33:
                sfx = tOp->pSfx;
                if (objw->freg0 != 0.0f) {
                    objw->freg0--;
                    h = sinf(objw->freg2) * objw->freg0 / 60.0f / 2.0f;
                    objw->freg2 += M_TWOPIf / 30.0f;
                    NORMRAD(objw->freg2);
                    OkTObjScaleffo(tmp, objw->freg2, h, OkZakoDefScale(type | 0x100));
                    SetObjScale(sfx, tmp);
                }
                switch (objw->reg2) {
                    case 0:
                        if (objw->stat0 && sfx != NULL) {
                            SetAct(sfx, 2);
                        }
                        objw->reg2++;
                        break;
                    case 1:
                        break;
                    case 2:
                        return;
                }
                break;
            case 34:
                if (objw->freg0 != 0.0f) {
                    objw->freg0--;
                    h = sinf(objw->freg2) * objw->freg0 / 60.0f;
                    objw->freg2 += M_TWOPIf / 30.0f;
                    NORMRAD(objw->freg2);
                    OkTObjScaleffo(tmp, objw->freg2, h, OkZakoDefScale(nextpic | 0x100));
                    sfx = tOp->pSfx;
                    if (sfx != NULL) {
                        SetObjScale(sfx, tmp);
                    }
                    if (zakow->prt != NULL) {
                        h = sinf(objw->freg2) * objw->freg0 / 60.0f * 20.0f;
                        OkTObjScaleffo(tmp, objw->freg2, h, 40.0f);
                        tmp[3] = 1.0f;
                        func_002B30D0(zakow->prt, tmp);
                    }
                }
                break;
            case 6:
                switch (objw->reg2) {
                    case 0:
                        sfx = tOp->pSfx;
                        if (objw->stat0 && sfx != NULL) {
                            SetAct(sfx, 2);
                        }
                        abSetItemptclA(objw->posi, 10.0f, 64, 20);
                        objw->rot[3] = 0.0f;
                        objw->spd[3] = 0.0f;
                        objw->reg2++;
                        // fall through
                    case 1:
                        if (objw->spd[3] > 20.0f) {
                            objw->spd[3] = 0.0f;
                        } else if (objw->spd[3] > 15.0f) {
                            objw->rot[2] += M_PIf / 64.0;
                        } else if (objw->spd[3] > 5.0f) {
                            objw->rot[2] -= M_PIf / 64.0;
                        } else {
                            objw->rot[2] += M_PIf / 64.0;
                        }
                        if (objw->rot[3] > 54.0f) {
                            OkhObjScaleUpXZ((tOBJECT2 *)objw->_hOp, 0.0f, 4.0f);
                            objw->posi[1] -= 1.0f;
                        }
                        if (objw->rot[3] < 60.0f) {
                            objw->rot[1] += M_PI_8f - M_PI_8f * objw->rot[3] / 30.0f;
                        }
                        NORMRAD(objw->rot[1]);
                        objw->spd[3]++;
                        objw->rot[3]++;
                        break;
                }
                break;
            case 4:
                switch (objw->reg2) {
                    case 0:
                        abSetItemptclA(objw->posi, 10.0f, 2, 20);
                        objw->spd[3] = 0.0f;
                        objw->rot[3] = 0.0f;
                        objw->reg2++;
                        // fall through
                    case 1:
                        if (objw->spd[3] > 20.0f) {
                            objw->spd[3] = 0.0f;
                        } else if (objw->spd[3] > 15.0f) {
                            objw->rot[2] += M_PIf / 64.0;
                        } else if (objw->spd[3] > 5.0f) {
                            objw->rot[2] -= M_PIf / 64.0;
                        } else {
                            objw->rot[2] += M_PIf / 64.0;
                        }
                        if (objw->rot[3] > 54.0f) {
                            OkhObjScaleUpXZ((tOBJECT2 *)objw->_hOp, 0.0f, 4.0f);
                            objw->posi[1] -= 2.0f;
                        }
                        if (objw->rot[3] < 60.0f) {
                            objw->rot[1] += M_PI_8f - M_PI_8f * objw->rot[3] / 30.0f;
                        }
                        NORMRAD(objw->rot[1]);
                        objw->spd[3]++;
                        objw->rot[3]++;
                        break;
                }
                break;
            case 7:
                if (objw->reg2 == 0) {
                    sfx = tOp->pSfx;
                    if (objw->stat0 && sfx != NULL) {
                        SetAct(sfx, 5);
                    }
                    objw->rot[3] = 0.0f;
                    objw->spd[1] = 0.0f;
                    objw->spd[0] = 0.0f;
                    objw->spd[2] = 400.0f;
                    objw->spd[3] = 10.0f;
                } else if (objw->reg2 > 360 && objw->reg2 < 390) {
                    sceVu0FVECTOR tmp;

                    SETVECTOR(tmp, objw->posi[0], objw->posi[1] - 40.0f, objw->posi[2], 1.0f);
                    abSetItemptclA(tmp, 0.0f, 5, 10);
                    if (objw->rot[3] < 60.0f) {
                        objw->rot[1] += M_PI_8f - M_PI_8f * objw->rot[3] / 30.0f;
                    }
                    NORMRAD(objw->rot[1]);
                    OkhObjScaleUp((tOBJECT2 *)objw->_hOp, 0.0f, 16.0f);
                    objw->rot[3]++;
                } else {
                    OBJWORK *klo = OkGetKloPtr();
                    sceVu0FVECTOR tmp;
                    sceVu0FVECTOR spd;

                    tmp[0] = klo->posi[0] + sinf(objw->spd[0]) * objw->spd[2];
                    tmp[2] = klo->posi[2] + cosf(objw->spd[0]) * objw->spd[2];
                    tmp[1] = klo->posi[1] - 10.0f + objw->spd[1];
                    objw->spd[0] += M_PIf / 16.0f;
                    NORMRAD(objw->spd[0]);
                    spd[0] = (tmp[0] - objw->posi[0]) / 16.0f;
                    spd[1] = (tmp[1] - objw->posi[1]) / 16.0f;
                    spd[2] = (tmp[2] - objw->posi[2]) / 16.0f;
                    objw->posi[0] += spd[0];
                    objw->posi[1] += spd[1];
                    objw->posi[2] += spd[2];
                    objw->rot[1] = atan2(spd[0], spd[2]) + M_PIf;
                    NORMRAD(objw->rot[1]);
                    objw->spd[2] -= 4.75f;
                    if (objw->spd[2] < 10.0f) {
                        objw->spd[2] = 10.0f;
                    }
                    objw->spd[1] -= 0.15f;
                    objw->spd[3] += objw->spd[1];
                    SETVECTOR(tmp, objw->posi[0], objw->posi[1] - 40.0f, objw->posi[2], 1.0f);
                    abSetItemptclA(tmp, 0.0f, 5, 1);
                    OkhObjScaleUp((tOBJECT2 *)objw->_hOp, 0.75f, 128.0f);
                }
                objw->reg2++;
                break;
            case 41:
                break;
        }
    }
}

void func_001D0B30(OBJWORK *objw, SW_WORK *swp) {
    tOBJECT2 *tOp = swp->dsp;
    SFXOBJ *sfx;
    s32 type = swp->type & 0xFF;

    if (swp->pad1 != 64) {
        sfx = tOp->pSfx;
        if (objw->stat0 && sfx != NULL) {
            if (type == 27) {
                SetAct(sfx, 2);
            } else {
                SetAct(sfx, 2);
            }
        }
    } else {
        sfx = tOp->pSfx;
        switch (type) {
            case 27:
                func_002CD750(objw, objw->posi, 27, 0);
                break;
            case 24:
                func_002CD750(objw, objw->posi, 24, 0);
                if (objw->stat0 && sfx != NULL) {
                    SetAct(sfx, 5);
                }
                break;
            case 26:
                if (objw->stat0 && sfx != NULL) {
                    SetAct(sfx, 2);
                }
                break;
            case 25:
                func_002CD750(objw, swp->pos, 25, 0);
                if (objw->stat0 && sfx != NULL) {
                    SetAct(sfx, 5);
                }
                break;
        }
        SetActCnt(sfx, GetActEndCnt(sfx));
    }
}

void func_001D0CB8(OBJWORK *objw, ITEM_SWIT00 *imov, SW_WORK *swp, s32 ret, s32 id) {
    s32 type = swp->type & 0xFF;
    f32 test;
    f32 test2;
    tOBJECT2 *tOp = swp->dsp;
    SFXOBJ *sfx;
    ZAKO_WORK *zakow = objw->work;

    if (swp->dsp == NULL || swp->dbp == NULL) {
        return;
    }
    if (ret == 8) {
        swp->pad1 = 64;
    } else if (ret == 6 || swp->pad1 != 0) {
        switch (type) {
            case 24:
            case 27:
                switch (swp->pad1) {
                    case 0:
                        OkSetSwitchID(imov->out);
                        if (type == 24) {
                            func_002CD750(objw, objw->posi, 24, 0);
                        } else {
                            func_002CD750(objw, objw->posi, 30, 0);
                        }
                        swp->rot[1] += M_PIf / 64.0f;
                        NORMRAD(swp->rot[1]);
                        OkhObjScaleUp0(swp->dbp, 0.75f);
                        if (type == 24) {
                            OkSeOnReqI(objw->posi, 0x820, zakow->seno, 4);
                        } else {
                            OkSeOnReqI(objw->posi, 0x826, zakow->seno, 4);
                        }
                        swp->tmp[0] = 0.0f;
                        sfx = tOp->pSfx;
                        if (objw->stat0 && sfx != NULL) {
                            if (type == 24) {
                                SetAct(sfx, 7);
                            } else {
                                SetAct(sfx, 3);
                            }
                        }
                        swp->pad1++;
                        break;
                    case 1:
                        swp->rot[1] += M_PI_8f;
                        NORMRAD(swp->rot[1]);
                        swp->tmp[0]++;
                        OkhObjScaleSet(swp->dbp, 2.75 - sinf(M_PI_2f * (swp->tmp[0] / 52.0f)) * 0.75);
                        if (swp->tmp[0] == 52.0f) {
                            swp->tmp[0] = 0.0f;
                            sfx = tOp->pSfx;
                            if (type == 24 && objw->stat0 && sfx != NULL) {
                                SetAct(sfx, 5);
                            }
                            swp->pad1++;
                        }
                        break;
                    case 2:
                        swp->rot[1] += M_PIf / 16.0f - M_PIf / 16.0f * swp->tmp[0] / 52.0f;
                        NORMRAD(swp->rot[1]);
                        swp->tmp[0]++;
                        if (swp->tmp[0] == 30.0f) {
                            swp->pad1++;
                        }
                        break;
                    case 3:
                    case 64:
                        break;
                }
                break;
            case 26:
                swp->rot[1] += M_PIf / 64.0f;
                NORMRAD(swp->rot[1]);
                switch (swp->pad1) {
                    case 0:
                        if (swp->eff != NULL) {
                            thunk_FUN_002cee58(swp->eff);
                        }
                        swp->eff = func_002CD750(objw, objw->posi, 26, 120);
                        OkSeOnReqI(objw->posi, 0x821, zakow->seno, 4);
                        OkhObjScaleUp0(swp->dbp, 0.75f);
                        swp->tmp[0] = 0.0f;
                        sfx = tOp->pSfx;
                        if (objw->stat0 && sfx != NULL) {
                            SetAct(sfx, 4);
                        }
                        OkSwSwitchID(imov->out);
                        swp->pad1++;
                        break;
                    case 1:
                        swp->tmp[0]++;
                        OkhObjScaleSet(swp->dbp, 2.75 - sinf(M_PI_2f * (swp->tmp[0] / 42.0f)) * 0.75);
                        swp->rot[0] += M_PIf / 42.0f;
                        NORMRAD(swp->rot[0]);
                        if (swp->tmp[0] == 42.0f) {
                            sfx = tOp->pSfx;
                            if (objw->stat0 && sfx != NULL) {
                                SetAct(sfx, 2);
                            }
                            swp->pad1 = 0;
                        }
                        break;
                    case 2:
                    case 64:
                        break;
                }
                break;
            case 25:
                if (swp->pad1 != 37 && swp->pad1 != 64) {
                    swp->rot[1] += M_PIf / 64.0f;
                    NORMRAD(swp->rot[1]);
                    if (ret == 6) {
                        swp->pad1 = 0;
                    }
                }
                switch (swp->pad1) {
                    case 0:
                        if (swp->eff != NULL) {
                            thunk_FUN_002cee58(swp->eff);
                        }
                        swp->eff = func_002CD750(objw, swp->pos, 25, swp->tmp[3]);
                        OkSeOnReqI(objw->posi, 0x822, zakow->seno, 4);
                        OkSeOffReqI(objw->posi, 0x824, zakow->seno, 4);
                        swp->rot[2] = 0.0f;
                        swp->tmp[0] = 0.0f;
                        swp->tmp[2] = 0.0f;
                        OkhObjScaleUp0(swp->dbp, 0.75f);
                        sfx = tOp->pSfx;
                        if (objw->stat0 && sfx != NULL) {
                            SetAct(sfx, 3);
                        }
                        if (imov->cnt == 1) {
                            OkSetSwitchID(imov->out);
                        } else {
                            OkSetCSwitchID(imov->out, &objw->reg1, imov->cnt, id);
                        }
                        swp->pad1++;
                        break;
                    case 1:
                        swp->tmp[0]++;
                        swp->tmp[2]++;
                        OkhObjScaleSet(swp->dbp, 2.75 - sinf(M_PI_2f * (swp->tmp[0] / 42.0f)) * 0.75);
                        if (swp->tmp[0] == 42.0f) {
                            if (swp->tmp[3] < swp->tmp[2] + 60.0f) {
                                swp->tmp[0] = 0.0f;
                                OkSeOnReqI(objw->posi, 0x824, zakow->seno, 4);
                                swp->pos[3] = -1.0f;
                                swp->pad1 += 2;
                            } else {
                                swp->tmp[0] = 0.0f;
                                OkSeOffReqI(objw->posi, 0x82E, zakow->seno, 4);
                                OkSeOffReqI(objw->posi, 0x822, zakow->seno, 4);
                                swp->pos[3] = -1.0f;
                                swp->pad1++;
                                swp->rot[3] = 0.0f;
                            }
                            swp->tmp[1] = swp->tmp[3] - swp->tmp[2];
                        }
                        break;
                    case 2:
                        test = swp->tmp[1] - 60.0f;
                        test2 = test / 60.0f;
                        if (test2 > 1.0f) {
                            test2 = 4.0f;
                        } else {
                            test2 = 2.0f;
                        }
                        if (swp->rot[3] * sinf(M_PIf * (swp->tmp[0] / test) * test2) < 0.0f) {
                            OkSeOnReqI(objw->posi, 0x823, zakow->seno, 4);
                        }
                        swp->rot[3] = sinf(M_PIf * (swp->tmp[0] / test) * test2);
                        swp->rot[2] = sinf(M_PIf * (swp->tmp[0] / test) * test2) / (200.0f / test);
                        NORMRAD(swp->rot[2]);
                        swp->tmp[0]++;
                        swp->tmp[2]++;
                        if (swp->tmp[3] < swp->tmp[2] + 60.0f) {
                            OkSeOnReqI(objw->posi, 0x824, zakow->seno, 4);
                            swp->tmp[0] = 0.0f;
                            swp->pad1++;
                            swp->tmp[1] = swp->tmp[3] - swp->tmp[2];
                        }
                        break;
                    case 3:
                        test = swp->tmp[1];
                        if (test > 30.0f) {
                            test2 = 6.0f;
                        } else {
                            test2 = 2.0f;
                        }
                        swp->rot[2] = sinf(M_PIf * (swp->tmp[0] / test) * test2);
                        NORMRAD(swp->rot[2]);
                        swp->tmp[0]++;
                        swp->tmp[2]++;
                        if (swp->tmp[3] < swp->tmp[2]) {
                            OkSeOffReqI(objw->posi, 0x824, zakow->seno, 4);
                            swp->tmp[0] = 0.0f;
                            swp->pad1++;
                        }
                        break;
                    case 4:
                        swp->eff = NULL;
                        OkSeOnReqI(objw->posi, 0x829, zakow->seno, 4);
                        swp->tmp[0] = 0.0f;
                        swp->rot[2] = 0.0f;
                        sfx = tOp->pSfx;
                        if (objw->stat0 && sfx != NULL) {
                            SetAct(sfx, 3);
                        }
                        OkhObjScaleUp0(swp->dbp, 0.75f);
                        swp->pad1++;
                        break;
                    case 5:
                        swp->tmp[0]++;
                        OkhObjScaleSet(swp->dbp, 2.75 - sinf(M_PI_2f * (swp->tmp[0] / 42.0f)) * 0.75);
                        if (swp->tmp[0] == 42.0f) {
                            if (imov->cnt == 1) {
                                OkReSetSwitchID(imov->out);
                            } else {
                                OkReSetCSwitchID(imov->out, &objw->reg1, imov->cnt, id);
                            }
                            swp->tmp[0] = 0.0f;
                            sfx = tOp->pSfx;
                            if (objw->stat0 && sfx != NULL) {
                                SetAct(sfx, 2);
                            }
                            swp->pad1 = 0;
                        }
                        break;
                    case 32:
                        swp->pad1++;
                        break;
                    case 33:
                        if (swp->eff != NULL) {
                            thunk_FUN_002cee58(swp->eff);
                        }
                        swp->pad1++;
                        break;
                    case 34:
                        func_002CD750(objw, swp->pos, 25, 0);
                        if (id == 0) {
                            OkSeOnReqI(objw->posi, 0x825, zakow->seno, 4);
                        }
                        OkSeOffReqI(objw->posi, 0x824, zakow->seno, 4);
                        swp->rot[2] = 0.0f;
                        swp->tmp[0] = 0.0f;
                        swp->pad1++;
                        break;
                    case 35:
                        OkhObjScaleSet(swp->dbp, 2.0f);
                        swp->rot[1] += M_PI_8f;
                        NORMRAD(swp->rot[1]);
                        swp->tmp[0]++;
                        if (swp->tmp[0] == 52.0f) {
                            swp->tmp[0] = 0.0f;
                            sfx = tOp->pSfx;
                            if (objw->stat0 && sfx != NULL) {
                                SetAct(sfx, 5);
                            }
                            swp->pad1++;
                        }
                        break;
                    case 36:
                        swp->rot[1] += M_PIf / 16.0f - M_PIf / 16.0f * swp->tmp[0] / 52.0f;
                        NORMRAD(swp->rot[1]);
                        swp->tmp[0]++;
                        if (swp->tmp[0] == 30.0f) {
                            swp->pad1++;
                        }
                        break;
                    case 6:
                    case 37:
                    case 64:
                        break;
                }
                break;
        }
    } else {
        swp->rot[1] += M_PIf / 64.0f;
        NORMRAD(swp->rot[1]);
    }
}
