#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"
#include "sdk/ee_qword.h"
#include "sdk/ee_vu0.h"

extern "C" {
#include "abe/ab_access.h"
#include "nakano/k_math.h"
#include "nakano/objfunc.h"
#include "okanoyo/okio.h"
#include "okanoyo/okzbios.h"
}

struct PtEffect;
class PtEffectManager {
    PtEffect *m_table;

public:
    static PtEffectManager *Instance();
    void Initialize();
    PtEffect *Search(s32);
    PtEffect *Search(s32 id, u16 active);
    void Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data);
    void Delete(PtEffect *effect);
    void SearchAndDelete(void *obj);
};

// Both setters allocate 0x50 bytes. The draw callbacks at 0x0026DE88
// and 0x0026DE98 pass that work pointer to the same routine at 0x0026DA78.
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
void abSetItemptclA3(f32 *, f32, s32, f32 *, f32);
void func_00243508(f32 *, f32 *, f32 *);
void func_0026CA70(sceVu0FVECTOR, f32, sceVu0IVECTOR, sceVu0IVECTOR, f32, unsigned long, unsigned long);
void func_0026DE48(OBJWORK *);
void func_0026DE88(OBJWORK *);
void func_0026DE98(OBJWORK *);

void func_0026D5B0(CObjFlaerA *work, OBJWORK *objw) {
    if (work->zoom == 0.0f) return;
    sceVu0FVECTOR speed;
    f32 x = abFRand() * 0.3f + (-0.15f);
    f32 y = abFRand() * 0.3f + (-0.15f);
    f32 z = abFRand() * 0.3f + (-0.15f);
    speed[0] = x;
    speed[1] = y;
    speed[2] = z;
    speed[3] = 0;
    abSetItemptclA3(objw->posi, work->scale * 0.125f, work->color, speed, work->zoom);
}

void func_0026D6E0(CObjFlaerA *work, OBJWORK *objw, f32 *target) {
    sceVu0FVECTOR square;
    ee_sub_xyzw((f32 *)0x70000000, target, objw->posi);
    f32 *dir = (f32 *)0x70000000;
    ee_mul_xyzw(square, dir, dir);
    // Retail computes the distance before normalising the direction.
    _sqrt(square[0] + square[1] + square[2]);
    ee_normalize_vf2((f32 *)0x70000000, (f32 *)0x70000000);
    ee_scale_xyzw((f32 *)0x70000000, (f32 *)0x70000000, 0.396f);
    ee_scale_xyzw((f32 *)0x70000010, work->velocity, 0.947f);
    ee_add_xyzw(work->velocity, (f32 *)0x70000000, (f32 *)0x70000010);
    ee_add_xyzw(objw->posi, objw->posi, work->velocity);
    func_0026D5B0(work, objw);
}

void func_0026D808(CObjFlaerA *work, OBJWORK *objw, s32 speed) {
    work->alphaSpeed = speed;
    if (objw) objw->bun0 = 2;
}

void func_0026D820(CObjFlaerA *work, f32 scale, f32 zoom, f32 shrink, f32 grow, f32 priority,
                   s32 *inner, s32 *outer, s32 color, s32 alphaSpeed, s32 test) {
    work->scale = scale;
    work->zoom = zoom;
    work->shrink = shrink;
    work->grow = grow;
    work->priority = priority;
    work->color = color;
    work->test = test;
    ee_copy_qword(work->inner, inner);
    ee_copy_qword(work->outer, outer);
    work->alphaSpeed = alphaSpeed;
}

void func_0026D860(CObjFlaerA *work, OBJWORK *objw) {
    objw->bun0 = 1;
}

