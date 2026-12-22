#include "okanoyo/okzfl00.h"
#include "okanoyo/okzbios.h"

typedef struct { // 0x30
    sceVu0FVECTOR posi;
    s32 time;
    s32 wait;
    s32 type;
    s16 ofsmove;
    s16 pad;
    s64 lno0;
    s64 lno1;
} FLY_COMMON;

typedef struct {
    ZAKO_BORN zgene;
    FLY_COMMON flypara;
} ZAKO_FLY00;

extern struct {
    u8 unk[0xC];
    ZAKO_FLY00 *zako_fly00;
} tekidata;

extern s16 OkKLSwitchCheck(s16 rno, s64 mcn);
extern f32 OkAngDef(f32 ang0, f32 ang1);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern void func_001E15D0(OBJWORK *objw);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void func_00257148(OBJWORK *objw);
extern void EraseHotaruLight();
extern s32 OkGetMotStat(ZAKO_COMMON *zakow);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))
#define ZMOTGET(z) OkGetMotStat((ZAKO_COMMON *)(z))

void Fly00_Stop_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FLY00 *zakom = zakow->movetbl;
    s32 type = zakom->flypara.type;

    if (type) {
        type = 1;
    }
    if (zakom->zgene.herootno < 0 || OkKLSwitchCheck(zakom->zgene.herootno, zakom->zgene.heroot)) {
        objw->bun0 = type + 3;
        zakow->count = 0;
    }
}

void Fly00_Wait_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    ZAKO_FLY00 *zakom = zakow->movetbl;
    f32 work;

    // Retail still calls cosf on both paths and discards the result.
    if (zakow->count == zakom->flypara.time) {
        work = cosf(M_PIf * zakow->timer / zakom->flypara.wait);
    } else {
        work = cosf(M_PIf * (zakow->timer - zakom->flypara.wait) / zakom->flypara.wait);
    }
    if (zakow->timer >= zakom->flypara.wait << 2) {
        objw->bun0 = objw->reg2;
        zakow->timer = 0;
    }
}

