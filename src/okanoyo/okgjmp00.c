#include "okanoyo/okmain.h"
#include "nakano/route.h"

#define ZMOTSET(z, n) ((z)->motno = 0x80000000 | (n))

typedef struct {
    ZAKO_BORN zgene;
    s16 type;
    s16 rad;
    f32 spd;
    s64 pad;
} ITEM_JUMP00;

typedef struct {
    u8 unk00[0xA0];
    ITEM_JUMP00 *item_jump00;
    u8 unkA4[0x3C];
} TEKI_DATA;

// Retail moving platforms use the extended work layout seen in okgbs11.
typedef struct {
    u8 unk00[0xD8];
    s32 michinori;
} JUMP_PLATFORM;

extern TEKI_DATA tekidata;
extern OBJWORK *OkGetKloPtr2(void);
extern HITTBL2 *OkZakoDefHITTBL2(s16 tekipic);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *hit);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern s32 OkSePitReq(OBJWORK *objw, s32 se_no, s16 pit, s16 add);
extern void func_002C86E8(sceVu0FVECTOR pos, f32 scale);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern s32 OkRoute2World2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 type);
extern void OkSetLight(OBJWORK *objw, s32 lno0, s32 lno1, s32 rno, s32 mcn, f32 ypos, s32 type);
extern void OkPlyzZakDie(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern s32 OkRouteMove2(OBJWORK *gmp, RT_WRK *rtw, sceVu0FVECTOR pos, s32 rno, s32 mcn, s32 spd, s32 type);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 flag);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

void func_001CC2C8(OBJWORK *objw, ZAKO_COMMON *zakow) {
    s32 mcn = 0;
    if (zakow->gmp) {
        JUMP_PLATFORM *gmc = zakow->gmp->work;
        mcn = gmc->michinori;
        objw->spd[1] = zakow->gmp->spd[1];
    }
    SetMichinori(&objw->rtw, mcn);
    MichiPosiXZ(&objw->rtw, objw->posi);
}

static void func_001CC328(OBJWORK *objw, ZAKO_COMMON *zakow) {
    OBJWORK *p = OkGetKloPtr2();
    OBJWORK *kazd = GameGbl.kazd;
    HERO_WORK *klw = p->work;

    if (GameGbl.kloLife[0] == 0) {
        return;
    }
    if (p->bun0 == 40 || (kazd->hitram & 0x10)) {
        objw->reg2 = 0;
        return;
    }

    switch (zakow->tekipic) {
        case 87:
        case 88:
            if (OkZakoKLHitCheckGeneral(objw->posi, OkZakoDefHITTBL2(zakow->tekipic))) {
                objw->reg2 = 1;
                objw->bun0 = 2;
                zakow->timer = 0;
            }
            break;
        default:
            if (objw->reg2) {
                if (zakow->tekipic == 65) {
                    klw->gimm_flag |= 0x8000;
                }
                objw->bun0 = 2;
                zakow->timer = 0;
                ZMOTSET(zakow, 2);
                objw->freg2 = 0.0f;
                objw->freg1 = 4.0f;
            }
            break;
    }
    zakow->timer = 0;
}

static void func_001CC438(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ITEM_JUMP00 *zmovetbl = &tekidata.item_jump00[objw->option];
    OBJWORK *p = OkGetKloPtr2();
    sceVu0FVECTOR pos;
    s32 flag = 0;
    OBJWORK *kazd = GameGbl.kazd;
    HERO_WORK *klw = p->work;

    klw->spflag2 &= ~1;
    switch (zakow->tekipic) {
        case 65:
            klw->spflag |= 4;
            p->reg7 = 0;
            break;
        case 71:
        case 88:
            p->spd[1] = zmovetbl->spd + 0.0001;
            p->reg7 = 0;
            p->bun0 = 2;
            OkSeOnReq(objw, 16);
            objw->reg5 = 6;
            SETVECTOR(pos, objw->posi[0], objw->posi[1] - 50.0f, objw->posi[2], 1.0f);
            func_002C86E8(pos, 0.6f);
            objw->bun0 = 3;
            if (p->bun0 != 40 && !(kazd->hitram & 0x10)) {
                p->bun0 = 2;
            }
            return;
        case 70:
        case 87:
            klw->spflag |= 4;
            p->spd[1] = zmovetbl->spd + 0.0001;
            p->reg7 = 3;
            if (p->bun0 != 40 && !(kazd->hitram & 0x10)) {
                p->bun0 = 2;
            }
            objw->reg5 = 6;
            switch (objw->reg3) {
                case 3:
                    okCwork.DirectCam = 3;
                    break;
                case 2:
                    okCwork.DirectCam = 1;
                    break;
                case 1:
                    okCwork.DirectCam = 7;
                    break;
            }
            OkSeOnReq(objw, 16);
            SETVECTOR(pos, objw->posi[0], objw->posi[1] - 50.0f, objw->posi[2], 1.0f);
            func_002C86E8(pos, 1.0f);
            klw->yuka_hit = 0;
            klw->gimm_flag |= 0x100;
            objw->bun0 = 3;
            return;
        default:
            klw->spflag |= 4;
            break;
    }
    if (zakow->timer == 18) {
        klw->gimm_flag &= ~0x8000;
        p->spd[1] = -9.7499f;
        if (p->bun0 != 40 && !(kazd->hitram & 0x10)) {
            p->bun0 = 2;
        }
        objw->freg4 = objw->freg2;
        objw->bun0 = 4;
        zakow->timer = 0;
    } else {
        OkJumpDaiSpd = zmovetbl->spd + 0.0001;
        if ((klw->trg & GameGbl.k_jump_button) && (klw->spflag & 4) && !p->reg7) {
            klw->gimm_flag &= ~0x8000;
            if (p->bun0 != 40 && !(kazd->hitram & 0x10)) {
                p->bun0 = 2;
            }
            objw->bun0 = 3;
            flag = 1;
            ZMOTSET(zakow, 1);
        } else {
            HITTBL2 *hit = OkZakoDefHITTBL2(zakow->tekipic);
            p->posi[1] = (hit->yoff - hit->ysize + objw->freg2 + 1.0f) + objw->posi[1];
            objw->freg2 += objw->freg1;
            if (objw->freg2 > 20.0f) {
                objw->freg2 = 20.0f;
            }
            if (zakow->timer == 8) {
                objw->freg1 = -4.0f;
                ZMOTSET(zakow, 1);
            }
        }
    }
    if (flag == 1) {
        OkJumpDaiSpd = 0.0f;
        klw->gimm_flag &= ~0x8000;
        objw->freg2 = 0.0f;
        zakow->timer = 0;
    }
}

