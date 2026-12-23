#include "ab_util.h"

template<class T> void abEraseObjwork(T *objw) {
    objw->stat0 = 0;
}

template void abEraseObjwork(OBJWORK *objw);
