#include "nakano/objnfunc.h"
#include "nakano/objkazd.h"
#include "nakano/objklo0.h"
#include "nakano/ocamtst.h"
#include "nakano/popuka.h"
#include "nakano/popeff.h"

extern void ObjGimTrain(OBJWORK *objw);
extern void ObjGimViking(OBJWORK *objw);
extern void ObjGimBridgeB7(OBJWORK *objw);
extern void ObjGimS2Bridge(OBJWORK *objw);
extern void ObjGimGpDoor0(OBJWORK *objw);
extern void ObjGimGpDoor1(OBJWORK *objw);
extern void ObjGimDoor04Pazzle(OBJWORK *objw);
extern void ObjSpotLight(OBJWORK *objw);
extern void ObjGimTest2(OBJWORK *objw);
extern void SmplMyu(OBJWORK *objw);
extern void nkFilterCtrlObj(OBJWORK *objw);
extern void ObjGimPendulum(OBJWORK *objw);
extern void ObjGimBigRock(OBJWORK *objw);
extern void ObjKuLight(OBJWORK *objw);
extern void ObjGusSystem(OBJWORK *objw);
extern void ObjEngSystem(OBJWORK *objw);
extern void ObjGimRtDoor0(OBJWORK *objw);
extern void ObjGimRtDoor1(OBJWORK *objw);
extern void nkYume150Flear(OBJWORK *objw);

static void (*ObjNJTbl[27])(OBJWORK *objw) = {
    NULL,
    ObjKlo,
    ObjKazd,
    nkOCamTest,
    NULL,
    ObjGimTrain,
    ObjGimViking,
    ObjGimBridgeB7,
    ObjGimS2Bridge,
    ObjGimGpDoor0,
    ObjGimGpDoor1,
    ObjGimDoor04Pazzle,
    ObjSpotLight,
    ObjGimTest2,
    SmplMyu,
    nkPopuka,
    nkFilterCtrlObj,
    NULL,
    ObjGimPendulum,
    ObjGimBigRock,
    ObjKuLight,
    ObjGusSystem,
    ObjEngSystem,
    ObjGimRtDoor0,
    ObjGimRtDoor1,
    nkPopFlear,
    nkYume150Flear,
};

void ObjNFunc(OBJWORK *objw) {
    if (objw->stat1 != 0) {
        ObjNJTbl[objw->stat1](objw);
    }
}
