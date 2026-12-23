#ifndef TK_EFFECT_POOL_H
#define TK_EFFECT_POOL_H

#include "tk_effect.h"

struct EffectBlock {
    enum State { Empty, Used } used;
    u32 base;
    u32 count;
};

struct EffectPool {
    void *base;
    u32 size;
    EffectBlock allocated[42];
    EffectBlock freeBlocks[42];

    void *reserved;

    void *TakeReserved() {
        void *ptr = reserved;
        reserved = NULL;
        return ptr;
    }

    s32 FindSpace(u32 blocks) {
        for (s32 i = 0; i < 42; i++) {
            if (freeBlocks[i].used && freeBlocks[i].count >= blocks) {
                return i;
            }
        }
        return -1;
    }

    s32 FindSlot() {
        for (s32 i = 0; i < 42; i++) {
            if (!allocated[i].used) {
                return i;
            }
        }
        return -1;
    }

    s32 CanAlloc(u32 bytes) {
        if (reserved) {
            return 1;
        }
        if (!base) {
            return 0;
        }
        s32 space = FindSpace((bytes + 2047) / 2048);
        s32 slot = FindSlot();
        if (space == -1 || slot == -1) {
            return 0;
        }
        return 1;
    }

    void *Alloc(u32 blocks) {
        if (!base) {
            return NULL;
        }
        s32 space = FindSpace(blocks);
        s32 slot = FindSlot();
        if (space == -1 || slot == -1) {
            return NULL;
        }
        allocated[slot].used = EffectBlock::Used;
        allocated[slot].base = freeBlocks[space].base + (freeBlocks[space].count - blocks) * 2048;
        allocated[slot].count = blocks;
        if (blocks == freeBlocks[space].count) {
            freeBlocks[space].used = EffectBlock::Empty;
        } else {
            freeBlocks[space].count -= blocks;
        }
        return (void *)allocated[slot].base;
    }

    s32 FindAllocated(void *ptr) {
        for (s32 i = 0; i < 42; i++) {
            if (allocated[i].used && allocated[i].base == (u32)ptr) {
                return i;
            }
        }
        return -1;
    }

    s32 FindBefore(u32 addr) {
        for (s32 i = 0; i < 42; i++) {
            if (freeBlocks[i].used && freeBlocks[i].base + freeBlocks[i].count * 2048 == addr) {
                return i;
            }
        }
        return -1;
    }

    s32 FindAfter(u32 addr) {
        for (s32 i = 0; i < 42; i++) {
            if (freeBlocks[i].used && freeBlocks[i].base == addr) {
                return i;
            }
        }
        return -1;
    }

    s32 FindEmpty() {
        for (s32 i = 0; i < 42; i++) {
            if (!freeBlocks[i].used) {
                return i;
            }
        }
        return -1;
    }

    void Free(void *ptr) {
        if (!base) {
            return;
        }
        s32 index = FindAllocated(ptr);
        if (index == -1) {
            return;
        }

        s32 slot = FindBefore(allocated[index].base);
        if (slot != -1) {
            freeBlocks[slot].count += allocated[index].count;
            s32 next = FindAfter(freeBlocks[slot].base + freeBlocks[slot].count * 2048);
            if (next != -1) {
                freeBlocks[slot].count += freeBlocks[next].count;
                freeBlocks[next].used = EffectBlock::Empty;
            }
        } else {
            slot = FindAfter(allocated[index].base + allocated[index].count * 2048);
            if (slot != -1) {
                freeBlocks[slot].count += allocated[index].count;
                freeBlocks[slot].base = allocated[index].base;
            } else {
                slot = FindEmpty();
                if (slot == -1) {
                    return;
                }
                freeBlocks[slot].base = allocated[index].base;
                freeBlocks[slot].used = EffectBlock::Used;
                freeBlocks[slot].count = allocated[index].count;
            }
        }
        allocated[index].used = EffectBlock::Empty;
    }

    void Init(void *addr, u32 bytes) {
        for (s32 i = 41; i >= 0; i--) {
            freeBlocks[i].used = EffectBlock::Empty;
        }
        for (s32 i = 41; i >= 0; i--) {
            allocated[i].used = EffectBlock::Empty;
        }
        base = addr;
        freeBlocks[0].used = EffectBlock::Used;
        freeBlocks[0].base = (u32)addr;
        freeBlocks[0].count = bytes / 2048;
        size = bytes;
    }
};

extern EffectPool D_3C0620;

#endif
