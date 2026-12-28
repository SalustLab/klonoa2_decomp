#include "okanoyo/okalc.h"
#include "okanoyo/okzbios.h"
#include "okanoyo/okzdraw.h"
#include "okanoyo/okzfl00.h"
#include "nakano/k_math.h"
#include "nakano/raycrs.h"
#include "nakano/route.h"
#include "take/berny.h"

extern struct {
    u8 unk[0x14];
    ZAKO_JALC00 *zako_jalc00;
} tekidata;

extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern void OkModelSet2T(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralsT(OBJWORK *objw);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern OBJWORK *OkGetGimOBJWORK(s32 gmn);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern s32 OkSeCheck(OBJWORK *objw, s32 se_no);
extern s32 OkOnikInovol(OBJWORK *objw, s32 timer);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void OkhobjScaleUp(OBJWORK *objw, f32 target, f32 div);
extern void OkZMot(OBJWORK *objw, s32 tekipic);
extern f32 kitGetWaveHeight(sceVu0FVECTOR *vec);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern void OkZWalkSetRot3(OBJWORK *objw);
extern void abSetShibukiB(sceVu0FVECTOR posi);
extern void OkZSe(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

void SetTekiJump2(OBJWORK *teki, sceVu0FVECTOR pos, ZAKO_JALC00 *zakom, sceVu0FVECTOR g) {
    f32 dy;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR sang;
    sceVu0FMATRIX mat;

    teki->spd[0] = (pos[0] - teki->posi[0]) / zakom->time;
    teki->spd[2] = (pos[2] - teki->posi[2]) / zakom->time;
    if (zakom->width) {
        vec[0] = zakom->width * 2.0f / (zakom->time / 2);
        vec[1] = 0.0f;
        vec[2] = 0.0f;
        sang[0] = 0.0f;
        sang[1] = _atan2(pos[0] - teki->posi[0], pos[2] - teki->posi[2]);
        sang[2] = 0.0f;
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, sang[1]);
        sceVu0RotMatrixX(mat, mat, sang[0]);
        sceVu0RotMatrixZ(mat, mat, sang[2]);
        sceVu0ApplyMatrix(vec, mat, vec);
        g[0] = -vec[0] / (zakom->time / 2);
        g[2] = -vec[2] / (zakom->time / 2);
        teki->spd[0] += vec[0];
        teki->spd[2] += vec[2];
    } else {
        g[0] = g[2] = 0.0f;
    }
    dy = pos[1] - teki->posi[1];
    teki->spd[1] = -zakom->juryoku * zakom->time / 2.0f + dy / zakom->time;
    g[1] = zakom->juryoku;
}

static void JalcAlocSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_JALC00 *zakom = zakow->movetbl;

    if (zakom->zgene.herootno < 0) {
        objw->bun0 = 2;
    } else if (OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = 2;
    }
}

static void JalcWaitSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_JALC00 *zakom = zakow->movetbl;
    sceVu0FVECTOR vec;

    if (zakow->count >= zakom->wait) {
        vec[0] = zakom->posi[0];
        vec[1] = zakom->posi[1];
        vec[2] = zakom->posi[2];
        SetTekiJump2(objw, vec, zakom, zakow->vec2);
        objw->bun0 = 3;
        zakow->timer2 = 0;
        zakow->timer = 0;
        ZMOTSET(zakow, 2);
    }
    zakow->count++;
}

