#include "types.h"
#include <libdma.h>
#include <eekernel.h>

// 0x2F67F0..0x2F686C polls STR, clears MOD, TTE and DIR, then sets STR.
// The scratchpad address, memory address and QWC stores are at +0x80, +0x10 and +0x20.
struct SprChannel {
    struct {
        u32 dir : 1;
        u32 : 1;
        u32 mod : 2;
        u32 : 2;
        u32 tte : 1;
        u32 : 1;
        u32 str : 1;
    } chcr;
    u32 pad04[3];
    void *madr;
    u32 pad14[3];
    u32 qwc;
    u32 pad24[23];
    u32 sadr;
};

struct SprBuffers {
    u128 *buffers[16];
    s32 count, current, first, last;
    u128 *cursor;
};

static volatile SprChannel *D_3FC14C = 0;
static volatile SprChannel *D_3FC150 = 0;

extern "C" void func_002F6688(SprBuffers *work) {
    work->cursor = (u128 *)0x70000000;
    work->count = 0;
    work->current = 0;
    work->buffers[0] = 0;
    work->last = 0;
    work->first = 0;
    D_3FC150 = (SprChannel *)sceDmaGetChan(SCE_DMA_fromSPR);
    D_3FC14C = (SprChannel *)sceDmaGetChan(SCE_DMA_toSPR);
}

extern "C" void func_002F66D8(SprBuffers *work) {
    work->count = 2;
    work->buffers[0] = (u128 *)0x70000000;
    work->buffers[1] = (u128 *)0x70002000;
    work->last = 1;
    work->first = 0;
    work->current = 0;
    work->cursor = 0;
}

extern "C" u128 *func_002F6710(SprBuffers *work, s32 size) {
    if (work->count >= 16)
        return 0;
    size = (size + 15) / 16 * 16;
    if (!work->cursor || (s32)work->cursor + size > 0x70004000)
        return 0;
    work->buffers[work->count++] = work->cursor;
    work->cursor += size >> 4;
    return work->buffers[work->count - 1];
}

extern "C" void func_002F6798(SprBuffers *work, void *addr, s32 size, u128 *buffer) {
    size = (size + 15) / 16 * 16;
    if (!buffer) {
        buffer = work->buffers[work->current];
        if (!buffer)
            return;
    }
    while (D_3FC14C->chcr.str) {
    }
    D_3FC14C->chcr.mod = 0;
    D_3FC14C->chcr.tte = 0;
    D_3FC14C->chcr.dir = 0;
    D_3FC14C->sadr = (u32)buffer & 0x0FFFFFFF;
    D_3FC14C->madr = addr;
    D_3FC14C->qwc = size >> 4;
    FlushCache(0);
    D_3FC14C->chcr.str = 1;
}

extern "C" void func_002F6880(SprBuffers *work, void *addr, s32 size, u128 *buffer) {
    size = (size + 15) / 16 * 16;
    if (!buffer) {
        buffer = work->buffers[work->current];
        if (!buffer)
            return;
    }
    while (D_3FC150->chcr.str) {
    }
    // Retail 0x2F68F4..0x2F692C still clears the toSPR control bits here.
    D_3FC14C->chcr.mod = 0;
    D_3FC14C->chcr.tte = 0;
    D_3FC14C->chcr.dir = 0;
    D_3FC150->sadr = (u32)buffer & 0x0FFFFFFF;
    D_3FC150->madr = addr;
    D_3FC150->qwc = size >> 4;
    FlushCache(0);
    D_3FC150->chcr.str = 1;
}
