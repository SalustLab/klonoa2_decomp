#include "nakano/objfunc.h"

void SetGimRtDoor1(void) {
    OBJWORK *objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);

    objw->stat0 = 1;
    objw->stat1 = 0x18;
    objw->prty = 0x81;
}
