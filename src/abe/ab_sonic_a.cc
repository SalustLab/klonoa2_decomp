#include "abe/ab_object.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_model.h"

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
