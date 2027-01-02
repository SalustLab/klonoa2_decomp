#ifndef AB_FIXEDMODEL_H
#define AB_FIXEDMODEL_H

#include "ab_util.h"
#include "abe/ab_ptmodel.h"

class CClipBox {
    friend class CObjFixedModel;
    friend struct TakiDraw;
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
    void Init(CBasicModel::CHeader *header);
    void OnInit(OBJWORK *objw);
    void OnMain(OBJWORK *objw);
    void OnDelete(OBJWORK *objw);
    void OnDrEff(OBJWORK *objw);
};

#endif
