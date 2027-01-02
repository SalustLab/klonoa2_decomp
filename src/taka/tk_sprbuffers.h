#ifndef TK_SPRBUFFERS_H
#define TK_SPRBUFFERS_H

#include "types.h"

struct SprBuffers {
    u128 *buffers[16];
    s32 count, current, first, last;
    u128 *cursor;
};

extern "C" void func_002F6688(SprBuffers *work);
extern "C" u128 *func_002F6710(SprBuffers *work, s32 size);

#endif
