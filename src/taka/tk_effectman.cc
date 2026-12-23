#include "tk_effects.h"

struct EffectNode {
    EffectNode *next;
    EffectNode *prev;
    CTkEffect *effect;
};

struct EffectList {
    s8 used[43];
    EffectNode nodes[43];
    EffectNode *head;
    EffectNode *tail;
    s32 count;
    s32 maxIndex;

    EffectNode *Alloc() {
        for (s32 i = 0; i < 43; i++) {
            if (!used[i]) {
                used[i] = 1;
                return &nodes[i];
            }
        }
        return NULL;
    }
};

extern EffectList D_3C0A20;

extern "C" {
CTkEffect **func_002EB118(EffectList *list, EffectNode **pos);
EffectNode *func_002EB278(EffectList *list, CEffect *effect, EffectNode *node);
void func_002EB2B0(EffectList *list);
void func_0031DA88(void *ptr);
void func_002EB168(EffectList *list, void **pos);
}

extern u8 D_3C0C60[0x10000];
extern u16 D_3FC11A;
extern void *D_3FC11C;
extern u32 *D_3FC120;

extern "C" {
#include "okanoyo/okio.h"
}

s32 CEffectMan::Init(u32 *dat_addr) {
    D_3FC120 = dat_addr;
    RemoveAllEffect();
    D_3C0620.Init(D_3C0C60, sizeof(D_3C0C60));
    return 1;
}

void CEffectMan::MainLoop(s32 tick) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        void *current = pos;
        CTkEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        s32 active = effect->Execute(tick);
        effect->Draw();
        if (!active) {
            func_002EB168(&D_3C0A20, &current);
            D_3C0620.Free(effect);
        }
    }
}

extern "C" s32 func_002EA7F8(CEffectMan *man, u32 id);
extern "C" EffectNode *func_002EB1E8(EffectList *list, CTkEffect **effect);

CTkEffect *CEffectMan::AddEffect(s32 id) {
    CTkEffect *effect = NULL;
    D_3FC11C = NULL;
    if (!func_002EA7F8(this, id)) {
        return NULL;
    }
    if (D_3FC11C) {
        D_3C0620.reserved = D_3FC11C;
    }
    switch (id) {
        case 1:
        case 2:
        case 3:
        case 25:
        case 30:
        case 34:
            if (D_3C0620.CanAlloc(sizeof(CWave))) {
                effect = new CWave;
            }
            break;
        case 4:
        case 5:
        case 21:
            if (D_3C0620.CanAlloc(sizeof(CTone))) {
                effect = new CTone;
            }
            break;
        case 6:
            if (D_3C0620.CanAlloc(sizeof(CScreen))) {
                effect = new CScreen;
            }
            break;
        case 7:
            if (D_3C0620.CanAlloc(sizeof(CWarpMan))) {
                effect = new CWarpMan;
            }
            break;
        case 8:
            if (D_3C0620.CanAlloc(sizeof(CFlash))) {
                effect = new CFlash;
            }
            break;
        case 9:
            if (D_3C0620.CanAlloc(sizeof(CRadioMan))) {
                effect = new CRadioMan;
            }
            break;
        case 10:
            if (D_3C0620.CanAlloc(sizeof(CBezierMan))) {
                effect = new CBezierMan;
            }
            break;
        case 11:
        case 12:
        case 13:
        case 14:
            if (D_3C0620.CanAlloc(sizeof(CPp0105))) {
                effect = new CPp0105;
            }
            break;
        case 15:
            if (D_3C0620.CanAlloc(sizeof(CPp1306Man))) {
                effect = new CPp1306Man;
            }
            break;
        case 16:
            if (D_3C0620.CanAlloc(sizeof(CMirror))) {
                effect = new CMirror;
            }
            break;
        case 17:
        case 18:
            if (D_3C0620.CanAlloc(sizeof(CSsmkMan))) {
                effect = new CSsmkMan;
            }
            break;
        case 19:
            if (D_3C0620.CanAlloc(sizeof(CPp2601Man))) {
                effect = new CPp2601Man;
            }
            break;
        case 20:
            if (D_3C0620.CanAlloc(sizeof(CPp2700Man))) {
                effect = new CPp2700Man;
            }
            break;
        case 22:
            if (D_3C0620.CanAlloc(sizeof(CWsmkMan))) {
                effect = new CWsmkMan;
            }
            break;
        case 23:
        case 24:
            if (D_3C0620.CanAlloc(sizeof(CSmokeMan))) {
                effect = new CSmokeMan;
            }
            break;
        case 26:
        case 27:
        case 36:
        case 37:
            if (D_3C0620.CanAlloc(sizeof(CStartPlate))) {
                effect = new CStartPlate;
            }
            break;
        case 28:
            if (D_3C0620.CanAlloc(sizeof(CLoadPlate))) {
                effect = new CLoadPlate;
            }
            break;
        case 29:
            if (D_3C0620.CanAlloc(sizeof(CTile))) {
                effect = new CTile;
            }
            break;
        case 31:
        case 32:
            if (D_3C0620.CanAlloc(sizeof(CWpoleMan))) {
                effect = new CWpoleMan;
            }
            break;
        case 33:
            if (D_3C0620.CanAlloc(sizeof(CFlameMan))) {
                effect = new CFlameMan;
            }
            break;
        case 35:
            if (D_3C0620.CanAlloc(sizeof(CBlur))) {
                effect = new CBlur;
            }
            break;
        case 38:
            if (D_3C0620.CanAlloc(sizeof(CTile))) {
                effect = new CTile;
            }
            break;
    }
    if (effect) {
        effect->Init(id);
        func_002EB1E8(&D_3C0A20, &effect);
        effect->SetId(id);
        effect->SetSubId(D_3FC11A);
        D_3FC11A++;
        if (D_3FC11A == 0) {
            D_3FC11A = 1;
        }
    }
    return effect;
}