static void JalcJumpSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_JALC00 *zakom = zakow->movetbl;
    ZSUB_WORK *zsub = objw->prim;

    objw->spd[0] += zakow->vec2[0];
    objw->spd[1] += zakow->vec2[1];
    objw->spd[2] += zakow->vec2[2];
    sceVu0Normalize(objw->muki, objw->spd);
    zsub->zltw.lip = 4096.0f * zakow->timer2 / zakom->time;
    if (zakow->timer2 == zakom->time - 5L) {
        ZMOTSET(zakow, 4);
    }
    if (zakow->timer2 >= zakom->time) {
        switch (zakow->tekipic) {
            case 48:
            case 58:
            case 97:
                objw->posi[0] = zakom->posi[0];
                objw->posi[1] = zakom->posi[1];
                objw->posi[2] = zakom->posi[2];
                break;
        }
        zakow->timer = 0;
        zakow->timer2 = 0;
        switch (zakom->res0) {
            case 1:
                objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
                objw->bun0 = 4;
                if (zakom->juryoku > 0.0f) {
                    objw->spd[1] = -7.5f;
                } else {
                    objw->spd[1] = 7.5f;
                }
                zakow->vec1[0] = objw->posi[0];
                zakow->vec1[1] = objw->posi[1];
                zakow->vec1[2] = objw->posi[2];
                ZMOTSET(zakow, 2);
                break;
            case 2:
                objw->bun0 = 4;
                objw->spd[1] *= 0.5;
                zakow->vec1[0] = objw->posi[0];
                zakow->vec1[1] = objw->posi[1];
                zakow->vec1[2] = objw->posi[2];
                ZMOTSET(zakow, 2);
                break;
            default:
                objw->spd[0] = objw->spd[1] = objw->spd[2] = 0.0f;
                objw->bun0 = 6;
                zakow->timer = 0;
                ZMOTSET(zakow, 4);
                break;
        }
        switch (zakow->tekipic) {
            case 48:
            case 58:
            case 97:
                if (GameGbl.vision != 0x803 || objw->reg7 != 0x16E9E00) {
                    OkSeOnReq(objw, 65);
                }
                break;
        }
    }
}

static void JalcSJumpSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_JALC00 *zakom = zakow->movetbl;

    if (zakom->juryoku > 0.0f) {
        objw->spd[1] += 0.5;
    } else {
        objw->spd[1] += -0.5;
    }
    if (zakow->timer2 > 30) {
        switch (zakow->tekipic) {
            case 48:
            case 58:
                if (GameGbl.vision != 0x803 || objw->reg7 != 0x16E9E00) {
                    OkSeOnReq(objw, 65);
                }
                break;
            default:
                OkSeOnReq(objw, 65);
                break;
        }
        objw->spd[1] = 0.0f;
        switch (zakow->tekipic) {
            case 48:
            case 58:
            case 97:
                objw->posi[0] = zakow->vec1[0];
                objw->posi[1] = zakow->vec1[1];
                objw->posi[2] = zakow->vec1[2];
                break;
        }
        objw->bun0 = 6;
        zakow->timer = 0;
        ZMOTSET(zakow, 4);
    }
}

static void JalcPoseSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
}

static void JalcLandSub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    switch (zakow->tekipic) {
        case 12:
        case 13:
            objw->bun0 = 5;
            zakow->timer = 0;
            zakow->timer2 = 0;
            break;
        default:
            if (zakow->timer > 10) {
                objw->bun0 = 4;
                zakow->timer = 0;
                zakow->timer2 = 0;
                objw->bun0 = 5;
                zakow->timer = 0;
                zakow->timer2 = 0;
            }
            break;
    }
}

static void (*Zako_Move_Sub[])(OBJWORK *, ZAKO_WORK3 *) = {
    NULL, JalcAlocSub, JalcWaitSub, JalcJumpSub, JalcSJumpSub, JalcPoseSub, JalcLandSub
};

