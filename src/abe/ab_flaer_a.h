#ifndef AB_FLAER_A_H
#define AB_FLAER_A_H

#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

// Types 47, 67 and 64 allocate 0x50 bytes. The callbacks at 0x0026DE88,
// 0x0026DE98 and 0x0026E080 all pass the work pointer to 0x0026DA78.
struct CObjFlaerA {
    sceVu0FVECTOR velocity;
    sceVu0IVECTOR inner, outer;
    f32 scale;
    f32 zoom;
    f32 shrink;
    f32 grow;
    f32 priority;
    s16 color;
    s16 alphaSpeed;
    s8 test;

    template<int type> static bool Create(OBJWORK *&objw, CObjFlaerA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjFlaerA *)getmem(sizeof(CObjFlaerA));
        objw->stat0 = 6;
        objw->stat1 = type;
        objw->work = work;
        objw->bun0 = 0;
        if (pos) {
            ee_copy_qword(objw->posi, pos);
            objw->posi[3] = 1.0f;
        }
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

extern "C" {
void func_0026D820(CObjFlaerA *, f32, f32, f32, f32, f32, s32 *, s32 *, s32, s32, s32);
void func_0026DA78(CObjFlaerA *, OBJWORK *);
}

#endif
