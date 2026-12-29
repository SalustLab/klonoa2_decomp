#include "kazuya.h"

extern void kzOST_Entry(OBJWORK *objw);
extern void kzOVO_Entry(OBJWORK *objw);
extern void kzOWM_Entry(OBJWORK *objw);
extern void kzOMD_Entry(OBJWORK *objw);
extern void kzOKL_Entry(OBJWORK *objw);

static void (*kzObjJTbl[])(OBJWORK *objw) = {
    NULL,
    kzOST_Entry,
    kzOVO_Entry,
    kzOWM_Entry,
    kzOMD_Entry,
    kzOKL_Entry
};

void kzObjFunc(OBJWORK *objw) {
    if (objw->stat1 != 0) {
        kzObjJTbl[objw->stat1](objw);
    }
}
