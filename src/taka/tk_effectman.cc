#include "tk_effect_pool.h"

struct EffectNode {
    EffectNode *next;
    EffectNode *prev;
    CEffect *effect;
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
CEffect **func_002EB118(EffectList *list, EffectNode **pos);
EffectNode *func_002EB278(EffectList *list, CEffect *effect, EffectNode *node);
void func_002EB2B0(EffectList *list);
void func_0031DA88(void *ptr);
void func_002EB168(EffectList *list, void **pos);
}

extern u8 D_3C0C60[0x10000];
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
        CEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        s32 active = effect->Unk10(tick);
        effect->Unk18();
        if (!active) {
            func_002EB168(&D_3C0A20, &current);
            D_3C0620.Free(effect);
        }
    }
}

extern "C" void func_002EA870(CEffectMan *man, s32 id) {
}

extern "C" void func_002EA878(CEffectMan *man, s32 id) {
    func_002EA870(man, id);
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CEffect *effect = *func_002EB118(&D_3C0A20, &pos);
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

extern "C" void func_002EABB8(CEffectMan *man, CEffect *effect) {
    void *pos = func_002EB278(&D_3C0A20, effect, NULL);
    if (pos) {
        func_002EA870(man, effect->id);
        func_002EB168(&D_3C0A20, &pos);
        D_3C0620.Free(effect);
    }
}

void CEffectMan::RemoveAllEffect() {
    if (EffectManObj.buffer) {
        freemem(EffectManObj.buffer);
        EffectManObj.buffer = NULL;
    }
    func_002EB2B0(&D_3C0A20);
    void *base = D_3C0620.base;
    u32 size = D_3C0620.size;
    D_3C0620.Init(base, size);
}

void CEffectMan::SetParam(s32 id, s32 mode) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (effect->id == id) {
            effect->SetParam(mode);
        }
    }
}

s32 CEffectMan::IsExistEffect(s32 id) {
    EffectNode *pos = D_3C0A20.head;
    while (pos) {
        CEffect *effect = *func_002EB118(&D_3C0A20, &pos);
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
        CEffect *effect = *func_002EB118(&D_3C0A20, &pos);
        if (((u32)effect->subId << 16) + effect->id == id) {
            return 1;
        }
    }
    return 0;
}

extern "C" {

CEffect **func_002EB118(EffectList *list, EffectNode **pos) {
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

EffectNode *func_002EB1E8(EffectList *list, CEffect **effect) {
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
    EffectManObj.buffer = NULL;
    D_3C0620.size = 0;
    D_3C0620.base = NULL;
    D_3C0620.reserved = NULL;
    func_002EB368(&D_3C0A20);
}

}
