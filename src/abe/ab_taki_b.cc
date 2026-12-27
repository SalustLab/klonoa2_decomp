#include "abe/ab_fixedmodel.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
}

extern sceVu0FVECTOR taki_offset;

class CObjTakiB : public CObjFixedModel {
public:
    sceVu0FVECTOR m_offset;
    s16 m_alpha;

    void Init(CBasicModel::CHeader *header);

    static bool Create(OBJWORK *&objw, CObjTakiB *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjTakiB *)getmem(sizeof(CObjTakiB));
        objw->stat0 = 6;
        objw->stat1 = 60;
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

void CObjTakiB::Init(CBasicModel::CHeader *header) {
    CObjFixedModel::Init(header);
    ee_copy_qword(m_offset, taki_offset);
    m_alpha = 128;
}

extern "C" void func_002D30F0(CObjTakiB *work) {
    ee_copy_qword(work->m_offset, taki_offset);
}

extern "C" void func_002D4248(OBJWORK *objw);

extern "C" OBJWORK *abSetTakiB(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjTakiB *work;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    pos[3] = 1.0f;
    bool failed = !CObjTakiB::Create(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = func_002D4248;
    objw->drmiref = func_002D4248;
    work->Init(header);
    return objw;
}
