#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"

extern "C" {
#include "nakano/objfunc.h"
#include "okanoyo/okzbios.h"
}

class CParticleJetimoA : public CObject {
    u8 unk[0x2E];
} __attribute__((aligned(16)));

template void CObjwork<CParticleJetimoA>::CopyToSPAD(void *, CObjwork<CParticleJetimoA> *);

extern "C" CParticleJetimoA *func_0027F698(ParticlePool<CParticleJetimoA> *pool, CParticleJetimoA *top) {
    return pool->Next(top);
}

struct CObjJetimoA {
    WorkList m_list;
    u8 unk24[0x1C];
    sceVu0IVECTOR m_color;
    OBJWORK *m_parent;
    f32 m_zoom;
    s16 m_alpha;
    u8 unk5A[0x46];
    s16 m_count;
    s16 m_reset;
};

extern "C" bool func_00280A28(OBJWORK **objw, CObjJetimoA **work, OBJWORK **owner, s32 *next) {
    while ((*objw = OkGetOBJWORKD(6, 43, *next, next))) {
        *work = (CObjJetimoA *)(*objw)->work;
        if ((*work)->m_parent == *owner) {
            return true;
        }
    }
    *objw = NULL;
    *work = NULL;
    return false;
}

extern "C" bool func_00280AB8(OBJWORK **objw, CObjJetimoA **work, OBJWORK **owner) {
    s32 next = 0;
    return func_00280A28(objw, work, owner, &next);
}

extern "C" void func_00280AE8(void *node) {
    freemem(node);
}

extern "C" void func_0027F7E8(CObjJetimoA *, OBJWORK *);

extern "C" void func_00280AD8(OBJWORK *objw) {
    func_0027F7E8((CObjJetimoA *)objw->work, objw);
}

extern "C" void abDeleteJetimoA(OBJWORK *jetimo) {
    OBJWORK *objw;
    CObjJetimoA *work;
    if (func_00280AB8(&objw, &work, &jetimo)) {
        work->m_alpha = 63;
        work->m_zoom = 8.0f;
        work->m_reset = 3;
        work->m_count = 0;
    }
}