void func_0026D870(CObjFlaerA *work, OBJWORK *objw) {
    work->inner[3] += work->alphaSpeed;
    if (work->alphaSpeed > 0) {
        if (work->inner[3] >= 256) {
            work->alphaSpeed = 0;
            work->inner[3] = 255;
            ee_sub_xyzw((f32 *)0x70000000, abGetKlonoa(0)->posi, objw->posi);
            ((f32 *)0x70000010)[0] = 0;
            ((f32 *)0x70000010)[1] = 1;
            ((f32 *)0x70000010)[2] = 0;
            ((f32 *)0x70000010)[3] = 1;
            func_00243508((f32 *)0x70000000, (f32 *)0x70000000, (f32 *)0x70000010);
            ee_normalize_vf2((f32 *)0x70000000, (f32 *)0x70000000);
            ee_scale_xyzw(work->velocity, (f32 *)0x70000000, 12.0f);
        }
    } else {
        if (work->scale > 15.0f) work->scale += work->shrink;
        for (s32 i = 0; i < 3; i++) func_0026D5B0(work, objw);
        if (work->inner[3] < 192) {
            work->alphaSpeed = 0;
            work->inner[3] = 192;
        }
    }
}

void func_0026D9E8(CObjFlaerA *work, OBJWORK *objw) {
    if (work->scale < 60.0f) work->scale += work->grow;
    work->inner[3] += work->alphaSpeed;
    if (work->inner[3] < 0) {
        work->inner[3] = 0;
        work->alphaSpeed = 0;
        func_0026DE48(objw);
        PtEffectManager::Instance()->SearchAndDelete(objw);
    }
}

void func_0026DA78(CObjFlaerA *work, OBJWORK *objw) {
    sceVu0FVECTOR pos;
    ee_copy_qword(pos, objw->posi);
    pos[3] = 1.0f;
    unsigned long test = ((long)(work->test * 2 + 1) << 17) | 0x13001;
    func_0026CA70(pos, work->scale, work->inner, work->outer, work->priority, 0x48, test);
}

void func_0026DAE0(CObjFlaerA *work, OBJWORK *objw) {
    func_0026D870(work, objw);
    if (!work->alphaSpeed) func_0026D808(work, objw, -2);
}

OBJWORK *func_0026DB38(f32 *pos, f32 scale, f32 zoom, f32 shrink, f32 grow, f32 priority,
                       s32 *inner, s32 *outer, s32 color, s32 alphaSpeed, s32 test) {
    OBJWORK *objw;
    CObjFlaerA *work;
    if (!CObjFlaerA::Create<47>(objw, work, pos)) return NULL;
    objw->dreff = func_0026DE98;
    objw->drmiref = func_0026DE98;
    func_0026D820(work, scale, zoom, shrink, grow, priority, inner, outer, color, alphaSpeed, test);
    return objw;
}

void func_0026DCA0(OBJWORK *objw, s32 alphaSpeed) {
    func_0026D808((CObjFlaerA *)objw->work, objw, alphaSpeed);
}

void abLocateFlaerA(OBJWORK *objw, f32 *pos) {
    ee_copy_qword(objw->posi, pos);
}

OBJWORK *func_0026DCD0(f32 *pos, f32 scale, f32 zoom, f32 shrink, f32 grow, f32 priority,
                       s32 *inner, s32 *outer, s32 color, s32 alphaSpeed, s32 test) {
    OBJWORK *objw;
    CObjFlaerA *work;
    if (!CObjFlaerA::Create<67>(objw, work, pos)) return NULL;
    objw->dreff = func_0026DE88;
    objw->drmiref = func_0026DE88;
    func_0026D820(work, scale, zoom, shrink, grow, priority, inner, outer, color, alphaSpeed, test);
    return objw;
}

void func_0026DE38(void *ptr) {
    freemem(ptr);
}

void func_0026DE40(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_0026DE48(OBJWORK *objw) {
    if (objw) {
        func_0026DE38(objw->work);
        abEraseObjwork(objw);
    }
}

void func_0026DE88(OBJWORK *objw) {
    func_0026DA78((CObjFlaerA *)objw->work, objw);
}

void func_0026DE98(OBJWORK *objw) {
    func_0026DA78((CObjFlaerA *)objw->work, objw);
}
}
