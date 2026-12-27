#include "okanoyo/okmain.h"
#include "okanoyo/okimain.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
#include "nakano/route.h"
#include "take/motsys.h"
#include "take/object.h"

typedef struct { // 0x40
    ZAKO_BORN zgene;
    s32 id;
    s32 mode;
    s32 wait;
    s32 def;
    f32 len;
    f32 yoff;
    f32 ysize;
    s32 no;
    s32 std;
    s32 swid;
    s32 snd;
    s32 pad;
} ITEM_SWIT01;

// The switch handler at 0x001D6C50 reads 0x40-byte entries from tekidata + 0xC8.
typedef struct {
    u8 unk0[0xC8];
    ITEM_SWIT01 *item_swit01;
    u8 unkCC[0x14];
} TEKI_DATA;

extern TEKI_DATA tekidata;
extern s32 OkgetSwitchFlag2(s32 id);
extern void OkSetSwitchID(s32 id);
extern void OkReSetSwitchID(s32 id);
extern void OkSwSwitchID(s32 id);
extern s32 OkDisappearChk(OBJWORK *objw);
extern void OkKillObj(OBJWORK *objw, void (*ini)(OBJWORK *));
extern void OkDrawGeneralT(OBJWORK *objw);
extern void OkDrawGeneralMirT(OBJWORK *objw);
extern void OkModelSetT(OBJWORK *objw, s32 p_id, void *Draw, void *Draw2);
extern s32 OkCylinderHitCheck2(sceVu0FVECTOR p0, HITTBL2 *hit0, sceVu0FVECTOR p1, HITTBL2 *hit1);
extern OBJWORK *OkBalloonHitCheck3(OBJWORK *objw, HITTBL2 *hit);
extern s32 OkAbeEffBupHit(sceVu0FVECTOR pos, HITTBL2 *hit);
extern OBJWORK *OkZakoKAZDHitCheck2(OBJWORK *objw, HITTBL2 *hit);

// HitTestDraw
static void func_001D6A48(OBJWORK *objw) {
    HITTBL2 hit;

    hit.len = objw->freg2;
    hit.yoff = objw->freg3;
    hit.ysize = objw->freg4;
    objw->freg0 += 3.141592f / 64;
    if (objw->freg0 < -3.141592f)
        objw->freg0 += 6.283184f;
    else if (objw->freg0 > 3.141592f)
        objw->freg0 -= 6.283184f;
}

// SwitchSwitch
s32 func_001D6AB8(OBJWORK *objw, ITEM_SWIT01 *imov) {
    s32 ret = 0;
    if (OkgetSwitchFlag2(imov->swid) && !objw->reg1)
        ret = 1;
    return ret;
}

// SwitchCylinder
s32 func_001D6B00(OBJWORK *objw, ITEM_SWIT01 *imov) {
    OBJWORK *klo = GameGbl.klonoa;
    HITTBL2 hit;

    hit.len = objw->freg2;
    hit.yoff = objw->freg3;
    hit.ysize = objw->freg4;
    return OkCylinderHitCheck2(klo->posi, okkldmhit, objw->posi, &hit) != 0;
}

// SwitchHit
s32 func_001D6B50(OBJWORK *objw, ITEM_SWIT01 *imov) {
    HITTBL2 hit;
    OBJWORK *bln;
    ZAKO_WORK *zw;
    s32 ret = 0;

    hit.len = objw->freg2;
    hit.yoff = objw->freg3;
    hit.ysize = objw->freg4;
    if ((bln = OkBalloonHitCheck3(objw, &hit)) != NULL) {
        zw = bln->work;
        switch (imov->mode) {
            default:
                ret = 1;
                break;
            case 37:
            case 38:
                if (zw->tekipic == 37 || zw->tekipic == 38)
                    ret = 1;
                break;
            case 36:
                if ((s32)bln->freg7 == 3)
                    ret = 1;
                break;
        }
    }
    switch (imov->mode) {
        case 37:
        case 38:
            if (OkAbeEffBupHit(objw->posi, &hit))
                ret = 1;
            break;
    }
    if (OkZakoKAZDHitCheck2(objw, &hit))
        ret = 1;
    return ret;
}

