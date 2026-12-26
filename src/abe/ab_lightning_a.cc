#include "abe/ab_worklist.h"
#include "abe/ab_particle_env.h"
#include "abe/ab_particle_model.h"
#include "abe/ab_heap.h"
#include "abe/ab_random.h"

extern "C" {
#include "hoshino/h_gamesnd.h"
#include "nakano/objfunc.h"
}

class CParticleLightningA : public CObject {
    static CLightningModel *ptclModelData;
    u8 unk[0x16E];

public:
    static void Initialize(s32 texid);
    void Se(f32 volume);
} __attribute__((aligned(16)));

class CObjLightningA {
    u8 m_data[0x1C0] __attribute__((aligned(16)));

public:
    static CObjLightningA *m_instance;
    static OBJWORK *m_objw;
    static void Initialize();
    static bool Create(OBJWORK *&objw, CObjLightningA *&work) {
        objw = SearchOBJWORK(SysGbl.objwork, SysGbl.n_objw);
        if (!objw) {
            return false;
        }
        work = (CObjLightningA *)getmem(sizeof(CObjLightningA));
        objw->stat0 = 6;
        objw->stat1 = 46;
        objw->work = work;
        objw->bun0 = 0;
        objw->draw = NULL;
        objw->drmir = NULL;
        objw->dreff = NULL;
        return true;
    }
};

CObjLightningA *CObjLightningA::m_instance = NULL;
OBJWORK *CObjLightningA::m_objw = NULL;

CLightningModel *CParticleLightningA::ptclModelData = NULL;

void CParticleLightningA::Initialize(s32 texid) {
    ptclModelData = (CLightningModel *)getBuff(1, sizeof(CLightningModel), NULL, NULL);
    ptclModelData->Init(texid);
}

extern "C" void func_00291EE8(CGifPacket *pp, CLightningModel *model) {
    pp->Add(SCE_GS_ZBUF_2, 0x10A00008CUL);
    pp->Add(SCE_GS_ALPHA_2, 0x48);
    pp->Add(SCE_GS_TEST_2, 0x73001);
    pp->Add(SCE_GS_TEXFLUSH, 0);
    pp->Add(SCE_GS_TEX0_2, ParticleTex0<0, 1>(model->m_tex0));
    pp->Add(SCE_GS_TEX1_2, 0x60);
    pp->Add(SCE_GS_CLAMP_2, ParticleRepeat(model->m_texid));
    pp->Terminate(SCE_GIF_PACKED_AD, 1, 0);
}

struct CSound {
    s32 m_obj;

    void KeyOn(s64 split) {
        m_obj = hSeKeyOn(split, NULL, 0);
    }
};

extern "C" void func_002949C0(CSound *sound, f32 volume);

void CParticleLightningA::Se(f32 volume) {
    CSound sound;
    if (abRand() & 1) {
        sound.KeyOn(0x001F41F40EA08400L);
    } else {
        sound.KeyOn(0x0019012C0EA08401L);
    }
    func_002949C0(&sound, volume);
}

void CObjLightningA::Initialize() {
    m_instance = NULL;
}

extern "C" void func_002938C0(CObjLightningA *work, OBJWORK *objw);

extern "C" void func_002933F8(CObjLightningA *work, OBJWORK *objw) {
    CObjLightningA::m_objw = NULL;
    CObjLightningA::m_instance = NULL;
    func_002938C0(work, objw);
}

extern "C" void func_002948E8(OBJWORK *objw);
extern "C" void func_00292E38(CObjLightningA *work, OBJWORK *objw, s32 min, s32 max);

namespace AbFunc {
void abSetLightningA(s32 min, s32 max) {
    OBJWORK *objw;
    CObjLightningA *work;
    if (!CObjLightningA::m_instance && CObjLightningA::Create(objw, work)) {
        objw->dreff = func_002948E8;
        objw->drmiref = func_002948E8;
        func_00292E38(work, objw, min, max);
    }
}
}

extern "C" void func_00293528() {
    if (CObjLightningA::m_objw) {
        CObjLightningA::m_objw->bun0 = 2;
    }
}

extern "C" void abDeleteLightningB(void *eff) {
    ((CParticleLightningA *)eff)->Delete();
}

template CParticleLightningA *CObjwork<CParticleLightningA>::Next(CParticleLightningA *);
template void CObjwork<CParticleLightningA>::CopyToSPAD(void *, CObjwork<CParticleLightningA> *);

extern "C" void func_00293778(void *node) {
    freemem(node);
}

extern "C" void func_00293858(CObjLightningA *work) {
    freemem(work);
}

extern "C" void func_00293860(OBJWORK *objw) {
    objw->stat0 = 0;
}

extern "C" void func_002948F8(void *);

extern "C" void func_00293780(CObjLightningA *work) {
    ClearWork<func_002948F8, func_00293778>((WorkList *)work);
}

extern "C" void func_00293868(OBJWORK *objw) {
    if (objw) {
        CObjLightningA *work = (CObjLightningA *)objw->work;
        func_00293780(work);
        func_00293858(work);
        abEraseObjwork(objw);
    }
}

extern "C" void func_00293408(CObjLightningA *work, OBJWORK *objw);

extern "C" void func_002948E8(OBJWORK *objw) {
    func_00293408((CObjLightningA *)objw->work, objw);
}

extern "C" void func_002948F8(void *data) {
    freemem(data);
}

extern "C" void func_00294900(CGifPacket *pp) {
    pp->m_buf->quad = 0;
    pp->m_buf->word[0] = (pp->m_end - pp->m_buf - 2) | 0x70000000;
    if (pp->m_end - pp->m_buf > 2) {
        FlushCache(0);
        DmaChGIF->chcr.TTE = 1;
        sceDmaSend(DmaChGIF, (void *)((u32)pp->m_buf | 0x80000000));
    }
}

extern "C" void func_002949A0(CGifPacket *pp, void *buf) {
    pp->m_buf = (CGifPacket::CData *)buf;
    pp->m_end = pp->m_buf + 2;
    pp->m_giftag1 = pp->m_giftag0 = pp->m_buf + 1;
}

extern "C" void func_002949C0(CSound *sound, f32 volume) {
    hSeSetObjVol(sound->m_obj, volume);
}

extern "C" void func_002949C8(s64 split, f32 *parent, s32 reserve) {
    hSeKeyOn(split, parent, reserve);
}