void func_001BA500(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    ZAKO_JALC00 *zakom = zakow->movetbl;
    s32 mcn;
    sceVu0FVECTOR pos;
    f32 rnd;
    sceVu0FVECTOR tmp;
    f32 height;

    if (objw->bun0 == 0) {
        zakow->movetbl = &tekidata.zako_jalc00[objw->option];
        zakom = zakow->movetbl;
        objw->reg4 = 0;
        switch (zakow->tekipic) {
            default:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                break;
            case 12:
            case 13:
            case 22:
                OkModelSet2T(objw, zakow->tekipic, OkDrawGeneralsT, OkDrawGeneralMirT);
                break;
            case 30:
                OkModelSet2T(objw, zakow->tekipic, OkDrawGeneralsT, OkDrawGeneralMirT);
                break;
            case 29:
            case 47:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                break;
            case 31:
            case 32:
                OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
                break;
        }
        switch (zakow->tekipic) {
            case 56:
                objw->reg5 = (s32)SetBernyFire(((tOBJECT2 *)objw->_hOp)->pSfx);
                break;
            case 38:
                objw->stat = 300;
                break;
        }
        zakow->count = 0;
        zakow->timer = 0;
        zakow->timer2 = 0;
        objw->bun0 = 1;
        zakow->flag = 0;
        zakow->flag2 = -1;
        if (zakom->juryoku > 0.0f) {
            zakow->gspd = 1.0f;
        } else {
            zakow->gspd = -1.0f;
        }
        if (zakow->tekipic == 28) {
            zakow->flag &= ~0x20;
            if (zakom->time / 2 < 30) {
                ZMOTSET(zakow, 30);
            }
            zakow->look = zakom->zgene.look;
            if (!(zakow->look & 0xF)) {
                zakow->look = rand() % 16 | 1;
            }
            if ((zakow->look & 0xF) == 5) {
                ZMOTSET(zakow, 31);
            }
            if ((zakow->look & 0xF) == 7) {
                ZMOTSET(zakow, 30);
            }
            rnd = (50.0f - rand() % 100) / 50.0f;
            objw->spd[3] = (M_PIf / 384.0f) * rnd;
            objw->rot[2] = 0.0f;
        } else {
            zakow->look = zakom->zgene.look;
            if (objw->pad1 == 1) {
                objw->pad1 = 0;
                OkhobjScaleSet(objw, 0.0f);
            }
        }
        if (zakom->pad0 != -1) {
            s32 rno = zakom->pad0;

            mcn = zakom->pad1 << 12;
            zakow->rtn = rno;
            zakow->mcn = mcn;
            zakow->jumpspd = mcn;
            if (rno != -1 && (rno & 0x2000)) {
                zakow->gmp = OkGetGimOBJWORK(rno);
            }
            OkRoute2World2(zakow->gmp, &objw->rtw, pos, rno, mcn, 1);
            if (rno != -1 && (rno & 0x2000)) {
                pos[1] = zakow->gmp->posi[1];
            }
            sceVu0CopyVector(zakow->vec3, pos);
            COPYVECTOR(zakom->posi, pos);
        }
        // The route -1 path still passes pos[1] without setting it.
        OkSetLight(objw, zakom->lno0, zakom->lno1, zakom->pad0, zakom->pad1, pos[1], 1);
        switch (zakow->tekipic) {
            case 48:
            case 58:
            case 97:
                if (OkSeCheck(objw, 64) != 1) {
                    OkSeOnReq(objw, 64);
                }
                break;
        }
        objw->reg3 = 0;
    }
    if (objw->bun0 == 63) {
        return;
    }
    if (objw->bun0 == 62) {
        OkOnikInovol(objw, objw->reg0);
        objw->reg0++;
        return;
    }
    Zako_Move_Sub[objw->bun0](objw, zakow);
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        if (zakow->tekipic == 56 && objw->reg5) {
            EraseBernyFire((OBJWORK *)objw->reg5);
            objw->reg5 = 0;
        }
        return;
    }
    if (zakow->tekipic == 28) {
        if (zakow->timer == zakom->time / 2 - 30 && !(zakow->look & 4)) {
            if ((zakow->look & 0xF) == 1) {
                ZMOTSET(zakow, 31);
            }
            if ((zakow->look & 0xF) == 3) {
                ZMOTSET(zakow, 30);
            }
        }
    } else {
        OkhobjScaleUp(objw, OkZakoDefScale(zakow->tekipic), 8.0f);
    }
    OkZMot(objw, zakow->tekipic);
    zakow->timer++;
    zakow->timer2++;
    if (zakow->tekipic == 28 && GameGbl.vision >> 8 == 1) {
        SETVECTOR(tmp, objw->posi[0], 0.0f, objw->posi[2], 1.0f);
        height = kitGetWaveHeight(&tmp);
    }
    objw->posi[0] += objw->spd[0];
    objw->posi[1] += objw->spd[1];
    objw->posi[2] += objw->spd[2];
    if (!(zakow->look & 1) && zakow->tekipic == 48) {
        f32 ang = atan2(objw->spd[0], objw->spd[2]) + M_PIf;

        NORMRAD(ang);
        objw->rot[1] += OkAngDef(objw->rot[1], ang) / 16.0f;
        NORMRAD(objw->rot[1]);
    } else if ((zakow->look & 1) && zakow->tekipic != 28) {
        OBJWORK *klo = GameGbl.klonoa;
        f32 ang = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;

        NORMRAD(ang);
        objw->rot[1] += OkAngDef(objw->rot[1], ang) / 16.0f;
        NORMRAD(objw->rot[1]);
    } else if (objw->bun0 != 6) {
        OkZWalkSetRot3(objw);
    }
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    }
    if (zakow->gmp != NULL) {
        s32 rno;

        objw->posi[0] += zakow->gmp->spd[0];
        objw->posi[1] += zakow->gmp->spd[1];
        objw->posi[2] += zakow->gmp->spd[2];
        rno = zakom->pad0;
        if (rno != -1 && (rno & 0x2000)) {
            zakow->jumpspd += zakow->gmp->reg3;
            SetMichinori(&objw->rtw, zakow->jumpspd);
        }
        zakow->mcn = zakow->jumpspd;
        if (GameGbl.vision == 0x605) {
            mcn = zakom->pad1 << 12;
            OkRoute2World2(zakow->gmp, &objw->rtw, pos, zakom->pad0, mcn, 1);
            objw->posi[0] += pos[0] - zakow->vec3[0];
            objw->posi[2] += pos[2] - zakow->vec3[2];
            sceVu0CopyVector(zakow->vec3, pos);
        }
    }
    if (zakow->tekipic == 28) {
        if (GameGbl.vision >> 8 == 1) {
            if (objw->spd[1] > 0.0f && height < objw->posi[1] && !(objw->reg4 & 0xF)) {
                OkSeOnReq(objw, 16);
                abSetShibukiB(objw->posi);
                objw->reg4 |= 1;
            }
            if (objw->spd[1] < 0.0f && height > objw->posi[1] && !(objw->reg4 & 0xF0)) {
                OkSeOnReq(objw, 17);
                abSetShibukiB(objw->posi);
                objw->reg4 |= 0x10;
            }
        } else if (objw->spd[1] < 0.0f) {
            if (!(objw->reg4 & 0xF)) {
                sceVu0FVECTOR vec;
                sceVu0FVECTOR pos;
                u32 col;
                sceVu0FVECTOR tmp;

                SETVECTOR(vec, objw->posi[0], objw->posi[1] - 0.0f, objw->posi[2], 1.0f);
                SETVECTOR(pos, vec[0] + objw->spd[0], vec[1] + objw->spd[1], vec[2] + objw->spd[2], 1.0f);
                if (RayCrsJudgzNLcol(pos, vec, &col, tmp) != 65535.0f) {
                    SETVECTOR(pos, objw->posi[0], objw->posi[1] - 20.0f, objw->posi[2], 1.0f);
                    OkSeOnReq(objw, 17);
                    abSetShibukiB(objw->posi);
                    objw->reg4 |= 1;
                }
            }
        } else if (objw->spd[1] > 0.0f && !(objw->reg4 & 0xF0)) {
            sceVu0FVECTOR vec;
            sceVu0FVECTOR pos;
            sceVu0FVECTOR nor;

            vec[0] = objw->posi[0];
            vec[1] = objw->posi[1] + 20.0f;
            vec[2] = objw->posi[2];
            nor[0] = objw->spd[0];
            nor[1] = objw->spd[1];
            nor[2] = objw->spd[2];
            if (RayCrsJudgzN(vec, nor) != 65535.0f) {
                SETVECTOR(pos, objw->posi[0], objw->posi[1] + 20.0f, objw->posi[2], 1.0f);
                abSetShibukiB(objw->posi);
                OkSeOnReq(objw, 16);
                objw->reg4 |= 0x10;
            }
        }
    }
    if (objw->reg3) {
        objw->reg3--;
    }
    OkZSe(objw, zakow->tekipic);
}