extern "C" s32 func_002EA7F8(CEffectMan *man, u32 id) {
    void *ptr = NULL;
    switch (id) {
        case 15:
        case 31:
        case 32:
            ptr = getBuff(1, 0x40000, NULL, NULL);
            break;
    }
    if (ptr) {
        if (ptr == (void *)-1) {
            return 0;
        }
        D_3FC11C = ptr;
    }
    return 1;
}

extern "C" void func_002EA870(CEffectMan *man, s32 id) {
}

extern "C" void func_002EA878(CEffectMan *man, s32 id) {
    func_002EA870(man, id);
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CTkEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (effect->id == id) {
            pos = func_002EB278(&D_3C0A20, effect, NULL);
            if (pos) {
                func_002EB168(&D_3C0A20, (void **)&pos);
                if (id != 15 && id != 31 && id != 32) {
                    D_3C0620.Free(effect);
                }
            }
        }
    }
}

extern "C" void func_002EABB8(CEffectMan *man, CTkEffect *effect) {
    void *pos = func_002EB278(&D_3C0A20, effect, NULL);
    if (pos) {
        func_002EA870(man, effect->id);
        func_002EB168(&D_3C0A20, &pos);
        D_3C0620.Free(effect);
    }
}

void CEffectMan::RemoveAllEffect() {
    if (D_3FC11C) {
        freemem(D_3FC11C);
        D_3FC11C = NULL;
    }
    func_002EB2B0(&D_3C0A20);
    void *base = D_3C0620.base;
    u32 size = D_3C0620.size;
    D_3C0620.Init(base, size);
}

void CEffectMan::SetParam(s32 id, s32 mode) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CTkEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (effect->id == id) {
            effect->SetParam(mode);
        }
    }
}

s32 CEffectMan::IsExistEffect(s32 id) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CTkEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (effect->id == id) {
            return 1;
        }
    }
    return 0;
}

s32 CEffectMan::IsExistEffect(CEffect *effect) {
    if (!effect) {
        return 0;
    }
    return func_002EB278(&D_3C0A20, effect, NULL) != NULL;
}

s32 CEffectMan::IsExistSameEffect(u32 id) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CTkEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (((u32)effect->subId << 16) + effect->id == id) {
            return 1;
        }
    }
    return 0;
}

extern "C" {

CTkEffect **func_002EB118(EffectList *list, EffectNode **pos) {
    EffectNode *node = *pos;
    *pos = node->next;
    return &node->effect;
}

void func_002EB130(EffectList *list, EffectNode *node) {
    for (s32 i = 0; i < 43; i++) {
        if (&list->nodes[i] == node) {
            list->used[i] = 0;
            return;
        }
    }
}

void func_002EB168(EffectList *list, void **pos) {
    EffectNode *node = (EffectNode *)*pos;
    *pos = node->next;
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        list->head = node->next;
        if (list->head) {
            list->head->prev = NULL;
        }
    }
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        list->tail = node->prev;
        if (list->tail) {
            list->tail->next = NULL;
        }
    }
    func_002EB130(list, node);
    list->count--;
}

EffectNode *func_002EB1E8(EffectList *list, CTkEffect **effect) {
    EffectNode *node = list->Alloc();
    if (!node) {
        return NULL;
    }
    node->prev = list->tail;
    node->next = NULL;
    node->effect = *effect;
    if (list->tail) {
        list->tail->next = node;
    } else {
        list->head = node;
    }
    list->tail = node;
    list->count++;
    return node;
}

EffectNode *func_002EB278(EffectList *list, CEffect *effect, EffectNode *node) {
    if (!node) {
        node = list->head;
    }
    while (node) {
        if (node->effect == effect) {
            return node;
        }
        node = node->next;
    }
    return NULL;
}

void func_002EB2B0(EffectList *list) {
    while (list->head) {
        EffectNode *node = list->head;
        list->head = node->next;
        func_002EB130(list, node);
    }
    list->tail = NULL;
    list->head = NULL;
    list->count = 0;
}

void func_002EB308(EffectList *list, s32 flags) {
    func_002EB2B0(list);
    if (flags & 1) {
        func_0031DA88(list);
    }
}

void func_002EB358() {
    func_002EB308(&D_3C0A20, 2);
}

EffectList *func_002EB368(EffectList *list) {
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    s8 *flag = &list->used[42];
    for (s32 i = 42; i >= 0; i--) {
        *flag-- = 0;
    }
    list->maxIndex = 42;
    return list;
}

void func_002EB3B0() {
    D_3FC11C = NULL;
    D_3C0620.size = 0;
    D_3C0620.base = NULL;
    D_3C0620.reserved = NULL;
    func_002EB368(&D_3C0A20);
}

}
