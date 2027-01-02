#ifndef AB_PACKET_H
#define AB_PACKET_H

#include "abe/ab_tex.h"

extern "C" {
#include "okanoyo/okmain.h"
}

class CGifPacket {
public:
    union CData {
        u128 quad;
        unsigned long dword[2];
        u32 word[4];
    };

    CData *m_buf;
    CData *m_end;
    CData *m_giftag0;
    CData *m_giftag1;

    void Init(void *buf);
    void SendFromSPAD();

    void Add(u32 reg, unsigned long data) {
        m_end->dword[0] = data;
        m_end->dword[1] = reg;
        m_end++;
    }

    void Terminate(unsigned long regs, s32 nreg, long prim) {
        m_giftag1->dword[0] &= ~0x8000UL;
        m_giftag1 = m_giftag0;
        s32 nloop = m_end - m_giftag0 - 1;
        if (nreg != 1) {
            nloop /= nreg;
        }
        m_giftag0->dword[0] = SCE_GIF_SET_TAG(nloop, 1, 1, prim, SCE_GIF_PACKED, nreg);
        m_giftag0->dword[1] = regs;
        m_giftag0 = m_end++;
    }

    // The lit strip caller at 0x002AC068 appends through a separate cursor.
    void Terminate(void *end, unsigned long regs, s32 nreg, long prim) {
        m_end = (CData *)end;
        Terminate(regs, nreg, prim);
    }
};

struct IENV {
    s16 x, y, w, h, tw, th;
};

static inline s32 Pw(s32 id) {
    return texdeb[id].pw;
}

static inline s32 Ph(s32 id) {
    return texdeb[id].ph;
}

static inline void Get(IENV *env, s32 index) {
    s32 id = CTexManager::m_instance.Index(index);
    TEXINFO *info = &texinfo[id];
    env->tw = 1 << ((info->tex0 >> 26) & 15);
    env->th = 1 << ((info->tex0 >> 30) & 15);
    env->x = info->px;
    env->y = info->py;
    env->w = Pw(id);
    env->h = Ph(id);
}

#endif
