#include "abe/ab_object.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_model.h"
#include "sdk/ee_qword.h"

extern "C" {
#include "nakano/objfunc.h"
}

CSonicModel *CObjSonicA::modelData = NULL;

void CObjSonicA::Initialize() {
    modelData = (CSonicModel *)getBuff(1, sizeof(CSonicModel), NULL, NULL);
    modelData->Init(22);
}

static inline void SetColor(sceVu0IVECTOR color, s32 r, s32 g, s32 b, s32 a) {
    color[0] = r;
    color[1] = g;
    color[2] = b;
    color[3] = a;
}

void CObjSonicA::Init(f32 zoom, s32 alpha) {
    m_zoom = zoom;
    SetColor(m_color, 28, 24, 10, alpha);
}

void CObjSonicA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjSonicA::OnMain(OBJWORK *objw) {
    m_zoom += 48.0f;
    m_color[3] -= 2;
    if (m_color[3] < 2 && objw != NULL) {
        objw->bun0 = 2;
    }
}

void CObjSonicA::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

struct SonicWork {
    static bool Create(OBJWORK *&objw, CObjSonicA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjSonicA *)getmem(sizeof(CObjSonicA));
        objw->stat0 = 6;
        objw->stat1 = CObjSonicA::STAT1;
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

extern "C" void func_002C90E0(CObjSonicA *, OBJWORK *);
extern "C" void func_002C9888(OBJWORK *);

extern "C" void func_002C97B8(sceVu0FVECTOR pos) {
    OBJWORK *objw;
    CObjSonicA *work;
    if (!SonicWork::Create(objw, work, pos))
        return;
    objw->drmiref = objw->dreff = func_002C9888;
    work->Init(0.0f, 128);
}

extern "C" void func_002C9880(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002C9888(OBJWORK *objw) {
    func_002C90E0((CObjSonicA *)objw->work, objw);
}
