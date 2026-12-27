#include "abe/ab_worklist.h"
#include "abe/ab_heap.h"
#include "abe/ab_packet.h"

typedef ParticleSlot<0x30> HamonParticle;
typedef ParticlePool<HamonParticle> HamonPool;

class CObjHamonB {
public:
    static void Enable();
    static void OnDrEff(OBJWORK *objw);
};

extern "C" void func_00272500(CObjHamonB *, OBJWORK *);
extern "C" s32 func_00253C38(CObjHamonB *, OBJWORK *);
extern "C" void abAlphaFill(int);

extern "C" void func_00270B20(HamonPool *pool, void *addr, HamonPool *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" HamonParticle *func_00270C20(HamonPool *pool, HamonParticle *top) {
    return pool->Next(top);
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_00270C70(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_00272418(void *ptr) {
    freemem(ptr);
}

void CObjHamonB::OnDrEff(OBJWORK *objw) {
    func_00272500((CObjHamonB *)objw->work, objw);
}

extern "C" void func_00272430(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_00272500(CObjHamonB *work, OBJWORK *objw) {
    func_00253C38(work, objw);
    abAlphaFill(0);
}
