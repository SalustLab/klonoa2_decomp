#include "nakano/gimmick/gimsys.h"
#include "nakano/k_math.h"
#include "nakano/main.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "nakano/vu0mac.h"
#include "okanoyo/okio.h"
#include "harada/hr_main.h"
#include "harada/hr_mapdr.h"
#include "harada/hr_vpa.h"

extern ROUTE *GimInitMichi(u32 *adr);

static void DrawObj(OBJWORK *objw) {
    sceVu0FMATRIX mat;
    GIMWORK *gim = (GIMWORK *)objw->gimmick;

    sceVu0MulMatrix(mat, GameGbl.wsm, gim->hpo_mat);
    hrDrawVpoi(mat, (VPOINFO *)gim, 0);
}

static void ObjInit(OBJWORK *objw) {
    u32 *radr;
    GIMWORK *gim;
    s32 ret;

    objw->draw = DrawObj;
    objw->gimmick = (u32 *)GetGimWork();
    gim = (GIMWORK *)objw->gimmick;
    radr = getBuff(0, 0, "host0:../nakano/data/okuidouyuka.vpo", &ret);
    DecodeVpo2(radr, (VPOINFO *)gim);
    gim->hpo = getBuff(0, 0, "host0:../nakano/data/okuidoyuka.hmp", &ret);
    hr_hpmk_init((u32 *)gim->hpo);
    radr = getBuff(0, 0, "host0:../nakano/data/okuidoyuka.rt", &ret);
    gim->rtp = GimInitMichi(radr);
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0xA0 << 12);
    MichiPosi(&objw->rtw, objw->posi);
    objw->ang[1] = _atan2(objw->muki[0], objw->muki[2]);
    if (objw->ang[1] < -M_PIf) {
        objw->ang[1] += 2.0f * M_PIf;
    } else if (objw->ang[1] > M_PIf) {
        objw->ang[1] -= 2.0f * M_PIf;
    }
    SETVEC(gim->scale, 1.0f, 1.0f, 1.0f, 1.0f);
    objw->reg3 = 0;
    objw->freg3 = 0.0f;
    objw->bun1 = 0;
    objw->bun0++;
}

static void ObjMain(OBJWORK *objw) {
    GIMWORK *gim;
    f32 work;
    OBJWORK *klo = GameGbl.klonoa;
    HERO_WORK *herow = klo->work;
    sceVu0FVECTOR vf;

    gim = (GIMWORK *)objw->gimmick;
    GetMichiVec(&objw->rtw, objw->muki);
    work = _atan2(objw->muki[0], objw->muki[2]) - objw->ang[1];
    work = nkRadMask(work);
    objw->ang[1] += work / 48.0f;
    objw->ang[1] = nkRadMask(objw->ang[1]);
    switch (objw->bun1) {
        case 0:
            if (herow->movebox == objw) {
                objw->bun1 = 1;
            }
            break;
        case 1:
            MichiMove(&objw->rtw, 0x2000);
            if ((objw->rtw.mcn >> 12) > 0x1300) {
                objw->bun1 = 2;
            }
            if ((klo->rtw.mcn >> 12) < 0x180) {
                SetMichinori(&klo->rtw, 0x180 << 12);
            } else if ((klo->rtw.mcn >> 12) > 0x250) {
                SetMichinori(&klo->rtw, 0x250 << 12);
            }
            break;
        case 2:
            break;
    }
    objw->reg3 = 0;
    MichiMove(&objw->rtw, objw->reg3);
    objw->rtw.mcn = GetMichinori(&objw->rtw);
    MichiPosi(&objw->rtw, vf);
    objw->freg3 = vf[1] - objw->posi[1];
    sceVu0CopyVector(objw->posi, vf);
    sceVu0UnitMatrix(gim->hpo_mat);
    sceVu0RotMatrixZ(gim->hpo_mat, gim->hpo_mat, objw->ang[2]);
    sceVu0RotMatrixX(gim->hpo_mat, gim->hpo_mat, objw->ang[0]);
    sceVu0RotMatrixY(gim->hpo_mat, gim->hpo_mat, objw->ang[1]);
    sceVu0TransMatrix(gim->hpo_mat, gim->hpo_mat, objw->posi);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[0], gim->hpo_mat[0], gim->scale[0]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[1], gim->hpo_mat[1], gim->scale[1]);
    sceVu0ScaleVectorXYZ(gim->hpo_mat[2], gim->hpo_mat[2], gim->scale[2]);
}

static void (*ObjFuncTbl[])(OBJWORK *) = {
    ObjInit,
    ObjMain
};

void ObjGimTest2(OBJWORK *objw) {
    ObjFuncTbl[objw->bun0](objw);
}

void SetGimTest2() {
    OBJWORK *objw;

    objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
    objw->stat0 = 1;
    objw->stat1 = 13;
    objw->prty = 0x81;
}
