#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "objwork.h"
#include "harada.h"
#include <ee_vu0.h>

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

extern sceVu0FVECTOR Pt2600_FlushOrg[4];

namespace AbFunc {
void abSetAuraCScale(OBJWORK *objw, f32 scale);
}

extern "C" {
void abLocateFlaerA(OBJWORK *objw, sceVu0FVECTOR pos);
void abLocateSmokeE(OBJWORK *objw, sceVu0FVECTOR pos);
void abLocateKazedama(OBJWORK *objw, sceVu0FVECTOR pos);
void abUpdateLaser1208(OBJWORK *objw, sceVu0FVECTOR pos, sceVu0FVECTOR dir);
void taka_LocatePtEffect(OBJWORK *objw, sceVu0FVECTOR pos);
void TkSetPpEffectParam(s32 id, sceVu0FVECTOR pos);
}

extern "C" void abLocatePtEffect(s32 id, sceVu0FVECTOR pos) {
    // The demo records vf0 at sp+0. Retail keeps the FLUSH direction at sp+0x10.
    sceVu0FVECTOR vf0;
    // The comparisons at 0x002A9080..0x002A90A8 leave the result unused.
    bool isOrigin = pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f && pos[3] == 1.0f;

    PtEffect *p = PtEffectManager::Instance()->Search(id, 1);
    if (!p) {
        return;
    }
    switch (id) {
        case PT0100_LTBALL:
        case PT0104_RINGOUT:
        case PT0207_LIGHT:
            abLocateFlaerA(p->obj, pos);
            break;
        case PT0706_SMOKE:
        case PT1500_SMOKE:
        case PT1500_SMOKE1:
        case PT1500_SMOKE2:
        case PT1500_SMOKE3:
        case PT1500_SMOKE4:
        case PT1500_SMOKE5:
            abLocateSmokeE(p->obj, pos);
            break;
        case PT2100_KDAMA:
        case PT1306_RSHOT:
        case PT2301_REOSHOT:
        case PT2700_REOSHOT:
        case PT2700_KDAMA:
            abLocateKazedama(p->obj, pos);
            break;
        case PT2600_FLUSH0:
        case PT2600_FLUSH1:
        case PT2600_FLUSH2:
        case PT2600_FLUSH3:
        case PT2600_FLUSH0S:
        case PT2600_FLUSH1S:
        case PT2600_FLUSH2S:
        case PT2600_FLUSH3S: {
            s32 i = id < PT2600_FLUSH0S ? id - PT2600_FLUSH0 : id - PT2600_FLUSH0S;
            sceVu0FVECTOR dir;
            ee_sub_xyzw(dir, pos, Pt2600_FlushOrg[i]);
            abUpdateLaser1208(p->obj, pos, dir);
            break;
        }
        case PT2600_BFOG:
            if (pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f) {
                AbFunc::abSetAuraCScale(p->obj, 20.0f);
            }
            break;
        case PT2100_ELEM:
        case PT4001_ECOL0:
        case PT4001_ECOL1:
        case PT4001_ECOL2:
        case PT4001_ECOL3:
        case PT2700_BARI:
        case PT2200_ELEM:
        case PT2300_ELEM:
        case PT2400_ELEM:
        case PT2100_ELEMS:
        case PT2200_ELEMS:
        case PT2300_ELEMS:
        case PT2400_ELEMS:
        case PT0207_VISI:
        case PT2700_ELEM:
        case PT2700_ELEMS:
        case PT1507_BAKUH:
            taka_LocatePtEffect(p->obj, pos);
            break;
        default:
            TkSetPpEffectParam(id, pos);
            break;
    }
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

extern "C" {
// The two Next loops and the transfer at 0x002A96A4 use 0x30-byte slots.
typedef ParticleSlot<0x30> PtSlot;

PtSlot *func_002A9498(ParticlePool<PtSlot> *pool, PtSlot *top) {
    return pool->Next(top);
}

void func_002A9620(ParticlePool<PtSlot> *pool, void *addr, ParticlePool<PtSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

PtSlot *func_002A9720(ParticlePool<PtSlot> *pool, PtSlot *top) {
    return pool->Next(top);
}

void func_002551C8(void *);
void func_002551D0(void *);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002A9770(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" {
void func_002AAD10(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

void func_002AADE8(void *data) {
    freemem(data);
}

void func_002AADF0(WorkList::Node *node) {
    ClearPool<func_002AADE8>(node);
}

void func_002AAE38(void *data) {
    freemem(data);
}

void func_002AAE40(OBJWORK *objw) {
    objw->stat0 = 0;
}
}

extern "C" void func_002AAE48(OBJWORK *objw) {
    if (objw) {
        WorkList::Node *node = (WorkList::Node *)objw->work;
        func_002AADF0(node);
        func_002AAE38(node);
        abEraseObjwork(objw);
    }
}

extern "C" void func_002AAEA0(void *data) {
    freemem(data);
}

extern "C" void func_0026DE38(void *);

extern "C" void func_002AAEA8(OBJWORK *objw) {
    if (objw) {
        func_0026DE38(objw->work);
        abEraseObjwork(objw);
    }
}
