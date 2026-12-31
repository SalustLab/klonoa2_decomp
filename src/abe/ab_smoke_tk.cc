#include "abe/ab_heap.h"
#include "abe/ab_sound.h"
#include "taka/tk_effect.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/main.h"
#include "nakano/objfunc.h"
}

struct CObjSmokeTK {
    sceVu0FVECTOR position;
    sceVu0FVECTOR direction;
    s32 timer;
    s32 interval;

    void Init(f32 *pos, f32 *dir, s32 start, s32 count);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);

    static bool Create(OBJWORK *&objw, CObjSmokeTK *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw)
            return false;
        work = (CObjSmokeTK *)getmem(sizeof(CObjSmokeTK));
        objw->stat0 = 6;
        objw->stat1 = 70;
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

extern "C" void func_002C8F58(CObjSmokeTK *);
extern "C" void func_002C8F48(OBJWORK *);

void CObjSmokeTK::Init(f32 *pos, f32 *dir, s32 start, s32 count) {
    ee_copy_qword(position, pos);
    ee_copy_qword(direction, dir);
    timer = count;
    interval = start;
}

void CObjSmokeTK::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjSmokeTK::OnMain(OBJWORK *objw) {
    if (--timer < 0) {
        timer = interval;
        ee_copy_qword(EffectParamObj.smokePos, position);
        ee_copy_qword(EffectParamObj.smokeDirec, direction);
        TkAddEffect(17);
        CSound::On(0x001900C822A0AC00L, position, 0);
    }
}

void CObjSmokeTK::OnDelete(OBJWORK *objw) {
    func_002C8F58(this);
    abEraseObjwork(objw);
}

extern "C" void func_002C8E10(CObjSmokeTK *, OBJWORK *) {
}

extern "C" void *func_002C8E18(f32 *pos, f32 *dir, s32 start, s32 count) {
    OBJWORK *objw;
    CObjSmokeTK *work;
    sceVu0IVECTOR color;
    color[0] = 128;
    color[1] = 128;
    color[2] = 128;
    color[3] = 192;
    if (CObjSmokeTK::Create(objw, work, pos)) {
        objw->drmiref = objw->dreff = func_002C8F48;
        work->Init(pos, dir, start, count);
    }
    return objw;
}

extern "C" void abDeleteSmokeTK(void *obj) {
    if (obj)
        ((OBJWORK *)obj)->bun0 = 2;
}

extern "C" void func_002C8F40(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002C8F48(OBJWORK *objw) {
    func_002C8E10((CObjSmokeTK *)objw->work, objw);
}

extern "C" void func_002C8F58(CObjSmokeTK *work) {
    freemem(work);
}

extern "C" void func_002C8F60(s64 split, f32 *pos, s32 reserve) {
    hSeKeyOn(split, pos, reserve);
}
