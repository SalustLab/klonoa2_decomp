#include "abe.h"
#include "abe/ab_ptmodel.h"

class CFhmObj {
    u32 m_file_num;
    u32 m_offset[1];

public:
    s32 FileNum() {
        return m_file_num;
    }

    void *at(s32 n) {
        return m_offset[n] ? (char *)this + m_offset[n] : NULL;
    }
};

class CXsiManager {
    CFhmObj *m_data;

public:
    OBJWORK *Load(s32 id);
};

extern "C" {
    OBJWORK *abSetFixedModel(CBasicModel::CHeader *header);
    OBJWORK *abSetTakiB(CBasicModel::CHeader *header);
    OBJWORK *abSetEnergyForgeA(CBasicModel::CHeader *header);
    OBJWORK *abSetEnergyForge0706(CBasicModel::CHeader *header);
}

static inline void InitModels(CBasicModel::CHeader *header, s32 texture, unsigned long alpha, unsigned long test) {
    CBasicModel *model = header->Top();
    for (s32 i = 0; i < header->m_group_num; i++) {
        model->Init(texture, alpha, test);
        model = model->Next();
    }
}

OBJWORK *InitXsi_Obj(CBasicModel::CHeader *header) {
    InitModels(header, 27, SCE_GS_SET_ALPHA(0, 1, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    return abSetFixedModel(header);
}

OBJWORK *InitXsi_TakiB(CBasicModel::CHeader *header) {
    InitModels(header, 1, SCE_GS_SET_ALPHA(0, 1, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    return abSetTakiB(header);
}

OBJWORK *InitXsi_SpotlightA(CBasicModel::CHeader *header) {
    InitModels(header, 1, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    return abSetTakiB(header);
}

OBJWORK *InitXsi_EnergyForgeA(CBasicModel::CHeader *header) {
    InitModels(header, 26, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 2));
    return abSetEnergyForgeA(header);
}

OBJWORK *InitXsi_EnergyForgeB(CBasicModel::CHeader *header) {
    InitModels(header, 77, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 2));
    return abSetEnergyForge0706(header);
}

OBJWORK *InitXsi_Ppt(CBasicModel::CHeader *header) {
    InitModels(header, 26, SCE_GS_SET_ALPHA(0, 2, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 2));
    return abSetEnergyForge0706(header);
}

OBJWORK *InitXsi_Gra(CBasicModel::CHeader *header) {
    InitModels(header, 78, SCE_GS_SET_ALPHA(0, 1, 0, 1, 0), SCE_GS_SET_TEST(1, 0, 0, 3, 0, 0, 1, 3));
    return abSetFixedModel(header);
}

OBJWORK *CXsiManager::Load(s32 id) {
    CFhmObj *fhmobj = m_data;
    char *type[] = { "obj", "tak", "spa", "ena", "enb", "ppt", "gra" };
    OBJWORK *(*tbl[])(CBasicModel::CHeader *) = {
        InitXsi_Obj, InitXsi_TakiB, InitXsi_SpotlightA, InitXsi_EnergyForgeA,
        InitXsi_EnergyForgeB, InitXsi_Ppt, InitXsi_Gra
    };
    OBJWORK *objw = NULL;
    if (fhmobj == NULL) {
        return NULL;
    }
    for (s32 i = 0; i < fhmobj->FileNum(); i++) {
        CBasicModel::CHeader *header = (CBasicModel::CHeader *)fhmobj->at(i);
        for (s32 j = 0; j < 7; j++) {
            if (header->Top()->Id() == id && header->m_type == *(u32 *)type[j]) {
                objw = tbl[j](header);
                break;
            }
        }
    }
    return objw;
}
