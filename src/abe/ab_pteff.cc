#include "abe/ab_heap.h"
#include "objwork.h"
#include "harada.h"

struct PtEffect {
    u16 id;
    u16 active;
    OBJWORK *obj;
    OBJWORK *obj2;
    OBJWORK *obj3;
    void *data;
};

class PtEffectManager {
    PtEffect *m_table;

public:
    static PtEffectManager *Instance();
    void Initialize();
    PtEffect *Search(s32);
    PtEffect *Search(s32 id, u16 active);
    void Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data);
    void Delete(PtEffect *effect);
    void SearchAndDelete(void *obj);
};

static PtEffectManager instance;

PtEffectManager *PtEffectManager::Instance() {
    return &instance;
}

void PtEffectManager::Initialize() {
    m_table = (PtEffect *)getmem(sizeof(PtEffect) * 64);
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        p->id = 0;
        p->active = 0;
        p->obj = NULL;
        p->obj2 = NULL;
        p->obj3 = NULL;
        p->data = NULL;
    }
}

PtEffect *PtEffectManager::Search(s32) {
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        if (p->id != 0) {
            return p;
        }
    }
    return NULL;
}

PtEffect *PtEffectManager::Search(s32 id, u16 active) {
    PtEffect *p = m_table;
    for (s32 i = 0; i < 64; i++, p++) {
        if (p->id == id && p->active == active) {
            return p;
        }
    }
    return NULL;
}

void PtEffectManager::Add(s32 id, OBJWORK *obj, OBJWORK *obj2, OBJWORK *obj3, void *data) {
    PtEffect *p = Search(0, 0);
    if (p) {
        p->id = id;
        p->active = 1;
        p->obj = obj;
        p->obj2 = obj2;
        p->obj3 = obj3;
        p->data = data;
    }
}

void PtEffectManager::Delete(PtEffect *p) {
    p->id = 0;
    p->active = 0;
    p->obj = NULL;
    p->obj2 = NULL;
    p->obj3 = NULL;
    p->data = NULL;
}

void PtEffectManager::SearchAndDelete(void *obj) {
    PtEffect *p;
    for (p = m_table; p < m_table + 64; p++) {
        if (p->obj == obj) {
            p->obj = NULL;
        } else if (p->obj2 == obj) {
            p->obj2 = NULL;
        } else if (p->obj3 == obj) {
            p->obj3 = NULL;
        } else if (p->data == obj) {
            p->data = NULL;
        }
    }
    // Retail checks the entry past the end of the table (0x002A7C60).
    if (!p->obj && !p->obj2 && !p->obj3 && !p->data) {
        Delete(p);
    }
}

extern "C" void abPtEffectManagerInitialize() {
    PtEffectManager::Instance()->Initialize();
}

extern "C" {
void func_002AAE48(OBJWORK *);
void func_0026DE48(OBJWORK *);
void func_0027C780();
void abDeletePtEffect(PTEFC id);
}

extern "C" void abCleanUpPtEffect() {
    PtEffect *p;
    while ((p = PtEffectManager::Instance()->Search(0)) != NULL) {
        switch (p->id) {
            case PT0706_JOUKI:
            case PT2100_SMOKE:
            case PT2400_SMOKE:
                func_002AAE48(p->obj);
                break;
            case PT0100_LTBALL:
            case PT0104_RINGOUT:
            case PT0207_LIGHT:
            case PT1306_HAKK:
            case PT2700_FUJN:
                func_0026DE48(p->obj);
                func_0027C780();
                break;
            default:
                abDeletePtEffect((PTEFC)p->id);
                break;
        }
        PtEffectManager::Instance()->Delete(p);
    }
}
