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

    InitSlot *func_00279348(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_002794D0(ParticlePool<InitSlot> *pool, void *addr, ParticlePool<InitSlot> *dst) {
        pool->CopyToSPAD(addr, dst);
    }

    InitSlot *func_002795D0(ParticlePool<InitSlot> *pool, InitSlot *top) {
        return pool->Next(top);
    }

    void func_0027ABC0(WorkList *list) {
        ClearWork<func_002551C8, func_002551D0>(list);
    }
}

#include "abe/ab_ripple_draw.h"

extern "C" s32 func_00279620(CObjHamonB *work, OBJWORK *objw) {
    return RippleDraw::Render(work, objw);
}
