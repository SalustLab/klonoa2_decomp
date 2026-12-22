#include "okanoyo/okzfl00.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    FLY_RCOMMON flypara;
} ZAKO_FLY01;

extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern OBJWORK *OkGetKloPtr(void);
extern s32 OkGetMichiNo(RT_WRK *rtw);
extern f32 OkfGetDis(f32 xdis, f32 ydis);

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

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
