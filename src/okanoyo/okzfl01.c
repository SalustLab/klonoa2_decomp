#include "okanoyo/okzfl00.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    FLY_RCOMMON flypara;
} ZAKO_FLY01;

extern struct {
    u8 unk[0x10];
    ZAKO_FLY01 *zako_fly01;
} tekidata;

extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern OBJWORK *OkGetKloPtr(void);
extern s32 OkGetMichiNo(RT_WRK *rtw);
extern f32 OkfGetDis(f32 xdis, f32 ydis);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkSeOnReqOnly(OBJWORK *objw, s32 se_no);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkgimInit(OBJWORK *objw, s32 tekipic);
extern void OkgimHit(OBJWORK *objw, sceVu0FVECTOR pos, s32 tekipic, s32 spd);
extern s32 OkZHitJob(OBJWORK *objw, ZAKO_COMMON *zakow, void *zakom);
extern void func_00257148(OBJWORK *objw);
extern s32 OkGetMotStat(ZAKO_COMMON *zakow);
extern s32 OkSeOffReq(OBJWORK *objw, s32 se_no);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))
#define ZMOTGET(z) OkGetMotStat((ZAKO_COMMON *)(z))

static void func_001F1A40(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    f32 work;
    ZAKO_FLY01 *zakom = zakow->movetbl;

    work = sinf(M_PIf * (zakow->count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    zakow->mcn = objw->reg5 * work;
    OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7 + zakow->gimspd, zakow->mcn, 1);
    if (objw->reg6 & 0x2000) {
        zakow->vec1[1] += zakow->gmp->spd[1];
    }
    objw->posi[1] = zakow->vec1[1] + zakow->vec2[1] * work;
    if (++zakow->count >= (zakom->flypara.time << 2)) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) &&
        zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

static void func_001F1B90(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    f32 work;
    ZAKO_FLY01 *zakom = zakow->movetbl;
    s32 mcn;
    s32 count = (zakom->flypara.time << 2) - zakow->count;

    work = sinf(M_PIf * (count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    mcn = zakow->mcn = objw->reg5 * work;
    SetMichinori(&objw->rtw, objw->reg7 + zakow->gimspd);
    MichiMove(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, objw->posi);
    work = cosf(M_PIf * (count - zakom->flypara.time * 2) / (zakom->flypara.time * 2)) + 1.0f;
    objw->posi[1] = zakow->vec1[1] + zakow->vec2[0] * work;
    if (++zakow->count >= (zakom->flypara.time << 2)) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) &&
        zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

void Fly00_RouteCircle_Sub(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    f32 work;
    ZAKO_FLY01 *zakom = zakow->movetbl;
    s32 mcn;
    s32 count = (zakom->flypara.time << 2) - zakow->count;

    work = sinf(M_PIf * (count - zakom->flypara.time * 2) / (zakom->flypara.time * 2));
    mcn = objw->reg5 * work;
    SetMichinori(&objw->rtw, objw->reg7 + zakow->gimspd);
    MichiMove(&objw->rtw, mcn);
    MichiPosi(&objw->rtw, objw->posi);
    work = cosf(M_PIf * (count - zakom->flypara.time * 2) / (zakom->flypara.time * 2)) + 1.0f;
    objw->posi[1] = zakow->vec1[1] + zakow->vec2[0] * work;
    if (++zakow->count >= (zakom->flypara.time << 2)) {
        zakow->count = 0;
    }
    if ((zakow->count == zakom->flypara.time || zakow->count == zakom->flypara.time * 3) &&
        zakom->flypara.wait > 0) {
        objw->reg2 = objw->bun0;
        objw->bun0 = 2;
        zakow->timer = 0;
    }
}

static void OkpargeJob0(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    OBJWORK *klo = OkGetKloPtr();
    HERO_WORK *klw = klo->work;

    if (zakow->tekipic == 41 && objw->reg6 == OkGetMichiNo(&klo->rtw)) {
        f32 x = (GetMichinori(&objw->rtw) - GetMichinori(&klo->rtw)) / 4096.0f;
        f32 y = objw->posi[1] - (klo->posi[1] - 40.0f);
        f32 dis = OkfGetDis(x, y);
        f32 freg4 = 10.0f;
        sceVu0FVECTOR tmp;

        if (dis < 40.0f) {
            f32 sx = GetMichinori(&klo->rtw) / 4096.0f - objw->freg4;
            f32 sy = klo->spd[1];
            f32 r0;
            f32 r1;

            SETVECTOR(tmp, x, y, 0.0f, 1.0f);
            sceVu0Normalize(tmp, tmp);
            r0 = atan2(tmp[0], tmp[1]);
            NORMRAD(r0);
            r1 = atan2(sx, sy);
            NORMRAD(r1);
            klw->gimm_flag |= 0x1000;
            klw->ex_lvl = 0;
            klw->ex_trg = 0;
            objw->freg6 = -freg4 * 4096.0f * sinf(r0) * 3.0f;
            klo->spd[1] = -freg4 * cosf(r0);
            ZMOTSET(zakow, 28);
            objw->bun1 = 1;
        }
    }
    objw->freg4 = GetMichinori(&klo->rtw) / 4096.0f;
}

static void OkpargeJob1(OBJWORK *objw, ZAKO_WORK3 *zakow) {
    HERO_WORK *klw = OkGetKloPtr()->work;

    if (objw->freg6 > 1.0f || objw->freg6 < -1.0f) {
        klw->gimm_flag &= ~0x1000;
        objw->freg6 /= 1.15f;
        klw->mispd = 0;
        klw->miexspd = objw->freg6;
    } else {
        objw->bun1 = 0;
    }
}

static void (*Move_Sub[])(OBJWORK *, ZAKO_WORK3 *) = {
    NULL,
    Fly00_Stop_Sub,
    Fly00_Wait_Sub,
    func_001F1A40,
    func_001F1B90
};

// Retail keeps these pointers at 0x00395AD0 but the dispatcher never calls them.
static void (*PargeSub[])(OBJWORK *, ZAKO_WORK3 *) = {
    OkpargeJob0,
    OkpargeJob1
};

void func_001F21A8(OBJWORK *objw) {
    ZAKO_WORK3 *zakow = objw->work;
    ZAKO_FLY01 *zakom;
    sceVu0FVECTOR tmp;
    sceVu0FVECTOR zero;
    s32 mcn;
    s32 mcnbak;

    if (objw->bun0 == 0 || objw->bun0 == 100) {
        zakow->movetbl = &tekidata.zako_fly01[objw->option];
        zakom = zakow->movetbl;
        zakow->flag = zakow->count = 0;
        if (zakow->tekipic != 53) {
            OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        }
        objw->freg5 = 0.0f;
        switch (zakow->tekipic) {
            case 9:
                zakow->flag = 32;
                break;
            case 19:
                OkSeOnReqOnly(objw, 17);
                objw->stat = zakom->flypara.pad;
                if (objw->stat < 2) {
                    objw->stat = 120;
                }
                break;
            // 0x001F2238..40 separates every ID above 19 before the test for 23.
            case 20 ... 32767:
                break;
        }
        if (zakow->tekipic == 23) {
            OkSeOnReqOnly(objw, 16);
        }
        tmp[1] = zakom->flypara.ofs;
        OkRoute2World2(zakow->gmp, &objw->rtw, tmp, zakom->flypara.rno, zakom->flypara.mcn << 12, 0);
        if (zakom->flypara.rno != -1 && (zakom->flypara.rno & 0x2000)) {
            objw->posi[1] = zakow->gmp->posi[1] + objw->posi[1];
            tmp[1] = zakow->gmp->posi[1] + zakom->flypara.ofs;
        }
        OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        if (zakom->flypara.ofsmove) {
            objw->reg5 = zakom->flypara.mcn << 12;
        } else {
            objw->reg5 = (zakom->flypara.mcn << 12) - objw->reg7;
        }
        if (zakom->flypara.ofsmove) {
            zakow->vec2[1] = tmp[1];
        }
        tmp[0] -= objw->posi[0];
        tmp[1] -= objw->posi[1];
        tmp[2] -= objw->posi[2];
        zero[0] = zero[1] = zero[2] = 0.0f;
        zakow->vec2[0] = OkGetDistanceXYZ(tmp, zero);
        if (!zakom->flypara.ofsmove) {
            zakow->vec2[1] = tmp[1];
        }
        objw->bun0 = 1;
        zakow->vec1[1] = objw->posi[1];
        zakow->flag2 = -1;
        zakow->look = zakom->zgene.look;
        zakow->gimspd = 0;
        if (zakom->flypara.type == 1) {
            Fly00_RouteCircle_Sub(objw, zakow);
        }
        if (zakow->tekipic == 90) {
            OkgimInit(objw, zakow->tekipic);
        }
        if (zakom->flypara.dummy > 0.0f) {
            zakow->gspd = 1.0f;
        } else {
            zakow->gspd = -1.0f;
        }
    }
    zakom = zakow->movetbl;
    mcnbak = GetMichinori(&objw->rtw);
    zakow->gimspd = 0;
    if (objw->bun0 == 63) {
        return;
    }
    Move_Sub[objw->bun0](objw, zakow);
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
    if (objw->bun1 != 1) {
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
    }
    objw->freg0 = objw->posi[1];
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    func_001F1358(objw);
    zakow->timer++;
    objw->freg5++;
}
