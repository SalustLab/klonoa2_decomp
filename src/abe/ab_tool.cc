#include "abe/ab_heap.h"
#include "abe/ab_worklist.h"
#include "abe/ab_packet.h"

typedef ParticleSlot<0x30> ToolSlot30;

extern "C" void sceVu0OuterProduct(f32 *, f32 *, f32 *);

extern "C" {

void func_002551C8(void *);
void func_002551D0(void *);

void func_002D43E0(ParticleStorage<ToolSlot30> *pool, s32 n) {
    pool->Reset(n);
}

ToolSlot30 *func_002D4488(ParticleStorage<ToolSlot30> *pool, ToolSlot30 *top) {
    ParticleStorage<ToolSlot30>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ToolSlot30 *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

ToolSlot30 *func_002D4518(ParticlePool<ToolSlot30> *pool, ToolSlot30 *top) {
    return pool->Next(top);
}

void func_002D4568(ParticleStorage<ToolSlot30> *pool, s32 n) {
    pool->Reset(n);
}

ToolSlot30 *func_002D4610(ParticleStorage<ToolSlot30> *pool, ToolSlot30 *top) {
    ParticleStorage<ToolSlot30>::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ToolSlot30 *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

void func_002D46A0(ParticlePool<ToolSlot30> *pool, void *addr, ParticlePool<ToolSlot30> *dst) {
    pool->CopyToSPAD(addr, dst);
}

ToolSlot30 *func_002D47A0(ParticlePool<ToolSlot30> *pool, ToolSlot30 *top) {
    return pool->Next(top);
}
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_002D47F0(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" {
void func_002D5D80(void *ptr) {
    freemem(ptr);
}

void func_002D5D88(void *ptr) {
    freemem(ptr);
}

void func_002D5D90(WorkList *list) {
    ClearWork<func_002551C8, func_002551D0>(list);
}

}

extern "C" void func_002D5E68(ParticleStorage<ParticleSlot<0x40> > *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ParticleSlot<0x40> *func_002D5F08(ParticleStorage<ParticleSlot<0x40> > *pool, ParticleSlot<0x40> *top) {
    ParticleStorage<ParticleSlot<0x40> >::Cursor p;
    p = top;
    for (; p != pool->free && p->IsReserved(); p++) {
    }
    ParticleSlot<0x40> *addr = p;
    if (!(p != pool->free)) {
        if (!(pool->free != pool->End())) {
            return NULL;
        }
        pool->Extend();
    }
    *(u16 *)addr = 1;
    return addr;
}

extern "C" void func_002D5F98(CGifPacket *pack) {
    pack->m_buf->quad = 0;
    pack->m_buf->word[0] = (pack->m_end - pack->m_buf - 2) | 0x70000000;
    if (pack->m_end - pack->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pack->m_buf | 0x80000000));
    }
}

extern "C" void func_002D6038(CGifPacket *pack, void *buf) {
    pack->m_buf = (CGifPacket::CData *)buf;
    pack->m_end = pack->m_buf + 2;
    pack->m_giftag1 = pack->m_giftag0 = pack->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_002D6058(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void func_002D6060(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
