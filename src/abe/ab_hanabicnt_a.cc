#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"

s32 OkZakoPoseCheckMini(s8 start, s8 nbake, OBJWORK *objw);
void OkOutFlagReset(OBJWORK *objw);
void func_00275ED0(f32 *pos);

struct CObjHanabicntA {
    u8 unk00[0x10];
    s32 time;
    s32 count;
    u8 unk18[8];

    static bool Create(OBJWORK *&objw, CObjHanabicntA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjHanabicntA *)getmem(sizeof(CObjHanabicntA));
        objw->stat0 = 6;
        objw->stat1 = 24;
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

void func_00275190(CObjHanabicntA *work);

void func_00274E88(CObjHanabicntA *work, OBJWORK *objw) {
    work->time = objw->reg0;
    work->count = 0;
    objw->bun0 = 1;
}

void func_00274EA0(CObjHanabicntA *work, OBJWORK *objw) {
    static s32 EV_DELETE = 1;
    if (OkZakoPoseCheckMini(*(s8 *)&objw->reg1, *(s8 *)&objw->reg2, objw) == EV_DELETE) {
        OkOutFlagReset(objw);
        if (objw) objw->bun0 = 2;
    } else if (--work->count < 0) {
        sceVu0FVECTOR pos;
        ee_copy_qword(pos, objw->posi);
        pos[0] += abFRand() * 400.0f + (-200.0f);
        pos[1] += abFRand() * 400.0f + (-200.0f) + 2500.0f;
        pos[2] += abFRand() * 400.0f + (-200.0f);
        func_00275ED0(pos);
        work->count = work->time * (abRand() % 128 + 128) / 256;
    }
}

void func_00275050(CObjHanabicntA *work, OBJWORK *objw) {
    func_00275190(work);
    abEraseObjwork(objw);
}

void func_00275078(CObjHanabicntA *, OBJWORK *) {}

void func_00275180(OBJWORK *objw);

void func_00275080(f32 *pos) {
    for (s32 i = 0; i < 1; i++) {
        OBJWORK *objw;
        CObjHanabicntA *work;
        if (!CObjHanabicntA::Create(objw, work, pos)) {
            return;
        }
        objw->dreff = func_00275180;
        objw->drmiref = func_00275180;
        objw->reg0 = 180;
    }
}

void func_00275178(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_00275180(OBJWORK *objw) {
    func_00275078((CObjHanabicntA *)objw->work, objw);
}

void func_00275190(CObjHanabicntA *work) {
    freemem(work);
}
}
