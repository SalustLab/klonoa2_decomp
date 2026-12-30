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

namespace AbFunc {
void abDeleteAuraC(OBJWORK *);
}

struct CObjBubbleA;
extern "C" {
void func_0026DCA0(OBJWORK *, s32);
void func_00245E68(CObjBubbleA *);
void func_002C8978(OBJWORK *);
void func_002CC560(OBJWORK *);
void func_002880A0(OBJWORK *);
void abSetEbWaveA(f32 *, f32);
void func_0028DFE8(OBJWORK *);
void TkRemovePpEffect(s32);
void thunk_FUN_00258ac0(OBJWORK *);
void func_00268FB8(OBJWORK *);
// 0x002A8FF4 passes the effect ID. The Taka implementation ignores it.
void taka_DeletePtEffect(s32);
void EraseTitleKumo(OBJWORK *);

void abDeletePtEffect(PTEFC id) {
    PtEffect *p;
    while ((p = PtEffectManager::Instance()->Search(id, 1))) {
        switch (id) {
            case PT0100_LTBALL:
                func_0026DCA0(p->obj, -1);
                p->active = 0;
                return;
            case PT0104_RINGOUT:
            case PT0207_LIGHT:
                func_0026DCA0(p->obj, -2);
                p->active = 0;
                return;
            case PT0706_JOUKI:
            case PT2100_SMOKE:
            case PT2400_SMOKE:
                p->active = 0;
                return;
            case PT0706_LTOFF0:
            case PT0706_LTOFF1:
            case PT0706_LTOFF2:
                if (p->obj) p->obj->bun0 = 2;
                break;
            case PT0706_AWAN:
            case PT0706_AWAB:
            case PT0706_AWAN1:
            case PT0706_AWAB1:
            case PT0706_AWAN2:
            case PT0706_AWAB2:
                func_00245E68((CObjBubbleA *)p->data);
                break;
            case PT0706_SMOKE:
            case PT1500_SMOKE:
            case PT1500_SMOKE1:
            case PT1500_SMOKE2:
            case PT1500_SMOKE3:
            case PT1500_SMOKE4:
            case PT1500_SMOKE5:
                func_002C8978(p->obj);
                break;
            case PT1306_HAKK:
                func_0026DCA0(p->obj, -2);
                break;
            case PT1400_YURA:
                func_002CC560(p->obj);
                func_002CC560(p->obj2);
                func_002CC560(p->obj3);
                break;
            case PT2700_KDAMA:
                func_002880A0(p->obj);
                break;
            case PT2100_KDAMA:
                func_002880A0(p->obj);
                abSetEbWaveA(p->obj->posi, 0.3f);
                break;
            case PT1306_RSHOT:
            case PT2301_REOSHOT:
            case PT2700_REOSHOT:
                func_002880A0(p->obj);
                abSetEbWaveA(p->obj->posi, 1.0f);
                break;
            case PT2600_FLUSH0:
            case PT2600_FLUSH1:
            case PT2600_FLUSH2:
            case PT2600_FLUSH3:
            case PT1208_HASIRA:
            case PT2600_FLUSH0S:
            case PT2600_FLUSH1S:
            case PT2600_FLUSH2S:
            case PT2600_FLUSH3S:
            case PT1208_HASIRA1:
            case PT1208_HASIRA2:
            case PT1208_HASIRA3:
                func_0028DFE8(p->obj);
                break;
            case PT2600_BFOG:
                AbFunc::abDeleteAuraC(p->obj);
                break;
            case PT2700_FUJN:
                TkRemovePpEffect(id);
                break;
            case PT4004_SPAK:
                thunk_FUN_00258ac0(p->obj);
                break;
            case PT4004_FIRE:
                func_00268FB8(p->obj);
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
                taka_DeletePtEffect(id);
                break;
            case PTTITLE_KUMO:
                EraseTitleKumo(p->obj);
                break;
            default:
                TkRemovePpEffect(id);
                break;
        }
        PtEffectManager::Instance()->Delete(p);
    }
}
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

void func_002A9360(ParticleStorage<PtSlot> *pool, s32 n) {
    pool->Reset(n);
}

PtSlot *func_002A9408(ParticleStorage<PtSlot> *pool, PtSlot *top) {
    ParticleStorage<PtSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    PtSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

PtSlot *func_002A9498(ParticlePool<PtSlot> *pool, PtSlot *top) {
    return pool->Next(top);
}

void func_002A94E8(ParticleStorage<PtSlot> *pool, s32 n) {
    pool->Reset(n);
}

PtSlot *func_002A9590(ParticleStorage<PtSlot> *pool, PtSlot *top) {
    ParticleStorage<PtSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    PtSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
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
void func_002AAD00(void *ptr) {
    freemem(ptr);
}

void func_002AAD08(void *ptr) {
    freemem(ptr);
}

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

static inline void SetOrigin(sceVu0FVECTOR v, f32 x, f32 y, f32 z) {
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = 1.0f;
}

extern "C" void func_002AAEE8() {
    sceVu0FVECTOR *origin = Pt2600_FlushOrg;
    SetOrigin(*origin, 34, 120, 5);
    SetOrigin(*++origin, -16, 10, 0);
    SetOrigin(*++origin, -10, -3, -7);
    SetOrigin(*++origin, 0, 0, 50);
}

extern "C" void func_002AAFB0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002AB050(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002AB070(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002AB078(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
