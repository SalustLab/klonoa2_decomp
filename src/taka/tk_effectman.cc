#include "tk_effect.h"

class CEffect {
public:
    u8 unk[0x3C];
    u16 id;
    u16 subId;
    u8 unk40[0x7BC];

    virtual void Unk08() = 0;
    virtual void Unk10() = 0;
    virtual void Unk18() = 0;
    virtual void SetParam(s32 mode) = 0;
};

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
}

struct EffectBlock {
    s32 used;
    void *base;
    u32 count;
};

struct EffectPool {
    void *base;
    u32 size;
    EffectBlock allocated[42];
    EffectBlock freeBlocks[42];

    void Init(void *addr, u32 bytes) {
        for (s32 i = 41; i >= 0; i--) {
            freeBlocks[i].used = 0;
        }
        for (s32 i = 41; i >= 0; i--) {
            allocated[i].used = 0;
        }
        base = addr;
        freeBlocks[0].used = 1;
        freeBlocks[0].base = addr;
        freeBlocks[0].count = bytes / 2048;
        size = bytes;
    }
};

extern EffectPool D_3C0620;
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

}
