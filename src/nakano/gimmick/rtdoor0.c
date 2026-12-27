#include "nakano/gimmick/gimsys.h"
#include "nakano/objfunc.h"
#include "nakano/route.h"
#include "hoshino/h_gamesnd.h"
#include "okanoyo/okio.h"
#include "take/motsys.h"
#include "take/object.h"

extern void func_00223DC8(OBJWORK *objw);

static void RtDoor0Init(OBJWORK *objw) {
    PsfxMODEL *model;
    SFXOBJ *pObj;

    objw->draw = func_00223DC8;
    objw->prim = getmem(sizeof(PsfxMODEL));
    model = objw->prim;
    pObj = GetSfxObjectData(182);
    model->pObj = pObj;
    model->ActNum = 1;
    SETVEC(model->Scale, 6.6666665f, 6.6666665f, 6.6666665f, 0.0f);
    pObj->Condition = 1;
    SetAct(pObj, model->ActNum);
    SetBaseMatrix(pObj, model->Rot, model->Trans, 0);
    SETVEC(objw->posi, -0.64848f, -360.7432f, 1095.4778f, 1.0f);
    SETVEC(objw->ang, 0.0f, 0.0f, 0.0f, 1.0f);
    objw->reg0 = 0;
    objw->bun0++;
}

static void RtDoor0Main(OBJWORK *objw) {
    OBJWORK *klo = GameGbl.klonoa;
    s32 dist;

    if (!objw->reg0 && (GameGbl.kpd[0].lvl & 0x1000) && GetMichiNo(klo->rtw.rtp) == 4) {
        dist = 480 - (klo->rtw.mcn >> 12);
        if (abs(dist) < 32 && ((HERO_WORK *)GameGbl.klonoa->work)->yuka_hit) {
            objw->reg0 = 1;
            hSeKeyOn((s32)0x84A0A60B, objw->posi, 0);
        }
    }
}

static void (*D_3BC4C8[])(OBJWORK *) = { RtDoor0Init, RtDoor0Main };

void ObjGimRtDoor0(OBJWORK *objw) {
    D_3BC4C8[objw->bun0](objw);
}

void SetGimRtDoor0(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x17;
    objw->prty = 0x81;
}
