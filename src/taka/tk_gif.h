#ifndef TK_GIF_H
#define TK_GIF_H

#include "types.h"
#include <libgraph.h>

// Packed A+D entries. See 0x002E3888 for the tag and the two qword counters.
struct GifAD {
    u64 data;
    u64 reg;
};

struct GifPacket {
    GifAD *base;
    s32 size;
    s32 pos;
    s32 unkC;
    GifAD *tag;
    u64 value;
    s32 loops;

    GifAD *Add(s32 reg) {
        if (!loops) {
            if (tag) {
                tag->data = value;
            }
            value = 1UL << 60; // NREG = 1
            tag = &base[pos];
            tag->reg = 0xE; // A+D
            size++;
            pos++;
        }
        loops++;
        GifAD *p = &base[pos];
        p->reg = reg;
        size++;
        pos++;
        return p;
    }

    template <u32 stride, u64 format, u64 regs>
    GifAD *Begin(s32 vertices) {
        if (tag) {
            tag->data = value | loops;
        }
        GifAD *next = &base[pos];
        u32 bytes = stride * vertices;
        u32 qwc = (bytes + 15) / 16 + 1;
        size += qwc;
        pos += qwc;
        tag = next;
        value = format | vertices;
        loops = 0;
        next->reg = regs;
        return next + 1;
    }
};

extern "C" GifAD *func_002E3C18(GifPacket *packet);

#endif
