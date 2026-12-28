#include "okanoyo/okzwk.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzdraw.h"
#include "nakano/route.h"
#include "nakano/raycrs.h"
#include "hoshino/h_gamesnd.h"
#include "harada/hr_pall.h"

typedef struct {
    RT_WRK rtw;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR rot;
    sceVu0FMATRIX mx;
    tOBJECT2 *hOp;
    s32 tekipic;
    s32 pad1;
    s32 pad2;
} ZM_WORK2;

extern HERO_WORK *OkGetKloWork2(void);
extern void OkDrawGeneralNT(OBJWORK *objw);
extern s32 OkDistOutCheckXZ(OBJWORK *objw, s64 dis);
extern s32 OkDistOutCheckY(OBJWORK *objw, s64 dis);
extern s32 OkZakoKLHitCheckGeneral(sceVu0FVECTOR pos, HITTBL2 *zhit);
extern s16 OkZakoPoseCheck(s8 start, s8 nbake, OBJWORK *objw, ZAKO_COMMON *zakow);
extern void OkPoseZako(OBJWORK *objw, s16 bakeid);
// This caller passes a fifth argument at 0x001FF3BC. The callee only uses four.
extern void TkGetLpMAtrix();

void OkVec2XZRot(sceVu0FVECTOR vec, sceVu0FVECTOR out) {
    sceVu0FVECTOR rot;

    vec[3] = 1.0f;
    sceVu0Normalize(vec, vec);
    out[0] = -_atan2(vec[1], vec[2]) + M_PI_2f;
    out[2] = _atan2(vec[1], vec[0]) - M_PI_2f;
    NORMRAD(out[0]);
    NORMRAD(out[2]);
}

void Okdebb(OBJWORK *objw, ZM_WORK *zmw) {
}

void Z_Walk01(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    ZAKO_COMMON *zakow = objw->work;
    ZAKO_WALK01 *zakom;
    ZM_WORK2 *zmw;
    s32 i;
    s16 hitflag;
    s32 mcnofs;
    s32 ofs[2] = { 98 << 12, 84 << 12 };
    s32 sign;
    sceVu0FVECTOR vec;
    sceVu0FVECTOR rot;
    sceVu0FVECTOR vec0;
    sceVu0FVECTOR vec1;
    sceVu0FVECTOR vec2;
    sceVu0FVECTOR pos0;
    u32 col;

    OkGetKloWork2();
    if (objw->bun0 == 0) {
        zakow->movetbl = &tekidata.zako_walk01[objw->option];
        zakom = zakow->movetbl;
        objw->rtw.rtp = GetMichiAdrs(objw->reg6);
        zakow->michinori = objw->reg7;
        SetMichinori(&objw->rtw, zakow->michinori);
        MichiPosi(&objw->rtw, objw->posi);
        zakow->walkpa = &zakom->walkpara;
        zakow->wspd = zakow->walkpa->walkspd;
        zakow->flag &= ~0x8F;
        zakow->flag2 = -1;
        zakow->timer = 0;
        objw->reg4 = zakom->walkpara.mizo;
        if (objw->reg4 < 3 || objw->reg4 > 9) {
            objw->reg4 = 3;
        }
        objw->reg5 = (s32)getmem(objw->reg4 * sizeof(ZM_WORK2));
        zmw = (ZM_WORK2 *)objw->reg5;
        sign = zakow->wspd < 0 ? 1 : -1;
        mcnofs = 0;
        for (i = 0; i < objw->reg4; i++, zmw++) {
            if (i == 0) {
                zmw->tekipic = zakow->tekipic;
            } else if (i == objw->reg4 - 1) {
                zmw->tekipic = zakow->tekipic + 2;
            } else {
                zmw->tekipic = zakow->tekipic + 1;
            }
            zmw->rtw.rtp = GetMichiAdrs(objw->reg6);
            SetMichinori(&zmw->rtw, objw->reg7 + mcnofs * sign);
            MichiPosi(&zmw->rtw, zmw->pos);
            GetMichiVec(&zmw->rtw, vec);
            vec[3] = 1.0f;
            if (zakow->wspd < 0) {
                vec[0] *= -1.0f;
                vec[1] *= -1.0f;
                vec[2] *= -1.0f;
            }
            zmw->hOp = NULL;
            OkModelSetNT(objw, zmw->tekipic, &zmw->hOp);
            SETVECTOR(zmw->rot, 0.0f, 1.0f, 0.0f, 1.0f);
            mcnofs += i < 1 ? ofs[0] : ofs[1];
        }
        objw->bun0++;
        objw->draw = OkDrawGeneralNT;
        objw->reg0 = 1;
        objw->reg1 = 5;
        zmw = (ZM_WORK2 *)objw->reg5;
        sceVu0CopyVector(rot, zmw->pos);
        objw->reg3 = hSeKeyOn(0x9606403A09609, zmw->pos, 0);
    }
    if (hr_pt_check() && objw->reg3) {
        hSeSetObjVol(objw->reg3, 0.3f);
    }
    zakom = zakow->movetbl;
    if (OkDistOutCheckXZ(objw, zakow->xzdis) < 0 || OkDistOutCheckY(objw, zakow->ydis) < 0) {
        return;
    }
    GetMichiVec(&objw->rtw, objw->muki);
    if (zakow->wspd < 0 && objw->bun0 != 6) {
        objw->muki[0] = -objw->muki[0];
        objw->muki[1] = -objw->muki[1];
        objw->muki[2] = -objw->muki[2];
    }
    zakow->michinori += zakow->wspd;
    zmw = (ZM_WORK2 *)objw->reg5;
    for (i = 0; i < objw->reg4; i++, zmw++) {
        MichiMove(&zmw->rtw, zakow->wspd);
        MichiPosi(&zmw->rtw, zmw->pos);
        sceVu0ScaleVectorXYZ(vec, zmw->rot, -10.0f);
        sceVu0AddVector(vec0, zmw->pos, vec);
        sceVu0ScaleVectorXYZ(vec, zmw->rot, 50.0f);
        sceVu0AddVector(vec1, zmw->pos, vec);
        RayCrsJudgzNLcol(vec0, vec1, &col, zmw->rot);
        zmw->rot[3] = 1.0f;
        GetMichiVec(&zmw->rtw, pos0);
        sceVu0ScaleVectorXYZ(pos0, pos0, -1.0f);
        TkGetLpMAtrix(zmw->mx, zmw->pos, zmw->rot, pos0, 0);
    }
    zmw = (ZM_WORK2 *)objw->reg5;
    for (i = 0; i < objw->reg4; i++, zmw++) {
        HITTBL2 *hit = OkZakoDefHITTBL2(zmw->tekipic);

        if ((hitflag = OkZakoKLHitCheckGeneral(zmw->pos, hit)) != 0) {
            klo->hitram |= hitflag;
        }
    }
    OkZakoPoseCheck(zakom->zgene.bake, zakom->zgene.nbake, objw, zakow);
    if (objw->bun0 != 2 && objw->bun0 != 4) {
        OkPoseZako(objw, zakow->flag2);
        if (objw->bun0 == 0) {
            hSeKeyOff(objw->reg3);
            objw->reg3 = 0;
        }
    }
    zakow->timer++;
}
