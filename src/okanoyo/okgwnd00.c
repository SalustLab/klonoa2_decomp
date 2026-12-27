#include "okanoyo/okmain.h"
#include "nakano/route.h"

typedef struct {
    ZAKO_BORN zgene;
    u8 unk10[0x10];
    s32 type;
    u8 unk24[0xC];
} GIMM_WND00;

extern struct {
    u8 unk00[0x6C];
    GIMM_WND00 *gimm_wnd00;
    u8 unk70[0x70];
} tekidata;

typedef struct {
    f32 yspeed;
    s32 speed;
    f32 angle;
    s32 accel;
} WIND_WORK;

static WIND_WORK WhrWrk[] = {
    { -0.0380859375f, -32768, 2.356194f, 0 },
    { -5.85f, -65536, M_PI_2f, 2048 },
    { -14.625f, -32768, M_PI_4f, 512 },
    { -14.625f, 0, 0.0f, 0 },
    { -14.625f, 32768, M_PI_4f, -512 },
    { -5.85f, 65536, M_PI_2f, -2048 },
    { -0.0380859375f, 32768, 2.356194f, 0 }
};

extern s32 OkSetPosition(OBJWORK *objw);
extern s32 OkLoopDiechk(s8 bake, s8 nbake, OBJWORK *objw, ZAKO_WORK *zakow);
extern void OkModelSetT(OBJWORK *objw, s32 id, void *draw, void *draw2);
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern OBJWORK *OkGetKloPtr(void);
extern OBJWORK *abSetTsumujiA(OBJWORK *objw);
extern void func_002D7278(OBJWORK *objw);
extern HITTBL2 *OkZakoDefHITTBL2(s16 id);
extern OBJWORK *OkChkKloHit(OBJWORK *objw, HITTBL2 *hit);
extern s32 OkSeOnReq(OBJWORK *objw, s32 se_no);
extern void OkSetKloRoute(OBJWORK *objw);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako1(OBJWORK *objw, s16 bakeid);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkZSe(OBJWORK *objw, s32 tekipic);
extern void OkZMot(OBJWORK *objw, s32 tekipic);

void G_Wnd00(OBJWORK *objw) {
    ZAKO_COMMON *zakow = objw->work;
    GIMM_WND00 *gimv = &tekidata.gimm_wnd00[objw->option];
    ZAKO_WORK *work = objw->work;
    OBJWORK *klo;
    OBJWORK *hit;
    f32 ratio;
    HERO_WORK *herow;
    s32 mcn;

    switch (objw->bun0) {
        case 0:
            OkSetPosition(objw);
            if (OkLoopDiechk(gimv->zgene.bake, gimv->zgene.nbake, objw, work) != 1) {
                return;
            }
            OkModelSetT(objw, 64, OkDrawGeneralT, OkDrawGeneralMirT);
            work->motno = 0x80000110;
            objw->freg0 = gimv->type;
            objw->freg1 = WhrWrk[(s32)objw->freg0].yspeed;
            objw->reg2 = WhrWrk[(s32)objw->freg0].speed;
            klo = OkGetKloPtr();
            if (klo->bun1 == 2 || klo->bun1 == 3) {
                objw->reg2 *= 2;
            }
            objw->reg0 = 0;
            zakow->flag2 = -1;
            GetMichiVec(&objw->rtw, objw->muki);
            if ((s32)objw->freg0 < 3) {
                objw->muki[0] = -objw->muki[0];
                objw->muki[1] = -objw->muki[1];
                objw->muki[2] = -objw->muki[2];
            }
            GetMichiRotXY(objw->muki, objw->rot);
            objw->rot[0] = WhrWrk[(s32)objw->freg0].angle;
            NORMRAD(objw->rot[0]);
            abSetTsumujiA(objw);
            objw->bun0 = 1;
            // fall through
        case 1:
            if (!GameGbl.kloLife[0]) {
                break;
            }
            hit = OkChkKloHit(objw, OkZakoDefHITTBL2(64));
            objw->reg1 = (s32)hit;
            if (!hit) {
                break;
            }
            herow = hit->work;
            objw->reg0 = 0;
            objw->bun0 = 2;
            work->motno = 0x80000111;
            okCwork.Directflag = 0;
            herow->norigimm = objw;
            if (hit->bun0 == 41) {
                objw->bun0 = 3;
            }
            OkSeOnReq(objw, 16);
            OkSeOnReq(objw, 17);
            OkSeOnReq(objw, 18);
            // fall through
        case 2:
            klo = (OBJWORK *)objw->reg1;
            klo->spd[1] = 0.0f;
            OkSetKloRoute(objw);
            mcn = klo->rtw.mcn / 4096;
            mcn += (objw->rtw.mcn - klo->rtw.mcn) / 4096 * objw->reg0 / 4096;
            if (klo->posi[1] > objw->posi[1]) {
                ratio = (f32)objw->reg0 / 4096.0f;
                klo->posi[1] += (objw->posi[1] - klo->posi[1]) * ratio;
            }
            SetMichinori(&klo->rtw, mcn << 12);
            if (objw->reg0 == 4096) {
                objw->bun0 = 3;
            }
            objw->reg0 += 1024;
            break;
        case 3:
            klo = (OBJWORK *)objw->reg1;
            herow = klo->work;
            klo->spd[1] = objw->freg1;
            objw->reg4 = objw->reg2;
            herow->norigimm = objw;
            klo->reg0 |= 0x80;
            herow->spflag |= 0x10;
            herow->spflag2 &= ~1;
            herow->sjump_flag = 28672.0f;
            klo->bun0 = 41;
            objw->bun0 = 4;
            work->motno = 0x80000112;
            objw->reg0 = 0;
            break;
        case 4:
            klo = (OBJWORK *)objw->reg1;
            if (objw->reg0 >= 16) {
                klo->reg0 &= ~0x80;
                objw->bun0 = 1;
                work->motno = 0x80000110;
                objw->reg0 = 0;
            } else {
                objw->reg0++;
            }
            break;
    }
    if (objw->bun0 == 0 || objw->bun0 == 1) {
        OkZakoPoseCheck(gimv->zgene.bake, gimv->zgene.nbake, objw, zakow);
        OkPoseZako1(objw, zakow->flag2);
        if (OkDisappearChk(objw) == -1) {
            func_002D7278(objw);
            OkKillObj(objw, NULL);
            return;
        }
    }
    OkZSe(objw, 64);
    OkZMot(objw, 64);
}

void Hero_TumujiJump_OkSub(OBJWORK *objw, HERO_WORK *herow) {
    OBJWORK *wind = herow->norigimm;
    s32 type = (s32)wind->freg0;

    herow->miexspd = 0;
    if (wind->reg4) {
        wind->reg4 += WhrWrk[type].accel;
        if ((WhrWrk[type].accel > 0 && wind->reg4 > 0) || (WhrWrk[type].accel < 0 && wind->reg4 < 0)) {
            wind->reg4 = 0;
        } else {
            herow->mispd += wind->reg4;
        }
    }
}