static void Fly00_WorldFly_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    f32 work;
    ZAKO_FLY00 *zakom = zakow->movetbl;

    work = sinf(M_PIf * (zakow->count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    zakow->ltw.lip = (work + 1.0f) * 4096.0f;
    COPYVECTOR(objw->spd, objw->posi);
    objw->posi[0] = zakow->vec1[0] + zakow->vec2[0] * work;
    objw->posi[1] = zakow->vec1[1] + zakow->vec2[1] * work;
    objw->posi[2] = zakow->vec1[2] + zakow->vec2[2] * work;
    objw->spd[0] -= objw->posi[0];
    objw->spd[1] -= objw->posi[1];
    objw->spd[2] -= objw->posi[2];
    objw->muki[0] = zakow->vec2[0];
    objw->muki[1] = zakow->vec2[1];
    objw->muki[2] = zakow->vec2[2];
    if (zakow->count >= zakom->flypara.time + 8 && zakow->count < zakom->flypara.time * 3 + 8) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    if (++zakow->count >= zakom->flypara.time << 2) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) && zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

void Fly00_WorldCircle_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    f32 work;
    ZAKO_FLY00 *zakom = zakow->movetbl;
    sceVu0FVECTOR zero;
    f32 r;

    zero[0] = zero[1] = zero[2] = 0.0f;
    r = OkGetDistanceXYZ(zakow->vec2, zero);
    objw->spd[0] = -objw->posi[0];
    objw->spd[2] = -objw->posi[2];
    work = sinf(M_PIf * (zakow->count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    zakow->ltw.lip = (work + 1.0f) * 4096.0f;
    objw->posi[0] = zakow->vec1[0] + r * work;
    objw->spd[0] += objw->posi[0];
    work = cosf(M_PIf * (zakow->count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    objw->posi[2] = zakow->vec1[2] + r * work;
    objw->spd[2] += objw->posi[2];
    objw->muki[0] = zakow->vec2[0];
    objw->muki[1] = zakow->vec2[1];
    objw->muki[2] = zakow->vec2[2];
    if (zakow->count >= zakom->flypara.time + 8 && zakow->count < zakom->flypara.time * 3 + 8) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    if (++zakow->count >= zakom->flypara.time << 2) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) && zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

f32 complementRad(f32 target, f32 current) {
    f32 tmp[2];
    f32 val[2];
    f32 ret;

    tmp[0] = current;
    if (tmp[0] < 0.0f) {
        tmp[1] = current + M_TWOPIf;
    } else {
        tmp[1] = current - M_TWOPIf;
    }
    val[0] = fabs(target - tmp[0]);
    val[1] = fabs(target - tmp[1]);
    ret = tmp[0];
    if (val[1] < val[0]) {
        ret = tmp[1];
    }
    return ret;
}

void func_001F1358(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    OBJWORK *klo = GameGbl.klonoa;
    f32 tmp;
    s32 flag = 1;

    if (zakow->tekipic == 9 || zakow->tekipic == 39 || zakow->tekipic == 42) {
        if (zakow->look & 1) {
            tmp = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;
            NORMRAD(tmp);
            objw->freg3 += OkAngDef(objw->freg3, tmp) / 16.0f;
            NORMRAD(objw->freg3);
            objw->rot[1] = objw->freg3;
        } else {
            NORMRAD(objw->rot[1]);
        }
        if (zakow->gspd < 0.0f) {
            objw->rot[2] = M_PIf;
        }
        return;
    }
    if (zakow->look & 1) {
        tmp = atan2(klo->posi[0] - objw->posi[0], klo->posi[2] - objw->posi[2]) + M_PIf;
    } else {
        tmp = atan2(objw->spd[0], objw->spd[2]);
        NORMRAD(tmp);
    }
    // Retail tests the flag set to 1 at 0x001F1390 again at 0x001F157C.
    if (flag) {
        NORMRAD(tmp);
        objw->rot[1] += OkAngDef(objw->rot[1], tmp) / 16.0f;
    }
    NORMRAD(objw->rot[1]);
    if (zakow->gspd < 0.0f) {
        objw->rot[2] = M_PIf;
    }
}

void func_001F1658(OBJWORK *objw) {
    static void (*MoveSub[])(OBJWORK *, ZAKO_WORK3 *) = {
        NULL, Fly00_Stop_Sub, Fly00_Wait_Sub, Fly00_WorldFly_Sub, Fly00_WorldCircle_Sub
    };
    ZAKO_WORK3 *zakow = objw->work;
    ZAKO_FLY00 *zakom = zakow->movetbl;

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        zakow->movetbl = &tekidata.zako_fly00[objw->option];
        zakom = zakow->movetbl;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        zakow->flag = 0;
        zakow->count = 0;
        zakow->flag2 = -1;
        zakow->look = zakom->zgene.look;
        switch (zakow->tekipic) {
            case 9:
                zakow->flag = 0x20;
                break;
            case 19:
                objw->stat = zakom->flypara.pad;
                if (objw->stat < 2) {
                    objw->stat = 120;
                }
                break;
            case 52:
                OkSeOnReqOnly(objw, 16);
                func_001E15D0(objw);
                break;
        }
        zakow->vec2[0] = zakom->flypara.posi[0] - objw->posi[0];
        zakow->vec2[1] = zakom->flypara.posi[1] - objw->posi[1];
        zakow->vec2[2] = zakom->flypara.posi[2] - objw->posi[2];
        zakow->vec1[0] = objw->posi[0];
        zakow->vec1[1] = objw->posi[1];
        zakow->vec1[2] = objw->posi[2];
        objw->freg5 = 0.0f;
        if (zakom->flypara.posi[3] > 0.0f) {
            zakow->gspd = 1.0f;
        } else {
            zakow->gspd = -1.0f;
        }
        objw->bun0 = 1;
        OkSetLight(objw, zakom->flypara.lno0, zakom->flypara.lno1, -1, 0, zakom->flypara.posi[1], 1);
    }
    if (objw->bun0 == 63) {
        return;
    }

    MoveSub[objw->bun0](objw, zakow);
    if (OkZHitJob(objw, (ZAKO_COMMON *)zakow, zakom) == -1) {
        if (objw->stat0 == 0 && zakow->tekipic == 23) {
            func_00257148(objw);
        }
        if (objw->stat0 == 0 && zakow->tekipic == 52) {
            // Retail passes 2 in a1 at 0x001F188C although the callee ignores it.
            EraseHotaruLight(zakow->prt, 2);
        }
        return;
    }

    if (objw->posi[1] > objw->freg0 + 0.5) {
        if (zakow->gspd < 0.0f) {
            if (ZMOTGET(zakow) != 19) {
                ZMOTSET(zakow, 19);
                OkSeOnReqOnly(objw, 32);
            }
        } else if (ZMOTGET(zakow) != 18) {
            ZMOTSET(zakow, 18);
            OkSeOffReq(objw, 32);
        }
    } else if (objw->posi[1] < objw->freg0 + -0.5) {
        if (zakow->gspd < 0.0f) {
            if (ZMOTGET(zakow) != 18) {
                ZMOTSET(zakow, 18);
                OkSeOffReq(objw, 32);
            }
        } else if (ZMOTGET(zakow) != 19) {
            ZMOTSET(zakow, 19);
            OkSeOnReqOnly(objw, 32);
        }
    } else if (ZMOTGET(zakow) != 17) {
        ZMOTSET(zakow, 17);
        OkSeOnReqOnly(objw, 32);
    }
    objw->freg0 = objw->posi[1];
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    func_001F1358(objw);
    zakow->timer++;
    objw->freg5++;
}