// Both later jump states retain the setup of JumpDai_Nori. The unused
// position vector is inferred from that sibling and the two stack frames.
static void func_001CC8A8(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ITEM_JUMP00 *zmovetbl = &tekidata.item_jump00[objw->option];
    OBJWORK *p = OkGetKloPtr2();
    sceVu0FVECTOR pos;
    HERO_WORK *klw = p->work;

    if (zakow->timer < 6) {
        HITTBL2 *hit = OkZakoDefHITTBL2(zakow->tekipic);
        objw->freg4 -= 8.0;
        p->posi[1] = (hit->yoff - hit->ysize + objw->freg4) + objw->posi[1] + 5.0f;
    } else {
        zakow->timer = 0;
        objw->bun0 = 1;
        OkSeOnReq(objw, 16);
        objw->freg2 = 0.0f;
    }
}

static void func_001CC968(OBJWORK *objw, ZAKO_COMMON *zakow) {
    ITEM_JUMP00 *zmovetbl = &tekidata.item_jump00[objw->option];
    OBJWORK *p = OkGetKloPtr2();
    sceVu0FVECTOR pos;
    HERO_WORK *klw = p->work;

    if (zakow->timer >= 6) {
        ZMOTSET(zakow, 1);
        objw->bun0 = 1;
        if (zakow->tekipic == 65) {
            OkSeOnReq(objw, 16);
            OkSePitReq(objw, 16, 400, 0);
        }
        objw->freg2 = 0.0f;
    }
}

void func_001CC9F0(OBJWORK *objw) {
    static void (*Move_Sub[])(OBJWORK *, ZAKO_COMMON *) = {
        NULL, func_001CC328, func_001CC438, func_001CC968, func_001CC8A8
    };
    ITEM_JUMP00 *zmovetbl = &tekidata.item_jump00[objw->option];
    ZAKO_COMMON *zakow = objw->work;

    if (!objw->bun0) {
        objw->reg3 = zmovetbl->type;
        OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
        if (objw->reg6 & 0x4000) {
            OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 1);
        } else {
            OkRoute2World2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, objw->reg7, 0);
        }
        if (zakow->tekipic == 65) {
            objw->posi[1] -= 4.0f;
        }
        zakow->timer = 0;
        objw->reg1 = 0;
        objw->reg2 = 0;
        objw->bun0 = 1;
        if (GameGbl.vision == 0x503 || GameGbl.vision == 0x504) {
            OkSetLight(objw, 131, 131, objw->reg6, objw->reg7, objw->posi[1], 0);
        }
        GetMichiVec(&objw->rtw, objw->muki);
        GetMichiRotXY(objw->muki, objw->rot);
        if (objw->rtw.rtn & 0x4000) {
            objw->rot[1] += M_PI_2f;
        } else {
            objw->rot[1] += M_PIf;
        }
        NORMRAD(objw->rot[1]);
        objw->rot[2] = 0.0f;
        objw->rot[3] = 1.0f;
        zakow->flag2 = -1;
        objw->reg4 = 0;
        objw->reg5 = 0;
        objw->prty = 1;
    }

    Move_Sub[objw->bun0](objw, zakow);
    if (zakow->gmp) {
        JUMP_PLATFORM *gmc = zakow->gmp->work;
        if (zakow->gmp->stat0 != 3 || zakow->gmp->stat1 != 0x2005) {
            gmc = NULL;
        }
        if (!gmc) {
            OkPlyzZakDie(objw);
            OkKillObj(objw, NULL);
            return;
        }
        OkRouteMove2(zakow->gmp, &objw->rtw, objw->posi, objw->reg6, GetMichinori(&zakow->gmp->rtw) + objw->reg7, 0, 0);
        objw->posi[1] = zakow->gmp->posi[1];
    }
    OkZakoPoseCheck(zmovetbl->zgene.bake, zmovetbl->zgene.nbake, objw, zakow);
    OkPoseZako1(objw, zakow->flag2);
    if (OkDisappearChk(objw) == -1) {
        OkPlyzZakDie(objw);
        OkKillObj(objw, NULL);
        return;
    }
    OkZSe(objw, zakow->tekipic);
    OkZMot(objw, zakow->tekipic);
    objw->reg2 = 0;
    zakow->timer++;
}
