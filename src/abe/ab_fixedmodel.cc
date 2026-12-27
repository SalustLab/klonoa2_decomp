#include <ee_vu0.h>
#include <ee_qword.h>
#include "abe/ab_fixedmodel.h"

class CObjPt0706_0Model : public CObjFixedModel {
protected:
    CFVector m_scroll[2];

public:
    static const f32 V_INIT = 0.85f;
    static const f32 SPEED = V_INIT / 300.0f;

    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
};

void CObjFixedModel::Init(CBasicModel::CHeader *header) {
    sceVu0IVECTOR min, max;
    sceVu0FVECTOR low, high;

    m_header = header;
    min[0] = header->m_minx;
    min[1] = header->m_miny;
    min[2] = header->m_minz;
    ee_itof4_vf2(low, min);
    ee_scale_xyzw(low, low, 16.0f);
    low[3] = 1.0f;
    max[0] = header->m_maxx;
    max[1] = header->m_maxy;
    max[2] = header->m_maxz;
    ee_itof4_vf2(high, max);
    ee_scale_xyzw(high, high, 16.0f);
    high[3] = 1.0f;
    CClipBox *box = &m_clipbox;
    ee_copy_qword(&box->m_min, low);
    ee_copy_qword(&box->m_max, high);
    box->m_lwm = NULL;
    box->m_level = 1;
    box->m_enable = 1;
}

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
