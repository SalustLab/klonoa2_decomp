#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

struct Laser1208 {
    sceVu0FVECTOR direction;
    sceVu0IVECTOR colour;
    u8 unk20[0xC];
    f32 length;
    f32 width;
    u8 unk34[0xC];
    f32 factor;
    f32 speed;
    s32 flare;
    s32 kind;

    static bool Create(OBJWORK *&objw, Laser1208 *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (Laser1208 *)getmem(sizeof(Laser1208));
        objw->stat0 = 6;
        objw->stat1 = 66;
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

// Type 66 shares the first 0x40 bytes with the type 63 beam.
struct BeamWork;

extern "C" {
void func_002CBFD0(BeamWork *, f32 *, f32, s32, f32, f32, s32 *);
void thunk_FUN_002cabd0(f32 *, f32 *, s32 *, f32, f32);
void func_0028EA20(f32 *, f32 *, s32 *, f32, f32, s32);
void func_0028E028(OBJWORK *);

void func_0028DD60(Laser1208 *w, f32 *dir, s32 cycle, f32 width, f32 length, s32 *colour, s32 flare) {
    func_002CBFD0((BeamWork *)w, dir, 0.0f, cycle, width, length, colour);
    w->factor = 0.0f;
    w->speed = 1.0f / cycle;
    w->flare = flare;
}

void func_0028DDE0(Laser1208 *w, OBJWORK *objw) {
    f32 factor;
    if (w->factor + w->speed > 1.0f)
        factor = 1.0f;
    else
        factor = w->factor + w->speed;
    w->factor = factor;
}

void func_0028DE10(Laser1208 *w, OBJWORK *objw) {
    CIVector colour(128, 128, 128, 192);
    thunk_FUN_002cabd0(objw->posi, w->direction, &colour.x, w->width * 2, w->length * w->factor * w->factor);
    func_0028EA20(objw->posi, w->direction, w->colour, w->width, w->length * w->factor * w->factor, w->flare);
}

OBJWORK *func_0028DEA8(f32 *pos, f32 *target, s32 cycle, f32 width, f32 length, s32 *colour, s32 flare) {
    OBJWORK *objw;
    Laser1208 *work;
    if (!Laser1208::Create(objw, work, pos)) return NULL;
    objw->drmiref = objw->dreff = func_0028E028;
    sceVu0FVECTOR dir;
    ee_sub_xyzw(dir, target, pos);
    dir[3] = 0.0f;
    func_0028DD60(work, dir, cycle, width, length, colour, flare);
    return objw;
}

void func_0028DFE8(OBJWORK *objw) {
    if (objw) objw->bun0 = 2;
}

void abUpdateLaser1208(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR dir) {
    ee_copy_qword(objw->posi, pos);
    ee_copy_qword(objw->work, dir);
}

void func_0028E028(OBJWORK *objw) {
    func_0028DE10((Laser1208 *)objw->work, objw);
}
}
