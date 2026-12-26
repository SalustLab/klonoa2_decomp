#ifndef AB_HOUSHI_A_H
#define AB_HOUSHI_A_H

#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
}

class CObjHoushiA {
public:
    u8 unk00[0x40];
    sceVu0IVECTOR m_color;
    u8 unk50[0x20];
    s16 m_alpha;
    u8 unk72[0x4E];

    static OBJWORK *m_objw;
    static void Initialize();

    static bool Create(OBJWORK *&objw, CObjHoushiA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHoushiA *)getmem(sizeof(CObjHoushiA));
        objw->stat0 = 6;
        objw->stat1 = 44;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

#endif
