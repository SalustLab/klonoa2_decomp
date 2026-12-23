#include "ab_util.h"
#include "abe/ab_ptmodel.h"

class CClipBox {
protected:
    CFVector m_min __attribute__((aligned(16)));
    CFVector m_max;
    s16 m_enable;
    s16 m_level;
    CFMatrix *m_lwm;
};

class CObjFixedModel {
protected:
    CBasicModel::CHeader *m_header;
    CClipBox m_clipbox;

public:
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
};

class CObjPt0706_0Model : public CObjFixedModel {
protected:
    CFVector m_scroll[2];

public:
    static const f32 V_INIT = 0.85f;
    static const f32 SPEED = V_INIT / 300.0f;

    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

void CObjFixedModel::OnInit(OBJWORK *objw) {
    objw->bun0 = 1;
}

void CObjFixedModel::OnMain(OBJWORK *objw) {
}

void CObjFixedModel::OnDelete(OBJWORK *objw) {
    Heap::Delete(this);
    abEraseObjwork(objw);
}

void CObjPt0706_0Model::OnInit(OBJWORK *objw) {
}

void CObjPt0706_0Model::OnMain(OBJWORK *objw) {
    if (m_scroll[0].v > SPEED) {
        m_scroll[0].v -= SPEED;
        m_scroll[1].v -= SPEED;
    } else if (objw != NULL) {
        objw->bun0 = 2;
    }
}
