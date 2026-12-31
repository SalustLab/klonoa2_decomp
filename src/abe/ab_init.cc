#include "ab_init.h"
#include "ab_tex.h"
#include "abe/ab_worklist.h"

extern "C" void func_002551C8(void *);
extern "C" void func_002551D0(void *);

extern s32 MfifoOn;
extern "C" void OkTexAllocInit2(s16 tbp);
extern "C" s32 hGetDataAddr(s32 i);

struct Pack {
    s32 count;
    s32 offsets[1];
};

static inline Pack *FileAt(Pack *pack, s32 index) {
    s32 offset = pack->offsets[index];
    return offset ? (Pack *)((u8 *)pack + offset) : NULL;
}

extern "C" {
    void abGimInit() {
        OkTexAllocInit2(0);
        for (s32 i = 0; i < 672; ++i) {
            CTexManager::Instance()->SetIndex(i, 0);
        }
        Pack *pack = (Pack *)hGetDataAddr(4);
        if (pack) {
            for (s32 i = 0; i < pack->count; i++) {
                Pack *file = FileAt(pack, i);
                CTexManager::m_instance.Load(FileAt(file, 1), FileAt(file, 0));
            }
        }
    }

    void abStageInitA() {
        MfifoOn = 0;
        abGimInit();
    }

    void abStageInitB() {
    }

    typedef ParticleSlot<0x30> InitSlot;

    void func_00279210(ParticleStorage<InitSlot> *pool, s32 n) {
        pool->Reset(n);
    }

    InitSlot *func_002792B8(ParticleStorage<InitSlot> *pool, InitSlot *top) {
        ParticleStorage<InitSlot>::Cursor p;
        p = top;
        for (; p != pool->free && p->IsReserved(); p++) {
        }
        InitSlot *addr = p;
        if (!(p != pool->free)) {
            if (!(pool->free != pool->End())) {
                return NULL;
            }
            pool->Extend();
        }
        *(u16 *)addr = 1;
        return addr;
    }

    InitSlot *func_00279348(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_00279398(ParticleStorage<InitSlot> *pool, s32 n) {
        pool->Reset(n);
    }

    InitSlot *func_00279440(ParticleStorage<InitSlot> *pool, InitSlot *top) {
        ParticleStorage<InitSlot>::Cursor p;
        p = top;
        for (; p != pool->free && p->IsReserved(); p++) {
        }
        InitSlot *addr = p;
        if (!(p != pool->free)) {
            if (!(pool->free != pool->End())) {
                return NULL;
            }
            pool->Extend();
        }
        *(u16 *)addr = 1;
        return addr;
    }

    void func_002794D0(ParticlePool<InitSlot> *pool, void *addr, ParticlePool<InitSlot> *dst) {
        pool->CopyToSPAD(addr, dst);
    }

    InitSlot *func_002795D0(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_0027ABB0(void *ptr) {
        freemem(ptr);
    }

    void func_0027ABB8(void *ptr) {
        freemem(ptr);
    }

    void func_0027ABC0(WorkList *list) {
        ClearWork<func_002551C8, func_002551D0>(list);
    }
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_00279620(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}

extern "C" void func_0027AC98(ParticleStorage<ParticleSlot<0x40> > *pool, s32 n) {
    pool->Reset(n);
}

extern "C" ParticleSlot<0x40> *func_0027AD38(ParticleStorage<ParticleSlot<0x40> > *pool, ParticleSlot<0x40> *top) {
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

struct CGateManager {
    ParticleStorage<ParticleSlot<0x40> > gates;
    sceVu0FVECTOR previous;
    s32 first;
    void Initialize();
};

extern "C" CGateManager D_3BC7A0;
extern "C" void func_002552B0(ParticleStorage<ParticleSlot<0x40> > *, s32);

void CGateManager::Initialize() {
    first = 1;
    previous[0] = 0.0f;
    previous[1] = 0.0f;
    previous[2] = 0.0f;
    previous[3] = 1.0f;
    func_002552B0(&D_3BC7A0.gates, 64);
}

extern "C" u8 D_3FC658;
extern "C" void *func_0027AE00() {
    return &D_3FC658;
}

extern "C" void func_0027AE20(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_0027AEC0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void abRotTransPers(sceVu0IVECTOR, sceVu0FMATRIX, sceVu0FVECTOR);

extern "C" void func_0027AEE0(sceVu0IVECTOR dst, sceVu0FMATRIX matrix, sceVu0FVECTOR src) {
    abRotTransPers(dst, matrix, src);
}

extern "C" void sceVu0OuterProduct(sceVu0FVECTOR, sceVu0FVECTOR, sceVu0FVECTOR);

extern "C" void func_0027AEE8(sceVu0FVECTOR dst, sceVu0FVECTOR a, sceVu0FVECTOR b) {
    sceVu0OuterProduct(dst, a, b);
}
