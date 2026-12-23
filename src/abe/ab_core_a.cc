#include "ab_util.h"

class CObjCoreA {
protected:
    f32 m_zoom;
    f32 m_dzoom;
    f32 m_count;
    s16 m_alpha;

public:
    void Init();
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
};

void CObjCoreA::Init() {
    m_dzoom = 20.0f;
    m_count = 10.0f;
    m_alpha = 128;
    m_zoom = 0.0f;
}

void CObjCoreA::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjCoreA::OnMain(OBJWORK *objw) {
    m_zoom += m_dzoom;
    if (m_dzoom > 2.0f) {
        m_dzoom -= 1.0f;
    }
    m_count -= 0.1f;
    if (--m_alpha == 0 && objw != NULL) {
        objw->bun0 = 2;
    }
}

void CObjCoreA::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}
