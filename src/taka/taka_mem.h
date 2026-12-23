#ifndef TAKA_MEM_H
#define TAKA_MEM_H

#include "common.h"

struct TakaMemBlock {
    s32 size;
    TakaMemBlock *prev;
    TakaMemBlock *next;
    s16 magic;
    s16 used;

    void Clear();
    TakaMemBlock();
    void AllocBlock(s32 bytes);
    void ReleaseBlock();
    s32 CanAlloc(s32 bytes) { return !used && size >= bytes; }
};

class TakaMemManager {
public:
    TakaMemBlock head;
    u8 *base;
    s32 size;

    TakaMemManager();
    void InitHeap(void *addr, s32 bytes);
    void *Alloc(s32 bytes);
    void Free(void *ptr);
};

extern TakaMemManager taka_Mem;
extern "C" void *func_002DE5F8(u32 bytes, TakaMemManager *manager);

#endif
