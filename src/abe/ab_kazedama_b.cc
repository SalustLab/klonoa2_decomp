#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_particle_env.h"

typedef ParticleSlot<0x40> KazedamaParticle;

static OBJWORK *Objw;

extern void (*AbKazedamaB_ObjFuncTbl[3])(OBJWORK *);

extern "C" void abObjKazedamaB(OBJWORK *objw) {
    AbKazedamaB_ObjFuncTbl[objw->bun0](objw);
}

extern "C" void abInitKazedamaB(s8 *buffer) {
    Objw = NULL;
}

extern "C" KazedamaParticle *func_00289458(ParticlePool<KazedamaParticle> *pool, KazedamaParticle *top) {
    return pool->Next(top);
}

extern "C" void func_002895D8(void *data) {
    freemem(data);
}

extern "C" void func_002895E0(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00289680(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}
