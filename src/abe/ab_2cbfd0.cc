#include "abe/ab_worklist.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/k_math.h"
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

    static BeamWork *Get(s32 arg) { return (BeamWork *)arg; }
    f32 Width() { return width; }
    f32 Length() { return length; }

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

struct __attribute__((aligned(16))) BeamMatrix {
    struct Row {
        f32 x, y, z, w;
        Row() {}
    } rows[4];

    sceVu0FMATRIX &Get() { return *(sceVu0FMATRIX *)rows; }

    static void SetBasis(sceVu0FMATRIX m, f32 *x, f32 *y, f32 *z) {
        ee_unit_matrix(m);
        ee_copy_qword(m[0], x);
        ee_copy_qword(m[1], y);
        ee_copy_qword(m[2], z);
        m[0][3] = m[1][3] = m[2][3] = 0.0f;
    }
};

extern "C" {
void func_002CC590(void *);
void func_002CC580(OBJWORK *);
void func_00243508(f32 *, f32 *, f32 *);
void thunk_FUN_002cabd0(f32 *, f32 *, s32 *, f32, f32);
void func_00290100(f32 *, f32 *, s32 *, f32, f32, s32);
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

struct BeamAxis {
    sceVu0FVECTOR v;
    BeamAxis &Cross(f32 *a, f32 *b) {
        func_00243508(v, a, b);
        return *this;
    }
    operator f32 *() { return v; }
};

void func_002CC128(s32 arg, OBJWORK *objw) {
    f32 a = BeamWork::Get(arg)->angle - M_PIf;
    if (a > M_PIf) a -= M_PIf;
    f32 b = BeamWork::Get(arg)->angle * 2.0f;
    while (b > M_PIf) b -= M_TWOPIf;
    sceVu0FVECTOR direction, up;
    f32 dx = _sin(a);
    f32 dz = _sin(b);
    register f32 scale __asm__("$f3") = 0.5f;
    f32 slope = BeamWork::Get(arg)->slope;
    SETVEC(direction, dx, slope, dz * scale, 1.0f);
    SETVEC(up, 0.0f, 1.0f, 0.0f, 1.0f);
    func_00243508(up, BeamWork::Get(arg)->direction, up);
    up[3] = 0.0f;
    BeamMatrix mat;
    sceVu0FVECTOR *m = mat.Get();
    sceVu0FVECTOR x, y;
    BeamAxis z;
    ee_normalize_vf2(x, up);
    ee_normalize_vf2(y, BeamWork::Get(arg)->direction);
    z.Cross(x, y);
    BeamMatrix::SetBasis(m, x, y, z);
    ee_apply_matrix(direction, m, direction);
    direction[3] = 0.0f;
    BeamWork *w = BeamWork::Get(arg);
    f32 *origin = objw->posi;
    thunk_FUN_002cabd0(origin, direction, w->colour, w->Width(), w->Length());
    ee_copy_vector_qword((f32 *)0x70000050, (f32 *)w->colour);
    CIVector *c = (CIVector *)0x70000000;
    c[5].r >>= 2;
    c[5].g >>= 2;
    c[5].b >>= 2;
    func_00290100(origin, direction, &c[5].r, w->Width(), w->Length() * 0.8f, 1);
}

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
    func_002CC128((s32)objw->work, objw);
}

void func_002CC590(void *work) {
    freemem(work);
}

void func_002CC598(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
}
