#include "nakano/objfunc.h"
#include "nakano/route.h"

void SetGimGpDoor0(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 9;
    objw->prty = 0x81;
    SetRouteNo(&objw->rtw, 0);
    SetMichinori(&objw->rtw, 0);
}