// I_Swit01
void func_001D6C50(OBJWORK *objw) {
    ITEM_SWIT01 *imov = &tekidata.item_swit01[objw->option];
    OBJWORK *klo = GameGbl.klonoa;
    ZAKO_WORK *zakow = objw->work;
    HITTBL2 hit;
    OBJWORK *bln;
    ZAKO_WORK *zw;

    if (objw->bun0 == 0) {
        if (objw->reg6 != -1) {
            objw->rtw.rtp = GetMichiAdrs(objw->reg6);
            SetMichinori(&objw->rtw, objw->reg7);
            MichiPosiXZ(&objw->rtw, objw->posi);
        }
        if (zakow->tekipic) {
            OkModelSetT(objw, zakow->tekipic, OkDrawGeneralT, OkDrawGeneralMirT);
            zakow->motno = imov->std | 0x80000000;
        } else {
            objw->draw = func_001D6A48;
        }
        objw->pad0 = 0;
        objw->spd[1] = 0.0f;
        objw->bun0++;
        objw->freg2 = 32.0f;
        objw->freg3 = -16.0f;
        objw->freg4 = 32.0f;
        objw->freg2 = imov->len;
        objw->freg3 = imov->yoff;
        objw->freg4 = imov->ysize;
        objw->reg0 = imov->len;
        objw->reg5 = imov->ysize;
        objw->reg2 = 0;
        objw->reg1 = 0;
        objw->freg0 = 0.0f;
        if (imov->def & 1)
            OkSetSwitchID(imov->id);
    }

    if (OkDisappearChk(objw) == -1) {
        OkKillObj(objw, NULL);
        return;
    }

    if (objw->reg1 == 0) {
        if (OkgetSwitchFlag2(imov->swid))
            objw->reg2 = 1;
        if (imov->mode == 0) {
            hit.len = objw->freg2;
            hit.yoff = objw->freg3;
            hit.ysize = objw->freg4;
            if (OkCylinderHitCheck2(klo->posi, okkldmhit, objw->posi, &hit))
                objw->reg2 = 1;
        } else {
            hit.len = objw->freg2;
            hit.yoff = objw->freg3;
            hit.ysize = objw->freg4;
            if ((bln = OkBalloonHitCheck3(objw, &hit)) != NULL) {
                zw = bln->work;
                switch (imov->mode) {
                    case 37:
                    case 38:
                        if (zw->tekipic == 37 || zw->tekipic == 38)
                            objw->reg2 = 1;
                        break;
                    case 36:
                        if ((s32)bln->freg7 == 3)
                            objw->reg2 = 1;
                        break;
                    default:
                        objw->reg2 = 1;
                        break;
                }
            }
            switch (imov->mode) {
                case 37:
                case 38:
                    if (OkAbeEffBupHit(objw->posi, &hit))
                        objw->reg2 = 1;
                    break;
            }
            if (OkZakoKAZDHitCheck2(objw, &hit))
                objw->reg2 = 1;
        }
    }
    if (objw->reg2 == 1) {
        if (objw->reg1 > imov->wait) {
            if (!zakow->tekipic) {
                switch (imov->def >> 1) {
                    case 1:
                        OkReSetSwitchID(imov->id);
                        break;
                    case 2:
                        OkSwSwitchID(imov->id);
                        break;
                    case 16:
                        if (OkgetSwitchFlag2(imov->swid))
                            break;
                    case 0:
                        OkSetSwitchID(imov->id);
                        break;
                }
            } else {
                SetActIp(((tOBJECT2 *)objw->_hOp)->pSfx, imov->no);
            }
            objw->reg2 = 0;
        } else {
            objw->reg1++;
        }
    }
}
