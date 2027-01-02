#ifndef TK_WAVE_PACKET_H
#define TK_WAVE_PACKET_H

#include "tk_gif.h"

// GIF packets built on the scratchpad by the wave and start plate.
// At 0x002F7940 the GIF tag is addressed through +0x10. The DMA tag
// is written through the pointer at +0x0C at 0x002F7970..0x002F7988.
struct WavePacket {
    GifAD *base;
    s32 size;
    s32 pos;
    u64 *dma;
    u32 tagAddr;
    u64 value;
    s32 loops;

    void Begin(u128 *buf = (u128 *)0x70000000) {
        base = (GifAD *)buf;
        pos = 1;
        size = 0;
        dma = (u64 *)base;
        tagAddr = 0;
        loops = 0;
    }

    void End(s32 flags) {
        if (tagAddr) {
            u64 n = loops;
            *(u64 *)tagAddr = value | (n | flags);
            tagAddr = 0;
        }
        *dma = (u32)(size | 0x70000000);
    }
};

#endif
