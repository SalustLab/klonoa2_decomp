#include "abe/ab_fixedmodel.h"
#include <ee_qword.h>

extern "C" {
#include "nakano/objfunc.h"
#include "nakano/main.h"
}

// Retail 0x0025E190 and the draw callbacks at 0x0025E428 and 0x0025E438
// use the Taki B offset and alpha fields before the Energy Forge counters.
class CObjTakiB : public CObjFixedModel {
public:
    sceVu0FVECTOR m_offset;
    s16 m_alpha;

    void OnDrEff(OBJWORK *objw);
};

class CObjEnergyForgeA : public CObjTakiB {
public:
    s32 m_frame;
    s32 m_period;

    void Init(CBasicModel::CHeader *header);

    template<int type> static bool Create(OBJWORK *&objw, CObjEnergyForgeA *&work, f32 *pos) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjEnergyForgeA *)getmem(sizeof(CObjEnergyForgeA));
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

void CObjEnergyForgeA::Init(CBasicModel::CHeader *header) {
    CObjFixedModel::Init(header);
    m_frame = 0;
    m_alpha = 0;
    if ((GameGbl.vision >> 8) == 15) {
        m_period = 64;
    } else {
        m_period = 128;
    }
}

extern "C" {
void func_002D30F0(CObjTakiB *, OBJWORK *);
void func_0025E428(OBJWORK *);
void func_0025E438(OBJWORK *);

void func_0025E130(CObjEnergyForgeA *work) {
    if (++work->m_frame > work->m_period + work->m_period / 2) {
        work->m_frame = work->m_period / 2;
    }
    work->m_alpha = (u16)(work->m_frame < work->m_period ? work->m_frame : 2 * work->m_period - work->m_frame) * 2;
}

void func_0025E190(CObjEnergyForgeA *work, OBJWORK *objw) {
    func_0025E130(work);
    func_002D30F0(work, objw);
}

void func_0025E1C8(CObjEnergyForgeA *work) {
    func_0025E130(work);
}

void func_0025E1D0(CObjEnergyForgeA *work, OBJWORK *objw) {
    func_0025E130(work);
    work->m_offset[1] -= 0.005f;
    if (work->m_offset[1] < -0.63333333f) {
        work->OnDelete(objw);
    }
}

OBJWORK *abSetEnergyForgeA(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjEnergyForgeA *work;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    pos[3] = 1.0f;
    bool failed = !CObjEnergyForgeA::Create<61>(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = func_0025E438;
    objw->drmiref = func_0025E438;
    work->Init(header);
    return objw;
}

OBJWORK *abSetEnergyForge0706(CBasicModel::CHeader *header) {
    sceVu0FVECTOR pos;
    OBJWORK *objw;
    CObjEnergyForgeA *work;
    pos[0] = 0.0f;
    pos[1] = 0.0f;
    pos[2] = 0.0f;
    pos[3] = 1.0f;
    bool failed = !CObjEnergyForgeA::Create<65>(objw, work, pos);
    if (failed) {
        return NULL;
    }
    objw->dreff = func_0025E428;
    objw->drmiref = func_0025E428;
    work->Init(header);
    work->m_offset[0] = 0.0f;
    work->m_offset[1] = 0.0f;
    return objw;
}

void func_0025E428(OBJWORK *objw) {
    ((CObjEnergyForgeA *)objw->work)->OnDrEff(objw);
}

void func_0025E438(OBJWORK *objw) {
    ((CObjEnergyForgeA *)objw->work)->OnDrEff(objw);
}

}
