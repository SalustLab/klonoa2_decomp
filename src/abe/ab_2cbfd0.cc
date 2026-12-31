#include "abe/ab_worklist.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
}

// Type 63 uses this 0x40-byte layout. Laser1208 extends it at offset 0x40.
struct BeamWork {
    sceVu0FVECTOR direction;
    sceVu0IVECTOR colour;
    f32 slope;
    f32 angle;
    f32 step;
    f32 length;
    f32 width;
    u8 unk34[0xC];

    static bool Create(OBJWORK *&objw, BeamWork *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) return false;
        work = (BeamWork *)getmem(sizeof(BeamWork));
        objw->stat0 = 6;
        objw->stat1 = 63;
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
void func_002CC590(void *);
void func_002CC580(OBJWORK *);
void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

void func_002CBFD0(BeamWork *w, f32 *dir, f32 spread, s32 cycle, f32 width, f32 length, s32 *colour) {
    ee_copy_qword(w->direction, dir);
    ee_copy_qword(w->colour, colour);
    w->slope = 1.0f / spread;
    w->angle = abFRand() * M_TWOPIf + 0.0f;
    w->step = M_TWOPIf / cycle * (abFRand() * 0.5f + 0.5f);
    w->length = length;
    w->width = width;
}

void func_002CC0C0(BeamWork *w, OBJWORK *objw) {
    objw->bun0 = 1;
}

void func_002CC0D0(BeamWork *w, OBJWORK *objw) {
    w->angle += w->step;
    if (w->angle > M_TWOPIf) w->angle -= M_TWOPIf;
}

void func_002CC100(BeamWork *w, OBJWORK *objw) {
    func_002CC590(w);
    abEraseObjwork(objw);
}

void func_002CC128(BeamWork *, OBJWORK *);

OBJWORK *func_002CC420(f32 *pos, f32 *target, f32 spread, s32 cycle, f32 width, f32 length, s32 *colour) {
    OBJWORK *objw;
    BeamWork *work;
    if (!BeamWork::Create(objw, work, pos)) return NULL;
    objw->drmiref = objw->dreff = func_002CC580;
    sceVu0FVECTOR dir;
    ee_sub_xyzw(dir, target, pos);
    dir[3] = 0.0f;
    func_002CBFD0(work, dir, spread, cycle, width, length, colour);
    return objw;
}

void func_002CC560(OBJWORK *objw) {
    if (objw) objw->bun0 = 2;
}

void func_002CC578(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_002CC580(OBJWORK *objw) {
    func_002CC128((BeamWork *)objw->work, objw);
}

void func_002CC590(void *work) {
    freemem(work);
}

void func_002CC598(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
}
