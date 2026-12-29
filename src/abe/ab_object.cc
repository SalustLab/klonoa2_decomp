#include "abe/ab_ripple_draw.h"

typedef ParticleSlot<0x30> ObjectSlot;

extern "C" void func_00294C88(ParticleStorage<ObjectSlot> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ObjectSlot *func_00294D30(ParticleStorage<ObjectSlot> *pool, ObjectSlot *top) {
    ParticleStorage<ObjectSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ObjectSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" ObjectSlot *func_00294DC0(ParticlePool<ObjectSlot> *pool, ObjectSlot *top) {
    return pool->Next(top);
}

extern "C" void func_00294E10(ParticleStorage<ObjectSlot> *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ObjectSlot *func_00294EB8(ParticleStorage<ObjectSlot> *pool, ObjectSlot *top) {
    ParticleStorage<ObjectSlot>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ObjectSlot *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    // CObject stores the reservation flag in its first halfword.
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_00294F48(ParticlePool<ObjectSlot> *pool, void *addr, ParticlePool<ObjectSlot> *dst) {
    pool->CopyToSPAD(addr, dst);
}

extern "C" ObjectSlot *func_00295048(ParticlePool<ObjectSlot> *pool, ObjectSlot *top) {
    return pool->Next(top);
}

extern "C" s32 func_00295098(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_00296628(void *ptr) {
    freemem(ptr);
}

extern "C" void func_00296630(void *ptr) {
    freemem(ptr);
}

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern "C" void func_00296638(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

extern "C" void func_00296710(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002967B0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002967D0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_002967D8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
