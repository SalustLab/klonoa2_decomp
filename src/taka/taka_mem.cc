#include "taka_mem.h"

void TakaMemBlock::Clear() {
    size = 0;
    prev = NULL;
    next = NULL;
    magic = 0;
    used = 0;
}

TakaMemBlock::TakaMemBlock() {
    Clear();
}

void TakaMemBlock::AllocBlock(s32 bytes) {
    s32 remain = size - bytes;
    if (remain > 64) {
        TakaMemBlock *block = (TakaMemBlock *)((u8 *)this + bytes);
        block->size = remain;
        next->prev = block;
        block->magic = 0xA5;
        block->used = 0;
        block->next = next;
        next = block;
        block->prev = this;
        size = bytes;
        used = 1;
    } else {
        used = 1;
    }
}

void TakaMemBlock::ReleaseBlock() {
    TakaMemBlock *block = this;
    if (!block->prev->used) {
        s32 bytes = block->size;
        block->next->prev = block->prev;
        block->prev->next = block->next;
        block->prev->size += bytes;
        block = block->prev;
    }
    if (!block->next->used) {
        block->next->next->prev = block;
        block->size += block->next->size;
        block->next = block->next->next;
    }
    block->used = 0;
}

TakaMemManager::TakaMemManager() {
    base = NULL;
    size = 0;
}

extern "C" void func_002DE478(TakaMemManager *manager) {
    TakaMemBlock *block = (TakaMemBlock *)manager->base;
    if (!block || !manager->size) {
        return;
    }
    TakaMemBlock *head = &manager->head;
    head->size = sizeof(TakaMemBlock);
    head->magic = 0xA5;
    head->used = 1;
    head->prev = block;
    head->next = block;
    block->size = manager->size;
    block->magic = 0xA5;
    block->used = 0;
    block->prev = head;
    block->next = head;
}

void TakaMemManager::InitHeap(void *addr, s32 bytes) {
    base = (u8 *)addr;
    size = bytes;
    func_002DE478(this);
}

void *TakaMemManager::Alloc(s32 bytes) {
    if (!base || !size) {
        return NULL;
    }
    bytes = (bytes + sizeof(TakaMemBlock) + 15) & 0xFFFFFFF0;
    for (TakaMemBlock *block = head.next; block != &head; block = block->next) {
        if (block->CanAlloc(bytes) == 1) {
            block->AllocBlock(bytes);
            return block + 1;
        }
    }
    return NULL;
}

void TakaMemManager::Free(void *ptr) {
    if (base) {
        if ((u8 *)ptr < base || (u8 *)ptr >= base + size) {
            return;
        }
        TakaMemBlock *block = (TakaMemBlock *)ptr - 1;
        if (block->magic == 0xA5) {
            block->ReleaseBlock();
        }
    }
}

extern "C" void *func_002DE5D0(u32 bytes, TakaMemManager *manager) {
    return manager->Alloc(bytes);
}

extern "C" void *func_002DE5F8(u32 bytes, TakaMemManager *manager) {
    return manager->Alloc(bytes);
}

inline void *operator new(unsigned int, void *address) { return address; }

extern "C" void func_002DE620() {
    new (&taka_Mem) TakaMemManager;
}
