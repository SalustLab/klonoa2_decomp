#include "abe/ab_packet.h"
#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"

extern "C" {
void func_0026EE48(OBJWORK *);
void func_0026F0B0(OBJWORK *);
void func_0026F7C0(void *);
void func_0026F7C8(void *);

void func_0026F1F0(OBJWORK *objw) {
    WorkList::Node *work = (WorkList::Node *)objw->work;
    ClearPool<func_0026F7C8>(work);
    func_0026F7C0(work);
    abEraseObjwork(objw);
}

void abObjHahenA(OBJWORK *objw) {
    static void (*table[])(OBJWORK *) = {func_0026EE48, func_0026F0B0, func_0026F1F0};
    table[objw->bun0](objw);
}

typedef ParticleSlot<0x40> HahenParticle;

HahenParticle *func_0026F6C8(ParticlePool<HahenParticle> *pool, HahenParticle *top) {
    return pool->Next(top);
}

void func_0026F718(OBJWORK *objw) {
    objw->stat0 = 0;
}

void func_0026F7C0(void *work) {
    freemem(work);
}

void func_0026F7C8(void *data) {
    freemem(data);
}
}

extern "C" void func_0026F7D0(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_0026F870(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}
